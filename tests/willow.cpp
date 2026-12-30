#include "../unreal/Source/LUCID/WillowFive.h"
#include <cassert>
#include <cstdio>
using namespace Willow;
int main()
{
    static_assert(UnderLights(17.) && UnderLights(21.999) && !UnderLights(22.) && !UnderLights(16.99));
    for(bool Evening:{false,true}) for(double Step:{1./24,1./30,1./60,1./144})
    {
        Round R;
        R.Begin(Evening);
        for(int K=0;K<Count;K++)
        {
            assert(R.Index==K && R.Ready());
            const auto Point=R.Target(R.Time+Windup+1.05*CentrePower+Spots[K].D/1824.);
            R.Adjust(Point.U,Point.H-86.);
            R.Charge();
            R.Advance(CentrePower*1.05);
            R.Strike(1.);
            int Sounds=0;
            for(int J=0;J<500 && !R.Ready() && R.Phase!=Stage::End;J++)
            {
                Sounds|=R.Advance(Step);
                assert(R.Shot.P.H>=Radius);
                assert(R.Shot.P.D>=Radius-148.);
            }
            assert(Sounds&Boot);
            assert(Sounds&Ribbon);
            assert(R.Record[K]==3);
        }
        assert(R.Phase==Stage::End && R.Goals==Count && R.Bullseyes==Count && R.Score==15);
        R.Advance(12.);
        assert(R.Score==15);
        R.Begin(false);
        assert(R.Score==0 && R.Ready());
    }
    auto Fire=[](Mark Aim,double Power)
    {
        Ball B;
        B.Launch(Spots[0],Aim,Power,0.);
        for(int I=0;I<540;++I) B.Step(1./360.,Corners[0]);
        return B;
    };
    assert(Fire({0.,86.},CentrePower).Points()==1);
    assert(Fire({141.,86.},CentrePower).PostHit);
    assert(Fire({0.,182.},CentrePower).PostHit);
    assert(!Fire({199.,86.},CentrePower).Goal);
    assert(!Fire({0.,210.},CentrePower).Goal);
    assert(Fire({-75.,67.},CentrePower).Points()==3);
    Ball Dry,Wet;
    Dry.P=Wet.P={0.,599.,115.};
    Wet.Wet=1.;
    for(int I=0;I<191;++I){Dry.Step(1./360.,{});Wet.Step(1./360.,{});}
    assert(Dry.P.H>Wet.P.H);
    std::puts("Five shots at four update rates, moving rings, misses, posts, bar, net and wet bounce passed.");
}
