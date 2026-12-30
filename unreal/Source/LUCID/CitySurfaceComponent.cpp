#include "CitySurfaceComponent.h"
#include "DistrictBatch.h"
#include "StreetPacking.h"
#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "LocalVertexFactory.h"
#include "Materials/Material.h"
#include "Math/Float16.h"
#include "MeshBatch.h"
#include "PackedNormal.h"
#include "PrimitiveSceneProxy.h"
#include "PrimitiveViewRelevance.h"
#include "RawIndexBuffer.h"
#include "SceneInterface.h"
#include "SceneManagement.h"
#include "StaticMeshResources.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CitySurfaceComponent)

namespace
{
using Districts::Batch;

// Walls, frames and long strips share a small palette of oriented planes.
// Keep all tint bytes exactly, especially the alpha material selectors.
struct FPlaneKey
{
    uint32 Page;
    FPackedNormal X,Z;
    bool operator==(const FPlaneKey& R) const
    {
        return Page==R.Page && X.Vector.Packed==R.X.Vector.Packed && Z.Vector.Packed==R.Z.Vector.Packed;
    }
    friend uint32 GetTypeHash(const FPlaneKey& P)
    {
        return HashCombineFast(P.Page,HashCombineFast(P.X.Vector.Packed,P.Z.Vector.Packed));
    }
};
struct FStreetVertex
{
    uint16 X,Y,Z,Plane;
    FFloat16 U,V;
    FColor Tint;
};
static_assert(sizeof(FStreetVertex)==16);

struct FSurfaceSection
{
    TArray<FStreetVertex> V;
    TArray<FPlaneKey> Planes;
    TArray<uint16> Short;
    TArray<uint32> Wide;
    uint32 Triangles[Batch::Bands]{};

    int64 Bytes() const
    {
        return V.GetAllocatedSize()+Planes.GetAllocatedSize()+Short.GetAllocatedSize()+Wide.GetAllocatedSize();
    }
    bool Pack(const Batch& B)
    {
        using namespace StreetPacking;
        const int32 N=B.V.Num();
        if(!N || B.N.Num()!=N || B.T.Num()!=N || B.UV.Num()!=N || B.C.Num()!=N) return false;
        V.SetNumUninitialized(N);
        TMap<FPlaneKey,uint16> Lookup;
        uint16 Plane=0;
        for(int32 I=0;I<N;++I)
        {
            const FVector& P=B.V[I];
            if(P.GetAbsMax()>Limit || B.UV[I].GetAbsMax()>65504.) return false;
            const uint32 X=Grid(P.X),Y=Grid(P.Y),Z=Grid(P.Z);
            FPlaneKey Key{Page(X,Y,Z),B.T[I].TangentX,B.N[I]};
            Key.Z.Vector.W=B.T[I].bFlipTangentY?-127:127;
            if(I==0 || !(Planes[Plane]==Key))
            {
                if(const uint16* Found=Lookup.Find(Key)) Plane=*Found;
                else
                {
                    if(Planes.Num()>MAX_uint16) return false;
                    Plane=uint16(Planes.Add(Key));
                    Lookup.Add(Key,Plane);
                }
            }
            V[I]={uint16(X),uint16(Y),uint16(Z),Plane,FFloat16(float(B.UV[I].X)),FFloat16(float(B.UV[I].Y)),B.C[I]};
        }
        // A single index buffer. Each coarser LOD is a shorter prefix,
        // with no repeated vertex, index or material storage per level.
        auto Order=[&](auto& Indices)
        {
            Indices.Reserve(B.I.Num());
            auto Append=[&](int32 A,int32 End)
            {
                for(int32 I=A;I<End;++I)
                {
                    checkSlow(B.V.IsValidIndex(B.I[I]));
                    Indices.Add(B.I[I]);
                }
            };
            int32 From=0;
            for(const auto& R:B.Ranges)
            {
                Append(From,R.Begin);
                From=R.End;
            }
            Append(From,B.I.Num());
            Triangles[Batch::Shell]=Indices.Num()/3;
            for(int Band=Batch::Relief;Band>=Batch::Hardware;--Band)
            {
                for(const auto& R:B.Ranges) if(R.Last==Band) Append(R.Begin,R.End);
                Triangles[Band]=Indices.Num()/3;
            }
            check(Indices.Num()==B.I.Num());
        };
        if(N<=65536) Order(Short); else Order(Wide);
        return true;
    }
};
}

