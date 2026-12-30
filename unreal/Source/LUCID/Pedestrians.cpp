#include "Pedestrians.h"
#include "StreetVisibility.h"
#include "StreetLOD.h"
#include "Survey.h"
#include "CityMotion.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
using V=FVector;
const V Z(0,0,1),X(1,0,0),Y(0,1,0);
constexpr double Tau=6.283185307179586;
constexpr int Ink=0x191d23,Charcoal=0x30343d,Sole=0xcfc6af,Brass=0xb1915f,Nickel=0x888f92;
enum Joint { Chest,Head,LThigh,RThigh,LShin,RShin,LBoot,RBoot,LArm,RArm,
             LFore,RFore,LHand,RHand,Canopy,Bones };
struct Look
{
    int Coat,Denim,Hair,Skin,Trim,Bag,Parasol;
    double Height,Width;
    int Style;
};
// Outfit codes select a parka, commuter jacket, trench or work jacket.
constexpr Look Wardrobe[]={
 {0xb54429,0x243342,0x261d1c,0xb97956,0xefd5a4,0x45332f,0x17545c,.96,.93,0},
 {0x273543,0x2b2928,0x261915,0x79452e,0x9f5834,0x97512d,0x202939,1.06,1.08,1},
 {0xb99b73,0x253244,0x473326,0xe0a382,0x7b2c33,0x542829,0x9f2934,.98,.94,2},
 {0x34534b,0x374253,0x97908a,0xc18562,0xe7a14b,0x64442e,0xd38c29,1.01,1.14,3},
 {0x32334e,0x22232d,0x241919,0xd1946a,0x83afaa,0x324946,0x97334b,.94,.91,2},
 {0xcb8228,0x253039,0x352518,0x844b34,0x273239,0x213449,0x1b3949,1.04,1.01,0},
 {0x5e2530,0x4b4443,0x17151a,0xb57350,0xe6cda5,0x392d2a,0x257779,.99,.98,1},
 {0x244253,0x252932,0x603a26,0xd29b78,0xb8603a,0x593c31,0xbc5636,1.08,1.07,3}
};
// Recurring locals keep distinct work clothes even at a distance.
struct Uniform {int Cloth,Trim,Apron,Hair;};
constexpr Uniform Workwear[]={
    {0x354861,0xe8d09a,0x1f303d,0x241915},
    {0x24493f,0xdfcda8,0x632d20,0x938577},
    {0xe6d2ae,0x942e24,0x425a6b,0x6c3823},
    {0x1f6567,0xf1e6d1,0xded6c6,0x37201a},
    {0x583c2b,0xceae73,0x243d36,0x1d1414},
    {0x283749,0x872f2b,0,0x291c19},
    {0x734127,0xf0b946,0,0x241913},
    {0x303d4c,0xefa234,0x854628,0x262329},
    {0x753932,0xf2d9a8,0,0x1c1819},
    {0xa5c7bf,0xf8eee3,0x34566b,0x382a20},
    {0x415247,0xdbb474,0x533c2c,0x9f5630},
    {0x8b5030,0xf0c991,0x4a5029,0x402619}
};
static_assert(UE_ARRAY_COUNT(Workwear)==Local::Count);
FColor Pigment(int Hex,double Shade=1.)
{
    auto Encode=[&](int C){return uint8(FMath::Clamp(255.*Shade*FMath::Pow((C&255)/255.,2.2),1.,255.));};
    return {Encode(Hex>>16),Encode(Hex>>8),Encode(Hex),255};
}
#include "ResidentAnatomy.inl"
struct Ring { double H,A,B,F=0,S=0; };
struct Skin
{
    int Tier=0;
    int Counter=-1;
    bool Fine=true;
    int JointId=Chest;
    TArray<V> Rest,Normals;
    TArray<int32> Index;
    TArray<uint8> Binding;
    TArray<FColor> Color;
    TArray<FVector2D> Finish,Fill;
    void Vertex(V P,V N,int Tint,double Shade,double Rough)
    {
        Rest.Add(P);Normals.Add(N);Binding.Add(JointId);
        // M_prop multiplies this indirect-light contribution by 24.
        Fill.Emplace((JointId==Head?.0052:.0026)*(.83+.17*N.Z),0.);
        Color.Add(Pigment(Tint,Shade)); Finish.Emplace(Rough,Rough<.3?.53:.02);
    }
    void Bridge(int Start,int Count)
    {
        for(int I=0;I<Count;I++)
        {
            int A=Start+I,B=Start+(I+1)%Count;
            Index.Append({A,A+Count,B,B,A+Count,B+Count});
        }
    }
    // Elliptic cross sections taper into shoulders, garments and shoe lasts.
    void Loft(int Tint,std::initializer_list<Ring> Rows,int Sides=14,double Rough=.72)
    {
        int N=Tier==0?Sides+4:Tier==1?Sides:Tier==2?FMath::Max(6,Sides/2):6;
        int Start=Rest.Num(),K=0;
        for(const Ring& R:Rows)
        {
            auto& A=Rows.begin()[FMath::Max(0,K-1)];
            auto& B=Rows.begin()[FMath::Min(K+1,int(Rows.size())-1)];
            for(int I=0;I<N;I++)
            {
                double a=Tau*I/N,c=cos(a),s=sin(a);
                V Along(B.F-A.F+(B.A-A.A)*c,B.S-A.S+(B.B-A.B)*s,B.H-A.H);
                V Normal=V::CrossProduct(V(-R.A*s,R.B*c,0),Along).GetSafeNormal();
                Vertex(V(R.F+R.A*c,R.S+R.B*s,R.H),Normal,Tint,
                    .91+.09*Normal.Z+.035*cos(3*a+.3*R.H),Rough);
            }
            if(K) Bridge(Start+(K-1)*N,N);
            ++K;
        }
        int End=Start+(K-1)*N;
        for(int I=1;I<N-1;I++) Index.Append({Start,Start+I,Start+I+1,End,End+I+1,End+I});
    }
    void Oval(int Tint,V C,V R,int Sides=10,double Rough=.65)
    {
        int N=Tier==0?Sides+2:Tier==1?Sides:6,M=Tier==0?8:Tier==1?6:Tier==2?4:3;
        for(int J=0;J<=M;J++)
        {
            double b=(double(J)/M-.5)*3.12;
            int Start=Rest.Num();
            for(int I=0;I<N;I++)
            {
                V D(cos(b)*cos(Tau*I/N),cos(b)*sin(Tau*I/N),sin(b));
                Vertex(C+D*R,(D/R).GetSafeNormal(),Tint,.92+.08*D.Z,Rough);
            }
            if(J) Bridge(Start-N,N);
        }
    }
    void Cord(int Tint,V A,V B,double Radius,double Rough=.59)
    {
        V Axis=(B-A).GetSafeNormal(),U,W;
        Axis.FindBestAxisVectors(U,W);
        W=V::CrossProduct(Axis,U);
        int Start=Rest.Num();
        int Count=Tier==0?6:Tier==1?5:4;
        for(V P:{A,B}) for(int I=0;I<Count;I++)
        {
            V N=U*cos(Tau*I/Count)+W*sin(Tau*I/Count);
            Vertex(P+Radius*N,N,Tint,1,Rough);
        }
        Bridge(Start,Count);
    }
#include "ResidentDetail.inl"
    void Face(const Look& L,int Id)
    {
        JointId=Head;
        if(Fine && Anatomy().Ready)
        {
            ResidentFace(L,Id);
            return;
        }
        int H=L.Hair,D=L.Skin;
        Loft(D,{{-3,4,5,3},{-1,7.2,6,2},{3,8.8,7.2,.9},{7,9.3,7.8,.2},
            {9,8.8,7.6,.4},{11,9.3,7.7,.1},{15,8.8,7.5},{19,6.4,6},{20,3,3}},20,.54);
        Loft(D,{{4,1.55,1.7,9.6},{5,1.96,1.5,10},{7,1.36,1.07,9.6},{10,.8,.8,9}},10);
        if(L.Style==0)
        {
            // Tuck the crown under the wool instead of letting the hair
            // project through the back of the cap in the follow camera.
            Oval(H,V(-3,0,10),V(7.3,8.35,7.4),16);
        }
        else
        {
            Oval(H,V(-3,0,12),V(8.2,8.6,10.4),16);
            Oval(H,V(-.6,0,17.8),V(10.5,8.8,5.54),18);
        }
        for(int S:{-1,1})
        {
            Oval(D,V(-1,S*7.69,6),V(1.76,1.18,3.19));
            Oval(H,V(-2,S*6.99,11.35),V(5,1.59,4.94));
            if(!Fine)
            {
                if(Id%3==1) Oval(0x28282c,{9.51,S*3.84,8.15},{.41,3.12,2.11},8,.18);
                continue;
            }
            Oval(0x59372d,V(8.53,S*3.45,8.04),V(.48,1.97,.65));
            Oval(0xc1ad94,V(8.77,S*3.47,8.12),V(.29,1.29,.41));
            Oval(Ink,V(9.01,S*3.37,8.12),V(.24,.51,.54));
            Cord(H,{9.,S*1.94,9.9},{7.75,S*5.58,10.26},.48);
            if(Id%3==1)
            {
                Oval(0x28282c,{9.51,S*3.84,8.15},{.41,3.12,2.11},12,.18);
                Cord(Ink,{9.5,S*6.6,8.4},{-1.,S*8.3,8.1},.25);
                Cord(Ink,{9.5,0,8.5},{9.5,S*2.,8.5},.27);
            }
            if(L.Style==2) Oval(Brass,{-1.,S*8.5,3},{.58,.58,1.51},8,.2);
        }
        if(Fine)
        {
            Oval(0x814740,{9.84,0,2.08},{.33,2.36,.48});
            Cord(0x502c29,{10,-2.,2.24},{10,2.,2.24},.11);
        }
        if(L.Style==3 || Id==1)
            Loft(H,{{-3.9,3.9,4.9,3.9},{-2.3,6.94,6.1,2.8},{.8,8.54,7.14,1.18}},16);
        Headwear(L);
    }
    void Headwear(const Look& L)
    {
        const int H=L.Hair;
        if(L.Style==0)
        {
            Loft(L.Trim,{{12,10.68,9.17},{15,11.2,9.43},{20,10,8.8},{24,6,5,-2},{25,.7,.7,-3}});
            Loft(L.Trim,{{12,11.1,9.65},{15.5,11.38,9.69}});
            if(Tier==0)
            {
                // Raised ribbing and a rolled hem on the knitted cap.
                for(int I=0;I<36;++I)
                {
                    double A=I*Tau/36.;
                    Cord(L.Trim,{11.06*cos(A),9.55*sin(A),12.15},
                         {11.26*cos(A),9.6*sin(A),15.26},.27,.91);
                }
                Loft(L.Trim,{{15.25,11.23,9.6},{15.57,11.43,9.77},{15.88,11.12,9.53}},26,.9);
                Oval(Ink,{8.7,-6.15,13.7},{1.28,1.46,1.32},10,.47);
                Cord(Sole,{9.28,-7.16,12.9},{9.82,-6.62,14.38},.28);
            }
        }
        else if(L.Style==3)
        {
            Loft(L.Coat,{{13,10.75,9.29},{18,10.58,8.84},{22,7.91,7.14},{23,2,2}});
            Oval(L.Coat,{10.4,0,13.45},{6.9,9.18,.87});
        }
        else
        {
            Oval(H,{4,-2,16.95},{6.98,7.34,4.55},14);
            if(L.Style==2)
            {
                Oval(H,{-9,0,7},{4.75,8.6,12});
                Oval(H,{-10,0,18.7},{6.,5.8,5.4});
            }
        }
    }
    void Parka(const Look& L)
    {
        // One continuous quilted shell. The zip follows the very same
        // cross sections, including the fabric bulges between stitch lines.
        const std::initializer_list<Ring> Rows={
            {-9,14.8,20.4,-1},{-7.8,15.5,20.8,-1},{3,14.9,19.4,-.6},
            {7,13.8,18.4},{8,13.16,18.3},{11.2,14.55,18.35},{14,14.21,18},
            {15,13.27,17.7},{18.7,14.72,18.43},{21.5,14.58,18.2},
            {22.5,13.53,17.9},{26.5,15.24,19.04},{29.6,15.02,19.12},
            {30.5,14.03,18.55,.2},{34.8,15.04,19.8,.28},{38,14.41,20.4},
            {39,13.34,20.2},{43,12.1,21},{46,10.3,19.38},{49,7,9}};
        Loft(L.Coat,Rows,20,.58);
        const int Zip=Rest.Num();
        for(const auto& R:Rows)
        {
            for(int J=-1;J<=1;++J)
                Vertex({R.A+R.F+(J?.11:.26),J*.54,R.H},X,J?Charcoal:Ink,1.,.52);
            const int K=Rest.Num()-6;
            if(K>=Zip) for(int J=K;J<K+2;++J)
                Index.Append({J,J+3,J+1,J+1,J+3,J+4});
        }
        for(int S:{-1,1})
        {
            Cord(Charcoal,{13.1,8.4*S,.4},{10.6,13.1*S,10.6},.49);
            Cord(L.Trim,{10.1,S*5.5,46},{14.9,S*5.78,37.2},.33);
            Cord(Brass,{14.9,S*5.78,37.2},{15.1,S*5.78,34.2},.55,.28);
            if(Tier==0)
            {
                Oval(Ink,{10.,S*5.5,46},{.73,.72,.71},6,.28);
                Cord(Nickel,{11.2,S*12.33,9.2},{11.9,S*12.22,7.4},.31,.23);
            }
        }
        Oval(Nickel,{12.5,0,42.85},{.63,.8,1.13},6,.22);
        Cord(Ink,{12.85,0,42.7},{13.9,0,39.6},.47);
        Cord(L.Trim,{13.9,0,39.6},{14.6,0,38.5},.5);
    }
    void Strap(int Tint,int S)
    {
        // A flattened, curved band wraps from the waist over the shoulder
        // and back into the pack. Tilt the band to follow the rib cage.
        const V Points[]={{-17.,13.*S,13.},{-5.,18.4*S,12.},{5.,17.75*S,14.},
            {10.8,14.2*S,18.},{12.63,12.1*S,25.},{13.21,12.*S,34.},
            {11.64,12.*S,42.},{8.7,12.*S,46.38},{1.53,12.4*S,49.61},
            {-6.9,12.15*S,48.53},{-15.,10.5*S,41.}};
        const int N=Tier==0?8:6,Last=UE_ARRAY_COUNT(Points)-1;
        for(int I=0;I<=Last;++I)
        {
            V Axis=(Points[FMath::Min(Last,I+1)]-Points[FMath::Max(0,I-1)]).GetSafeNormal();
            V Outer=V::CrossProduct(Y,Axis).GetSafeNormal();
            V Across=(Y-Outer*S*(I<3?.12:.66)*Axis.Z).GetSafeNormal();
            Outer=V::CrossProduct(Across,Axis).GetSafeNormal();
            const int Start=Rest.Num();
            const double W=I<4?1.58:2.25;
            for(int J=0;J<N;++J)
            {
                double U=cos(J*Tau/N),D=-sin(J*Tau/N);
                V P=Points[I]+Across*(U*W)+Outer*(D*.67);
                Vertex(P,(Across*(U/W)+Outer*(D/.67)).GetSafeNormal(),Tint,.89+.11*D,.81);
            }
            if(I) Bridge(Start-N,N);
        }
        if(Tier==0)
        {
            for(double H:{20.,22.3}) Cord(Charcoal,{14.22,11.*S,H},{11.95,15.6*S,H},.52,.42);
            for(int J=0;J<2;++J)
            {
                V P(J?11.95:14.22,S*(J?15.6:11.),20.);
                Cord(Charcoal,P,P+Z*2.3,.52,.42);
            }
        }
    }
    void Clothes(const Look& L)
    {
        JointId=Chest;
        int C=L.Coat;
        double Hem=L.Style==2?-18.:L.Style==0?-9.:-3.;
        Loft(L.Denim,{{-5,9,15},{5,11,16},{12,9,13}});
        Loft(L.Skin,{{43,6,6},{58,5.63,5.42,2}},12);
        if(L.Style==0 && Fine && Counter<0) Parka(L);
        else Loft(C,{{Hem,14.8,20.4,-1},{Hem+2,15.34,20.7,-1},{6,13.92,18.7,-1},
             {16,12.3,16.24},{21,12.66,16.5},{33,14.08,18.9,.6},{41,12.4,21},
             {46,10,19.38},{49,7,9}},20,L.Style==0?.43:.73);
        Loft(L.Trim,{{42,8,10,1},{47,10,12},{51,9,10,1},{52,7.6,8.66,1}});
        if(L.Style==0 && Counter<0) Oval(C,{-10,0,43},{9,16,10});
        if(Counter>=0)
        {
            WorkShirt(L,Workwear[Counter]);
            return;
        }
        if(L.Style==3)
        {
            Loft(L.Trim,{{17,12.86,17.07},{19,12.97,17.29}},18);
            Loft(Nickel,{{19,13.07,17.38},{20,13.11,17.42}},18,.32);
        }
        if(L.Style==2) Loft(L.Bag,{{12,13.84,17.84},{15,13.75,17.77}});
        if(Fine && L.Style!=0)
        {
            Cord(Charcoal,{14,0,Hem+1},{13,0,19},.42);
            Cord(Charcoal,{13,0,19},{15,0,35},.42);
            for(int S:{-1,1})
            {
                Cord(L.Style==2?L.Trim:C,{14,0,29},{8.,S*9.,47},2.07);
                Cord(Charcoal,{11.65,S*11.,4.},{8.8,S*14.3,14},.64);
            }
            for(double h:{5.,17.,26.,36.}) Oval(Nickel,{h<24?13.5:14.8,2,h},{.67,.72,.74},6,.22);
            // The seams follow the changing chest radius. A sewn patch pocket
            // and folded storm flap distinguish work jackets from overcoats.
            for(double S:{-1.,1.})
            {
                auto Weave=[&](double A,double D,double F,double T,double H){
                    return V(F+A*cos(T),S*D*sin(T),H);
                };
                for(int I=0;I<8;++I)
                {
                    auto Shoulder=[&](int K){
                        return Weave(12.64,21.28,0,.46+K*.142,41.);
                    };
                    Cord(C,Shoulder(I),Shoulder(I+1),.24,.82);
                }
                if(L.Style==1 && S<0.) continue;
                const int Flap=Rest.Num();
                for(int Row=0;Row<4;Row++) for(int K=0;K<=6;K++)
                {
                    const double T=.233+K*.095;
                    constexpr double H[]={25.7,32.8,33.2,35.1};
                    const double Add=Row==2?1.05:.58;
                    V P=Weave((Row?14.:13.22)+Add,(Row?18.9:17.6)+Add,Row?.61:.37,T,H[Row]);
                    Vertex(P,V(cos(T),.77*S*sin(T),.05).GetSafeNormal(),C,
                        Row==1?.54:Row==2?.78:.96,.8);
                    if(Row && K)
                    {
                        const int I=Flap+Row*7+K;
                        if(S>0.) Index.Append({I-8,I-1,I,I-8,I,I-7});
                        else Index.Append({I-8,I,I-1,I-8,I-7,I});
                    }
                }
                Oval(L.Style==3?Brass:Nickel,Rest[Flap+17]+X*.18,{.49,.54,.55},6,.22);
            }
        }
        if(L.Style==0 || L.Style==3)
        {
            Loft(L.Bag,{{9,4,10,-16},{12,7.2,14,-17},{32,8,14,-17},{43,6,12,-15},{45,3,9,-14}});
            Oval(L.Bag,{-23,0,21},{4,12,9});
            if(Tier==0)
            {
                // The rear pocket, zipper tape, grab loop and reflective
                // strip face the follow camera. Attach all to the torso.
                Loft(L.Bag,{{14,2,8,-23.5},{15,3.8,10,-23.5},
                    {26,3.9,10,-23},{28,3.4,9,-22.7}},18,.8);
                Cord(Charcoal,{-18,-4,43},{-17,-3,49},1.);
                Cord(Charcoal,{-17,-3,49},{-17,3,49},1.);
                Cord(Charcoal,{-17,3,49},{-18,4,43},1.);
                for(int I=-5;I<5;++I)
                {
                    auto Seam=[](int J,double H)
                    {
                        double A=J*.217;
                        return V(-23.4-3.9*cos(A),10.*sin(A),H);
                    };
                    Cord(Ink,Seam(I,25.7),Seam(I+1,25.7),.41);
                    if(FMath::Abs(I+.5)<3.1) Cord(0xd3cbb5,Seam(I,18.4),Seam(I+1,18.4),.64,.23);
                }
                Cord(Nickel,{-25.97,7.4,25.9},{-26.32,7.14,23.1},.38,.21);
                Cord(L.Trim,{-26.32,7.14,23.1},{-26.52,6.71,21.4},.46);
                for(int S:{-1,1})
                {
                    Cord(Charcoal,{-24.7,5.*S,31},{-23.47,8.*S,36},.45);
                    Cord(Charcoal,{-23.47,8.*S,36},{-19.8,8.*S,42},.45);
                    Cord(Charcoal,{-18.4,13.8*S,14},{-20.3,13.*S,29},1.18);
                    Cord(Nickel,{-18.89,13.67*S,18},{-19.36,13.6*S,21.5},1.39,.26);
                }
            }
            for(int S:{-1,1})
            {
                if(Fine && L.Style==0)
                {
                    Strap(L.Bag,S);
                    continue;
                }
                Cord(L.Bag,{-16,S*10.,36},{0,S*13.,47},2.4);
                Cord(L.Bag,{0,S*13.,47},{10,S*14.,38},2.4);
                Cord(L.Bag,{10,S*14.,38},{9,S*13.,19},2.25);
                if(Fine) Cord(Nickel,{-26,S*7.,22},{-26,S*7.,26},.55,.23);
            }
        }
        else
        {
            Cord(L.Bag,{7,14,45},{15,0,28},1.85);
            Cord(L.Bag,{15,0,28},{9,-17,7},1.85);
            Cord(L.Bag,{-1,13,47},{-13,-15,8},1.85);
            Loft(L.Bag,{{-7,9,4,-3,-19},{-5,13,5,-3,-19},{11,13,5,-3,-19},{13,11,4,-3,-19}});
            Cord(Brass,{-12,-24,6},{6,-24,6},.52,.27);
        }
    }
    void Limbs(const Look& L)
    {
        for(int J=0;J<2;J++)
        {
            JointId=LThigh+J;
            Loft(L.Denim,{{-46,5.65,6.4},{-42,7.41,7.07},{-34,7.6,7.36,-.41},
                {-18,9.13,8.71,-1},{-6,10.86,9.25,-1.23},{2,10,9}});
            JointId=LShin+J;
            Loft(L.Denim,{{-45,5.9,6.57},{-43,6.91,6.78},{-41,6.47,6.37,.83},
                {-38,6.44,6.14,-.54},{-21,6.12,6.3,-1},{-12,7.71,6.91,-.94},
                {-5,7.26,6.84},{1,7.44,7.19},{5,6.12,6.44}});
            JointId=LBoot+J;
            Loft(L.Style==1?Ink:Sole,{{-9,13.1,5.28,5.9},{-8.2,14.07,5.91,6.1},{-6,14.02,5.94,6.1}});
            Loft(L.Style==1?L.Bag:Charcoal,{{-6,13.86,5.86,6},{-3.29,13.16,5.74,5.85},
                {-1,9.96,5.37,2.87},{3,6.7,5.34},{5,5.62,4.9}},14,.41);
            if(Fine) for(int I=0;I<3;I++) Cord(L.Style==1?Ink:Sole,{6.+2*I,-3,2.-I},{6.+2*I,3,2.-I},.37);
            JointId=LArm+J;
            Loft(L.Coat,{{-32,5.9,5.94},{-28,6.74,6.65},{-12,7.43,7.04},{-3,8.02,7.58},
                {2,7.25,6.6},{6,4.91,4.28},{7,.8,.8}},12);
            if(L.Style==3)
                Loft(L.Trim,{{-18,7.52,7.22},{-15,7.63,7.36}},12,.37);
            JointId=LFore+J;
            Loft(L.Coat,{{-26,4.39,4.7},{-24,5.18,5.18},{-20,5.71,5.33},{-8,6.2,6.22},
                {-3,6.61,6.76},{2,6.33,6.1},{5,4.45,4.19},{6,1,1}},12);
            Loft(L.Style==3?L.Trim:Charcoal,{{-27,4.54,4.8},{-24,5.23,5.29}});
            if(Fine)
            {
                Loft(L.Coat,{{-24.75,5.31,5.37},{-24.16,5.44,5.46},{-23.93,5.27,5.35}},14,.85);
                Cord(L.Coat,{0,J?5.18:-5.18,-23.9},{-.37,J?6.4:-6.4,-7.5},.26,.82);
                if(Tier==0) for(int K=0;K<2;++K)
                    Oval(Nickel,{.74,J?5.48+.2*K:-5.48-.2*K,-22.53+K*1.72},{.5,.31,.47},6,.24);
            }
            JointId=LHand+J;
            if(Fine && Anatomy().Ready)
            {
                ResidentHand(L,J);
                continue;
            }
            Oval(L.Skin,{0,0,-3},{4.12,2.84,6.58});
            if(Fine)
            {
                Oval(L.Skin,{3.,J?-2.:2.,-3},{1.76,1.42,3.99},7);
                for(int I=0;I<4;I++) Oval(L.Skin,{-2.78+I*1.83,0,-8},{1.02,1.71,3.92-.38*I},6);
            }
        }
    }
    void Umbrella(int Tint)
    {
        JointId=Canopy;
        Cord(Nickel,{0,0,-12},{0,0,87},.73,.22);
        if(Tier<3) Cord(Ink,{0,0,-12},{0,0,3},1.78);
        const int Steps=Fine?4:Tier==2?2:1;
        const int Stride=2*(Steps+1);
        for(int I=0;I<8;I++)
        {
            auto Point=[I](double U,double T){
                double A=(I+U)*Tau/8, Radius=T*(62.-3.4*sin(U*PI));
                return V(Radius*cos(A),Radius*sin(A),86.-19.*T*T-2.55*T*sin(U*PI));
            };
            for(int J=0;J<=Steps;J++)
            {
                int Start=Rest.Num();
                for(int K=0;K<=Steps;K++)
                {
                    V P=Point(double(K)/Steps,FMath::Max(.01,double(J)/Steps));
                    V N=V(P.X,P.Y,90).GetSafeNormal();
                    Vertex(P,N,Tint,1.-.09*(I%2),.39);
                    Vertex(P-Z*.35,-N,Tint,.46,.74);
                    if(J && K)
                    {
                        int A=Start+2*K;
                        int B=A-Stride;
                        Index.Append({B-2,B,A,B-2,A,A-2,B-1,A+1,B+1,B-1,A-1,A+1});
                    }
                }
            }
            if(Fine)
            {
                // Keep each panel's rows contiguous. Inserting ribs between
                // rows would connect the next triangles to the rib vertices.
                for(int J=1;J<=Steps;J++)
                    Cord(Charcoal,Point(0,(J-1)*.25)-Z,Point(0,J*.25)-Z,.46);
                Cord(Charcoal,{0,0,60},Point(0,.6)-Z,.47);
                for(int J=0;J<4;J++) Cord(Tint,Point(J*.25,1),Point((J+1)*.25,1),.62);
            }
        }
        if(Fine) Oval(Ink,{0,0,86},{1.65,1.65,2.83});
    }
    // Keep the articulated joints, garment lengths and recognisable accessories
    // when the person occupies only a few dozen pixels, including seated poses.
    void Silhouette(const Look& L)
    {
        JointId=Chest;
        const double Hem=L.Style==2?-18.:L.Style==0?-9.:-3.;
        Loft(L.Coat,{{Hem,15,21,-1},{16,13,17},{40,14,22},{49,9,14}});
        Loft(L.Trim,{{46,9,10},{53,9,9}});
        if(Counter>=0 && Workwear[Counter].Apron)
            Loft(Workwear[Counter].Apron,{{-13,9,16,6},{16,10,14,5},{36,7,10,8}});
        else if(Counter>=0) Loft(L.Trim,{{12,13,17},{15,13,17}});
        else if(L.Style==0 || L.Style==3)
            Loft(L.Bag,{{10,6,12,-17},{25,9,14,-18},{44,6,11,-15}});
        else
            Loft(L.Bag,{{-7,10,4,-3,-19},{13,11,5,-3,-19}});
        JointId=Head;
        Loft(L.Skin,{{-4,6,6,2},{7,10,8},{16,8,7}});
        Loft(L.Hair,{{2,5,7,-5},{16,9,9,-2},{21,6,7}});
        if(L.Style==0 || L.Style==3)
            Loft(L.Style==0?L.Trim:L.Coat,{{12,11,10},{19,11,9},{24,5,5,-2}});
        else if(L.Style==2) Oval(L.Hair,{-9,0,9},{5,9,13});
        for(int J=0;J<2;++J)
        {
            JointId=LThigh+J;
            Loft(L.Denim,{{-46,7,7},{-13,10,9},{3,10,9}});
            JointId=LShin+J;
            Loft(L.Denim,{{-45,6,7},{-20,6,6},{4,8,7}});
            JointId=LBoot+J;
            Loft(Charcoal,{{-9,14,6,6},{-4,14,6,6},{4,6,5}});
            JointId=LArm+J;
            Loft(L.Coat,{{-32,7,6},{-4,8,8},{6,5,5}});
            JointId=LFore+J;
            Loft(L.Coat,{{-27,5,5},{-5,7,7},{4,6,6}});
            JointId=LHand+J;
            Loft(L.Skin,{{-10,3,2},{1,4,3}});
        }
    }
    void Build(const Look& L,int Id,int Detail,bool HasRainGear)
    {
        Tier=Detail;
        Fine=Tier<=1;
        if(Tier==3) Silhouette(L);
        else { Clothes(L); Face(L,Id); Limbs(L); }
        if(HasRainGear) Umbrella(L.Parasol);
        for(int32 I:Index) checkSlow(Rest.IsValidIndex(I));
    }
    void Apply(UProceduralMeshComponent* Mesh,const FTransform* Rig,bool Rebuild,
               TArray<V>& Pos,TArray<V>& Out,double Blink=0.,double Speech=0.) const
    {
        Pos.SetNumUninitialized(Rest.Num(),EAllowShrinking::No);
        Out.SetNumUninitialized(Rest.Num(),EAllowShrinking::No);
        for(int I=0;I<Rest.Num();I++)
        {
            const auto& T=Rig[Binding[I]];
            Pos[I]=T.TransformPosition(Rest[I]);
            Out[I]=T.TransformVectorNoScale(Normals[I]);
            // Follow the advancing thigh at the lower coat hem.
            if(Binding[I]==Chest && Rest[I].Z<-4.)
            {
                const int Side=Rest[I].Y>0?RThigh:LThigh;
                const double Reach=Rig[Side].TransformVectorNoScale(-Z).X;
                Pos[I].X+=Reach*(-4.-Rest[I].Z)*.79;
            }
        }
        if((Blink>0. || Speech>0.) && !ExpressionWeights.IsEmpty())
        {
            const V Lid=Rig[Head].TransformVectorNoScale(V(.18,0,-.85)*Blink);
            const V Chin=Rig[Head].TransformVectorNoScale(V(-.09,0,-.47)*Speech);
            for(auto W:ExpressionWeights) Pos[W.Index]+=Lid*W.Lid+Chin*W.Jaw;
            if(Blink>0.)
            {
                V Inward=Rig[Head].TransformVectorNoScale(-X*.71*Blink);
                for(int I=EyesBegin;I<EyesEnd;++I) Pos[I]+=Inward;
            }
        }
        if(Rebuild) Mesh->CreateMeshSection(0,Pos,Index,Out,{},Finish,Fill,{},Color,{},false);
        else Mesh->UpdateMeshSection(0,Pos,Out,{},{},{});
    }
};
#include "PlayerRig.inl"

