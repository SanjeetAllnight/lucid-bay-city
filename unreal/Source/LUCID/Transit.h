#pragma once
#include "Traffic.h"

namespace Street
{
// Stop IDs name platforms. Vehicle IDs name services, even after the
// vehicle leaves a platform and returns on a later circuit.
constexpr int VehicleId(int Stop,int Kind) {return Kind*Roads::HubCount+Stop%Roads::HubCount;}
constexpr int LegAt(int Stop,int Kind)
{
    return Stop<Roads::HubCount?0:Car::ReturnLeg(VehicleId(Stop,Kind));
}
inline double Until(const Car& C,int Stop)
{
    int Legs=Flow::Legs(C.Service);
    int Diff=(LegAt(Stop,C.Service/Roads::HubCount)-C.Leg+Legs)%Legs;
    const double Centre=C.Service<Roads::HubCount?Roads::StopAlong+265:8000-Roads::TaxiAlong+373;
    // Lane coordinates parameterize junction arcs. Only a progress estimate.
    if(Diff==0 && C.Served && !C.AtCurb()) Diff=Legs;
    return std::max(0.,Diff*CityPlan::Pitch+Centre-C.Along);
}
struct Ride
{
    int Stop=-1,Kind=0,Visit=-1;
    bool Express=false,Requested=false,Window=false;
    double EntryDistance=0.,Elapsed=0.,Yaw=0.,Orbit=0.,Pitch=-15.,Arm=0.,Join=0.;
    bool Active() const {return Stop>=0;}
    bool Aboard() const {return Active() && Visit>=0;}
    int Vehicle() const {return VehicleId(Stop,Kind);}
    int Target() const {return Aboard()?Roads::Opposite(Stop):Stop;}
    bool Reached(const Car& C) const
    {
        if(!Active() || C.Service!=Vehicle()) return false;
        if(!Aboard()) return C.WaitingAt(Stop);
        if(Requested && C.AtCurb() && (C.ExtraStop || C.WaitingAt(Stop))) return true;
        return C.Trips>Visit && C.WaitingAt(Target());
    }
    bool Board(const Car& C)
    {
        if(Aboard() || !Reached(C)) return false;
        Visit=C.Trips;
        EntryDistance=Until(C,Target());
        Express=false;
        Elapsed=0.;
        return true;
    }
    double Progress(const Car& C) const
    {
        return Aboard() && EntryDistance>0?std::clamp(1.-Until(C,Target())/EntryDistance,0.,1.):0.;
    }
};
}
