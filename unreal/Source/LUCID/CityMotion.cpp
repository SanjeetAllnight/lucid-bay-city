#include "CityMotion.h"
#include "StreetVisibility.h"
#include "StreetLOD.h"
#include "Survey.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
UAudioComponent* Loop(AActor* Owner, USoundWave* Wave, float Range)
{
    auto* Sound=NewObject<UAudioComponent>(Owner);
    Sound->bAutoActivate=false;
    Sound->SetSound(Wave);
    FSoundAttenuationSettings Settings;
    Settings.bSpatialize=true;
    Settings.bAttenuate=true;
    Settings.AttenuationShapeExtents=FVector(290,0,0);
    Settings.FalloffDistance=Range;
    Sound->AdjustAttenuation(Settings);
    Sound->RegisterComponent();
    return Sound;
}
USpotLightComponent* Beam(AActor* Owner,bool Front)
{
    auto* Light=NewObject<USpotLightComponent>(Owner);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetCastShadows(false);
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetIntensity(Front?285:135);
    Light->SetAttenuationRadius(Front?1160:425);
    Light->SetInnerConeAngle(Front?12:21);
    Light->SetOuterConeAngle(Front?31:62);
    Light->SetSourceRadius(10);
    Light->SetLightColor(Front?FLinearColor(.85,.92,1):FLinearColor(1,.014,.003));
    Light->SetVisibility(false);
    Light->RegisterComponent();
    return Light;
}
}
FCityMotion::FCityMotion(ASurveyWalker* Owner):Walker(Owner)
{
    Signals=Walker->StreetLamps.Get();
    auto* World=Walker->GetWorld();
    const TCHAR* Names[]={TEXT("SM_prop_saloon"),TEXT("SM_prop_pearl"),TEXT("SM_prop_taxi"),TEXT("SM_prop_garnet")};
    struct Original {UStaticMeshComponent* Body; int Model;};
    TArray<Original> Imported;
    UStaticMesh* Models[Fleet::Count]{};
    for(TActorIterator<AStaticMeshActor> It(World);It;++It)
    {
        auto* C=It->GetStaticMeshComponent();
        if(!C->GetStaticMesh()) continue;
        FString Name=C->GetStaticMesh()->GetName();
        for(int I=0;I<4;I++) if(Name==Names[I]) {Models[I]=C->GetStaticMesh();Imported.Add({C,I});}
        if(Name.StartsWith(TEXT("SM_lamps_")))
        {
            if(!Signals) Signals=UMaterialInstanceDynamic::Create(C->GetMaterial(0),Walker);
            C->SetMaterial(0,Signals);
            C->SetBoundsScale(1.3f);
        }
        if(Name==TEXT("SM_prop_metro"))
        {
            C->SetMobility(EComponentMobility::Movable);
            Coaches.Add(C);
        }
    }
    for(TActorIterator<APointLight> It(World);It;++It)
    {
        auto* L=It->FindComponentByClass<UPointLightComponent>();
        if(!L || L->IsA<USpotLightComponent>() || L->GetComponentLocation().Z<480 ||
           FMath::Abs(L->AttenuationRadius-800)>1) continue;
        double Y=L->GetComponentLocation().Y;
        Lights[FMath::Abs(Y-8000.*FMath::RoundToDouble(Y/8000.))<700?1:0].Add(L);
    }
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DistrictFleet/Materials/M_vehicle.M_vehicle"));
    int Loaded=0;
    for(int I=0;I<Fleet::Count;I++)
    {
        FString Path=FString::Printf(TEXT("/Game/DistrictFleet/SM_%s.SM_%s"),
            UTF8_TO_TCHAR(Fleet::Models[I].Name),UTF8_TO_TCHAR(Fleet::Models[I].Name));
        if(auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path))
        {
            Models[I]=Asset;
            if(Asset->GetNumLODs()==4) ++Loaded;
        }
    }
    // Linear reflectances with a wider range of neutral and metallic finishes.
    // Explicit paint (rather than tinting the old paint) keeps silvers neutral.
    static const FLinearColor Colors[]={
        {.56,.62,.65},{.025,.034,.05},{.81,.78,.704},{.032,.111,.208},
        {.12,.168,.21},{.37,.048,.032},{.032,.125,.111},{.285,.331,.367},
        {.16,.219,.242},{.41,.307,.189},{.09,.021,.042},{.024,.043,.033},
        {.588,.656,.702},{.22,.021,.025},{.05,.213,.229},{.688,.695,.66}};
    auto Paint=[&](UStaticMeshComponent* Body,int Model,int Seed,float Lamps,int Id,bool Moving)
    {
        auto* Mat=Body->CreateDynamicMaterialInstance(0,Finish);
        const auto& Spec=Fleet::Models[Model];
        const FLinearColor Taxi(1,.423,.009),Ivory(.757,.79,.735);
        FLinearColor Coat=Colors[(Seed*7+Model*5+Seed/7)%UE_ARRAY_COUNT(Colors)];
        if(Fleet::Cab(Model)) Coat=Taxi;
        if(Model>=Fleet::Truck) Coat=Ivory;
        if(Model==Fleet::Van && Seed%3!=1) Coat=Ivory;
        if(Model==Fleet::Garnet && Seed%3==0) Coat=Colors[13];
        if(!Moving && Model==Fleet::Pearl && Seed%2==0) Coat=Ivory;
        Mat->SetVectorParameterValue(TEXT("BodyTint"),Coat);
        Mat->SetScalarParameterValue(TEXT("RunningLights"),Lamps);
        Mat->SetScalarParameterValue(TEXT("PlateID"),1000+(Id*6089+439)%9000);
        Mat->SetScalarParameterValue(TEXT("Occupied"),Moving?1.f:0.f);
        Mat->SetScalarParameterValue(TEXT("Axle"),Spec.Axle);
        Mat->SetScalarParameterValue(TEXT("Track"),Spec.Track);
        Mat->SetScalarParameterValue(TEXT("Radius"),Spec.Radius);
        Mat->SetScalarParameterValue(TEXT("CabinHeight"),Spec.Roof);
        Mat->SetScalarParameterValue(TEXT("HalfBody"),Spec.HalfLength*.01);
        if(!Moving)
        {
            FVector Forward=Body->GetForwardVector().GetSafeNormal2D();
            Mat->SetScalarParameterValue(TEXT("Heading"),FMath::Atan2(Forward.Y,Forward.X));
            AtCurb.Add({Body,Mat,Lamps,float(Spec.Axle),Model,Body->GetComponentLocation(),Forward});
        }
        return Mat;
    };
    // Preserve each original actor and its references in the flood layout.
    // Stable spatial ordering gives identical registrations across reloads.
    Imported.Sort([](const Original& A,const Original& B){
        FVector P=A.Body->GetComponentLocation(),Q=B.Body->GetComponentLocation();
        return P.X==Q.X?P.Y<Q.Y:P.X<Q.X;
    });
    bool CityCabPlaced=false;
    for(int I=0;I<Imported.Num();I++)
    {
        const auto& Item=Imported[I];
        auto* C=Item.Body;
        int Model=Item.Model;
        // The outer parking mix is sparse. Guarantee both cab body styles
        // are usable at the curb, including when the mix has no city cabs.
        if(Model==Fleet::Taxi && !CityCabPlaced && Models[Fleet::CityCab] &&
           C->GetComponentLocation().SizeSquared2D()>11400.*11400.)
        {
            Model=Fleet::CityCab;
            CityCabPlaced=true;
        }
        if(!Models[Model] || !Finish) continue;
        // Once a model can move, its original box must no longer block the road.
        const FBox OriginalBox=C->Bounds.GetBox().ExpandBy(29.);
        Walker->Blocks.RemoveSingleSwap(OriginalBox);
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Models[Model]);
        Paint(C,Model,31+I,Fleet::Cab(Model)?.79f:.068f,Street::Count+I,false);
    }
    int Parked=0;
    auto Park=[&](int Model,double X,double Y,int Dir,int Seed)
    {
        if(!Models[Model]) return;
        const auto& Spec=Fleet::Models[Model];
        FVector P(X,Y,0);
        P.Z=Walker->ActiveGround(P);
        const FVector Along(Dir,0,0),Across(0,Dir,0);
        auto Tilt=[&](FVector Axis,double D){
            double H=Walker->ActiveGround(P+D*Axis)-Walker->ActiveGround(P-D*Axis);
            return FMath::RadiansToDegrees(FMath::Atan(H/(2.*D)));
        };
        auto* Body=NewObject<UStaticMeshComponent>(Walker);
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetStaticMesh(Models[Model]);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetCanEverAffectNavigation(false);
        Body->SetWorldLocationAndRotation(P,FRotator(Tilt(Along,Spec.HalfLength*.62),Dir<0?180.:0.,-Tilt(Across,83.)));
        Body->SetCullDistance(Model>=Fleet::Truck?20600.f:13800.f);
        Paint(Body,Model,Seed,Fleet::Cab(Model)?.29f:.025f,Street::Count+Imported.Num()+Parked,false);
        Body->RegisterComponent();
        ++Parked;
    };
    // Service vehicles now occupy and vacate their own district bays.
    // Residential streets get short clusters. Keep the original survey,
    // crossings, station platforms and the entire inlet clear.
    FRandomStream Mix(3759);
    for(int I=-8;I<=10;I++) for(int J=-11;J<=11;J++)
    {
        Roads::Node A{I,J};
        if(Roads::StationAt(A)>=0 || Roads::Class(A,0)!=CityPlan::Road::Local ||
           (FMath::Abs(I)<=5 && FMath::Abs(J)<=5) || Mix.FRand()>.22f) continue;
        int Area=CityPlan::District(A.X()+4000,A.Y());
        int Side=Mix.RandRange(0,1)?1:-1;
        int Count=Mix.RandRange(1,Area==4?3:2);
        for(int N=0;N<Count;N++)
        {
            int Seed=Mix.RandRange(0,9999);
            Park(Fleet::Local(Area,Seed),A.X()+2830+N*865,A.Y()+Side*543,Side,Seed/6);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("LUCID FLEET lods=%d/%d parked=%d imported=%d paint=%d"),Loaded,int(Fleet::Count),Parked,Imported.Num(),int(Finish!=nullptr));
    for(int I=0;I<Street::Count;I++)
    {
        const auto& C=Flow.Cars[I];
        auto& V=Cars[I];
        if(!Models[C.Model]) { UE_LOG(LogTemp,Error,TEXT("Missing traffic mesh")); continue; }
        V.Yaw=C.Dir*90.;
        V.Radius=Fleet::Models[C.Model].Radius;
        V.Body=NewObject<UStaticMeshComponent>(Walker);
        V.Body->SetMobility(EComponentMobility::Movable);
        V.Body->SetStaticMesh(Models[C.Model]);
        V.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        V.Body->SetCanEverAffectNavigation(false);
        V.Body->SetVisibility(false);
        V.Paint=Paint(V.Body,C.Model,I+I/3,1.f,I,true);
        V.Body->SetBoundsScale(1.08f);
        V.Paint->SetScalarParameterValue(TEXT("Heading"),FMath::DegreesToRadians(V.Yaw));
        V.Body->RegisterComponent();
    }
    auto* Wheels=LoadObject<USoundWave>(nullptr,TEXT("/Game/Survey/Tires.Tires"));
    auto* Rail=LoadObject<USoundWave>(nullptr,TEXT("/Game/Survey/train.train"));
    Train=Loop(Walker,Rail,13200);
    Train->SetVolumeMultiplier(.33);
    for(auto& Fx:Effects)
    {
        Fx.Front[0]=Beam(Walker,true);
        Fx.Front[1]=Beam(Walker,true);
        Fx.Rear=Beam(Walker,false);
        Fx.Tires=Loop(Walker,Wheels,3150);
    }
    Driver.Front[0]=Beam(Walker,true);
    Driver.Front[1]=Beam(Walker,true);
    Driver.Rear=Beam(Walker,false);
    Driver.Tires=Loop(Walker,Wheels,3150);
    EngineVoice=NewObject<UAudioComponent>(Walker);
    EngineVoice->bAutoActivate=false;
    EngineVoice->bAllowSpatialization=false;
    EngineVoice->RegisterComponent();
    Exhaust=NewObject<USoundWaveProcedural>(Walker);
    Exhaust->SetSampleRate(24000);
    Exhaust->NumChannels=1;
    Exhaust->Duration=INDEFINITELY_LOOPING_DURATION;
    EngineVoice->SetSound(Exhaust);
    bool Ok=Coaches.Num()==5 && Wheels && Rail && Signals && Lights[0].Num()==14 && Lights[1].Num()==14;
    UE_LOG(LogTemp,Display,TEXT("LUCID TRAFFIC %s cars=%d coaches=%d lights=%d/%d loops=%d"),
        Ok?TEXT("PASS"):TEXT("FAIL"),Street::Count,Coaches.Num(),Lights[0].Num(),Lights[1].Num(),int(Wheels && Rail));
}

