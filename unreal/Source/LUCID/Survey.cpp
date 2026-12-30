#include "Survey.h"
#include "StreetLOD.h"
#include "CitySurfaceComponent.h"
#include "CityLife.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "CourtKit.h"
#include "Districts.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ProceduralMeshComponent.h"
#include "CityMotion.h"
#include "Pedestrians.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Misc/ScopeExit.h"
#include "Engine/Font.h"

namespace Bay
{
    // UE coordinates are north, east and up in centimetres.
    const FVector Start(-6100,195,0);
    const FVector Sites[]={{-3250,2250,0},{4750,-2250,0},{12750,1750,0}};
    const TCHAR* Names[]={TEXT("East Market"),TEXT("West Station"),TEXT("Harbor Exchange")};
    // Mission prop centers placed at clear storefront pier gaps on raised sidewalks.
    const FVector SpareFusePos(-2045,2191,0);   // North sidewalk pier between Seaport/North Pacific (faces south)
    const FVector WestRelayPos(3545,-2191,0);   // South sidewalk pier opposite WS-02 (faces north)
    const FVector HarborTermPos(13955,2191,0);  // North sidewalk pier near HE-03 (faces south)
    FIntPoint Cell(FVector P) { return FIntPoint(FMath::FloorToInt(P.X/4000.),FMath::FloorToInt(P.Y/4000.)); }
    double GridDistance(double V) { return FMath::Abs(V-CityPlan::Pitch*FMath::RoundToDouble(V/CityPlan::Pitch)); }
    double Edge(FVector P) { return FMath::Min(GridDistance(P.X-CityPlan::NorthOffset),GridDistance(P.Y)); }
    double Ground(FVector P,int Layout=0)
    {
        // Keep feet on the active road bed (raised=32 cm crown, level=0 cm crown).
        if(GridDistance(P.Y)<=911. && GridDistance(P.Y)>=680.)
        {
            const Roads::Node Block{FMath::FloorToInt((P.X-CityPlan::NorthOffset)/CityPlan::Pitch),
                                    FMath::RoundToInt(P.Y/CityPlan::Pitch)};
            if(int Id=Roads::StationAt(Block);Id>=0)
            {
                auto Stop=Roads::Platform(Id,Roads::StopAlong,0);
                const double Span=(P.Y-Stop.Y)*Roads::Facing(Id);
                if(FMath::Abs(P.X-Stop.X)<=910. && Span>=680. && Span<=911.)
                    return .002*P.Y+.00055*P.X+15.*FMath::Min(1.,(Span-680.)/67.);
            }
        }
        if(Southbank::InDistrict(P.X,P.Y))
            return .002*P.Y+.00055*P.X+Southbank::Rise(P.X,P.Y,GridDistance(P.Y));
        double Curb=Roads::CurbRise(P.X,P.Y);
        if(Curb>=0.) return .002*P.Y+.00055*P.X+Curb;
        double Crown=Layout==0?(1.-FMath::SmoothStep(300.,900.,FMath::Abs(P.Y))):0.;
        if(FMath::Abs(P.X-CityPlan::CrossingX)<=900.)
        {
            const double Ramp=FMath::Clamp((455.-FMath::Abs(P.Y-CityPlan::CrossingY))/180.,0.,1.);
            if(Ramp>0.) return .002*P.Y+.00055*P.X+15.*Ramp;
        }
        return .002*P.Y+.00055*P.X+32*Crown*(1.-FMath::SmoothStep(31800.,32000.,FMath::Abs(P.X)))+15*FMath::SmoothStep(867.,912.,Edge(P));
    }
}
ASurveyMode::ASurveyMode()
{
    DefaultPawnClass=ASurveyWalker::StaticClass();
    HUDClass=ASurveyHUD::StaticClass();
}
ASurveyWalker::ASurveyWalker()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Foot")));
    PrimaryActorTick.bCanEverTick=true;
    SetCanBeDamaged(false);
}
void ASurveyWalker::BeginPlay()
{
    Super::BeginPlay();
    if(!GIsEditor) BaseScale=112.5f;
    FParse::Value(FCommandLine::Get(),TEXT("StreetScale="),BaseScale);
    const bool FixedHigh=FParse::Param(FCommandLine::Get(),TEXT("FixedHighDetail"));
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Survey/depths.bin"))) || Bytes.Num()!=62*16384*sizeof(float))
    {
        UE_LOG(LogTemp,Error,TEXT("Survey data missing or truncated"));
    }
    else
    {
        Fields.SetNumUninitialized(62*16384);
        FMemory::Memcpy(Fields.GetData(),Bytes.GetData(),Bytes.Num());
    }
    ReadShelters();
    // The small downlight emitters and the decorative fill lights at shop
    // height should not read as intense floating discs reflected in the doors.
    for(TActorIterator<APointLight> It(GetWorld());It;++It)
    {
        auto* L=It->FindComponentByClass<UPointLightComponent>();
        if(!L) continue;
        if(FMath::IsNearlyEqual(L->AttenuationRadius,686.f))
            L->SetSpecularScale(.09f);
        else if(FMath::IsNearlyEqual(L->AttenuationRadius,800.f) && L->GetComponentLocation().Z<400)
            L->SetSpecularScale(.12f);
    }
    // The scene batches hundreds of unrelated objects into one mesh per block.
    // Use footprint boxes instead of generating triangle collision for whole blocks.
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        auto* C=It->GetStaticMeshComponent();
        if (!C || !C->GetStaticMesh()) continue;
        const FString Name=C->GetStaticMesh()->GetName();
        if(Architecture::Superseded(Name))
        {
            C->SetVisibility(false);
            C->SetCastShadow(false);
            continue;
        }
        if(Name==TEXT("SM_trim_391") || Name==TEXT("SM_trim_392"))
        {
            const FString Asset=TEXT("/Game/EastMarket/SM_trim_Market_")+Name.Right(3);
            if(auto* Roof=LoadObject<UStaticMesh>(nullptr,*Asset))
            {
                C->SetMobility(EComponentMobility::Movable);
                C->SetStaticMesh(Roof);
            }
            else UE_LOG(LogTemp,Error,TEXT("Missing market trim %s"),*Asset);
        }
        const bool Prop=Name.StartsWith(TEXT("SM_prop_"));
        if (Prop && Name!=TEXT("SM_prop_metro"))
            Blocks.Add(C->Bounds.GetBox().ExpandBy(29.));
        if (Prop)
        {
            C->SetCullDistance(Name==TEXT("SM_prop_metro") ? 23000.f : 11500.f);
            if (Name!=TEXT("SM_prop_metro")) PropMeshes.Add(C);
            if ((Name==TEXT("SM_prop_saloon") || Name==TEXT("SM_prop_pearl") ||
                 Name==TEXT("SM_prop_taxi") || Name==TEXT("SM_prop_garnet")) &&
                FMath::Abs(C->GetComponentLocation().Y)<900.f)
            {
                const FVector Loc=C->GetComponentLocation();
                const FRotator Rot=C->GetComponentRotation();
                const FVector Fwd=Rot.Vector();
                const FVector Right(-Fwd.Y,Fwd.X,0);
                const double GA=Bay::Ground(Loc+145*Fwd,0), GB=Bay::Ground(Loc-145*Fwd,0);
                const double GR=FMath::RadiansToDegrees(FMath::Atan((Bay::Ground(Loc-83*Right,0)-Bay::Ground(Loc+83*Right,0))/166.));
                const double GP=FMath::RadiansToDegrees(FMath::Atan((GA-GB)/290.));
                C->SetMobility(EComponentMobility::Movable);
                ParkedCars.Add({C,Loc,Rot,(GA+GB)*.5,GP,GR});
            }
        }
        if(!StreetLamps && Name.StartsWith(TEXT("SM_lamps_")))
            StreetLamps=UMaterialInstanceDynamic::Create(C->GetMaterial(0),this);
        if (Name.StartsWith(TEXT("SM_shop_")) || Name.StartsWith(TEXT("SM_signs_")) ||
            Name.StartsWith(TEXT("SM_lamps_")))
        {
            C->SetCullDistance(20000.f);
            C->SetCastShadow(false);
        }
        if (Name.StartsWith(TEXT("SM_trim_")))
        {
            C->SetCullDistance(23800.f);
            TrimMeshes.Add(C);
            // Keep tower and vehicle silhouettes in the shadow pass. The batched
            // fittings, window frames and railings cost more than their footprint.
            if (BaseScale>0 && !FixedHigh) C->SetCastShadow(false);
        }
        if (Name.StartsWith(TEXT("SM_road_")))
        {
            C->SetCastShadow(false);
            // The furthest visible waterline is subpixel through the storm haze.
            C->SetWorldPositionOffsetDisableDistance(12500);
            C->SetCullDistance(25500.f);
            RoadMeshes.Add(C);
            if (!WetRoad) WetRoad=UMaterialInstanceDynamic::Create(C->GetMaterial(0),this);
            C->SetMaterial(0,WetRoad);
        }
    }
    if (WetRoad)
    {
        TArray<FBox> StreetProps;
        Districts::Build(this,WetRoad,StreetLamps,StreetProps,CourtObstacles,Shelters);
        for(const auto& B:StreetProps) AddStreetBox(B);
    }
    for(int I=0;I<Shelters.Num();I++)
    {
        auto Min=Bay::Cell(Shelters[I].Min),Max=Bay::Cell(Shelters[I].Max);
        for(int X=Min.X;X<=Max.X;X++) for(int Y=Min.Y;Y<=Max.Y;Y++)
            ShelterCells.FindOrAdd(FIntPoint(X,Y)).Add(I);
    }
    ChooseRoute(0);
    for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
        Mist=It->GetComponent();
    FString Path=FPaths::GetPath(GetWorld()->GetPackage()->GetName())/TEXT("Materials/M_rain.M_rain");
    if (auto* Mat=LoadObject<UMaterial>(nullptr,*Path))
    {
        Drops=NewObject<UProceduralMeshComponent>(this);
        Drops->SetAbsolute(true,true,true);
        Drops->bUseAsOccluder=false;
        Drops->SetMaterial(0,Mat);
        Drops->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Drops->SetCanEverAffectNavigation(false);
        Drops->SetCastShadow(false);
        Drops->RegisterComponent();
    }
    auto Box=[this](double X,double Y,double R)
    {
        Blocks.Emplace(FVector(X-R,Y-R,-500),FVector(X+R,Y+R,900));
    };
    for (const FVector& P:Bay::Sites) Box(P.X,P.Y,68);
    for (int I=-3; I<=3; I++)
        for (int J=-4; J<4; J++)
            for (int S:{-1,1})
            {
                double X=-3250.-J*8000., Y=I*8000.;
                for (double D:{1800.,5300.}) Box(X-D,Y+S*958.,46);
                if (FMath::Abs(I)<2 && FMath::Abs(J)<4)
                    for (int T:{-1,1}) Box(X+T*1025.,Y+S*1025.,51);
            }
    for (int I=-10; I<=10; I++)
        for (int S:{-1,1}) Box(5100,I*4000.+S*1400.,140);
    InitInteractables();
    BuildMissionProps();
    // Phase C (P1): budgeted camera-following flashlight (no shadows, off by default).
    Flashlight=NewObject<USpotLightComponent>(this,TEXT("FieldFlashlight"));
    Flashlight->SetupAttachment(GetRootComponent());
    Flashlight->SetMobility(EComponentMobility::Movable);
    Flashlight->SetCastShadows(false);
    Flashlight->SetIntensityUnits(ELightUnits::Lumens);
    Flashlight->SetIntensity(38.f);
    Flashlight->SetAttenuationRadius(1900.f);
    Flashlight->SetInnerConeAngle(15.f);
    Flashlight->SetOuterConeAngle(36.f);
    Flashlight->SetSourceRadius(6.f);
    Flashlight->SetSpecularScale(0.16f);
    Flashlight->SetLightColor(FLinearColor(1.0f,0.95f,0.88f));
    Flashlight->SetVisibility(false);
    Flashlight->RegisterComponent();
    // Reusable non-spatial audio component for subtle procedural mission feedback cues.
    CueAudio=NewObject<UAudioComponent>(this,TEXT("MissionCueAudio"));
    CueAudio->bAutoActivate=false;
    CueAudio->bAllowSpatialization=false;
    CueAudio->SetupAttachment(GetRootComponent());
    CueAudio->RegisterComponent();
    Mission.Reset();
    SyncMissionVisuals();
    ResetWalk();
    AdaptiveDetail=FParse::Param(FCommandLine::Get(),TEXT("AdaptiveDetail"));
    if (FixedHigh) SetDetail(true);
#if !UE_BUILD_SHIPPING
    FleetCapture=FParse::Param(FCommandLine::Get(),TEXT("FleetCapture"));
    PropCapture=FParse::Param(FCommandLine::Get(),TEXT("PropCapture"));
    MissionCapture=FParse::Param(FCommandLine::Get(),TEXT("MissionCapture"));
    PhaseDCapture=FParse::Param(FCommandLine::Get(),TEXT("PhaseDCapture"));
    ReflectCapture=FParse::Param(FCommandLine::Get(),TEXT("ReflectCapture"));
    FParse::Value(FCommandLine::Get(),TEXT("ReflectStrength="),ReflectStrength);
    if (WetRoad && ReflectStrength>=0.f)
        WetRoad->SetScalarParameterValue(TEXT("FallbackStrength"),ReflectStrength);
    Profile=FParse::Param(FCommandLine::Get(),TEXT("SurveyRoute"));
    FreeRoam=!(Profile || MissionCapture || PhaseDCapture || PropCapture);
    if (FParse::Param(FCommandLine::Get(),TEXT("SurveyTest"))) Verify();
    ArchitectureCapture=FParse::Param(FCommandLine::Get(),TEXT("ArchitectureCapture"));
    TrafficCapture=FParse::Param(FCommandLine::Get(),TEXT("TrafficCapture"));
    if(TrafficCapture) UGameViewportClient::OnScreenshotCaptured().AddUObject(this,&ASurveyWalker::WriteFrame);
    if(ReflectCapture) UGameViewportClient::OnScreenshotCaptured().AddUObject(this,&ASurveyWalker::WriteReflectFrame);