// Keep the knee or elbow on the selected side of the limb when the
// camera turns or the moving foot passes the hip.
V SolveLimb(V Root,V& End,V Pole,double Upper,double Lower)
{
    V Dir=(End-Root).GetSafeNormal();
    double Length=FMath::Clamp(V::Distance(End,Root),FMath::Abs(Upper-Lower)+1.,Upper+Lower-.1);
    End=Root+Length*Dir;
    double X0=(Length*Length+Upper*Upper-Lower*Lower)/(2.*Length);
    V Bend=V::VectorPlaneProject(Pole,Dir).GetSafeNormal();
    return Root+Dir*X0+Bend*FMath::Sqrt(FMath::Max(0.,Upper*Upper-X0*X0));
}
constexpr int Slots=24;
// Each contact uses three quads. Topology only changes when the visible
// population changes, even when walkers swap render slots or change pose.
void WriteContacts(UProceduralMeshComponent* Mesh,int Section,const TArray<V>& Positions,
                   const TArray<FColor>& Weights)
{
    const auto* Existing=Mesh->GetProcMeshSection(Section);
    if(Existing && Existing->ProcVertexBuffer.Num()==Positions.Num())
    {
        Mesh->UpdateMeshSection(Section,Positions,{},{},Weights,{});
        return;
    }
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    UV.Reserve(Positions.Num());
    Indices.Reserve(Positions.Num()/4*6);
    for(int I=0;I<Positions.Num();I+=4)
    {
        UV.Append({{0,0},{1,0},{0,1},{1,1}});
        Indices.Append({I,I+2,I+1,I+1,I+2,I+3});
    }
    Mesh->CreateMeshSection(Section,Positions,Indices,{},UV,Weights,{},false);
}
bool BaySafe(V P)
{
    auto Offset=[](double C){return FMath::Abs(C-8000.*FMath::RoundToDouble(C/8000.));};
    return FMath::Min(Offset(P.X-CityPlan::NorthOffset),Offset(P.Y))>=956.;
}
}
#include "Footpaths.inl"

