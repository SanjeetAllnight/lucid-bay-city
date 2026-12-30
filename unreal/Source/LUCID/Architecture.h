#pragma once
#include "CoreMinimal.h"
#include "CityPlan.h"
class UMaterialInterface;

namespace Architecture
{
    // A set of the old outer towers shares a tile with the railway. Those,
    // the hand-detailed shop tiles and the two market passages get additions.
    constexpr bool Replace(int I,int J)
    {
        return CityPlan::ImportedBuilding(I,J) && !CityPlan::ImportedWalk(I,J) &&
            I!=1 && !(J==4 && (I==0 || I==-1));
    }
    bool Superseded(const FString& Name);
    struct DetailPool
    {
        struct FState;
        TSharedPtr<FState> State;
        void Update(AActor* Owner,FVector Eye,UMaterialInterface* Finish);
        void Report() const;
    };
}

namespace Districts
{
    struct Batch;
    void Building(Batch* Parts,int I,int J,TArray<FBox>& Cover,TArray<FBox>& Collision);
}