#endif
    if(!PropCapture && !MissionCapture && !PhaseDCapture && !ArchitectureCapture) Motion=MakeShared<FCityMotion>(this);
    if(Motion && !Profile) Pedestrians=MakeShared<FPedestrians>(this);
    if(Pedestrians && !ReflectCapture) Life=MakeShared<FCityLife>(this);
    if(Life) { SetUpShops();InstallGallery();WillowGame.Install(*this); }
    PrepareFront();
    UE_LOG(LogTemp,Display,TEXT("LUCID ready: %d obstacles, %d samples"),Blocks.Num(),Fields.Num());
}
void ASurveyWalker::ResetWalk()
{
    WillowGame.Leave(*this,false);
    Shops.Chat=-1;
    Shops.Directory=false;
    Ride={};
    PlatformSteps.Reset();
    SetPhotoMode(false);
    PivotTurn={};
    RestoreBody();
    Park();
    Garage=false;
    Front.LaunchRace=false;
    FootYaw=CameraDistance=0;
    // Start on the lit pavement outside Moss Coffee. Legacy camera and
    // movement checks still use their original, fixed point on the road.
    FVector P=Front.Enabled?FVector(-6100,1100,0):Bay::Start;
    if(Motion && Blocked(P))
    {
        for(double Offset:{1160.,-1100.,-1160.,380.,-165.,-425.,1020.,-1020.,1170.})
        {
            P.Y=Offset;
            if(!Blocked(P)) break;
        }
    }
    P.Z=ActiveGround(P);
    SetActorLocation(P);
    VelocityXY=FVector::ZeroVector;
    DroneVertVel=0;
    bDroneMode=false;
    SetDroneVisibility(false);
    bScanning=false;
    bScanHit=false;
    ScanStatus.Reset();
    Travel=JumpZ=JumpSpeed=Progress=0;
    ActiveHoldId=EInteractId::None;
    FocusedTarget=EInteractId::None;
    Modal=EModalState::None;
    StatusHint.Reset();
    StatusHintTimer=0;
    if(Front.Enabled) FootYaw=-14.;
    if (Controller) Controller->SetControlRotation(FRotator(-5,FootYaw,0));
    if(SandboxActive) UpdateAvatar(0);
}
void ASurveyWalker::ResetMission(bool KeepERelease)
{
    Mission.Reset();
    ClearRadioDisplay();
    RelayFeedback.Reset();
    SelectedPriority=SignalLost::DispatchPriority::DistrictPatrol;
    bFlashlightOn=false;
    if (LayoutMode!=0) ToggleLayout();
    UpdateFlashlight();
    Playback=false;
    StormFrame=24.f;
    WeatherTimer=0.f;
    HideUI=false;
    bRequireERelease=KeepERelease;
    SyncMissionVisuals();
    ResetWalk();
}
double ASurveyWalker::ActiveGround(FVector P) const
{
    return Bay::Ground(P,LayoutMode);
}
void ASurveyWalker::ToggleLayout()
{
    LayoutMode=1-LayoutMode;
    if (WetRoad) WetRoad->SetScalarParameterValue(TEXT("LayoutMode"),float(LayoutMode));
    // Recompute parked vehicle height & roll strictly from their original raised baseline.
    for (const FParkedCar& Car:ParkedCars)
    {
        auto* C=Car.Comp.Get();
        if (!C) continue;
        if(Motion && Motion->AtCurb.ContainsByPredicate([C](const auto& V){return V.Body==C && V.Relocated;})) continue;
        const FVector Fwd=Car.BaseRot.Vector();
        const FVector Right(-Fwd.Y,Fwd.X,0);
        const double A=Bay::Ground(Car.BaseLoc+145*Fwd,LayoutMode);
        const double B=Bay::Ground(Car.BaseLoc-145*Fwd,LayoutMode);
        const double Roll=FMath::RadiansToDegrees(FMath::Atan((Bay::Ground(Car.BaseLoc-83*Right,LayoutMode)-Bay::Ground(Car.BaseLoc+83*Right,LayoutMode))/166.));
        const double Pitch=FMath::RadiansToDegrees(FMath::Atan((A-B)/290.));
        FVector Loc=Car.BaseLoc;
        Loc.Z+=((A+B)*.5-Car.BaseGround);
        FRotator Rot=Car.BaseRot;
        Rot.Pitch+=float(Pitch-Car.BasePitch);
        Rot.Roll+=float(Roll-Car.BaseRoll);
        C->SetWorldLocationAndRotation(Loc,Rot);
        if(Motion) for(auto& V:Motion->AtCurb) if(V.Body==C) V.Position=Loc;
    }
    if (!bDroneMode)
    {
        FVector P=GetActorLocation();
        P.Z=ActiveGround(P)+JumpZ;
        SetActorLocation(P);
    }
    Progress=0;
    ActiveHoldId=EInteractId::None;
    PlayCue(EMissionCue::RelaySwitch);
    SetStatusHint(LayoutMode==0
        ?TEXT("Road layout: RAISED Canal Avenue (32 cm crown)")
        :TEXT("Road layout: LEVEL Canal Avenue (counterfactual)"));
}
void ASurveyWalker::SeekStorm(float DeltaFrames)
{
    Playback=false;
    StormFrame=FMath::Clamp(StormFrame+DeltaFrames,0.f,30.f);
    WeatherTimer=0.f;
    if (WetRoad) WetRoad->SetScalarParameterValue(TEXT("StormFrame"),StormFrame);
}
void ASurveyWalker::UpdateScanner()
{
    bScanHit=false;
    ScanStatus.Reset();
    if (!bScanning || !Controller) return;
    const FVector Origin=GetActorLocation()+FVector(0,0,bDroneMode?0.:174.);
    const FVector Dir=Controller->GetControlRotation().Vector().GetSafeNormal();
    constexpr double MaxDist=18000., StepCm=45.;
    auto SurfaceZ=[this](const FVector& P)
    {
        return ActiveGround(P)+FMath::Max(0.,double(Depth(P,LayoutMode))*.1);
    };
    FVector Prev=Origin;
    for (double D=StepCm;D<=MaxDist;D+=StepCm)
    {
        const FVector Cur=Origin+Dir*D;
        if (FMath::Abs(Cur.X)>31300 || FMath::Abs(Cur.Y)>31300)
        {
            ScanStatus=TEXT("OUTSIDE FLOOD SURVEY");
            return;
        }
        if (Bay::Edge(Cur)>1250. && Cur.Z<9200.)
        {
            ScanStatus=TEXT("OBSTRUCTED (BUILDING)");
            return;
        }
        // Reject building/prop/parked-car obstructions before reading street depth.
        if (Motion && (Motion->Blocked(Cur,Cur.Z-ActiveGround(Cur)) || Motion->CurbBlocked(Cur,Cur.Z,Cur.Z)))
        {
            ScanStatus=TEXT("OBSTRUCTED (VEHICLE)");
            return;
        }
        const FVector SegDir=Cur-Prev;
        for (const FBox& B:Blocks)
        {
            if (FMath::LineBoxIntersection(B,Prev,Cur,SegDir))
            {
                ScanStatus=TEXT("OBSTRUCTED");
                return;
            }
        }
        if (Cur.Z<=SurfaceZ(Cur))
        {
            FVector Lo=Prev, Hi=Cur;
            for (int K=0;K<8;++K)
            {
                const FVector MidPt=(Lo+Hi)*.5;
                if (MidPt.Z<=SurfaceZ(MidPt)) Hi=MidPt; else Lo=MidPt;
            }
            const FVector Hit=(Lo+Hi)*.5;
            if (FMath::Abs(Hit.X)>31300 || FMath::Abs(Hit.Y)>31300)
            {
                ScanStatus=TEXT("OUTSIDE FLOOD SURVEY");
                return;
            }
            if (Bay::Edge(Hit)>900.)
            {
                ScanStatus=TEXT("SIDEWALK — AIM AT STREET");
                return;
            }
            bScanHit=true;
            ScanRaisedMm=Depth(Hit,0);
            ScanLevelMm=Depth(Hit,1);
            ScanDistM=float(FVector::Dist(Origin,Hit)*.01);
            return;
        }
        Prev=Cur;
    }
    ScanStatus=TEXT("NO STREET IN RANGE");
}
void ASurveyWalker::AddStreetBox(const FBox& B)
{
    auto A=Bay::Cell(B.Min), Z=Bay::Cell(B.Max);
    for(int I=A.X;I<=Z.X;I++) for(int J=A.Y;J<=Z.Y;J++)
        StreetCells.FindOrAdd(FIntPoint(I,J)).Add(B);
}
bool ASurveyWalker::StreetBlocked(FVector P,double Bottom,double Top) const
{
    if(Motion && Motion->CurbBlocked(P,Bottom,Top)) return true;
    if(const auto* Boxes=StreetCells.Find(Bay::Cell(P)))
        for(const FBox& B:*Boxes)
            if(B.IsInsideOrOnXY(P) && Top>=B.Min.Z && Bottom<=B.Max.Z) return true;
    return false;
}
void ASurveyWalker::ChooseRoute(int Index)
{
    RouteChoice=(Index+Roads::HubCount)%Roads::HubCount;
    StopRoute.Build(Roads::StopNode(MapStop()),true);
}
bool ASurveyWalker::FlightBlocked(const FVector& P) const
{
    if (Districts::Radius(P)>Districts::Limit) return true;
    if (Motion && Motion->Blocked(P,P.Z-ActiveGround(P))) return true;
    if (StreetBlocked(P,P.Z-40.,P.Z+40.)) return true;
    if (P.Z>22000. || P.Z<ActiveGround(P)+210.) return true;
    if (FMath::Abs(P.Y)<42000 && P.X>=4800. && P.X<=5400. && P.Z>=740. && P.Z<=1220.) return true;
    if (Court::Inside(P))
        return Court::Obstructed(CourtObstacles,P,40);
    if (Bay::Edge(P)>1200 && P.Z<ActiveGround(P)+18000.) return true;

    return false;
}
bool ASurveyWalker::CanLandAt(const FVector& P) const
{
    if (FMath::Abs(P.Y)<42000 && P.X>=4800. && P.X<=5400. && P.Z>740.) return false;
    if(StreetBlocked(P,ActiveGround(P),P.Z+40.)) return false;
    if(Court::Inside(P) && Court::ShaftBlocked(CourtObstacles,P,P.Z)) return false;
    FVector Floor(P.X,P.Y,ActiveGround(P));
    return !Blocked(Floor);
}
void ASurveyWalker::SetDroneVisibility(bool Airborne)
{
    for (auto& W:RoadMeshes) if (auto* C=W.Get())
    {
        C->SetWorldPositionOffsetDisableDistance(Airborne?24000:12500);
        C->SetCullDistance(Airborne?36000.f:25500.f);
    }
    for (auto& W:TrimMeshes) if (auto* C=W.Get())
        C->SetCullDistance(Airborne?30000.f:23800.f);
    for (auto& W:PropMeshes) if (auto* C=W.Get())
        C->SetCullDistance(Airborne?18000.f:11500.f);
}
void ASurveyWalker::ToggleDrone()
{
    if (!bDroneMode)
    {
        FVector Launch=GetActorLocation()+FVector(0,0,424);
        if(StreetBlocked(Launch,ActiveGround(Launch),Launch.Z+40.) || (Court::Inside(Launch) && Court::ShaftBlocked(CourtObstacles,Launch,Launch.Z)))
        {
            SetStatusHint(TEXT("Move clear of the canopy to launch."));
            return;
        }
        if (FlightBlocked(Launch)) Launch.Z=FMath::Max(Launch.Z,1260.);
        if (FlightBlocked(Launch)) return;
        bDroneMode=true;
        VelocityXY=FVector::ZeroVector;
        DroneVertVel=0;
        JumpZ=JumpSpeed=Progress=0;
        ActiveHoldId=EInteractId::None;
        FocusedTarget=EInteractId::None;
        SetDroneVisibility(true);
        SetActorLocation(Launch);
        PlayCue(EMissionCue::Pickup);
        SetStatusHint(TEXT("Drone airborne. Use Space to climb and C to descend."));
    }
    else
    {
        const FVector Here=GetActorLocation();
        if (!CanLandAt(Here))
        {
            SetStatusHint(TEXT("Unsafe landing zone — move over open street or press Home."));
            PlayCue(EMissionCue::RelayError);
            return;
        }
        bDroneMode=false;
        VelocityXY=FVector::ZeroVector;
        DroneVertVel=0;
        JumpZ=JumpSpeed=0;
        SetDroneVisibility(false);
        SetActorLocation(FVector(Here.X,Here.Y,ActiveGround(Here)));
        PlayCue(EMissionCue::Pickup);
        SetStatusHint(TEXT("Drone landed."));
    }
}
void ASurveyWalker::UpdateFlashlight()
{
    if (!Flashlight) return;
    Flashlight->SetVisibility(bFlashlightOn,false);
    if (!bFlashlightOn) return;
    const FRotator View=Controller ? Controller->GetControlRotation() : GetActorRotation();
    const FVector Offset=View.RotateVector(FVector(18.f,12.f,-12.f));
    Flashlight->SetWorldLocationAndRotation(GetActorLocation()+FVector(0,0,174)+Offset,View);
}
void ASurveyWalker::UpdateMissionAmbient(float Dt)
{
    if (RelayGlow)
    {
        if (Mission.Relay==SignalLost::RelayState::Offline)
            RelayGlow->SetIntensity(13.f+4.f*FMath::Sin(StormTime*2.1f));
        else if (Mission.Relay==SignalLost::RelayState::FuseInstalled)
            RelayGlow->SetIntensity(14.f+4.5f*FMath::Sin(StormTime*3.4f));
        else
            RelayGlow->SetIntensity(15.f);
    }
    if (HarborGlow)
    {
        const bool Active=!Mission.AnomalyInspected && Mission.Relay==SignalLost::RelayState::Online && Mission.IsGaugeLogged(SignalLost::GaugeWest);
        if (Active)
            HarborGlow->SetIntensity(14.f+5.5f*FMath::Sin(StormTime*2.6f));
        else if (Mission.AnomalyInspected)
            HarborGlow->SetIntensity(14.f);
        else
            HarborGlow->SetIntensity(10.f);
    }
}
void ASurveyWalker::PlayCue(EMissionCue Cue)
{
    if (!CueAudio || !GEngine || !GetWorld()->GetAudioDeviceRaw() || Profile || FleetCapture || PropCapture || MissionCapture || ArchitectureCapture || TrafficCapture)
        return;
    constexpr int32 Rate=22050;
    float Dur=0.1f, Gain=0.07f;
    switch (Cue)
    {
    case EMissionCue::SwitchClick: Dur=.044f; Gain=Front.Open() && !Front.Title?.23f:.122f; break;
    case EMissionCue::Shutter: Dur=.145f; Gain=.16f; break;
    case EMissionCue::StampPress: Dur=.19f; Gain=.24f; break;
    case EMissionCue::ShopBell: Dur=.53f; Gain=.105f; break;
    case EMissionCue::Workshop: Dur=.47f; Gain=.13f; break;
    case EMissionCue::Kick: Dur=.205f; Gain=.27f; break;
    case EMissionCue::Bounce: Dur=.138f; Gain=.083f; break;
    case EMissionCue::Post: Dur=.29f; Gain=.13f; break;
    case EMissionCue::Net: Dur=.23f; Gain=.092f; break;
    case EMissionCue::DoorLatch: Dur=.12f; Gain=.14f; break;
    case EMissionCue::DoorClose: Dur=.31f; Gain=.21f; break;
    case EMissionCue::RadioBeep:    Dur=0.12f; Gain=0.055f; break;
    case EMissionCue::Pickup:       Dur=0.09f; Gain=0.08f;  break;
    case EMissionCue::GaugeLog:     Dur=0.14f; Gain=0.075f; break;
    case EMissionCue::RelaySwitch:  Dur=0.045f;Gain=0.075f; break;
    case EMissionCue::RelayError:   Dur=0.22f; Gain=0.075f; break;
    case EMissionCue::RelayOnline:  Dur=0.45f; Gain=0.085f; break;
    case EMissionCue::DispatchSent: Dur=0.38f; Gain=0.08f;  break;
    }
    const int32 Samples=FMath::Max(1,FMath::RoundToInt(Dur*Rate));
    TArray<int16> Pcm;
    Pcm.SetNumUninitialized(Samples);
    uint32 Noise=0x9E3779B9u+uint32(Cue)*7919u;
    auto Rand=[&](){ Noise=Noise*1664525u+1013904223u; return (float(Noise&0xFFFFu)/32767.5f)-1.f; };
    for (int32 i=0;i<Samples;++i)
    {
        const float T=float(i)/Rate;
        const float U=float(i)/Samples;
        float Sig=0.f, Env=1.f;
        switch (Cue)
        {
        case EMissionCue::SwitchClick:
        case EMissionCue::Shutter:
        case EMissionCue::StampPress:
        {
            // A switch, two shutter curtains or a rubber stamp hitting paper.
            // Keep a quiet tactile response independent of simulation time.
            const bool Press=Cue==EMissionCue::StampPress;
            const bool Click=Cue==EMissionCue::SwitchClick;
            const float Delay=Click?.009f:Press?.076f:.059f;
            const float Tail=FMath::Max(T-Delay,0.f);
            const float Decay=Press?41.f:Click?143.f:92.f;
            const float Hit=FMath::Exp(-Decay*T)*FMath::Min(1.f,1900.f*T);
            const float Release=FMath::Exp(-1.5f*Decay*Tail)*FMath::Min(1.f,2400.f*Tail);
            const float W=2.f*PI*(Press?163.f:Click?904.f:390.f);
            Sig=.58f*Hit*FMath::Sin(W*T)+.23f*Release*FMath::Sin(W*1.68f*Tail);
            Sig+=Rand()*(Click?.38f:.63f)*(Hit*Hit+.92f*Release);
            Env=1.f-U*U;
            break;
        }
        case EMissionCue::Kick:
        case EMissionCue::Bounce:
        {
            const float Shell=2.f*PI*T*(96.f+37.f*FMath::Exp(-34.f*T));
            Sig=(.86f*FMath::Sin(Shell)+.26f*FMath::Sin(2.39f*Shell))*FMath::Exp(-23.f*T);
            Sig+=Rand()*(Cue==EMissionCue::Kick?.67f:.31f)*FMath::Exp(-111.f*T);
            Env=FMath::Min(1.f,T*800.f)*(1.f-U*U);
            break;
        }
        case EMissionCue::Post:
        {
            const float W=1136.f*T;
            Sig=(.38f*FMath::Sin(W)+.4f*FMath::Sin(5.42f*W)+.21f*FMath::Sin(12.87f*W))*FMath::Exp(-15.f*T);
            Sig+=Rand()*.6f*FMath::Exp(-102*T);
            break;
        }
        case EMissionCue::Net:
            Sig=Rand()*(.34f+.30f*FMath::Sin(165.f*T)+.21f*FMath::Sin(439.f*T))*FMath::Exp(-11.f*T);
            Env=FMath::Min(1.f,T*180.f)*(1.f-U*U);
            break;
        case EMissionCue::ShopBell:
        case EMissionCue::Workshop:
        {
            // A hinged bell or a socket falling into a metal tray. Slightly
            // inharmonic resonances trail the initial clapper impact.
            const bool Metal=Cue==EMissionCue::Workshop;
            const float W=(Metal?518.f:1480.f)*T*2.f*PI;
            const float Impact=Metal?.118f:.064f;
            const float Ring=FMath::Exp(-(Metal?17.f:9.f)*T);
            const float Bounce=T>Impact?FMath::Exp(-39.f*(T-Impact)):0.f;
            Sig=(.38f*FMath::Sin(W)+.26f*FMath::Sin(2.36f*W)+.21f*FMath::Sin(3.27f*W))*(Ring+.37f*Bounce);
            Sig+=Rand()*(Metal?.52f:.14f)*(FMath::Exp(-138.f*T)+Bounce);
            Env=FMath::Min(1.f,T*740.f)*(1.f-U*U);
            break;
        }
        case EMissionCue::DoorLatch:
        case EMissionCue::DoorClose:
        {
            // Two short latch impacts followed by the damped panel thump.
            const bool Closing=Cue==EMissionCue::DoorClose;
            const float Knock=FMath::Max(0.f,T-(Closing?.014f:.039f));
            Sig=Rand()*(.46f*FMath::Exp(-200*T)+(Knock>0?.39f*FMath::Exp(-140*Knock):0.f));
            Sig+=.30f*FMath::Sin(3180*T)*FMath::Exp(-92*T);
            if(Closing) Sig+=(.83f*FMath::Sin(441*Knock)+.25f*FMath::Sin(762*Knock))*FMath::Exp(-20*Knock);
            break;
        }
        case EMissionCue::RadioBeep:
            Sig=FMath::Sin(2.f*PI*(U<0.45f?1120.f:880.f)*T)+0.18f*Rand();
            Env=FMath::Sin(U*PI)*0.9f;
            break;
        case EMissionCue::Pickup:
            Sig=FMath::Sin(2.f*PI*(320.f+240.f*U)*T)+0.12f*Rand()*(1.f-U);
            Env=FMath::Exp(-U*4.5f)*FMath::Min(1.f,U*18.f);
            break;
        case EMissionCue::GaugeLog:
            Sig=FMath::Sin(2.f*PI*(U<0.5f?660.f:990.f)*T);
            Env=FMath::Min(1.f,U*16.f)*FMath::Exp(-U*2.6f);
            break;
        case EMissionCue::RelaySwitch:
            Sig=FMath::Sin(2.f*PI*210.f*T)+0.45f*Rand();
            Env=FMath::Exp(-U*7.f);
            break;
        case EMissionCue::RelayError:
            Sig=FMath::Sin(2.f*PI*145.f*T)+0.25f*FMath::Sin(2.f*PI*290.f*T);
            Env=(U<0.42f || (U>0.55f && U<0.95f))?FMath::Exp(-FMath::Fmod(U,0.5f)*3.5f):0.f;
            break;
        case EMissionCue::RelayOnline:
            Sig=0.5f*FMath::Sin(2.f*PI*220.f*T)+0.3f*FMath::Sin(2.f*PI*330.f*T)+0.2f*FMath::Sin(2.f*PI*440.f*T);
            Env=FMath::Min(1.f,U*5.f)*(1.f-U*0.75f);
            break;
        case EMissionCue::DispatchSent:
            Sig=FMath::Sin(2.f*PI*(U<0.45f?523.25f:783.99f)*T)+0.15f*FMath::Sin(2.f*PI*1046.5f*T);
            Env=FMath::Min(1.f,U*12.f)*FMath::Exp(-U*2.8f);
            break;
        }
        Pcm[i]=int16(FMath::Clamp(Sig*Env*Gain,-0.95f,0.95f)*32767.f);
    }
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=Dur;
    Wave->bLooping=false;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()),Pcm.Num()*sizeof(int16));
    CueAudio->Stop();
    CueAudio->SetSound(Wave);
    CueAudio->Play();
    CueTimer=Dur+0.05f;
}
void ASurveyWalker::InitInteractables()
{
    Interactables.Reset();
    auto Add=[this](EInteractId Id, FVector Loc, float Range, float MinDot, bool bHold, bool bActive)
    {
        Loc.Z=Bay::Ground(Loc);
        Interactables.Add({Id, Loc, Range, MinDot, bHold, bActive});
    };
    Add(EInteractId::GaugeEast,      Bay::Sites[0],     450.f, -1.f,  true,  true);
    Add(EInteractId::GaugeWest,      Bay::Sites[1],     450.f, -1.f,  true,  true);
    Add(EInteractId::GaugeHarbor,    Bay::Sites[2],     450.f, -1.f,  true,  true);
    Add(EInteractId::SpareFuse,      Bay::SpareFusePos, 280.f, 0.35f, false, true);
    Add(EInteractId::WestRelay,      Bay::WestRelayPos, 280.f, 0.35f, false, true);
    Add(EInteractId::HarborTerminal, Bay::HarborTermPos,280.f, 0.35f, false, true);
}
void ASurveyWalker::BuildMissionProps()
{
    if (PropRoot) return;
    UWorld* World=GetWorld();
    if (!World) return;
    PropRoot=World->SpawnActor<AActor>(AActor::StaticClass(),FVector::ZeroVector,FRotator::ZeroRotator);
    if (!PropRoot) return;
    auto* Root=NewObject<USceneComponent>(PropRoot,TEXT("MissionPropRoot"));
    PropRoot->SetRootComponent(Root);
    Root->RegisterComponent();

    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Cyl=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UMaterialInterface* BaseMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

    auto MakeMat=[this,BaseMat](const FLinearColor& Color) -> UMaterialInstanceDynamic*
    {
        if (!BaseMat) return nullptr;
        auto* M=UMaterialInstanceDynamic::Create(BaseMat,this);
        if (M) M->SetVectorParameterValue(TEXT("Color"),Color);
        return M;
    };
    auto AddBox=[&](UStaticMesh* Mesh,const FVector& Pos,const FRotator& Rot,const FVector& SizeCm,UMaterialInterface* Mat) -> UStaticMeshComponent*
    {
        if (!Mesh) return nullptr;
        auto* C=NewObject<UStaticMeshComponent>(PropRoot);
        C->SetStaticMesh(Mesh);
        if (Mat) C->SetMaterial(0,Mat);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        C->SetCullDistance(18000.f);
        C->SetupAttachment(Root);
        C->SetWorldLocationAndRotation(Pos,Rot);
        C->SetWorldScale3D(SizeCm/100.f);
        C->RegisterComponent();
        return C;
    };
    auto AddLabel=[&](const FString& Str,const FVector& Pos,const FRotator& Rot,float Size,const FColor& Color) -> UTextRenderComponent*
    {
        auto* T=NewObject<UTextRenderComponent>(PropRoot);
        T->SetupAttachment(Root);
        T->SetWorldLocationAndRotation(Pos,Rot);
        T->SetHorizontalAlignment(EHTA_Center);
        T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(Size);
        T->SetTextRenderColor(Color);
        T->SetText(FText::FromString(Str));
        T->SetCullDistance(12000.f);
        T->RegisterComponent();
        return T;
    };
    auto AddGlow=[&](const FVector& Pos,const FLinearColor& Color,float Intensity,float Radius) -> UPointLightComponent*
    {
        auto* L=NewObject<UPointLightComponent>(PropRoot);
        L->SetupAttachment(Root);
        L->SetWorldLocation(Pos);
        L->SetLightColor(Color);
        L->SetIntensity(Intensity);
        L->SetAttenuationRadius(Radius);
        L->SetCastShadows(false);
        L->SetSpecularScale(0.12f);
        L->RegisterComponent();
        return L;
    };

    // Immutable boxes share one draw per fixture. Use local transforms
    // so distant cabinets retain their own bounds and cull independently.
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BayCity_04/Materials/M_Fixture.M_Fixture"));
    TMap<FVector,UInstancedStaticMeshComponent*> Frames;
    auto AddFrame=[&](const FVector& Origin,const FVector& Offset,const FVector& Size,const FLinearColor& Color)
    {
        if(!Cube || !Paint)
        {
            AddBox(Cube,Origin+Offset,FRotator::ZeroRotator,Size,MakeMat(Color));
            return;
        }
        auto*& Fixture=Frames.FindOrAdd(Origin);
        if(!Fixture)
        {
            Fixture=NewObject<UInstancedStaticMeshComponent>(PropRoot);
            Fixture->SetupAttachment(Root);
            Fixture->SetRelativeLocation(Origin);
            Fixture->SetStaticMesh(Cube);
            Fixture->SetMaterial(0,Paint);
            Fixture->SetNumCustomDataFloats(3);
            Fixture->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Fixture->SetCanEverAffectNavigation(false);
            Fixture->SetCastShadow(false);
            Fixture->SetCullDistances(0,18000);
        }
        const int Index=Fixture->AddInstance(FTransform(FQuat::Identity,Offset,Size/100.));
        Fixture->SetCustomDataValue(Index,0,Color.R);
        Fixture->SetCustomDataValue(Index,1,Color.G);
        Fixture->SetCustomDataValue(Index,2,Color.B);
    };
    const FLinearColor DarkSteel(0.055f,0.068f,0.082f);
    const FLinearColor TrimSteel(0.11f,0.13f,0.155f);
    const FLinearColor RecessMat(0.015f,0.02f,0.028f);
    auto* PostMat=MakeMat(TrimSteel);
    auto* FuseMat=MakeMat(FLinearColor(1.f,0.68f,0.14f));
    const FLinearColor BrassMat(0.55f,0.40f,0.14f);
    const FLinearColor EastAccent(0.95f,0.52f,0.08f);
    const FLinearColor WestAccent(0.14f,0.72f,0.95f);
    const FLinearColor HarborAccent(0.14f,0.88f,0.62f);
    RelayLampMat=MakeMat(FLinearColor(1.f,0.45f,0.08f));
    HarborLampMat=MakeMat(FLinearColor(0.75f,0.25f,0.14f));
    for (int G=0;G<3;++G) GaugeDotMats[G]=MakeMat(FLinearColor(1.f,0.55f,0.08f));
    for (int C=0;C<4;++C) RelayLedMats[C]=MakeMat(FLinearColor(0.08f,0.11f,0.14f));

    // 1) East Market maintenance cabinet + removable spare fuse (faces south: -X).
    {
        const FVector Base(Bay::SpareFusePos.X,Bay::SpareFusePos.Y,Bay::Ground(Bay::SpareFusePos));
        AddFrame(Base,FVector(0,0,10),FVector(44,96,20),TrimSteel);
        AddFrame(Base,FVector(0,0,82),FVector(40,88,128),DarkSteel);
        AddFrame(Base,FVector(-12,0,149),FVector(58,98,8),TrimSteel);
        AddFrame(Base,FVector(-19,0,98),FVector(6,54,48),RecessMat);
        // Brass bay frame + door seam line for grounded industrial detail.
        AddFrame(Base,FVector(-20,0,123),FVector(4,58,3),BrassMat);
        AddFrame(Base,FVector(-20,0,73),FVector(4,58,3),BrassMat);
        AddFrame(Base,FVector(-20.5,0,46),FVector(2,2,46),RecessMat);
        // Removable spare fuse inside the recessed bay.
        SpareFuseMesh=AddBox(Cyl,Base+FVector(-21,0,98),FRotator(0,0,90),FVector(12,12,34),FuseMat);
        FuseLabel=AddLabel(TEXT("MAINT / FUSE"),Base+FVector(-23,0,132),FRotator(0,180,0),13.f,FColor(255,190,70));
        FuseGlow=AddGlow(Base+FVector(-42,0,106),FLinearColor(1.f,0.66f,0.16f),12.f,220.f);
        Blocks.Emplace(FVector(Base.X-26,Base.Y-50,-500),FVector(Base.X+26,Base.Y+50,900));
    }

    // 2) West Station communications relay cabinet (faces north: +X).
    {
        const FVector Base(Bay::WestRelayPos.X,Bay::WestRelayPos.Y,Bay::Ground(Bay::WestRelayPos));
        AddFrame(Base,FVector(0,0,12),FVector(52,110,24),TrimSteel);
        AddFrame(Base,FVector(0,0,102),FVector(48,104,160),DarkSteel);
        AddFrame(Base,FVector(10,0,185),FVector(64,114,9),TrimSteel);
        AddBox(Cyl,Base+FVector(0,56,96),FRotator::ZeroRotator,FVector(8,8,170),PostMat);
        AddBox(Cube,Base+FVector(24,0,148),FRotator::ZeroRotator,FVector(6,74,10),RelayLampMat);
        AddFrame(Base,FVector(24,0,100),FVector(6,68,54),RecessMat);
        // Live 4-circuit LED indicator strip mirroring A-D left-to-right when facing the cabinet.
        for (int C=0;C<4;++C)
            AddBox(Cube,Base+FVector(25.5,24-C*16,64),FRotator::ZeroRotator,FVector(3,10,7),RelayLedMats[C]);
        AddFrame(Base,FVector(24.5,0,38),FVector(2,2,28),RecessMat);
        RelayLabel=AddLabel(TEXT("RELAY 04\nOFFLINE"),Base+FVector(27,0,118),FRotator(0,0,0),11.5f,FColor(255,165,65));
        RelayGlow=AddGlow(Base+FVector(48,0,144),FLinearColor(1.f,0.45f,0.08f),14.f,260.f);
        Blocks.Emplace(FVector(Base.X-28,Base.Y-58,-500),FVector(Base.X+28,Base.Y+58,900));
    }

    // 3) Harbor Exchange service terminal (faces south: -X).
    {
        const FVector Base(Bay::HarborTermPos.X,Bay::HarborTermPos.Y,Bay::Ground(Bay::HarborTermPos));
        AddFrame(Base,FVector(0,0,12),FVector(42,70,24),TrimSteel);
        AddFrame(Base,FVector(0,0,84),FVector(36,60,128),DarkSteel);
        AddFrame(Base,FVector(-8,0,152),FVector(54,72,7),TrimSteel);
        AddBox(Cyl,Base+FVector(6,22,174),FRotator::ZeroRotator,FVector(4,4,42),PostMat);
        AddFrame(Base,FVector(-18,0,112),FVector(5,44,32),RecessMat);
        AddBox(Cube,Base+FVector(-19,0,136),FRotator::ZeroRotator,FVector(5,48,7),HarborLampMat);
        HarborLabel=AddLabel(TEXT("HARBOR TERM\nSTANDBY"),Base+FVector(-22,0,90),FRotator(0,180,0),7.2f,FColor(120,210,255));
        HarborGlow=AddGlow(Base+FVector(-42,0,134),FLinearColor(0.75f,0.25f,0.14f),14.f,260.f);
        Blocks.Emplace(FVector(Base.X-24,Base.Y-38,-500),FVector(Base.X+24,Base.Y+38,900));
    }

    // 4) Distinct gauge housing silhouettes, collars, status beacons & opaque EM-01 / WS-02 / HE-03 plaques.
    const FLinearColor GaugeAccents[]={EastAccent,WestAccent,HarborAccent};
    const FColor GaugeTextColors[]={FColor(255,186,80),FColor(95,218,255),FColor(85,248,195)};
    for (int G=0;G<SignalLost::GaugeCount;++G)
    {
        const FVector Site(Bay::Sites[G].X,Bay::Sites[G].Y,Bay::Ground(Bay::Sites[G]));
        // Collar sits flush on top of the gauge housing cap.
        AddFrame(Site,FVector(0,0,185),FVector(40,40,8),GaugeAccents[G]);
        if (G==SignalLost::GaugeEast)
        {
            // EM-01: overhanging rain hood + twin amber side fins.
            AddFrame(Site,FVector(0,0,191),FVector(50,50,4),TrimSteel);
            AddFrame(Site,FVector(-21,0,168),FVector(4,34,20),EastAccent);
            AddFrame(Site,FVector(21,0,168),FVector(4,34,20),EastAccent);
        }
        else if (G==SignalLost::GaugeWest)
        {
            // WS-02: transit telemetry mast rod + vertical cyan indicator bars.
            AddBox(Cyl,Site+FVector(28,0,260),FRotator::ZeroRotator,FVector(4,4,56),PostMat);
            AddFrame(Site,FVector(-21,0,152),FVector(5,8,44),WestAccent);
            AddFrame(Site,FVector(21,0,152),FVector(5,8,44),WestAccent);
        }
        else
        {
            // HE-03: wider flanged base bumper + reinforced collar trim.
            AddFrame(Site,FVector(0,0,10),FVector(52,52,18),DarkSteel);
            AddFrame(Site,FVector(0,0,19),FVector(54,54,4),HarborAccent);
            AddFrame(Site,FVector(0,0,185),FVector(48,48,6),TrimSteel);
        }
        // Thick wrap-around sign plate clears the gauge pole so text never intersects it.
        AddFrame(Site,FVector(0,0,220),FVector(80,18,28),DarkSteel);
        AddFrame(Site,FVector(0,0,235),FVector(82,20,3),GaugeAccents[G]);
        // Live logged status beacon (amber unlogged -> emerald logged).
        AddBox(Cube,Site+FVector(0,0,240),FRotator::ZeroRotator,FVector(20,20,6),GaugeDotMats[G]);
        const FString Code=UTF8_TO_TCHAR(SignalLost::GaugeCodes[G]);
        AddLabel(Code,Site+FVector(0,-10.5,220),FRotator(0,-90,0),17.f,GaugeTextColors[G]);
        AddLabel(Code,Site+FVector(0,10.5,220),FRotator(0,90,0),17.f,GaugeTextColors[G]);
    }
    int Pieces=0;
    for(const auto& Entry:Frames)
    {
        Entry.Value->RegisterComponent();
        Pieces+=Entry.Value->GetInstanceCount();
    }
    UE_LOG(LogTemp,Display,TEXT("LUCID BATCH fixtures=%d boxes=%d"),Frames.Num(),Pieces);
}
void ASurveyWalker::SyncMissionVisuals()
{
    const bool HasFuse=!Mission.FuseEverCollected;
    if (SpareFuseMesh) SpareFuseMesh->SetVisibility(HasFuse,false);
    if (FuseGlow) FuseGlow->SetIntensity(HasFuse?12.f:2.f);
    if (FuseLabel)
    {
        FuseLabel->SetText(FText::FromString(HasFuse?TEXT("MAINT / FUSE"):TEXT("MAINT / EMPTY")));
        FuseLabel->SetTextRenderColor(HasFuse?FColor(255,190,70):FColor(150,170,185));
    }

    if (RelayGlow && RelayLampMat)
    {
        FLinearColor C(1.f,0.45f,0.08f);
        FString Tag=TEXT("RELAY 04\nOFFLINE");
        FColor TC(255,165,65);
        if (Mission.Relay==SignalLost::RelayState::FuseInstalled)
        {
            C=FLinearColor(0.18f,0.78f,1.f);
            Tag=TEXT("RELAY 04\nFUSED");
            TC=FColor(90,215,255);
        }
        else if (Mission.Relay==SignalLost::RelayState::Online)
        {
            C=FLinearColor(0.15f,1.f,0.58f);
            Tag=TEXT("RELAY 04\nONLINE");
            TC=FColor(75,255,165);
        }
        RelayGlow->SetLightColor(C);
        RelayGlow->SetIntensity(14.f);
        RelayLampMat->SetVectorParameterValue(TEXT("Color"),C);
        if (RelayLabel) { RelayLabel->SetText(FText::FromString(Tag)); RelayLabel->SetTextRenderColor(TC); }
    }

    if (HarborGlow && HarborLampMat)
    {
        FLinearColor C(0.75f,0.25f,0.14f);
        FString Tag=TEXT("HARBOR TERM\nOFFLINE");
        FColor TC(255,150,110);
        if (Mission.AnomalyInspected)
        {
            C=FLinearColor(0.15f,1.f,0.58f);
            Tag=Mission.Decision!=SignalLost::DispatchPriority::None
                ? TEXT("HARBOR TERM\nDISPATCHED")
                : TEXT("HARBOR TERM\nLOG SAVED");
            TC=FColor(75,255,165);
        }
        else if (Mission.Relay==SignalLost::RelayState::Online && Mission.IsGaugeLogged(SignalLost::GaugeWest))
        {
            C=FLinearColor(0.18f,0.85f,1.f);
            Tag=TEXT("HARBOR TERM\nACTIVE");
            TC=FColor(90,220,255);
        }
        HarborGlow->SetLightColor(C);
        HarborLampMat->SetVectorParameterValue(TEXT("Color"),C);
        if (HarborLabel) { HarborLabel->SetText(FText::FromString(Tag)); HarborLabel->SetTextRenderColor(TC); }
    }
    for (int G=0;G<SignalLost::GaugeCount;++G)
    {
        if (GaugeDotMats[G])
            GaugeDotMats[G]->SetVectorParameterValue(TEXT("Color"),
                Mission.IsGaugeLogged(G)?FLinearColor(0.15f,1.f,0.58f):FLinearColor(1.f,0.55f,0.08f));
    }
    for (int C=0;C<4;++C)
    {
        if (RelayLedMats[C])
            RelayLedMats[C]->SetVectorParameterValue(TEXT("Color"),
                Mission.IsCircuitOn(C)?FLinearColor(0.15f,1.f,0.58f):FLinearColor(0.08f,0.11f,0.14f));
    }
}
bool ASurveyWalker::IsInteractableEligible(EInteractId Id) const
{
    switch (Id)
    {
    case EInteractId::GaugeEast:      return !Mission.IsGaugeLogged(SignalLost::GaugeEast);
    case EInteractId::GaugeWest:      return !Mission.IsGaugeLogged(SignalLost::GaugeWest);
    case EInteractId::GaugeHarbor:    return !Mission.IsGaugeLogged(SignalLost::GaugeHarbor);
    case EInteractId::SpareFuse:      return !Mission.FuseEverCollected;
    case EInteractId::WestRelay:      return true;
    case EInteractId::HarborTerminal: return true;
    default: return false;
    }
}
bool ASurveyWalker::HasLineOfSight(const FVector& Start, const FVector& End) const
{
    const FVector Dir=End-Start;
    if (Dir.IsNearlyZero()) return true;
    if(Motion)
    {
        const int Steps=FMath::Max(1,FMath::CeilToInt(Dir.Size()/35.));
        for(int I=1;I<=Steps;I++)
        {
            FVector P=Start+Dir*(double(I)/Steps);
            if(Motion->CurbBlocked(P,P.Z,P.Z)) return false;
        }
    }
    for (const FBox& B:Blocks)
    {
        // Skip the target's own footprint box so it never self-occludes.
        if (B.IsInsideOrOnXY(End)) continue;
        if (FMath::LineBoxIntersection(B, Start, End, Dir)) return false;
    }
    return true;
}
bool ASurveyWalker::PhotoSightline(FVector Eye,FVector Sign) const
{
    if(!HasLineOfSight(Eye,Sign)) return false;
    // End the trace in front of the fascia guard. Check exact pole bounds
    // in the few street cells between the lens and the subject.
    const FVector To=Sign+(Eye-Sign).GetSafeNormal()*24.;
    const FBox Span(Eye.ComponentMin(To),Eye.ComponentMax(To));
    const auto Min=Bay::Cell(Span.Min),Max=Bay::Cell(Span.Max);
    for(int I=Min.X;I<=Max.X;++I) for(int J=Min.Y;J<=Max.Y;++J)
        if(const auto* Boxes=StreetCells.Find(FIntPoint(I,J)))
            for(const FBox& Box:*Boxes)
                if(FMath::LineBoxIntersection(Box,Eye,To,To-Eye)) return false;
    // A single fleet pass per framed shot. Use oriented bodies rather than
    // the padded player collision boxes, which can hide a sign above a car.
    if(!Motion) return true;
    const FBox Area=Span.ExpandBy(600.);
    for(const auto& Car:Motion->Flow.Cars)
    {
        const FVector P(Car.X(),Car.Y(),0);
        if(!Area.IsInsideOrOnXY(P)) continue;
        const double Base=ActiveGround(P);
        auto Local=[&](FVector Q) { return FVector(Car.Body.Ahead(Q.X,Q.Y),Car.Body.Side(Q.X,Q.Y),Q.Z-Base); };
        const FVector A=Local(Eye),B=Local(To);
        const FBox Vehicle(FVector(-Car.Half(),-Car.Width(),0),FVector(Car.Half(),Car.Width(),Fleet::Models[Car.Model].Height));
        if(FMath::LineBoxIntersection(Vehicle,A,B,B-A)) return false;
    }
    return true;
}
EInteractId ASurveyWalker::FindBestInteractable() const
{
    const FVector Here=GetActorLocation();
    const FVector Eye=GetActorLocation()+FVector(0,0,bDroneMode?0.:174.);
    const FVector Aim=Controller ? Controller->GetControlRotation().Vector() : GetActorForwardVector();
    EInteractId BestId=EInteractId::None;
    double BestDistSq=TNumericLimits<double>::Max();
    for (const FInteractable& Item:Interactables)
    {
        if (!Item.bActive || !IsInteractableEligible(Item.Id)) continue;
        if (FMath::Abs(Item.Location.Z-Here.Z)>220.) continue;
        const double DistSq=FVector::DistSquared2D(Here,Item.Location);
        if (DistSq>FMath::Square(double(Item.Range))) continue;
        const FVector AimTarget=Item.Location+FVector(0,0,120);
        if (Item.MinDot>-0.99f)
        {
            const float Dot=FVector::DotProduct(Aim,(AimTarget-Eye).GetSafeNormal());
            if (Dot<Item.MinDot) continue;
        }
        if (!HasLineOfSight(Eye,AimTarget)) continue;
        if (DistSq<BestDistSq || (FMath::IsNearlyEqual(DistSq,BestDistSq) && uint8(Item.Id)<uint8(BestId)))
        {
            BestDistSq=DistSq;
            BestId=Item.Id;
        }
    }
    return BestId;
}
void ASurveyWalker::SetStatusHint(const FString& Text, float Duration)
{
    StatusHint=Text;
    StatusHintTimer=Duration;
}
void ASurveyWalker::ClearRadioDisplay()
{
    ActiveRadio=SignalLost::RadioId::None;
    RadioTimer=0.f;
    RadioDuration=0.f;
}
void ASurveyWalker::UpdateRadio(float Dt)
{
    if (ActiveRadio!=SignalLost::RadioId::None)
    {
        RadioTimer-=Dt;
        if (RadioTimer<=0.f) ClearRadioDisplay();
    }
    if (ActiveRadio==SignalLost::RadioId::None && Mission.HasRadio())
    {
        ActiveRadio=Mission.PopRadio();
        const SignalLost::RadioLine& Line=SignalLost::GetRadioLine(ActiveRadio);
        const int32 Len=FCStringAnsi::Strlen(Line.Text);
        RadioDuration=FMath::Clamp(2.8f+Len*0.042f,3.5f,6.5f);
        RadioTimer=RadioDuration;
        PlayCue(EMissionCue::RadioBeep);
    }
}
void ASurveyWalker::ActivateInteractable(EInteractId Id)
{
    using SignalLost::EventResult;
    switch (Id)
    {
    case EInteractId::SpareFuse:
    {
        const EventResult Res=Mission.CollectFuse();
        if (Res==EventResult::Ok) { SyncMissionVisuals(); PlayCue(EMissionCue::Pickup); SetStatusHint(TEXT("Collected spare relay fuse.")); }
        else if (Res==EventResult::NeedEastGauge) SetStatusHint(TEXT("Log the East Market gauge first."));
        break;
    }
    case EInteractId::WestRelay:
    {
        if (Mission.Relay==SignalLost::RelayState::Offline)
        {
            const EventResult Res=Mission.InstallFuse();
            if (Res==EventResult::Ok)
            {
                SyncMissionVisuals();
                PlayCue(EMissionCue::Pickup);
                RelayFeedback.Reset();
                Modal=EModalState::Relay;
                SetStatusHint(TEXT("Fuse installed. Check the maintenance note."));
            }
            else if (Res==EventResult::NeedFuse)
            {
                SetStatusHint(TEXT("Replacement fuse required."));
            }
        }
        else
        {
            if (Mission.Relay==SignalLost::RelayState::Online && RelayFeedback.IsEmpty())
                RelayFeedback=TEXT("Relay online. Log forwarded to Harbor Exchange.");
            Modal=EModalState::Relay;
        }
        break;
    }
    case EInteractId::HarborTerminal:
    {
        if (!Mission.AnomalyInspected)
        {
            const EventResult Res=Mission.InspectAnomaly();
            if (Res==EventResult::NeedRelayOnline) SetStatusHint(TEXT("Communications offline. Repair the West Station relay first."));
            else if (Res==EventResult::NeedWestGauge) SetStatusHint(TEXT("Log the West Station gauge first."));
            else if (Res==EventResult::Ok)
            {
                SyncMissionVisuals();
                PlayCue(EMissionCue::Pickup);
                Modal=EModalState::HarborLog;
                SetStatusHint(TEXT("Unidentified transmission saved to field notes."));
            }
        }
        else if (Mission.CanOpenReport())
        {
            Modal=EModalState::Dispatch;
        }
        else
        {
            Modal=EModalState::HarborLog;
            SetStatusHint(TEXT("Log all three gauges to send the dispatch report."));
        }
        break;
    }
    default: break;
    }
}
bool ASurveyWalker::Blocked(FVector P) const
{
    if(FreeRoam && !Ride.Aboard())
    {
        for(int I=0;I<Local::Count;++I)
            if(Shops.Ready[I] && FVector::DistSquared2D(P,Shops.Clerk[I])<FMath::Square(64.) &&
               ShopOpen(I) && FVector::DistSquared2D(P,Shops.Clerk[I])<=FVector::DistSquared2D(GetActorLocation(),Shops.Clerk[I]))
                return true;
    }
    // The market platform overlaps live lanes. Check moving cars before lot geometry.
    return (Motion && Motion->Blocked(P)) || StaticBlocked(P);
}
bool ASurveyWalker::StaticBlocked(FVector P) const
{
    if (Southbank::OpenWater(P.X,P.Y)) return true;
    const double Floor=ActiveGround(P);
    if(StreetBlocked(P,Floor-1.,Floor+215.)) return true;
    if (Court::Inside(P)) return Court::Obstructed(CourtObstacles,FVector(P.X,P.Y,ActiveGround(P)+107.),108.);
    if (Districts::Radius(P)>Districts::Limit ||
        (Bay::Edge(P)>1250 && !PrintArcade::Walk(P.X,P.Y))) return true;
    for (const FBox& B:Blocks) if (B.IsInsideOrOnXY(P)) return true;
    return false;
}
void ASurveyWalker::Step(FVector Delta)
{
    FVector P=GetActorLocation();
    Delta.Z=0;
    // Short substeps keep sprinting through a slow frame from skipping a post.
    int N=FMath::Max(1,FMath::CeilToInt(Delta.Size()/16.));
    Delta/=N;
    for (int I=0; I<N; I++)
    {
        FVector Q=P;
        Q.X+=Delta.X;
        if (!Blocked(Q)) P=Q;
        Q=P; Q.Y+=Delta.Y;
        if (!Blocked(Q)) P=Q;
    }
    P.Z=ActiveGround(P)+JumpZ;
    Travel+=FVector::Dist2D(P,GetActorLocation());
    SetActorLocation(P);
}
void ASurveyWalker::CalcCamera(float Dt,FMinimalViewInfo& Out)
{
    const float BaseFOV=ArchitectureCapture?78.f:TrafficCapture?73.f:(bDroneMode?78.f:92.f);
    const float TargetFOV=bScanning?(bDroneMode?32.f:36.f):BaseFOV;
    CurrentFOV=PhaseDCapture?TargetFOV:FMath::FInterpTo(CurrentFOV,TargetFOV,FMath::Max(Dt,.001f),12.f);
    const double Bob=Front.Steady()?0.:1.6*FMath::Sin(.036*Travel);
    Out.Location=GetActorLocation()+(bDroneMode?FVector::ZeroVector:FVector(0,0,174+Bob));
    Out.Rotation=GetControlRotation();
    static const bool MotorReview=FParse::Param(FCommandLine::Get(),TEXT("MotorReview"));
    Out.FOV=MotorReview?57.f:CurrentFOV;
    if(Photo.Active)
    {
        Out.FOV=Photo.Fov;
        Out.Location=GetActorLocation()+FVector(0,0,174);
    }
    if(!FrontCamera(Out))
    {
        ChaseCamera(Dt,Out);
        if(WillowGame.Game.Active()) WillowGame.Camera(Out,LastSize,Front.Steady());
        if(Shops.Chat>=0) CounterView(Out);
#if !UE_BUILD_SHIPPING
        static const bool Artwork=FParse::Param(FCommandLine::Get(),TEXT("GuideReview"));
        if(Artwork && (!WillowGame.Game.Active() || Frame>CityBook::Count*66))
        {
            Out.Location=Front.Eye;
            Out.Rotation=Front.Lens;
            Out.FOV=Front.Fov;
        }
#endif
        // A guide jump or district transfer has no meaningful previous
        // frame. Discard temporal history instead of ghosting another street.
        if(Front.Enabled && (!Front.HasView || FVector::DistSquared(Front.Eye,Out.Location)>FMath::Square(900.)))
            if(auto* PC=Cast<APlayerController>(Controller);PC && PC->PlayerCameraManager)
                PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        Front.Eye=Out.Location;Front.Lens=Out.Rotation;Front.Fov=Out.FOV;
        Front.HasView=true;
    }
    if(Life)
    {
        Out.PostProcessBlendWeight=1;
        Out.PostProcessSettings.bOverride_AutoExposureBias=true;
        Out.PostProcessSettings.AutoExposureBias=Life->Exposure;
    }
    if (FleetCapture)
    {
        Out.Location.Z-=44;
        Out.FOV=58;
    }
    ViewOffset=Out.Location-GetActorLocation();
    ViewPixels=StreetLOD::Focal(LastSize.X,Out.FOV);
    if(Drops && (!Front.Open() || Front.Title)) DrawWeather(Out);
}
float ASurveyWalker::Depth(FVector P,int Layout) const
{
    return DepthAt(P,StormFrame,Layout<0?LayoutMode:Layout);
}
float ASurveyWalker::DepthAt(FVector P,float AtFrame,int Layout) const
{
    if (Fields.IsEmpty() || Districts::Radius(P)>31750.) return -1;
    AtFrame=FMath::Clamp(AtFrame,0.f,30.f);
    double U=FMath::Clamp(P.Y/500.+63.5,0.,126.99999);
    double V=FMath::Clamp(-P.X/500.+63.5,0.,126.99999);
    int Id=(Layout*31+int(AtFrame))*16384+int(V)*128+int(U);
    auto Row=[&](int I){return FMath::Lerp(Fields[I],Fields[I+1],float(U-int(U)));};
    auto Grid=[&](int I){return FMath::Lerp(Row(I),Row(I+128),float(V-int(V)));};
    float Level=Grid(Id);
    if (AtFrame<30.f) Level=FMath::Lerp(Level,Grid(Id+16384),FMath::Frac(AtFrame));
    return 1000*Level;
}
int32 ASurveyWalker::Target() const
{
    int32 Best=-1;
    for (int I=0; I<3; I++) if (!(Mission.GaugeMask&(1<<I)) && (Best<0 ||
        FVector::DistSquared2D(GetActorLocation(),Bay::Sites[I])<FVector::DistSquared2D(GetActorLocation(),Bay::Sites[Best]))) Best=I;
    return Best;
}
void ASurveyWalker::Sample(float Dt,bool Held,bool JustPressed)
{
    if (!Held) bRequireERelease=false;
    if (IsBlockingModal())
    {
        Progress=0;
        ActiveHoldId=EInteractId::None;
        FocusedTarget=EInteractId::None;
        return;
    }
    FocusedTarget=FindBestInteractable();
    if (FocusedTarget==EInteractId::None)
    {
        Progress=0;
        ActiveHoldId=EInteractId::None;
        return;
    }
    const FInteractable* Item=Interactables.FindByPredicate([this](const FInteractable& X){ return X.Id==FocusedTarget; });
    if (!Item)
    {
        Progress=0;
        ActiveHoldId=EInteractId::None;
        return;
    }
    if (!Item->bHold)
    {
        Progress=0;
        ActiveHoldId=EInteractId::None;
        if (JustPressed && !bRequireERelease)
        {
            ActivateInteractable(Item->Id);
            bRequireERelease=true;
        }
        return;
    }
    if (!Held || bRequireERelease)
    {
        Progress=0;
        ActiveHoldId=EInteractId::None;
        return;
    }
    if (ActiveHoldId!=Item->Id)
    {
        Progress=0;
        ActiveHoldId=Item->Id;
    }
    Progress+=Dt/.7f;
    if (Progress>=1.f)
    {
        const int GaugeIdx=int(Item->Id)-int(EInteractId::GaugeEast);
        if (GaugeIdx>=0 && GaugeIdx<SignalLost::GaugeCount)
            if (Mission.RecordGauge(GaugeIdx, StormFrame*30.f, Depth(Bay::Sites[GaugeIdx],0), Depth(Bay::Sites[GaugeIdx],1))==SignalLost::EventResult::Ok)
                PlayCue(EMissionCue::GaugeLog);
        SyncMissionVisuals();
        Progress=0;
        ActiveHoldId=EInteractId::None;
        bRequireERelease=true;
    }
}
void ASurveyWalker::SetDetail(bool Enabled)
{
    if (HighDetail==Enabled) return;
    HighDetail=Enabled;
    // Restore the balanced laptop profile when leaving high detail.
    auto Set=[Enabled](const TCHAR* Key, int Low, int High)
    {
        if (auto* Var=IConsoleManager::Get().FindConsoleVariable(Key))
            Var->Set(Enabled ? High : Low,ECVF_SetByConsole);
    };
    Set(TEXT("r.ShadowQuality"),1,4);
    Set(TEXT("r.Shadow.MaxCSMResolution"),512,2048);
    Set(TEXT("r.Shadow.CSM.MaxCascades"),1,2);
    if(auto* Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.DistanceScale")))
        Scale->Set(Enabled?.54f:.29f,ECVF_SetByConsole);
    // Bring back the geometric shadows of projecting sills and awnings
    // on fast hardware. The balanced pass keeps only larger silhouettes.
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        auto* C=It->GetStaticMeshComponent();
        if(C && C->GetStaticMesh() && C->GetStaticMesh()->GetName().StartsWith(TEXT("SM_trim_")))
            C->SetCastShadow(Enabled);
    }
    for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
    {
        if(auto* Sun=It->FindComponentByClass<UDirectionalLightComponent>())
        {
            Sun->ContactShadowLengthInWS=true;
            Sun->ContactShadowLength=Enabled?16.f:0.f;
            Sun->ContactShadowCastingIntensity=.56f;
            Sun->MarkRenderStateDirty();
        }
    }
    Set(TEXT("r.MaxAnisotropy"),4,8);
    Set(TEXT("r.SSR.Quality"),1,3);
    Set(TEXT("r.SSR.HalfResSceneColor"),1,0);
    Set(TEXT("r.AmbientOcclusionLevels"),0,2);
    UE_LOG(LogTemp,Display,TEXT("LUCID detail %s"),Enabled?TEXT("high"):TEXT("balanced"));
}

