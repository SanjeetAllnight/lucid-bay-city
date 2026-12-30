#include "Survey.h"
#include "CityMotion.h"
#include "Districts.h"
#include "Pedestrians.h"
#include "Camera/CameraTypes.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/SpotLight.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
double RoadEdge(FVector P)
{
    return FMath::Min(fabs(remainder(P.X-CityPlan::NorthOffset,CityPlan::Pitch)),
                      fabs(remainder(P.Y,CityPlan::Pitch)));
}
FVector SideOf(FVector Forward) { return FVector(-Forward.Y,Forward.X,0); }
}

void ASurveyWalker::UpdateAvatar(float Dt,FVector Delta)
{
    bool Walking=SandboxActive && FreeRoam && !bDroneMode && Driven<0 && !Ride.Aboard();
    NearbyCar=-1;
    const FVector P=GetActorLocation();
    if(Walking && !Ride.Active() && Motion && JumpZ<1)
    {
        double Best=245.;
        for(int I=0;I<Motion->AtCurb.Num();++I)
        {
            const auto& V=Motion->AtCurb[I];
            FVector D=P-V.Position;
            if(D.SizeSquared2D()>600.*600. || FMath::Abs(D.Z)>85.) continue;
            auto& Spec=Fleet::Models[V.Model];
            // Distance to the nearest point on the body, including longer vans.
            double X=FMath::Max(0.,FMath::Abs(D|V.Forward)-Spec.HalfLength);
            double Y=FMath::Max(0.,FMath::Abs(D|SideOf(V.Forward))-Spec.HalfWidth);
            double Gap=sqrt(X*X+Y*Y);
            if(Gap<Best) { Best=Gap; NearbyCar=I; }
        }
    }
    if(Delta.SizeSquared2D()>.015)
        FootYaw=FMath::FixedTurn(FootYaw,Delta.Rotation().Yaw,620.*Dt);
    if(Pedestrians) Pedestrians->Avatar(Walking && ThirdPerson && !bScanning && !Photo.Active && Shops.Chat<0,
        P,FootYaw,Delta.Size2D(),JumpZ>1,Dt);
}

void ASurveyWalker::ChaseCamera(float Dt,FMinimalViewInfo& Out)
{
    if(Ride.Aboard()) {ServiceCamera(Dt,Out);return;}
    if(Seat.Posing()) { SeatCamera(Out);return; }
    const bool Car=Driven>=0;
    if(!SandboxActive || !FreeRoam || bDroneMode || Photo.Active || (!Car && (!ThirdPerson || bScanning))) return;
    double Pace=FMath::Clamp(FMath::Abs(Speed)/2600.,0.,1.);
    const double Roof=Car?Fleet::Models[Motion->AtCurb[Driven].Model].Height:0.;
    FRotator R=Out.Rotation.GetNormalized();
    if(Car)
    {
        R=FRotator(ChasePitch,CarYaw+Orbit+(LookBack?180.:0.),0.);
        Out.FOV=Front.Steady()?78.:78+Pace*7+(Boosting?3:0);
    }
    else
    {
        R.Pitch=FMath::Clamp(R.Pitch-7.,-65.,39.);
        Out.FOV=76;
    }
    Out.Rotation=R;
    FVector P=GetActorLocation();
    FVector Anchor=P+FVector(0,0,Car?Roof*.86+36.:128.);
    FVector Side=SideOf(FRotator(0,R.Yaw,0).Vector());
    double Length=Car?720.+(Front.Steady()?0.:Pace*105.)+(Roof-139.)*.94:FollowLength;
    // Gradually centre the camera beside a parked car. The usual 43 cm
    // shoulder offset can push the swept arm into the flank at hand reach.
    double Shoulder=Car?0.:43.;
    const int Beside=Seat.Active()?Seat.Index:NearbyCar;
    if(!Car && Motion && Motion->AtCurb.IsValidIndex(Beside))
    {
        const auto& V=Motion->AtCurb[Beside];
        const auto& Spec=Fleet::Models[V.Model];
        FVector D=P-V.Position;
        double Gap=FMath::Max(FMath::Abs(D|V.Forward)-Spec.HalfLength,
                              FMath::Abs(D|SideOf(V.Forward))-Spec.HalfWidth);
        Shoulder*=FMath::SmoothStep(64.,210.,Gap);
    }
    FVector Arm=-R.Vector()*Length+Side*Shoulder;
    // Test the actual swept arm against generated scenery, which has no
    // physics collision. Pull in immediately, then ease out after a corner.
    double Reach=Length;
    for(double D=26.;D<Length;D+=24.)
    {
        FVector Probe=Anchor+Arm*(D/Length);
        if(Probe.Z<ActiveGround(Probe)+32 || StreetBlocked(Probe,Probe.Z-16.,Probe.Z+16.) ||
           (RoadEdge(Probe)>1190. && StaticBlocked(Probe)) ||
           (Motion && Motion->Blocked(Probe,Probe.Z-ActiveGround(Probe))))
        {
            Reach=FMath::Max(Car?310.:32.,D-25.);
            break;
        }
    }
    CameraDistance=CameraDistance<=0 || Reach<CameraDistance?Reach:
        FMath::FInterpTo(CameraDistance,Reach,Dt,7.);
    Out.Location=Anchor+Arm*(CameraDistance/Length);
    Out.Location.Z=FMath::Max(Out.Location.Z,ActiveGround(Out.Location)+37.);
    if(!Car && CameraDistance<78)
    {
        Out.Location=P+FVector(0,0,174.);
        if(Pedestrians) Pedestrians->Avatar(false,P,0,0,false,0);
    }
}

