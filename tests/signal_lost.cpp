#include "../unreal/Source/LUCID/SignalLost.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace SignalLost;

static std::vector<RadioId> DrainRadio(Mission& M)
{
    std::vector<RadioId> Out;
    while (M.HasRadio()) Out.push_back(M.PopRadio());
    return Out;
}

static void TestStandardPath(DispatchPriority Choice, RadioId ExpectedBranchLine)
{
    Mission M;
    // M01: Fresh start.
    assert(M.CurrentStage == Stage::EastMarket);
    assert(M.Relay == RelayState::Offline);
    assert(M.GaugeMask == 0);
    assert(M.GetFuseState() == FuseState::NotFound);
    assert(M.ObjectiveTargetIndex() == GaugeEast);
    assert(!M.CanOpenReport());
    auto R = DrainRadio(M);
    assert(R.size() == 1 && R[0] == RadioId::R01);

    // Cannot collect fuse before East gauge.
    assert(M.CollectFuse() == EventResult::NeedEastGauge);
    assert(M.GetFuseState() == FuseState::NotFound);

    // M02: East gauge -> mask=1, R02 queued.
    assert(M.RecordGauge(GaugeEast, 720.f, 83.26f, 30.03f) == EventResult::Ok);
    assert(M.GaugeMask == 1);
    assert(M.CurrentStage == Stage::EastMarket);
    assert(M.RecordGauge(GaugeEast, 750.f, 90.f, 35.f) == EventResult::AlreadyDone);
    assert(M.Readings[GaugeEast].VisitTimeSec == 720.f);
    R = DrainRadio(M);
    assert(R.size() == 1 && R[0] == RadioId::R02);

    // M06/M07: Fuse pickup once -> WestStation, R03 queued.
    assert(M.CollectFuse() == EventResult::Ok);
    assert(M.GetFuseState() == FuseState::Held);
    assert(M.CurrentStage == Stage::WestStation);
    assert(M.ObjectiveTargetIndex() == GaugeWest);
    assert(M.CollectFuse() == EventResult::AlreadyDone);
    R = DrainRadio(M);
    assert(R.size() == 1 && R[0] == RadioId::R03);

    // Cannot toggle/confirm before fuse installation.
    assert(M.ToggleCircuit(0) == EventResult::NeedFuse);
    assert(M.ConfirmCircuit() == EventResult::NeedFuse);

    // M09: Install fuse once -> FuseInstalled, R05 queued.
    assert(M.InstallFuse() == EventResult::Ok);
    assert(M.GetFuseState() == FuseState::Installed);
    assert(M.Relay == RelayState::FuseInstalled);
    assert(M.InstallFuse() == EventResult::FuseAlreadyInstalled);
    R = DrainRadio(M);
    assert(R.size() == 1 && R[0] == RadioId::R05);

    // Partial circuit toggles persist.
    assert(M.ToggleCircuit(0) == EventResult::Ok);
    assert(M.ToggleCircuit(2) == EventResult::Ok);
    assert(M.CircuitMask == 0b0101);
    assert(M.ConfirmCircuit() == EventResult::WrongCircuits);
    assert(M.Relay == RelayState::FuseInstalled);
    assert(M.CircuitMask == 0b0101);

    // Solve circuit (A=ON, B=OFF, C=ON, D=ON).
    assert(M.ToggleCircuit(3) == EventResult::Ok);
    assert(M.CircuitMask == CorrectCircuitMask);
    assert(M.ConfirmCircuit() == EventResult::Ok);
    assert(M.Relay == RelayState::Online);
    assert(M.CurrentStage == Stage::WestStation);
    R = DrainRadio(M);
    assert(R.size() == 1 && R[0] == RadioId::R06);

    // M11: Repeated verify / install / toggle after online are no-ops.
    assert(M.ConfirmCircuit() == EventResult::RelayAlreadyOnline);
    assert(M.InstallFuse() == EventResult::RelayAlreadyOnline);
    assert(M.ToggleCircuit(1) == EventResult::RelayAlreadyOnline);
    assert(!M.HasRadio());

    // Cannot inspect anomaly before West gauge is logged.
    assert(M.InspectAnomaly() == EventResult::NeedWestGauge);

    // West gauge -> mask=3, stage=HarborExchange, R07 queued.
    assert(M.RecordGauge(GaugeWest, 780.f, 12.25f, 29.54f) == EventResult::Ok);
    assert(M.GaugeMask == 3);
    assert(M.CurrentStage == Stage::HarborExchange);
    assert(M.ObjectiveTargetIndex() == GaugeHarbor);
    R = DrainRadio(M);
    assert(R.size() == 1 && R[0] == RadioId::R07);

    // M15: Cannot confirm dispatch yet.
    assert(M.ConfirmDispatch(Choice) == EventResult::NeedAnomaly);

    // Harbor gauge -> mask=7.
    assert(M.RecordGauge(GaugeHarbor, 840.f, 93.06f, 29.33f) == EventResult::Ok);
    assert(M.GaugeMask == AllGaugesMask);
    assert(M.CurrentStage == Stage::HarborExchange);
    assert(M.ConfirmDispatch(Choice) == EventResult::NeedAnomaly);
    assert(!M.HasRadio());

    // M14: Inspect anomaly -> DispatchDecision, R08 + R09 queued.
    assert(M.InspectAnomaly() == EventResult::Ok);
    assert(M.AnomalyInspected);
    assert(M.CurrentStage == Stage::DispatchDecision);
    assert(M.CanOpenReport());
    assert(M.InspectAnomaly() == EventResult::AlreadyDone);
    R = DrainRadio(M);
    assert(R.size() == 2 && R[0] == RadioId::R08 && R[1] == RadioId::R09);

    // M17 / M18: Confirm dispatch -> Complete, R10A/B + R11 queued.
    assert(M.ConfirmDispatch(DispatchPriority::None) == EventResult::InvalidArg);
    assert(M.ConfirmDispatch(Choice) == EventResult::Ok);
    assert(M.CurrentStage == Stage::Complete);
    assert(M.Decision == Choice);
    assert(M.EndingShown);
    assert(M.ObjectiveTargetIndex() == -1);
    R = DrainRadio(M);
    assert(R.size() == 2 && R[0] == ExpectedBranchLine && R[1] == RadioId::R11);

    // M20: Repeated confirm cannot change decision or re-trigger ending.
    const auto Other = Choice == DispatchPriority::DistrictPatrol
        ? DispatchPriority::StationPatrol
        : DispatchPriority::DistrictPatrol;
    assert(M.ConfirmDispatch(Other) == EventResult::AlreadyDone);
    assert(M.Decision == Choice);
    assert(!M.HasRadio());
}

