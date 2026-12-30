#include "../unreal/Source/LUCID/Traffic.h"
#include <cassert>
#include <cstdio>
using namespace Street;

static Car approach(Node Start,int Direction,int Model=Fleet::Saloon)
{
    Car C;
    C.From=Start;
    C.Dir=C.Out=Direction;
    C.Along=Exit+36.;
    C.Speed=495.;
    C.Cruise=1220.;
    C.Model=Model;
    C.Goal=Start.Next(Direction).Next(Direction);
    C.Locate(C.Along,C.Body);
    return C;
}

static VehicleFootprint obstacle(const Car& C,double S,double Offset=187.)
{
    Pose P=Flow::Axis(C);
    P.X+=P.FX*S-P.FY*Offset;
    P.Y+=P.FY*S+P.FX*Offset;
    return {P,248.,99.,2.};
}
static double dry(double,double) {return 0.;}

int main()
{
    int Open=0;
    for(int I=0;I<Roads::Count;I++) for(int D=0;D<4;D++)
    {
        const Node A=Roads::FromIndex(I);
        if(!Roads::TwoThroughLanes(A,D)) continue;
        Open++;
        assert(Roads::Class(A,D)!=CityPlan::Road::Local && Roads::Link(A,D));
        assert(!Roads::TurnLane(A,D));
        for(int S=1400;S<=6600;S+=200)
        {
            auto P=Roads::Lane(A,D,S,true);
            assert(!Southbank::OpenWater(P.X,P.Y));
        }
    }
    assert(!Roads::TwoThroughLanes({0,0},0));
    assert(!Roads::TwoThroughLanes({-11,2},0));
    assert(!Roads::TwoThroughLanes({5,3},0));
    for(int I=0;I<Roads::StopCount;I++)
    {
        auto A=Roads::StopNode(I);
        assert(!Roads::TwoThroughLanes(A,0));
        assert(!Roads::TwoThroughLanes(A.Next(0),2));
    }
    std::printf("%d two-lane directions. Berths, bridges, pockets and parking excluded.\n",Open);

    for(int D=0;D<4;D++)
    {
        Flow F;
        auto& C=F.Cars[Count-1];
        C=approach(D%2?Node{8,6}:Node{6,8},D);
        auto Block=obstacle(C,4000.);
        bool Right=false,Left=false,Side=false;
        const auto Origin=Flow::Axis(C);
        for(int Frame=0;Frame<780 && C.Along<Entry-330.;++Frame)
        {
            Block.Stopped=(Frame+1)/30.;
            F.StepPeople(1./30.,nullptr,0,dry,&Block,1);
            assert(!Block.Touches(C.Body,C.Half()+22.,C.Width()+28.));
            if(Block.Stopped<1.35) assert(!C.Lanes.Bypass);
            if(C.Indicator==1) Right=true;
            if(C.Indicator==-1) {assert(Right);Left=true;}
            if(std::abs(C.Along-4000.)<70.)
            {
                assert(std::abs(Origin.Side(C.X(),C.Y())-Roads::OuterOffset)<1.);
                Side=true;
            }
        }
        assert(Right && Left && Side && C.Along>=Entry-330.);
        assert(std::abs(Origin.Side(C.X(),C.Y())-187.)<.01);
    }

    // Stay behind a second vehicle, a person or a single-lane obstruction.
    for(int Case=0;Case<4;Case++)
    {
        Flow F;
        auto& C=F.Cars[Count-1];
        C=approach(Case==2?Node{6,7}:Node{6,8},0);
        VehicleFootprint Blocks[]={obstacle(C,4000.),obstacle(C,4000.,518.)};
        Person P{Blocks[1].Body.X,Blocks[1].Body.Y};
        if(Case==3) Blocks[0].Stopped=0.;
        for(int Frame=0;Frame<152;Frame++)
        {
            F.StepPeople(1./30.,&P,Case==0?1:0,dry,Blocks,Case==1?2:1);
            assert(!C.Lanes.Bypass && !Blocks[0].Touches(C.Body,C.Half(),C.Width()));
        }
        assert(C.Speed<1. && C.Along<3500.);
        if(Case<2)
        {
            for(int Frame=0;Frame<750 && C.Along<6040.;++Frame)
                F.StepPeople(1./30.,nullptr,0,dry,Blocks,1);
            assert(C.Along>=6040. && C.Lanes.Bypass);
        }
    }

    // A quiet driver keeps right across a straight connector, then moves
    // back in before a turn pocket. The heading at each join is continuous.
    Flow F;
    F.Head.fill(-1);
    Car Driver=approach({5,8},0);
    Driver.Cruise=960.;
    F.PickLane(Driver);
    assert(Driver.Lanes.EndsOutside());
    Pose AtEnd,AtStart;
    Driver.Locate(8000.+Exit,AtEnd);
    Driver.From=Driver.From.Next(0);
    Driver.Lanes=LanePath{true};
    F.PickLane(Driver);
    Driver.Locate(Exit,AtStart);
    assert(AtEnd.X==AtStart.X && AtEnd.Y==AtStart.Y && AtEnd.FX==AtStart.FX && AtEnd.FY==AtStart.FY);
    assert(Driver.Lanes.Signal(3000.)==-1 && Driver.Lateral(6100.)==187.);
    // An occupied adjacent lane bars a discretionary lane change.
    Driver=approach({5,8},0);
    Driver.Cruise=960.;
    F.Head[Driver.LinkId()]=0;F.Next[0]=-1;
    F.Cars[0]=Driver; F.Cars[0].Lanes.Outer=true;
    F.PickLane(Driver);
    assert(!Driver.Lanes.Changing());
    std::puts("Lane selection, indicators, protected passes in four directions and fallback queues passed.");
}
