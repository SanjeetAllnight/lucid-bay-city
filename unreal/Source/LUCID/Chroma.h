#pragma once

#include "CoreMinimal.h"
#include "StreetPattern.h"

// Faces follow the street generator's N, E, S, W convention. The walk
// starts outside the lab and can be completed in either direction.
namespace Chroma
{
constexpr int Row=StreetPattern::MarketRow, Column=StreetPattern::MarketColumn, Lab=2, Count=4;
constexpr int EditionShot=-2;
constexpr int Shop(int Face)
{
    return StreetPattern::Side(Row,Column,Face).Shop(StreetPattern::Bays(Row,Column,Face)/2);
}
static_assert(Shop(0)==0 && Shop(1)==6 && Shop(2)==3 && Shop(3)==4,
              "Check the CHROMA walk against the new storefront atlas");
inline constexpr const TCHAR* Names[]={TEXT("Barley & Rye"),TEXT("Milk Glass"),TEXT("CHROMA"),TEXT("Sparrow")};
inline constexpr const TCHAR* Sides[]={TEXT("North"),TEXT("East"),TEXT("South"),TEXT("West")};
inline constexpr const TCHAR* Keys[]={TEXT("Barley-Rye"),TEXT("Milk-Glass"),TEXT("CHROMA"),TEXT("Sparrow")};
inline FVector Center(){return FVector(CityPlan::North(Row),CityPlan::East(Column),0);}
inline FVector Normal(int Face)
{
    static const FVector Axes[]={FVector(1,0,0),FVector(0,1,0),FVector(-1,0,0),FVector(0,-1,0)};
    return Axes[Face];
}
inline FVector Sign(int Face)
{
    using namespace StreetPattern;
    FVector P=Center()+Normal(Face)*(WallLength*.5+SignDepth(EntryAwning))
              +Normal((Face+1)%Count)*EntryOffset(Bays(Row,Column,Face));
    P.Z=P.X*.00055+P.Y*.002+FasciaBase+FasciaHeight*.5;
    return P;
}
}

struct FPhotoWalk
{
    bool Active=false, Sheet=false, RestoreHidden=false;
    float Fov=56, NoticeTime=0;
    int Framed=-1, PendingFace=-1;
    int EditionTime=-1;
    FString Directory, PendingFile, Notice;
    FString Prints[Chroma::Count];
    TSharedPtr<struct FPrintJob> Loading[Chroma::Count];
    int Collected() const
    {
        int N=0;
        for(const FString& File:Prints) N+=!File.IsEmpty();
        return N;
    }
    void Tell(FString Message,float Seconds=2.4f)
    {
        Notice=MoveTemp(Message);
        NoticeTime=Seconds;
    }
    void ReadAlbum();
};
