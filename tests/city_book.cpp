#include "../unreal/Source/LUCID/CityBook.h"
#include <cassert>
#include <cstdio>

using namespace CityBook;

int main()
{
    Options O;
    for(int K=0;K<Options::Number;K++)
    {
        for(int I=0;I<49;I++) { O.Shift(K,1);assert(O.Valid()); }
        for(int I=0;I<49;I++) { O.Shift(K,-1);assert(O.Valid()); }
        auto Corrupt=O;
        Corrupt.Values[K]=Options::Maximum[K]+1;
        assert(!Corrupt.Valid());
        Corrupt.Values[K]=Options::Low(K)-1;
        assert(!Corrupt.Valid());
    }
    Log B;
    assert(B.Valid() && B.Paints()==6);
    for(int K=0;K<Count;K++)
    {
        B.Award(Page(K));
        B.Award(Page(K));
        assert(B.Stamped(Page(K)));
        assert(B.Complete()==(K==Count-1));
    }
    assert(B.Complete() && B.Paints()==7);
    B[Log::Paint]=6;
    for(int I=0;I<Areas;I++)
    {
        B.Record(I,78000+I); B.Record(I,23000+I); B.Record(I,55000);
        assert(B.Best(I)==23000+I);
    }
    assert(B.Valid());
    B[Log::Stamps]=0;
    assert(!B.Valid());
    B[Log::Paint]=0;
    B[Log::X]=-99250;
    assert(B.Valid());
    B[Log::Minute]=1440;
    assert(!B.Valid());

    using namespace SignalLost;
    auto Roundtrip=[](const Mission& M)
    {
        auto Record=FieldNotes::From(M);
        Mission Back;
        assert(Record.Restore(Back));
        assert(M.CurrentStage==Back.CurrentStage && M.EndingShown==Back.EndingShown);
        assert(Record.Values==FieldNotes::From(Back).Values);
        for(int K=0;K<GaugeCount;K++) if(M.IsGaugeLogged(K))
        {
            assert(std::abs(M.Readings[K].VisitTimeSec-Back.Readings[K].VisitTimeSec)<.0006f);
            assert(std::abs(M.Readings[K].RaisedMm-Back.Readings[K].RaisedMm)<.0006f);
        }
    };
    for(int Bits=0;Bits<=AllGaugesMask;Bits++)
    {
        Mission M;
        for(int I=0;I<GaugeCount;I++)
            if(Bits&(1<<I)) M.RecordGauge(I,I==2?900.f:478.7817f,12.125f,457.8125f);
        Roundtrip(M);
        M.CollectFuse();Roundtrip(M);
        M.InstallFuse();Roundtrip(M);
        for(int Pattern=0;Pattern<16;Pattern++)
        {
            auto Switches=M;
            for(int K=0;K<4;K++) if(Pattern&(1<<K)) Switches.ToggleCircuit(K);
            Roundtrip(Switches);
            Switches.ConfirmCircuit();Roundtrip(Switches);
            Switches.InspectAnomaly();Roundtrip(Switches);
            for(auto P:{DispatchPriority::DistrictPatrol,DispatchPriority::StationPatrol})
            {
                auto End=Switches;
                End.ConfirmDispatch(P);
                Roundtrip(End);
            }
        }
    }
    FieldNotes Damaged;
    Mission M;
    Damaged.Values[FieldNotes::Priority]=2;
    assert(!Damaged.Restore(M) && !M.EndingShown);
    Damaged={};
    Damaged.Values[FieldNotes::Relay]=int(RelayState::Online);
    assert(!Damaged.Restore(M) && M.Relay==RelayState::Offline);
    Damaged={};
    Damaged.Values[FieldNotes::Gauges]=GaugeEastBit;
    Damaged.Values[FieldNotes::Start]=910000;
    assert(!Damaged.Restore(M) && !M.GaugeMask);
    std::puts("City book, preferences, seven stamps, five records, out-of-order field notes and damaged records passed.");
}