void FCityMotion::UpdateSignals()
{
    const int N=Flow.Signal(true), E=Flow.Signal(false);
    int Phase=N+3*E+9*int(Flow.Walk());
    if(Phase==LastPhase || !Signals) return;
    LastPhase=Phase;
    Signals->SetScalarParameterValue(TEXT("NorthLight"),N);
    Signals->SetScalarParameterValue(TEXT("EastLight"),E);
    Signals->SetScalarParameterValue(TEXT("WalkLight"),Flow.Walk()?1:0);
    const FLinearColor Colors[]={{1,.018,.003},{1,.39,.007},{.018,.84,.45}};
    for(int I:{0,1}) for(auto* L:Lights[I]) L->SetLightColor(Colors[I?N:E]);
}

void FCityMotion::Schedule(const FCityClock& Clock,float Glow,float Cover)
{
    auto Filter=[&](UAudioComponent* Sound)
    {
        Sound->SetLowPassFilterEnabled(Cover>.01f);
        Sound->SetLowPassFilterFrequency(17500-15400*Cover);
    };
    Filter(Train);
    for(auto& Fx:Effects) Filter(Fx.Tires);
    Flow.Schedule(Clock);
    Running=.1f+.9f*Glow;
    // Lighting runs at the city clock's 150 ms cadence. Update the shared
    // weather state even on vehicles outside the camera's current cell.
    const float Day=Clock.Day(),Wet=Walker->Surface.Paint;
    if(FMath::Abs(Day-LastDay)>.008f || FMath::Abs(Wet-LastWet)>.008f ||
       FMath::Abs(Running-LastRun)>.008f || (Wet==0 && LastWet!=0))
    {
        LastWet=Wet;LastDay=Day;LastRun=Running;
        auto Surface=[Day,Wet](UMaterialInstanceDynamic* M)
        {
            M->SetScalarParameterValue(TEXT("Rain"),Wet);
            M->SetScalarParameterValue(TEXT("Daylight"),Day);
        };
        for(const auto& V:Cars) if(V.Paint) Surface(V.Paint);
        for(const auto& V:AtCurb)
        {
            Surface(V.Paint);
            if(!V.Relocated) V.Paint->SetScalarParameterValue(TEXT("RunningLights"),V.Lamps*FMath::Max(Running,.81f*Walker->Rain));
        }
    }
    if(Signals) Signals->SetScalarParameterValue(TEXT("CityGlow"),Glow);
}
void FCityMotion::Tick(float Dt,float Rain)
{
    const FVector Eye=Walker->GetActorLocation();
    const FVector Camera=Eye+Walker->ViewOffset;
    auto FinishLevel=[&](auto& V,int Model,FVector Location,bool Player)
    {
        const double Height=Fleet::Models[Model].Height;
        const double Range=FVector::DistSquared(Camera,Location+FVector(0,0,Height*.5));
        const double Pixels=StreetLOD::Coverage(Walker->ViewPixels,Height,Range);
        const bool Near=Player || StreetLOD::CarClose(Pixels,V.Close);
        if(V.Close!=Near)
        {
            V.Paint->SetScalarParameterValue(TEXT("Distant"),Near?0.f:1.f);
            V.Close=Near;
        }
        return Pixels;
    };
    // A seated rider is already inside a traffic footprint. Adding them
    // as a pedestrian would block their own bus on the first bend.
    if(Walker->Driven<0 && !Walker->Ride.Aboard() && (!Walker->bDroneMode || Eye.Z-Walker->ActiveGround(Eye)<380.))
        AddCrosser(Eye);
    // Keep a stopped car separate from a person. Only the former can be
    // passed. Store it once per frame for all simulation substeps.
    TArray<Street::VehicleFootprint,TInlineAllocator<8>> Vehicles;
    for(auto& V:AtCurb)
    {
        const bool Player=Walker->Driven>=0 && &V==&AtCurb[Walker->Driven];
        FinishLevel(V,V.Model,V.Body->GetComponentLocation(),Player);
        if(!V.Relocated) continue;
        const auto& Spec=Fleet::Models[V.Model];
        V.Stopped=Player && FMath::Abs(Walker->Speed)>1.?0.:FMath::Min(2.,V.Stopped+Dt);
        Vehicles.Add(Street::VehicleFootprint{{V.Position.X,V.Position.Y,V.Forward.X,V.Forward.Y},
            double(Spec.HalfLength),double(Spec.HalfWidth),V.Stopped});
    }
    Flow.Rain=Rain;
    // The passenger can speed through a wait. Advance the same fleet in
    // short steps, retaining signals, crosswalk reservations and stops.
    const auto& Ride=Walker->Ride;
    const bool Quick=Ride.Active() && Ride.Express;
    const double Advance=Quick?FMath::Min(double(Dt)*20.,.56):FMath::Min(double(Dt),.15);
    const int Steps=FMath::Max(1,FMath::CeilToInt(Advance*30));
    for(int I=0;I<Steps;I++)
    {
        Flow.StepPeople(Advance/Steps,Crossers.GetData(),Crossers.Num(),
            [this](double X,double Y){return Walker->Depth(FVector(X,Y,0));},
            Vehicles.GetData(),Vehicles.Num());
        if(Quick && Ride.Reached(Flow.Cars[Ride.Vehicle()])) break;
    }
    Crossers.Reset();
    UpdateSignals();
    for(int I=0;I<Street::Count;I++)
    {
        auto& V=Cars[I];
        const auto& C=Flow.Cars[I];
        if(!V.Body) continue;
        FVector P(C.X(),C.Y(),0);
        double Distance=FVector::DistSquared2D(P,Eye);
        bool Visible=Distance<15500.*15500.;
        if(Visible!=V.Body->IsVisible()) V.Body->SetVisibility(Visible);
        if(!Visible) continue;
        float Intensity=FMath::Max(Running,.88f*Rain);
        if(FMath::Abs(V.Lights-Intensity)>.02f)
        {
            V.Paint->SetScalarParameterValue(TEXT("RunningLights"),Intensity);
            V.Lights=Intensity;
        }
        const FVector F(C.Body.FX,C.Body.FY,0);
        const double Heading=FMath::Atan2(F.Y,F.X);
        double Yaw=FMath::RadiansToDegrees(Heading);
        if(FMath::Abs(V.Yaw-Yaw)>.01)
        {
            V.Yaw=Yaw;
            V.Paint->SetScalarParameterValue(TEXT("Heading"),Heading);
        }
        const int Indicator=FMath::Fmod(Flow.Time+.073*I,.78)<.40?C.Indicator:0;
        if(Indicator!=V.Indicator)
        {
            V.Indicator=Indicator;
            V.Paint->SetScalarParameterValue(TEXT("Indicator"),Indicator);
        }
        const FVector R(-F.Y,F.X,0);
        const double Axle=100.*Fleet::Models[C.Model].Axle;
        double A=Walker->ActiveGround(P+Axle*F), B=Walker->ActiveGround(P-Axle*F);
        double Roll=(Walker->ActiveGround(P-83*R)-Walker->ActiveGround(P+83*R))/166.;
        P.Z=(A+B)*.5;
        FRotator Rot(FMath::RadiansToDegrees(FMath::Atan((A-B)/(2.*Axle))),V.Yaw,FMath::RadiansToDegrees(FMath::Atan(Roll)));
        V.Body->SetWorldLocationAndRotation(P,Rot);
        const double Pixels=FinishLevel(V,C.Model,P,false);
        // Only throttle cosmetic wheel work. Brake lamps, world bounds,
        // headlights, road contacts and simulation remain live around corners.
        V.WheelDt+=Dt;
        if(Pixels>=24.)
        {
            if(V.WheelDt>=.25f || (V.WheelDt>=StreetLOD::WheelPeriod(Pixels) &&
               StreetVisibility::NeedsPose(*V.Body,Distance)))
            {
                V.Paint->SetScalarParameterValue(TEXT("WheelAngle"),FMath::Fmod(C.Travel/(V.Radius*100),2.*UE_DOUBLE_PI));
                Street::Pose Before,After;
                C.Locate(C.Along-25.,Before);
                C.Locate(FMath::Min(C.Along+25.,8000.+Street::Exit),After);
                double Turn=Before.FX*After.FY-Before.FY*After.FX;
                double Length=FMath::Max(1.,FVector2D(After.X-Before.X,After.Y-Before.Y).Size());
                float Target=FMath::Clamp(2.*Axle*Turn/Length,-.57,.57);
                V.Steer=FMath::FInterpTo(V.Steer,Target,V.WheelDt,14.f);
                V.Paint->SetScalarParameterValue(TEXT("Steer"),V.Steer);
                V.WheelDt=0;
            }
        }
        else if(V.Steer!=0)
        {
            V.Steer=0;
            V.Paint->SetScalarParameterValue(TEXT("Steer"),0.f);
        }
        if(C.Brake!=V.Braking)
        {
            V.Braking=C.Brake;
            V.Paint->SetScalarParameterValue(TEXT("Brake"),C.Brake?1:0);
        }
    }
    CloseUp(Eye,Rain);
    double Center=FMath::Fmod(42200.+Flow.Time*1600.,88000.)-44000.;
    for(int I=0;I<Coaches.Num();I++)
        Coaches[I]->SetWorldLocation(FVector(5100,Center+(I-2)*1700.,841));
    Train->SetWorldLocation(FVector(5100,Center,841));
    if(FVector::Dist2D(Eye,Train->GetComponentLocation())<13600)
    {
        if(!Train->IsPlaying()) Train->Play();
    }
    else if(Train->IsPlaying()) Train->Stop();
}