// A template is built once per worn outfit and level. Skinning runs serially
// on the game thread and the procedural mesh copies both output arrays.
struct FPedestrians::WardrobeCache
{
    static constexpr int Looks=UE_ARRAY_COUNT(Wardrobe);
    TUniquePtr<Skin> Shapes[Looks*2+1+Local::Count][4];
    TArray<V> Pos,Out;

    const Skin* Get(int Id,int Level,bool RainGear,bool Player,int Counter=-1)
    {
        const int Key=Player?Looks*2:Counter>=0?Looks*2+1+Counter:Id+(RainGear?Looks:0);
        auto& Item=Shapes[Key][Level];
        if(!Item)
        {
            constexpr Look Outfit{0xa44522,0x1c2733,0x201915,0xaa7155,0xf3bc52,0x1d3039,0,1.,1.,0};
            Item=MakeUnique<Skin>();
            Look Style=Player?Outfit:Wardrobe[Id];
            if(Counter>=0)
            {
                Item->Counter=Counter;
                Style.Coat=Workwear[Counter].Cloth;
                Style.Trim=Workwear[Counter].Trim;
                Style.Hair=Workwear[Counter].Hair;
            }
            Item->Build(Style,Id,Level,RainGear);
        }
        return Item.Get();
    }
};

struct FPedestrians::Person
{
    UProceduralMeshComponent* Mesh=nullptr;
    TUniquePtr<PlayerRig> Player;
    double FloorDelta[2]={};
    struct Plant { V Anchor=V::ZeroVector; double Yaw=0; bool Held=false; };
    Plant Support[2];
    double Lead=0,Landing=0,Reach=0,Attention=0,Cheer=0;
    const Skin* Shape=nullptr;
    TSharedPtr<Neighborhood> Map;
    TArray<Neighborhood::Edge> Path;
    FRandomStream Rng;
    int Slot=0,Id=0,Level=-1,Node=-1,Goal=-1,Box=-1,Partner=-1,Ride=-1;
    double Run=0,Air=0;
    double Time=0,Pause=0,Blend=0,Phase=0,Accum=0,Open=0,SeatBlend=0,Heading=0,Speed=0;
    bool RainGear=false,Seeking=false,WaitBus=false,Boarding=false,Joined=false;
    V Position=V::ZeroVector;
    ASurveyWalker* Host=nullptr;
    void Hide()
    {
        if(Mesh->IsVisible()) Mesh->SetVisibility(false,true);
        Level=-1;
    }
    TArray<V> Patch;
    TArray<FColor> Weight;
    void Contact(const FTransform* Rig)
    {
        Patch.Reset(12); Weight.Reset(12);
        for(int K=0;K<3;K++)
        {
            V Foot=K?Rig[LBoot+K-1].GetTranslation():V::ZeroVector;
            const double Floor=K?FloorDelta[K-1]:0.;
            double Strength=K?156.*FMath::Clamp(1.-(Foot.Z-9.-Floor)/11.,0.,1.):85.;
            for(int J=0;J<4;J++)
            {
                Patch.Emplace(Foot.X+(K?5.:0.)+(J&1?1.:-1.)*(K?25.:61.),
                    Foot.Y+(J&2?1.:-1.)*(K?12.:35.),.8+Floor);
                Weight.Emplace(uint8(Strength),0,0,255);
            }
        }
        // The player can jump, enter a vehicle or hide independently.
        if(Slot<0 && Mesh->GetMaterial(1)) WriteContacts(Mesh,1,Patch,Weight);
    }
    void Animate(WardrobeCache& Cache,float Dt=0)
    {
        FTransform Rig[Bones];
        const double a=Tau*Phase;
        double idle=sin(Time*1.73+Id);
        V hip(0,1.52*sin(a)*Blend+idle*(1-Blend),96.-Blend*(3.6+1.65*cos(2*a)));
        if(Player)
        {
            // Raise the hip over the planted leg, then lower it during
            // double support. Keep the stride aligned with ground speed.
            const double Lower=FMath::Lerp(2.4+2.65*cos(2*a),4.2+2.4*cos(2*a-1.9),Run);
            hip.Z=96.-Lower*Blend+.22*idle*(1.-Blend);
        }
        const bool Pivot=Player && Host->PivotTurn.Active();
        double Turn=0.;
        if(Pivot)
        {
            const auto& Action=Host->PivotTurn;
            Turn=sin(PI*Action.Progress())*FMath::Sign(Action.Arc);
            hip.Z-=3.5*FMath::Abs(Turn);
            hip.Y-=2.6*sin(Action.Progress()*Action.Beats()*Tau)*FMath::Sign(Action.Arc);
        }
        hip.Z-=Landing*6.;
        hip.Z+=Cheer*2.7;
        // The local +X axis faces out from the bench. Slide the hips back
        // onto the slats while the feet remain below the knees.
        hip=FMath::Lerp(hip,V(-12,0,46./Wardrobe[Id].Height+7.),SeatBlend);
        FQuat torso=FRotator(-2.-3*Blend-10*Run+idle*.6-6.*Landing,5.1*Blend*cos(a)+Turn*17.+Lead*.23,1.44*sin(a)+Turn*3.).Quaternion();
        Rig[Chest]=FTransform(torso,hip);
        V neck=Rig[Chest].TransformPosition({2,0,56});
        const double LookAround=4*sin(Time*.69)+17*(1.-Blend)*sin(Time*1.17);
        Rig[Head]=FTransform(FRotator(-1.6+1.37*sin(2*a)*Blend+Attention*(1.4-4.*Reach),
            LookAround*(1.-.91*Attention)+Turn*27.+Lead,idle*1.55),neck);
        for(int J=0;J<2;J++)
        {
            double S=J?1.:-1.;
            // Foot moves backwards at ground speed for half the cycle,
            // then swings forwards. Solve the two leg lengths at the knee.
            double u=FMath::Frac(Phase+.5*J);
            double v=(u-.5)*2.;
            double stride=u<.5?30.-120.*u:-30.*cos(v*PI);
            double lift=u<.5?0.:9.*FMath::Square(sin(PI*v));
            // Shorter stance and a longer airborne recovery at a run.
            double sprint=u<.30?35.-70.*u/.30:-35.*cos((u-.30)*PI/.70);
            stride=FMath::Lerp(stride,sprint,Run);
            lift=FMath::Lerp(lift,u<.30?0.:29.*FMath::Square(sin(PI*(u-.30)/.70)),Run);
            V foot(stride*Blend+(1.-Blend)*S*5.,S*9.6,9+lift*Blend);
            foot=FMath::Lerp(foot,V(S*21.,S*11.,S>0?37.:22.),Air);
            foot=FMath::Lerp(foot,V(32.,S*11.,9.),SeatBlend);
            double ToeYaw=S*4.;
            if(Player)
            {
                const FTransform& World=Mesh->GetComponentTransform();
                auto& Record=Support[J];
                if(Pivot)
                {
                    double Up=0;
                    double Arc=Host->PivotTurn.BootYaw(J?1:-1,Up)-Host->FootYaw;
                    foot=FRotator(0,Arc,0).RotateVector({S*5.,S*9.6,9.+Up});
                    ToeYaw+=Arc;
                    Record.Held=false;
                }
                else
                {
                    // The contact interval shortens from a walk to a sprint.
                    // Capture world space once and release early if an abrupt
                    // direction change would pull a foot across the other leg.
                    double Hold=.5-.20*Run;
                    if(Air>0 || Blend<.82 || u>=Hold || Dt<=0) Record.Held=false;
                    else if(!Record.Held)
                    {
                        Record.Anchor=World.TransformPosition(foot);
                        Record.Yaw=Host->FootYaw;
                        Record.Held=true;
                    }
                    if(Record.Held)
                    {
                        V Local=World.InverseTransformPosition(Record.Anchor);
                        double Error=V::Dist2D(Local,foot);
                        double Strength=(1.-FMath::SmoothStep(8.,25.,Error))*
                            (1.-FMath::SmoothStep(Hold-.075,Hold,u));
                        foot.X=FMath::Lerp(foot.X,Local.X,Strength);
                        foot.Y=FMath::Lerp(foot.Y,Local.Y,Strength);
                        ToeYaw+=Strength*FMath::Clamp(FRotator::NormalizeAxis(Record.Yaw-Host->FootYaw),-28.,28.);
                    }
                }
                const double Offset=Host->ActiveGround(World.TransformPosition(foot))-Host->ActiveGround(World.GetLocation());
                const double Target=FMath::Clamp(Offset,-18.,18.)*(1.-Air);
                FloorDelta[J]=Dt>0?FMath::FInterpTo(FloorDelta[J],Target,Dt,23.):Target;
                foot.Z+=FloorDelta[J];
            }
            V root=hip+Y*S*9.;
            V leg=foot-root;
            V bend=V::VectorPlaneProject(X,leg.GetSafeNormal()).GetSafeNormal();
            const double Segment=Player?FMath::Lerp(43.85,45.,FMath::Max(Air,Run)):45.;
            V knee=(foot+root)*.5+bend*sqrt(FMath::Max(0.,Segment*Segment-leg.SizeSquared()*.25));
            Rig[LThigh+J]=FTransform(FQuat::FindBetweenNormals(-Z,(knee-root).GetSafeNormal()),root);
            Rig[LShin+J]=FTransform(FQuat::FindBetweenNormals(-Z,(foot-knee).GetSafeNormal()),knee);
            Rig[LBoot+J]=FTransform(FRotator(-lift*1.15*Blend,ToeYaw,0),foot);
            V shoulder=Rig[Chest].TransformPosition({0.,S*19.4,40.2});
            double swing=Blend*cos(a)*S+Turn*S*.43;
            V elbow=shoulder+V(9.8*swing-4.,S*5.1,-29.+1.5*swing*swing);
            V wrist=elbow+V(8+9.7*swing,S*.82,-25.+5.*swing);
            double action=FMath::Max(Run,Air);
            if(Player)
            {
                const double Upper=FMath::Lerp(.34*swing-.12,.74*swing-.34,action);
                const double Lower=Upper+FMath::Lerp(.42,1.38+.12*swing,action);
                elbow=shoulder+V(28.6*sin(Upper),S*5.2,-28.6*cos(Upper));
                wrist=elbow+V(24.6*sin(Lower),S*FMath::Lerp(2.35,-4.2-2.1*swing,action),-24.6*cos(Lower));
            }
            else
            {
                elbow=FMath::Lerp(elbow,shoulder+V(20*swing-6.,S*6.,-23.+5*swing*swing),action);
                wrist=FMath::Lerp(wrist,elbow+V(22.-5.*swing*swing,-S*6.,9.+17.*swing),action);
            }
            elbow=FMath::Lerp(elbow,shoulder+V(4,S*3.,-29),SeatBlend);
            wrist=FMath::Lerp(wrist,shoulder+V(27,-S*9.,-34),SeatBlend);
            if(Reach>0 && J)
            {
                elbow=FMath::Lerp(elbow,shoulder+V(8,5.,-27),Reach);
                wrist=FMath::Lerp(wrist,shoulder+V(31,-7.,-21),Reach);
            }
            if(Cheer>0 && !(J && RainGear && Open>.1))
            {
                // A fist pump for a goal. Keep an open umbrella steady.
                const double Lift=Cheer*(J && Slot!=9?.34:1.);
                V Raise=V(10.,S*11.,23.).GetSafeNormal();
                elbow=shoulder+FMath::Lerp(elbow-shoulder,Raise*29.,Lift).GetSafeNormal()*29.;
                wrist=elbow+FMath::Lerp(V(4.,S,-25.),V(9.,-S*6.,23.),Lift).GetSafeNormal()*25.;
            }
            if(J && RainGear)
            {
                elbow=FMath::Lerp(elbow,shoulder+V(2,7,-29),Open);
                wrist=FMath::Lerp(wrist,shoulder+V(26,1,-20),Open);
                // Open upward from a furled umbrella alongside the wrist.
                V grip=wrist+V(2,0,-4);
                double t=FMath::SmoothStep(.35,1.,Open);
                double pitch=-172.*(1.-FMath::SmoothStep(0.,.42,Open))-2.*sin(Time*1.35);
                Rig[Canopy]=FTransform(FRotator(pitch,0,-8*t).Quaternion(),grip,V(.073+.927*t,.073+.927*t,.8+.2*t));
            }
            Rig[LArm+J]=FTransform(FQuat::FindBetweenNormals(-Z,(elbow-shoulder).GetSafeNormal()),shoulder);
            Rig[LFore+J]=FTransform(FQuat::FindBetweenNormals(-Z,(wrist-elbow).GetSafeNormal()),elbow);
            if(Player)
            {
                const auto Hand=FQuat::Slerp(FQuat::Identity,Rig[LFore+J].GetRotation(),.80);
                Rig[LHand+J]=FTransform(Hand,wrist);
            }
            else
            {
                const FQuat Hand=FRotator(12+Open*J*60,0,0).Quaternion();
                const double Follow=J && RainGear?0.:.61+.28*Reach*J;
                Rig[LHand+J]=FTransform(FQuat::Slerp(Hand,Rig[LFore+J].GetRotation(),Follow),wrist);
            }
        }
        if(Player) Player->Pose(Rig,Level);
        else
        {
            const Skin* Next=Cache.Get(Id,Level,RainGear,Slot<0,Slot>=Slots?Slot-Slots:-1);
            const double Cycle=FMath::Fmod(Time+Slot*.83+21.,3.17+.12*(Id%6));
            const double Blink=Level==0?1.-FMath::SmoothStep(.015,.109,FMath::Abs(Cycle-.135)):0.;
            const double Speech=Attention*Reach*(.53+.47*sin(23.*Time));
            Next->Apply(Mesh,Rig,Next!=Shape,Cache.Pos,Cache.Out,Blink,Speech);
            Shape=Next;
        }
        Contact(Rig);
    }
    void Render(double Dt,V Eye,WardrobeCache& Cache)
    {
        if(!Map || Ride>=0) {Hide();return;}
        const Look& L=Wardrobe[Id];
        // The standing target is just clear of the collision volume.
        // Ease backwards over the seat, keeping the feet on the apron.
        V location=Position+Y*(77.*SeatBlend*Roads::Facing(Map->Station));
        location.Z=Host->ActiveGround(location)+1.;
        const double d=V::DistSquared(Eye+Host->ViewOffset,location+Z*(88.*L.Height));
        if(d>FMath::Square(Level<0?6000.:6300.))
        {
            Hide();
            return;
        }
        const int Detail=StreetLOD::Person(StreetLOD::Coverage(Host->ViewPixels,176.*L.Height,d),Level);
        if(!Mesh->IsVisible()) Mesh->SetVisibility(true);
        Mesh->SetWorldLocationAndRotation(location,FRotator(0,Heading,0));
        Accum+=Dt;
        if(Level==Detail)
        {
            constexpr double Periods[]={0.,1./45.,1./20.,1./10.};
            if(Accum<Periods[Detail]) return;
            // Position, crossing logic and gait phase already advanced. Keep
            // a low-rate pose for distant shadows while the body is hidden.
            if(Accum<.25 && !StreetVisibility::NeedsPose(*Mesh,d)) return;
        }
        Accum=0;
        Level=Detail;
        Animate(Cache);
    }
};
FPedestrians::FPedestrians(ASurveyWalker* Walker)
{
    FString Path=FPaths::GetPath(Walker->GetWorld()->GetPackage()->GetName())/TEXT("Materials/M_prop.M_prop");
    auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path);
    if(!Material) return;
    auto* Shadow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pedestrians/M_Contact.M_Contact"));
    Host=Walker;
    Patterns=MakeShared<WardrobeCache>();
    if(Shadow)
    {
        Ground=NewObject<UProceduralMeshComponent>(Walker);
        Ground->SetAbsolute(true,true,true);
        Ground->SetCanEverAffectNavigation(false);
        Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ground->SetCastShadow(false);
        Ground->SetMaterial(0,Shadow);
        Ground->SetVisibility(false);
        Ground->RegisterComponent();
    }
    for(int I=-1;I<Slots+Local::Count;I++)
    {
        auto P=MakeShared<Person>();
        P->Host=Walker;
        P->Slot=I;
        P->Mesh=NewObject<UProceduralMeshComponent>(Walker);
        P->Mesh->SetAbsolute(true,true,true);
        P->Mesh->SetCanEverAffectNavigation(false);
        P->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        P->Mesh->SetMaterial(0,Material);
        if(I<0 && Shadow) P->Mesh->SetMaterial(1,Shadow);

        P->Mesh->SetVisibility(false);
        P->Mesh->RegisterComponent();
        if(I<0)
        {
            Hero=P;
            P->Player=MakeUnique<PlayerRig>();
            if(!P->Player->Init(Walker,P->Mesh))
            {
                P->Player.Reset();
                UE_LOG(LogTemp,Warning,TEXT("LUCID SURVEYOR unavailable, using procedural outfit"));
            }
            else P->Mesh->SetCastShadow(false);
        }
        else if(I<Slots) Cast.Add(P);
        else
        {
            const int K=I-Slots;
            P->Id=Local::Doors[K].Look;
            const auto& L=Wardrobe[P->Id];
            P->Mesh->SetWorldScale3D(V(L.Height,L.Width,L.Height));
            P->Heading=Local::Normal(K).Rotation().Yaw;
            P->Time=K*2.74;
            Keepers.Add(P);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("LUCID PEDESTRIANS cast=%d"),Cast.Num());
}
#include "BoardingPose.inl"
#include "KickPose.inl"

