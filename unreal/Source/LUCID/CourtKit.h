#pragma once
class UProceduralMeshComponent;
#include "CoreMinimal.h"
#include "CityPlan.h"
class UMaterialInterface;
namespace Districts { struct Batch; }

namespace Court
{
constexpr int Row=8, Column=-1;
static_assert(CityPlan::Reserve(Row,Column)==CityPlan::Use::Standard);
inline FVector Origin() { return FVector(CityPlan::North(Row),CityPlan::East(Column),0); }
inline FVector Plaza() { return FVector(CityPlan::North(8),CityPlan::East(0),0); }
inline FVector Summit() { return FVector(CityPlan::North(9),CityPlan::East(0),0); }
inline FVector Freight() { return FVector(CityPlan::North(0),CityPlan::East(9),0); }
inline FVector Depot() { return FVector(CityPlan::North(1),CityPlan::East(9),0); }
static_assert(CityPlan::Reserve(0,9)==CityPlan::Use::Freight && CityPlan::Reserve(1,9)==CityPlan::Use::Depot);
inline FVector Green() { return FVector(CityPlan::North(0),CityPlan::East(-10),0); }
inline FVector Gardens() { return FVector(CityPlan::North(-1),CityPlan::East(-10),0); }
inline FVector School() { return FVector(CityPlan::North(-1),CityPlan::East(-9),0); }
inline FVector RowHomes() { return FVector(CityPlan::North(0),CityPlan::East(-9),0); }
static_assert(CityPlan::Reserve(0,-10)==CityPlan::Use::Park && CityPlan::Reserve(-1,-10)==CityPlan::Use::Park && CityPlan::Reserve(-1,-9)==CityPlan::Use::School && CityPlan::Reserve(0,-9)==CityPlan::Use::Standard);
void BuildWest(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters);
inline FVector Arcade() { return FVector(CityPlan::North(0),CityPlan::East(4),0); }
inline FVector Theatre() { return FVector(CityPlan::North(-1),CityPlan::East(4),0); }
inline bool MarketLane(int I,int J) { return J==4 && (I==0 || I==-1); }
void MarketFront(Districts::Batch* Parts,FVector C,int Seed);
void BuildMarket(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters);
inline bool InLot(FVector P,FVector Center)
{
    const FVector D=P-Center;
    return FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<3200;
}
void BuildTransport(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters);
void BuildSouthbank(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters);
inline bool AtStation(FVector P)
{
    return P.X>=3870 && P.X<=5400 && FMath::Abs(P.Y-36000)<=2850;
}
inline bool Inside(FVector P)
{
    if(AtStation(P) || InLot(P,Arcade()) || InLot(P,Theatre())) return true;
    if(Southbank::InDistrict(P.X,P.Y)) return true;
    if(InLot(P,Green()) || InLot(P,Gardens()) || InLot(P,School()) || InLot(P,RowHomes())) return true;
    return InLot(P,Origin()) || InLot(P,Plaza()) || InLot(P,Summit()) || InLot(P,Freight()) || InLot(P,Depot());
}
void BuildFoundry(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters);
void BuildHeights(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters);
// World-space obstacles include a horizontal safety margin. Z stays physical
// so a walker can pass below an awning while a drone cannot descend through it.
inline bool Obstructed(const TArray<FBox>& Bounds,FVector P,double HalfHeight)
{
    for(const FBox& B:Bounds)
        if(B.IsInsideOrOnXY(P) && P.Z+HalfHeight>=B.Min.Z && P.Z-HalfHeight<=B.Max.Z) return true;
    return false;
}
inline bool ShaftBlocked(const TArray<FBox>& Bounds,FVector P,double Top)
{
    for(const FBox& B:Bounds) if(B.IsInsideOrOnXY(P) && B.Min.Z<=Top+40.) return true;
    return false;
}
void Build(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters);
}

namespace Court {
void Animate(class UProceduralMeshComponent* Mesh,FVector Eye,double T,double Shift,
    float Rain,float Work,float Stores,float Night);
}