struct FCitySurfaceData
{
    TArray<FSurfaceSection> Sections;
    FBox Box{ForceInit};
    int64 Bytes() const
    {
        int64 Total=sizeof(*this)+Sections.GetAllocatedSize();
        for(const auto& Part:Sections) Total+=Part.Bytes();
        return Total;
    }
};

namespace
{
// Unpack once for the native local vertex factory. Only the packed model
// survives on the component. A new proxy can be created after a material
// change without reading GPU memory or regenerating a district.
struct FSurfaceDraw
{
    FStaticMeshVertexBuffers Streams;
    FRawStaticIndexBuffer Index;
    FLocalVertexFactory Factory;
    const FMaterialRenderProxy* Material;
    FSurfaceDraw(ERHIFeatureLevel::Type Feature,const FMaterialRenderProxy* InMaterial)
        :Index(false),Factory(Feature,"CitySurface"),Material(InMaterial) {}

    void Upload(FRHICommandListBase& Cmd,const FSurfaceSection& Part)
    {
        const uint32 N=Part.V.Num();
        auto& Positions=Streams.PositionVertexBuffer;
        auto& Basis=Streams.StaticMeshVertexBuffer;
        auto& Colors=Streams.ColorVertexBuffer;
        Positions.Init(N,false);
        Basis.Init(N,1,false);
        Colors.Init(N,false);
        for(uint32 I=0;I<N;++I)
        {
            const auto& P=Part.V[I];
            const auto& Frame=Part.Planes[P.Plane];
            const uint32 Key=Frame.Page;
            Positions.VertexPosition(I)=FVector3f(StreetPacking::Decode(P.X,Key,0),
                StreetPacking::Decode(P.Y,Key,1),StreetPacking::Decode(P.Z,Key,2));
            const FVector3f X=Frame.X.ToFVector3f(), Z=Frame.Z.ToFVector3f();
            const FVector3f Y=FVector3f::CrossProduct(Z,X)*(Frame.Z.Vector.W<0?-1.f:1.f);
            Basis.SetVertexTangents(I,X,Y,Z);
            Basis.SetVertexUV(I,0,FVector2f(float(P.U),float(P.V)));
            Colors.VertexColor(I)=P.Tint;
        }
        if(!Part.Short.IsEmpty())
        {
            TArray<uint32> Staging;
            Staging.Reserve(Part.Short.Num());
            for(uint16 Value:Part.Short) Staging.Add(Value);
            Index.SetIndices(Staging,EIndexBufferStride::Force16Bit);
        }
        else Index.SetIndices(Part.Wide,EIndexBufferStride::Force32Bit);

        Positions.InitResource(Cmd);
        Basis.InitResource(Cmd);
        Colors.InitResource(Cmd);
        Index.InitResource(Cmd);
        FLocalVertexFactory::FDataType Layout;
        Positions.BindPositionVertexBuffer(&Factory,Layout);
        Basis.BindTangentVertexBuffer(&Factory,Layout);
        Basis.BindPackedTexCoordVertexBuffer(&Factory,Layout);
        Basis.BindLightMapVertexBuffer(&Factory,Layout,0);
        Colors.BindColorVertexBuffer(&Factory,Layout);
        Factory.SetData(Cmd,Layout);
        Factory.InitResource(Cmd);
    }
    void Release()
    {
        Factory.ReleaseResource();
        Index.ReleaseResource();
        Streams.ColorVertexBuffer.ReleaseResource();
        Streams.StaticMeshVertexBuffer.ReleaseResource();
        Streams.PositionVertexBuffer.ReleaseResource();
    }
};

class FCitySurfaceProxy final : public FPrimitiveSceneProxy
{
    FCitySurfacePtr Data;
    TArray<TUniquePtr<FSurfaceDraw>> Draws;
    FMaterialRelevance Relevance;
public:
    FCitySurfaceProxy(const UCitySurfaceComponent* Component,FCitySurfacePtr Source)
        :FPrimitiveSceneProxy(Component),Data(MoveTemp(Source)),
         Relevance(Component->GetMaterialRelevance(GetScene().GetShaderPlatform()))
    {
        for(int32 I=0;I<Data->Sections.Num();++I)
        {
            UMaterialInterface* M=Component->GetMaterial(I);
            if(!M) M=UMaterial::GetDefaultMaterial(MD_Surface);
            Draws.Add(MakeUnique<FSurfaceDraw>(GetScene().GetFeatureLevel(),M->GetRenderProxy()));
        }
    }
    SIZE_T GetTypeHash() const override
    {
        static uint8 Type;
        return reinterpret_cast<SIZE_T>(&Type);
    }
    void CreateRenderThreadResources(FRHICommandListBase& Cmd) override
    {
        for(int32 I=0;I<Draws.Num();++I) Draws[I]->Upload(Cmd,Data->Sections[I]);
    }
    void DestroyRenderThreadResources() override
    {
        for(auto& Draw:Draws) Draw->Release();
    }
    void DrawStaticElements(FStaticPrimitiveDrawInterface* PDI) override
    {
        // Let UE select a single LOD per view from projected screen size.
        // Use the actual cell radius to keep details on larger lots longer.
        constexpr float Ranges[]={0.f,5600.f,13700.f,25800.f};
        const float Radius=GetBounds().SphereRadius;
        int Levels=1;
        int Band[Batch::Bands]={0};
        float Size[Batch::Bands+1]={1.f};
        for(int L=1;L<Batch::Bands;++L)
        {
            bool Changed=false,Nonempty=false;
            for(const auto& P:Data->Sections)
            {
                Changed|=P.Triangles[L]!=P.Triangles[L-1];
                Nonempty|=P.Triangles[L]>0;
            }
            if(!Changed || !Nonempty) continue;
            Band[Levels]=L;
            Size[Levels]=FMath::Min(.99f,1.778f*Radius/(Ranges[L]+Radius));
            ++Levels;
        }
        PDI->ReserveMemoryForMeshes(Draws.Num()*Levels);
        for(int L=0;L<Levels;++L) for(int I=0;I<Draws.Num();++I)
        {
            auto& Draw=*Draws[I];
            const auto& Section=Data->Sections[I];
            if(!Section.Triangles[Band[L]]) continue;
            FMeshBatch Mesh;
            Mesh.VertexFactory=&Draw.Factory;
            Mesh.MaterialRenderProxy=Draw.Material;
            Mesh.Type=PT_TriangleList;
            Mesh.DepthPriorityGroup=SDPG_World;
            Mesh.CastShadow=CastsDynamicShadow() || CastsStaticShadow();
            Mesh.ReverseCulling=IsLocalToWorldDeterminantNegative();
            Mesh.SegmentIndex=I;
            Mesh.MeshIdInPrimitive=I;
            Mesh.LODIndex=L;
            FMeshBatchElement& Elem=Mesh.Elements[0];
            Elem.VertexFactoryUserData=Draw.Factory.GetUniformBuffer();
            Elem.IndexBuffer=&Draw.Index;
            Elem.FirstIndex=0;
            Elem.MinVertexIndex=0;
            Elem.MaxVertexIndex=Section.V.Num()-1;
            Elem.NumPrimitives=Section.Triangles[Band[L]];
            Elem.MaxScreenSize=Size[L];
            Elem.MinScreenSize=Size[L+1];
            PDI->DrawMesh(Mesh,Size[L]);
        }
    }
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
    {
        FPrimitiveViewRelevance Result;
        Result.bStaticRelevance=true;
        Result.bDrawRelevance=IsShown(View);
        Result.bShadowRelevance=IsShadowCast(View);
        Result.bRenderInMainPass=ShouldRenderInMainPass();
        Result.bRenderCustomDepth=ShouldRenderCustomDepth();
        Result.bUsesLightingChannels=GetLightingChannelMask()!=GetDefaultLightingChannelMask();
        Relevance.SetPrimitiveViewRelevance(Result);
        return Result;
    }
    bool CanBeOccluded() const override { return !Relevance.bDisableDepthTest; }
    uint32 GetMemoryFootprint() const override
    {
        return sizeof(*this)+GetAllocatedSize()+Draws.GetAllocatedSize()+Draws.Num()*sizeof(FSurfaceDraw);
    }
};
}

