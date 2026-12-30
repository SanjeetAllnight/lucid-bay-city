#include "DistrictBatch.h"
#include "CitySurfaceComponent.h"
#include "Materials/MaterialInterface.h"

namespace Districts
{
namespace
{
// Only these opaque finishes have a spare alpha channel. Each face keeps
// its own tint, tangent frame and UVs. See Tools/Shaders/street_batch.hlsl.
int FinishCode(const UMaterialInterface* Material,const Batch& B)
{
    if(!Material || B.I.IsEmpty()) return INDEX_NONE;
    static const FName Trim(TEXT("M_trim")),Lamp(TEXT("M_lamps")),
                       Shop(TEXT("M_shop")),Sign(TEXT("M_signs"));
    const FName Name=Material->GetFName();
    if(Name==Trim) return 0;
    if(Name==Shop) return 170;
    if(Name==Sign) return 255;
    if(Name!=Lamp) return INDEX_NONE;

    // Signal MIDs are already excluded by name. Preserve the animated
    // lens material even if a kit uses the parent directly (lamps.hlsl).
    for(const FColor& C:B.C)
    {
        auto Lens=[&](int R,int G,int Blue)
        {
            return FMath::Square(C.R-R)+FMath::Square(C.G-G)+FMath::Square(C.B-Blue)<22;
        };
        if(Lens(255,43,23) || Lens(73,255,190) || Lens(255,99,50)) return INDEX_NONE;
    }
    return 85;
}

// Combine only inside the primitive UE was already culling as a unit.
// No shared vertex/index buffers cross lot or landmark boundaries.
int CombineFinishes(Batch* Parts,int Count,UMaterialInterface** Materials,UMaterialInterface*& Shared)
{
    struct FPart { int Slot,Code; };
    TArray<FPart,TInlineAllocator<4>> Matches;
    int NumV=0,NumI=0;
    for(int M=0;M<Count;++M)
    {
        const int Code=FinishCode(Materials[M],Parts[M]);
        if(Code==INDEX_NONE) continue;
        Matches.Add({M,Code});
        NumV+=Parts[M].V.Num();
        NumI+=Parts[M].I.Num();
    }
    if(Matches.Num()<2) return INDEX_NONE;
    static TWeakObjectPtr<UMaterialInterface> Cached;
    if(!Cached.IsValid())
        Cached=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BayCity_04/Materials/M_StreetBatch.M_StreetBatch"));
    Shared=Cached.Get();
    if(!Shared) return INDEX_NONE;

    const int First=Matches[0].Slot;
    Batch& Dest=Parts[First];
    Dest.V.Reserve(NumV); Dest.N.Reserve(NumV); Dest.UV.Reserve(NumV);
    Dest.C.Reserve(NumV); Dest.T.Reserve(NumV); Dest.I.Reserve(NumI);
    for(const FPart& Match:Matches)
    {
        Batch& Src=Parts[Match.Slot];
        for(FColor& C:Src.C)
        {
            if(Match.Code==255 && C.A==PrintCode) continue;
            C.A=uint8(Match.Code);
        }
        if(Match.Slot==First) continue;
        const int Base=Dest.V.Num();
        const int Start=Dest.I.Num();
        for(const auto& Range:Src.Ranges)
            Dest.Ranges.Add({Range.Begin+Start,Range.End+Start,Range.Last});
        for(int32 Index:Src.I) Dest.I.Add(Base+Index);
        Dest.V.Append(MoveTemp(Src.V));
        Dest.N.Append(MoveTemp(Src.N));
        Dest.UV.Append(MoveTemp(Src.UV));
        Dest.T.Append(MoveTemp(Src.T));
        Dest.C.Append(MoveTemp(Src.C));
        Src.I.Reset();
    }
    check(Dest.V.Num()==NumV && Dest.C.Num()==NumV && Dest.I.Num()==NumI);
    return First;
}
}

// UE tests one set of bounds per primitive, even when it has several material
// sections. Keep stationary geometry independent of the owning player's bounds.
// Leave the final decision to each view (including shadow and capture views).
bool SubmitCell(AActor* Owner,Batch* Parts,int Count,UMaterialInterface** Materials,float Range,bool Shadow)
{
    UMaterialInterface* Shared=nullptr;
    const int Combined=CombineFinishes(Parts,Count,Materials,Shared);
    bool HasGeometry=false,Fixed=true;
    static const FName Trim(TEXT("M_trim")),Facade(TEXT("M_facade")),Glass(TEXT("M_shop")),
                       Sign(TEXT("M_signs")),Light(TEXT("M_lamps"));
    for(int M=0;M<Count;++M) if(!Parts[M].I.IsEmpty())
    {
        HasGeometry=true;
        if(M==Combined) continue;
        // Keep displacement, water and dynamic traffic lenses on the
        // original path. Road coordinates also need their absolute UVs.
        const FName Name=Materials[M]?Materials[M]->GetFName():NAME_None;
        Fixed&=Name==Trim || Name==Facade || Name==Glass || Name==Sign ||
            (Name==Light && FinishCode(Materials[M],Parts[M])==85);
    }
    if(!HasGeometry) return false;
    FCitySurfacePtr Model=Fixed?UCitySurfaceComponent::Prepare(Parts,Count):nullptr;
    if(Fixed && !Model)
        UE_LOG(LogTemp,Warning,TEXT("LUCID SURFACES unrepresentable cell, preserving original buffers"));
    UCitySurfaceComponent* Surface=Model?NewObject<UCitySurfaceComponent>(Owner):nullptr;
    if(Surface) Surface->Install(MoveTemp(Model));
    UProceduralMeshComponent* Regular=Surface?nullptr:NewObject<UProceduralMeshComponent>(Owner);
    UMeshComponent* Mesh=Surface?static_cast<UMeshComponent*>(Surface):Regular;
    Mesh->SetAbsolute(true,true,true);
    Mesh->SetMobility(EComponentMobility::Static);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCullDistance(Range);
    Mesh->SetCastShadow(Shadow);
    Mesh->bUseAsOccluder=true;
    Mesh->ComponentTags.Add(TEXT("CityCell"));
    int Section=0;
    for(int M=0;M<Count;++M)
    {
        const auto& B=Parts[M];
        if(B.I.IsEmpty()) continue;
        if(Regular) Regular->CreateMeshSection(Section,B.V,B.I,B.N,B.UV,B.C,B.T,false);
        Mesh->SetMaterial(Section++,M==Combined?Shared:Materials[M]);
    }
    Mesh->RegisterComponent();
    return true;
}

// Landmark kits build independent four-vertex faces. A gable may use just
// one triangle and a two-sided face may use four. Keep each face intact and
// preserve the original winding, world coordinates, tangents and atlas UVs.
int SubmitLandmark(AActor* Owner,Batch* Parts,UMaterialInterface** Materials,float Range,bool Shadow,int Triangles)
{
    auto Whole=[&](){return int(SubmitCell(Owner,Parts,4,Materials,Range,Shadow));};
    if(Triangles<16000) return Whole();
    FBox Bounds(ForceInit);
    for(int M=0;M<4;++M)
    {
        const auto& B=Parts[M];
        if(B.V.Num()%4!=0 || B.I.Num()%3!=0) return Whole();
        for(const auto& P:B.V) Bounds+=P;
        // Future indexed geometry with shared corners stays in its original cell.
        for(int I=0;I<B.I.Num();I+=3)
            if(B.I[I]/4!=B.I[I+1]/4 || B.I[I]/4!=B.I[I+2]/4) return Whole();
    }
    const FVector Size=Bounds.GetSize();
    const int Limit=Triangles>=64000?4:2;
    const int NX=FMath::Clamp(FMath::CeilToInt(Size.X/1800.),1,Limit);
    const int NY=FMath::Clamp(FMath::CeilToInt(Size.Y/1800.),1,Limit);
    if(NX*NY==1) return Whole();
    const double DX=FMath::Max(1.,Size.X/NX), DY=FMath::Max(1.,Size.Y/NY);
    struct FCell { Batch Sections[4]; };
    TArray<FCell> Cells;
    // Long beams and decks get their own bounds instead of stretching a cell.
    Cells.SetNum(NX*NY+1);
    for(int M=0;M<4;++M)
    {
        auto& B=Parts[M];
        struct FFace { int Cell,Base; };
        TArray<FFace> Remap;
        Remap.Reserve(B.V.Num()/4);
        for(int V=0;V<B.V.Num();V+=4)
        {
            FBox Box(B.V.GetData()+V,4);
            const FVector P=Box.GetCenter()-Bounds.Min;
            const int X=FMath::Clamp(int(P.X/DX),0,NX-1);
            const int Y=FMath::Clamp(int(P.Y/DY),0,NY-1);
            const int Slot=(Box.GetSize().X>DX || Box.GetSize().Y>DY)?NX*NY:Y*NX+X;
            auto& Dest=Cells[Slot].Sections[M];
            Remap.Add({Slot,Dest.V.Num()});
            Dest.V.Append(B.V.GetData()+V,4);
            Dest.N.Append(B.N.GetData()+V,4);
            Dest.T.Append(B.T.GetData()+V,4);
            Dest.C.Append(B.C.GetData()+V,4);
            Dest.UV.Append(B.UV.GetData()+V,4);
        }
        for(int Index:B.I)
        {
            const auto& Face=Remap[Index/4];
            Cells[Face.Cell].Sections[M].I.Add(Face.Base+Index%4);
        }
    }
    int Submitted=0,Indices=0;
    for(auto& Cell:Cells)
    {
        for(const auto& Section:Cell.Sections) Indices+=Section.I.Num();
        Submitted+=SubmitCell(Owner,Cell.Sections,4,Materials,Range,Shadow);
    }
    check(Indices==Triangles*3);
    return Submitted;
}
}
