#include "Transit.h"
#include "Survey.h"
#include "CityMotion.h"
#include "Districts.h"
#include "Pedestrians.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

namespace
{
FVector AtStop(int Id,int Along,int Side)
{
    auto P=Roads::Platform(Id,Along,Side);
    return FVector(P.X,P.Y,0);
}
FVector Heading(const Street::Car& C) {return FVector(C.Body.FX,C.Body.FY,0);}
FVector ToCurb(const Street::Car& C) {return FVector(-C.Body.FY,C.Body.FX,0);}
void Cut(APlayerController* PC)
{
    if(PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(.88f,0.f,.36f,FLinearColor::Black,false,false);
}
}

int ASurveyWalker::NearbyService(int& Kind) const
{
    if(!Motion || !FreeRoam || Driven>=0 || bDroneMode || JumpZ>1 || Seat.Active()) return -1;
    const FVector P=GetActorLocation();
    const Roads::Node A{FMath::FloorToInt((P.X-CityPlan::NorthOffset)/CityPlan::Pitch),
                        FMath::RoundToInt(P.Y/CityPlan::Pitch)};
    const int Id=Roads::StationAt(A);
    if(Id<0) return -1;
    const FVector Offset=(P-AtStop(Id,0,0))*Roads::Facing(Id);
    Kind=Offset.Y<0;
    if(FMath::Abs(Offset.X-(Kind?Roads::TaxiAlong:Roads::StopAlong))>990.) return -1;
    if(FMath::Abs(Offset.Y)>1260. || FMath::Abs(Offset.Y)<(Kind?825.:682.)) return -1;
    return Id;
}

bool ASurveyWalker::FindPlatform(int Id,int Kind,FVector& P,bool AvoidPeople) const
{
    // Behind the stop flag, then along the open strip behind the shelter.
    // Probe actual collision because garage vehicles can be left anywhere.
    for(int Offset:{0,145,-130,285,-330,-540,-690,-830,-1110,-1330})
    for(int Side:{1050,1140,975})
    {
        const int Along=(Kind?2350:3390)+Offset;
        if(FMath::Abs(Along-(Kind?Roads::TaxiAlong:Roads::StopAlong))>990.) continue;
        FVector Q=AtStop(Id,Along,Kind?-Side:Side);
        Q.Z=ActiveGround(Q);
        if(Blocked(Q) || Depth(Q)>80.f) continue;
        if(AvoidPeople && Pedestrians && Pedestrians->InPath(Q,FVector::ForwardVector,32,32)) continue;
        P=Q;
        return true;
    }
    return false;
}

bool ASurveyWalker::VisitPlatform(int Id,int Kind)
{
    FVector P;
    if(!FindPlatform(Id,Kind,P)) return false;
    ResetWalk();
    CityMap=false;
    HideUI=false;
    PinnedStop=-1;
    SetActorLocation(P);
    FootYaw=(AtStop(Id,Kind?2327:2785,Kind?-553:518)-P).Rotation().Yaw;
    Controller->SetControlRotation(FRotator(-6.,FootYaw,0));
    Cut(Cast<APlayerController>(Controller));
    UpdateAvatar(0);
    return true;
}

void ASurveyWalker::JoinService(int Id,int Kind)
{
    Ride={};
    Ride.Stop=Id;
    Ride.Kind=Kind;
    Shops.Discover(Id);
    PlatformSteps.Reset();
    PivotTurn={};
    bScanning=false;
    VelocityXY=FVector::ZeroVector;
    JumpZ=JumpSpeed=0;
    StatusHintTimer=0;
    HideUI=false;
    UpdateAvatar(0);
}

bool ASurveyWalker::StopEarly(Street::Car& C)
{
    // Only plan a pull-out before entering it. Never change the path of a
    // vehicle committed to a junction, a regular stop or a turn pocket.
    if(C.Bay() || C.Committed || C.Along>2320. || C.Pocket() || C.Lanes.Outer || C.Lanes.Changing() ||
       C.From.I==1 || C.From.I<=-10 || C.From.Next(C.Dir).I<=-10) return false;
    auto Trial=C;
    Trial.ExtraStop=true;
    for(double Along=2350.;Along<5850.;Along+=80.)
    {
        Street::Pose Pose;
        Trial.Locate(Along,Pose);
        const FVector F(Pose.FX,Pose.FY,0),R(-Pose.FY,Pose.FX,0);
        for(double U:{-C.Half(),0.,C.Half()})
        {
            const FVector Probe=FVector(Pose.X,Pose.Y,0)+F*U;
            if(Depth(Probe)>64 || Southbank::OpenWater(Probe.X,Probe.Y)) return false;
            for(double V:{-C.Width(),0.,C.Width()})
            {
                const FVector Q=Probe+R*V;
                if(StreetBlocked(Q,ActiveGround(Q),ActiveGround(Q)+Fleet::Models[C.Model].Height)) return false;
            }
        }
    }
    Trial.Locate(Trial.Bay(),Trial.Body);
    FVector P=FVector(Trial.X(),Trial.Y(),0)+ToCurb(Trial)*(1020.-(Ride.Kind?553.:518.));
    if(Blocked(P) || Depth(P)>64 || (Pedestrians && Pedestrians->InPath(P,Heading(Trial),55,40))) return false;
    C.ExtraStop=true;
    return true;
}

bool ASurveyWalker::LeaveService(const Street::Car& C)
{
    FVector P;
    if(C.ExtraStop)
    {
        const FVector F=Heading(C),R=ToCurb(C);
        bool Safe=false;
        for(double Offset:{0.,125.,-125.,240.,-240.,375.,-375.})
        {
            P=FVector(C.X(),C.Y(),0)+F*Offset+R*(1020.-(Ride.Kind?553.:518.));
            P.Z=ActiveGround(P);
            if(!Blocked(P) && Depth(P)<65 && (!Pedestrians || !Pedestrians->InPath(P,F,32,32)))
            {
                Safe=true;
                break;
            }
        }
        if(!Safe) return false;
    }
    else if(!FindPlatform(C.Terminal(),Ride.Kind,P)) return false;
    const bool Completed=!C.ExtraStop && C.Terminal()==Ride.Target();
    if(Completed)
    {
        Shops.Discover(Ride.Target());
        Front.Book[CityBook::Log::Rides]|=1<<(Ride.Kind*Roads::HubCount+Ride.Stop%Roads::HubCount);
        Stamp(CityBook::Lines);
    }
    const FString Notice=Completed?FString::Printf(TEXT("Arrived at %s"),Districts::Stops[C.Terminal()]):
                                   FString(TEXT("Back on foot"));
    Ride={};
    PlatformSteps.Reset();
    CameraDistance=0;
    VelocityXY=FVector::ZeroVector;
    FootYaw=Heading(C).Rotation().Yaw;
    Controller->SetControlRotation(FRotator(-6.,FootYaw,0));
    SetActorLocation(P);
    HideUI=false;
    MouseWarmup=2;
    Cut(Cast<APlayerController>(Controller));
    PlayCue(EMissionCue::DoorClose);
    UpdateAvatar(0);
    SetStatusHint(Notice,2.5f);
    return true;
}

void ASurveyWalker::TickRide(float Dt,APlayerController* PC)
{
    auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Press(EKeys::R) || Press(EKeys::Home)) {ResetWalk();HideUI=false;return;}
    if(Press(EKeys::H)) HideUI=!HideUI;
    const bool Cancel=Press(EKeys::E) || Press(EKeys::Escape);
    auto& C=Motion->Flow.Cars[Ride.Vehicle()];
    Ride.Elapsed+=Dt;
    float MX=0,MY=0;
    ReadLook(PC,MX,MY);
    if(Press(EKeys::SpaceBar)) Ride.Express=!Ride.Express;
    if(!Ride.Aboard())
    {
        if(Cancel || Press(EKeys::W) || Press(EKeys::A) || Press(EKeys::S) || Press(EKeys::D))
        {
            Ride={};
            PlatformSteps.Reset();
            UpdateAvatar(0);
            SetStatusHint(TEXT("Trip cancelled"),1.5f);
            return;
        }
        auto View=GetControlRotation().GetNormalized();
        PC->SetControlRotation(FRotator(FMath::Clamp(View.Pitch-MY*.12,-73.,60.),View.Yaw+MX*.13,0));
        if(!Ride.Reached(C)) {UpdateAvatar(Dt);return;}
        C.Dwell=FMath::Max(C.Dwell,1.4);
        Ride.Express=false;
        if(PlatformSteps.IsEmpty())
        {
            // The blue backboard and bench block the direct line. Guide
            // the walker around the open end, then toward the front door.
            const FVector Local=(GetActorLocation()-AtStop(Ride.Stop,0,0))*Roads::Facing(Ride.Stop);
            auto Add=[&](int X,int Y) {PlatformSteps.Add(AtStop(Ride.Stop,X,Y));};
            if(Ride.Kind) {Add(2390,-1050);Add(2390,-727);}
            else
            {
                if(Local.Y>865. || Local.X>3250.) {Add(3380,1040);Add(3380,742);}
                else Add(2850,731);
                Add(3149,711);
            }
        }
        FVector Before=GetActorLocation(),Delta=PlatformSteps[0]-Before;
        Delta.Z=0;
        Step(Delta.GetClampedToMaxSize(235.*FMath::Min(Dt,.10f)));
        UpdateAvatar(Dt,GetActorLocation()-Before);
        Ride.Join+=Dt;
        if(FVector::Dist2D(GetActorLocation(),PlatformSteps[0])<3.) PlatformSteps.RemoveAt(0);
        // The wait action is also accessible behind the shelter. If
        // another person or prop blocks the aisle, finish with the seat cut.
        if(!PlatformSteps.IsEmpty() && Ride.Join<4.) return;
        if(!Ride.Board(C)) return;
        PlatformSteps.Reset();
        if(PinnedStop==Ride.Stop%Roads::HubCount && PinnedKind==Ride.Kind &&
            PinnedReturn==(Ride.Stop>=Roads::HubCount)) PinnedStop=-1;
        Ride.Yaw=Heading(C).Rotation().Yaw;
        CameraDistance=0;
        PlayCue(EMissionCue::DoorClose);
        Cut(PC);
        UpdateAvatar(0);
    }
    else if(Cancel)
    {
        Ride.Requested=true;
        HideUI=false;
        PlayCue(EMissionCue::Pickup);
    }
    if(Ride.Requested && !C.AtCurb()) StopEarly(C);
    if(Ride.Reached(C))
    {
        if(LeaveService(C)) return;
        // A blocked curb is never a valid spawn. Stay on the vehicle
        // until there is room or the player uses the home shortcut.
        Ride.Express=false;
        C.Dwell=FMath::Max(C.Dwell,.9);
        SetStatusHint(TEXT("Waiting for space on the pavement"),1.f);
    }
    if(Press(EKeys::V)) {Ride.Window=!Ride.Window;Ride.Orbit=0;Ride.Pitch=-15.;Ride.Arm=0.;}
    if(Press(EKeys::MiddleMouseButton)) {Ride.Orbit=0; Ride.Pitch=-15.;}
    Ride.Orbit=Ride.Window?FMath::Clamp(Ride.Orbit+MX*.14,-36.,149.):FRotator::NormalizeAxis(Ride.Orbit+MX*.14);
    Ride.Pitch=FMath::Clamp(Ride.Pitch-MY*.10,-40.,Ride.Window?6.:-6.);
    Ride.Yaw=FMath::FixedTurn(Ride.Yaw,Heading(C).Rotation().Yaw,(Ride.Express?960.:120.)*Dt);
    FVector P(C.X(),C.Y(),0);
    P.Z=ActiveGround(P);
    SetActorLocation(P);
    PC->SetControlRotation(FRotator(0,Ride.Yaw,0));
}

