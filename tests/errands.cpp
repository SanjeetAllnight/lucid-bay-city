#include "../unreal/Source/LUCID/Errands.h"
#include <cassert>
int main()
{
    Local::Log L;
    assert(!L.Take(-1) && !L.Give(-1));
    for(int I=0;I<Local::Count;++I)
    {
        auto D=Local::Doors[I];
        assert(!D.Open(D.Opens-.01) && D.Open(D.Opens) && !D.Open(D.Closes));
        assert(L.Take(I) && L.Target()==Local::Other(I) && L.Known(I));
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