FString ASurveyWalker::VehicleName(int Index) const
{
    if(!Motion || !Motion->AtCurb.IsValidIndex(Index)) return {};
    return ModelName(Motion->AtCurb[Index].Model);
}

const TCHAR* ASurveyWalker::ModelName(int Model)
{
    constexpr const TCHAR* Models[]={TEXT("Saloon"),TEXT("Pearl SUV"),TEXT("Yellow taxi"),
        TEXT("Garnet GT"),TEXT("Hatchback"),TEXT("Estate"),TEXT("City cab"),
        TEXT("Panel van"),TEXT("Box truck")};
    static_assert(UE_ARRAY_COUNT(Models)==Fleet::Truck+1);
    return Model>=0 && Model<=Fleet::Truck?Models[Model]:TEXT("Bus");
}

void ASurveyWalker::ReleaseParkingLights(int Index)
{
    auto& V=Motion->AtCurb[Index];
    if(V.Relocated) return;
    // Locally authored light pairs are fixed to the original parking spot.
    for(TActorIterator<ASpotLight> It(GetWorld());It;++It)
    {
        auto* Lamp=It->FindComponentByClass<USpotLightComponent>();
        if(!Lamp || (Lamp->AttenuationRadius!=780 && Lamp->AttenuationRadius!=365)) continue;
        const FVector D=Lamp->GetComponentLocation()-V.Position;
        if(FMath::Abs(FMath::Abs(V.Forward|D)-246.)<20 &&
           FMath::Abs(FMath::Abs(SideOf(V.Forward)|D)-60.)<18) Lamp->SetVisibility(false);
    }
    V.Relocated=true;
}

FLinearColor ASurveyWalker::GarageColor(int Index)
{
    static const FLinearColor Colors[]={{.51,.025,.016},{.022,.076,.23},{.014,.19,.14},
        {.90,.38,.014},{.7,.74,.76},{.026,.03,.036},{.13,.87,.68}};
    static_assert(UE_ARRAY_COUNT(Colors)==CityBook::ColourCount+1);
    return Colors[Index%UE_ARRAY_COUNT(Colors)];
}

