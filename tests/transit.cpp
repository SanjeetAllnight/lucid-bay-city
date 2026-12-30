#include "../unreal/Source/LUCID/Transit.h"
#include <cassert>
#include <cstdio>
using namespace Street;
int main()
{
    Flow Live;
    Live.Schedule(FCityClock{});
    std::array<Street::Ride,Roads::StopCount> Riders;
    std::array<int,Roads::StopCount> Visits{};
    for(int I=0; I<Roads::StopCount; ++I)
    {
        const auto& C=Live.Cars[I];
        int Line=I%Roads::HubCount;
        int Kind=I/Roads::HubCount;
        for(int Station:{Line,Roads::Opposite(Line)})
        {
            auto H=Roads::StopNode(Station);
            assert(Roads::StationAt(H)==Station);
            assert(Roads::Opposite(Roads::Opposite(Station))==Station);
            auto P=Roads::StopAccess(Station,Kind);
            assert(!Southbank::OpenWater(P.X,P.Y));
            assert(Kind==0 || !C.WaitingAt(Roads::Opposite(Line)));
        }
        auto& R=Riders[I];
        R.Stop=Line;
        R.Kind=Kind;
        assert(R.Board(C) && !R.Board(C));
        assert(!R.Reached(C) && !R.Reached(Live.Cars[(I+1)%Roads::StopCount]));
        assert(R.Progress(C)==0.);
    }
    for(int Frame=0; Frame<30*700; ++Frame)
    {
        if(Frame==900) Live.Rain=.96;
        if(Frame==3600) Live.Rain=0;
        Live.StepPeople(1./30,nullptr,0,[](double,double){return -1.;});
        for(int I=0; I<Roads::StopCount; ++I)
        {
            auto& R=Riders[I];
            const auto& C=Live.Cars[I];
            if(!R.Reached(C)) continue;
            assert(C.Terminal()==R.Target() && C.Trips==R.Visit+1);
            assert(R.Progress(C)>.999);
            auto P=Roads::Platform(C.Terminal(),R.Kind?2327:2785,R.Kind?-553:518);
            assert(std::abs(P.X-C.X())<1 && std::abs(P.Y-C.Y())<1);
            assert(Roads::Facing(C.Terminal())*(R.Kind?-1:1)*C.Body.FX>.999);
            ++Visits[I];
            R.Stop=C.Terminal();
            R.Visit=-1;
            assert(R.Board(C));
        }
    }
    for(int Count:Visits) assert(Count>=2);
    std::puts("Both directions and visit identity passed on all five bus and five taxi circuits.");
}
