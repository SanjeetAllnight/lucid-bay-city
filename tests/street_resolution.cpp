#include "../unreal/Source/LUCID/StreetResolution.h"
#include <cassert>

int main()
{
    FStreetResolution r;
    using Quality=FStreetResolution::Quality;
    auto run=[&](int frames,double ms,double gpu,bool adaptive=true) {
        while(frames-->0) r.Sample(ms,gpu,adaptive);
    };
    r.Reset(1920,1080,112.5f);
    assert(r.Scale==75 && r.Floor==50);
    run(120,50,10); // CPU bound
    assert(r.Scale==75 && r.Mode==Quality::Balanced);
    run(200,300,300); // suspended window
    assert(r.Scale==75);
    run(80,30,29);
    assert(r.Scale==75);
    run(200,50,49);
    assert(r.Mode==Quality::Reduced && r.Scale==50);
    run(300,12,10);
    assert(r.Mode==Quality::High && r.Scale==100);
    run(40,31,31);
    assert(r.Mode==Quality::Balanced && r.Scale==100);
    r.Reset(1920,1080,112.5f);
    run(300,1000./30.,0); // A frame cap with unavailable GPU timers
    assert(r.Scale==75 && r.Mode==Quality::Balanced);
    for(int f=0;f<300;++f) r.Sample(f%2?33.9:32.8,12,true);
    assert(r.Scale==100 && r.Mode==Quality::High);
    run(180,1000./30.,32.5); // Real GPU saturation at the same cadence
    assert(r.Scale<90 && r.Mode!=Quality::High);
    r.Reset(1920,1080,112.5f);
    for(int f=0;f<300;++f) r.Sample(f%2?46:20,12,true);
    assert(r.Scale==75 && r.Mode==Quality::Balanced); // stalls, not pacing
    run(300,1000./30.,23);
    assert(r.Scale==100 && r.Mode==Quality::Balanced);
    r.Reset(1280,720,90);
    assert(r.Scale==90);
    run(200,40,0,false); // no GPU timers, light preset
    assert(r.Mode==Quality::Balanced && r.Scale==70);
    r.Reset(3840,2160,112.5f);
    assert(r.Scale==37.5f && r.Floor==33);
}