void ASurveyWalker::OpenGarage()
{
    if(!Motion || bDroneMode || !FreeRoam || Driven>=0) return;
    if(JumpZ>0) { SetStatusHint(TEXT("Land before opening the garage.")); return; }
    if(GarageFleet.IsEmpty())
    {
        // Reserve at most one real parked vehicle per body type for recalls.
        // Prefer a distant one so the player can still use local curb cars.
        GarageFleet.Init(-1,Fleet::Truck+1);
        for(int I=0;I<Motion->AtCurb.Num();I++)
        {
            const auto& Car=Motion->AtCurb[I];
            if(Car.Model>Fleet::Truck) continue;
            int& Existing=GarageFleet[Car.Model];
            if(Existing<0 || FVector::DistSquared2D(GetActorLocation(),Car.Position)>
                FVector::DistSquared2D(GetActorLocation(),Motion->AtCurb[Existing].Position))
                Existing=I;
        }
    }
    VelocityXY=FVector::ZeroVector;
    bScanning=HideUI=false;
    Garage=true;
    UpdateAvatar(0);
}

void ASurveyWalker::CallVehicle()
{
    int Index=GarageFleet[GarageModel];
    if(Index<0) { SetStatusHint(TEXT("That model is unavailable.")); return; }
    FVector Here=GetActorLocation();
    FVector Gaze=GetControlRotation().Vector().GetSafeNormal2D();
    FVector Spot=Here,Heading=Gaze;
    double Best=DBL_MAX;
    // Project onto adjacent road links. Avoid water, junctions, station bays,
    // piers, parked traffic and pedestrians, leaving room to pull out.
    Roads::Node Nearest{FMath::RoundToInt((Here.X-CityPlan::NorthOffset)/CityPlan::Pitch),
                         FMath::RoundToInt(Here.Y/CityPlan::Pitch)};
    {
        TGuardValue<int> Candidate(Driven,Index);
        // On a pier or in a pedestrian plaza the nearest grid node can
        // have no drivable links. Check neighboring blocks for a legal bay.
        for(int I:{0,-1,1}) for(int J:{0,-1,1}) for(int D=0;D<4;++D)
        {
            Roads::Node Junction{Nearest.I+I,Nearest.J+J};
            if(!Roads::Link(Junction,D)) continue;
            auto Next=Junction.Next(D);
            FVector Forward(Next.I-Junction.I,Next.J-Junction.J,0);
            FVector Origin(Junction.X(),Junction.Y(),0);
            double Base=FMath::Clamp((Here-Origin)|Forward,1750.,6250.);
            for(double Sign:{1.,-1.}) for(double Offset:{0.,870.,-870.,1740.,-1740.,2700.,-2700.})
            {
                double Along=Base+Offset;
                if(Along<1650 || Along>6350) continue;
                FVector F=Forward*Sign;
                FVector P=Origin+Forward*Along+SideOf(F)*395.;
                double Score=FVector::Dist2D(P,Here)+950.*(1.-(F|Gaze));
                if(Score>=Best || Score>18000.) continue;
                if(!DriveClear(P,F,1) || !DriveClear(P,F,-1) || !DriveClear(P+F*165.,F,1)) continue;
                Best=Score;
                Spot=P;
                Heading=F;
            }
        }
    }
    if(Best==DBL_MAX)
    {
        Front.LaunchRace=Garage=false;
        SetStatusHint(TEXT("No clear road nearby. Try the next intersection."));
        return;
    }
    ReleaseParkingLights(Index);
    auto& V=Motion->AtCurb[Index];
    V.Forward=Heading;
    Spot.Z=ActiveGround(Spot);
    V.Position=Spot;
    V.Paint->SetVectorParameterValue(TEXT("BodyTint"),GarageColor(FinishIndex));
    NearbyCar=Index;
    Garage=false;
    // Garage recall has no adjacent walker. Keep its direct handoff.
    StartDriving(Index);
    PlayCue(EMissionCue::Pickup);
    Drive(0.,0,0,false,false);
    if(Front.LaunchRace)
    {
        Front.LaunchRace=false;
        ToggleSprint();
    }
}

#include "SeatMotion.inl"

