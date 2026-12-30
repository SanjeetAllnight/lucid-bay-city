#include "Districts.h"
#include "Architecture.h"
#include "Chroma.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "DistrictBatch.h"
#include "CitySurfaceComponent.h"
#include "CourtKit.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace Districts
{
// Four practical lights for the whole photo walk. CityLife picks them up
// with the other shop lamps so opening hours and dusk govern the spill.
static void MarketLights(AActor* Owner)
{
    const FLinearColor Tones[]={{1,.62,.32},{1,.78,.58},{1,.84,.72},{1,.48,.22}};
    const float Power[]={1020,810,780,965};
    for(int K=0;K<Chroma::Count;++K)
    {
        const FVector N=Chroma::Normal(K);
        FVector P=Chroma::Sign(K)-N*(StreetPattern::SignDepth(StreetPattern::EntryAwning)-92.);
        P.Z=P.X*.00055+P.Y*.002+304.;
        auto* Light=NewObject<USpotLightComponent>(Owner);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetAbsolute(true,true,true);
        Light->SetWorldLocationAndRotation(P,(-N*.10-FVector::UpVector).Rotation());
        Light->SetCastShadows(false);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetIntensity(Power[K]);
        Light->SetLightColor(Tones[K]);
        Light->SetSourceRadius(28);
        Light->SetSpecularScale(.15f);
        Light->SetInnerConeAngle(23);
        Light->SetOuterConeAngle(57);
        Light->SetAttenuationRadius(515);
        Light->SetMaxDrawDistance(6200);
        Light->SetMaxDistanceFadeRange(1300);
        Light->RegisterComponent();
    }
}

void Build(AActor* Owner, UMaterialInterface* Road,UMaterialInterface* Lights,TArray<FBox>& StreetProps,TArray<FBox>& Obstacles, TArray<FBox>& Shelters)
{
    FString Root=FPaths::GetPath(Owner->GetWorld()->GetPackage()->GetName())/TEXT("Materials/");
    UMaterialInterface* Mats[6];
    int Index=0;
    for(const TCHAR* Name:{TEXT("M_trim"),TEXT("M_facade"),TEXT("M_lamps"),TEXT("M_shop")})
    {
        auto* M=LoadObject<UMaterialInterface>(nullptr,*(Root+Name+TEXT(".")+Name));
        if(!ensure(M)) return;
        Mats[Index++]=M;
    }
    Mats[4]=Road;
    Mats[5]=LoadObject<UMaterialInterface>(nullptr,*(Root+TEXT("M_signs.M_signs")));
    if(!ensure(Mats[5])) return;
    UMaterialInterface* StreetMats[]={Mats[0],Mats[1],Lights?Lights:Mats[2],Mats[3]};
    Court::BuildTransport(Owner,StreetMats,StreetProps,Shelters);
    const FColor Stone(132,129,124);
    using namespace CityPlan;
    const double Start=FPlatformTime::Seconds();
    int Count=0, RawSections=0, Sections=0, Vertices=0, Triangles=0;
    int64 BufferBytes=0;
    auto Submit=[&](Batch* Parts,bool Shadow)
    {
        for(int M=0;M<6;++M) RawSections+=!Parts[M].I.IsEmpty();
        if(!SubmitCell(Owner,Parts,6,Mats,Cull,Shadow)) return;
        ++Count;
        for(int M=0;M<6;M++)
        {
            const auto& B=Parts[M];
            if(B.I.IsEmpty()) continue;
            ++Sections;
            Vertices+=B.V.Num();
            Triangles+=B.I.Num()/3;
            BufferBytes+=int64(B.V.Num())*sizeof(FProcMeshVertex)+int64(B.I.Num())*sizeof(uint32);
        }
    };
    for(int GX=-Span;GX<Span;GX+=GroupSide) for(int GY=-Span;GY<Span;GY+=GroupSide)
    {
        // A visible stretch of asphalt should never force the renderer to
        // draw all sixteen buildings. Keep the cheap ground sheets together.
        Batch Ground[6],Lots[GroupSide*GroupSide][6];
        auto& S=Ground[0];
        for(int i=GX;i<GX+GroupSide;i++) for(int j=GY;j<GY+GroupSide;j++)
        {
            auto& Parts=Lots[(i-GX)*GroupSide+(j-GY)];
            double X=North(i),Y=East(j);
            if(!ImportedRoad(i,j))
            {
                // Absolute road UVs preserve paint, rain and reflections at the seam.
                auto& Street=Ground[4];
                // Clip the two road tiles that straddle the offset inlet.
                int TileStart=i*Pitch, End=TileStart+Pitch;
                if(j>=-4 && j<4)
                {
                    if(i==-12) End=Southbank::Bottom;
                    if(i==-11) TileStart=Southbank::Top;
                }
                Street.Deck((TileStart+End)*.5,Y,0,End-TileStart,Pitch,FColor::Black);
                for(int V=Street.V.Num()-4;V<Street.V.Num();V++)
                    Street.UV[V]=FVector2D(Street.V[V].Y,-Street.V[V].X)*.01;
            }
            if(ImportedWalk(i,j))
            {
                Building(Parts,i,j,Shelters,StreetProps);
                continue;
            }
            if(Reserve(i,j)==Use::Inlet) continue;
            S.Deck(X,Y,15,Sidewalk,Sidewalk,Stone);
            S.Walls(X,Y,-5,Sidewalk,Sidewalk,20,Stone);
            if(ImportedBuilding(i,j) && !Architecture::Replace(i,j))
            {
                Building(Parts,i,j,Shelters,StreetProps);
                if(i==0 && j==4) Court::BuildMarket(Owner,Mats,Obstacles,Shelters);
                if(!Court::MarketLane(i,j) && Zone({X,Y,0})==0)
                    Court::MarketFront(Parts,FVector(X,Y,0),317+i*13+j*29);
                continue;
            }
            if(Reserve(i,j)==Use::Quay)
            {
                if(j==-4) Court::BuildSouthbank(Owner,Mats,Obstacles,Shelters);
                continue;
            }
            if(i==Court::Row && j==Court::Column)
            {
                Court::Build(Owner,Mats,Obstacles,Shelters);
                continue;
            }
            if(Reserve(i,j)==Use::Park || Reserve(i,j)==Use::School || (i==0 && j==-9))
            {
                if(i==0 && j==-10) Court::BuildWest(Owner,Mats,Obstacles,Shelters);
                continue;
            }
            if(Reserve(i,j)==Use::Freight || Reserve(i,j)==Use::Depot)
            {
                if(Reserve(i,j)==Use::Freight) Court::BuildFoundry(Owner,Mats,Obstacles,Shelters);
                continue;
            }
            if(Reserve(i,j)==Use::Plaza || Reserve(i,j)==Use::Tower)
            {
                if(Reserve(i,j)==Use::Plaza) Court::BuildHeights(Owner,Mats,Obstacles,Shelters);
                continue;
            }
            Building(Parts,i,j,Shelters,StreetProps);
        }
        Submit(Ground,false);
        for(auto& Lot:Lots) Submit(Lot,true);
    }
    MarketLights(Owner);
    UCitySurfaceComponent::Report(Owner);
    UE_LOG(LogTemp,Display,TEXT("LUCID GEOMETRY groups=%d sections=%d vertices=%d triangles=%d legacySectionBytes=%lld ms=%.2f"),
        Count,Sections,Vertices,Triangles,(long long)BufferBytes,(FPlatformTime::Seconds()-Start)*1000.);
    UE_LOG(LogTemp,Display,TEXT("LUCID BATCH district sections=%d original=%d saved=%d"),Sections,RawSections,RawSections-Sections);
    UE_LOG(LogTemp,Display,TEXT("LUCID districts ready: %d groups"),Count);
}
}