void FPedestrians::Avatar(bool Show,V P,double Yaw,double Distance,bool Airborne,float Dt)
{
    if(!Hero) return;
    Person& H=*Hero;
    if(!Show) { H.Hide(); return; }
    H.Id=1;
    const double DistSq=(Host->ViewOffset-Z*88.).SizeSquared();
    const double ScreenHeight=StreetLOD::Coverage(Host->ViewPixels,176.,DistSq);
    H.Level=H.Player?StreetLOD::Player(ScreenHeight,H.Level):StreetLOD::Person(ScreenHeight,H.Level);
    double Pace=Distance/FMath::Max(.001f,Dt);
    if(!H.Mesh->IsVisible() || Dt<=0)
    {
        H.Blend=H.Run=H.Air=H.Lead=H.Landing=0;
        for(auto& Foot:H.Support) Foot.Held=false;
    }
    const double Look=FMath::Clamp(FRotator::NormalizeAxis(Host->GetControlRotation().Yaw-Yaw),-36.,36.);
    H.Lead=FMath::FInterpTo(H.Lead,Host->PivotTurn.Active()?0.:Look*(1.-.72*H.Blend),Dt,8.);
    if(!Airborne && H.Air>.8 && H.Landing<=0) H.Landing=1.;
    H.Landing=FMath::Max(0.,H.Landing-5.*Dt);
    H.Time+=Dt;
    H.Blend=FMath::FInterpConstantTo(H.Blend,FMath::Clamp(Pace/125.,0.,1.),Dt,7.);
    H.Run=FMath::FInterpTo(H.Run,FMath::SmoothStep(170.,465.,Pace),Dt,10.);
    H.Air=FMath::FInterpConstantTo(H.Air,Airborne?1.:0.,Dt,9.);
    if(!Airborne) H.Phase=FMath::Frac(H.Phase+Distance/(120.+113.*H.Run));
    H.Mesh->SetWorldLocationAndRotation(P+Z,FRotator(0,Yaw,0));
    if(Host->WillowGame.Game.Active()) {Kick();return;}
    if(H.Player) H.Player->Wet(Host->Surface.Fabric);
    H.Animate(*Patterns,Dt);
    if(H.Mesh->GetMaterial(1)) H.Mesh->SetMeshSectionVisible(1,!Airborne);
    if(!H.Mesh->IsVisible()) H.Mesh->SetVisibility(true,true);
}
bool FPedestrians::InPath(V P,V Forward,double Length,double Width) const
{
    for(const auto& Worker:Keepers)
    {
        if(!Worker->Map) continue;
        V D=Worker->Position-P;
        if(FMath::Abs(D|Forward)<Length+29 && FMath::Abs(D.X*Forward.Y-D.Y*Forward.X)<Width+29)
            return true;
    }
    for(const auto& Ped:Cast)
    {
        if(!Ped->Map || Ped->Ride>=0) continue;
        V D=Ped->Position-P;
        if(FMath::Abs(D|Forward)<Length+29 && FMath::Abs(D.X*Forward.Y-D.Y*Forward.X)<Width+29)
            return true;
    }
    return false;
}
void FPedestrians::Populate(FVector Eye)
{
    using namespace Roads;
    auto Snap=[](double D){return FMath::Clamp(FMath::RoundToInt(D/CityPlan::Pitch),-Extent,Extent);};
    Node A{Snap(Eye.X-CityPlan::NorthOffset),Snap(Eye.Y)};
    for(int Id=0;Id<StopCount;++Id)
    {
        const auto AccessPoint=StopAccess(Id,0);
        if(V::DistSquared2D(Eye,V(AccessPoint.X,AccessPoint.Y,0))<FMath::Square(6150.))
            A=StopNode(Id);
    }
    // The Lantern Quay arrival is on a pier west of the transit stop.
    if(Southbank::InDistrict(Eye.X,Eye.Y) && Eye.Y>=3000 && Eye.Y<=23000) A=Hubs[3];
    if(Area && Area->Junction.Index()==A.Index()) return;
    if(Area && StationAt(A)<0 && V::DistSquared2D(Eye,Area->Origin)<FMath::Square(7160.)) return;
    Area=MakeShared<Neighborhood>(Host,A);
    UE_LOG(LogTemp,Display,TEXT("LUCID PAVEMENT %d,%d cast=%d points=%d storefronts=%d cover=%d crossing=%d seat=%d queue=%d"),
        A.I,A.J,Area->Capacity,Area->Nodes.Num(),Area->Fronts.Num(),Area->Refuges.Num(),
        Area->First,Area->Seat,Area->Queue);
}

