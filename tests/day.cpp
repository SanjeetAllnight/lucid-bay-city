#include "../unreal/Source/LUCID/Traffic.h"
#include <cassert>
#include <cstdio>
int main()
{
    FCityClock clock;
    clock.Hour=0;
    clock.Paused=true; clock.Advance(150); assert(clock.Hour==0);
    clock.Paused=false;
    Street::Flow flow;
    double last[Street::Count]={};
    int minTrips=10000;
    for(int h=0;h<24;h++)
    {
        for(int i=0;i<4500;i++)
        {
            if(i%30==0) { flow.Schedule(clock);flow.Rain=clock.Clouds(); }
            flow.StepPeople(1./30,nullptr,0,[](double x,double y){return x*x+y*y>31750.*31750.?-1.:x>0 && y<0?65.:4.;});
            clock.Advance(1./30);
        }
        int stopped=0,idle=0,trips=0;
        for(int i=0;i<Street::Count;i++)
        {
            auto& c=flow.Cars[i];
            assert(Roads::Allowed(c.From.Next(c.Dir),c.Dir,c.Out));
            if(c.Speed<1) stopped++;
            if(c.Travel-last[i]<100) idle++;
            last[i]=c.Travel;
            trips+=c.Trips;
            if(h==23) minTrips=std::min(minTrips,c.Trips);
        }
        printf("%02d:00 queued=%d stalled=%d trips=%d\n",h+1,stopped,idle,trips);
    }
    assert(std::abs(std::remainder(clock.Hour,24.))<.00001);
    printf("Minimum completed trips per vehicle %d\n",minTrips);
    assert(minTrips>0);
}