void ASurveyWalker::StartDriving(int Index)
{
    Driven=Index;
    PivotTurn={};
    auto& V=Motion->AtCurb[Driven];
    ReleaseParkingLights(Driven);
    V.Paint->SetScalarParameterValue(TEXT("Occupied"),1);
    Speed=Steering=Orbit=LookTimer=CameraDistance=0;
    ChasePitch=-13;
    CarYaw=V.Forward.Rotation().Yaw;
    JumpZ=JumpSpeed=0;
    VelocityXY=FVector::ZeroVector;
    bScanning=bFlashlightOn=LookBack=false;
    UpdateFlashlight();
    SetActorLocation(V.Position);
    Controller->SetControlRotation(FRotator(0,CarYaw,0));
    UpdateAvatar(0);
    Motion->DriverEffects(Driven,0,false,false);
    SetStatusHint(TEXT(""),0.f);
}

void ASurveyWalker::ChangeSeat()
{
    if(!Motion || !Pedestrians || bDroneMode || !FreeRoam || Seat.Active()) return;
    const int Index=Driven<0?NearbyCar:Driven;
    if(!Motion->AtCurb.IsValidIndex(Index)) return;
    if(FMath::Abs(Speed)>95)
    {
        SetStatusHint(TEXT("Stop to step out. Hold Space to brake."),1.7f);
        return;
    }
    if(!BeginSeat(Index,Driven<0))
        SetStatusHint(Driven<0?TEXT("Move closer to a clear front door."):TEXT("Both doors blocked. Move into the open."),2.f);
}

void ASurveyWalker::Park()
{
    if(Driven<0) return;
    auto& V=Motion->AtCurb[Driven];
    for(auto Key:{TEXT("Steer"),TEXT("Brake"),TEXT("RunningLights"),TEXT("Occupied")})
        V.Paint->SetScalarParameterValue(Key,0);
    Motion->DriverEffects(-1,0,false,false);
    Driven=Circuit=-1;
    RaceTime=0;
    Boosting=LookBack=false;
    PassDistance.Reset();
    ChainWindow=0;
    PassChain=0;
    Speed=Steering=CameraDistance=0;
    SetStatusHint(TEXT(""),0.f);
}

bool ASurveyWalker::DriveClear(FVector P,FVector Forward,int Sign) const
{
    const auto& Spec=Fleet::Models[Motion->AtCurb[Driven].Model];
    const FVector Right=SideOf(Forward);
    const double Length=Spec.HalfLength-20., Width=Spec.HalfWidth-17.;
    // Sweep the leading corners, bumper and flanks. A stopped driver must
    // be able to back away from traffic or a pedestrian at the other end.
    for(double Along:{Length,Length*.45,0.,-Length*.55,-Length})
    {
        FVector Row=P+Forward*(Along*Sign);
        for(double Side:{-Width,0.,Width})
        {
            FVector Q=Row+Right*Side;
            if(RoadEdge(Q)>880. || StaticBlocked(Q)) return false;
            if(Southbank::InDistrict(Q.X,Q.Y) && Southbank::OnPier(Q.X,Q.Y)) return false;
            if(Along>=0 && Motion->Blocked(Q)) return false;
        }
    }
    return !Pedestrians || !Pedestrians->InPath(P+Forward*(Sign*Length*.5),Forward,Length*.5,Width);
}