void FPedestrians::Move(Person& P,double Dt,float Rain,FVector Eye)
{
    auto& G=*P.Map;
    auto& Traffic=*Host->Motion;
    const int Zone=G.Station%Roads::HubCount;
    const bool AtStop=G.Station>=0 && G.Seat>=0 && G.Queue>=0 && G.Platform>=0;
    const bool Regular=AtStop && P.Slot==0;
    const bool Passenger=AtStop && (P.Slot==1 || P.Slot==2);
    const bool Visitor=P.Slot>=7 && P.Slot<=9 && G.Exhibit[0]>=0 && PrintArcade::Showing(Clock.Hour);
    const auto& Match=Host->WillowGame.Game;
    const bool Event=Match.Active()?Match.Lights:Willow::UnderLights(Clock.Hour);
    const int Watch=P.Slot>=7 && P.Slot<=9 && Event?G.PitchRail[P.Slot-7]:-1;
    auto Aim=[&](double Yaw){P.Heading+=FMath::Clamp(FRotator::NormalizeAxis(Yaw-P.Heading),-Dt*210.,Dt*210.);};
    auto Plan=[&](int Destination,bool Cover=false)
    {
        P.Path=G.Route(P.Node,Destination,Cover);
        P.Goal=P.Path.IsEmpty()?P.Node:P.Path[0].To;
        return !P.Path.IsEmpty();
    };
    auto Choose=[&]()
    {
        for(int I=0;I<8;I++)
        {
            const auto& Options=G.Fronts.Num() && P.Rng.FRand()<(Scheduled?.09+.46*Clock.Shops()+.26*Clock.Late():.48)?G.Fronts:G.Shops;
            if(Options.Num() && Plan(Options[P.Rng.RandRange(0,Options.Num()-1)])) return;
        }
        auto& Links=G.Nodes[P.Node].Links;
        if(Links.Num()) Plan(Links[P.Rng.RandRange(0,Links.Num()-1)].To);
    };
    P.Time+=Dt;
    P.Pause=FMath::Max(0.,P.Pause-Dt);
    bool Sitting=Regular && P.Node==G.Seat && P.Path.IsEmpty() && P.Pause>.6;
    P.SeatBlend=FMath::FInterpConstantTo(P.SeatBlend,Sitting?1.:0.,Dt,1.9);
    if(Sitting) Aim(-90.*Roads::Facing(G.Station));
    bool Dry=G.Nodes[P.Node].Covered;
    if(P.RainGear)
    {
        V Head=P.Position+Z*(Host->ActiveGround(P.Position)+155.);
        Dry=Host->Sheltered(Head);
    }
    P.Open=FMath::FInterpConstantTo(P.Open,Rain>.33f && !Dry?1.:0.,Dt,1.07);
    auto Advance=[&](V Target,bool Crossing)
    {
        V Dir=Target-P.Position;
        double Remaining=Dir.Size2D();
        if(Remaining<.6) {P.Position=Target;return true;}
        Dir/=Remaining;
        double Pace=1.;
        if(P.Box>=0)
        {
            // Keep right and converge on the sidewalk node at the far curb.
            V Axis=(Target-G.Nodes[P.Node].P).GetSafeNormal();
            V Right(-Axis.Y,Axis.X,0);
            double Along=(Target-P.Position).Dot(Axis);
            if(Along>160.)
                Dir=(Axis*100.+Right*(48.+(Target-P.Position).Dot(Right))).GetSafeNormal();
            for(const auto& Q:Cast)
            {
                if(Q.Get()==&P || Q->Box!=P.Box || Q->Path.IsEmpty() ||
                   !Q->Map->Nodes[Q->Path.Last().To].P.Equals(Target,1.)) continue;
                double Gap=(Q->Position-P.Position).Dot(Axis);
                if(Gap>0.) Pace=FMath::Min(Pace,FMath::Clamp((Gap-62.)/70.,.05,1.));
            }
        }
        Aim(Dir.Rotation().Yaw);
        if(!Crossing && !P.Boarding)
        {
            V Side(-Dir.Y,Dir.X,0);
            double Avoid=0;
            auto Steer=[&](V Q,double Gap)
            {
                V D=Q-P.Position;
                double Ahead=D.Dot(Dir), Offset=D.Dot(Side);
                if(Ahead<=0 || Ahead>Gap*1.9 || FMath::Abs(Offset)>=Gap) return;
                double Sign=FMath::Abs(Offset)<8.?1.:Offset>0?-1.:1.;
                Avoid=Sign*FMath::Max(FMath::Abs(Avoid),.76);
                Pace=FMath::Min(Pace,FMath::Clamp((Ahead-Gap*.48)/Gap,.12,1.));
            };
            if(!Host->bDroneMode) Steer(Eye,86);
            for(auto& Q:Cast)
                if(Q.Get()!=&P && Q->Map && Q->Ride<0 && Q->SeatBlend<.2)
                    Steer(Q->Position,P.Open>.6 && Q->Open>.6?119.:65.);
            for(auto& Keeper:Keepers) if(Keeper->Map) Steer(Keeper->Position,69.);
            if(Avoid && Remaining>75.)
            {
                V Detour=(Dir+Side*Avoid).GetSafeNormal();
                V Probe=P.Position+Detour*43.;
                if(!Host->StaticBlocked(Probe) && BaySafe(Probe))
                    Dir=Detour;
            }
        }
        P.Blend=FMath::FInterpConstantTo(P.Blend,Pace,Dt,3.2);
        double Step=FMath::Min(Remaining,P.Speed*P.Blend*Dt);
        V Next=P.Position+Dir*Step;
        if(!Crossing && !P.Boarding && Host->StaticBlocked(Next))
        {
            // Rejoin the validated segment after stepping around somebody.
            V Back=G.Nodes[P.Node].P;
            V Line=(Target-Back).GetSafeNormal();
            V Nearest=Back+Line*FMath::Max(0.,(P.Position-Back).Dot(Line)-32.);
            Next=P.Position+(Nearest-P.Position).GetSafeNormal()*Step;
            if(Host->StaticBlocked(Next)) return false;
        }
        P.Position=Next;
        P.Phase=FMath::Frac(P.Phase+Step/(120.*Wardrobe[P.Id].Height));
        return false;
    };
    if(Passenger)
    {
        const auto& Bus=Traffic.Service(Zone,0);
        V Door=G.StopPoint(3149,635);
        if(P.Ride>=0)
        {
            if(Bus.WaitingAt(G.Station) && Bus.Trips>P.Ride && Bus.Dwell>1.)
            {
                Traffic.HoldBus(G.Station);
                P.Ride=-1;P.Node=G.Queue;P.Position=G.StopPoint(2812,650);
                P.Boarding=true;P.WaitBus=false;
                ++Alighted;
            }
            else return;
        }
        if(P.Boarding)
        {
            Traffic.HoldBus(G.Station);
            if(P.WaitBus && Advance(Door,true))
            {
                P.Ride=Bus.Trips;P.Boarding=P.WaitBus=false; ++Boarded;
            }
            else if(!P.WaitBus && Advance(G.Nodes[G.Queue].P,true))
            {
                P.Boarding=false;P.Pause=1.;P.Joined=true;
            }
            return;
        }
        if(P.WaitBus && P.Path.IsEmpty())
        {
            Aim(-90.*Roads::Facing(G.Station));
            if(Bus.WaitingAt(G.Station) && Bus.Dwell>1.6)
            {
                Traffic.HoldBus(G.Station);
                P.Boarding=true;
            }
            else P.Blend=FMath::Max(0.,P.Blend-Dt*4.);
            return;
        }
    }
    P.Cheer=0.;
    if(Watch>=0 && P.Node==Watch && P.Path.IsEmpty())
    {
        const bool Live=Match.Phase==Willow::Stage::Flight;
        const auto Target=Live?Match.Shot.P:Match.Active()?Willow::Spots[Match.Index]:Willow::Spots[0];
        Aim((FWillowMatch::World(Target)-P.Position).Rotation().Yaw);
        P.Blend=FMath::Max(0.,P.Blend-3.*Dt);
        P.Attention=1.;
        if(Live && Match.Shot.Goal)
        {
            const double T=Match.Shot.Age-Match.Shot.ScoredAt-.09*(P.Slot-6);
            P.Cheer=FMath::SmoothStep(0.,.18,T)*(1.-FMath::SmoothStep(.34,.66,T));
        }
        return;
    }
    if(P.Slot>=7 && P.Slot<=9) P.Attention=0.;
    if(P.Pause>0 || P.SeatBlend>0)
    {
        if(int FrameId=G.Display(P.Node);FrameId>=0)
            Aim(PrintArcade::Wall(FrameId)*90.+29.+4.*sin(P.Time*1.2));
        P.Blend=FMath::Max(0.,P.Blend-3.*Dt);
        return;
    }
    Person* Partner=P.Partner>=0?Cast[P.Partner].Get():nullptr;
    if(Partner && Partner->Map!=P.Map) Partner=nullptr;
    if(P.Path.IsEmpty())
    {
        if(Regular)
        {
            if(P.Node==G.Seat) Plan(G.Platform);
            else Plan(G.Seat);
        }
        else if(Passenger && !P.Joined)
        {
            if(Plan(G.Queue) || P.Node==G.Queue) P.WaitBus=true;
            else Choose();
        }
        else if(Watch>=0)
        {
            if(!Plan(Watch)) Choose();
        }
        else if(Visitor)
        {
            // Draw from the ordinary crowd. Each viewer takes an unoccupied
            // spot, stays a while, then walks to another print. Let an
            // existing crossing or shelter break finish when the show starts.
            const int At=G.Display(P.Node);
            const int Next=At<0?P.Slot-7:(At+1)%4;
            for(int I=0;I<4;I++)
            {
                int Target=G.Exhibit[(Next+I)%4];
                if(Target<0 || P.Node==Target) continue;
                bool Free=true;
                for(auto& Other:Cast) if(Other.Get()!=&P && Other->Map==P.Map &&
                    (Other->Goal==Target || (Other->Node==Target && Other->Path.IsEmpty())))
                    {Free=false;break;}
                if(Free && Plan(Target)) break;
            }
            if(P.Path.IsEmpty()) {P.Pause=2.;P.Blend=0.;}
        }
        else if(Partner && P.Slot>Partner->Slot && Partner->Goal!=P.Node)
            Plan(Partner->Goal);
        else if(Rain>.59f && !P.RainGear && !Dry && !Passenger && !Partner &&
                P.Rng.FRand()<.73f && Plan(-1,true)) P.Seeking=true;
        else
        {
            if(Partner && P.Slot>Partner->Slot) {P.Blend=0;return;}
            Choose();
            P.Joined=false;
        }
    }
    if(P.Path.IsEmpty()) return;
    auto Edge=P.Path.Last();
    if(Edge.Crossing>=0)
    {
        if(P.Box<0)
        {
            bool Clear=Traffic.CanEnter(Edge.Crossing);
            if(Clear)
                for(const auto& Q:Cast)
                    if(Q->Box==Edge.Crossing && V::DistSquared2D(Q->Position,P.Position)<12100.)
                    { Clear=false;break; }
            if(!Clear)
            {
                Aim((G.Nodes[Edge.To].P-P.Position).Rotation().Yaw);
                P.Blend=FMath::Max(0.,P.Blend-Dt*4.);
                return;
            }
            P.Box=Edge.Crossing;
        }
        Traffic.AddCrosser(P.Position,P.Box);
    }
    else if(Partner && P.Slot<Partner->Slot && V::Dist2D(P.Position,Partner->Position)>410.)
    {
        P.Blend=0;
        Aim((Partner->Position-P.Position).Rotation().Yaw);
        return;
    }
    if(!Advance(G.Nodes[Edge.To].P,P.Box>=0)) return;
    if(P.Box>=0) {++Crossings;P.Box=-1;}
    P.Node=Edge.To; P.Path.Pop();
    if(!P.Path.IsEmpty()) return;
    P.Pause=P.Rng.FRandRange(1.1f,4.3f);
    if(Visitor && G.Display(P.Node)>=0) P.Pause=P.Rng.FRandRange(7.5f,13.5f);
    if(P.Seeking) { P.Seeking=false;P.Pause=12.;++Sheltered; }
    if(Regular && P.Node==G.Seat) {P.Pause=19.;++Seated;}
    if(Passenger && P.Joined) {P.Joined=false;P.Pause=9.;}
}

