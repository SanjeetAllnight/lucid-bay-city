#pragma once
#include <algorithm>
#include <cmath>

// Weather only. Neither the recorded flood depth nor its replay clock
// belongs here. Seconds are real gameplay seconds, even with K paused.
struct FStreetWater
{
    double Damp=.83, Pool=.56, Fabric=.70, Paint=.77;
    static double Approach(double Current,double Target,double Fill,double Dry,double Dt)
    {
        const double Tau=Target>Current?Fill:Dry;
        const double Next=Target+(Current-Target)*std::exp(-Dt/Tau);
        return Next<.001 && Target<.001?0.:Next;
    }
    void Advance(double Dt,double Rain,double Day,bool Covered)
    {
        const double R=std::clamp(Rain,0.,1.);
        const double Heat=.63+.65*std::clamp(Day,0.,1.);
        // Porous asphalt darkens quickly, hollows fill later. Exposed
        // puddles drain first and damp pavement lingers after the rain.
        Damp=Approach(Damp,std::min(1.,R*1.85),2.4,17./Heat,Dt);
        Pool=Approach(Pool,R*R*Damp,8.5,7.8/Heat,Dt);
        Fabric=Approach(Fabric,Covered?0.:R,3.,19./Heat,Dt);
        Paint=Approach(Paint,R,2.1,11./Heat,Dt);
    }
    double Spray() const {return .28*Damp+.72*Pool;}
};
