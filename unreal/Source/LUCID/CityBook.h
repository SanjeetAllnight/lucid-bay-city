#pragma once

#include "SignalLost.h"
#include <algorithm>
#include <array>
#include <cmath>

// Persistent facts only. A live bus, moving car or half-finished jump can
// never be resurrected inside the next session's independently running traffic.
namespace CityBook
{
enum Page { Prints, Parcels, Lines, Goals, Tracks, Dispatch, Edition, Count };
constexpr int All=(1<<Count)-1;
constexpr int ColourCount=6;
constexpr int Vehicles=9;
constexpr int Areas=5;

struct Options
{
    enum Key { Graphics, Screen, Limit, Sync, Volume, Look, Invert, Steady, Number };
    // 0 means native borderless for Screen. Window sizes are in ascending order.
    std::array<int,Number> Values{0,0,2,0,8,10,0,0};
    static constexpr int Maximum[]={2,3,4,1,10,20,1,1};
    static constexpr int Caps[]={30,45,60,90,0};
    static constexpr int Widths[]={0,1280,1600,1920};
    static constexpr int Low(int K) { return K==Look?2:0; }
    bool Valid() const
    {
        for(int K=0;K<Number;++K)
            if(Values[K]<Low(K) || Values[K]>Maximum[K]) return false;
        return true;
    }
    int& operator[](Key K) {return Values[K];}
    int operator[](Key K) const {return Values[K];}
    void Shift(int K,int Step)
    {
        if(K<0 || K>=Number) return;
        int& V=Values[K];
        if(K==Volume || K==Look) V=std::clamp(V+Step,Low(K),Maximum[K]);
        else V=(V+Step+Maximum[K]+1)%(Maximum[K]+1);
    }
};

// Re-run the same mission rules on load. A partial or inconsistent record
// cannot invent a missing fuse, skip a relay, or unlock a dispatch decision.
struct FieldNotes
{
    enum Index { Gauges, Fuse, Relay, Circuits, Anomaly, Priority, Start, Size=Start+3*SignalLost::GaugeCount };
    std::array<int,Size> Values{};
    static FieldNotes From(const SignalLost::Mission& M)
    {
        FieldNotes Out;
        auto& A=Out.Values;
        A[Gauges]=M.GaugeMask;
        A[Fuse]=int(M.GetFuseState());
        A[Relay]=int(M.Relay);
        A[Circuits]=M.CircuitMask;
        A[Anomaly]=int(M.AnomalyInspected);
        A[Priority]=int(M.Decision);
        for(int K=0;K<SignalLost::GaugeCount;K++)
        {
            auto R=M.Readings[K];
            A[Start+K*3]=int(std::lround(R.VisitTimeSec*1000.));
            A[Start+K*3+1]=int(std::lround(R.RaisedMm*1000.));
            A[Start+K*3+2]=int(std::lround(R.LevelMm*1000.));
        }
        return Out;
    }
    bool Restore(SignalLost::Mission& Result) const
    {
        using namespace SignalLost;
        const auto& A=Values;
        Mission M;
        for(int K=0;K<GaugeCount;K++)
        {
            int I=Start+K*3;
            for(int N=0;N<3;N++)
                if(A[I+N]<0 || A[I+N]>(N?1000000:900000)) return false;
            if(A[Gauges]&(1<<K))
                M.RecordGauge(K,A[I]/1000.f,A[I+1]/1000.f,A[I+2]/1000.f);
        }
        if(A[Fuse]) M.CollectFuse();
        if(A[Relay]) M.InstallFuse();
        for(int K=0;K<CircuitCount;K++) if(A[Circuits]&(1<<K)) M.ToggleCircuit(K);
        if(A[Relay]==int(RelayState::Online)) M.ConfirmCircuit();
        if(A[Anomaly]) M.InspectAnomaly();
        if(A[Priority]==1 || A[Priority]==2) M.ConfirmDispatch(DispatchPriority(A[Priority]));
        if(From(M).Values!=Values) return false;
        if(M.GaugeMask) while(M.HasRadio()) M.PopRadio();
        Result=M;
        return true;
    }
};

struct Log
{
    enum Index { Stamps, Rides, Model, Paint, Visited, Played, X, Y, Facing, Minute, Weather, FirstPerson,
                 Lap, Size=Lap+Areas };
    std::array<int,Size> Values{};
    Log()
    {
        Values[Minute]=1050;
        Values[Model]=3;
        Values[X]=-6100; Values[Y]=1100;
    }
    int& operator[](Index K) {return Values[K];}
    int operator[](Index K) const {return Values[K];}
    bool Stamped(Page K) const {return (Values[Stamps]&(1<<K))!=0;}
    bool Complete() const {return Values[Stamps]==All;}
    void Award(Page K) {Values[Stamps]|=1<<K;}
    int Paints() const {return ColourCount+int(Complete());}
    int Best(int Area) const {return Area>=0 && Area<Areas?Values[Lap+Area]:0;}
    void Record(int Area,int Milliseconds)
    {
        if(Area<0 || Area>=Areas || Milliseconds<1 || Milliseconds>86400000) return;
        auto& Time=Values[Lap+Area];
        if(!Time || Milliseconds<Time) Time=Milliseconds;
        Award(Tracks);
    }
    bool Valid() const
    {
        const auto& A=Values;
        for(int I=0;I<Size;I++) if(I!=X && I!=Y && A[I]<0) return false;
        if(A[Stamps]>All || A[Rides]>=1024 || A[Model]>=Vehicles || A[Paint]>=Paints() ||
           A[Visited]>31 || A[Played]>1 || A[X]<-100000 || A[X]>100000 ||
           A[Y]<-100000 || A[Y]>100000 || A[Facing]>=360 || A[Minute]>=1440 ||
           A[Weather]>3 || A[FirstPerson]>1) return false;
        for(int K=0;K<Areas;K++) if(Best(K)>86400000) return false;
        return true;
    }
};
}