void ASurveyWalker::UpdateScale(FIntPoint Size)
{
    if(Size.X<=0 || Size.Y<=0) return;
    if(BaseScale<=0){ LastSize=Size; return; }
    const double Now=FPlatformTime::Seconds();
    const double Elapsed=Now-LastTick;
    LastTick=Now;
    using Quality=FStreetResolution::Quality;
    const auto Before=Resolution.Mode;
    if (LastSize!=Size)
    {
        LastSize=Size;
        Resolution.Reset(Size.X,Size.Y,BaseScale);
    }
    else
    {
        Resolution.Sample(Elapsed*1000.,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),AdaptiveDetail);
    }
    if(AdaptiveDetail && Resolution.Mode!=Before)
    {
        SetDetail(Resolution.Mode==Quality::High);
        const bool Reduced=Resolution.Mode==Quality::Reduced;
        if(Reduced || Before==Quality::Reduced)
        {
            if(auto* Shadows=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ShadowQuality")))
                Shadows->Set(Reduced?0:1,ECVF_SetByConsole);
            if(auto* Distance=IConsoleManager::Get().FindConsoleVariable(TEXT("r.LightMaxDrawDistanceScale")))
                Distance->Set(Reduced?.38f:.68f,ECVF_SetByConsole);
            UE_LOG(LogTemp,Display,TEXT("LUCID detail %s"),Reduced?TEXT("reduced"):TEXT("balanced"));
        }
    }
    if (FMath::IsNearlyEqual(Resolution.Scale,CurrentScale)) return;
    CurrentScale=Resolution.Scale;
    if (auto* CVar=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
        CVar->Set(CurrentScale,ECVF_SetByConsole);
    UE_LOG(LogTemp,Display,TEXT("LUCID viewport %dx%d scale=%.1f gpu_ms=%.2f"),Size.X,Size.Y,CurrentScale,Resolution.GpuMs);
}

bool ASurveyWalker::Sheltered(FVector P) const
{
    if(auto* Ids=ShelterCells.Find(Bay::Cell(P)))
        for(int I:*Ids) if(Shelters[I].IsInside(P)) return true;
    return false;
}
void ASurveyWalker::ReadShelters()
{
    TArray<uint8> Data;
    constexpr int Record=5*sizeof(float);
    if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Survey/shelters.bin"))) ||
       Data.IsEmpty() || Data.Num()%Record)
    {
        UE_LOG(LogTemp,Error,TEXT("Shelter footprints missing or truncated"));
        return;
    }
    for(int I=0;I<Data.Num();I+=Record)
    {
        float Rect[5];
        FMemory::Memcpy(Rect,Data.GetData()+I,Record);
        Shelters.Emplace(FVector(Rect[0],Rect[1],-500),FVector(Rect[2],Rect[3],Rect[4]));
    }
    UE_LOG(LogTemp,Display,TEXT("LUCID shelters %d"),Shelters.Num());
}

#include "RainRibbons.inl"

void ASurveyWalker::Weather(float Dt)
{
    StreetDetail.Update(this,GetActorLocation()+ViewOffset,Life?Life->StreetFinish():nullptr);
    StormTime+=Dt;
    if (Playback) StormFrame=FMath::Min(30.f, StormFrame+Dt/4.f);
    float Cycle=.5f+.5f*FMath::Sin(.062f*StormTime+.58f);
    float TargetRain=.12f+.88f*FMath::SmoothStep(.05f,.94f,Cycle);
    if(Life) TargetRain=Life->Clock.Clouds();
    if (WeatherMode) TargetRain=WeatherMode==1 ? 1.f : WeatherMode==2 ? 0.f : .24f;
    if (Profile) Rain=1;
    else Rain=FMath::FInterpTo(Rain,TargetRain,Dt,.86f);
    const double Day=Life?Life->Clock.Day():.5;
    Surface.Advance(Dt,Rain,Day,Driven>=0 || Ride.Aboard() || Sheltered(GetActorLocation()+FVector(0,0,143)));
    WeatherTimer-=Dt;
    if (WeatherTimer<=0)
    {
        WeatherTimer=.12f;
        if (Mist) Mist->SetFogDensity(.017f+.025f*Rain);
        if (WetRoad)
        {
            WetRoad->SetScalarParameterValue(TEXT("Rain"),Rain);
            WetRoad->SetVectorParameterValue(TEXT("SurfaceState"),FLinearColor(Surface.Damp,Surface.Pool,Day));
            WetRoad->SetScalarParameterValue(TEXT("StormFrame"),StormFrame);
            WetRoad->SetScalarParameterValue(TEXT("LayoutMode"),float(LayoutMode));
        }
    }

}