// Preserve slot ownership between frames so loops do not restart as the
// nearest cars exchange places. Simulation continues outside the light pool.
void FCityMotion::CloseUp(FVector Eye,float Rain)
{
    TArray<int,TInlineAllocator<Street::Count>> Nearby;
    auto Distance=[&](int I){return FVector::DistSquared2D(Eye,Cars[I].Body->GetComponentLocation());};
    for(int I=0;I<Street::Count;I++)
        if(Cars[I].Body && Cars[I].Body->IsVisible() && Distance(I)<4500.*4500.) Nearby.Add(I);
    Nearby.Sort([&](int A,int B){return Distance(A)<Distance(B);});
    if(Nearby.Num()>6) Nearby.SetNum(6);
    for(auto& Fx:Effects)
    {
        if(Fx.Car<0 || Nearby.RemoveSingle(Fx.Car)) continue;
        Fx.Car=-1;
        Fx.Tires->Stop();
        for(auto* L:Fx.Front) L->SetVisibility(false);
        Fx.Rear->SetVisibility(false);
    }
    Splashes.Reset(374);
    for(auto& Fx:Effects)
    {
        if(Fx.Car<0)
        {
            if(!Nearby.Num()) continue;
            Fx.Car=Nearby.Pop();
            for(auto* L:Fx.Front) L->SetVisibility(true);
            Fx.Rear->SetVisibility(true);
        }
        auto& V=Cars[Fx.Car];
        const auto& C=Flow.Cars[Fx.Car];
        FTransform Pose=V.Body->GetComponentTransform();
        const auto& Spec=Fleet::Models[C.Model];
        for(int J:{0,1})
        {
            Fx.Front[J]->SetIntensity((C.Model>=Fleet::Truck?394.f:285.f)*V.Lights*(1.f+.28f*Rain));
            Fx.Front[J]->SetWorldLocationAndRotation(Pose.TransformPosition(FVector(Spec.HalfLength+4,J?Spec.LampOffset:-Spec.LampOffset,Spec.LightHeight)),
                Pose.TransformRotation(FRotator(-12,0,0).Quaternion()));
        }
        Fx.Rear->SetWorldLocationAndRotation(Pose.TransformPosition(FVector(-Spec.HalfLength-5,0,Spec.LightHeight+11)),
            Pose.TransformRotation(FRotator(-26,180,0).Quaternion()));
        Fx.Rear->SetIntensity(C.Brake?390.f:85.f*V.Lights);
        double Speed=C.Speed/1050.;
        double Wet=FMath::Clamp(.42*Walker->Surface.Spray()+FMath::Max(0.,double(C.Water))/72.,0.,1.);
        Fx.Tires->SetWorldLocation(Pose.GetLocation());
        Fx.Tires->SetVolumeMultiplier(.43*Speed*(.64+Wet*.56));
        Fx.Tires->SetPitchMultiplier(.71+.38*Speed+.018*C.Model);
        if(C.Speed>20 && Distance(Fx.Car)<3400.*3400.)
        {
            if(!Fx.Tires->IsPlaying()) Fx.Tires->Play(.14*(Fx.Car%19));
        }
        else if(Fx.Tires->IsPlaying()) Fx.Tires->Stop();
        if(Speed<.12 || Wet<.06 || Distance(Fx.Car)>3100.*3100.) continue;
        // Short ballistic arcs emanate from both rear contact patches.
        FRandomStream Rng(439+Fx.Car);
        for(int K=0;K<54;K++)
        {
            double Life=.19+.15*Rng.FRand();
            double T=Life*FMath::Frac(Flow.Time/Life+Rng.FRand());
            double Side=K%2?1.:-1.;
            FVector Velocity(-C.Speed*(.34+.55*Rng.FRand()),Side*(35+85*Rng.FRand()),490*Life);
            FVector Local=FVector(-Spec.Axle*100.-12.,Side*Spec.Track*100.,4.+C.Water*.075)+T*Velocity-FVector(0,0,490*T*T);
            double Width=Wet*Speed*(1.-T/Life)*.017;
            FQuat Q=FQuat::FindBetweenNormals(FVector::UpVector,(Velocity-FVector(0,0,980*T)).GetSafeNormal());
            Splashes.Emplace(Pose.TransformRotation(Q),Pose.TransformPosition(Local),FVector(Width,Width,Width*5));
        }
    }
    if(Walker->Driven>=0 && FMath::Abs(Walker->Speed)>220)
    {
        const auto& V=AtCurb[Walker->Driven];
        const auto& Spec=Fleet::Models[V.Model];
        const double Water=FMath::Clamp(.43*Walker->Surface.Spray()+FMath::Max(0.f,Walker->Depth(V.Position))/76.,0.,1.);
        const double Pace=FMath::Min(1.6,FMath::Abs(Walker->Speed)/1400.);
        const double Direction=Walker->Speed>0?1.:-1.;
        FRandomStream Random(31+V.Model);
        const FTransform Transform=V.Body->GetComponentTransform();
        for(int I=0;Water>.08 && I<50;I++)
        {
            double Side=I%2?1.:-1.;
            double Age=.235*FMath::Frac(Flow.Time/.235+Random.FRand());
            FVector Velocity(-Direction*(450.+Random.FRand()*310),Side*(55.+Random.FRand()*134),105.+Random.FRand()*47);
            FVector Origin(-Direction*(Spec.Axle*100.+14),Side*Spec.Track*100.,6);
            FVector Local=Origin+Velocity*Age-FVector(0,0,490*Age*Age);
            double Width=Water*Pace*(1.-Age/.235)*.022;
            FQuat Angle=FQuat::FindBetweenNormals(FVector::UpVector,(Velocity-FVector(0,0,980*Age)).GetSafeNormal());
            Splashes.Emplace(Transform.TransformRotation(Angle),Transform.TransformPosition(Local),FVector(Width,Width,Width*6));
        }
    }
    if(Walker->WetRoad)
    {
        // Per-wheel contact darkening follows the steering pose. The
        // pre-existing central parking mask also works beyond this radius.
        static const FName Slots[]={TEXT("Foot0"),TEXT("Foot1"),TEXT("Foot2"),TEXT("Foot3"),TEXT("Foot4"),
            TEXT("Foot5"),TEXT("Foot6"),TEXT("Foot7"),TEXT("Foot8"),TEXT("Foot9")};
        static const FName Shapes[]={TEXT("Shape0"),TEXT("Shape1"),TEXT("Shape2"),TEXT("Shape3"),TEXT("Shape4"),
            TEXT("Shape5"),TEXT("Shape6"),TEXT("Shape7"),TEXT("Shape8"),TEXT("Shape9")};
        auto GroundContact=[&](int Slot,UStaticMeshComponent* Vehicle,double Axle)
        {
            FLinearColor Footprint(0,0,0,0);
            if(Vehicle)
            {
                FVector P=Vehicle->GetComponentLocation(),F=Vehicle->GetForwardVector();
                double Fade=1.-FMath::SmoothStep(3100.,4500.,FVector::Dist2D(P,Eye));
                Footprint=FLinearColor(.01*P.Y,-.01*P.X,Fade,0);
                Walker->WetRoad->SetVectorParameterValue(Shapes[Slot],FLinearColor(F.Y,-F.X,Axle,0));
            }
            Walker->WetRoad->SetVectorParameterValue(Slots[Slot],Footprint);
        };
        for(int I=0;I<6;I++)
        {
            int J=Effects[I].Car;
            GroundContact(I,J<0?nullptr:Cars[J].Body,J<0?0.:Fleet::Models[Flow.Cars[J].Model].Axle);
        }
        TArray<const ParkedFinish*,TInlineAllocator<16>> Close;
        for(const auto& V:AtCurb)
            if(FVector::DistSquared2D(V.Body->GetComponentLocation(),Eye)<4500.*4500.) Close.Add(&V);
        Close.Sort([&](const ParkedFinish& A,const ParkedFinish& B){
            return FVector::DistSquared2D(A.Body->GetComponentLocation(),Eye) <
                FVector::DistSquared2D(B.Body->GetComponentLocation(),Eye);
        });
        for(int I=0;I<4;I++)
        {
            auto* V=Close.IsValidIndex(I)?Close[I]:nullptr;
            GroundContact(I+6,V?V->Body:nullptr,V?V->Axle:0.);
        }
    }

}

