#include "../unreal/Source/LUCID/StreetWater.h"
#include <cassert>

int main()
{
    FStreetWater W;
    W.Advance(300.,0.,1.,false);
    assert(W.Damp==0 && W.Pool==0 && W.Spray()==0);
    W.Advance(2.,1.,1.,false);
    assert(W.Damp>.5 && W.Pool<.15);
    W.Advance(60.,1.,1.,false);
    assert(W.Damp>.99 && W.Pool>.99 && W.Fabric>.9);
    auto Night=W, Sheltered=W;
    Sheltered.Advance(30.,1.,1.,true);
    assert(Sheltered.Fabric<.2 && Sheltered.Pool>.99);
    Night.Advance(10.,0.,0.,false);
    W.Advance(10.,0.,1.,false);
    assert(W.Damp>W.Pool && W.Pool>0 && Night.Damp>W.Damp);
    assert(W.Spray()>0 && W.Spray()<Night.Spray());
    W.Advance(300.,0.,1.,false);
    W.Advance(30.,.24,1.,false);
    assert(W.Damp>.4 && W.Pool<.05);
}