static void TestAllSixteenCircuitMasks()
{
    int Accepted = 0;
    for (uint8_t Mask = 0; Mask < 16; ++Mask)
    {
        Mission M;
        assert(M.RecordGauge(GaugeEast, 0.f, 0.f, 0.f) == EventResult::Ok);
        assert(M.CollectFuse() == EventResult::Ok);
        assert(M.InstallFuse() == EventResult::Ok);
        for (int Bit = 0; Bit < CircuitCount; ++Bit)
            if (Mask & (1u << Bit))
                assert(M.ToggleCircuit(Bit) == EventResult::Ok);
        assert(M.CircuitMask == Mask);

        const EventResult Res = M.ConfirmCircuit();
        if (Mask == 0b1101)
        {
            assert(Res == EventResult::Ok);
            assert(M.Relay == RelayState::Online);
            ++Accepted;
        }
        else
        {
            assert(Res == EventResult::WrongCircuits);
            assert(M.Relay == RelayState::FuseInstalled);
        }
    }
    assert(Accepted == 1);
}

static void TestPrerequisitesAndOutOfOrder()
{
    Mission M;
    DrainRadio(M);

    // M08: West relay before fuse queues R04 once only.
    assert(M.InstallFuse() == EventResult::NeedFuse);
    assert(M.InstallFuse() == EventResult::NeedFuse);
    auto R = DrainRadio(M);
    assert(R.size() == 1 && R[0] == RadioId::R04);

    // M13: Harbor terminal before relay online fails cleanly.
    assert(M.InspectAnomaly() == EventResult::NeedRelayOnline);

    // M03: Log Harbor and West gauges early (reverse order before East).
    assert(M.RecordGauge(GaugeHarbor, 600.f, 80.f, 25.f) == EventResult::Ok);
    assert(M.RecordGauge(GaugeWest, 650.f, 11.f, 28.f) == EventResult::Ok);
    assert(M.GaugeMask == (GaugeHarborBit | GaugeWestBit));
    assert(M.CurrentStage == Stage::EastMarket);
    assert(!M.HasRadio());

    // Now finish East + fuse + relay; West gauge is already logged so R06 + R07
    // both fire and stage skips directly to HarborExchange without re-logging.
    assert(M.RecordGauge(GaugeEast, 700.f, 83.f, 30.f) == EventResult::Ok);
    assert(M.CollectFuse() == EventResult::Ok);
    assert(M.InstallFuse() == EventResult::Ok);
    for (int Bit : {0, 2, 3}) assert(M.ToggleCircuit(Bit) == EventResult::Ok);
    DrainRadio(M);

    assert(M.ConfirmCircuit() == EventResult::Ok);
    assert(M.CurrentStage == Stage::HarborExchange);
    R = DrainRadio(M);
    assert(R.size() == 2 && R[0] == RadioId::R06 && R[1] == RadioId::R07);

    // Harbor gauge was already logged, so inspecting anomaly goes straight to
    // DispatchDecision and queues R08 + R09.
    assert(M.InspectAnomaly() == EventResult::Ok);
    assert(M.CurrentStage == Stage::DispatchDecision);
    R = DrainRadio(M);
    assert(R.size() == 2 && R[0] == RadioId::R08 && R[1] == RadioId::R09);

    // Invalid indices rejected safely.
    assert(M.RecordGauge(-1, 0.f, 0.f, 0.f) == EventResult::InvalidArg);
    assert(M.RecordGauge(3, 0.f, 0.f, 0.f) == EventResult::InvalidArg);
    assert(M.ToggleCircuit(-1) == EventResult::InvalidArg);
    assert(M.ToggleCircuit(4) == EventResult::InvalidArg);

    // Missing gauge gate on dispatch.
    Mission M2;
    assert(M2.RecordGauge(GaugeEast, 0.f, 0.f, 0.f) == EventResult::Ok);
    assert(M2.CollectFuse() == EventResult::Ok);
    assert(M2.InstallFuse() == EventResult::Ok);
    for (int Bit : {0, 2, 3}) assert(M2.ToggleCircuit(Bit) == EventResult::Ok);
    assert(M2.ConfirmCircuit() == EventResult::Ok);
    assert(M2.RecordGauge(GaugeWest, 0.f, 0.f, 0.f) == EventResult::Ok);
    assert(M2.InspectAnomaly() == EventResult::Ok);
    assert(M2.CurrentStage == Stage::HarborExchange);
    assert(M2.ConfirmDispatch(DispatchPriority::DistrictPatrol) == EventResult::NeedAllGauges);

    // M22/M23: Reset restores initial state cleanly with R01 once.
    M.Reset();
    assert(M.CurrentStage == Stage::EastMarket);
    assert(M.Relay == RelayState::Offline);
    assert(M.GaugeMask == 0);
    assert(M.CircuitMask == 0);
    assert(M.GetFuseState() == FuseState::NotFound);
    assert(!M.AnomalyInspected);
    assert(M.Decision == DispatchPriority::None);
    assert(!M.EndingShown);
    assert(M.LoggedGaugeCount() == 0);
    for (int i = 0; i < GaugeCount; ++i) assert(!M.Readings[i].Logged);
    R = DrainRadio(M);
    assert(R.size() == 1 && R[0] == RadioId::R01);
    assert(M.WasRadioQueued(RadioId::R01));
    assert(!M.WasRadioQueued(RadioId::R02));
}

static void TestRadioTextAndMetadata()
{
    for (int i = 1; i <= static_cast<int>(RadioId::R11); ++i)
    {
        const RadioLine& Line = GetRadioLine(static_cast<RadioId>(i));
        assert(Line.Id == static_cast<RadioId>(i));
        assert(Line.Speaker[0] != '\0');
        assert(Line.Text[0] != '\0');
    }
    assert(GetRadioLine(RadioId::None).Text[0] == '\0');
}

int main()
{
    TestStandardPath(DispatchPriority::DistrictPatrol, RadioId::R10A);
    TestStandardPath(DispatchPriority::StationPatrol, RadioId::R10B);
    TestAllSixteenCircuitMasks();
    TestPrerequisitesAndOutOfOrder();
    TestRadioTextAndMetadata();
    std::printf("signal-lost: standard paths (2), all 16 circuit masks, out-of-order, prerequisites, reset PASS\n");
}