// The optional photo route follows a real vehicle on its ordinary journey.
const Street::Car& FCityMotion::ReviewCar(int Model) const
{
    const Street::Car* Best=nullptr;
    double Nearest=1.e20;
    for(const auto& C:Flow.Cars)
    {
        if(C.Model!=Model) continue;
        double Score=FMath::Square(C.X())+FMath::Square(C.Y());
        if(Score<Nearest) {Nearest=Score;Best=&C;}
    }
    return Best?*Best:Flow.Cars[0];
}

bool FCityMotion::CurbBlocked(FVector P,double Bottom,double Top) const
{
    for(int I=0;I<AtCurb.Num();++I)
    {
        if(I==Walker->Driven) continue;
        const auto& V=AtCurb[I];
        const FVector D=P-V.Position;
        if(FMath::Abs(D.X)>440 || FMath::Abs(D.Y)>440) continue;
        const auto& Spec=Fleet::Models[V.Model];
        if(Bottom>V.Position.Z+Spec.Height+18 || Top<V.Position.Z-26) continue;
        if(FMath::Abs(V.Forward|D)<Spec.HalfLength+30 &&
           FMath::Abs(V.Forward.X*D.Y-V.Forward.Y*D.X)<Spec.HalfWidth+30) return true;
    }
    return false;
}

