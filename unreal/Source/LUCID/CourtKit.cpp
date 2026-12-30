#include "CourtKit.h"
#include "Districts.h"
#include "RoadNetwork.h"
#include "WillowFive.h"
#include "DistrictBatch.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInterface.h"

namespace Court
{
using Districts::Batch;
namespace
{
const FVector Up(0,0,1), North(1,0,0), East(0,1,0);
const FColor Slate(50,57,66), Zinc(93,103,111), Limestone(181,169,148), Bronze(158,105,62),
    Granite(103,101,95), Wood(141,85,48), Dark(28,32,37), Warm(153,113,70), Aqua(59,114,111);
constexpr double BayWidth=2675./9.;
FVector AtGrade(FVector P)
{
    P.Z+=P.X*.00055+P.Y*.002;
    return P;
}
// Local facade frame. Positive distance points away from the building.
struct Frontage
{
    FVector O,N,U;
    double Span;
    FVector At(double Along,double Depth,double Height) const { return O+Along*U+Depth*N+Height*Up; }
    FVector Size(double W,double D) const { return (U*W).GetAbs()+(N*D).GetAbs(); }
};
Frontage Side(FVector C,int K,double W,double D)
{
    const FVector N=K==0?North:K==1?East:K==2?-North:-East;
    return {C+N*((K%2?D:W)*.5),N,FVector(-N.Y,N.X,0),K%2?W:D};
}
void Box(Batch& B,FVector P,double W,double D,double H,FColor Color)
{
    B.Walls(P.X,P.Y,P.Z,W,D,H,Color);
    B.Deck(P.X,P.Y,P.Z+H,W,D,Color);
    B.Face(P+FVector(-W*.5,D*.5,0),North*W,-East*D,Color);
}
void Strip(Batch& B,const Frontage& Face,double A,double Z,double Off,double W,double D,double H,FColor Color)
{
    auto Size=Face.Size(W,D);
    Box(B,Face.At(A,Off,Z),Size.X,Size.Y,H,Color);
}
void Rod(Batch& B,FVector A,FVector End,double Width,FColor Color)
{
    FVector Axis=End-A,F,G;
    Axis.GetSafeNormal().FindBestAxisVectors(F,G);
    F*=Width; G*=Width;
    B.Face(A-(F+G)*.5,F,Axis,Color);
    B.Face(A+(F-G)*.5,G,Axis,Color);
    B.Face(A+(F+G)*.5,-F,Axis,Color);
    B.Face(A+(-F+G)*.5,-G,Axis,Color);
    B.Face(End-(F+G)*.5,F,G,Color);
}
struct Building
{
    double X,Y;
    int BaysX,BaysY,Lower,Upper,Style,Room;
    FColor Pier,Accent;
    const TCHAR* Name;
};
struct Kit
{
    AActor* Owner;
    TArray<FBox>& Obstacles;
    TArray<FBox>& Shelters;
    // Standalone block meshes keep the bounds of small details local.
    Batch Shell[4],Middle[4],Detail[4];
    FRandomStream R{728331};
    Kit(AActor* InOwner,TArray<FBox>& Solid,TArray<FBox>& Cover)
        : Owner(InOwner),Obstacles(Solid),Shelters(Cover) {}
    void Solid(FVector P,double W,double D,double Height,double Margin=32)
    {
        FVector E(W*.5+Margin,D*.5+Margin,0);
        FVector Q=AtGrade(P);
        const double Grade=E.X*.00055+E.Y*.002;
        Obstacles.Emplace(Q-E-Up*Grade,Q+E+Up*(Height+Grade));
    }
    void Shelter(FVector P,double W,double D)
    {
        const FVector Q=AtGrade(P),E(W*.5,D*.5,0);
        Shelters.Emplace(Q-E-Up*460,Q+E);
    }
    void Sign(FVector P,FVector N,const TCHAR* Label,double Size)
    {
        auto* T=NewObject<UTextRenderComponent>(Owner);
        T->SetAbsolute(true,true,true);
        T->SetWorldLocationAndRotation(AtGrade(P),N.Rotation());
        T->SetWorldSize(Size);
        T->SetHorizontalAlignment(EHTA_Center);
        T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetText(FText::FromString(Label));
        T->SetTextRenderColor(FColor(255,234,187));
        T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        T->SetCastShadow(false);
        T->SetCullDistance(9500);
        T->RegisterComponent();
    }
    void Pool(FVector P,float Power,bool Cool=false)
    {
        auto* L=NewObject<USpotLightComponent>(Owner);
        L->SetAbsolute(true,true,true);
        L->SetWorldLocationAndRotation(AtGrade(P),FRotator(-90,0,0));
        L->SetMobility(EComponentMobility::Movable);
        L->SetCastShadows(false);
        L->SetIntensityUnits(ELightUnits::Lumens);
        L->SetLightColor(Cool?FLinearColor(.64,.83,1.):FLinearColor(1.,.61,.31));
        L->SetIntensity(Power);
        L->SetInnerConeAngle(28);
        L->SetOuterConeAngle(59);
        L->SetSourceRadius(18);
        L->SetSpecularScale(.12f);
        L->SetAttenuationRadius(760);
        L->SetMaxDrawDistance(8500);
        L->SetMaxDistanceFadeRange(1900);
        L->RegisterComponent();
    }
    void Store(const Frontage& Face,int K,const Building& B)
    {
        auto& M=Middle[0]; auto& S=Shell[0]; auto& D=Detail[0];
        int Count=FMath::RoundToInt(Face.Span/BayWidth);
        double Module=Face.Span/Count;
        // Full-height glass sits behind projecting piers. A separate threshold,
        // transom and paired handles make the recessed double doors legible.
        Strip(S,Face,0,16,5,Face.Span,18,27,Slate);
        Strip(S,Face,0,349,6,Face.Span,40,84,B.Pier);
        for(int I=0;I<Count;I++)
        {
            double A=(I+.5)*Module-Face.Span*.5;
            bool Door=I==Count/2;
            double Floor=Door?20:44, Offset=Door?3:27;
            auto& Glass=Shell[3];
            // The storefront material stores its face index as south/east/north/west.
            int SideCode=(6-K)%4;
            int Unit=FMath::Min(2,I/2);
            int Atlas=B.Room;
            if(Unit!=1) Atlas=(B.Room+(Unit==0?3:7))%8;
            if(Atlas==1) Atlas=5; // Reserve the neon arcade for downtown.
            Glass.Face(Face.At(A-Module*.5,Offset,Floor),Face.U*Module,Up*(349-Floor),
                       FColor(16+32*Atlas,Unit==1?115:84,SideCode*64));
            Glass.ShopUV(I-2*Unit,Unit==2?Count-4:2);
            Strip(M,Face,A,Floor,Offset+3,6,7,349-Floor,Slate);
            Strip(M,Face,A,273,Offset+4,Module,9,10,Slate);
            if(Door)
            {
                Strip(M,Face,A,16,17,Module-32,30,5,Zinc);
                for(int SideSign:{-1,1})
                {
                    Strip(D,Face,A+SideSign*13,99,Offset+13,3,3,82,Bronze);
                    for(int Z:{102,176}) Strip(D,Face,A+SideSign*13,Z,Offset+7,3,11,3,Bronze);
                }
                Strip(D,Face,A,22,Offset+3,Module-22,3,16,Zinc);
            }
            else
            {
                Strip(M,Face,A,35,18,Module,38,10,Zinc);
                Strip(D,Face,A,56,Offset+2,Module,4,3,B.Accent);
            }
        }
        for(int I=0;I<=Count;I++)
        {
            double A=I*Module-Face.Span*.5;
            Strip(S,Face,A,15,19,34,50,345,B.Pier);
            Strip(M,Face,A,16,23,40,54,38,Slate);
            Strip(D,Face,A,60,45,6,3,273,B.Accent);
        }
        // Folded metal canopy with a timber soffit, suspended stays and a sign.
        const double Width=Module*3+22, Reach=201;
        Strip(S,Face,0,336,Reach/2,Width,Reach,22,B.Accent);
        Strip(M,Face,0,332,Reach/2,Width-14,Reach-10,5,Wood);
        Strip(M,Face,0,332,Reach,Width,9,60,Slate);
        Strip(Middle[2],Face,0,332,Reach+5,Width-2,2,3,Warm);
        for(int J:{-1,1})
        {
            Rod(M,Face.At(J*330,25,423),Face.At(J*330,183,357),5,Zinc);
            Strip(Detail[2],Face,J*270,329,141,116,6,3,Warm);
        }
        const FVector Size=Face.Size(Width,Reach);
        Solid(Face.At(0,Reach/2,329),Size.X,Size.Y,65);
        Shelter(Face.At(0,Reach/2,358),Size.X,Size.Y);
        Sign(Face.At(0,Reach+6,362),Face.N,B.Name,40);
        if(K<2 || K==3) Pool(Face.At(0,133,325),1210,B.Style==0);
    }
    void Balcony(const Frontage& F,double A,double Z,double Width)
    {
        auto& M=Middle[0]; auto& D=Detail[0];
        Strip(M,F,A,Z,68,Width,138,18,Granite);
        Strip(M,F,A,Z+115,133,Width,6,6,Bronze);
        Strip(M,F,A,Z+34,133,Width,4,4,Slate);
        for(int J=0;J<=12;J++)
            Strip(D,F,A+Width*(J/12.-.5),Z+18,133,3,4,97,Slate);
        for(int S:{-1,1})
        {
            Strip(M,F,A+S*Width*.5,Z+18,133,6,6,98,Slate);
            Strip(M,F,A+S*Width*.5,Z+115,69,5,132,6,Bronze);
            for(int J=1;J<5;J++) Strip(D,F,A+S*Width*.5,Z+18,J*26,3,3,97,Slate);
        }
    }
    void Floors(FVector P,int NX,int NY,int Count,const Building& B)
    {
        const double W=NX*BayWidth,D=NY*BayWidth,H=Count*CityPlan::Storey;
        auto& S=Shell[0]; auto& M=Middle[0];
        Solid(P,W,D,H+84,58);
        if (B.Style==2 || B.Style==4)
            for(int SignY:{-1,1})
                Solid(P+Up*CityPlan::Storey+East*SignY*(D*.5+68),3*BayWidth,138,H-CityPlan::Storey);
        for(int K=0;K<4;K++)
        {
            const auto F=Side(P,K,W,D);
            int Bays=K%2?NX:NY;
            Shell[1].Face(F.At(-F.Span*.5,0,0),F.U*F.Span,Up*H,
                          FColor(42*B.Style+21,110+K*26,((6-K)%4)*64));
            for(int V=0;V<4;V++) Shell[1].UV[Shell[1].UV.Num()-4+V].X=(V&1)?0.:F.Span*.01;
            for(int I=0;I<=Bays;I++)
            {
                double A=I*BayWidth-F.Span/2;
                if(!I || I==Bays || B.Style==0)
                    Strip(S,F,A,0,6,B.Style==0?14:28,26,H,B.Style==0?Zinc:B.Pier);
                else if(I%3==0) Strip(M,F,A,0,5,15,17,H,B.Pier);
            }
            for(int I=0;I<Count;I++)
            {
                double Z=I*CityPlan::Storey;
                Strip(M,F,0,Z,6,F.Span,18,B.Style==0?25:12,B.Style==0?Slate:B.Pier);
                if(B.Style!=0)
                    for(int J=0;J<Bays;J++)
                        Strip(Detail[0],F,(J+.5)*BayWidth-F.Span/2,Z+64,7,147,24,10,Limestone);
                if((B.Style==2 || B.Style==4) && K%2==1 && I>0)
                {
                    const double A=(I%3==0?-.5:.5)*BayWidth;
                    Balcony(F,A,Z,2*BayWidth);
                }
            }
            Strip(S,F,0,H-15,11,F.Span+48,28,32,B.Accent);
            Strip(S,F,0,H,0,F.Span,19,81,B.Pier);
            Strip(M,F,0,H+80,0,F.Span+28,29,6,Zinc);
        }
        S.Deck(P.X,P.Y,P.Z+H,W,D,Granite);
    }
    void MakeBuilding(const Building& B,FVector Base=Origin())
    {
        FVector C=Base+FVector(B.X,B.Y,0);
        double W=BayWidth*B.BaysX,D=BayWidth*B.BaysY;
        auto& S=Shell[0];
        Solid(C,W,D,440,78);
        S.Walls(C.X,C.Y,0,W,D,430,Dark);
        for(int I=0;I<4;I++) Store(Side(C,I,W,D),I,B);
        Box(S,C+Up*425,W+105,D+105,24,B.Pier);
        Floors(C+Up*449,B.BaysX,B.BaysY,B.Lower,B);
        C.Z=449+B.Lower*CityPlan::Storey;
        if(B.Upper)
        {
            Floors(C,B.BaysX-2,B.BaysY-2,B.Upper,B);
            C.Z+=B.Upper*CityPlan::Storey;
        }
        // Lift overrun, screened air handling units, conduits and parapets.
        Solid(C,880,780,352);
        Box(S,C-North*205,385,618,307,B.Pier);
        Box(S,C-North*205+Up*307,415,647,14,Zinc);
        for(int K:{-1,1})
        {
            FVector Q=C+North*195+East*(K*185.);
            Box(S,Q,292,246,147,Zinc);
            Box(Middle[0],Q+Up*147,224,195,8,Dark);
            for(int I=-5;I<=5;I++) Box(Middle[0],Q+North*(I*19)+Up*155,6,193,7,Zinc);
            Rod(Middle[0],Q+Up*44,Q+Up*44-North*240,32,Slate);
        }
    }
    void Leaves(FVector Tip,double Radius,int Count)
    {
        // Double-sided sprays leave the silhouette porous at street level.
        for(int I=0;I<Count;I++)
        {
            const FVector Dir=R.VRand();
            FVector Point=Tip+Dir*R.FRandRange(.08f,1.f)*Radius;
            FVector A=R.VRand()*Radius*.44,B=R.VRand()*Radius*.31;
            if(FVector::CrossProduct(A,B).SizeSquared()<1.) continue;
            const int Light=R.RandRange(0,44)+int(21*Dir.Z);
            FColor Hue(67+Light,94+Light,43+Light/2);
            auto& Batch=Middle[0];
            const int V=Batch.V.Num();
            Batch.Face(Point,A,B,Hue);
            Batch.I.Append({V,V+1,V+2,V+1,V+3,V+2});
        }
    }
    void Tree(FVector P)
    {
        FVector Base=P+Up*16;
        auto& M=Middle[0];
        const FColor Bark(76,60,47);
        Box(M,Base,144,144,35,Granite);
        Box(M,Base+Up*35,151,151,9,Limestone);
        Box(M,Base+Up*44,127,127,2,FColor(55,45,36));
        Solid(Base,150,150,248);
        Solid(Base+Up*237,350,350,395);
        const FVector Stem=Base+Up*245+North*R.FRandRange(-24.f,24.f);
        Rod(M,Base,Stem,23,Bark);
        Rod(M,Stem,Stem+Up*204,13,Bark);
        for(int J=0;J<10;J++)
        {
            double Angle=J*2.39996+P.Y;
            FVector Axis=North*FMath::Cos(Angle)+East*FMath::Sin(Angle);
            FVector Joint=Stem+Up*(J*15.);
            FVector Branch=Joint+Axis*R.FRandRange(64.f,104.f)+Up*79;
            Rod(M,Joint,Branch,9,Bark);
            for(int K=0;K<4;K++)
            {
                FVector Tip=Branch+Axis*23+R.VRand()*54+Up*(70+K*12.);
                Rod(M,Branch,Tip,4,Bark);
                Leaves(Tip,76,26);
            }
        }
        for(int K=0;K<6;K++)
            Leaves(Base+Up*53+R.VRand()*20+FVector((K%2)*70.-35,(K/2)*37.-37,0),30,16);
    }
    void Bench(FVector P,FVector N)
    {
        Frontage F{P,N,FVector(-N.Y,N.X,0),180};
        FVector Size=F.Size(185,66);
        Solid(P,Size.X,Size.Y,110);
        auto& D=Detail[0];
        for(int K:{-1,1})
        {
            Strip(D,F,K*69,16,0,9,50,39,Slate);
            Strip(D,F,K*69,49,-25,7,7,61,Slate);
            Strip(D,F,K*69,55,18,6,6,25,Zinc);
            Strip(D,F,K*69,79,0,6,49,4,Zinc);
        }
        for(int K=0;K<6;K++)
            Strip(D,F,0,56,-20+K*9,185,8,5,Wood);
        for(int K=0;K<4;K++)
            Strip(D,F,0,67+K*11,-21,185,4,9,Wood);
    }
    void Lamp(FVector P)
    {
        auto& M=Middle[0];
        Solid(P,29,29,458);
        Box(M,P+Up*16,27,27,45,Slate);
        Box(M,P+Up*60,12,12,320,Slate);
        Box(M,P+Up*379,50,50,15,Slate);
        Box(Middle[2],P+Up*394,31,31,49,Warm);
        Box(M,P+Up*443,52,52,8,Slate);
        Pool(P+Up*373,2420);
    }
    void PublicRealm()
    {
        auto& D=Detail[0];
        auto& M=Middle[0];
        for(int K=0;K<4;K++)
        {
            auto F=Side(Origin(),K,CityPlan::Sidewalk,CityPlan::Sidewalk);
            // Curb stones, drains, inspection grates and tactile corner pads.
            for(int I=-15;I<=15;I++)
                Strip(M,F,I*199,14,-10,197,20,3,FColor(170,171,164));
            for(int S:{-1,1})
            {
                Strip(D,F,S*2030,1,26,122,46,1,Dark);
                for(int J=-6;J<=6;J++) Strip(D,F,S*2030+J*9,2,26,3,42,1.5,Zinc);
                Strip(D,F,S*2720,15.4,-64,174,69,1,Bronze);
                for(int J=-7;J<=7;J++) Strip(D,F,S*2720+J*11,16.5,-64,3,65,1,FColor(220,165,75));
                Tree(F.At(S*570,-424,0));
                Bench(F.At(S*865,-413,0),F.N);
                // Timber-topped metal bollards.
                for(int J=0;J<3;J++)
                {
                    FVector P=F.At(S*(1170+J*216),-50,16);
                    Solid(P,17,17,90);
                    Box(M,P,16,16,87,Slate);
                    Box(D,P+Up*75,17,17,5,Limestone);
                    Box(D,P+Up*87,16,16,3,Wood);
                }
            }
            // Rainwater grilles on the edge of the arcade. The trim shader's
            // slab-scale mask supplies aggregate, streaks and variable wetness.
            for(int SideSign:{-1,1})
            {
                Strip(D,F,SideSign*152,15.35,-1540,17,2460,.7,Dark);
                for(int I=0;I<120;I++)
                    Strip(D,F,SideSign*152,16.1,-325-I*20,15,4,.5,Zinc);
            }
            // A contrasting path joins all entrances across the four-way court.
            Strip(M,F,0,15.25,-1550,257,3096,.3,FColor(159,151,137));
            for(int S:{-1,1})
                Strip(M,F,S*135,15.3,-1550,7,3096,.5,Slate);
            const FVector Corner=F.At(294,-2800,0);
            Tree(Corner);
            Lamp(F.At(195,-1150,0));
            Bench(F.At(-250,-2160,0),F.U);
            // Covered litter bin and service bollard at each passage mouth.
            const auto P=F.At(-207,-320,16);
            Solid(P,49,49,105);
            Box(M,P,47,47,79,Slate);
            Box(D,P+Up*79,31,31,16,Dark);
            Box(D,P+Up*95,53,53,6,Zinc);
            for(int J=-2;J<=2;J++) Strip(D,F,-207+J*8,19,-296,4,3,72,Wood);
        }
        // Centre inlay, set above the crossing paving strips.
        Box(M,Origin()+Up*16,388,388,1,Granite);
        for(int K=0;K<4;K++)
        {
            auto F=Side(Origin(),K,330,330);
            Strip(D,F,0,17.1,0,330,6,.8,Bronze);
        }
    }
    void Submit(Batch* Sections,UMaterialInterface** Materials,float Range,bool Shadow)
    {
        int Tris=0;
        for(int I=0;I<4;I++) Tris+=Sections[I].I.Num()/3;
        const int Cells=Districts::SubmitLandmark(Owner,Sections,Materials,Range,Shadow,Tris);
        UE_LOG(LogTemp,Verbose,TEXT("LUCID COURT range=%.0f cells=%d triangles=%d"),Range,Cells,Tris);
    }
};
}
void Build(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters)
{
    Kit Block(Owner,Obstacles,Shelters);
    const Building Buildings[]={
        {1480,1490,6,6,5,2,2,0,FColor(131,80,59),Bronze,TEXT("A L D E R    /    08")},
        {1510,-1460,7,6,11,5,0,3,Slate,Aqua,TEXT("N O R T H   E X C H A N G E")},
        {-1490,1440,6,6,4,0,3,2,Limestone,FColor(58,92,77),TEXT("L I N D E N    C A F E")},
        {-1470,-1490,6,7,6,1,4,5,FColor(121,88,71),Slate,TEXT("T H E    B I N D E R Y")}
    };
    for(const auto& B:Buildings) Block.MakeBuilding(B);
    Block.PublicRealm();
    Block.Submit(Block.Shell,Materials,CityPlan::Cull,true);
    Block.Submit(Block.Middle,Materials,21000,true);
    Block.Submit(Block.Detail,Materials,10500,false);
}
}