void ASurveyWalker::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=Cast<APlayerController>(Controller);
    if (!PC) return;
    // A tiling desktop can silently enlarge a requested 720p window. Keep
    // a similar scene pixel budget while drawing the HUD at native resolution.
    FIntPoint Size;
    PC->GetViewportSize(Size.X,Size.Y);
    UpdateScale(Size);
    if(CueTimer>0.f)
    {
        CueTimer=FMath::Max(0.f,CueTimer-Dt);
        if(CueTimer<=0.f && CueAudio && CueAudio->IsPlaying()) CueAudio->Stop();
    }
    ON_SCOPE_EXIT
    {
        SetPointer(PC);
        if(Front.Enabled && !Front.Open()) SaveProgress(Dt);
    };
#if !UE_BUILD_SHIPPING
    static const bool GuideReview=FParse::Param(FCommandLine::Get(),TEXT("GuideReview"));
    if(GuideReview && Life && Motion && Pedestrians)
    {
#include "GuideReview.inl"
    }
    static const bool FrontReview=FParse::Param(FCommandLine::Get(),TEXT("FrontReview"));
    if(FrontReview && Front.Enabled)
    {
#include "FrontReview.inl"
    }
#endif
    if(Front.Enabled && HandleFront(Dt,PC)) return;
#if !UE_BUILD_SHIPPING
    static const bool PlayerReview=FParse::Param(FCommandLine::Get(),TEXT("PlayerReview"));
    if(PlayerReview && Life && Motion && Pedestrians)
    {
#include "PlayerReview.inl"
    }
    static const bool DetailReview=FParse::Param(FCommandLine::Get(),TEXT("DetailReview"));
    if(DetailReview && Life && Motion && Pedestrians)
    {
#include "DetailReview.inl"
    }
    static const bool WeatherReview=FParse::Param(FCommandLine::Get(),TEXT("WeatherReview"));
    if(WeatherReview && Life && Motion && Pedestrians)
    {
#include "WeatherReview.inl"
    }
    static const bool LaneReview=FParse::Param(FCommandLine::Get(),TEXT("LaneReview"));
    if(LaneReview && Life && Motion && Pedestrians)
    {
#include "LaneReview.inl"
    }
    static const bool RainCheck=FParse::Param(FCommandLine::Get(),TEXT("RainCheck"));
    if(RainCheck && Life && Motion && Pedestrians)
    {
#include "RainCheck.inl"
    }
    static const bool CityBaseline=FParse::Param(FCommandLine::Get(),TEXT("CityBaseline"));
    if(CityBaseline) { RunCityBaseline(PC,Dt,Size); return; }
    static const bool CourtReview=FParse::Param(FCommandLine::Get(),TEXT("CourtReview"));
    static const bool HeightsReview=FParse::Param(FCommandLine::Get(),TEXT("HeightsReview"));
    static const bool FoundryReview=FParse::Param(FCommandLine::Get(),TEXT("FoundryReview"));
    static const bool WestReview=FParse::Param(FCommandLine::Get(),TEXT("WestEndReview"));
    static const bool SouthReview=FParse::Param(FCommandLine::Get(),TEXT("SouthbankReview"));
    static const bool MarketReview=FParse::Param(FCommandLine::Get(),TEXT("MarketReview"));
    if(CourtReview || HeightsReview || FoundryReview || WestReview || SouthReview || MarketReview)
    {
        struct Pose { double X,Y,H,Pitch,Yaw; };
        static const Pose Shots[]={
            {2910,2810,0,14,-136}, {1910,2890,0,3,-160}, {35,-1840,0,6,90},
            {3050,3550,7100,-49,-130}, {0,3050,0,7,-90}, {6450,5100,0,14,-142},
            {-2940,-2600,0,7,39}, {970,355,0,6,97}, {2950,2700,0,38,-139}
        };
        static const Pose Heights[]={
            {4250,-2920,0,9,143}, {-2310,0,0,18,0}, {420,0,0,33,0},
            {0,-2260,0,14,90}, {-3400,-3800,11900,-31,29}, {-460,0,0,8,123},
            {5230,0,0,16,0}, {-8750,9200,12600,-9,-29}, {4800,-5000,20500,-56,35}
        };
        static const Pose Foundry[]={
            {0,-2970,0,20,90}, {0,2820,0,22,-90}, {-1730,-980,0,12,35},
            {0,900,0,10,-48}, {-4830,5020,5620,-34,-45}, {9500,2780,0,5,-90},
            {8000,-2460,0,9,90}, {4780,5900,3870,-28,-95}, {-8700,-5500,4650,-14,43}
        };
        static const Pose West[]={
            {0,2850,0,9,-90}, {-5000,0,0,4,0}, {-9200,0,0,8,48},
            {-8000,5470,0,9,90}, {0,7900,0,12,68}, {0,7610,0,9,-136},
            {-2500,1800,4100,-41,-116}, {-3900,4000,8400,-70,0}, {-7000,11000,2570,-15,-77}
        };
        static const Pose South[]={
            {1350,8000,0,2,77}, {3710,13100,0,20,-42}, {4100,-16000,0,8,180},
            {1200,-8000,0,3,-95}, {0,0,5300,-20,78}, {-3500,13300,0,8,15},
            {-11100,-18000,14500,-36,40}, {0,-16000,0,7,0}, {3680,25150,0,2,-108}
        };
        static const Pose Market[]={
            {-3050,0,0,7,0}, {-900,0,0,0,0}, {0,-1780,0,1,90},
            {-4100,0,0,23,180}, {-8250,0,0,7,-90}, {2100,0,0,13,0},
            {3870,-3900,0,12,82}, {-3420,-1900,0,14,30}, {-3990,7580,2320,-13,-90}, {2380,-36300,0,13,-51}
        };
        struct Review { const Pose* Poses; int Count; FVector Centre; const TCHAR* Prefix; };
        static const Review Views[]={
            {Shots,UE_ARRAY_COUNT(Shots),Court::Origin(),TEXT("Court")},
            {Heights,UE_ARRAY_COUNT(Heights),Court::Plaza(),TEXT("Heights")},
            {Foundry,UE_ARRAY_COUNT(Foundry),Court::Freight(),TEXT("Foundry")},
            {West,UE_ARRAY_COUNT(West),Court::Green(),TEXT("WestEnd")},
            {South,UE_ARRAY_COUNT(South),FVector(Southbank::Centre,0,0),TEXT("Southbank")},
            {Market,UE_ARRAY_COUNT(Market),Court::Arcade(),TEXT("Market")}
        };
        const auto& View=Views[MarketReview?5:SouthReview?4:WestReview?3:FoundryReview?2:HeightsReview?1:0];
        const int K=Frame/80;
        if(K>=View.Count) { PC->ConsoleCommand(TEXT("quit")); return; }
        const auto& Shot=View.Poses[K];
        FVector P=View.Centre+FVector(Shot.X,Shot.Y,0);
        bDroneMode=Shot.H>0;
        if(Frame%80==0) SetDroneVisibility(bDroneMode);
        P.Z=ActiveGround(P)+Shot.H;
        HideUI=true;
        SetActorLocation(P);
        PC->SetControlRotation(FRotator(Shot.Pitch,Shot.Yaw,0));
        Rain=.65f;
        StormTime=8.f;
        Weather(0.f);
        if(++Frame%80==76)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s%d.png"),View.Prefix,K),false,false);
        return;
    }
#endif
    if (StatusHintTimer>0)
    {
        StatusHintTimer=FMath::Max(0.f,StatusHintTimer-Dt);
        if (StatusHintTimer<=0) StatusHint.Reset();
    }
    if (!ReflectCapture && !Photo.Sheet && !Shops.Active() && PC->WasInputKeyJustPressed(EKeys::T) && !IsBlockingModal()) WeatherMode=(WeatherMode+1)%4;
    if (!ReflectCapture && !Photo.Sheet && PC->WasInputKeyJustPressed(EKeys::P) && !IsBlockingModal())
    {
        Playback=!Playback;
        StormFrame=Playback ? 0.f : 24.f;
        WeatherTimer=0;
    }
#if !UE_BUILD_SHIPPING
    if(ArchitectureCapture)
    {
        struct Shot { double X,Y,Yaw,Pitch; };
        static const Shot Shots[]={{-5050,285,31,9},{-5100,905,41,5},{-3560,510,40,27},
            {-3320,1990,-36,7},{3250,-338,16,8},{-4575,-420,-118,12},{-4140,980,65,2}};
        const int Index=Frame/54;
        if(Index>=UE_ARRAY_COUNT(Shots)){PC->ConsoleCommand(TEXT("quit"));return;}
        HideUI=true;
        const auto& S=Shots[Index];
        FVector P(S.X,S.Y,0);
        P.Z=Bay::Ground(P);
        SetActorLocation(P);
        PC->SetControlRotation(FRotator(S.Pitch,S.Yaw,0));
        Weather(Dt);
        if(CaptureWarmup++<330) return;
        if(++Frame%54==49)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Street%d.png"),Index),false,false);
        return;
    }
    if(TrafficCapture) { CaptureStreet(Dt,PC); return; }
    if (ReflectCapture)
    {
        // Freeze the simulation and drive only the camera. Each still and
        // each pass starts with a complete TAA settling interval.
        HideUI=true;
        Playback=false;
        Rain=1.f;
        StormTime=8.f;
        StormFrame=24.f;
        if (CaptureWarmup==0 && Frame==0 && Motion) Motion->Tick(1.f/30.f,Rain);
        // Read after asynchronous texture compilation has replaced the placeholder.
        if (CaptureWarmup==239 && Frame==0)
        {
            if (auto* Atlas=LoadObject<UTexture2D>(nullptr,TEXT("/Game/BayCity_04/Textures/Frontage.Frontage")))
                UE_LOG(LogTemp,Display,TEXT("LUCID Frontage %dx%d mips=%d resident=%d"),
                    Atlas->GetSizeX(),Atlas->GetSizeY(),Atlas->GetNumMips(),Atlas->GetNumResidentMips());
        }
        const bool Debug=FParse::Param(FCommandLine::Get(),TEXT("ReflectDiagnostic"));
        const int StillCount=Debug?6:12;
        if (Frame>=StillCount+(Debug?0:240)) { PC->ConsoleCommand(TEXT("quit")); return; }
        const bool Moving=Frame>=StillCount;
        const int StepIndex=Moving?(Frame-StillCount)%120:0;
        const int View=Moving?3:Frame/(Debug?6:4);
        const int Variant=Moving?(Frame-StillCount)/120*2:Frame%(Debug?6:4);
        const float Strength=Variant<2?0.f:Variant==2?.35f:.65f;
        if (WetRoad)
        {
            WetRoad->SetScalarParameterValue(TEXT("FallbackStrength"),Strength);
            WetRoad->SetScalarParameterValue(TEXT("ReflectionTest"),Variant>=4?Variant-2:1);
        }
        FVector L(-3250,450,0);
        FRotator Look(-22,82,0);
        if (View==1) { L=FVector(-4650,25,0); Look=FRotator(-8,28,0); }
        if (View==2) { Look=FRotator(-47,90,0); }
        if (Moving)
        {
            const float T=FMath::SmoothStep(0.f,119.f,float(StepIndex));
            L=FVector(FMath::Lerp(-4450.f,-3350.f,T),FMath::Lerp(-140.f,180.f,T),0);
            Look=FRotator(FMath::Lerp(-15.f,-19.f,T),FMath::Lerp(-18.f,68.f,T),0);
        }
        L.Z=ActiveGround(L);
        SetActorLocation(L);
        PC->SetControlRotation(Look);
        Weather(0.f);
        ++CaptureWarmup;
        if (StepIndex==0 && CaptureWarmup<(Frame==0?240:96)) return;
        CaptureWarmup=0;
        FScreenshotRequest::RequestScreenshot(false);
        ++Frame;
        return;
    }
    if (PhaseDCapture)
    {
        const int Index=Frame/36;
        if (Index>=5) { PC->ConsoleCommand(TEXT("quit")); return; }
        if (Frame%36==0)
        {
            bDroneMode=false; bScanning=false; Modal=EModalState::None; HideUI=false;
            StormFrame=(Index>=2)?30.f:24.f;
            const int WantLayout=(Index==1)?1:0;
            if (LayoutMode!=WantLayout) ToggleLayout();
            SetDroneVisibility(Index==3);
            if (WetRoad)
            {
                WetRoad->SetScalarParameterValue(TEXT("StormFrame"),StormFrame);
                WetRoad->SetScalarParameterValue(TEXT("LayoutMode"),float(LayoutMode));
            }
            if (Index==0 || Index==1)
            {
                FVector L(-5850,0,0); L.Z=ActiveGround(L);
                SetActorLocation(L);
                PC->SetControlRotation(FRotator(-8,0,0));
                HideUI=false;
            }
            else if (Index==2)
            {
                FVector L(-3250,450,0); L.Z=ActiveGround(L);
                SetActorLocation(L);
                PC->SetControlRotation(FRotator(-10,82,0));
                bScanning=true;
            }
            else if (Index==3)
            {
                bDroneMode=true;
                SetActorLocation(FVector(-6800,0,2800));
                PC->SetControlRotation(FRotator(-24,0,0));
                HideUI=false;
            }
            else
            {
                FVector L(-5850,0,0); L.Z=ActiveGround(L);
                SetActorLocation(L);
                PC->SetControlRotation(FRotator(-8,0,0));
                Modal=EModalState::Compare;
            }
            StatusHint.Reset(); StatusHintTimer=0;
            ClearRadioDisplay();
        }
        UpdateScanner();
        Weather(Dt);
        if (CaptureWarmup++<210) return;
        if (++Frame%36==30)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PhaseD%d.png"),Index),false,false);
        return;
    }
    if (MissionCapture)
    {
        const int Index=Frame/36;
        if (Index>=6) { PC->ConsoleCommand(TEXT("quit")); return; }
        HideUI=false;
        FVector Loc=Bay::WestRelayPos+FVector(235,0,0);
        if (Index>=2 && Index<=4) Loc=Bay::HarborTermPos+FVector(-215,0,0);
        Loc.Z=Bay::Ground(Loc);
        SetActorLocation(Loc);
        FVector AimTarget=(Index>=2 && Index<=4)?Bay::HarborTermPos:Bay::WestRelayPos;
        AimTarget.Z=Bay::Ground(AimTarget)+112;
        PC->SetControlRotation((AimTarget-(Loc+FVector(0,0,174))).Rotation());
        // Prepare each modal beat cleanly once per index.
        if (Frame%36==0)
        {
            Mission.Reset();
            ClearRadioDisplay();
            RelayFeedback.Reset();
            SelectedPriority=SignalLost::DispatchPriority::DistrictPatrol;
            Mission.RecordGauge(SignalLost::GaugeEast,720.f,DepthAt(Bay::Sites[0],24.f,0),DepthAt(Bay::Sites[0],24.f,1));
            Mission.CollectFuse();
            Mission.InstallFuse();
            if (Index==0)
            {
                Mission.ToggleCircuit(0);
                Mission.ToggleCircuit(2);
                Modal=EModalState::Relay;
            }
            else
            {
                for (int B:{0,2,3}) Mission.ToggleCircuit(B);
                Mission.ConfirmCircuit();
                if (Index==1)
                {
                    RelayFeedback=TEXT("RELAY ONLINE — buffered log forwarded to Harbor Exchange.");
                    Modal=EModalState::Relay;
                }
                else
                {
                    Mission.RecordGauge(SignalLost::GaugeWest,780.f,DepthAt(Bay::Sites[1],24.f,0),DepthAt(Bay::Sites[1],24.f,1));
                    if (Index==2)
                    {
                        Mission.InspectAnomaly();
                        Modal=EModalState::HarborLog;
                    }
                    else
                    {
                        Mission.RecordGauge(SignalLost::GaugeHarbor,840.f,DepthAt(Bay::Sites[2],24.f,0),DepthAt(Bay::Sites[2],24.f,1));
                        Mission.InspectAnomaly();
                        if (Index==3) Modal=EModalState::Dispatch;
                        else if (Index==4) { Mission.ConfirmDispatch(SignalLost::DispatchPriority::DistrictPatrol); Modal=EModalState::Dispatch; }
                        else Modal=EModalState::Guide;
                    }
                }
            }
            ClearRadioDisplay();
            SyncMissionVisuals();
        }
        Weather(Dt);
        if (CaptureWarmup++<210) return;
        if (++Frame%36==30)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Mission%d.png"),Index),false,false);
        return;
    }
    if (PropCapture)
    {
        static const FVector Views[]={
            Bay::SpareFusePos+FVector(-215,0,0),
            Bay::WestRelayPos+FVector(235,0,0),
            Bay::HarborTermPos+FVector(-215,0,0),
            Bay::Sites[0]+FVector(0,-300,0),
            Bay::SpareFusePos+FVector(-215,0,0),
            Bay::Sites[1]+FVector(0,300,0),
            Bay::Sites[2]+FVector(0,-300,0),
            Bay::WestRelayPos+FVector(235,0,0)
        };
        static const FVector Targets[]={
            Bay::SpareFusePos+FVector(0,0,102),
            Bay::WestRelayPos+FVector(0,0,115),
            Bay::HarborTermPos+FVector(0,0,102),
            Bay::Sites[0]+FVector(0,0,180),
            Bay::SpareFusePos+FVector(0,0,102),
            Bay::Sites[1]+FVector(0,0,180),
            Bay::Sites[2]+FVector(0,0,180),
            Bay::WestRelayPos+FVector(0,0,115)
        };
        const int Index=Frame/36;
        if (Index>=UE_ARRAY_COUNT(Views)) { PC->ConsoleCommand(TEXT("quit")); return; }
        if (Index==4 && !Mission.FuseEverCollected)
        {
            Mission.RecordGauge(SignalLost::GaugeEast,720.f,83.f,30.f);
            Mission.CollectFuse();
            SyncMissionVisuals();
        }
        if (Index==7 && Mission.Relay!=SignalLost::RelayState::Online)
        {
            Mission.InstallFuse();
            for (int B:{0,2,3}) Mission.ToggleCircuit(B);
            Mission.ConfirmCircuit();
            SyncMissionVisuals();
        }
        bFlashlightOn=(Index==4);
        HideUI=true;
        FVector Location=Views[Index];
        Location.Z=Bay::Ground(Location);
        SetActorLocation(Location);
        FVector Target=Targets[Index];
        Target.Z+=Bay::Ground(Target);
        PC->SetControlRotation((Target-(Location+FVector(0,0,174))).Rotation());
        UpdateFlashlight();
        UpdateMissionAmbient(Dt);
        Weather(Dt);
        if (CaptureWarmup++<210) return;
        if (++Frame%36==30)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Prop%d.png"),Index),false,false);
        return;
    }
    if (FleetCapture)
    {
        static const FVector Views[]={{-5810,324,0},{-5730,-344,0},{4410,3230,0},
                                      {-3590,4190,0},{-5000,288,0}};
        static const FVector Centers[]={{-5400,664,0},{-5300,-664,0},{4080,2800,0},
                                        {-3920,4600,0},{-5400,664,0}};
        const int Index=Frame/48;
        if (Index>=UE_ARRAY_COUNT(Views)) {PC->ConsoleCommand(TEXT("quit")); return;}
        HideUI=true;
        FVector Location=Views[Index];
        Location.Z=Bay::Ground(Location);
        SetActorLocation(Location);
        FRotator Aim=(Centers[Index]-Views[Index]).Rotation();
        Aim.Pitch=-6;
        PC->SetControlRotation(Aim);
        Weather(Dt);
        // Let the same adaptive settings as normal gameplay settle.
        if (CaptureWarmup++<330) return;
        if (++Frame%48==44)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Fleet%d.png"),Index),false,false);
        return;
    }
    static const bool CrowdReview=FParse::Param(FCommandLine::Get(),TEXT("CrowdReview"));
    if(CrowdReview && Pedestrians && Motion)
    {
        // Isolated rehearsal, six districts/views with one extended crossing.
        struct View {int Area; double North,East,Pitch,Yaw;int Frames;};
        static const View Views[]={
            {0,1980,671,-8,18,38},{0,940,3980,-4,1,58},{0,450,1560,-6,-53,126},
            {1,940,3990,-5,2,42},{2,2700,170,-6,90,42},
            {3,-120, -8950,-6,102,42},{4,3460,-1110,-6,2,42}};
        int K=0,Local=Frame;
        while(K<int(UE_ARRAY_COUNT(Views)) && Local>=Views[K].Frames) Local-=Views[K++].Frames;
        if(K>=int(UE_ARRAY_COUNT(Views))) {Pedestrians->Report();PC->ConsoleCommand(TEXT("quit"));return;}
        const auto& View=Views[K];
        auto Hub=Roads::Hubs[View.Area];
        HideUI=true;
        FVector P(Hub.X()+View.North,Hub.Y()+View.East,0);
        P.Z=ActiveGround(P);
        SetActorLocation(P);
        PC->SetControlRotation(FRotator(View.Pitch,View.Yaw,0));
        Weather(Dt);
        for(int I=0;I<(K==2?4:1);I++)
        {
            Pedestrians->Tick(.1f,.9f,P);
            Motion->Tick(.1f,.9f);
        }
        if(Local==View.Frames-4 || (K==2 && Local==72))
        {
            Pedestrians->Report();
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Cast%d.png"),K==2 && Local==72?7:K),false,false);
        }
        ++Frame;
        return;
    }
    static const bool MotorReview=FParse::Param(FCommandLine::Get(),TEXT("MotorReview"));
    if(MotorReview && Life && Motion && Pedestrians)
    {
#include "MotorReview.inl"
    }
    static const bool FleetReview=FParse::Param(FCommandLine::Get(),TEXT("DistrictFleetReview"));
    if(FleetReview)
    {
        struct View { int District; double X,Y,North,East,Height; };
        const View Shots[]={
            {0,2785,518,907,-788,156}, {2,5483,523,-767,-553,159},
            {1,2327,-553,-606,477,99}, {4,5483,523,568,-387,98},
            {0,5483,523,638,-482,116}, {3,5483,523,-590,-421,114}
        };
        const int I=Frame/55;
        if(I>=UE_ARRAY_COUNT(Shots)) { PC->ConsoleCommand(TEXT("quit")); return; }
        HideUI=true;
        const auto& V=Shots[I];
        const auto Hub=Roads::Hubs[V.District];
        FVector Target(Hub.X()+V.X,Hub.Y()+V.Y,0);
        Target.Z=ActiveGround(Target);
        FVector Eye=Target+FVector(V.North,V.East,V.Height-161);
        SetActorLocation(Eye);
        PC->SetControlRotation((Target+FVector(0,0,I<2?150:83)-Eye-FVector(0,0,161)).Rotation());
        Weather(Dt);
        if(Motion) Motion->Tick(Dt,Rain);
        if(++Frame%55==52) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("DistrictFleet%d.png"),I),false,false);
        return;
    }
    static const bool StopReview=FParse::Param(FCommandLine::Get(),TEXT("StopReview"));
    if(StopReview)
    {
        if(!Frame)
        {
            FreeRoam=true;
            PinnedStop=3;
            ChooseRoute(PinnedStop);
            int Failures=0;
            auto Clear=[&](FVector P)
            {
                if(StaticBlocked(P) && ++Failures<=10)
                    UE_LOG(LogTemp,Warning,TEXT("LUCID ACCESS obstruction %.0f %.0f"),P.X,P.Y);
            };
            for(auto Hub:Roads::Hubs)
            {
                for(int Kind=0;Kind<3;Kind++)
                {
                    auto Goal=Roads::Access(Hub,Kind);
                    int Side=Kind==1?-1:1;
                    for(int X=Hub.X()+1120;X<Goal.X;X+=20)
                        Clear(FVector(X,Goal.Y,0));
                    Clear(FVector(Goal.X,Goal.Y,0));
                    for(int Y=690;Y<Roads::WalkLine;Y+=20) Clear(FVector(Hub.X()+1120,Hub.Y()+Side*Y,0));
                }
            }
            for(int D=-3100;D<=3100;D+=25)
                for(FVector Lot:{Court::Arcade(),Court::Theatre()})
                {
                    Clear(Lot+FVector(D,0,0));
                    Clear(Lot+FVector(0,D,0));
                }
            for(int Y:{-16000,16000}) for(int Side:{-730,730})
                for(int X=-92250;X<=-75250;X+=25) Clear(FVector(X,Y+Side,0));
            for(int Y=33000;Y<=39000;Y+=20)
                for(int Dir:{1,3})
                {
                    int X=Roads::Lane({1,Dir==1?4:5},Dir,0).X;
                    Clear(FVector(X,Y,0));
                }
            UE_LOG(LogTemp,Display,TEXT("LUCID ACCESS failures=%d"),Failures);
            for(const auto Hub:Roads::Hubs)
            {
                FVector Waiting(Hub.X()+2520.,Hub.Y()+1100.,0.);
                FVector Bench(Hub.X()+2520.,Hub.Y()+871.,0.);
                UE_LOG(LogTemp,Display,TEXT("LUCID STOP %d %s"),Roads::HubAt(Hub),
                    !Blocked(Waiting) && Blocked(Bench)?TEXT("PASS"):TEXT("CHECK"));
            }
        }
        int Shot=Frame/42;
        if(Shot>=3) { PC->ConsoleCommand(TEXT("quit")); return; }
        CityMap=Shot==0;
        const auto Hub=Roads::Hubs[2];
        FVector P=Shot==0?Districts::Stop(0):FVector(Hub.X()+(Shot==1?1630.:-3020.),Hub.Y()+(Shot==1?-650.:310.),0.);
        P.Z=ActiveGround(P);
        SetActorLocation(P);
        PC->SetControlRotation(FRotator(Shot==1?0.:5.,Shot==1?58.:0.,0));
        Weather(Dt);
        if(Motion) Motion->Tick(Dt,Rain);
        if(++Frame%42==39) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("StopReview%d.png"),Shot),false,false);
        return;
    }
    static const bool Tour=FParse::Param(FCommandLine::Get(),TEXT("DistrictTour"));
    if(Tour)
    {
        const int K=Frame/90;
        if(K>=6) { PC->ConsoleCommand(TEXT("quit")); return; }
        CityMap=K==0;
        FVector P=Districts::Stop(K%5);
        P.Z=ActiveGround(P)+(K==5?10000.:0.);
        SetActorLocation(P);
        PC->SetControlRotation(FRotator(K==5?-40:-5,K==2||K==4?90:0,0));
        Weather(Dt);
        if(++Frame%90==86) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("District%d.png"),K),false,false);
        return;
    }
    static const bool Elevations=FParse::Param(FCommandLine::Get(),TEXT("ElevationReview"));
    if(Elevations && Life)
    {
#include "ElevationReview.inl"
    }
    static const bool SkyReview=FParse::Param(FCommandLine::Get(),TEXT("SkyReview"));
    if(SkyReview && Life && Motion && Pedestrians)
    {
#include "SkyReview.inl"
    }
    static const bool Review=FParse::Param(FCommandLine::Get(),TEXT("DayReview"));