void FCityMotion::DriverEffects(int Index,double Speed,bool Brake,bool Boost)
{
    auto& Fx=Driver;
    if(Index<0)
    {
        for(auto* Head:Fx.Front) Head->SetVisibility(false);
        Fx.Rear->SetVisibility(false);
        Fx.Tires->Stop();
        EngineVoice->Stop();
        Exhaust->ResetAudio();
        EngineHz=28;
        return;
    }
    auto& V=AtCurb[Index];
    const auto& Spec=Fleet::Models[V.Model];
    float Power=FMath::Max(.24f,Running);
    V.Paint->SetScalarParameterValue(TEXT("Brake"),Brake);
    V.Paint->SetScalarParameterValue(TEXT("RunningLights"),Power);
    const FTransform Pose=V.Body->GetComponentTransform();
    for(int J=0;J<2;J++)
    {
        auto* Head=Fx.Front[J];
        Head->SetVisibility(Power>.25f);
        Head->SetIntensity(580.f*Power);
        Head->SetWorldLocationAndRotation(Pose.TransformPosition(FVector(Spec.HalfLength+4,J?Spec.LampOffset:-Spec.LampOffset,Spec.LightHeight)),
            Pose.TransformRotation(FRotator(-9,0,0).Quaternion()));
    }
    Fx.Rear->SetWorldLocationAndRotation(Pose.TransformPosition(FVector(-Spec.HalfLength-6,0,Spec.LightHeight+11)),
        Pose.TransformRotation(FRotator(-26,180,0).Quaternion()));
    Fx.Rear->SetVisibility(Brake || Power>.25f);
    Fx.Rear->SetIntensity(Brake?410.f:95.f*Power);
    double Pace=FMath::Clamp(FMath::Abs(Speed)/2100.,0.,1.);
    Fx.Tires->SetWorldLocation(V.Position);
    Fx.Tires->SetVolumeMultiplier(Pace*(.46+.21*Walker->Surface.Spray()));
    Fx.Tires->SetPitchMultiplier(.78+.66*Pace);
    if(Pace>.03 && !Fx.Tires->IsPlaying()) Fx.Tires->Play();
    if(Pace<=.03 && Fx.Tires->IsPlaying()) Fx.Tires->Stop();

    // Continuous firing pulses, gear changes and filtered exhaust noise.
    if(Exhaust->GetAvailableAudioByteCount()<4800)
    {
        double Gear=Pace<.34?1.:Pace<.64?.69:.52;
        double Target=(V.Model==Fleet::Truck?.75:1.)*(29.+234.*Pace*Gear+(Boost?24.:0.));
        int16 Samples[2400];
        for(auto& Sample:Samples)
        {
            EngineHz+=.00072*(Target-EngineHz);
            EnginePhase=FMath::Fmod(EnginePhase+EngineHz/24000.,2.);
            double A=EnginePhase*(2.*UE_DOUBLE_PI);
            EngineNoise+=.096*(NoiseStream.FRand()*2.-1.-EngineNoise);
            double Pulse=.46*sin(A)+.26*sin(2*A+.4)+.17*sin(3*A)+.08*sin(A*1.5)+.31*EngineNoise;
            Sample=int16((1950.+Pace*3800.+(Boost?1400.:0.))*Pulse);
        }
        Exhaust->QueueAudio(reinterpret_cast<const uint8*>(Samples),sizeof(Samples));
    }
    if(!EngineVoice->IsPlaying()) EngineVoice->Play();
}
