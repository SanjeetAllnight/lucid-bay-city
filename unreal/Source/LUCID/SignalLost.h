#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

// Pure C++17 mission state model for Phase 1 ("Signal Lost").
// Zero Unreal dependencies so the exact same logic runs in UE5 and standalone
// g++ tests (matching Traffic.h's convention).
namespace SignalLost
{
constexpr int GaugeCount = 3;
constexpr int GaugeEast = 0;
constexpr int GaugeWest = 1;
constexpr int GaugeHarbor = 2;

constexpr uint8_t GaugeEastBit = 1u << GaugeEast;
constexpr uint8_t GaugeWestBit = 1u << GaugeWest;
constexpr uint8_t GaugeHarborBit = 1u << GaugeHarbor;
constexpr uint8_t AllGaugesMask = GaugeEastBit | GaugeWestBit | GaugeHarborBit; // 7

constexpr int CircuitCount = 4;
// A=bit 0 (ON), B=bit 1 (OFF), C=bit 2 (ON), D=bit 3 (ON) -> 0b1101 = 13
constexpr uint8_t CorrectCircuitMask = (1u << 0) | (1u << 2) | (1u << 3);

constexpr int RadioQueueCapacity = 16;

constexpr const char* GaugeCodes[GaugeCount] = {"EM-01", "WS-02", "HE-03"};
constexpr const char* GaugeNames[GaugeCount] = {"East Market", "West Station", "Harbor Exchange"};

constexpr const char* AnomalyHeader = "NETWORK EVENT — 23:47";
constexpr const char* AnomalyOrigin = "NOT REGISTERED";
constexpr const char* AnomalyDestination = "HARBOR EXCHANGE";
constexpr const char* AnomalyPayload = "HOLD POSITION. DO NOT RESET THE CLOCK.";
constexpr const char* AnomalyStatus = "RECEIVED BEFORE RELAY RECOVERY";

enum class Stage : uint8_t
{
    Arrival,
    EastMarket,
    WestStation,
    HarborExchange,
    DispatchDecision,
    Complete
};

enum class RelayState : uint8_t
{
    Offline,
    FuseInstalled,
    Online
};

enum class FuseState : uint8_t
{
    NotFound,
    Held,
    Installed
};

enum class DispatchPriority : uint8_t
{
    None,
    DistrictPatrol,
    StationPatrol
};

enum class EventResult : uint8_t
{
    Ok,
    AlreadyDone,
    NeedEastGauge,
    NeedFuse,
    FuseAlreadyInstalled,
    RelayAlreadyOnline,
    WrongCircuits,
    NeedRelayOnline,
    NeedWestGauge,
    NeedAllGauges,
    NeedAnomaly,
    InvalidArg
};

enum class RadioId : uint8_t
{
    None = 0,
    R01,
    R02,
    R03,
    R04,
    R05,
    R06,
    R07,
    R08,
    R09,
    R10A,
    R10B,
    R11
};

struct RadioLine
{
    RadioId Id;
    const char* Speaker;
    const char* Text;
};

inline const RadioLine& GetRadioLine(RadioId Id)
{
    static constexpr std::array<RadioLine, 13> Lines = {{
        {RadioId::None, "", ""},
        {RadioId::R01, "Dispatch", "Field unit, you're on Canal Avenue. We've lost contact with the local monitors. Start at East Market."},
        {RadioId::R02, "Dispatch", "Reading received. The West Station relay is still dropping packets. There should be a spare fuse in the maintenance cabinet near you."},
        {RadioId::R03, "Dispatch", "That's the one. Take it to West Station and get the communications relay online."},
        {RadioId::R04, "Field", "The relay fuse is missing. I need the replacement from East Market."},
        {RadioId::R05, "Dispatch", "Power is back at the cabinet. Check the maintenance note before you reconnect the circuits."},
        {RadioId::R06, "Dispatch", "Relay is online. Wait. That message wasn't in the queue a minute ago."},
        {RadioId::R07, "Dispatch", "I'm forwarding the destination. Check Harbor Exchange and see if the local terminal recorded it too."},
        {RadioId::R08, "Dispatch", "That's not one of our registered senders. Save the log. Don't clear it."},
        {RadioId::R09, "Dispatch", "We've got one extra crew available. Review the readings and tell me where you'd send them first."},
        {RadioId::R10A, "Dispatch", "Understood. I'll request a patrol of the market and harbor streets, starting at the harbor."},
        {RadioId::R10B, "Dispatch", "Understood. I'll request an extra inspection of the station approach."},
        {RadioId::R11, "Dispatch", "Good work. Keep the log. We'll look at it when you get back."}
    }};
    const auto Index = static_cast<std::size_t>(Id);
    return Index < Lines.size() ? Lines[Index] : Lines[0];
}

inline const char* StageName(Stage S)
{
    switch (S)
    {
    case Stage::Arrival: return "Arrival";
    case Stage::EastMarket: return "East Market";
    case Stage::WestStation: return "West Station";
    case Stage::HarborExchange: return "Harbor Exchange";
    case Stage::DispatchDecision: return "Dispatch Decision";
    case Stage::Complete: return "Complete";
    }
    return "Unknown";
}

struct Reading
{
    bool Logged = false;
    float VisitTimeSec = 0.f;
    float RaisedMm = 0.f;
    float LevelMm = 0.f;
};

struct Mission
{
    Stage CurrentStage = Stage::Arrival;
    RelayState Relay = RelayState::Offline;
    // Single authoritative gauge bitmask (bit 0=East, bit 1=West, bit 2=Harbor).
    uint8_t GaugeMask = 0;
    uint8_t CircuitMask = 0;
    bool FuseInInventory = false;
    bool FuseEverCollected = false;
    bool AnomalyInspected = false;
    DispatchPriority Decision = DispatchPriority::None;
    bool EndingShown = false;