namespace Court
{
namespace
{
// Stepped glass shafts with a central lantern. The highest obstruction is
// below the 220 m flight ceiling and follows the actual stepped envelope.
void Meridian(Kit& K)
{
    const FVector C=Summit();
    auto& S=K.Shell[0]; auto& L=K.Shell[2];
    const Building Tower{0,0,13,13,0,0,0,3,Slate,Bronze,TEXT("M E R I D I A N    /    0 1")};
    constexpr double W=13*BayWidth;
    K.Solid(C,W,W,448,80);
    S.Walls(C.X,C.Y,0,W,W,430,Dark);
    for(int SideIndex=0;SideIndex<4;SideIndex++) K.Store(Side(C,SideIndex,W,W),SideIndex,Tower);
    Box(S,C+Up*425,W+110,W+110,24,Zinc);
    double Z=449;
    struct Tier { int NX,NY,Levels; };
    for(auto T:{Tier{13,13,4},Tier{11,10,19},Tier{9,8,15},Tier{7,6,9}})
    {
        const double Height=T.Levels*CityPlan::Storey;
        const FVector Floor=C+Up*Z;
        K.Floors(Floor,T.NX,T.NY,T.Levels,Tower);
        for(int I=0;I<4;I++)
        {
            auto F=Side(Floor,I,T.NX*BayWidth,T.NY*BayWidth);
            for(int Sign:{-1,1})
            {
                const double A=Sign*(F.Span*.5-48);
                Strip(S,F,A,0,26,104,49,Height,Bronze);
                Strip(L,F,A,0,52,13,4,Height,Warm);
            }
            Strip(S,F,0,Height-105,20,F.Span,55,86,Slate);
            Strip(L,F,0,Height-36,50,F.Span,6,12,Warm);
        }
        Z+=Height;
    }
    const FVector Crown=C+Up*Z;
    Box(S,Crown,972,972,1080,Slate);
    for(int N=0;N<4;N++)
    {
        const auto F=Side(Crown,N,980,980);
        for(int J=-4;J<=4;J++)
        {
            double Rise=1560.-FMath::Abs(J)*105.;
            Strip(S,F,J*109,0,16,51,62,Rise,Bronze);
            Strip(L,F,J*109,0,49,15,5,Rise,Warm);
        }
    }
    K.Solid(Crown,1100,1100,1560);
    Box(S,Crown,50,50,2340,Zinc);
    Box(L,Crown+Up*2340,54,54,35,FColor(173,36,29));
    K.Solid(Crown,68,68,2375);
    for(int I=0;I<4;I++)
    {
        auto F=Side(C,I,5100,5100);
        for(int Sign:{-1,1})
        {
            K.Tree(F.At(1250*Sign,0,0));
            K.Bench(F.At(Sign*985,0,0),F.N);
            Strip(K.Middle[0],F,Sign*820,15.2,0,8,1080,.7,Bronze);
        }
        Strip(K.Middle[0],F,0,15.3,0,1270,1070,.5,Granite);
        for(int J=-4;J<=4;J++) Strip(K.Middle[0],F,J*145,16,0,4,1060,.4,Limestone);
        K.Lamp(F.At(742,150,0));
    }
}
void ExchangeSquare(Kit& K)
{
    const FVector C=Plaza();
    K.R.Initialize(28119);
    K.MakeBuilding({-1750,1820,6,5,6,3,0,0,Limestone,Bronze,TEXT("H O T E L    V A L E")},C);
    K.MakeBuilding({-1800,-1850,5,5,2,0,3,2,Slate,Aqua,TEXT("P O R T I C O")},C);
    auto& M=K.Middle[0];
    auto& L=K.Middle[2];
    // Intersecting paths around the portal, edged with brass and recessed lights.
    for(int I=0;I<4;I++)
    {
        auto F=Side(C,I,6200,6200);
        Strip(M,F,0,15.2,-1750,710,2580,.6,Granite);
        for(int S:{-1,1})
        {
            Strip(M,F,S*344,16,-1750,7,2580,.5,Bronze);
            for(int J=0;J<8;J++) Strip(L,F,S*323,16,-600-J*320,7,94,.6,Warm);
        }
        Strip(M,F,0,14,-12,6170,24,3,Limestone);
    }
    Box(M,C+Up*15.3,924,924,1.5,Slate);
    for(int I=0;I<4;I++) Strip(M,Side(C,I,874,874),0,17,0,874,8,.7,Bronze);
    // Two sculptural brass portals frame the view from the hotel to the spire.
    for(int Sign:{-1,1})
    {
        const FVector Foot=C+East*Sign*576.;
        Box(M,Foot+Up*16,492,206,54,Slate);
        for(int J=-2;J<=2;J++)
        {
            const FVector P=Foot+North*(J*87.)+Up*70;
            const FVector Q=P+Up*(1080+J*103.)+East*(Sign*128.);
            const FVector Tip=Q+Up*225-East*(Sign*704.);
            Rod(M,P,Q,56,Bronze);
            Rod(M,Q,Tip,56,Bronze);
            Rod(L,P-North*29,Q-North*29,6,Warm);
            Rod(L,Q-North*29,Tip-North*29,6,Warm);
        }
        K.Solid(Foot+East*Sign*42.,492,320,1380);
        if(Sign==1) K.Solid(C+Up*890,492,1600,760);
        K.Pool(Foot+Up*550,1900);
        K.Tree(C-North*514+East*Sign*2360.);
        K.Tree(C-North*2150+East*Sign*628.);
        K.Lamp(C-North*650+East*Sign*810.);
        // Long tree beds, slatted seating and independent lamp pools.
        for(int RowIndex=0;RowIndex<3;RowIndex++)
        {
            auto P=C+North*(820+RowIndex*859)+East*(Sign*1740.);
            Box(M,P+Up*15.1,395,1730,35,Zinc);
            Box(M,P+Up*50.1,410,1740,9,Limestone);
            Box(M,P+Up*59.1,364,1692,3,FColor(52,70,41));
            K.Solid(P,410,1740,63);
            for(int J=-1;J<=1;J++) K.Tree(P+East*(J*625.)+Up*46);
            K.Bench(P-East*(Sign*989.),-East*Sign);
            K.Lamp(P+East*(Sign*1020.));
        }
    }
}
}
void BuildHeights(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters)
{
    for(int I=0;I<2;I++)
    {
        Kit K(Owner,Obstacles,Shelters);
        if(I==0) Meridian(K); else ExchangeSquare(K);
        K.Submit(K.Shell,Materials,I==0?160000:CityPlan::Cull,true);
        // Keep the arch and tree beds visible from the 220 m flight ceiling.
        K.Submit(K.Middle,Materials,I==1?32000:21000,true);
        K.Submit(K.Detail,Materials,10500,false);
    }
}
}

// Foundry uses the same grade, batches, lights and collision helpers.
#include "Foundry.inl"
#include "WestEnd.inl"
#include "Southbank.inl"
#include "EastMarket.inl"
#include "Transport.inl"
#include "StreetLife.inl"