void ASurveyWalker::Drive(float Dt,int Gas,int Turn,bool Handbrake,bool Rush)
{
    auto& V=Motion->AtCurb[Driven];
    const auto& Spec=Fleet::Models[V.Model];
    const double Tune=V.Model==Fleet::Garnet?1.21:V.Model==Fleet::Truck?.67:V.Model==Fleet::Van?.84:1.;
    const bool Brake=Handbrake || (Speed*Gas<0.);
    const double Water=FMath::Clamp(double(Depth(V.Position))/130.,0.,1.);
    const double Grip=1.-.14*Rain-.23*Water;
    Boosting=Rush && !Brake && Gas>0 && Speed>180 && Boost>0;
    Boost=FMath::Clamp(Boost+Dt*(Boosting?-.36f:Rush?0.f:.083f),0.f,1.f);
    const double Limit=(Boosting?3280.:2320.)*Tune*(1.-Water*.18);
    if(Brake || !Gas)
        Speed=FMath::FInterpConstantTo(Speed,0.,Dt,Brake?(Handbrake?1950.:1460.)*Grip:145.+Water*210.);
    else
    {
        double Target=Gas>0?Limit:-780.;
        double Power=Boosting?1110.:Gas<0?452.:650.*Tune;
        Speed=FMath::FInterpConstantTo(Speed,Target,Dt,Power*Grip);
    }
    const double MaxSteer=(Handbrake?.88:.66)*Grip/(1.+FMath::Square(Speed/1480.));
    Steering=FMath::FInterpTo(Steering,Turn*MaxSteer,Dt,Turn?9.:15.);
    FVector P=V.Position;
    int Steps=FMath::Max(1,FMath::CeilToInt(FMath::Abs(Speed)*Dt/24.));
    const double TravelStep=Speed*Dt/Steps;
    for(int I=0;I<Steps && TravelStep!=0.;++I)
    {
        double Yaw=FRotator::NormalizeAxis(CarYaw+FMath::RadiansToDegrees(TravelStep*Steering/(200.*Spec.Axle)));
        FVector Forward=FRotator(0,Yaw,0).Vector();
        FVector Next=P+Forward*TravelStep;
        if(!DriveClear(Next,Forward,TravelStep>0?1:-1))
        {
            if(FMath::Abs(Speed)>650.) PlayCue(EMissionCue::RelayError);
            Speed=0;
            Boosting=false;
            break;
        }
        P=Next;
        CarYaw=Yaw;
        V.Forward=Forward;
        V.Wheel=FMath::Fmod(V.Wheel+TravelStep/(Spec.Radius*100),2.*UE_DOUBLE_PI);
    }
    const double Axle=100.*Spec.Axle;
    const FVector Side=SideOf(V.Forward)*Spec.Track*100.;
    const double A=ActiveGround(P+V.Forward*Axle),B=ActiveGround(P-V.Forward*Axle);
    P.Z=(A+B)*.5;
    double Pitch=FMath::RadiansToDegrees(atan((A-B)/(2.*Axle)));
    double Roll=FMath::RadiansToDegrees(atan((ActiveGround(P-Side)-ActiveGround(P+Side))/(200.*Spec.Track)));
    V.Position=P;
    V.Body->SetWorldLocationAndRotation(P,FRotator(Pitch,CarYaw,Roll));
    V.Paint->SetScalarParameterValue(TEXT("WheelAngle"),V.Wheel);
    V.Paint->SetScalarParameterValue(TEXT("Steer"),Steering);
    V.Paint->SetScalarParameterValue(TEXT("Heading"),FMath::DegreesToRadians(CarYaw));
    Motion->DriverEffects(Driven,Speed,Brake,Boosting);
    SetActorLocation(P);
    Controller->SetControlRotation(FRotator(0,CarYaw,0));
    CleanPasses(Dt);
    CheckGate(Dt);
}

// Reward passing moving traffic in a tight gap without requiring a race.
void ASurveyWalker::CleanPasses(float Dt)
{
    ChainWindow=FMath::Max(0.f,ChainWindow-Dt);
    if(ChainWindow<=0 || Speed<5.) {PassChain=0;ChainWindow=0;}
    if(Speed<1000.) {PassDistance.Reset();return;}
    if(PassDistance.IsEmpty()) PassDistance.Init(0.,Street::Count);
    const auto& V=Motion->AtCurb[Driven];
    const auto& Spec=Fleet::Models[V.Model];
    const FVector Right=SideOf(V.Forward);
    for(int I=0;I<Street::Count;I++)
    {
        const auto& C=Motion->Flow.Cars[I];
        FVector D=FVector(C.X(),C.Y(),0)-V.Position;
        double Last=PassDistance[I];
        PassDistance[I]=0;
        if(D.SizeSquared2D()>1300.*1300. || C.Speed<100.) continue;
        double Alignment=C.Body.FX*V.Forward.X+C.Body.FY*V.Forward.Y;
        double Ahead=D|V.Forward;
        double Clearance=FMath::Abs(D|Right)-Spec.HalfWidth-C.Width();
        if(FMath::Abs(Alignment)<.91 || Clearance<20 || Clearance>160 || Speed<C.Speed*Alignment+270.) continue;
        PassDistance[I]=Ahead;
        if(Last<=0 || Ahead>0) continue;
        ++PassChain;
        ChainWindow=6;
        Boost=FMath::Min(1.f,Boost+.22f);
        PlayCue(EMissionCue::Pickup);
    }
}

