#pragma once
#include "CoreMinimal.h"
#include "CityPlan.h"
class UMaterialInterface;
namespace Districts
{
    constexpr double Limit=CityPlan::Limit;
    inline double Radius(FVector P) { return FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y)); }
    inline int Zone(FVector P)
    {
        return CityPlan::District(P.X,P.Y);
    }
    inline const TCHAR* Names[]={TEXT("East Market"),TEXT("North Heights"),TEXT("Foundry East"),TEXT("Southbank"),TEXT("West End")};
    inline const TCHAR* StopNames[]={TEXT("MARKET  /  PALACE"),TEXT("EXCHANGE SQUARE"),
        TEXT("FREIGHT YARD 09"),TEXT("TIDE BRIDGE"),TEXT("WILLOW GREEN"),
        TEXT("MILK GLASS"),TEXT("SUMMIT EAST"),TEXT("EAST DOCKS"),TEXT("QUAY END"),TEXT("HEARTH EAST")};
    inline const TCHAR* Stops[]={TEXT("Market & Palace"),TEXT("Exchange Square"),
        TEXT("Freight Yard 09"),TEXT("Tide Bridge"),TEXT("Willow Green"),
        TEXT("Milk Glass"),TEXT("Summit East"),TEXT("East Docks"),TEXT("Quay End"),TEXT("Hearth East")};
    inline const TCHAR* BusLines[]={TEXT("M1"),TEXT("N2"),TEXT("F3"),TEXT("Q4"),TEXT("W5")};
    inline FVector Stop(int K)
    {
        const auto P=CityPlan::Stops[K];
        return FVector(P.X,P.Y,0);
    }
    static_assert(UE_ARRAY_COUNT(Names)==UE_ARRAY_COUNT(CityPlan::Stops));
    void Build(AActor* Owner, UMaterialInterface* Road,UMaterialInterface* Lights,TArray<FBox>& StreetProps,TArray<FBox>& Obstacles,TArray<FBox>& Shelters);
}