    std::array<Reading, GaugeCount> Readings{};

    uint32_t RadioSeenMask = 0;
    std::array<RadioId, RadioQueueCapacity> RadioQueue{};
    int RadioHead = 0;
    int RadioCount = 0;

    Mission() { Reset(); }

    void Reset()
    {
        CurrentStage = Stage::Arrival;
        Relay = RelayState::Offline;
        GaugeMask = 0;
        CircuitMask = 0;
        FuseInInventory = false;
        FuseEverCollected = false;
        AnomalyInspected = false;
        Decision = DispatchPriority::None;
        EndingShown = false;
        Readings = {};
        RadioSeenMask = 0;
        RadioQueue = {};
        RadioHead = 0;
        RadioCount = 0;

        RecomputeStage();
        QueueRadioOnce(RadioId::R01);
    }

    FuseState GetFuseState() const
    {
        if (!FuseEverCollected) return FuseState::NotFound;
        return FuseInInventory ? FuseState::Held : FuseState::Installed;
    }

    bool IsGaugeLogged(int Index) const
    {
        return Index >= 0 && Index < GaugeCount && (GaugeMask & (1u << Index)) != 0;
    }

    int LoggedGaugeCount() const
    {
        int Total = 0;
        for (int i = 0; i < GaugeCount; ++i)
            if (GaugeMask & (1u << i)) ++Total;
        return Total;
    }

    bool CanOpenReport() const
    {
        return CurrentStage == Stage::DispatchDecision || CurrentStage == Stage::Complete;
    }

    int ObjectiveTargetIndex() const
    {
        switch (CurrentStage)
        {
        case Stage::Arrival:
        case Stage::EastMarket:
            return GaugeEast;
        case Stage::WestStation:
            return GaugeWest;
        case Stage::HarborExchange:
        case Stage::DispatchDecision:
            return GaugeHarbor;
        case Stage::Complete:
            return -1;
        }
        return -1;
    }

    const char* ObjectiveText() const
    {
        switch (CurrentStage)
        {
        case Stage::Arrival:
        case Stage::EastMarket:
            if (!IsGaugeLogged(GaugeEast)) return "Inspect the East Market monitoring station.";
            if (!FuseEverCollected) return "Recover the spare fuse from the East Market cabinet.";
            return "Head to West Station.";
        case Stage::WestStation:
            if (Relay == RelayState::Offline) return "Install the spare fuse in the West Station relay.";
            if (Relay == RelayState::FuseInstalled) return "Restore the West Station relay circuits.";
            if (!IsGaugeLogged(GaugeWest)) return "Log the West Station monitoring gauge.";
            return "Head to Harbor Exchange.";
        case Stage::HarborExchange:
            if (!IsGaugeLogged(GaugeHarbor)) return "Log the Harbor Exchange monitoring gauge.";
            if (!AnomalyInspected) return "Inspect the Harbor Exchange service terminal.";
            return "Complete remaining monitoring readings.";
        case Stage::DispatchDecision:
            return "Send a dispatch recommendation from the Harbor terminal.";
        case Stage::Complete:
            return "Mission complete. Explore freely or press R to replay.";
        }
        return "";
    }

    bool HasRadio() const { return RadioCount > 0; }

    RadioId PopRadio()
    {
        if (RadioCount <= 0) return RadioId::None;
        const RadioId Id = RadioQueue[static_cast<std::size_t>(RadioHead)];
        RadioHead = (RadioHead + 1) % RadioQueueCapacity;
        --RadioCount;
        return Id;
    }

    bool WasRadioQueued(RadioId Id) const
    {
        const uint32_t Bit = 1u << static_cast<uint32_t>(Id);
        return (RadioSeenMask & Bit) != 0;
    }

    EventResult RecordGauge(int Index, float VisitTimeSec, float RaisedMm, float LevelMm)
    {
        if (Index < 0 || Index >= GaugeCount) return EventResult::InvalidArg;
        const uint8_t Bit = static_cast<uint8_t>(1u << Index);
        if (GaugeMask & Bit) return EventResult::AlreadyDone;

        GaugeMask |= Bit;
        Readings[static_cast<std::size_t>(Index)] = {true, VisitTimeSec, RaisedMm, LevelMm};
        RecomputeStage();

        if (Index == GaugeEast && !FuseEverCollected)
            QueueRadioOnce(RadioId::R02);
        else if (Index == GaugeWest && Relay == RelayState::Online)
            QueueRadioOnce(RadioId::R07);

        if (AnomalyInspected && GaugeMask == AllGaugesMask)
            QueueRadioOnce(RadioId::R09);

        return EventResult::Ok;
    }