// Corners are street intersections. Each course returns to its start;
// the Southbank loop deliberately uses both road bridges over the inlet.
void ASurveyWalker::ToggleSprint()
{
    if(Circuit>=0)
    {
        Circuit=-1;
        SetStatusHint(TEXT("Circuit cancelled"),1.6f);
        return;
    }
    Circuit=Districts::Zone(GetActorLocation());
    Gate=0;
    RaceTime=BestLap=0;
    Gates.Reset();
    auto Course=[this](const TCHAR* Title,std::initializer_list<Roads::Node> Points)
    {
        RaceName=Title;
        for(auto Corner:Points)
        {
            FVector Target(Corner.X(),Corner.Y(),0.);
            Target.Z=ActiveGround(Target);
            Gates.Add(Target);
        }
    };
    switch(Circuit)
    {
    case 0: Course(TEXT("Market Run"),{{0,0},{2,0},{2,1},{-1,1},{-1,0}}); break;
    case 1: Course(TEXT("Meridian Mile"),{{8,0},{11,0},{11,2},{9,2},{9,1},{7,1},{7,0}}); break;
    case 2: Course(TEXT("Night Freight"),{{0,9},{3,9},{3,11},{-2,11},{-2,8},{0,8}}); break;
    case 3: Course(TEXT("Twin Bridges"),{{-9,2},{-11,2},{-11,-2},{-8,-2},{-8,2}}); break;
    default: Course(TEXT("Willow Loop"),{{0,-9},{2,-9},{2,-11},{1,-11},{1,-10},{-2,-10},{-2,-9}}); break;
    }
    BestLap=Front.Book.Best(Circuit)*.001f;
    SetStatusHint(TEXT("Cross the start marker to start the clock."),3.);
}

FVector ASurveyWalker::GatePoint(int Offset) const
{
    return Gates[(Gate+Offset)%Gates.Num()];
}

void ASurveyWalker::CheckGate(float Dt)
{
    if(Circuit<0) return;
    if(Gate>0) RaceTime+=Dt;
    if(FVector::DistSquared2D(GetActorLocation(),GatePoint())>FMath::Square(1220.)) return;
    if(Gate==Gates.Num())
    {
        bool Record=BestLap<=0 || RaceTime<BestLap;
        if(Record)
        {
            BestLap=RaceTime;
            Stamp(CityBook::Tracks);
            Front.Book.Record(Circuit,FMath::RoundToInt32(BestLap*1000.f));
            SaveProgress(0.f,true);
            const bool Saved=Front.Enabled && !Front.BookFailed;
            SetStatusHint(FString::Printf(TEXT("%s    /    %.2f s    /    %s"),*RaceName,RaceTime,
                Saved?TEXT("Personal best"):TEXT("Could not save time")),7.f);
        }
        else SetStatusHint(FString::Printf(TEXT("%s    /    %.2f s    /    Best %.2f s"),*RaceName,RaceTime,BestLap),7.f);
        PlayCue(EMissionCue::DispatchSent);
        Circuit=-1;
        return;
    }
    PlayCue(Gate?EMissionCue::GaugeLog:EMissionCue::Pickup);
    Boost=FMath::Min(1.f,Boost+.24f);
    if(!Gate) SetStatusHint(TEXT("Go!"),.8f);
    ++Gate;
}
