#include "CityLife.h"
#include "Survey.h"
#include "CourtKit.h"
#include "CityMotion.h"
#include "Pedestrians.h"
#include "DistrictBatch.h"
#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"
#include "StreetSound.inl"

FCityLife::FCityLife(ASurveyWalker* In):W(In)
{
    Audio=MakeShared<FStreetSound>();
    auto* World=W->GetWorld();
    FParse::Value(FCommandLine::Get(),TEXT("CityHour="),Clock.Hour);
    Clock.Hour=fmod(fmod(Clock.Hour,24.)+24.,24.);
    Clock.Paused=FParse::Param(FCommandLine::Get(),TEXT("PauseCity"));
    for(TActorIterator<ADirectionalLight> It(World);It;++It)
        Sun=It->FindComponentByClass<UDirectionalLightComponent>();
    for(TActorIterator<ASkyLight> It(World);It;++It)
        Sky=It->FindComponentByClass<USkyLightComponent>();
    // A fixed shell also encloses the skylight capture. The material samples
    // by view direction, so distant clouds never shift with the player.
    auto* Image=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Skies/M_BaySky.M_BaySky"));
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(Image && Sphere)
    {
        auto* Dome=NewObject<UStaticMeshComponent>(W);
        Dome->SetAbsolute(true,true,true);
        Dome->SetMobility(EComponentMobility::Movable);
        Dome->SetStaticMesh(Sphere);
        Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Dome->SetCanEverAffectNavigation(false);
        // The surrounding HDR shell is background, never a street occluder.
        Dome->bTreatAsBackgroundForOcclusion=true;
        Dome->bUseAsOccluder=false;
        Dome->SetCastShadow(false);
        Dome->SetVisibleInRayTracing(false);
        Dome->SetWorldScale3D(FVector(10000.));
        SkyImage=UMaterialInstanceDynamic::Create(Image,W);
        Dome->SetMaterial(0,SkyImage);
        Dome->RegisterComponent();
        if(W->Mist) W->Mist->SetFogCutoffDistance(290000.f);
        UE_LOG(LogTemp,Display,TEXT("LUCID sky HDRI active"));
    }
    // Forward passes (including water and translucency) need a single key.
    if(Sun) Sun->SetForwardShadingPriority(1);
    // Soft blue fill keeps street silhouettes legible once the sun sets.
    Fill=NewObject<UDirectionalLightComponent>(W);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetAtmosphereSunLight(false);
    Fill->SetCastShadows(false);
    Fill->SetLightColor(FLinearColor(.39,.55,.9));
    Fill->SetSpecularScale(.13f);
    Fill->RegisterComponent();
    // Share one material per finish across imported tiles and procedural districts.
    for(TActorIterator<AActor> It(World);It;++It)
    {
        TInlineComponentArray<UPointLightComponent*> Points(*It);
        for(auto* L:Points)
        {
            if(L->Mobility!=EComponentMobility::Movable || L==W->FuseGlow || L==W->RelayGlow ||
                L==W->HarborGlow || L==W->Flashlight || !L->IsVisible()) continue;
            if(L->GetComponentLocation().Z>=480 && FMath::Abs(L->AttenuationRadius-800)<1 && !L->IsA<USpotLightComponent>()) continue;
            Lamps.Add({L,L->Intensity,L->GetComponentLocation().Z<480});
        }
        TInlineComponentArray<UMeshComponent*> Parts(*It);
        for(auto* Part:Parts) for(int I=0;I<Part->GetNumMaterials();I++)
        {
            auto* M=Part->GetMaterial(I);
            if(!M) continue;
            FString Name=M->GetName();
            if(Name!=TEXT("M_facade") && Name!=TEXT("M_signs") && Name!=TEXT("M_shop") &&
               Name!=TEXT("M_lamps") && Name!=TEXT("M_trim") && Name!=TEXT("M_StreetBatch")) continue;
            auto*& Mid=Finish.FindOrAdd(Name);
            if(!Mid) Mid=UMaterialInstanceDynamic::Create(M,W);
            Part->SetMaterial(I,Mid);
        }
    }
    StreetMaterial=Finish.FindRef(TEXT("M_StreetBatch"));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Survey/M_Celestial.M_Celestial"));
    auto Part=[&]()
    {
        auto* M=NewObject<UProceduralMeshComponent>(W);
        M->SetAbsolute(true,true,true);
        M->SetCastShadow(false);
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetMaterial(0,Glow);
        M->RegisterComponent();
        return M;
    };
    Stars=Part(); Moon=Part(); Detail=Part();
    FString Root=FPaths::GetPath(World->GetPackage()->GetName());
    Detail->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*(Root/TEXT("Materials/M_trim.M_trim"))));
    Detail->SetMaterial(1,Glow);
    // A camera-relative sky, drawn behind architecture. Use a shallow dome
    // so the horizon haze attenuates stars more than the zenith.
    Districts::Batch B;
    FRandomStream R(8403);
    for(int I=0;I<1350;I++)
    {
        FVector N=R.VRand();
        N.Z=FMath::Abs(N.Z);
        if(N.Z<.12) continue;
        FVector X=FVector::CrossProduct(N,FVector::UpVector).GetSafeNormal()*R.FRandRange(57.f,156.f);
        FVector Y=FVector::CrossProduct(N,X);
        int C=R.RandRange(113,225);
        B.Face(N*93000.,X,Y,FColor(C,C,C+25));
    }
    Stars->CreateMeshSection(0,B.V,B.I,B.N,B.UV,B.C,B.T,false);
    B=Districts::Batch{};
    for(int J=-45;J<=45;J++)
    {
        double D=sqrt(46.*46.-J*J)*25.;
        int V=R.RandRange(210,234);
        B.Face({90000,-D,J*25.},{0,D*2,0},{0,0,26},FColor(V,V+6,255));
    }
    Moon->CreateMeshSection(0,B.V,B.I,B.N,B.UV,B.C,B.T,false);
    UE_LOG(LogTemp,Display,TEXT("LUCID CITY lamps=%d finishes=%d sky=%d"),Lamps.Num(),Finish.Num(),int(Glow && Sun && Sky));
    Lighting();
}