    EventResult CollectFuse()
    {
        if (FuseEverCollected) return EventResult::AlreadyDone;
        if (!IsGaugeLogged(GaugeEast)) return EventResult::NeedEastGauge;

        FuseInInventory = true;
        FuseEverCollected = true;
        RecomputeStage();
        QueueRadioOnce(RadioId::R03);
        return EventResult::Ok;
    }

    EventResult InstallFuse()
    {
        if (Relay == RelayState::Online) return EventResult::RelayAlreadyOnline;
        if (Relay == RelayState::FuseInstalled) return EventResult::FuseAlreadyInstalled;
        if (!FuseInInventory)
        {
            QueueRadioOnce(RadioId::R04);
            return EventResult::NeedFuse;
        }

        FuseInInventory = false;
        Relay = RelayState::FuseInstalled;
        RecomputeStage();
        QueueRadioOnce(RadioId::R05);
        return EventResult::Ok;
    }

    EventResult ToggleCircuit(int Index)
    {
        if (Index < 0 || Index >= CircuitCount) return EventResult::InvalidArg;
        if (Relay == RelayState::Online) return EventResult::RelayAlreadyOnline;
        if (Relay != RelayState::FuseInstalled) return EventResult::NeedFuse;

        CircuitMask ^= static_cast<uint8_t>(1u << Index);
        return EventResult::Ok;
    }

    bool IsCircuitOn(int Index) const
    {
        return Index >= 0 && Index < CircuitCount && (CircuitMask & (1u << Index)) != 0;
    }

    EventResult ConfirmCircuit()
    {
        if (Relay == RelayState::Online) return EventResult::RelayAlreadyOnline;
        if (Relay != RelayState::FuseInstalled) return EventResult::NeedFuse;
        if (CircuitMask != CorrectCircuitMask) return EventResult::WrongCircuits;

        Relay = RelayState::Online;
        RecomputeStage();
        QueueRadioOnce(RadioId::R06);
        if (IsGaugeLogged(GaugeWest))
            QueueRadioOnce(RadioId::R07);
        return EventResult::Ok;
    }

    EventResult InspectAnomaly()
    {
        if (AnomalyInspected) return EventResult::AlreadyDone;
        if (Relay != RelayState::Online) return EventResult::NeedRelayOnline;
        if (!IsGaugeLogged(GaugeWest)) return EventResult::NeedWestGauge;

        AnomalyInspected = true;
        RecomputeStage();
        QueueRadioOnce(RadioId::R08);
        if (GaugeMask == AllGaugesMask)
            QueueRadioOnce(RadioId::R09);
        return EventResult::Ok;
    }

    EventResult ConfirmDispatch(DispatchPriority Priority)
    {
        if (Priority != DispatchPriority::DistrictPatrol && Priority != DispatchPriority::StationPatrol)
            return EventResult::InvalidArg;
        if (Decision != DispatchPriority::None) return EventResult::AlreadyDone;
        if (Relay != RelayState::Online) return EventResult::NeedRelayOnline;
        if (!AnomalyInspected) return EventResult::NeedAnomaly;
        if (GaugeMask != AllGaugesMask) return EventResult::NeedAllGauges;

        Decision = Priority;
        EndingShown = true;
        RecomputeStage();
        QueueRadioOnce(Priority == DispatchPriority::DistrictPatrol ? RadioId::R10A : RadioId::R10B);
        QueueRadioOnce(RadioId::R11);
        return EventResult::Ok;
    }

private:
    bool QueueRadioOnce(RadioId Id)
    {
        if (Id == RadioId::None) return false;
        const uint32_t Bit = 1u << static_cast<uint32_t>(Id);
        if (RadioSeenMask & Bit) return false;
        if (RadioCount >= RadioQueueCapacity) return false;

        RadioSeenMask |= Bit;
        const int Tail = (RadioHead + RadioCount) % RadioQueueCapacity;
        RadioQueue[static_cast<std::size_t>(Tail)] = Id;
        ++RadioCount;
        return true;
    }

    void RecomputeStage()
    {
        if (Decision != DispatchPriority::None)
        {
            CurrentStage = Stage::Complete;
            return;
        }
        // Recompute strictly from durable facts so out-of-order readings never
        // force a re-log and never skip required physical tasks.
        if (!IsGaugeLogged(GaugeEast) || !FuseEverCollected)
        {
            CurrentStage = Stage::EastMarket;
            return;
        }
        if (Relay != RelayState::Online || !IsGaugeLogged(GaugeWest))
        {
            CurrentStage = Stage::WestStation;
            return;
        }
        if (!AnomalyInspected || GaugeMask != AllGaugesMask)
        {
            CurrentStage = Stage::HarborExchange;
            return;
        }
        CurrentStage = Stage::DispatchDecision;
    }
};
} // namespace SignalLost
