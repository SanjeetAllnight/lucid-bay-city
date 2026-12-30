#pragma once
#include "RoadNetwork.h"

namespace Street
{
struct Pose
{
    double X=0,Y=0,FX=1,FY=0;
    double Ahead(double x,double y) const {return (x-X)*FX+(y-Y)*FY;}
    double Side(double x,double y) const {return (y-Y)*FX-(x-X)*FY;}
};

// A player car can be facing either way or parked diagonally. Use its
// complete footprint, including the ends of the bumpers, to clear a pass.
struct VehicleFootprint
{
    Pose Body;
    double Half,Width,Stopped;
    double LengthOn(const Pose& P) const
    {
        return Half*std::abs(P.FX*Body.FX+P.FY*Body.FY)+
               Width*std::abs(P.FX*Body.FY-P.FY*Body.FX);
    }
    double WidthOn(const Pose& P) const
    {
        return Width*std::abs(P.FX*Body.FX+P.FY*Body.FY)+
               Half*std::abs(P.FX*Body.FY-P.FY*Body.FX);
    }
    bool Touches(const Pose& P,double Length,double Side) const
    {
        const double Dot=std::abs(P.FX*Body.FX+P.FY*Body.FY);
        const double Cross=std::abs(P.FX*Body.FY-P.FY*Body.FX);
        return std::abs(P.Ahead(Body.X,Body.Y))<Length+Half*Dot+Width*Cross &&
               std::abs(P.Side(Body.X,Body.Y))<Side+Half*Cross+Width*Dot &&
               std::abs(Body.Ahead(P.X,P.Y))<Half+Length*Dot+Side*Cross &&
               std::abs(Body.Side(P.X,P.Y))<Width+Length*Cross+Side*Dot;
    }
};

// Coordinates are distances along the current street. Nothing depends on
// the frame rate. The optional second sweep rejoins after a stopped car.
// Both ends are tangent to the lane, including across a straight junction.
struct LanePath
{
    bool Outer=false,Planned=false,Bypass=false;
    double Start=0,Finish=0,Back=0,Done=0;
    bool Changing() const {return Finish>0;}
    bool Returns() const {return Done>0;}
    bool EndsOutside() const {return Outer!=(Changing() && !Returns());}
    bool Settled(double S) const {return S>=std::max(Finish,Done);}
    static double Ease(double S,double A,double B)
    {
        const double U=std::clamp((S-A)/(B-A),0.,1.);
        return U*U*(3.-2.*U);
    }
    double Weight(double S) const
    {
        double U=Changing()?Ease(S,Start,Finish):0.;
        if(Returns()) U-=Ease(S,Back,Done);
        return Outer?1.-U:U;
    }
    int Signal(double S) const
    {
        const int Turn=Outer?-1:1;
        if(Changing() && S>=Start-745. && S<Finish) return Turn;
        if(Returns() && S>=Back-745. && S<Done) return -Turn;
        return 0;
    }
};
}
