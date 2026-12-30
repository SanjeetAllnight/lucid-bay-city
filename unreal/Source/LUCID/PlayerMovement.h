#pragma once
#include "CoreMinimal.h"
#include "Fleet.h"

// Yaw is in degrees, positions in centimetres. Pivot without changing
// controller yaw, so orbiting the camera alone never moves the player.
struct FPlantedTurn
{
    double Start=0, Arc=0, Time=0;
    bool Active() const { return Arc!=0; }
    double Beats() const { return FMath::Abs(Arc)>110.?2.:1.; }
    double Duration() const { return .144*Beats()+.00089*FMath::Abs(Arc); }
    double Progress() const { return FMath::Clamp(Time/Duration(),0.,1.); }
    double Facing() const { return Start+Arc*FMath::SmoothStep(0.,1.,Progress()); }
    double BootYaw(int Side,double& Lift) const
    {
        // Lead into the turn with the inside foot. Alternate support, using
        // two smaller pivots for a reversal rather than crossing the legs.
        double Phase=Progress()*Beats();
        double Beat=FMath::FloorToDouble(Phase);
        double Step=FMath::Clamp(2.*(Phase-Beat)-(Side*Arc>0?0.:1.),0.,1.);
        Lift=6.*FMath::Square(FMath::Sin(UE_DOUBLE_PI*Step));
        return Start+Arc*(Beat+FMath::SmoothStep(0.,1.,Step))/Beats();
    }
};

struct FDoorFit
{
    double Rear,Hinge,Width,Sill,Top,Handle,Grip,Seat,Cushion,PullHeight;
};
inline constexpr FDoorFit DoorFit[]={
#include "AccessDimensions.inl"
};
static_assert(UE_ARRAY_COUNT(DoorFit)==Fleet::Truck+1);

struct FSeatMotion
{
    int Index=-1, Model=0, Side=1;
    bool Entering=true;
    double Phase=0;
    TArray<FVector,TInlineAllocator<3>> Route;
    FTransform Car=FTransform::Identity;
    FRotator FromView=FRotator::ZeroRotator;
    double FromArm=0;
    bool Active() const {return Index>=0;}
    bool Posing() const {return Active() && Route.IsEmpty();}
    const FDoorFit& Fit() const {return DoorFit[Model];}
    double Duration() const {return Model>=Fleet::Van?2.32:1.92;}
    double Ease(double A,double B) const {return FMath::SmoothStep(A,B,Phase);}
    double Open() const {return Ease(.14,.40)*(1.-Ease(.795,.98));}
    FQuat Swing() const {return FRotator(0,-Side*64.*Open(),0).Quaternion();}
    FVector Pivot() const {return FVector(Fit().Hinge,Side*Fit().Width,0);}
    FVector DoorPoint(FVector P) const {return Pivot()+Swing().RotateVector(P-Pivot());}
    FVector Stance() const {return FVector(Fit().Handle-32.,Side*(Fit().Width+47.),0);}
    FVector GripPoint() const {return DoorPoint({Fit().Handle,Side*(Fit().Width+3.),Fit().Grip});}
    // Root follows the outside edge of the door, then steps across its
    // swept arc into the footwell. Exit uses the same constraints in reverse.
    FVector Root() const
    {
        const auto& D=Fit();
        const double Pull=Ease(.14,.40);
        FVector P=GripPoint()-FVector(32.+21.*Pull,Side*(-44.+60.*Pull),D.Grip);
        P=FMath::Lerp(P,FVector(D.Seat+12.,Side*(D.Width+41.),0),Ease(.39,.55));
        // Keep weight on the outside bolster while pulling the door in.
        double Slide=15.*(1.-Ease(.79,.945));
        return FMath::Lerp(P,FVector(D.Seat,Side*(39.+Slide),0),Ease(.55,.76));
    }
    double Yaw() const {return -Side*58.*(1.-Ease(.14,.49));}
};