#endif
    if(Life)
    {
        auto& C=Life->Clock;
        if(!IsBlockingModal() && !CityMap && !Shops.Active() && !Photo.Sheet)
        {
            if(PC->WasInputKeyJustPressed(EKeys::K)) C.Paused=!C.Paused;
            if(PC->WasInputKeyJustPressed(EKeys::Y)) C.Rate=C.Rate==1?6:C.Rate==6?30:1;
            if(PC->WasInputKeyJustPressed(EKeys::Period)) C.Hour=fmod(C.Hour+1,24.);
            if(PC->WasInputKeyJustPressed(EKeys::Comma)) C.Hour=fmod(C.Hour+23,24.);
        }
        // Do not close a business while the player is reading its request.
        if(Shops.Chat<0) C.Advance(Dt);
#if !UE_BUILD_SHIPPING
        if(Review)
        {
#include "DayReview.inl"
        }
#endif
    }
    Weather(Dt);
    if(Life) Life->Tick(Dt);
    UpdateHours();
    Shops.Gesture=FMath::Max(0.f,Shops.Gesture-Dt);
    if(Pedestrians) Pedestrians->Tick(Dt,Rain,GetActorLocation());
    UpdateMissionAmbient(Dt);
    if(Motion) Motion->Tick(Dt,Rain);
    if(!FreeRoam) UpdateRadio(Dt);
#if !UE_BUILD_SHIPPING
    if(Review && Life)
    {
        static double Wall=0,Game=0,Render=0;
        int K=Frame%300;
        if(K==40)
        {
            Timings.Reset(260);
            Wall=Previous=FPlatformTime::Seconds();
            Game=Render=0;
        }
        if(K>40)
        {
            double Now=FPlatformTime::Seconds();
            Timings.Add((Now-Previous)*1000.);
            Previous=Now;
            Game+=FPlatformTime::ToMilliseconds(GGameThreadTime);
            Render+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
        }
        if(K==285) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Day%d.png"),Frame/300),false,false);
        if(K==299)
        {
            Timings.Sort();
            int Slow=0;
            for(double Ms:Timings) if(Ms>1000./30.) ++Slow;
            UE_LOG(LogTemp,Display,TEXT("LUCID FRAMES p95_ms=%.2f over_budget=%d samples=%d"),Timings[int(.95*Timings.Num())],Slow,Timings.Num());
            UE_LOG(LogTemp,Display,TEXT("LUCID DAY shot=%d hour=%.2f rain=%.1f fps=%.1f game_ms=%.2f render_ms=%.2f scale=%.1f"),
                Frame/300,Life->Clock.Hour,Rain,259./(FPlatformTime::Seconds()-Wall),Game/259.,Render/259.,CurrentScale);
            Pedestrians->Report();
        }
        ++Frame;return;
    }
    // Let the desktop finish focusing the window before injecting the test keys.
    if (Profile && MouseWarmup>0) { --MouseWarmup; return; }
    if (Profile)
    {
        // Feed the real controller during warmup. Test motion and mouse look
        // separately from the deterministic performance route below.
        if (Frame<14)
        {
            ++Frame;
            FViewport* Viewport=GetWorld()->GetGameViewport()->Viewport;
            auto Device=FInputDeviceId::CreateFromInternalId(0);
            if (Frame==3 || Frame==10)
                for (FKey K:{EKeys::W,EKeys::SpaceBar,EKeys::Tab,EKeys::P,EKeys::T})
                    PC->InputKey(FInputKeyEventArgs(Viewport,Device,K,Frame==3?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));

            if (Frame==14)
            {
                auto P=GetActorLocation();
                double Yaw=PC->GetControlRotation().Yaw;
                bool Ok=Playback && StormFrame>0 && StormFrame<1 && WeatherMode==1 && P.X>Bay::Start.X+20 && JumpZ>1 && IsGuideOpen() && FMath::Abs(Yaw)>5;
                UE_LOG(LogTemp,Display,TEXT("LUCID INPUT %s advance=%.1f jump=%.1f yaw=%.2f tab=%d"),
                       Ok?TEXT("PASS"):TEXT("FAIL"),P.X-Bay::Start.X,JumpZ,Yaw,int(IsGuideOpen()));
                ResetWalk();
                Playback=false;
                StormFrame=24;
                WeatherTimer=0;
                Modal=EModalState::None;
                return;
            }
        }
        else
        {
            // Let the laptop profile reach its normal resolution and shadow
            // settings before measuring the first leg or taking screenshots.
            if (CaptureWarmup++>=330) RunRoute(Dt);
            return;
        }
    }
#endif
    SandboxActive=!Profile;
    FinishPhoto();
    if(GalleryPanels) RefreshGallery();
    if(Photo.NoticeTime>0) Photo.NoticeTime-=Dt;
#if !UE_BUILD_SHIPPING
    static const bool WillowReview=FParse::Param(FCommandLine::Get(),TEXT("WillowReview"));
    if(WillowReview && Motion && Life && Pedestrians)
    {
#include "WillowReview.inl"
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ShopReview")) && Motion && Life)
    {
#include "ShopReview.inl"
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("TransitReview")) && Motion && Life)
    {
#include "TransitReview.inl"
    }
    static const bool ChromaReview=FParse::Param(FCommandLine::Get(),TEXT("ChromaReview"));
    if(ChromaReview)
    {
#include "ChromaReview.inl"
    }
    static const bool SandboxCheck=FParse::Param(FCommandLine::Get(),TEXT("SandboxCheck"));
    if(SandboxCheck && Motion && Pedestrians)
    {
#include "SandboxCheck.inl"
    }
