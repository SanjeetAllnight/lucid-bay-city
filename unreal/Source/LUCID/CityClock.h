#pragma once
#include <algorithm>
#include <cmath>

// Solar and business schedules are functions of local time. Simulation time
// (traffic safety, player movement, storm recordings) never uses this rate.
struct FCityClock
{
    double Hour=17.5;
    int Rate=1;
    bool Paused=false;
    void Advance(double Dt)
    {
        if(!Paused) Hour=std::fmod(Hour+Dt*Rate/150.,24.);
    }
    static double Ramp(double X)
    {
        X=std::clamp(X,0.,1.);
        return X*X*(3.-2.*X);
    }
    double Window(double Start,double End,double Fade=.65) const
    {
        double Mid=(Start+End)*.5;
        double Dist=std::abs(std::remainder(Hour-Mid,24.));
        return Ramp(.5+((End-Start)*.5-Dist)/Fade);
    }
    double Rush() const {return Window(7.,9.25,1.6)+Window(16.5,19.,1.8);}
    double Shift() const {return Window(5.5,6.5)+Window(13.5,14.5)+Window(21.5,22.5);}
    double Factory() const {return Window(5.85,22.1,.35);}
    double Deliveries() const {return Window(4.75,10.)+Window(13.,15.);}
    double Shops() const {return Window(8.5,21.5);}
    double Late() const {return Window(19.,25.5);}
    double Office() const {return Window(7.45,18.8,1.5);}
    double Homes() const {return Window(5.6,8.,1.4)+Window(17.,23.,2.);}
    double Day() const {return Window(6.,18.5,2.);}
    double Activity(int Zone) const
    {
        double Demand[]={.32+.49*Shops()+.44*Late()+.25*Rush(),
            .23+.54*Office()+.28*Rush(),.29+.38*Factory()+.34*Shift(),
            .33+.53*Day()+.3*Late(),.39+.36*Day()+.26*Rush()+.2*Homes()};
        return std::min(1.,Demand[Zone]);
    }
    double Clouds() const
    {
        return Ramp(.48+.30*std::sin(Hour*3.14159265/3.)+.36*std::cos((Hour-17.5)*3.14159265/2.));
    }
};