void FPedestrians::UpdateShops(double Dt,V Eye)
{
    for(int I=0;I<Keepers.Num();I++)
    {
        auto& P=*Keepers[I];
        const auto& Round=Host->Shops;
        if(!Round.Ready[I] || V::DistSquared2D(Round.Clerk[I],Eye)>FMath::Square(6750.) ||
            !Host->ShopOpen(I))
        {
            if(P.Map) {P.Hide();P.Map.Reset();}
            continue;
        }
        P.Map=Area;
        P.Position=Round.Clerk[I];
        P.Time+=Dt;
        double Normal=Local::Normal(I).Rotation().Yaw;
        V Delta=Eye-P.Position;
        const double Distance=Delta.Size2D();
        const bool Speaking=Round.Chat==I;
        const double Angle=FRotator::NormalizeAxis(Delta.Rotation().Yaw-Normal);
        const double Face=Speaking?Angle:FMath::Clamp(Angle,-73.,73.)*
            (1.-FMath::SmoothStep(250.,680.,Distance));
        P.Heading=FMath::FixedTurn(P.Heading,Normal+Face*.75,Dt*218.);
        P.Lead=FMath::FInterpTo(P.Lead,Face*.25,Dt,6.);
        P.Attention=FMath::FInterpTo(P.Attention,Speaking?1.:0.,Dt,10.);
        P.Reach=FMath::FInterpTo(P.Reach,Round.Selected==I?FMath::Sin(Round.Gesture*UE_PI):0.f,Dt,11.);
        P.Render(Dt,Eye,*Patterns);
    }
}
double FPedestrians::EyeHeight(int LookId)
{
    return Wardrobe[LookId].Height*160.;
}
void FPedestrians::Tick(float Dt,float Rain,FVector Eye)
{
    if(!Host || !Host->Motion) return;
    Populate(Eye);
    double Step=FMath::Min(.12f,Dt);
    UpdateShops(Step,Eye);
    int Capacity=Area->Capacity;
    if(Scheduled)
    {
        int Zone=CityPlan::District(Area->Origin.X,Area->Origin.Y);
        Capacity=FMath::Max(7,FMath::RoundToInt(Capacity*Clock.Activity(Zone)*(1.-.14*Rain)));
        if(Capacity==12) Capacity=11;
    }
    // The indoor show keeps its three local visitor slots even on a rainy
    // evening, when the ordinary outdoor pool shrinks to seven walkers.
    const bool Football=Host->WillowGame.Game.Active()?Host->WillowGame.Game.Lights:Willow::UnderLights(Clock.Hour);
    if((Area->Exhibit[0]>=0 && PrintArcade::Showing(Clock.Hour)) ||
        (Area->PitchRail[0]>=0 && Football))
        Capacity=FMath::Max(10,Capacity);
    for(auto& Item:Cast)
    {
        Person& P=*Item;
        // Retire extra walkers only at a destination, never mid-crossing.
        if(P.Map==Area && P.Slot>=Capacity && P.Path.IsEmpty() && P.Box<0 && !P.Boarding)
        {
            P.Hide(); P.Map.Reset();
        }
        if(!P.Map && (P.Slot>=Capacity || Area->Shops.IsEmpty())) continue;
        if(P.Map!=Area && (!P.Map || (P.Box<0 && !P.Boarding &&
            (P.Ride>=0 || V::Dist2D(P.Position,Eye)>6100.))))
        {
            auto* Body=P.Mesh;
            int I=P.Slot;
            P.Hide();
            P=Person{};
            P.Host=Host;P.Mesh=Body;P.Slot=I;
            auto& G=*Area;
            if(I>=Capacity || G.Shops.IsEmpty()) continue;
            P.Map=Area;
            P.Rng.Initialize(1703+G.Junction.Index()*47+I*173);
            P.Id=(I+G.Junction.Index())%UE_ARRAY_COUNT(Wardrobe);
            P.Speed=I==3?86.:P.Rng.FRandRange(105.f,149.f);
            P.Time=P.Rng.FRandRange(0.f,31.f); P.Phase=P.Rng.FRand();
            P.RainGear=I>=5 && I%3==2;
            Body->SetWorldScale3D(V(Wardrobe[P.Id].Height,Wardrobe[P.Id].Width,Wardrobe[P.Id].Height));
            bool Stop=G.Station>=0 && G.Queue>=0 && G.Seat>=0 && G.Platform>=0;
            if(Stop && I==0) { P.Node=G.Seat;P.Heading=-90*Roads::Facing(G.Station);P.Pause=16.;P.SeatBlend=1.; ++Seated; }
            else if(Stop && I==1) {P.Node=G.Queue;P.WaitBus=true;}
            else if(Stop && I==2)
            {
                // A passenger already on board steps down at the rear door.
                P.Node=G.Queue;P.Ride=Host->Motion->Service(G.Station%Roads::HubCount,0).Trips;
                if(Host->Motion->Service(G.Station%Roads::HubCount,0).WaitingAt(G.Station))
                {
                    P.Ride=-1;P.Boarding=true;++Alighted;
                }
                P.Joined=true;
            }
            else if(I==3 && G.First>=0)
            {
                P.Node=G.First;P.Goal=G.Across; P.Path.Add({G.Across,G.Junction.Index()});
            }
            else if(I>=7 && I<=9 && Football && G.PitchRail[I-7]>=0 &&
                    V::DistSquared2D(Eye,G.Nodes[G.PitchRail[I-7]].P)>FMath::Square(570.))
            {
                P.Node=P.Goal=G.PitchRail[I-7];
                P.Heading=(FWillowMatch::World(Willow::Spots[0])-G.Nodes[P.Node].P).Rotation().Yaw;
            }
            else if(I>=7 && I<=9 && PrintArcade::Showing(Clock.Hour) && G.Exhibit[I-7]>=0 &&
                    V::DistSquared2D(Eye,G.Nodes[G.Exhibit[I-7]].P)>FMath::Square(570.))
            {
                P.Node=P.Goal=G.Exhibit[I-7];
                P.Pause=P.Rng.FRandRange(6.f,12.f);
                P.Heading=PrintArcade::Wall(I-7)*90.+29.;
            }
            else
            {
                const auto& Source=I%2==0 && G.Fronts.Num()?G.Fronts:G.Shops;
                for(int K=0;K<30;K++)
                {
                    P.Node=Source[P.Rng.RandRange(0,Source.Num()-1)];
                    V Candidate=G.Nodes[P.Node].P;
                    if(V::DistSquared2D(Candidate,Eye)<22500.) continue;
                    bool Taken=false;
                    for(auto& Other:Cast)
                        if(Other.Get()!=&P && Other->Map && V::DistSquared2D(Other->Position,Candidate)<20000.) Taken=true;
                    if(!Taken && V::DistSquared2D(Candidate,Eye)<FMath::Square(5600.)) break;
                }
            }
            P.Position=G.Nodes[P.Node].P;
            if(P.Boarding) P.Position=G.StopPoint(2812,650);
            if(I==6 || I==12)
            {
                auto& Lead=*Cast[I-1];
                if(Lead.Map==Area)
                {
                    for(auto E:G.Nodes[Lead.Node].Links)
                    {
                        if(E.Crossing>=0) continue;
                        V D=G.Nodes[E.To].P-Lead.Position;
                        if(D.Size2D()<95) continue;
                        Lead.Partner=I;P.Partner=I-1;
                        P.Node=Lead.Node;P.Position=Lead.Position+D.GetSafeNormal()*92.;
                        P.Speed=Lead.Speed+14;P.RainGear=Lead.RainGear=false;
                        P.Path.Add({P.Node,-1});
                        break;
                    }
                }
            }
            P.Open=P.RainGear && Rain>.33f && !G.Nodes[P.Node].Covered?1.:0.;
        }
        if(!P.Map) continue;
        Move(P,Step,Rain,Eye);
        P.Render(Step,Eye,*Patterns);
    }
    UpdateContacts();
}
void FPedestrians::UpdateContacts()
{
    if(!Ground) return;
    ContactVertices.Reset(Slots*12);
    ContactWeights.Reset(Slots*12);
    auto Contact=[&](const Person& P)
    {
        if(P.Level<0 || !P.Mesh->IsVisible()) return;
        // Poses update at different rates. Apply the current world transform
        // every frame to keep the cached feet attached to the moving body.
        const FTransform& World=P.Mesh->GetComponentTransform();
        for(const V& Point:P.Patch) ContactVertices.Add(World.TransformPosition(Point));
        ContactWeights.Append(P.Weight);
    };
    for(const auto& Item:Cast) Contact(*Item);
    for(const auto& Item:Keepers) Contact(*Item);
    const bool Visible=!ContactVertices.IsEmpty();
    if(Visible) WriteContacts(Ground,0,ContactVertices,ContactWeights);
    if(Ground->IsVisible()!=Visible) Ground->SetVisibility(Visible);
}
int FPedestrians::PitchSpectators(bool Cheering) const
{
    int Total=0;
    for(const auto& P:Cast)
        if(P->Slot>=7 && P->Slot<=9 && P->Map && P->Node>=0 &&
           P->Node==P->Map->PitchRail[P->Slot-7] && P->Path.IsEmpty() &&
           P->Mesh->IsVisible() && (!Cheering || P->Cheer>.43)) ++Total;
    return Total;
}
int FPedestrians::GalleryViewers() const
{
    int Total=0;
    for(const auto& P:Cast)
        if(P->Map && P->Map->Display(P->Node)>=0 && P->Pause>0. &&
           P->Path.IsEmpty() && P->Mesh->IsVisible()) ++Total;
    return Total;
}
void FPedestrians::Report() const
{
    int Visible=0,Groups=0,Levels[4]{},Triangles=0,Workers=0;
    for(auto& P:Cast)
    {
        Visible+=P->Mesh->IsVisible();
        if(P->Level>=0 && P->Shape)
        {
            ++Levels[P->Level];
            Triangles+=P->Shape->Index.Num()/3;
        }
        Groups+=P->Partner>P->Slot;
    }
    for(const auto& P:Keepers) if(P->Level>=0 && P->Shape && P->Mesh->IsVisible())
    {
        ++Workers;
        ++Levels[P->Level];
        Triangles+=P->Shape->Index.Num()/3;
    }
    int HeroTriangles=0;
    if(Hero && Hero->Level>=0)
        HeroTriangles=Hero->Player?Hero->Player->Triangles[Hero->Level]:Hero->Shape->Index.Num()/3;
    UE_LOG(LogTemp,Display,TEXT("LUCID LOD player=%d playerTris=%d people=%d/%d/%d/%d crowdTris=%d"),
           Hero?Hero->Level:-1,HeroTriangles,
           Levels[0],Levels[1],Levels[2],Levels[3],Triangles);
    UE_LOG(LogTemp,Display,TEXT("LUCID ROUTINES visible=%d pairs=%d crossed=%d seated=%d boarded=%d alighted=%d sheltered=%d galleryViewers=%d keepers=%d"),
        Visible,Groups,Crossings,Seated,Boarded,Alighted,Sheltered,GalleryViewers(),Workers);
}