#endif
    auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
    FKey ClickKey;
    if(MenuPointer && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        float MX=0,MY=0;
        auto* HUD=Cast<ASurveyHUD>(PC->GetHUD());
        if(HUD && PC->GetMousePosition(MX,MY))
        {
            auto Pick=HUD->Pick(MX,MY);
            switch(Pick.Action)
            {
            case EMenuPick::District: ChooseRoute(Pick.Index); break;
            case EMenuPick::Service: RouteKind=Pick.Index; ChooseRoute(RouteChoice); break;
            case EMenuPick::OtherStop: ClickKey=EKeys::Tab; break;
            case EMenuPick::Gallery: ClickKey=EKeys::G; break;
            case EMenuPick::Football: ClickKey=EKeys::W; break;
            case EMenuPick::VisitStop: ClickKey=EKeys::SpaceBar; break;
            case EMenuPick::Directory: ClickKey=EKeys::D; break;
            case EMenuPick::WaitShop: ClickKey=EKeys::W; break;
            case EMenuPick::Counter: if(Shops.Book.Parcel<0) Shops.Selected=Pick.Index; break;
            case EMenuPick::Number:
            {
                const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
                if(Pick.Index>=0 && Pick.Index<5) ClickKey=Numbers[Pick.Index];
                break;
            }
            case EMenuPick::Accept: ClickKey=EKeys::Enter; break;
            case EMenuPick::Replay: ClickKey=EKeys::R; break;
            case EMenuPick::Close: ClickKey=EKeys::Escape; break;
            case EMenuPick::Clear: ClickKey=EKeys::BackSpace; break;
            case EMenuPick::Model: GarageModel=Pick.Index; break;
            case EMenuPick::Paint: FinishIndex=Pick.Index; break;
            case EMenuPick::PhotoWalk: ClickKey=EKeys::C; break;
            default: break;
            }
        }
    }
    auto Press=[PC,ClickKey](FKey K){return ClickKey==K || PC->WasInputKeyJustPressed(K);};
    if(WillowGame.Game.Active()) {WillowGame.Tick(*this,FMath::Min(Dt,.125f),PC);return;}
    if(Ride.Active()) { TickRide(Dt,PC); return; }
    if(Shops.Chat>=0)
    {
        if(Press(EKeys::Escape) || Press(EKeys::BackSpace)) { Shops.Chat=-1; MouseWarmup=2; }
        else if(Press(EKeys::W)) WaitForShop(Shops.Chat);
        else if(Press(EKeys::E) || Press(EKeys::Enter)) ShopConfirm();
        return;
    }
    if(Shops.Directory)
    {
        auto& I=Shops.Selected;
        if(Press(EKeys::Escape) || Press(EKeys::D)) Shops.Directory=false;
        else if(Press(EKeys::M)) Shops.Directory=CityMap=false;
        else if(Press(EKeys::W)) WaitForShop(I);
        else if(Shops.Book.Parcel<0 && (Press(EKeys::Down) || Press(EKeys::MouseScrollDown))) I=(I+2)%Local::Count;
        else if(Shops.Book.Parcel<0 && (Press(EKeys::Up) || Press(EKeys::MouseScrollUp))) I=(I+Local::Count-2)%Local::Count;
        else if(Shops.Book.Parcel<0 && (Press(EKeys::Left) || Press(EKeys::Right))) I=Local::Other(I);
        else if(Press(EKeys::BackSpace))
        {
            if(Shops.Book.Parcel>=0)
            {
                if(Front.Enabled) { OpenFront(ECityPage::ReturnParcel);return; }
                Shops.Book.Parcel=-1;
                Shops.Save();
                SetStatusHint(TEXT("Delivery cancelled. The shop has the parcel again."));
            }
            Shops.Guide=-1;
            Shops.Directory=CityMap=false;
        }
        else if(Press(EKeys::Enter) && Shops.Ready[I])
        {
            if(Shops.Book.Parcel<0) Shops.Guide=I;
            PinnedStop=-1;
            Shops.Directory=CityMap=false;
        }
        else if(Press(EKeys::SpaceBar) && Driven<0 && Shops.Book.Parcel<0)
        {
            if(!MeetShop(I))
            {
                Shops.Directory=CityMap=false;
                SetStatusHint(TEXT("This doorway is busy. Try again shortly."));
            }
        }
        return;
    }
    if(Seat.Active())
    {
        if(Press(EKeys::Escape)) { if(Front.Enabled) OpenFront(ECityPage::Main);return; }
        if(Press(EKeys::Home) || Press(EKeys::R)) { ResetWalk(); HideUI=false; return; }
        if(Press(EKeys::H)) HideUI=!HideUI;
        SeatTick(FMath::Min(Dt,.10f),Press(EKeys::E));
        return;
    }
    if(Photo.Active)
    {
        if(Photo.EditionTime>=0)
        {
            if(Press(EKeys::Escape) || Press(EKeys::E) || Press(EKeys::C)) SetPhotoMode(false);
            else if(Press(EKeys::G)) Photo.EditionTime=-1;
            else if(Press(EKeys::Enter) || Press(EKeys::LeftMouseButton)) TakePhoto();
            return;
        }
        if(Press(EKeys::G) || (Photo.Sheet && Press(EKeys::Escape)))
        {
            Photo.Sheet=!Photo.Sheet;
            HideUI=false;
            if(Photo.Sheet) LoadPrints();
            return;
        }
        if(Press(EKeys::Escape) || Press(EKeys::C)) { SetPhotoMode(false); return; }
        if(Press(EKeys::M)) SetPhotoMode(false);
        else if(Photo.Sheet) return;
        else
        {
            if(Press(EKeys::MouseScrollUp)) Photo.Fov=FMath::Max(24.f,Photo.Fov-4.f);
            if(Press(EKeys::MouseScrollDown)) Photo.Fov=FMath::Min(80.f,Photo.Fov+4.f);
            if(Press(EKeys::MiddleMouseButton)) Photo.Fov=56;
        }
    }
    if(Garage)
    {
        if(Press(EKeys::Escape) || Press(EKeys::B)) { Front.LaunchRace=Garage=false;return; }
        int Count=GarageFleet.Num();
        if(Press(EKeys::Up) || Press(EKeys::MouseScrollUp)) GarageModel=(GarageModel+Count-1)%Count;
        if(Press(EKeys::Down) || Press(EKeys::MouseScrollDown)) GarageModel=(GarageModel+1)%Count;
        if(Press(EKeys::Left)) FinishIndex=(FinishIndex+Front.Paints()-1)%Front.Paints();
        if(Press(EKeys::Right)) FinishIndex=(FinishIndex+1)%Front.Paints();
        if(Press(EKeys::Enter)) CallVehicle();
        return;
    }
    if (!Profile && Modal==EModalState::None && !Photo.Active)
    {
        if(FreeRoam && Driven<0 && Circuit<0 && Press(EKeys::C) && (CityMap || !bDroneMode))
        {
            if(!CityMap) SetPhotoMode(true);
            else if(!VisitShop(Chroma::Lab))
            {
                CityMap=false;
                SetStatusHint(TEXT("The path to CHROMA is blocked. Try again in a moment."));
            }
            return;
        }
        if(Press(EKeys::B) && !CityMap && FreeRoam && Driven<0 && !bDroneMode)
        {
            OpenGarage();
            return;
        }
        if (Press(EKeys::M) || (CityMap && Press(EKeys::Escape)))
        {
            if(Driven>=0 && FMath::Abs(Speed)>95.)
            {
                SetStatusHint(TEXT("Stop to open the city map."),2.f);
                return;
            }
            CityMap=!CityMap;
            HideUI=false;
            Progress=0;
            if(PinnedStop>=0) { RouteKind=PinnedKind; ReturnStop=PinnedReturn; ChooseRoute(PinnedStop); }
            else if(CityMap)
            {
                int Kind=0,Stop=NearbyService(Kind);
                ReturnStop=Stop>=Roads::HubCount;
                if(Stop>=0) RouteKind=Kind;
                ChooseRoute(Stop>=0?Stop:Districts::Zone(GetActorLocation()));
            }
            return;
        }
        if (CityMap)
        {
            if(FreeRoam && Circuit<0)
            {
                if(Press(EKeys::W) && Driven<0)
                {
                    if(!WillowGame.Visit(*this))
                    {
                        CityMap=false;
                        SetStatusHint(TEXT("The pitch is busy. Try again shortly."));
                    }
                    return;
                }
                if(Press(EKeys::G) && Driven<0)
                {
                    if(!VisitGallery())
                    {
                        CityMap=false;
                        SetStatusHint(TEXT("The gallery entrance is busy. Try again shortly."));
                    }
                    return;
                }
                if(Press(EKeys::D))
                {
                    Shops.Directory=true;
                    if(Shops.Target()>=0) Shops.Selected=Shops.Target();
                    else if(Life && !ShopOpen(Shops.Selected))
                    {
                        const int Suggested=Shops.Book.Pickup(Life->Clock.Hour,Shops.Ready);
                        if(Suggested>=0) Shops.Selected=Suggested;
                    }
                    return;
                }
                if(Press(EKeys::Left) || Press(EKeys::Right))
                {
                    RouteKind=(RouteKind+(Press(EKeys::Right)?1:2))%3;
                    ChooseRoute(RouteChoice);
                }
                if(RouteKind<2 && Press(EKeys::Tab)) { ReturnStop=!ReturnStop; ChooseRoute(RouteChoice); }
                if(RouteKind<2 && Press(EKeys::SpaceBar) && Driven<0)
                {
                    if(!VisitPlatform(MapStop(),RouteKind))
                    {
                        CityMap=false;
                        SetStatusHint(TEXT("This curb is busy. Try again shortly."));
                    }
                    return;
                }
                if(Press(EKeys::Up) || Press(EKeys::MouseScrollUp)) ChooseRoute(RouteChoice-1);
                if(Press(EKeys::Down) || Press(EKeys::MouseScrollDown)) ChooseRoute(RouteChoice+1);
                if(Press(EKeys::Enter) || Press(EKeys::BackSpace))
                {
                    PinnedKind=RouteKind;
                    PinnedReturn=ReturnStop;
                    PinnedStop=Press(EKeys::Enter)?RouteChoice:-1;
                    if(PinnedStop>=0) Shops.Guide=-1;
                    CityMap=false;
                    return;
                }
            }
            const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
            for (int K=0;K<5;K++) if (Press(Keys[K])) { VisitDistrict(K);break; }
            return;
        }
        if (Press(EKeys::J))
        {
            if(Driven>=0) {SetStatusHint(TEXT("Leave the car to switch to Signal Lost."));return;}
            FreeRoam=!FreeRoam;
            UpdateAvatar(0);
            HideUI=false;
            Progress=0;
            ActiveHoldId=FocusedTarget=EInteractId::None;
            bRequireERelease=true;
            return;
        }
    }
    if (Press(EKeys::Escape))
    {
        if (Modal!=EModalState::None)
        {
            Modal=EModalState::None;
            bRequireERelease=Down(EKeys::E);
            return;
        }
        if(Front.Enabled) OpenFront(ECityPage::Main);
        return;
    }
    if (IsBlockingModal())
    {
        Progress=0;
        ActiveHoldId=EInteractId::None;
        FocusedTarget=EInteractId::None;
        VelocityXY=FVector::ZeroVector;
        if (Modal==EModalState::Relay)
        {
            const FKey CircuitKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
            for (int C=0;C<SignalLost::CircuitCount;++C)
            {
                if (Press(CircuitKeys[C]) && Mission.ToggleCircuit(C)==SignalLost::EventResult::Ok)
                {
                    RelayFeedback.Reset();
                    SyncMissionVisuals();
                    PlayCue(EMissionCue::RelaySwitch);
                }
            }
            if (Press(EKeys::Enter))
            {
                const auto Res=Mission.ConfirmCircuit();
                if (Res==SignalLost::EventResult::Ok)
                {
                    SyncMissionVisuals();
                    PlayCue(EMissionCue::RelayOnline);
                    RelayFeedback=TEXT("RELAY ONLINE — buffered log forwarded to Harbor Exchange.");
                    SetStatusHint(TEXT("Relay online. Verify WS-02 gauge if not logged."));
                }
                else if (Res==SignalLost::EventResult::WrongCircuits)
                {
                    PlayCue(EMissionCue::RelayError);
                    RelayFeedback=TEXT("Isolate circuit B and restore A, C and D.");
                }
                else if (Res==SignalLost::EventResult::RelayAlreadyOnline)
                {
                    RelayFeedback=TEXT("Relay is already ONLINE.");
                }
            }
        }
        else if (Modal==EModalState::HarborLog)
        {
            if (Press(EKeys::Tab)) { Modal=EModalState::None; bRequireERelease=Down(EKeys::E); }
            else if (Press(EKeys::Enter) && Mission.CanOpenReport()) Modal=EModalState::Dispatch;
        }
        else if (Modal==EModalState::Dispatch)
        {
            if (Mission.Decision==SignalLost::DispatchPriority::None)
            {
                if (Press(EKeys::One) || Press(EKeys::A) || Press(EKeys::Left) || Press(EKeys::Up))
                    SelectedPriority=SignalLost::DispatchPriority::DistrictPatrol;
                else if (Press(EKeys::Two) || Press(EKeys::B) || Press(EKeys::Right) || Press(EKeys::Down))
                    SelectedPriority=SignalLost::DispatchPriority::StationPatrol;
                else if (Press(EKeys::Enter))
                {
                    if (Mission.ConfirmDispatch(SelectedPriority)==SignalLost::EventResult::Ok)
                    {
                        SyncMissionVisuals();
                        PlayCue(EMissionCue::DispatchSent);
                    }
                }
                else if (Press(EKeys::Tab))
                {
                    Modal=EModalState::None;
                    bRequireERelease=Down(EKeys::E);
                }
            }
            else
            {
                if (Press(EKeys::Enter) || Press(EKeys::Tab))
                {
                    Modal=EModalState::None;
                    bRequireERelease=Down(EKeys::E);
                }
                else if (Press(EKeys::R))
                {
                    if(Front.Enabled) OpenFront(ECityPage::Restart);
                    else ResetMission(Down(EKeys::E));
                }
            }
        }
        return;
    }
    if (Press(EKeys::H)) HideUI=!HideUI;
    if(FreeRoam && !Photo.Active && !bDroneMode && Press(EKeys::E))
    {
        if(WillowGame.Near(*this)) {WillowGame.Enter(*this);return;}
        if(int Print=ClosestPrint();Print>=0)
        {
            if(Photo.Prints[Print].IsEmpty())
            {
                if(!VisitShop(Print)) SetStatusHint(TEXT("Try the photo walk from the city map."));
            }
            else
            {
                SetPhotoMode(true);
                Photo.Sheet=true;
                if(Showing() && Mounted==15) Photo.EditionTime=int(Life->Clock.Hour*60.);
                LoadPrints();
            }
            return;
        }
        if(int Id=ShopNear();Id>=0) { TalkShop(Id); return; }
        int Kind=0;
        if(int Stop=NearbyService(Kind); Stop>=0) { JoinService(Stop,Kind); return; }
        ChangeSeat();
        return;
    }
    if(Driven>=0)
    {
        if(Press(EKeys::Home) || Press(EKeys::R)) { ResetWalk(); HideUI=false; return; }
        if(Press(EKeys::G)) ToggleSprint();
        LookBack=Down(EKeys::C);
        float MouseX=0,MouseY=0;
        ReadLook(PC,MouseX,MouseY);
        if(FMath::Abs(MouseX)+FMath::Abs(MouseY)>.1f)
        {
            Orbit=FRotator::NormalizeAxis(Orbit+MouseX*.16);
            ChasePitch=FMath::Clamp(ChasePitch-MouseY*.12,-35.,-4.);
            LookTimer=1.3f;
        }
        if((LookTimer-=Dt)<=0 && !Down(EKeys::RightMouseButton))
        {
            Orbit=FMath::FInterpTo(Orbit,0.,Dt,4.);
            ChasePitch=FMath::FInterpTo(ChasePitch,-13.,Dt,4.);
        }
        Drive(FMath::Min(Dt,.125f),Down(EKeys::W)-Down(EKeys::S),Down(EKeys::D)-Down(EKeys::A),
              Down(EKeys::SpaceBar),Down(EKeys::LeftShift));
        return;
    }
    if(!Photo.Active && Press(EKeys::V) && FreeRoam && !bDroneMode) { ThirdPerson=!ThirdPerson; CameraDistance=0; }
    if (Press(EKeys::L)) { bFlashlightOn=!bFlashlightOn; UpdateFlashlight(); PlayCue(EMissionCue::RelaySwitch); }
    if (Press(EKeys::Q)) ToggleLayout();
    if (!Photo.Active && Press(EKeys::F)) { ToggleDrone(); UpdateAvatar(0); }
    if (!FreeRoam && Press(EKeys::G)) { Modal=(Modal==EModalState::Compare)?EModalState::None:EModalState::Compare; HideUI=false; }
    const bool Framing=!Photo.Active && FreeRoam && !bDroneMode && ThirdPerson &&
        (Down(EKeys::LeftControl) || Down(EKeys::RightControl));
    if(Framing)
    {
        if(Press(EKeys::MouseScrollDown)) FollowLength=FMath::Min(1620.,FollowLength*1.25);
        if(Press(EKeys::MouseScrollUp)) FollowLength=FMath::Max(157.,FollowLength*.8);
        if(Press(EKeys::MiddleMouseButton)) FollowLength=321.;
    }
    if (Press(EKeys::LeftBracket) || (!Framing && !Photo.Active && Press(EKeys::MouseScrollDown))) SeekStorm(-0.5f);
    if (Press(EKeys::RightBracket) || (!Framing && !Photo.Active && Press(EKeys::MouseScrollUp))) SeekStorm(0.5f);
    if (!FreeRoam && Press(EKeys::Tab)) {Modal=IsGuideOpen()?EModalState::None:EModalState::Guide; HideUI=false;}
    if (Press(EKeys::Home) || Press(EKeys::R))
    {
        if (Press(EKeys::R) && !FreeRoam)
        {
            if(Front.Enabled && (Mission.GaugeMask || Mission.FuseEverCollected)) OpenFront(ECityPage::Restart);
            else ResetMission(Down(EKeys::E));
        }
        else { bRequireERelease=Down(EKeys::E); ResetWalk(); HideUI=false; }
        return;
    }
    bScanning=!Profile && !Photo.Active && Down(EKeys::RightMouseButton);
    float DX,DY;
    // Isolate the benchmark from desktop cursor motion. Exercise the same look math.
    if (Profile) { DX=Frame==4?100.f:0.f; DY=0; }
    else ReadLook(PC,DX,DY);
    FRotator R=PC->GetControlRotation().GetNormalized();
    const float Sens=Photo.Active?.115f*Photo.Fov/80.f:(bScanning?0.05f:0.115f);
    R.Yaw+=DX*Sens;
    R.Pitch=FMath::Clamp(R.Pitch-DY*Sens,-82.,82.);
    PC->SetControlRotation(R);
    Dt=FMath::Min(Dt,.125f);
    FVector Stick(Down(EKeys::W)-Down(EKeys::S),Down(EKeys::D)-Down(EKeys::A),0);
    FVector Dir=FRotator(0,R.Yaw,0).RotateVector(Stick.GetSafeNormal());
    if (bDroneMode)
    {
        const float Rate=Down(EKeys::LeftShift)?5200.f:2300.f;
        VelocityXY=FMath::Lerp(VelocityXY,Dir*Rate,1-FMath::Exp(-10.f*Dt));
        const float TargetV=(Down(EKeys::SpaceBar)-Down(EKeys::C))*Rate*0.65f;
        DroneVertVel=FMath::Lerp(DroneVertVel,TargetV,1-FMath::Exp(-10.f*Dt));
        FVector P=GetActorLocation();
        FVector Delta(VelocityXY.X*Dt,VelocityXY.Y*Dt,DroneVertVel*Dt);
        const int N=FMath::Max(1,FMath::CeilToInt(Delta.Size()/60.));
        Delta/=N;
        for (int I=0;I<N;++I)
        {
            FVector Q=P; Q.X+=Delta.X; if (!FlightBlocked(Q)) P=Q;
            Q=P; Q.Y+=Delta.Y; if (!FlightBlocked(Q)) P=Q;
            Q=P; Q.Z+=Delta.Z; if (!FlightBlocked(Q)) P=Q;
        }
        SetActorLocation(P);
        UpdateFlashlight();
        UpdateScanner();
        if (!FreeRoam) Sample(Dt,false,false);
        return;
    }
    // Commit a short step-turn only on sharp starts or reversals.
    // Continuous steering and camera orbit stay responsive.
    if(!FreeRoam || !ThirdPerson || Photo.Active || bScanning || JumpZ>0 || Press(EKeys::SpaceBar))
        PivotTurn={};
    else if(!PivotTurn.Active() && !Dir.IsNearlyZero())
    {
        double Arc=FRotator::NormalizeAxis(Dir.Rotation().Yaw-FootYaw);
        if(FMath::Abs(Arc)>(VelocityXY.Size2D()<48.?63.:127.))
            PivotTurn={FootYaw,Arc,0};
    }
    if(PivotTurn.Active())
    {
        PivotTurn.Time+=Dt;
        FootYaw=PivotTurn.Facing();
        VelocityXY=FVector::ZeroVector;
        UpdateAvatar(Dt);
        if(PivotTurn.Progress()>=1.) PivotTurn={};
        return;
    }
    float Pace=FreeRoam?(Down(EKeys::LeftShift)?531.f:199.f):(Down(EKeys::LeftShift)?840.f:455.f);
    float Rate=Pace/(1+FMath::Clamp(Depth(GetActorLocation())*.004f,0.f,.55f));
    VelocityXY=FMath::Lerp(VelocityXY,Dir*Rate,1-FMath::Exp(-16.f*Dt));
    if (Press(EKeys::SpaceBar) && JumpZ==0) JumpSpeed=435;
    JumpSpeed-=1300*Dt;
    JumpZ=FMath::Max(0.f,JumpZ+JumpSpeed*Dt);
    if (!JumpZ) JumpSpeed=0;
    const FVector Before=GetActorLocation();
    Step(VelocityXY*Dt);
    if(FreeRoam) UpdateAvatar(Dt,GetActorLocation()-Before);
    if(Photo.Active)
    {
        Photo.Framed=FrameShop();
        if(Press(EKeys::LeftMouseButton) || Press(EKeys::Enter)) TakePhoto();
    }
    UpdateFlashlight();
    UpdateScanner();
    if (!FreeRoam) Sample(Dt,Down(EKeys::E),Press(EKeys::E));
}
#if !UE_BUILD_SHIPPING
void ASurveyWalker::Verify()
{
    // Test the actual pawn against the imported vehicle bounds and all three routes.
    bool Ok=Blocked(FVector(-6000,2200,0)) && Blocked(FVector(-5400,664,0)) &&
        !Blocked(FVector(-31500,0,0)) && Blocked(FVector(-100001,0,0)) && FMath::Abs(Depth(Bay::Sites[0])-83.26)<.1;
    for(int K=1;K<=4;K++)
    {
        FVector Stop=Districts::Stop(K);
        Ok &= Districts::Zone(Stop)==K && !Blocked(Stop) && CanLandAt(Stop) && Depth(Stop)<0;
    }
    for(int D=-100000; D<=100000; D+=100)
        if(D<Southbank::Bottom || D>Southbank::Top) Ok &= !Blocked(FVector(D,0,0)) || FMath::Abs(D)<31500;
    auto UnderCover=[this](FVector Location){
        for(const FBox& B:Shelters) if(B.IsInside(Location)) return true;
        return false;
    };
    Ok &= UnderCover(FVector(-4997,1180,170)) && !UnderCover(FVector(-4997,1010,170))
        && UnderCover(FVector(5100,0,300)) && !UnderCover(FVector(-4997,1180,410));
    {
        const FVector Center=Court::Origin();
        auto Site=[this,Center](double X,double Y,double H=0.)
        {
            FVector P=Center+FVector(X,Y,0);
            P.Z=ActiveGround(P)+H;
            return P;
        };
        bool Pass=true;
        auto Check=[&](bool Valid,const TCHAR* What)
        {
            if(!Valid) { Pass=false; UE_LOG(LogTemp,Warning,TEXT("COURT failed %s"),What); }
        };
        Check(Blocked(Site(1480,1490)),TEXT("building footprint"));
        Check(Blocked(Site(2676,570)),TEXT("planter"));
        // Four approaches lead to the central inlay, including the drone path.
        for(int D=-3160;D<=3160;D+=20)
        {
            if(Blocked(Site(D,0)) || Blocked(Site(0,D)) || FlightBlocked(Site(0,D,430)))
            {
                UE_LOG(LogTemp,Warning,TEXT("COURT axis at %d north=%d east=%d flight=%d"),D,
                    Blocked(Site(D,0)),Blocked(Site(0,D)),FlightBlocked(Site(0,D,430)));
                Pass=false;
            }
        }
        Check(!Blocked(Site(2490,1490)),TEXT("door approach"));
        Check(UnderCover(Site(2490,1490,170)),TEXT("shelter"));
        Check(FlightBlocked(Site(2490,1490,331)),TEXT("canopy collision"));
        Check(!CanLandAt(Site(2490,1490,750)),TEXT("canopy descent"));
        Check(CanLandAt(Site(0,0,475)),TEXT("centre landing"));
        Check(!FlightBlocked(Site(1480,1490,4000)),TEXT("above roof"));
        Check(FlightBlocked(Site(1480,1490,1300)),TEXT("upper floor"));
        Check(!CanLandAt(Site(1480,1490,4000)),TEXT("roof landing"));
        SetActorLocation(Site(2490,1490));
        ToggleDrone();
        Check(!bDroneMode,TEXT("canopy launch"));
        SetActorLocation(Site(0,0));
        ToggleDrone();
        Check(bDroneMode,TEXT("launch"));
        ToggleDrone();
        Check(!bDroneMode,TEXT("land"));
        ResetWalk();
        FVector Square=Court::Plaza(), Summit=Court::Summit();
        Square.Z=ActiveGround(Square);
        Summit.Z=ActiveGround(Summit);
        for(int D=-3100;D<=3100;D+=20)
        {
            const FVector P=Square+FVector(D,0,0);
            Check(!Blocked(P) && !FlightBlocked(P+FVector(0,0,430)),TEXT("plaza promenade"));
        }
        Check(Blocked(Square+FVector(-1750,1820,0)),TEXT("hotel"));
        Check(Blocked(Square+FVector(0,576,0)),TEXT("portal base"));
        Check(FlightBlocked(Square+FVector(0,0,1190)),TEXT("portal arch"));
        Check(!CanLandAt(Square+FVector(0,0,2000)),TEXT("portal descent"));
        Check(CanLandAt(Square+FVector(1550,0,900)),TEXT("plaza landing"));
        Check(Blocked(Summit) && FlightBlocked(Summit+FVector(0,0,18500)),TEXT("tower and spire"));
        Check(!FlightBlocked(Summit+FVector(0,0,20200)),TEXT("spire clearance"));
        Check(UnderCover(Summit+FVector(-2030,0,170)),TEXT("lobby canopy"));
        FVector Yard=Court::Freight(), Works=Court::Depot();
        Yard.Z=ActiveGround(Yard);
        Works.Z=ActiveGround(Works);
        for(int D=-3100;D<=3100;D+=20)
        {
            Check(!Blocked(Yard+FVector(0,D,0)),TEXT("crane aisle"));
            for(int Offset:{-140,0,140})
                Check(!Blocked(Yard+FVector(D,-980+Offset,0)),TEXT("depot link"));
            Check(!Blocked(Works+FVector(0,D,0)),TEXT("works aisle"));
        }
        Check(Blocked(Yard+FVector(780,1580,0)),TEXT("cargo stack"));
        Check(Blocked(Yard+FVector(2030,0,0)),TEXT("crane leg"));
        Check(!FlightBlocked(Yard+FVector(0,0,1600)) && FlightBlocked(Yard+FVector(0,0,2800)),TEXT("gantry clearance"));
        Check(!CanLandAt(Yard+FVector(0,0,3840)) && CanLandAt(Yard+FVector(0,-980,1400)),TEXT("yard descent"));
        Check(FlightBlocked(Yard+FVector(896,0,1450)),TEXT("hoist"));
        Check(FlightBlocked(Works+FVector(0,-160,745)),TEXT("pipe bridge"));
        Check(UnderCover(Works+FVector(1540,1320,160)) && !Blocked(Works+FVector(1540,1320,0)),TEXT("dock shelter"));
        FVector Grove=Court::Green(), Beds=Court::Gardens(), Campus=Court::School();
        Grove.Z=ActiveGround(Grove);
        Beds.Z=ActiveGround(Beds);
        Campus.Z=ActiveGround(Campus);
        for(int D=-11000;D<=3100;D+=20)
        {
            for(int Offset:{-135,0,135})
                Check(!Blocked(Grove+FVector(D,Offset,0)),TEXT("park crossing"));
            if(D>=-3100) Check(!Blocked(Grove+FVector(0,D,0)),TEXT("bandstand path"));
        }
        for(int D=-3050;D<=8050;D+=20)
            for(int Offset:{-110,0,110})
                Check(!Blocked(Beds+FVector(Offset,D,0)),TEXT("school path"));
        FVector Crossing(CityPlan::CrossingX,CityPlan::CrossingY,0);
        Check(FMath::IsNearlyEqual(ActiveGround(Crossing),Crossing.X*.00055+Crossing.Y*.002+15.),TEXT("raised table"));
        Check(UnderCover(Grove+FVector(0,0,165)) && !CanLandAt(Grove+FVector(0,0,1570)),TEXT("bandstand shelter and descent"));
        Check(FlightBlocked(Grove+FVector(0,0,1100)) && !FlightBlocked(Grove+FVector(0,0,1520)),TEXT("lantern"));
        Check(FlightBlocked(Beds+FVector(0,0,338)) && !Blocked(Beds),TEXT("pergola"));
        Check(Blocked(Court::RowHomes()+FVector(0,1660,0)),TEXT("terrace"));
        Check(Blocked(Campus+FVector(0,1300,0)) && UnderCover(Campus+FVector(0,30,167)),TEXT("school entrance"));
        for(int Y=-31200;Y<=31200;Y+=40)
        {
            Check(!Blocked(FVector(-83500,Y,0)),TEXT("continuous promenade"));
            Check(!Blocked(FVector(-90750,Y,0)),TEXT("south bank"));
        }
        for(int Y=-24000;Y<=24000;Y+=8000)
        {
            if(Southbank::OnBridge(Y))
            {
                for(int X=-92250;X<=-75250;X+=25)
                    for(int Offset:{-730,0,730})
                        Check(!Blocked(FVector(X,Y+Offset,0)),TEXT("bridge crossing"));
                FVector P(Southbank::Centre,Y,0);
                P.Z=ActiveGround(P);
                Check(FlightBlocked(P+FVector(0,0,1750)) && !CanLandAt(P+FVector(0,0,2700)),TEXT("arch descent"));
                Check(!FlightBlocked(P+FVector(0,0,490)),TEXT("bridge underpass"));
            }
            else
            {
                for(int X=-86200;X<=-81600;X+=25) Check(!Blocked(FVector(X,Y,0)),TEXT("pier approach"));
                Check(Blocked(FVector(-86340,Y,0)),TEXT("pier rail"));
                FVector P(Southbank::Centre,Y,0);
                Check(Blocked(P) && !CanLandAt(P+FVector(0,0,1000)) && !FlightBlocked(P+FVector(0,0,1000)),TEXT("open water"));
            }
        }
        Check(Blocked(FVector(-84240,4000,0)) && Blocked(FVector(-90255,4000,0)),TEXT("bank rails"));
        Check(Blocked(FVector(-81270,12000,0)),TEXT("beacon footprint"));
        FVector MarketStop=Districts::Stop(0);
        MarketStop.Z=ActiveGround(MarketStop);
        Check(!Blocked(MarketStop) && CanLandAt(MarketStop+FVector(0,0,424)),TEXT("market arrival"));
        SetActorLocation(MarketStop);
        ToggleDrone();
        Check(bDroneMode,TEXT("market launch"));
        if(bDroneMode) ToggleDrone();
        Check(!bDroneMode,TEXT("market landing"));
        ResetWalk();
        for(FVector Centre:{Court::Arcade(),Court::Theatre()})
        {
            Centre.Z=ActiveGround(Centre);
            for(int D=-3100;D<=3100;D+=25)
                for(int Offset:{-110,0,110})
                    Check(!Blocked(Centre+FVector(D,Offset,0)) && !Blocked(Centre+FVector(Offset,D,0)),TEXT("market lanes"));
            Check(Blocked(Centre+FVector(291,730,0)),TEXT("stall counter"));
            Check(UnderCover(Centre+FVector(0,0,161)),TEXT("market shelter"));
            Check(!FlightBlocked(Centre+FVector(0,0,234)) && FlightBlocked(Centre+FVector(0,0,380)),TEXT("lantern clearance"));
            Check(!CanLandAt(Centre+FVector(0,0,8800)),TEXT("arcade roof descent"));
        }
        Check(Blocked(FVector(4088,33740,0)) && !Blocked(FVector(4100,36000,0)),TEXT("station entrances"));
        Check(!CanLandAt(FVector(4490,36000,1800)) && FlightBlocked(FVector(5100,36000,950)),TEXT("market railway"));
        UE_LOG(LogTemp,Display,TEXT("LUCID COURT %s obstacles=%d"),Pass?TEXT("PASS"):TEXT("FAIL"),CourtObstacles.Num());
        Ok &= Pass;
    }
    StormFrame=0;
    Ok &= Depth(Bay::Sites[0])<.01f && WetRoad && Drops && Mist;
    StormFrame=30;
    Ok &= Depth(Bay::Sites[0])>83.f && Depth(Bay::Sites[0],1)>=0;
    StormFrame=24;
    for (FVector Site:Bay::Sites)
    {
        for (FVector Goal:{FVector(GetActorLocation().X,195,0),FVector(Site.X,195,0),Site})
        {
            for (int I=0; I<220; I++)
            {
                FVector D=Goal-GetActorLocation(); D.Z=0;
                if (D.Size()<2) break;
                Step(D.GetClampedToMaxSize(85));
                auto P=GetActorLocation();
                Ok &= !Blocked(P) && FMath::Abs(P.Z-Bay::Ground(P))<.05;
            }
        }
        // Verify early hold release cancels progress without awarding a gauge.
        for(int I=0;I<10;I++) Sample(1.f/30,true);
        const uint8 Before=Mission.GaugeMask;
        Sample(1.f/30,false);
        Ok &= Progress==0.f && Mission.GaugeMask==Before;
        // Hold through completion, then confirm holding cannot chain-trigger.
        for(int I=0;I<24;I++) Sample(1.f/30,true);
        Ok &= bRequireERelease;
        Sample(1.f/30,false);
        Ok &= !bRequireERelease;
    }
    Ok &= Mission.GaugeMask==SignalLost::AllGaugesMask;
    // Blocking modal must cancel partial hold and clear focus cleanly.
    Modal=EModalState::Relay;
    Progress=0.5f;
    Sample(1.f/30,true,true);
    Ok &= Progress==0.f && FocusedTarget==EInteractId::None;
    Modal=EModalState::None;
    // Verify mission prop sidewalk approaches are walkable and unobstructed.
    struct FPropCheck { FVector Prop; FVector Approach; };
    const FPropCheck Checks[]={
        {Bay::SpareFusePos,  Bay::SpareFusePos+FVector(-135,0,0)},
        {Bay::WestRelayPos,  Bay::WestRelayPos+FVector(135,0,0)},
        {Bay::HarborTermPos, Bay::HarborTermPos+FVector(-135,0,0)},
    };
    for (const FPropCheck& C:Checks)
    {
        FVector End=C.Prop; End.Z=Bay::Ground(End)+120.;
        FVector Eye=C.Approach; Eye.Z=Bay::Ground(Eye)+174.;
        Ok &= !Blocked(C.Approach) && HasLineOfSight(Eye,End);
    }
    Ok &= PropRoot!=nullptr && SpareFuseMesh!=nullptr;
    // Radio queue should pop R01 once and clear cleanly on reset.
    const uint8 FinalMask=Mission.GaugeMask;
    Mission.Reset();
    ClearRadioDisplay();
    SyncMissionVisuals();
    UpdateRadio(0.05f);
    Ok &= ActiveRadio==SignalLost::RadioId::R01 && RadioTimer>0.f && !Mission.HasRadio();
    UpdateRadio(10.f);
    Ok &= ActiveRadio==SignalLost::RadioId::None;
    // Item 6: East Market fuse pickup flow, range/facing checks, empty state, idempotency, reset.
    {
        const FVector Approach=Bay::SpareFusePos+FVector(-135,0,0);
        const FVector TooFar=Bay::SpareFusePos+FVector(-340,0,0);
        auto PlaceAt=[this](FVector Pos,float Yaw)
        {
            Pos.Z=Bay::Ground(Pos);
            SetActorLocation(Pos);
            if (Controller) Controller->SetControlRotation(FRotator(-8,Yaw,0));
        };
        PlaceAt(Approach,180.f); // Facing away -> must not focus cabinet.
        Ok &= FindBestInteractable()!=EInteractId::SpareFuse;
        PlaceAt(TooFar,0.f); // Out of range -> must not focus cabinet.
        Ok &= FindBestInteractable()!=EInteractId::SpareFuse;
        PlaceAt(Approach,0.f); // Early visit before East gauge -> prerequisite hint, no pickup.
        Ok &= FindBestInteractable()==EInteractId::SpareFuse;
        bRequireERelease=false;
        Sample(1.f/30,true,true);
        Ok &= !Mission.FuseEverCollected && StatusHint.Contains(TEXT("East Market gauge"))
            && SpareFuseMesh->IsVisible() && bRequireERelease;
        Sample(1.f/30,false,false);
        // Log East gauge, then verify held E (no fresh press) cannot pick up.
        Mission.RecordGauge(SignalLost::GaugeEast,720.f,83.26f,30.03f);
        bRequireERelease=true;
        Sample(1.f/30,true,true);
        Ok &= !Mission.FuseEverCollected;
        // Release E, then fresh press collects fuse once and empties cabinet.
        Sample(1.f/30,false,false);
        Sample(1.f/30,true,true);
        Ok &= Mission.FuseEverCollected && Mission.FuseInInventory
            && Mission.CurrentStage==SignalLost::Stage::WestStation
            && !SpareFuseMesh->IsVisible()
            && FuseLabel && FuseLabel->Text.ToString().Contains(TEXT("EMPTY"))
            && Mission.WasRadioQueued(SignalLost::RadioId::R03);
        // Revisit / repeat press must not duplicate or re-target collected cabinet.
        Sample(1.f/30,false,false);
        Ok &= FindBestInteractable()!=EInteractId::SpareFuse;
        Mission.Reset();
        SyncMissionVisuals();
        Ok &= !Mission.FuseEverCollected && SpareFuseMesh->IsVisible()
            && FuseLabel && FuseLabel->Text.ToString().Contains(TEXT("FUSE"));
    }
    // Items 7-10: West Relay puzzle, Harbor anomaly, fixed 15:00 endpoint, both endings, Home & Reset.
    {
        // Fixed 15:00 raised-road reference depths must match depths.bin (no hardcoded UI constants).
        const float EM15=DepthAt(Bay::Sites[0],30.f,0);
        const float WS15=DepthAt(Bay::Sites[1],30.f,0);
        const float HE15=DepthAt(Bay::Sites[2],30.f,0);
        Ok &= FMath::Abs(EM15-107.09f)<0.15f && FMath::Abs(WS15-13.46f)<0.15f && FMath::Abs(HE15-116.63f)<0.15f;

        auto RunMissionCheck=[&](SignalLost::DispatchPriority Choice,SignalLost::RadioId BranchLine,const TCHAR* ExpectedTag)
        {
            ResetMission();
            // West relay without fuse -> hint, stays Offline.
            ActivateInteractable(EInteractId::WestRelay);
            Ok &= Mission.Relay==SignalLost::RelayState::Offline && Modal==EModalState::None
                && StatusHint.Contains(TEXT("fuse required"));
            // Harbor terminal before relay -> blocked cleanly.
            ActivateInteractable(EInteractId::HarborTerminal);
            Ok &= !Mission.AnomalyInspected && Modal==EModalState::None;
            // East gauge + fuse.
            Mission.RecordGauge(SignalLost::GaugeEast,720.f,DepthAt(Bay::Sites[0],24.f,0),DepthAt(Bay::Sites[0],24.f,1));
            ActivateInteractable(EInteractId::SpareFuse);
            Ok &= Mission.FuseInInventory && !SpareFuseMesh->IsVisible();
            // Install fuse -> FuseInstalled, opens Relay, persists after closing modal.
            ActivateInteractable(EInteractId::WestRelay);
            Ok &= Mission.Relay==SignalLost::RelayState::FuseInstalled && !Mission.FuseInInventory
                && Modal==EModalState::Relay && RelayLabel && RelayLabel->Text.ToString().Contains(TEXT("FUSED"));
            Mission.ToggleCircuit(0);
            Mission.ToggleCircuit(2);
            Modal=EModalState::None;
            ActivateInteractable(EInteractId::WestRelay);
            Ok &= Mission.CircuitMask==0b0101 && Modal==EModalState::Relay;
            // Wrong config fails cleanly; adding D solves to Online once.
            Ok &= Mission.ConfirmCircuit()==SignalLost::EventResult::WrongCircuits;
            Mission.ToggleCircuit(3);
            Ok &= Mission.ConfirmCircuit()==SignalLost::EventResult::Ok
                && Mission.ConfirmCircuit()==SignalLost::EventResult::RelayAlreadyOnline;
            SyncMissionVisuals();
            Ok &= Mission.Relay==SignalLost::RelayState::Online
                && RelayLabel && RelayLabel->Text.ToString().Contains(TEXT("ONLINE"));
            // Harbor before West gauge -> blocked.
            ActivateInteractable(EInteractId::HarborTerminal);
            Ok &= !Mission.AnomalyInspected;
            // Log West gauge + inspect anomaly -> opens HarborLog & saves evidence.
            Mission.RecordGauge(SignalLost::GaugeWest,780.f,DepthAt(Bay::Sites[1],24.f,0),DepthAt(Bay::Sites[1],24.f,1));
            ActivateInteractable(EInteractId::HarborTerminal);
            Ok &= Mission.AnomalyInspected && Modal==EModalState::HarborLog
                && HarborLabel && HarborLabel->Text.ToString().Contains(TEXT("LOG SAVED"))
                && Mission.WasRadioQueued(SignalLost::RadioId::R08);
            // Missing Harbor gauge -> cannot dispatch yet.
            Ok &= !Mission.CanOpenReport();
            Mission.RecordGauge(SignalLost::GaugeHarbor,840.f,DepthAt(Bay::Sites[2],24.f,0),DepthAt(Bay::Sites[2],24.f,1));
            Ok &= Mission.CanOpenReport();
            Modal=EModalState::None;
            ActivateInteractable(EInteractId::HarborTerminal);
            Ok &= Modal==EModalState::Dispatch;
            // Confirm branch once; repeat confirm fails cleanly.
            Ok &= Mission.ConfirmDispatch(Choice)==SignalLost::EventResult::Ok;
            SyncMissionVisuals();
            Ok &= Mission.CurrentStage==SignalLost::Stage::Complete
                && Mission.Decision==Choice && Mission.WasRadioQueued(BranchLine)
                && Mission.WasRadioQueued(SignalLost::RadioId::R11)
                && HarborLabel && HarborLabel->Text.ToString().Contains(ExpectedTag);
            const auto Alt=Choice==SignalLost::DispatchPriority::DistrictPatrol
                ? SignalLost::DispatchPriority::StationPatrol
                : SignalLost::DispatchPriority::DistrictPatrol;
            Ok &= Mission.ConfirmDispatch(Alt)==SignalLost::EventResult::AlreadyDone;
            // Home (ResetWalk) preserves all mission facts.
            ResetWalk();
            Ok &= Mission.CurrentStage==SignalLost::Stage::Complete && Mission.Decision==Choice
                && Mission.GaugeMask==SignalLost::AllGaugesMask && Mission.AnomalyInspected
                && Mission.Relay==SignalLost::RelayState::Online && Modal==EModalState::None;
        };
        RunMissionCheck(SignalLost::DispatchPriority::DistrictPatrol,SignalLost::RadioId::R10A,TEXT("DISPATCHED"));
        RunMissionCheck(SignalLost::DispatchPriority::StationPatrol,SignalLost::RadioId::R10B,TEXT("DISPATCHED"));
        // ResetMission restores every mission flag & prop visual cleanly.
        bFlashlightOn=true; UpdateFlashlight();
        Ok &= Flashlight && Flashlight->IsVisible();
        // Phase D checks: Q double-toggle exactness, storm seek clamp, drone bounds & landing, scanner.
        {
            const FVector OrigLoc=GetActorLocation();
            const double RaisedZ=ActiveGround(FVector(-5850,0,0));
            const double LevelZ=Bay::Ground(FVector(-5850,0,0),1);
            Ok &= FMath::Abs((RaisedZ-LevelZ)-32.)<0.01;
            ToggleLayout();
            Ok &= LayoutMode==1 && FMath::Abs(ActiveGround(FVector(-5850,0,0))-LevelZ)<0.01;
            ToggleLayout();
            Ok &= LayoutMode==0 && FMath::Abs(ActiveGround(FVector(-5850,0,0))-RaisedZ)<0.01;
            Ok &= FVector::Dist(GetActorLocation(),OrigLoc)<0.01;
            SeekStorm(10.f);
            Ok &= FMath::IsNearlyEqual(StormFrame,30.f) && !Playback;
            SeekStorm(-40.f);
            Ok &= FMath::IsNearlyEqual(StormFrame,0.f);
            StormFrame=24.f;
            // Scanner hit test on open East Market street vs sky.
            SetActorLocation(FVector(-3250,450,ActiveGround(FVector(-3250,450,0))));
            if (Controller) Controller->SetControlRotation(FRotator(-10,82,0));
            bScanning=true; UpdateScanner();
            Ok &= bScanHit && ScanRaisedMm>=0.f && ScanLevelMm>=0.f;
            if (Controller) Controller->SetControlRotation(FRotator(35,0,0));
            UpdateScanner();
            Ok &= !bScanHit && ScanStatus.Contains(TEXT("NO STREET"));
            bScanning=false;
            // Drone launch, railway deck blocking, unsafe roof landing refusal, clean street landing.
            SetActorLocation(FVector(-5850,0,ActiveGround(FVector(-5850,0,0))));
            ToggleDrone();
            Ok &= bDroneMode && FlightBlocked(FVector(5100,0,900)) && !FlightBlocked(FVector(5100,0,400)) && !FlightBlocked(FVector(5100,0,1600));
            Ok &= !CanLandAt(FVector(5100,0,1600)) && !CanLandAt(FVector(-6000,2200,1600));
            Ok &= CanLandAt(FVector(-5850,0,1600));
            ToggleDrone();
            Ok &= !bDroneMode;
            // Minimax engineering tradeoff check at 15:00.
            const float WorstRaised=FMath::Max3(EM15,WS15,HE15);
            const float WorstLevel=FMath::Max3(DepthAt(Bay::Sites[0],30.f,1),DepthAt(Bay::Sites[1],30.f,1),DepthAt(Bay::Sites[2],30.f,1));
            Ok &= FMath::Abs((WorstRaised-WorstLevel)-78.96f)<0.2f;
        }
        ResetMission();
        Ok &= Flashlight && !bFlashlightOn && !Flashlight->IsVisible();
        Ok &= LayoutMode==0 && !bDroneMode && !bScanning;
        Ok &= CueAudio!=nullptr && GaugeDotMats[0]!=nullptr && RelayLedMats[0]!=nullptr;
        Ok &= Mission.CurrentStage==SignalLost::Stage::EastMarket && Mission.GaugeMask==0
            && Mission.Relay==SignalLost::RelayState::Offline && !Mission.AnomalyInspected
            && !Mission.FuseEverCollected && Mission.Decision==SignalLost::DispatchPriority::None
            && SpareFuseMesh->IsVisible()
            && FuseLabel && FuseLabel->Text.ToString().Contains(TEXT("FUSE"))
            && RelayLabel && RelayLabel->Text.ToString().Contains(TEXT("OFFLINE"))
            && HarborLabel && HarborLabel->Text.ToString().Contains(TEXT("OFFLINE"));
    }
    UE_LOG(LogTemp,Display,TEXT("LUCID WALK TEST %s mask=%d"),Ok?TEXT("PASS"):TEXT("FAIL"),int(FinalMask));
    ResetMission();
}
void ASurveyWalker::RunRoute(float Dt)
{
    // 30 stationary warmup frames, walk to the crossing, turn east, log gauge.
    ++Frame;
    double Now=FPlatformTime::Seconds();
    static const bool Full=FParse::Param(FCommandLine::Get(),TEXT("FullSurvey"));
    if (FParse::Param(FCommandLine::Get(),TEXT("SurveyCapture")))
    {
        if (Frame==25 || Frame==125 || Frame==249 || (!Full && (Frame==270 || Frame==286)) ||
            (Full && (Frame==798 || Frame==929 || Frame==1170 || Frame==1335)))
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Walk%d.png"),Frame),false,false);
        if (!Full && Frame==282) Modal=EModalState::Guide;
    }
    if (Frame==30) { Previous=Now; }
    if (Frame<=30) return;
    const int I=Frame-30;
    if (I>(Full?1290:240)) return;
    Timings.Add(Now-Previous);
    Previous=Now;
    // Every segment uses the same collision and survey checks as a walking player.
    if (I<=120) Step(FVector(23.75,0,0));
    else if (I<=200) Step(FVector(0,21,0));
    else if (I>240 && I<=330) Step(FVector(0,-1680./90,0));
    else if (I>330 && I<=650) Step(FVector(25,0,0));
    else if (I>650 && I<=750) Step(FVector(0,-21,0));
    else if (I>780 && I<=880) Step(FVector(0,21,0));
    else if (I>880 && I<=1200)
    {
        // Pass the queue on its right before rejoining the crossing.
        const double East=195.+190.*FMath::SmoothStep(880.,903.,double(I));
        const double North=4750.+25.*(I-880);
        FVector Here=GetActorLocation();
        Step(FVector(North-Here.X,East-Here.Y,0).GetClampedToMaxSize(28));
    }
    else if (I>1200 && I<=1260)
    {
        FVector Here=GetActorLocation();
        Step(FVector(12750.-Here.X,1395.-Here.Y,0).GetClampedToMaxSize(21));
    }
    auto Turn=[I](double From,double To){return FMath::SmoothStep(From,To,double(I));};
    double Yaw=90*Turn(83,139)+180*Turn(240,285)+90*Turn(300,357)
        -90*Turn(612,665)+180*Turn(780,821)-90*Turn(846,908)+90*Turn(1162,1215);
    Controller->SetControlRotation(FRotator(-5,Yaw,0));
    Sample(1.f/30,(I>200 && I<=240) || (I>750 && I<=780) || I>1260);
    if (I==240 || I==780 || I==1290)
    {
        auto Report=[&](int Start,int End,const TCHAR* Label)
        {
            TArray<double> Leg;
            Leg.Append(Timings.GetData()+Start,End-Start);
            double Seconds=0;
            int OverBudget=0;
            for(double T:Leg)
            {
                Seconds+=T;
                if (T>1./30.) ++OverBudget;
            }
            Leg.Sort();
            UE_LOG(LogTemp,Display,TEXT("LUCID %s %.2f FPS, p95 %.2f ms, mask=%d, east=%.0f north=%.0f, over 33.33 ms=%d/%d, max=%.2f ms"),
                Label,Leg.Num()/Seconds,Leg[FMath::CeilToInt(.95*Leg.Num())-1]*1000,int(Mission.GaugeMask),
                GetActorLocation().Y,GetActorLocation().X,OverBudget,Leg.Num(),Leg.Last()*1000.);
        };
        if (I==240) Report(0,I,TEXT("ROUTE"));
        if (I==780) Report(240,I,TEXT("WEST"));
        if (I==1290)
        {
            Report(780,I,TEXT("HARBOR"));
            Report(0,I,TEXT("FULL"));
        }
    }
}


