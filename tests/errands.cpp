#include "../unreal/Source/LUCID/Errands.h"
#include <cassert>
int main()
{
    Local::Log L;
    bool Ready[Local::Count]{};
    assert(L.Pickup(0.,Ready)==-1);
    Ready[0]=true;
    assert(L.Pickup(12.,Ready)==-1);
    for(bool& B:Ready) B=true;
    assert(L.Pickup(1.5,Ready)==2 && L.Pickup(23.9,Ready)==1);
    Local::Log Past;
    Past.Done=1u<<2;
    assert(Past.Pickup(1.5,Ready)==6);
    for(int Minute=0;Minute<1440;Minute++)
    {
        const double Hour=Minute/60.;
        const int Id=Past.Pickup(Hour,Ready);
        assert(Local::Valid(Id));
        if(Hour<5.) assert(Local::Doors[Id].Opens==5);
        else assert(Local::Doors[Id].Open(Hour) && !Past.Delivered(Id));
    }
    assert(!L.Take(-1) && !L.Give(-1));
    for(int I=0;I<Local::Count;++I)
    {
        auto D=Local::Doors[I];
        assert(!D.Open(D.Opens-.01) && D.Open(D.Opens) && !D.Open(D.Closes));
        assert(L.Take(I) && L.Target()==Local::Other(I) && L.Known(I));
        assert(L.Pickup(12.,Ready)==-1);
        assert(!L.Take(L.Target()) && !L.Give(I) && !L.Delivered(I));
        assert(L.Give(Local::Other(I)) && L.Delivered(I));
        if(I%2==0) assert(!L.Known(Local::Other(I))); // An unattended night drop.
        assert(!L.Give(Local::Other(I)) && L.Target()==-1);
    }
    assert(L.Total(L.Done)==Local::Count && L.Total(L.Met)==Local::Count);
    for(int K=0;K<Roads::StopCount;K++) assert(L.Discover(K) && !L.Discover(K));
    assert(!L.Discover(-1) && !L.Discover(Roads::StopCount));
    assert(L.Total(L.Platforms)==Roads::StopCount);
}
