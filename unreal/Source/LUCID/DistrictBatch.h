#pragma once
#include "ProceduralMeshComponent.h"

namespace Districts
{
constexpr uint8 PrintCode=213;
// One draw section per material in a visibility cell. Vertex positions
// follow the survey grade. The walking and drone tests use the street grid.
struct Batch
{
    // Optional overlays are grouped into index ranges at upload time.
    // Untagged geometry is always part of the silhouette.
    enum Band : uint8 { Hardware, Trim, Relief, Shell, Bands };
    struct FRange {int32 Begin,End; Band Last;};
    TArray<FRange> Ranges;
    void Through(int32 Start,Band Last)
    {
        if(Start==I.Num()) return;
        check(Start%3==0 && Start<I.Num() && (Ranges.IsEmpty() || Start>=Ranges.Last().End));
        if(!Ranges.IsEmpty() && Start==Ranges.Last().End && Last==Ranges.Last().Last)
            Ranges.Last().End=I.Num();
        else Ranges.Add({Start,I.Num(),Last});
    }
    TArray<FVector> V,N;
    TArray<int32> I;
    TArray<FVector2D> UV;
    TArray<FColor> C;
    TArray<FProcMeshTangent> T;
    void Face(FVector P,FVector A,FVector B,FColor Tint,double Scale=100.)
    {
        int K=V.Num();
        FVector Normal=FVector::CrossProduct(A,B).GetSafeNormal();
        for (int J=0; J<4; ++J)
        {
            FVector Q=P+(J&1?A:FVector::ZeroVector)+(J&2?B:FVector::ZeroVector);
            Q.Z+=Q.X*.00055+Q.Y*.002;
            V.Add(Q); N.Add(Normal); C.Add(Tint);
            UV.Emplace(J&1?A.Size()/Scale:0.,J&2?B.Size()/Scale:0.);
            T.Emplace(A.GetSafeNormal(),false);
        }
        I.Append({K,K+2,K+1,K+1,K+2,K+3});
    }
    // Unreal texture coordinates run downwards. Keep the whole shop across
    // a row of panes and the left edge at the viewer's left on every wall.
    void ShopUV(int Pane,int Count)
    {
        for(int Corner=0;Corner<4;Corner++)
            UV[UV.Num()-4+Corner]=FVector2D(1.-double(Pane+(Corner&1))/Count,1-(Corner>>1));
    }
    void Deck(double X,double Y,double Z,double W,double D,FColor Color)
    {
        Face({X-W/2,Y-D/2,Z},{W,0,0},{0,D,0},Color);
    }
    void Walls(double X,double Y,double Z,double W,double D,double H,FColor Color,bool Building=false)
    {
        FVector P(X-W/2,Y-D/2,Z), A(W,0,0), B(0,D,0), Up(0,0,H);
        Face(P,A,Up,Color);
        if(Building) Color.B=64;
        Face(P+A,B,Up,Color);
        if(Building) Color.B=128;
        Face(P+A+B,-A,Up,Color);
        if(Building) Color.B=191;
        Face(P+B,-B,Up,Color);
    }
};

bool SubmitCell(AActor* Owner,Batch* Parts,int Count,UMaterialInterface** Materials,float Range,bool Shadow);
int SubmitLandmark(AActor* Owner,Batch* Parts,UMaterialInterface** Materials,float Range,bool Shadow,int Triangles);
}