#endif
FMenuTarget ASurveyHUD::Pick(float X,float Y) const
{
    for(int I=Targets.Num()-1;I>=0;--I)
        if(Targets[I].Bounds.IsInside(FVector2D(X,Y))) return Targets[I];
    return {};
}

void ASurveyHUD::DrawHUD()
{
    Super::DrawHUD();
    Targets.Reset();
    ASurveyWalker* W=Cast<ASurveyWalker>(GetOwningPawn());
    if (!Canvas || !W || (W->HideUI && !W->Front.Open()) ||
        (!W->Photo.PendingFile.IsEmpty() && W->Photo.PendingFace!=Chroma::EditionShot)) return;
    const float S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    if (S<=0) return;
    const float Width=Canvas->SizeX/S, Height=Canvas->SizeY/S, Mid=Width*.5f;
#include "HudKit.inl"
    if(W->Front.Page!=ECityPage::Guide && CoverPhoto) {CoverPhoto=nullptr;CoverIndex=-1;}
    if(W->Front.Open())
    {
#include "FrontHUD.inl"
        return;
    }
    ON_SCOPE_EXIT
    {
        if(W->Front.AwardTime>0 && !W->Photo.Active && !W->Shops.Active() && !W->WillowGame.Game.Active() &&
           W->Modal==EModalState::None && !W->CityMap && !W->Garage && !W->Ride.Active() &&
           !PlayerOwner->IsInputKeyDown(EKeys::Tab))
        {
            const bool Full=W->Front.Book.Complete();
            const float Alpha=FMath::SmoothStep(0.f,.45f,W->Front.AwardTime);
            const FString Title=Full?FString(TEXT("City pass complete")):
                FString::Printf(TEXT("City pass    ·    %d / 7 stamps"),Local::Log::Total(W->Front.Book[CityBook::Log::Stamps]));
            const FString Message=Full?FString(TEXT("Bay Mint unlocked in the garage")):
                FString::Printf(TEXT("%s    ·    Esc for guide"),FCityFront::ActivityName(W->Front.LastAward));
            Panel(Mid-165,26,330,73,Alpha);
            Text(Title,Mid,39,20,Fade(Full?Gold:Green,Alpha),true,true);
            Text(Message,Mid,68,16,Fade(White,Alpha),true);
        }
        if(W->Front.Fade>0) Rect(0,0,Width,Height,Fade(Ink,W->Front.Fade/.36f));
    };
    auto Millimeters=[&](FVector P,int L=0)
    {
        float Value=W->Depth(P,L);
        return Value<0 ? FString(TEXT("--")) : FString::Printf(TEXT("%.0f mm"),Value);
    };
    const FVector Here=W->GetActorLocation();
    if(W->WillowGame.Game.Active())
    {
#include "WillowHUD.inl"
        return;
    }
    if(W->Shops.Active())
    {
#include "ShopHUD.inl"
        return;
    }
    if(W->Photo.Active)
    {
        if(W->Photo.EditionTime>=0)
        {
#include "EditionHUD.inl"
            return;
        }
#include "ChromaHUD.inl"
        return;
    }
    if(W->CityMap || (W->FreeRoam && !W->Ride.Active() && W->PinnedStop>=0 && W->Circuit<0 && !W->Garage && !PlayerOwner->IsInputKeyDown(EKeys::Tab)))
    {
#include "StreetMap.inl"
    }
    if(W->FreeRoam)
    {

        const TCHAR* Place=Districts::Names[Districts::Zone(Here)];
        if(PrintArcade::Inside(Here.X,Here.Y)) Place=W->Showing()?TEXT("Night Edition"):TEXT("Print Gallery");
        if(Court::InLot(Here,Court::Arcade())) Place=TEXT("Lantern Arcade");
        else if(Court::InLot(Here,Court::Theatre())) Place=TEXT("Palace Lane");
        else if(Court::AtStation(Here)) Place=TEXT("Market Station");
        else if(Southbank::InDistrict(Here.X,Here.Y))
        {
            Place=TEXT("Lantern Quay");
            if(FMath::Abs(Here.X-Southbank::Centre)<Southbank::Bank)
            {
                if(Southbank::OnBridge(Here.Y)) Place=Here.Y<0?TEXT("Copper Bridge"):TEXT("Tide Bridge");
                else if(Southbank::OnPier(Here.X,Here.Y)) Place=TEXT("Lantern Piers");
                else Place=TEXT("Southbank Inlet");
            }
        }
        else if(Court::InLot(Here,Court::Green())) Place=TEXT("Willow Green");
        else if(Court::InLot(Here,Court::Gardens())) Place=TEXT("Willow Gardens");
        else if(Court::InLot(Here,Court::RowHomes())) Place=TEXT("Hearth Row");
        else if(Court::InLot(Here,Court::School())) Place=TEXT("Willow School");
        else if(Court::InLot(Here,Court::Freight())) Place=TEXT("Freight Yard 09");
        else if(Court::InLot(Here,Court::Depot())) Place=TEXT("Bay Tool Works");
        else if(Court::InLot(Here,Court::Plaza())) Place=TEXT("Exchange Square");
        else if(Court::InLot(Here,Court::Summit())) Place=TEXT("Meridian Tower");
        else if(Court::InLot(Here,Court::Origin())) Place=TEXT("Alder Court");
#include "SandboxHUD.inl"
        return;
    }
    const FString ObjText=UTF8_TO_TCHAR(W->Mission.ObjectiveText());
    int Seconds=FMath::RoundToInt(W->StormFrame*30);
    FString Clock=FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60);
    if (W->Modal==EModalState::None)
    {
        const float CardW=376;
        const auto ObjLines=WrapText(ObjText,CardW-40.f,19.f);
        const float BarY=84+ObjLines.Num()*24;
        Panel(28,28,CardW,BarY-8);
        Text(TEXT("Signal Lost"),47,42,18,Green,false,true);
        EndText(FString::Printf(TEXT("%d / 3 gauges"),W->Mission.LoggedGaugeCount()),28+CardW-19,43,16,Muted);
        for(int L=0;L<ObjLines.Num();++L) Text(ObjLines[L],47,68+L*24,19,White);
        const float SegW=(CardW-52)/3.f;
        for(int J=0;J<3;J++)
            Round(47+J*(SegW+7),BarY,SegW,4,2,W->Mission.IsGaugeLogged(J)?Green:Rule);
        Panel(Width-260,28,232,93);
        Text(TEXT("Street depth"),Width-242,42,16,Muted);
        EndText(Clock,Width-46,42,17,Muted);
        Text(Millimeters(Here),Width-243,63,26,White,false,true);
        const TCHAR* Modes[]={TEXT("Auto"),TEXT("Downpour"),TEXT("Break"),TEXT("Drizzle")};
        FString Conditions=FString(Modes[W->WeatherMode])+(W->LayoutMode?TEXT("   ·   Level road"):TEXT("   ·   Raised road"));
        if(W->bFlashlightOn) Conditions+=TEXT("   ·   Light on");
        Text(Conditions,Width-242,94,15,Muted);
        if(W->Playback) EndText(TEXT("Replay"),Width-46,68,16,Green);
        Panel(28,Height-74,276,46);
        float NX=HintKey(TEXT("Tab"),TEXT("Field notes"),42,Height-64);
        HintKey(TEXT("G"),TEXT("Compare"),NX,Height-64);
        float BottomTop=Height-29;
        if (W->bScanning)
        {
            const float SW=304.f, SH=W->bScanHit?104.f:54.f;
            const float SY=Height*.5f+24.f;
            Panel(Mid-SW*.5f,SY,SW,SH);
            if (W->bScanHit)
            {
                const float Diff=W->ScanLevelMm-W->ScanRaisedMm;
                Text(FString::Printf(TEXT("Scanner   ·   %.0f m   ·   %s"),W->ScanDistM,*Clock),Mid,SY+12,13,Gold,true);
                Text(FString::Printf(TEXT("Raised  %.1f mm      Level  %.1f mm"),W->ScanRaisedMm,W->ScanLevelMm),Mid,SY+38,16,White,true);
                Text(FString::Printf(TEXT("Difference    %+.1f mm"),Diff),Mid,SY+68,15,Diff<0?Green:Gold,true);
            }
            else
            {
                Text(W->ScanStatus.IsEmpty()?TEXT("SCANNING..."):W->ScanStatus,Mid,SY+19,15,Muted,true);
            }
            DrawLine((Mid-14)*S,Height*.5f*S,(Mid-4)*S,Height*.5f*S,FLinearColor(.18f,.82f,1.f),2.f*S);
            DrawLine((Mid+4)*S,Height*.5f*S,(Mid+14)*S,Height*.5f*S,FLinearColor(.18f,.82f,1.f),2.f*S);
            DrawLine(Mid*S,(Height*.5f-14)*S,Mid*S,(Height*.5f-4)*S,FLinearColor(.18f,.82f,1.f),2.f*S);
            DrawLine(Mid*S,(Height*.5f+4)*S,Mid*S,(Height*.5f+14)*S,FLinearColor(.18f,.82f,1.f),2.f*S);
        }

        // The subtitle panel hugs the longest line instead of spanning the screen.
        if(W->ActiveRadio!=SignalLost::RadioId::None)
        {
            const auto& Line=SignalLost::GetRadioLine(W->ActiveRadio);
            const FString Speaker=UTF8_TO_TCHAR(Line.Speaker);
            const auto Rows=WrapText(UTF8_TO_TCHAR(Line.Text),600,20);
            float RadioW=Measure(Speaker,16,true).X+54;
            for(const FString& Row:Rows) RadioW=FMath::Max(RadioW,float(Measure(Row,20).X)+38);
            float RadioH=49+Rows.Num()*26,RadioY=BottomTop-RadioH,LX=Mid-RadioW*.5f;
            float Alpha=FMath::SmoothStep(0.f,.18f,W->RadioDuration-W->RadioTimer)
                *FMath::SmoothStep(0.f,.32f,W->RadioTimer);
            FLinearColor Tint=Fade(Line.Speaker[0]=='D'?Gold:Green,Alpha);
            Panel(LX,RadioY,RadioW,RadioH,Alpha);
            Dot(LX+22,RadioY+21,3.5f,Tint);
            Text(Speaker,LX+35,RadioY+13,16,Tint,false,true);
            for(int K=0;K<Rows.Num();K++) Text(Rows[K],LX+19,RadioY+36+K*26,20,Fade(White,Alpha));
            BottomTop=RadioY-9;
        }
        const EInteractId Focus=W->FocusedTarget;
        if (Focus!=EInteractId::None)
        {
            FString Prompt;
            bool bIsHold=false;
            switch (Focus)
            {
            case EInteractId::GaugeEast:      Prompt=TEXT("Log EM-01 East Market"); bIsHold=true; break;
            case EInteractId::GaugeWest:      Prompt=TEXT("Log WS-02 West Station"); bIsHold=true; break;
            case EInteractId::GaugeHarbor:    Prompt=TEXT("Log HE-03 Harbor Exchange"); bIsHold=true; break;
            case EInteractId::SpareFuse:      Prompt=W->Mission.IsGaugeLogged(SignalLost::GaugeEast)?TEXT("Collect spare fuse"):TEXT("Check maintenance cabinet"); break;
            case EInteractId::WestRelay:
                if (W->Mission.Relay==SignalLost::RelayState::Offline)
                    Prompt=W->Mission.FuseInInventory?TEXT("Install spare fuse"):TEXT("Check relay cabinet");
                else if (W->Mission.Relay==SignalLost::RelayState::FuseInstalled)
                    Prompt=TEXT("Open relay panel");
                else
                    Prompt=TEXT("Inspect relay log");
                break;
            case EInteractId::HarborTerminal:
                if (!W->Mission.AnomalyInspected)
                    Prompt=(W->Mission.Relay==SignalLost::RelayState::Online && W->Mission.IsGaugeLogged(SignalLost::GaugeWest))
                        ?TEXT("Inspect service terminal"):TEXT("Check service terminal");
                else if (!W->Mission.CanOpenReport())
                    Prompt=TEXT("View transmission log");
                else if (W->Mission.Decision==SignalLost::DispatchPriority::None)
                    Prompt=TEXT("Open dispatch report");
                else
                    Prompt=TEXT("View dispatch summary");
                break;
            default: break;
            }
            BottomTop=PromptBox(bIsHold?TEXT("Hold E"):TEXT("E"),Prompt,BottomTop,bIsHold?W->Progress:-1.f);
        }
        if(!W->StatusHint.IsEmpty())
            BottomTop=Notice(W->StatusHint,BottomTop,FMath::SmoothStep(0.f,.32f,W->StatusHintTimer));

        // World-space destination marker points to the exact active prop or gauge.
        EInteractId GoalId=EInteractId::None;
        FVector GoalPos=FVector::ZeroVector;
        FString GoalLabel;
        switch (W->Mission.CurrentStage)
        {
        case SignalLost::Stage::Arrival:
        case SignalLost::Stage::EastMarket:
            if (!W->Mission.IsGaugeLogged(SignalLost::GaugeEast))
            {
                GoalId=EInteractId::GaugeEast; GoalPos=Bay::Sites[0]; GoalLabel=TEXT("EM-01 East Market");
            }
            else if (!W->Mission.FuseEverCollected)
            {
                GoalId=EInteractId::SpareFuse; GoalPos=Bay::SpareFusePos; GoalLabel=TEXT("Maintenance Cabinet");
            }
            break;
        case SignalLost::Stage::WestStation:
            if (W->Mission.Relay!=SignalLost::RelayState::Online)
            {
                GoalId=EInteractId::WestRelay; GoalPos=Bay::WestRelayPos; GoalLabel=TEXT("RELAY 04");
            }
            else if (!W->Mission.IsGaugeLogged(SignalLost::GaugeWest))
            {
                GoalId=EInteractId::GaugeWest; GoalPos=Bay::Sites[1]; GoalLabel=TEXT("WS-02 West Station");
            }
            break;
        case SignalLost::Stage::HarborExchange:
            if (!W->Mission.IsGaugeLogged(SignalLost::GaugeHarbor))
            {
                GoalId=EInteractId::GaugeHarbor; GoalPos=Bay::Sites[2]; GoalLabel=TEXT("HE-03 Harbor Exchange");
            }
            else if (!W->Mission.AnomalyInspected)
            {
                GoalId=EInteractId::HarborTerminal; GoalPos=Bay::HarborTermPos; GoalLabel=TEXT("Service Terminal");
            }
            break;
        case SignalLost::Stage::DispatchDecision:
            GoalId=EInteractId::HarborTerminal; GoalPos=Bay::HarborTermPos; GoalLabel=TEXT("Dispatch Terminal");
            break;
        case SignalLost::Stage::Complete:
            break;
        }
        if (GoalId!=EInteractId::None && Focus!=GoalId)
        {
            const float Distance=FVector::Dist2D(Here,GoalPos);
            GoalPos.Z=Bay::Ground(GoalPos)+(GoalId<=EInteractId::GaugeHarbor?397.f:215.f);
            FVector2D Pixel=FVector2D::ZeroVector;
            bool Visible=PlayerOwner->ProjectWorldLocationToScreen(GoalPos,Pixel);
            float X=Pixel.X/S, Y=Pixel.Y/S;
            bool Inside=Visible && X>=132 && X<=Width-132 && Y>170 && Y<Height-210;
            if (!Inside)
            {
                float Bearing=FMath::UnwindDegrees((GoalPos-Here).Rotation().Yaw-PlayerOwner->GetControlRotation().Yaw);
                X=FMath::Clamp(Mid+Bearing*Width/92.f,133.f,Width-133.f);
                Y=FMath::Clamp(Visible?Y:Height*.5f,185.f,Height-220);
            }
            const FString Marker=FString::Printf(TEXT("%s   ·   %.0f m"),*GoalLabel,Distance/100);
            const float MW=Measure(Marker,17).X+32;
            X=FMath::Clamp(X,MW*.5f+22,Width-MW*.5f-22);
            Y=FMath::Min(Y,BottomTop-26);
            Panel(X-MW*.5f,Y-54,MW,35);
            Text(Marker,X,Y-45,17,White,true);
            if (Inside)
            {
                for(int A:{-1,1}) for(int B:{-1,1})
                    DrawLine(X*S,(Y+B*10)*S,(X+A*10)*S,Y*S,Gold,2.5f*S);
            }
            else Chev(X,Y-4,X<Mid?-1.f:1.f,8.f,Gold);
        }
        Rect(Mid-1.5f,Height*.5f-1.5f,3,3,White);
        return;
    }
    // Shared helper for fixed 15:00 endpoint strings (always computed from depths.bin).
    auto MmAt=[&](FVector P,float AtFrame,int L=0)
    {
        float Value=W->DepthAt(P,AtFrame,L);
        return Value<0 ? FString(TEXT("--")) : FString::Printf(TEXT("%.0f mm"),Value);
    };
    const FLinearColor Cyan(.41f,.78f,.95f), Alert(1.f,.55f,.39f), DarkCard=Well;
    auto DialogAction=[&](float X,float Y,float A,const TCHAR* Label,EMenuPick Act,bool Primary)
    {
        bool Over=Hit(X,Y,A,40,Act);
        Round(X,Y,A,40,9,Primary?(Over?White:Green):(Over?Hover:Well));
        Text(Label,X+A*.5f,Y+11,18,Primary?Ink:White,true,Primary);
    };

    if (W->Modal==EModalState::Relay)
    {
        const bool Online=W->Mission.Relay==SignalLost::RelayState::Online;
        const float PW=FMath::Min(700.f,Width-56.f);
        const float PH=384.f;
        const float LX=Mid-PW*.5f, TY=(Height-PH)*.5f;
        Dialog(LX,TY,PW,PH);
        Text(TEXT("West Station   ·   Relay 04"),LX+28,TY+22,28,White,false,true);
        const FString StateTag=Online?TEXT("ONLINE"):TEXT("FUSED / OFFLINE");
        Text(StateTag,LX+PW-28-Measure(StateTag,16).X,TY+28,16,Online?Green:Cyan);
        Text(TEXT("Circuit breaker control"),LX+28,TY+58,15,Muted);

        const float Gap=16.f;
        const float CellW=(PW-56.f-Gap*3.f)/4.f;
        const TCHAR* CNames[]={TEXT("A"),TEXT("B"),TEXT("C"),TEXT("D")};
        for (int C=0;C<SignalLost::CircuitCount;++C)
        {
            const bool On=W->Mission.IsCircuitOn(C);
            const float CX=LX+28.f+C*(CellW+Gap);
            const float CY=TY+92.f;
            bool Hot=!Online && Hit(CX,CY,CellW,128,EMenuPick::Number,C);
            if(Hot) Round(CX-1,CY-1,CellW+2,130,12,Muted);
            Round(CX,CY,CellW,128,11,On?Chosen:Well);
            Text(CNames[C],CX+CellW*.5f,CY+18,28,White,true);
            Text(On?TEXT("ON"):TEXT("OFF"),CX+CellW*.5f,CY+60,22,On?Green:Muted,true);
            if(!Online) Keycap(FString::FromInt(C+1),CX+CellW*.5f-13,CY+91,On);
        }

        const FString Note=TEXT("Isolate circuit B and restore the remaining circuits.");
        const TArray<FString> NLines=WrapText(Note,PW-56.f,17.f);
        for (int L=0;L<NLines.Num();++L)
            Text(NLines[L],LX+28,TY+238+L*22,17,White);

        if (!W->RelayFeedback.IsEmpty())
        {
            const TArray<FString> FLines=WrapText(W->RelayFeedback,PW-56.f,16.f);
            for (int L=0;L<FMath::Min(2,FLines.Num());++L)
                Text(FLines[L],Mid,TY+294+L*20,16,Online?Green:Gold,true);
        }
        DialogAction(LX+28,TY+PH-62,144,TEXT("Esc   Close"),EMenuPick::Close,false);
        if(!Online) DialogAction(LX+PW-268,TY+PH-62,240,TEXT("Enter   Verify circuits"),EMenuPick::Accept,true);
        return;
    }

    if (W->Modal==EModalState::HarborLog)
    {
        const float PW=FMath::Min(720.f,Width-56.f);
        const float PH=352.f;
        const float LX=Mid-PW*.5f, TY=(Height-PH)*.5f;
        Dialog(LX,TY,PW,PH);
        Text(UTF8_TO_TCHAR(SignalLost::AnomalyHeader),LX+28,TY+24,25,White);
        Text(TEXT("Transmission saved to field notes"),LX+28,TY+60,14,Alert);
        Round(LX+28,TY+88,PW-56,174,10,DarkCard);
        auto Field=[&](const TCHAR* Key,const char* Val,float Y,FLinearColor ValCol)
        {
            Text(Key,LX+46,Y,15,Muted);
            Text(UTF8_TO_TCHAR(Val),LX+190,Y,17,ValCol);
        };
        Field(TEXT("ORIGIN"),SignalLost::AnomalyOrigin,TY+106,White);
        Field(TEXT("DESTINATION"),SignalLost::AnomalyDestination,TY+138,Cyan);
        Field(TEXT("STATUS"),SignalLost::AnomalyStatus,TY+170,Gold);
        Text(TEXT("PAYLOAD"),LX+46,TY+206,15,Muted);
        const TArray<FString> PLines=WrapText(UTF8_TO_TCHAR(SignalLost::AnomalyPayload),PW-250.f,18.f);
        for (int L=0;L<FMath::Min(2,PLines.Num());++L)
            Text(PLines[L],LX+190,TY+204+L*22,18,White);

        DialogAction(LX+28,TY+PH-62,144,TEXT("Esc   Close"),EMenuPick::Close,false);
        if(W->Mission.CanOpenReport())
            DialogAction(LX+PW-286,TY+PH-62,258,TEXT("Enter   Dispatch report"),EMenuPick::Accept,true);
        else EndText(TEXT("Log all three gauges to unlock dispatch."),LX+PW-28,TY+PH-51,17,Muted);
        return;
    }

    if (W->Modal==EModalState::Dispatch)
    {
        if (W->Mission.Decision!=SignalLost::DispatchPriority::None)
        {
            const bool District=W->Mission.Decision==SignalLost::DispatchPriority::DistrictPatrol;
            const float PW=FMath::Min(680.f,Width-56.f);
            const float PH=390.f;
            const float LX=Mid-PW*.5f, TY=(Height-PH)*.5f;
            Dialog(LX,TY,PW,PH);
            Text(TEXT("Signal Lost complete"),LX+28,TY+24,28,White,false,true);
            Text(TEXT("Bay City field shift summary"),LX+28,TY+62,16,Muted);
            auto Row=[&](const TCHAR* K,const TCHAR* V,float Y,FLinearColor C)
            {
                Text(K,LX+28,Y,18,Muted);
                Text(V,LX+PW-28-Measure(V,18).X,Y,18,C);
            };
            Row(TEXT("Communications relay"),TEXT("ONLINE"),TY+104,Green);
            Row(TEXT("Monitoring stations"),TEXT("3 / 3 LOGGED"),TY+138,Green);
            Row(TEXT("Unidentified transmission"),TEXT("RECOVERED (23:47)"),TY+172,Cyan);
            Row(TEXT("Dispatch priority"),District?TEXT("DISTRICT PATROL"):TEXT("STATION PATROL"),TY+206,Gold);

            Round(LX+28,TY+248,PW-56,74,10,DarkCard);
            Text(TEXT("DISPATCH"),LX+44,TY+258,13,Gold);
            const TArray<FString> EndingLines=WrapText(
                UTF8_TO_TCHAR(SignalLost::GetRadioLine(SignalLost::RadioId::R11).Text),PW-88.f,18.f);
            for (int L=0;L<FMath::Min(2,EndingLines.Num());++L)
                Text(EndingLines[L],LX+44,TY+278+L*22,18,White);

            DialogAction(LX+28,TY+PH-58,192,TEXT("R   Replay mission"),EMenuPick::Replay,false);
            DialogAction(LX+PW-262,TY+PH-58,234,TEXT("Enter   Continue"),EMenuPick::Accept,true);
            return;
        }

        const float PW=FMath::Min(760.f,Width-56.f);
        const float PH=486.f;
        const float LX=Mid-PW*.5f, TY=(Height-PH)*.5f;
        Dialog(LX,TY,PW,PH);
        Text(TEXT("Dispatch recommendation"),LX+28,TY+20,28,White,false,true);
        Text(TEXT("Simulated water depth at 15:00    ·    Select a patrol priority"),LX+28,TY+54,15,Muted);

        Text(TEXT("STATION"),LX+28,TY+88,14,Gold);
        Text(TEXT("RAISED 15:00"),LX+290,TY+88,14,Gold);
        Text(TEXT("LEVEL*"),LX+430,TY+88,14,Muted);
        Text(TEXT("CONTEXT"),LX+520,TY+88,14,Muted);
        const TCHAR* Contexts[]={TEXT("Market street pooling"),TEXT("Transit access link"),TEXT("Highest + anomaly")};
        for (int J=0;J<3;++J)
        {
            const float Y=TY+116+J*32;
            const FString Label=FString::Printf(TEXT("%s  %s"),
                UTF8_TO_TCHAR(SignalLost::GaugeCodes[J]),
                UTF8_TO_TCHAR(SignalLost::GaugeNames[J]));
            Text(Label,LX+28,Y,18,White);
            Text(MmAt(Bay::Sites[J],30.f,0),LX+290,Y,18,J==2?Gold:White);
            Text(MmAt(Bay::Sites[J],30.f,1),LX+430,Y,18,Muted);
            Text(Contexts[J],LX+520,Y,15,Muted);
        }
        Text(TEXT("*Counterfactual level-road model for planning reference only."),LX+28,TY+216,13,Muted);

        const float Gap=18.f;
        const float OptW=(PW-56.f-Gap)/2.f;
        const float OptY=TY+246.f;
        const float OptH=168.f;
        const bool PickDistrict=W->SelectedPriority==SignalLost::DispatchPriority::DistrictPatrol;
        auto OptionCard=[&](float X,bool Selected,int Index,const TCHAR* Title,const TCHAR* Body)
        {
            bool Hot=Hit(X,OptY,OptW,OptH,EMenuPick::Number,Index);
            Round(X,OptY,OptW,OptH,11,Selected?Chosen:Hot?Hover:Well);
            Keycap(FString::FromInt(Index+1),X+16,OptY+17,Selected);
            Text(Title,X+54,OptY+18,21,White,false,true);
            const TArray<FString> BLines=WrapText(Body,OptW-32.f,15.f);
            for (int L=0;L<FMath::Min(3,BLines.Num());++L)
                Text(BLines[L],X+16,OptY+68+L*20,15,Selected?White:Muted);
            if(Selected) Text(TEXT("Selected"),X+16,OptY+OptH-31,16,Green,false,true);
        };
        OptionCard(LX+28.f,PickDistrict,0,TEXT("District Patrol"),
            TEXT("Check East Market and Harbor Exchange first — highest modeled pooling and the unregistered terminal."));
        OptionCard(LX+28.f+OptW+Gap,!PickDistrict,1,TEXT("Station Patrol"),
            TEXT("Inspect the West Station transit approach to protect continuity of the elevated railway link."));

        DialogAction(LX+28,TY+PH-56,144,TEXT("Esc   Cancel"),EMenuPick::Close,false);
        DialogAction(LX+PW-284,TY+PH-56,256,TEXT("Enter   Confirm dispatch"),EMenuPick::Accept,true);
        return;
    }

    if (W->Modal==EModalState::Compare)
    {
        const float PW=FMath::Min(760.f,Width-56.f);
        const float PH=392.f;
        const float LX=Mid-PW*.5f, TY=(Height-PH)*.5f;
        Dialog(LX,TY,PW,PH);
        Text(TEXT("Compare road layouts"),LX+28,TY+22,28,White,false,true);
        Text(FString::Printf(TEXT("Simulated depth at 15:00    ·    Current road    %s"),
            W->LayoutMode==0?TEXT("RAISED AVE"):TEXT("LEVEL AVE")),LX+28,TY+56,15,Gold);

        Text(TEXT("STATION"),LX+28,TY+92,14,Gold);
        Text(TEXT("RAISED 15:00"),LX+290,TY+92,14,Gold);
        Text(TEXT("LEVEL 15:00"),LX+445,TY+92,14,Cyan);
        Text(TEXT("LEVEL - RAISED"),LX+590,TY+92,14,Muted);
        float WorstR=0, WorstL=0;
        int WorstRIdx=0, WorstLIdx=0;
        for (int J=0;J<3;++J)
        {
            const float R=W->DepthAt(Bay::Sites[J],30.f,0);
            const float L=W->DepthAt(Bay::Sites[J],30.f,1);
            if (R>WorstR) { WorstR=R; WorstRIdx=J; }
            if (L>WorstL) { WorstL=L; WorstLIdx=J; }
            const float Y=TY+122+J*34;
            Text(FString::Printf(TEXT("%s  %s"),UTF8_TO_TCHAR(SignalLost::GaugeCodes[J]),UTF8_TO_TCHAR(SignalLost::GaugeNames[J])),LX+28,Y,18,White);
            Text(FString::Printf(TEXT("%.1f mm"),R),LX+290,Y,18,White);
            Text(FString::Printf(TEXT("%.1f mm"),L),LX+445,Y,18,Cyan);
            Text(FString::Printf(TEXT("%+.1f mm"),L-R),LX+590,Y,18,(L-R)<0?Green:Gold);
        }
        const float WSDelta=W->DepthAt(Bay::Sites[1],30.f,1)-W->DepthAt(Bay::Sites[1],30.f,0);
        Round(LX+28,TY+236,PW-56,88,10,DarkCard);
        Text(TEXT("Peak depth in the simulation"),LX+44,TY+246,13,Cyan);
        Text(FString::Printf(TEXT("Level Ave lowers worst-case depth by %.1f mm (%s %.1f mm vs %s %.1f mm)."),
            WorstR-WorstL,UTF8_TO_TCHAR(SignalLost::GaugeCodes[WorstLIdx]),WorstL,
            UTF8_TO_TCHAR(SignalLost::GaugeCodes[WorstRIdx]),WorstR),LX+44,TY+270,15,White);
        Text(FString::Printf(TEXT("West Station stays %.1f mm shallower on the raised road."),WSDelta),LX+44,TY+294,15,Gold);

        Text(TEXT("[Q] Switch live road layout     [G / Esc] Close comparison"),Mid,TY+PH-40,16,Muted,true);
        return;
    }

    // Tab Field Notebook (EModalState::Guide)
    const float PW=FMath::Min(780.f,Width-56.f);
    const float HasLog=W->Mission.AnomalyInspected?1.f:0.f;
    const float PH=452.f+HasLog*92.f;
    const float LX=Mid-PW*.5f, TY=(Height-PH)*.5f;
    Dialog(LX,TY,PW,PH);
    Text(TEXT("Field notes"),LX+28,TY+22,28,White,false,true);
    const FString RightHdr=FString::Printf(TEXT("%s   /   %s"),
        UTF8_TO_TCHAR(SignalLost::StageName(W->Mission.CurrentStage)),*Clock);
    Text(RightHdr.ToUpper(),LX+PW-28-Measure(RightHdr.ToUpper(),14).X,TY+29,14,Gold);

    const TArray<FString> NoteObj=WrapText(ObjText,PW-56.f,16.f);
    for (int L=0;L<FMath::Min(2,NoteObj.Num());++L)
        Text(NoteObj[L],LX+28,TY+58+L*20,16,Muted);

    // Compact items & mission state bar.
    const TCHAR* FuseWord=W->Mission.GetFuseState()==SignalLost::FuseState::Held?TEXT("HELD")
        :W->Mission.GetFuseState()==SignalLost::FuseState::Installed?TEXT("INSTALLED"):TEXT("NOT FOUND");
    const TCHAR* RelayWord=W->Mission.Relay==SignalLost::RelayState::Online?TEXT("ONLINE")
        :W->Mission.Relay==SignalLost::RelayState::FuseInstalled?TEXT("FUSE INSTALLED"):TEXT("OFFLINE");
    const TCHAR* LogWord=W->Mission.AnomalyInspected?TEXT("RECOVERED"):TEXT("NONE");
    const TCHAR* DispWord=W->Mission.Decision==SignalLost::DispatchPriority::DistrictPatrol?TEXT("DISTRICT")
        :W->Mission.Decision==SignalLost::DispatchPriority::StationPatrol?TEXT("STATION"):TEXT("PENDING");
    Round(LX+28,TY+100,PW-56,42,9,DarkCard);
    Text(FString::Printf(TEXT("FUSE: %s     RELAY: %s     LOG: %s     DISPATCH: %s"),
        FuseWord,RelayWord,LogWord,DispWord),Mid,TY+113,14,White,true);

    // Readings table (separate on-visit measurement vs live counterfactual model).
    Text(TEXT("STATION"),LX+28,TY+160,14,Gold);
    Text(TEXT("ON VISIT"),LX+280,TY+160,14,Gold);
    Text(TEXT("RAISED NOW"),LX+445,TY+160,14,Muted);
    Text(TEXT("LEVEL NOW*"),LX+600,TY+160,14,Muted);
    for (int J=0; J<3; J++)
    {
        const bool Logged=W->Mission.IsGaugeLogged(J);
        const float Y=TY+190+J*34;
        const FString Name=FString::Printf(TEXT("%s  %s"),
            UTF8_TO_TCHAR(SignalLost::GaugeCodes[J]),
            UTF8_TO_TCHAR(SignalLost::GaugeNames[J]));
        Text(Name,LX+28,Y,19,Logged?Green:White);
        if (Logged)
        {
            const int VT=FMath::RoundToInt(W->Mission.Readings[J].VisitTimeSec);
            Text(FString::Printf(TEXT("%02d:%02d  (%.0f mm)"),VT/60,VT%60,W->Mission.Readings[J].RaisedMm),LX+280,Y,18,White);
        }
        else Text(TEXT("--"),LX+280,Y,18,Muted);
        Text(Logged?Millimeters(Bay::Sites[J]):FString(TEXT("--")),LX+445,Y,18,White);
        Text(Logged?Millimeters(Bay::Sites[J],1):FString(TEXT("--")),LX+600,Y,18,Muted);
    }
    Text(TEXT("*Counterfactual level-road model for engineering context only."),LX+28,TY+298,13,Muted);

    if (W->Mission.AnomalyInspected)
    {
        Round(LX+28,TY+328,PW-56,76,10,DarkCard);
        Text(TEXT("RECOVERED EVIDENCE  —  23:47  /  ORIGIN: NOT REGISTERED"),LX+44,TY+338,13,Alert);
        Text(FString::Printf(TEXT("\"%s\""),UTF8_TO_TCHAR(SignalLost::AnomalyPayload)),LX+44,TY+362,17,White);
    }
    Rect(LX+28,TY+PH-99,PW-56,1,Rule);
    Text(TEXT("E   Use     RMB   Scan     L   Light     Q   Road     F   Drone     P   Replay     T   Weather     [ ]   Time"),Mid,TY+PH-81,16,Muted,true);
    Text(TEXT("Tab   Close      M   Map      Home   Return      R   Restart      H   Hide UI      J   Free roam"),Mid,TY+PH-46,16,White,true);
}