void FCityLife::Lighting()
{
    float Rain=W->Rain,Day=Clock.Day(),Dark=1-Day,Shop=Clock.Shops();
    double Angle=(Clock.Hour-6.25)*UE_DOUBLE_PI/12.;
    float Elevation=56*sin(Angle);
    float High=FCityClock::Ramp(Elevation/36.);
    float Practical=FMath::Clamp(Dark+.32f*Rain,.03f,1.f);
    float Dusk=4*Day*Dark;
    if(SkyImage)
    {
        // Light direction points away from the photographed sun.
        const double Azimuth=FMath::DegreesToRadians(257.)+Angle;
        SkyImage->SetVectorParameterValue(TEXT("SunXY"),FLinearColor(cos(Azimuth),sin(Azimuth),sin(FMath::DegreesToRadians(Elevation)),0));
        SkyImage->SetScalarParameterValue(TEXT("Daylight"),Day);
        SkyImage->SetScalarParameterValue(TEXT("Storm"),Rain);
        SkyImage->SetScalarParameterValue(TEXT("Elevation"),Elevation);
    }
    Exposure=.44f*Dark-.46f*High+.12f*Rain;
    FLinearColor Blue(.36,.53,.91),Gold(1,.49,.21),White(1,.955,.87);
    FLinearColor Tone=FMath::Lerp(Gold,White,FMath::Max(High,.77f*Rain));
    if(Sun)
    {
        Sun->SetWorldRotation(FRotator(-Elevation,77+Angle*57.29578,0));
        Sun->SetLightColor(Tone);
        Sun->SetIntensity((7+22*High)*Day*(1-.78f*Rain));
    }
    Fill->SetWorldRotation(FRotator(-36.,257+Angle*57.29578,0));
    Fill->SetIntensity(.83f+.82f*Dark+.55f*Rain);
    if(Sky)
    {
        Sky->SetIntensity((.88f+.91f*Day)*(1-.23f*Rain));
        Sky->SetLightColor(FMath::Lerp(Blue,FLinearColor(.78,.87,1),Day));
    }
    if(W->Mist)
    {
        FLinearColor Haze=FMath::Lerp(FLinearColor(.021,.038,.085),FLinearColor(.29,.4,.58),Day);
        W->Mist->SetFogInscatteringColor(FMath::Lerp(Haze,FLinearColor(.62,.34,.21),.52f*Dusk*(1-Rain)));
    }
    for(auto& L:Lamps)
    {
        float Amount=L.Shop?(.13f+.87f*FMath::Max(Shop,float(Clock.Late())*.46f))*(.38f+.62f*Practical):Practical;
        // Covered passages need practical light during opening hours even at noon.
        if(L.Shop && FMath::Abs(L.Power-2650)<1) Amount=.81f+.19f*Shop;
        float Power=L.Power*Amount;
        if(FMath::Abs(Power-L.Light->Intensity)>.016f*L.Power) L.Light->SetIntensity(Power);
    }
    const float ShopGlow=.23+.67*Shop+.13*Dark+.15*Clock.Late();
    const float SignGlow=.2+.41*Shop+.28*Dark+.48*Clock.Late();
    for(auto& Item:Finish)
    {
        auto* M=Item.Value;
        if(Item.Key==TEXT("M_trim") || Item.Key==TEXT("M_StreetBatch"))
        {
            M->SetVectorParameterValue(TEXT("SurfaceState"),FLinearColor(W->Surface.Damp,W->Surface.Pool,Day));
            if(Item.Key==TEXT("M_trim")) continue;
        }
        float Glow=Practical;
        if(Item.Key==TEXT("M_facade"))
        {
            M->SetScalarParameterValue(TEXT("WorkLight"),.08+.76*Clock.Office());
            M->SetScalarParameterValue(TEXT("HomeLight"),.09+.68*Clock.Homes());
            Glow=.68f+.32f*Dark;
        }
        if(Item.Key==TEXT("M_shop")) Glow=ShopGlow;
        if(Item.Key==TEXT("M_signs")) Glow=SignGlow;
        if(Item.Key==TEXT("M_StreetBatch"))
        {
            M->SetScalarParameterValue(TEXT("ShopGlow"),ShopGlow);
            M->SetScalarParameterValue(TEXT("SignGlow"),SignGlow);
        }
        M->SetScalarParameterValue(TEXT("CityGlow"),Glow);
    }
    if(W->StreetLamps) W->StreetLamps->SetScalarParameterValue(TEXT("CityGlow"),Practical);
    if(W->WetRoad && W->ReflectStrength<0)
        W->WetRoad->SetScalarParameterValue(TEXT("FallbackStrength"),.25f+.15f*Practical);
    if(W->Motion) W->Motion->Schedule(Clock,Practical,Audio->Cover);
    if(W->Pedestrians) W->Pedestrians->Schedule(Clock,Rain);
    Stars->SetVisibility(Dark>.86 && Rain<.54);
    Moon->SetVisibility(Elevation<-1 && Rain<.8);
    Moon->SetWorldRotation(FRotator(-Elevation,77+Angle*57.29578,0));
    Stars->SetWorldRotation(FRotator(0,Clock.Hour*15.,0));
}
void FCityLife::Tick(float Dt)
{
    T+=Dt;Shift+=Dt*Clock.Factory();
    if((LightWait-=Dt)<=0){Lighting();LightWait=.15;}
    FVector Eye=W->GetActorLocation();
    if(Stars->IsVisible()) Stars->SetWorldLocation(Eye);
    if(Moon->IsVisible()) Moon->SetWorldLocation(Eye);
    if((MotionWait-=Dt)<=0)
    {
        MotionWait=1./24.;
        Court::Animate(Detail,Eye,T,Shift,W->Rain,Clock.Factory(),Clock.Shops(),1.-Clock.Day());
    }
    Audio->Tick(W,Dt,W->Rain,Clock.Activity(CityPlan::District(Eye.X,Eye.Y)),Clock.Factory());
}