void ASurveyWalker::ServiceCamera(float Dt,FMinimalViewInfo& Out)
{
    const auto& C=Motion->Flow.Cars[Ride.Vehicle()];
    const double H=Fleet::Models[C.Model].Height;
    FVector P=GetActorLocation();
    if(Ride.Window)
    {
        // Just outside the passenger-side window, with the sill and
        // flank at the edge of frame. The bus shell has opaque glass.
        const double Yaw=Heading(C).Rotation().Yaw;
        Out.Location=P+Heading(C)*(Ride.Kind?-62.:70.)+ToCurb(C)*(C.Width()+18.)+
            FVector(0,0,Ride.Kind?122.:172.);
        Out.Rotation=FRotator(FMath::Clamp(Ride.Pitch+11.,-29.,17.),Yaw+FMath::Clamp(33.+Ride.Orbit,-3.,182.),0.);
        Out.FOV=79.;
        return;
    }
    Out.FOV=75.;
    Out.Rotation=FRotator(Ride.Pitch,Ride.Yaw+Ride.Orbit,0.);
    FVector Anchor=P+FVector(0,0,H*.84+30.);
    FVector Back=-Out.Rotation.Vector();
    const double Length=Ride.Kind?800.:1220.;
    double Reach=Length;
    // Ignore the ridden car's own footprint. Check the full sweep against
    // storefronts, station canopies, bridgework and the nearby traffic.
    for(double D=24.;D<Length;D+=32.)
    {
        FVector Q=Anchor+Back*D;
        const double Floor=ActiveGround(Q);
        if(Q.Z<Floor+36. || StreetBlocked(Q,Q.Z-18,Q.Z+18) ||
           ((FMath::Min(fabs(remainder(Q.X-CityPlan::NorthOffset,8000.)),fabs(remainder(Q.Y,8000.)))>1160.) && StaticBlocked(Q))
           || (!C.Contains(Q.X,Q.Y) && Motion->Blocked(Q,Q.Z-Floor)))
        {Reach=FMath::Max(0.,D-35.);break;}
    }
    Ride.Arm=Ride.Arm<=0 || Reach<Ride.Arm?Reach:FMath::FInterpTo(Ride.Arm,Reach,Dt,6.);
    Out.Location=Anchor+Back*Ride.Arm;
    Out.Location.Z=FMath::Max(Out.Location.Z,P.Z+H+28.);
}