// Offline camera tour. Raw BGRA avoids invoking the PNG encoder in the
// render loop. The wrapper captures at a fixed step and encodes with ffmpeg.
#if !UE_BUILD_SHIPPING
void ASurveyWalker::WriteFrame(int32 Width,int32 Height,const TArray<FColor>& Pixels)
{
    FString File=FPaths::ProjectSavedDir()/TEXT("Traffic")/FString::Printf(TEXT("%04d.bgra"),Frame);
    if(!FFileHelper::SaveArrayToFile(MakeArrayView(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*4),*File))
        UE_LOG(LogTemp,Error,TEXT("Cannot save traffic frame %d"),Frame);
}
void ASurveyWalker::WriteReflectFrame(int32 Width,int32 Height,const TArray<FColor>& Pixels)
{
    const int Idx=Frame-1;
    if (Idx<0) return;
    const bool Debug=FParse::Param(FCommandLine::Get(),TEXT("ReflectDiagnostic"));
    FString Dir=FPaths::ProjectSavedDir()/(Debug?TEXT("ReflectionDiagnostic"):TEXT("ReflectionReview"));
    IFileManager::Get().MakeDirectory(*Dir,true);
    FString File=Dir/FString::Printf(TEXT("%04d.bgra"),Idx);
    if(!FFileHelper::SaveArrayToFile(MakeArrayView(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*4),*File))
        UE_LOG(LogTemp,Error,TEXT("Cannot save reflect frame %d"),Idx);
}
void ASurveyWalker::CaptureStreet(float Dt,APlayerController* PC)
{
    HideUI=true;
    if(Frame>=660){PC->ConsoleCommand(TEXT("quit"));return;}
    const double T=Frame/30.;
    FVector P;
    FRotator Aim;
    if(T<4.5)
    {
        P=FVector(2380+48*T,-435,0);
        Aim=FRotator(7,2+T*2,0);
    }
    else if(T<11)
    {
        P=FVector(-4160,-785,0);
        Aim=FRotator(-4,19+(T-4.5)*5,0);
    }
    else if(T<16)
    {
        P=FVector(-5530,397,0);
        Aim=FRotator(-3,-9+(T-11)*1.6,0);
    }
    else
    {
        P=FVector(-3900,644,0);
        Aim=FRotator(-6,-133-(T-16)*6,0);
    }
    P.Z=Bay::Ground(P);
    SetActorLocation(P);
    PC->SetControlRotation(Aim);
    Weather(Dt);
    if(CaptureWarmup++<330) return;
    Motion->Tick(Dt,Rain);
    ++Frame;
    FScreenshotRequest::RequestScreenshot(false);
}

// Sample the time between game ticks, never the fixed simulation delta.
// All views use live traffic, the normal HUD and full rain. No screenshot I/O.
void ASurveyWalker::RunCityBaseline(APlayerController* PC,float Dt,FIntPoint Size)
{
    constexpr int Warm=90, Samples=180, Leg=Warm+Samples+1;
    const double Now=FPlatformTime::Seconds();
    WeatherMode=1;
    Rain=1;
    StormFrame=24;
    // Adaptive starts below native resolution. Give it time to converge
    // before the first leg so that startup cannot inflate East Market FPS.
    if(CaptureWarmup<360)
    {
        ++CaptureWarmup;
        PC->SetControlRotation(FRotator(-6.,0.,0.));
        Weather(Dt);
        UpdateMissionAmbient(Dt);
        if(Motion) Motion->Tick(Dt,Rain);
        return;
    }
    const int K=Frame/Leg, TickInLeg=Frame%Leg;
    // Map stops may change, but the original comparison paths must remain fixed.
    // Each pair declares separate walking and flying directions.
    struct RoutePair
    {
        FVector WalkStart, AirStart, WalkDirection, AirDirection;
        double Altitude=12000., WalkPitch=-6., AirPitch=-37.;
    };
    const FVector N=FVector::ForwardVector, E=FVector::RightVector;
    static const RoutePair Routes[]={
        {Bay::Start,Bay::Start,N,N},
        {Districts::Stop(1),Districts::Stop(1),N,N},
        {{-2170,70000,0},{-2170,70000,0},E,E},
        {{-73000,-1080,0},{-73000,-1080,0},-N,-N},
        {{-4330,-70000,0},{-4330,-70000,0},-E,-E},
        {Court::Origin()-E*2500.,Court::Origin()-E*13425.,E,E,12000.,7.},
        {Court::Plaza()-N*2630.,Court::Plaza()-N*3600.,N,N,20600.,21.,-62.},
        {Court::Freight()-E*2830.,Court::Freight()-E*6700.,E,E,5400.,15.,-39.},
        {Court::Green()-N*2850.,Court::Green()-N*10800.,N,N,3800.,8.,-38.},
        {{-83500,10900,0},{-87250,8200,0},E,E,4500.,4.,-31.},
        {Districts::Stop(0),Court::Arcade()-N*4030.-E*6800.,N,E,2350.,4.,-12.}
    };
    constexpr int Legs=2*UE_ARRAY_COUNT(Routes);
    if(K>=Legs) { PC->ConsoleCommand(TEXT("quit")); return; }
    const int Area=K/2;
    const bool Air=K%2!=0;
    const auto& Pair=Routes[Area];
    const FVector Start=Air?Pair.AirStart:Pair.WalkStart;
    const FVector Forward=Air?Pair.AirDirection:Pair.WalkDirection;
    const double Altitude=Pair.Altitude;
    if(TickInLeg==0)
    {
        Timings.Reset(Samples);
        bDroneMode=Air;
        SetDroneVisibility(Air);
        Travel=0;
        SetActorLocation(Start+FVector(0,0,ActiveGround(Start)+(Air?Altitude:0.)));
    }
    const int I=FMath::Max(0,TickInLeg-Warm);
    if(I>0) Timings.Add((Now-Previous)*1000.);
    Previous=Now;
    if(TickInLeg>=Warm && I<Samples)
    {
        if(Air) SetActorLocation(Start+Forward*(75.*I)+FVector(0,0,ActiveGround(Start)+Altitude));
        else Step(Forward*15.);
    }
    PC->SetControlRotation(FRotator(Air?Pair.AirPitch:Pair.WalkPitch,Forward.Rotation().Yaw+30.*FMath::Sin(I*.035),0));
    Weather(Dt);
    UpdateMissionAmbient(Dt);
    if(Motion) Motion->Tick(Dt,Rain);
    if(I==Samples)
    {
        Timings.Sort();
        double Total=0;
        int Slow=0;
        for(double Ms:Timings) { Total+=Ms; Slow+=Ms>1000./30.; }
        const float Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetFloat();
        UE_LOG(LogTemp,Display,TEXT("LUCID BASELINE zone=%d mode=%s size=%dx%d scale=%.1f frames=%d fps=%.2f p95=%.2f max=%.2f slow=%d travel=%.2f rssMiB=%llu"),
            Area,Air?TEXT("air"):TEXT("walk"),Size.X,Size.Y,Scale,Timings.Num(),Samples*1000./Total,
            Timings[Samples*95/100-1],Timings.Last(),Slow,FVector::Dist2D(Start,GetActorLocation())*.01,
            (unsigned long long)(FPlatformMemory::GetStats().UsedPhysical/1048576));
    }
    ++Frame;
    if(Frame==Leg*Legs) PC->ConsoleCommand(TEXT("quit"));
}
#endif
