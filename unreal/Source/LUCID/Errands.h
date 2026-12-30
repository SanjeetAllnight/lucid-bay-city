#pragma once
#include "StreetPattern.h"
#include "RoadNetwork.h"
#include <cstdint>

// Each consecutive pair is a two-way exchange. Use the renderer's actual
// plot, face, entry bay and sign, since numbers and business names repeat.
namespace Local
{
struct Address
{
    int I,J,Face,Brand,Look,Opens,Closes;
    constexpr int Bay() const {return StreetPattern::Bays(I,J,Face)/2;}
    constexpr auto Front() const {return StreetPattern::Side(I,J,Face);}
    constexpr int Number() const {return Front().Address;}
    constexpr int District() const {return Front().Area;}
    constexpr int Key() const
    {
        return (((I+CityPlan::Span)*CityPlan::Span*2+J+CityPlan::Span)*4+Face)*16+Bay();
    }
    bool Open(double Hour) const {return Hour>=Opens && Hour<Closes;}
};
constexpr Address Doors[]={
    {  0, 5,2, 3,4, 8,21}, // CHROMA
    {  0, 5,3, 4,3,10,24}, // Sparrow
    {  0, 5,0, 0,2, 5,19}, // Barley & Rye
    {  0, 5,1, 6,7, 6,23}, // Milk Glass
    {  7, 0,0,15,0, 6,20}, // No. 8
    {  8, 1,1,13,1, 7,19}, // Civic
    {  0, 8,1,23,5, 5,22}, // South Rail
    {  0,11,3,18,3, 6,22}, // Weld 09
    { -9, 1,1,25,6, 7,19}, // Pier Press
    {-10, 4,3,27,2, 5,20}, // Portside
    {  1,-10,2,34,7, 9,19}, // Linden
    {  0,-8,1,36,4, 6,21}, // Orchard
};
constexpr int Count=sizeof(Doors)/sizeof(*Doors), Pairs=Count/2;
constexpr bool Valid(int Id) {return Id>=0 && Id<Count;}
constexpr int Other(int Id) {return Id^1;}
constexpr bool InSync()
{
    if(Count%2 || Count>30) return false;
    for(int I=0;I<Count;++I)
    {
        auto A=Doors[I];
        if(A.Front().Shop(A.Bay())!=A.Brand || A.District()!=Doors[Other(I)].District()) return false;
        for(int J=0;J<I;++J) if(A.Key()==Doors[J].Key()) return false;
    }
    return true;
}
static_assert(InSync(),"Recheck local errands against generated signs before changing the street layout.");
struct Log
{
    int Parcel=-1;
    unsigned Met=0,Done=0,Platforms=0;
    int Target() const {return Valid(Parcel)?Other(Parcel):-1;}
    bool Delivered(int From) const {return Valid(From) && (Done&(1u<<From));}
    // An address is only useful when its other door is reachable. Prefer
    // a new job right now, then a repeat, then the earliest opening.
    int Pickup(double Hour,const bool (&Ready)[Count]) const
    {
        if(Valid(Parcel)) return -1;
        int Best=-1;
        double Soonest=25.;
        for(int I=0;I<Count;I++)
        {
            if(!Ready[I] || !Ready[Other(I)]) continue;
            const auto& D=Doors[I];
            const double Delay=D.Open(Hour)?0.:D.Opens-Hour+(Hour>=D.Closes?24.:0.);
            if(Delay<Soonest || (Delay==Soonest && Delivered(Best) && !Delivered(I)))
            {
                Best=I;
                Soonest=Delay;
            }
        }
        return Best;
    }
    bool Known(int Id) const {return Valid(Id) && (Met&(1u<<Id));}
    bool Visit(int Id)
    {
        if(!Valid(Id) || Known(Id)) return false;
        Met|=1u<<Id;
        return true;
    }
    bool Discover(int Stop)
    {
        if(Stop<0 || Stop>=Roads::StopCount || (Platforms&(1u<<Stop))) return false;
        Platforms|=1u<<Stop;
        return true;
    }
    bool Take(int From)
    {
        if(!Valid(From) || Valid(Parcel)) return false;
        Visit(From);
        Parcel=From;
        return true;
    }
    bool Give(int To)
    {
        if(!Valid(Parcel) || To!=Target()) return false;
        Done|=1u<<Parcel;
        Parcel=-1;
        return true;
    }
    static int Total(unsigned Mask)
    {
        int N=0;
        while(Mask) {++N;Mask&=Mask-1;}
        return N;
    }
};
}