FCitySurfacePtr UCitySurfaceComponent::Prepare(const Districts::Batch* Parts,int32 Count)
{
    auto Model=MakeShared<FCitySurfaceData,ESPMode::ThreadSafe>();
    for(int I=0;I<Count;++I)
    {
        if(Parts[I].I.IsEmpty()) continue;
        if(!Model->Sections.AddDefaulted_GetRef().Pack(Parts[I])) return {};
        Model->Box+=FBox(Parts[I].V.GetData(),Parts[I].V.Num());
    }
    if(!Model->Box.IsValid) return {};
    Model->Box=Model->Box.ExpandBy(StreetPacking::Step);
    return Model;
}
void UCitySurfaceComponent::Install(FCitySurfacePtr Surface)
{
    check(IsInGameThread() && Surface);
    Data=MoveTemp(Surface);
    if(IsRegistered())
    {
        UpdateBounds();
        MarkRenderStateDirty();
    }
}
FPrimitiveSceneProxy* UCitySurfaceComponent::CreateSceneProxy()
{
    return Data?new FCitySurfaceProxy(this,Data):nullptr;
}
FBoxSphereBounds UCitySurfaceComponent::CalcBounds(const FTransform& LocalToWorld) const
{
    return FBoxSphereBounds(Data?Data->Box:FBox(ForceInitToZero)).TransformBy(LocalToWorld);
}
int32 UCitySurfaceComponent::GetNumMaterials() const
{
    return Data?Data->Sections.Num():0;
}
void UCitySurfaceComponent::GetResourceSizeEx(FResourceSizeEx& Size)
{
    Super::GetResourceSizeEx(Size);
    if(Data) Size.AddDedicatedSystemMemoryBytes(Data->Bytes());
}
void UCitySurfaceComponent::Report(AActor* Owner)
{
    TInlineComponentArray<UCitySurfaceComponent*> Cells(Owner);
    int64 Original=0,Bytes=0,Triangles[Batch::Bands]{};
    int Sections=0,ShortSections=0;
    for(const auto* Cell:Cells) if(Cell->Data)
    {
        Bytes+=Cell->Data->Bytes();
        for(const auto& P:Cell->Data->Sections)
        {
            ++Sections;
            ShortSections+=!P.Short.IsEmpty();
            Original+=int64(P.V.Num())*sizeof(FProcMeshVertex)+int64(P.Triangles[0])*3*sizeof(uint32);
            for(int L=0;L<Batch::Bands;++L) Triangles[L]+=P.Triangles[L];
        }
    }
    UE_LOG(LogTemp,Display,TEXT("LUCID SURFACES cells=%d short=%d/%d cpuBytes=%lld legacyBytes=%lld triangles=%lld/%lld/%lld/%lld"),
        Cells.Num(),ShortSections,Sections,(long long)Bytes,(long long)Original,
        (long long)Triangles[0],(long long)Triangles[1],(long long)Triangles[2],(long long)Triangles[3]);
}
