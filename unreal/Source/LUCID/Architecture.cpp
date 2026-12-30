#include "Architecture.h"
#include "CourtKit.h"
#include "DistrictBatch.h"
#include "CitySurfaceComponent.h"
#include "StreetPattern.h"
#include "PrintArcade.h"
#include "ShopRounds.h"
#include "Tasks/Task.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"

namespace Architecture
{
using Districts::Batch;
using V=FVector;
using C=FColor;
const V X(1,0,0),Y(0,1,0),Z(0,0,1);
const C Iron(42,51,56),Slate(69,80,91),Bronze(145,110,73),Sand(186,163,130),
    Chalk(196,192,176),Warm(105,74,40),Cool(55,85,101),Terra(144,70,51),Patina(57,104,99);
const C Stone[]={Chalk,Sand,C(153,137,120),C(173,167,151),C(127,128,119)};
const C Fabric[]={C(39,73,62),C(102,44,40),C(34,54,71),C(138,86,40),C(67,74,79)};
struct Tower {uint8 Floors,Style;};
constexpr Tower Towers[][4]={
#include "OriginalRoofs.inl"
};
static_assert(UE_ARRAY_COUNT(Towers)==144);

bool Superseded(const FString& Name)
{
    if(!Name.StartsWith(TEXT("SM_facade_")) && !Name.StartsWith(TEXT("SM_trim_")) &&
       !Name.StartsWith(TEXT("SM_lamps_"))) return false;
    FString Tag=Name.Right(3);
    if(!Tag.IsNumeric()) return false;
    int K=FCString::Atoi(*Tag);
    return Replace(7-K%32,K/32-8);
}
bool Ordinary(int I,int J)
{
    return CityPlan::Reserve(I,J)==CityPlan::Use::Standard &&
        !(I==Court::Row && J==Court::Column) && !(I==0 && J==-9);
}
V Axis(int K)
{
    switch(K&3){case 0:return X;case 1:return Y;case 2:return -X;default:return -Y;}
}
double Grade(V P) {return P.X*.00055+P.Y*.002;}
void Tri(Batch& B,V A,V D,V E,C Color)
{
    int K=B.V.Num();
    V U=(D-A).GetSafeNormal(),N=V::CrossProduct(D-A,E-A).GetSafeNormal();
    V Side=V::CrossProduct(N,U);
    for(V P:{A,D,E})
    {
        B.V.Add(P+Grade(P)*Z);
        B.UV.Emplace((P-A).Dot(U)*.01,(P-A).Dot(Side)*.01);
        B.C.Add(Color);B.T.Emplace(U,false);B.N.Add(N);
    }
    B.I.Append({K,K+2,K+1});
}
// Front edges run counterclockwise. N points out onto the street.
struct Edge
{
    V P,U,N;
    double Length;
    V At(double Along,double Out,double Up) const {return P+Along*U+Out*N+Up*Z;}
    void Plate(Batch& B,double A,double D,double H,double W,double Rise,C Color) const
    { B.Face(At(A-W*.5,D,H),U*W,Z*Rise,Color); }
    // An open back is hidden by the elevation. The underside matters at street level.
    void Ledge(Batch& B,double A,double D,double H,double W,double Depth,double Rise,C Color) const
    {
        V Q=At(A-W*.5,D,H),Span=U*W,R=Depth*N,Up=Z*Rise;
        B.Face(Q+R,Span,Up,Color);
        B.Face(Q+R+Up,Span,-R,Color);
        B.Face(Q,Span,R,Color);
        B.Face(Q,R,Up,Color);
        B.Face(Q+R+Span,-R,Up,Color);
    }
};
Edge Side(V Center,V Normal,double W,double D)
{
    V U(-Normal.Y,Normal.X,0);
    return {Center+Normal*(D*.5)-U*(W*.5),U,Normal,W};
}

#include "StreetFront.inl"

struct Plot
{
    int I,J,Zone;
    uint32 Seed;
    V Center;
    Batch *Main;
    Batch& S;
    TArray<FBox>* Cover;
    TArray<FBox>* Collision;
    bool Close() const {return Main==nullptr;}
    Plot(int A,int B,Batch* Parts,Batch& Trim,TArray<FBox>* Roofs=nullptr,TArray<FBox>* Boxes=nullptr)
        :I(A),J(B),Zone(CityPlan::District(CityPlan::North(A),CityPlan::East(B))),
        Seed(StreetPattern::PlotSeed(A,B)),
        Center(CityPlan::North(A),CityPlan::East(B),0),Main(Parts),S(Trim),Cover(Roofs),Collision(Boxes){}
    int Pick(int Key,int Count) const {return StreetPattern::Mix(Seed+uint32(Key)*0x9e3779b9u)%Count;}
    void Guard(V CenterPt,double W,double D,double H,bool Shelter=false)
    {
        if(Close()) return;
        CenterPt.Z+=Grade(CenterPt);
        V Half(W*.5,D*.5,0);
        Collision->Emplace(CenterPt-Half-Z*5,CenterPt+Half+Z*(H+5));
        if(Shelter) Cover->Emplace(CenterPt-Half-Z*420,CenterPt+Half);
    }
    void Box(V O,double W,double D,double H,C Color)
    {
        S.Walls(O.X,O.Y,O.Z,W,D,H,Color);
        S.Deck(O.X,O.Y,O.Z+H,W,D,Color);
    }
    void Window(V P,V Span,int Floors,int Bays,int Style,int Finish,int Face)
    {
        Batch& F=Main[1];
        // Green selects one material finish for the whole volume, blue varies
        // room occupancy by face. Alpha encodes the real width per window.
        int Pitch=FMath::Clamp(FMath::RoundToInt(Span.Size()*255./(Bays*500.)),1,254);
        F.Face(P,Span,Z*(345.*Floors),C(Style*42+20,2+Pick(Finish,250),Pick(Face,240),Pitch));
        // A fractional last bay would sever a lit window on the corner.
        for(int K=0;K<4;K++) F.UV[F.UV.Num()-4+K].X=((K&1)?Bays:0)*26.75/9.;
    }
    // Inner soffit, recessed spandrel and outer stone arch. Follows the
    // opening width so neighbouring narrow shops need no special mesh.
    void Arch(const Edge& E,double A,double W,C Paint)
    {
        auto Curve=[&](int K,double D,double H)
        {
            double T=UE_DOUBLE_PI*K/24.;
            return E.At(A-(W*.5-28)*cos(T),D,219+90*sin(T)+H);
        };
        for(int K=0;K<12;K++)
        {
            V L=Curve(K,48,0),R=Curve(K+1,48,0);
            S.Face(L,R-L,Z*15,Paint);
            S.Face(L-E.N*24,R-L,E.N*24,Iron);
            V P=L-E.N*19,Q=R-E.N*19;
            V T=P+Z*(324+E.P.Z-P.Z),U=Q+Z*(324+E.P.Z-Q.Z);
            Tri(S,P,Q,U,Paint);Tri(S,P,U,T,Paint);
        }
        for(int K:{-1,1}) E.Ledge(S,A+K*(W*.5-22),21,204,44,35,21,Paint);
        E.Ledge(S,A,37,294,32,18,36,Chalk);
    }
#include "PrintArcade.inl"
    void Street(int K)
    {
        const bool Shed=Zone==2;
        const bool Retail=Zone==0 || Zone==3;
        int Code=11+K*73,Count=StreetPattern::Bays(I,J,K);
        Edge E=Side(Center,Axis(K),StreetPattern::WallLength,StreetPattern::WallLength);
        const StreetFront Front{E,StreetPattern::Side(I,J,K),Local::DoorOn(I,J,K)>=0};
        const bool Market=I==StreetPattern::MarketRow && J==StreetPattern::MarketColumn;
        const int Passage=Market?PrintArcade::Bay(K):-1;
        const double Opening=E.Length*.5+(K==0?PrintArcade::Offset:-PrintArcade::Offset);
        double W=E.Length/Count;
        // The shell is still present when near-field trim is culled. Cut the
        // wall here so the door can sit behind the street plane at every LOD.
        constexpr double HalfDoor=101., Head=263.;
        const double CenterA=(Count/2+.5)*W;
        const double Depth=StreetPattern::DoorInset(I,J,K);
        const double DoorD=4.-Depth;
        if(!Close())
        {
            const C Wall=Zone==2?Slate:Stone[Pick(7,5)];
            const double Left=CenterA-HalfDoor,Right=CenterA+HalfDoor;
            auto Panel=[&](double L,double R){
                auto Span=[&](double Start,double Stop){
                    S.Face(E.At(Start,0,0),E.U*(Stop-Start),Z*410,Wall);
                };
                if(Passage>=0 && L<Opening && Opening<R)
                {
                    Span(L,Opening-PrintArcade::Door);
                    Span(Opening+PrintArcade::Door,R);
                    E.Plate(S,Opening,0,314.,2.*PrintArcade::Door,96.,Wall);
                }
                else Span(L,R);
            };
            Panel(0,Left);
            Panel(Right,E.Length);
            E.Plate(S,CenterA,0,Head,2*HalfDoor,410-Head,Wall);
        }
        C Pier=Zone==1?Slate:Stone[Pick(K+8,5)];
        bool Arcade=(Zone==3 || Zone==4 || Zone==0) && Pick(Code+9,3)==0;
        // Interior indices in Interiors.png correspond to each business in
        // Wayfinding. Panels sharing a wall never repeat a business name.
        constexpr int Rooms[]={0,1,2,3,4,5,6,3,7,3,3,1};
        constexpr int Neighbourhood[]={7,5,2,10,4,8};
        constexpr int Offices[]={3,9,0,2,7,10};
        int First=Pick(Code+3,12);
        for(int B=0;B<Count;B++)
        {
            int Key=Code+B*19;
            double A=(B+.5)*W;
            bool Entry=B==Count/2;
            if(B==Passage)
            {
                GalleryDoor(E,A,Opening,W);
                continue;
            }
            double D=Entry?4:10+Pick(Key,10);
            const double Leaf=Entry?DoorD:D;
            bool Shutter=Shed && !Entry && Pick(Key+2,4)!=0;
            C Color=Fabric[Pick(Key+1,5)];
            bool Cloth=!Entry && !Arcade && Retail && Pick(Key+7,3)==0;
            bool Canopy=Entry || Cloth || (!Arcade && Zone!=4 && Pick(Key+12,3)>0);
            bool Signed=Entry || (!Shutter && !Shed && (Retail?Pick(Key+8,4)!=0:B%3==1));
            // Reserve the four names on this block for their numbered doors.
            const bool Local=Entry || (Signed && B<8 && Front.F.Pick(B+11,4)!=0 &&
                !(Market && StreetPattern::MarketSubject(Front.F.Shop(B))));
            int Word=Zone==1?Offices[(First+B/3)%6]:Zone==4?Neighbourhood[(First+B/3)%6]:(First+B*5)%12;
            double Length=Entry?StreetPattern::EntryAwning:Cloth?147:101;
            if(!Close())
            {
                if(Local) Color=Market && Entry?Front.MarketFinish(B):Front.Accent();
                if(Shutter)
                {
                    E.Plate(S,A,D,18,W-45,323,Slate);
                    const int Slats=S.I.Num();
                    E.Plate(S,A,D+2,187,W-45,54,Iron);
                    E.Plate(S,A,D+3,192,W-57,43,C(66,84,89));
                    S.Through(Slats,Batch::Relief);
                }
                else
                {
                    auto& G=Main[3];
                    int Room=Local?Front.F.Room(B):Signed?Rooms[Word]:(Zone==1 || Shed)?3:Pick(Key+5,2)?2:5;
                    C Tint(16+Room*32,35+Pick(Key+2,110),((6-K)%4)*64+(Canopy?8:0));
                    if(Entry)
                    {
                        Front.Portal(S,G,A,D,Leaf,W-34,HalfDoor,Head,Tint,
                                     Market?Front.MarketFinish(B):Front.Accent(),Front.F.Shop(B)==6);
                    }
                    else
                    {
                        E.Plate(G,A,D,25,W-34,298,Tint);
                        G.ShopUV(0,1);
                    }
                    const int Mullions=S.I.Num();
                    for(int Sign:{-1,1})
                    {
                        E.Plate(S,A+Sign*W*.22,D+2,25,8,298,Iron);
                        if(Entry) E.Plate(S,A+Sign*((W-32)*.25+HalfDoor*.5),D+3,251,(W-32)*.5-HalfDoor,10,Iron);
                    }
                    if(!Entry) E.Plate(S,A,D+3,251,W-32,10,Iron);
                    S.Through(Mullions,Batch::Trim);
                }
                E.Plate(S,A,D+2,323,W-3,84,Arcade?Pier:Color);
                E.Plate(S,B*W,D+15,15,51,396,Pier);
                // A projecting roof hides a sign on the wall from street
                // level. Mount the plate on its leading edge instead.
                const bool Fascia=Signed && Canopy && !Cloth;
                const double SignD=Fascia?StreetPattern::SignDepth(Length):D+6.;
                const double SignH=Fascia?StreetPattern::FasciaBase:330.;
                const double Width=FMath::Min(W-86.,Local?StreetPattern::ShopWidth:664.);
                if(Fascia)
                {
                    V Back=E.At(A+Width*.5+4,SignD-6,SignH-3);
                    S.Face(Back,-E.U*(Width+8),Z*78,Iron);
                    const V SignSize=(E.U*(Width+8)+E.N*6).GetAbs();
                    Guard(E.At(A,SignD-3,SignH-3),SignSize.X,SignSize.Y,78);
                    const int Frame=S.I.Num();
                    E.Ledge(S,A,SignD-6,SignH-3,Width+8,5,78,Iron);
                    S.Through(Frame,Batch::Trim);
                }
                if(Local) Front.Business(Main[5],A,SignD,SignH,Width,B);
                else if(Signed)
                {
                    auto& Sign=Main[5];
                    E.Plate(Sign,A,SignD,SignH+2,Width,67,C::White);
                    for(int Vtx=0;Vtx<4;Vtx++)
                        Sign.UV[Sign.UV.Num()-4+Vtx]=FVector2D(Vtx&1?.001:.999,.5+(Word+(Vtx&2?.025:.975))/32.);
                }
                if(Canopy)
                {
                    V Base=E.At(A-W*.5+20,27,318);
                    V Span=E.U*(W-40),Ext=E.N*Length-Z*(Cloth?49.:0.);
                    S.Face(Base+Ext,Span,-Ext,Color);
                    // Interpolate contact shade from the wall to the eave.
                    S.Face(Base,Span,Ext,Color);
                    for(int Vtx=0;Vtx<2;++Vtx)
                        S.C[S.C.Num()-4+Vtx]=StreetFront::Shadow(Color);
                    S.Face(Base+Ext-Z*18,Span,Z*18,Color);
                    Main[2].Face(Base+Ext-Z*20,Span,Z*3,Entry?Warm:Cool);
                    V P=E.At(A,27+Length*.5,Cloth?250:300);
                    V Size=(E.U*(W-40)+E.N*Length).GetAbs();
                    Guard(P,Size.X,Size.Y,Cloth?70:20,true);
                }
                continue;
            }
            if(Market && Entry) Front.MarketShop(S,A,D,W,B,Leaf);
            else Front.Fit(S,A,D,W,B,Entry,Shutter,Leaf);
            if(Entry && Front.Counter)
            {
                // Recess a parcel chute in the left door, below its notice.
                const int H=S.I.Num();
                E.Ledge(S,A+52,Leaf+5,133,59,3,23,Bronze);
                E.Plate(S,A+52,Leaf+8.5,134,57,21,C(23,31,33));
                E.Ledge(S,A-57,Leaf+3,73,69,9,46,Iron);
                E.Plate(S,A-57,Leaf+12.5,78,63,35,Patina);
                E.Plate(S,A-57,Leaf+13,98,57,9,C(17,20,23));
                E.Ledge(S,A-57,Leaf+12,107,61,5,4,Bronze);
                for(int Side:{-1,1}) S.Face(E.At(A-57,Leaf+13,83),E.U*(Side*12.)+Z*7.,Z*2.,Chalk);
                S.Through(H,Batch::Hardware);
            }
            E.Ledge(S,B*W+1,0,17,43,49,392,Pier);
            E.Ledge(S,B*W+1,0,17,49,52,52,Iron);
            E.Ledge(S,B*W+1,0,297,55,56,22,Pier);
            if(Arcade && !Entry) Arch(E,A,W,Pier);
            const int Hardware=S.I.Num();
            if(Shutter)
            {
                for(int R=0;R<16;R++) E.Plate(S,A,D+4,29+R*19,W-50,3,Iron);
                for(int R=-2;R<=2;R++) E.Plate(S,A+R*W*.16,D+6,188,9,51,Iron);
                S.Through(Hardware,Batch::Hardware);
                continue;
            }
            for(int Jamb:{-1,1})
            {
                E.Ledge(S,A+Jamb*94,Leaf+2,25,12,15,227,Iron);
                E.Ledge(S,A+Jamb*14,Leaf+6,102,4,6,63,Bronze);
                E.Ledge(S,A+Jamb*(W*.25+39),D+2,16,W*.5-123,11,35,Pier);
            }
            E.Plate(S,A,Leaf+3,25,6,230,Iron);
            E.Ledge(S,A,Leaf+3,251,202,24,12,Iron);
            S.Through(Hardware,Batch::Hardware);
            if(Cloth)
            {
                for(int Stripe=0;Stripe<9;Stripe++)
                {
                    V Q=E.At(26+B*W+Stripe*(W-44)/9,28,319);
                    V Out=E.N*Length-Z*49;
                    S.Face(Q,Out,E.U*8,Chalk);
                    S.Face(Q-Z*2,E.U*8,Out,Chalk);
                    S.Face(Q+Out-Z*18,E.U*8,Z*18,Chalk);
                }
            }
        }
    }
    // True projecting bay, with angled glazed returns and a stone apron.
    void Oriel(const Edge& E,double A,int Levels,int Style,int Key,C Paint)
    {
        double W=E.Length/FMath::RoundToDouble(E.Length/297.22);
        double Half=W*1.34,Out=93.;
        V P=E.At(A-Half,1,0),Q=E.At(A-Half+105,Out,0);
        V R=E.At(A+Half-105,Out,0),T=E.At(A+Half,1,0);
        if(!Close())
        {
            Window(P,Q-P,Levels,1,Style,Key,Key);Window(Q,R-Q,Levels,2,Style,Key,Key+1);
            Window(R,T-R,Levels,1,Style,Key,Key+2);
            for(int H:{0,Levels*345})
            {
                V Left=P+Z*H;
                V End=T+Z*H;
                V Tip=Q+Z*H;
                V Last=R+Z*H;
                if(H){Tri(S,Left,Tip,Last,Paint);Tri(S,Left,Last,End,Paint);}
                else {Tri(S,Left,Last,Tip,Paint);Tri(S,Left,End,Last,Paint);}
            }
            const int Apron=S.I.Num();
            for(V B:{Q,R}) S.Walls(B.X,B.Y,B.Z,18,18,Levels*345,Paint);
            E.Ledge(S,A,0,Levels*345-18,Half*2,111,25,Paint);
            S.Through(Apron,Batch::Relief);
        }
        else for(int Floor=0;Floor<Levels;Floor++)
        {
            double H=Floor*345;
            E.Ledge(S,A,Out,H+29,Half*2-188,13,21,Paint);
            E.Plate(S,A,Out+2,H+50,12,246,Iron);
        }
    }
    void Balcony(const Edge& E,double A,double H,double W,C Paint,bool Planter)
    {
        if(!Close())
        {
            E.Ledge(S,A,0,H,W,128,19,Paint);
            E.Plate(S,A,127,H+21,W,57,Slate);
            return;
        }
        E.Ledge(S,A,123,H+111,W+4,9,7,Iron);
        const int Bars=S.I.Num();
        for(int K=-4;K<=4;K++) E.Plate(S,A+K*W*.12,130,H+18,5,96,Iron);
        S.Through(Bars,Batch::Hardware);
        for(int K:{-1,1})
        {
            V Q=E.At(A+K*W*.497,0,H+19);
            S.Face(Q,E.N*128,Z*93,Iron);
            S.Face(Q,Z*93,E.N*128,Iron);
        }
        if(Planter)
        {
            E.Ledge(S,A+W*.21,130,H+70,146,23,24,Terra);
            for(int K=0;K<7;K++)
                E.Ledge(S,A+W*.21+18*K-54,133,H+94,21,18,12+Pick(K+int(A),29),C(58+K*5,86+K*5,48));
        }
    }
    void Elevation(Edge E,int Levels,int Style,int Key,C Paint,bool Front,int Finish=-1)
    {
        bool Imported=Finish<0;
        int Bays=FMath::Max(1,FMath::RoundToInt(E.Length/297.22));
        double W=E.Length/Bays,H=345.*Levels;
        if(!Close() && !Imported) Window(E.P,E.U*E.Length,Levels,Bays,Style,Finish,Key);
        if(!Front || Bays<3) return;
        int Rhythm=2+Pick(Key+19,3);
        bool Glass=Style<2;
        bool Project=(!Imported && !Glass && Bays>=6 && Pick(Key+2,4)==1);
        bool Terrace=!Imported && !Project && (Zone==3 || Zone==4 || (Zone==0 && Pick(Key,4)==0));
        int BayLine=Pick(Key+7,2)?2:Bays-3;
        if(Project) Oriel(E,(BayLine+.5)*W,Levels,Style==3?4:2,Key+13,Paint);
        if(!Close())
        {
            // Vary the structural rhythm while keeping piers on the window grid.
            const int Ribs=S.I.Num();
            int Every=Glass?Rhythm:Rhythm+1;
            for(int K=1;K<Bays;K++)
            {
                if(K%Every || (Project && FMath::Abs(K-BayLine-.5)<1.5)) continue;
                E.Ledge(S,W*K,0,0,Glass?19:32,Glass?36:24,H,Paint);
            }
            if(Glass && Pick(Key+17,3)==0)
            {
                for(int K=1;K<Levels;K+=2)
                    E.Plate(S,E.Length*.5,4,K*345-17,E.Length,34,Paint);
            }
            if(!Glass && Levels>3 && !Imported)
                E.Ledge(S,E.Length*.5,0,2*345-15,E.Length,37,24,Paint);
            S.Through(Ribs,Batch::Relief);
        }
        if(Terrace)
        {
            int Column=Pick(Key+13,2)?1:Bays-3;
            for(int K=1;K<Levels;K+=Levels>9?2:1)
                Balcony(E,(Column+1)*W,345*K-14,1.94*W,Paint,Pick(Key+K,4)==0);
        }
        if(!Close()) return;
        // Detail is rebuilt in a bounded neighbourhood as the player moves.
        if(Glass)
        {
            for(int B=1;B<Bays;B++)
                if(B%Rhythm) E.Ledge(S,B*W,0,0,10,22,H,Iron);
            for(int K=1;K<Levels;K++)
                E.Ledge(S,E.Length*.5,0,345*K-9,E.Length,13,18,Slate);
        }
        else
        {
            double Win=W*(Style==5?.61:Style==2?.52:.445);
            double Offset=Style==4?59:74;
            for(int K=0;K<FMath::Min(7,Levels);K++) for(int B=0;B<Bays;B++)
            {
                if(Project && FMath::Abs(B-BayLine)<=1) continue;
                double A=(B+.5)*W;
                E.Ledge(S,A,0,345*K+Offset-14,Win+26,21,14,Paint);
                const int Jambs=S.I.Num();
                if(K<3 || K==Levels-1)
                {
                    E.Ledge(S,A,0,345*K+345-Offset,Win+29,17,20,Paint);
                    for(int Jamb:{-1,1})
                        E.Ledge(S,A+Jamb*(Win*.5+4),0,345*K+Offset,11,9,345-Offset*2,Paint);
                }
                S.Through(Jambs,Batch::Hardware);
                if(K<4 && Pick(Key+37*K+B,17)==1)
                {
                    E.Ledge(S,A,0,345*K+Offset+4,87,46,51,Slate);
                    const int Slats=S.I.Num();
                    for(int Bar=0;Bar<5;Bar++) E.Plate(S,A,47,345*K+Offset+10+8*Bar,76,4,Iron);
                    S.Through(Slats,Batch::Hardware);
                }
            }
        }
        if(!Glass && Bays>=5)
        {
            E.Ledge(S,28,1,-80,11,12,H+83,Iron);
            for(int K=0;K<Levels;K++) E.Ledge(S,28,12,K*345+109,17,5,7,Paint);
        }
    }
    // An eight-edge chamfer or a rounded curtain wall returns around each
    // corner. Edges receive whole window bays, including the short diagonals.
    void Volume(V O,double W,double D,int Levels,int Style,int Key,C Paint,double Radius=0,bool Round=false)
    {
        double H=Levels*345.;
        Radius=FMath::Min(Radius,.38*FMath::Min(W,D));
        TArray<V,TInlineAllocator<20>> Outline;
        int Count=Round?4:1;
        for(int SideId=0;SideId<4;SideId++)
        {
            V N=Axis(SideId),U=Axis(SideId+1);
            V Q=O+N*((SideId%2?D:W)*.5-Radius)+U*((SideId%2?W:D)*.5-Radius);
            if(Radius==0){Outline.Add(Q);continue;}
            for(int K=0;K<=Count;K++)
            {
                double A=UE_HALF_PI*K/Count;
                Outline.Add(Q+Radius*(cos(A)*N+sin(A)*U));
            }
        }
        for(int K=0;K<Outline.Num();K++)
        {
            V A=Outline[K],B=Outline[(K+1)%Outline.Num()];
            V U=(B-A).GetSafeNormal(),N=V::CrossProduct(U,Z);
            Edge E{A,U,N,(B-A).Size()};
            bool Exposed=((A+B)*.5-Center).Dot(N)>1410;
            Elevation(E,Levels,Style,Key+K*13,Paint,Exposed,Key);
            if(Close()) continue;
            Tri(S,O+Z*H,A+Z*H,B+Z*H,Slate);
            E.Plate(S,E.Length*.5,2,H-34,E.Length,61,Paint);
            const int Cornice=S.I.Num();
            if(Exposed && E.Length>710)
            {
                E.Ledge(S,E.Length*.5,0,H-21,E.Length,32,23,Paint);
                if(Style<2 && Pick(Key,3)==1)
                    E.Plate(Main[2],E.Length*.5,34,H-19,E.Length,5,Pick(Key+3,2)?Cool:Warm);
            }
            if(Round && E.Length<707) E.Plate(S,8,2,0,13,H,Paint);
            S.Through(Cornice,Batch::Trim);
        }
    }
    // A sloping roof with real end triangles, or a hipped roof with a
    // short ridge. Both have underslung fascia and a capped ridge.
    void Roof(V O,double W,double D,double Rise,bool Hip,C Color)
    {
        if(Close()) return;
        double Set=Hip?FMath::Min(.34*W,.43*D):0;
        V Ridge=X*(W*.5-Set);
        for(int K:{-1,1})
        {
            V A=O+K*(X*(W*.5)-Y*(D*.5)),B=O+K*(X*(W*.5)+Y*(D*.5));
            Tri(S,A,B,O+K*Ridge+Rise*Z,Hip?Color:Sand);
            V P=O+K*(X*(W*.5)+Y*(D*.5));
            V Q=O+K*(-X*(W*.5)+Y*(D*.5));
            V T=O+Z*Rise-K*Ridge,U=O+Z*Rise+K*Ridge;
            Tri(S,P,Q,T,Color);Tri(S,P,T,U,Color);
        }
        S.Walls(O.X,O.Y,O.Z-19,W,D,23,Iron);
        Box(O+Z*Rise,2*Ridge.X+12,17,12,Iron);
    }
    void Dormers(V Top,double W,double D,double Rise,int Sign,C Paint)
    {
        if(Close()) return;
        // Two small gables anchored in the outward slope, with a glass pane
        // below the pediment. Extend the sides until they enter the pitch.
        int Count=W>2120?3:2;
        for(int K=0;K<Count;K++)
        {
            V O=Top+X*((K-(Count-1)*.5)*W*.23)+Z*(Rise*.205);
            Edge E=Side(O,Y*Sign,273,D*.78);
            double Run=D*.32;
            V A=E.P+Z*211,B=A+E.U*273,T=A+E.U*136.5+Z*93;
            V Back=-E.N*Run;
            E.Plate(S,136.5,0,0,273,211,Paint);
            Tri(S,A,B,T,Paint);
            S.Face(A,Back,-Z*211,Paint);
            S.Face(B,-Z*211,Back,Paint);
            S.Face(A+E.N*14,T-A,Back,Slate);
            S.Face(T+E.N*14,B-T,Back,Slate);
            // Fit one sash in the face. Only sample the glass area of the
            // shared facade, leaving the surrounding gable in its own finish.
            auto& F=Main[1];
            E.Plate(F,136.5,2,44,139,147,C(188,14+Pick(814+K,211),54));
            for(int Jj=0;Jj<4;Jj++)
                F.UV[F.UV.Num()-4+Jj]=FVector2D((Jj&1?.72:.28)*26.75/9.,(Jj&2?.81:.19)*3.45);
            E.Ledge(S,136.5,0,39,163,17,11,Paint);
        }
    }
    void Plant(V O,int Key)
    {
        double W=370.+Pick(Key,280);
        if(!Close())
        {
            Box(O,W,422,269,Slate);
            Box(O+Z*269,W+32,454,24,Iron);
            Box(O+Y*420,318,271,122,Iron);
            return;
        }
        const int Louvres=S.I.Num();
        for(int K:{-1,1})
        {
            Edge E=Side(O,Y*K,W,422);
            for(int Jj=0;Jj<11;Jj++) E.Plate(S,W*.5,4,51+16*Jj,W-45,7,Iron);
        }
        for(int Jj=0;Jj<7;Jj++) Box(O+Y*(319+33*Jj)+Z*122,298,15,13,Slate);
        S.Through(Louvres,Batch::Hardware);
    }
    void Central()
    {
        auto& Block=Towers[(I+6)*12+(J+6)];
        if(Close() && CityPlan::ImportedWalk(I,J))
            for(int K=0;K<4;++K)
                StreetFront{Side(Center,Axis(K),5482.4,5482.4),StreetPattern::Side(I,J,K)}.MarketGlass(S);
        for(int A:{-1,1}) for(int B:{-1,1})
        {
            int Index=(A>0?2:0)+(B>0);
            const auto& T=Block[Index];
            V O=Center+V(A*1365.,B*1365.,500.);
            int Key=Index*73+79;
            int Form=Pick(Key,6);
            C Paint=Stone[Pick(Key+21,5)];
            double H=345.*T.Floors;
            bool HasTrim=O.Size2D()<16800;
            for(V N:{A*X,B*Y})
            {
                Edge E=Side(O,N,2675,2675);
                bool IsX=FMath::Abs(N.X)>.5;
                if(!Close())
                {
                    E.Ledge(S,1337.5,6,H-129,2674,50,35,Paint);
                    E.Ledge(S,1337.5,6,H-51,2674,79,46,Form%2?Iron:Paint);
                    // Large bay windows sit either side of the existing central escape.
                    if(T.Style>=2 && (Form%2==0 || (I==0 && J==0)))
                        Oriel(E,IsX?650.:2025.,T.Floors,Form==0?0:4,Key,Paint);
                    else if(T.Style<2)
                    {
                        for(int Post=1;Post<9;Post+=Form==1?1:2)
                            E.Ledge(S,Post*2675./9,0,0,26,66,H-43,Form%2?Bronze:Slate);
                    }
                    else for(int Post:{1,3,6,8})
                        E.Ledge(S,Post*2675./9,0,0,31,41,H-51,Paint);
                }
                if(!HasTrim && Close() && Form%2!=0 && T.Style>=2) Elevation(E,T.Floors,T.Style,Key+(IsX?0:1),Paint,true);
                else if(Close())
                {
                    if(T.Style>=2 && (Form%2==0 || (I==0 && J==0)))
                        Oriel(E,IsX?650.:2025.,T.Floors,Form==0?0:4,Key,Paint);
                    const int Dentils=S.I.Num();
                    for(int K=0;K<26;K++)
                        E.Ledge(S,79+K*100,28,H-172,37,43,45,Paint);
                    S.Through(Dentils,Batch::Hardware);
                }
            }
            V Top=O+Z*(H+26);
            // Retain access to the outer roof ledges. Inboard storeys enclose
            // the old service core and leave the original aerial above the roof.
            if(Form==0 || Form==3 || Form==5)
            {
                int Rise=Form==0?3:2;
                Volume(Top,1940,1800,Rise,Form==3?T.Style:1,Key+4,Paint,Form==0?412:190,Form==0);
                if(Form==5) Roof(Top+Z*(Rise*345),1952,1812,395,true,Patina);
                else Plant(Top+Z*(Rise*345),Key);
            }
            else if(Form==2 && T.Floors<20)
            {
                Roof(Top,2680,2680,813,true,Slate);
                if(!Close()) for(int Sign:{-1,1}) Box(Top+Y*(Sign*749.),125,174,659,Terra);
            }
            else if(!Close())
            {
                for(int K:{-1,1})
                {
                    V Q=Top+Y*(K*590.);
                    Box(Q,1680,92,451,Paint);
                    for(int Fin=-3;Fin<=3;Fin++) Box(Q+Fin*X*235,37,133,494,Slate);
                }
            }
        }
    }
    void Foundry()
    {
        int Rows=2+Pick(2,3);
        double Step=5240./Rows;
        bool EdgeLot=Center.Y<59500 || Center.Y-FMath::Abs(Center.X)<11000;
        int Floors=(EdgeLot?1:2)+Pick(4,2);
        double H=410+Floors*345.;
        V Origin=Center+410*Z;
        Volume(Origin,5250,5250,Floors,Pick(9,2)?3:5,51,Slate);
        if(!Close()) for(int R=0;R<Rows;R++)
        {
            V A=Center+V(-2625,-2620+Step*R,H);
            double Height=188+Pick(7,205);
            V Rise=Y*(Step*.81)+Z*Height;
            V Width=X*5250;
            S.Face(A,Width,Rise,Iron);
            S.Face(A+Rise,Width,Y*(Step*.19)-Z*Height,Slate);
            Main[2].Face(A+Rise+Y*2,Width,Y*(Step*.19)-Z*Height,C(57,71,72));
            Tri(S,A,A+Rise,A+Y*Step,Terra);
            Tri(S,A+Width,A+Width+Y*Step,A+Width+Rise,Terra);
            const int Frames=S.I.Num();
            for(int K=1;K<10;K++)
                S.Face(A+Rise+X*(K*525.)+Y*5,X*21,Y*(Step*.19)-Z*Height,Iron);
            S.Through(Frames,Batch::Relief);
        }
        // Separate administration pavilion, silos and red aircraft lights.
        if(Pick(21,3)==1)
        {
            V Office=Center+V(1290,-1490,H);
            Volume(Office,2350,1620,3,2,15,Sand,132);
            Plant(Office+Z*1035,9);
        }
        else if(!EdgeLot && !Close())
        {
            int Shafts=Pick(5,3)+1;
            for(int K=0;K<Shafts;K++)
            {
                V P=Center+V(K*533-920,1030,H);
                double Tall=940+Pick(K+195,1510);
                for(int Q=0;Q<12;Q++)
                {
                    double Angle=Q*UE_DOUBLE_PI/12.;
                    V A=P+V(cos(Angle),sin(Angle),0)*183;
                    V Next=P+V(cos(Angle+UE_PI/6.),sin(Angle+UE_PI/6.),0)*183;
                    S.Face(A,Next-A,Z*Tall,Terra);
                    S.Face(A+Z*(Tall-269)+(A-P)*.014,(Next-A)*1.014,Z*142,Chalk);
                    Tri(S,P+Z*Tall,A+Z*Tall,Next+Z*Tall,Iron);
                }
                Main[2].Deck(P.X,P.Y,P.Z+Tall+5,40,40,C(231,47,27));
            }
        }
    }
    void Heights(int Levels)
    {
        int Base=2+Pick(17,3);
        int Style=Pick(69,2);
        C Frame=Pick(22,2)?Slate:Bronze;
        Volume(Center+Z*410,5290,5290,Base,Pick(78,2)?2:4,33,Sand,368);
        V O=Center+Z*(410+345*Base);
        int Pattern=Pick(37,5);
        int Upper=Levels-Base;
        if(Pattern==0 || Pattern==4)
        {
            // Paired shafts share an occupied base. One turns its narrow end to the road.
            V A=Pattern==0?X:Y;
            for(int K:{-1,1})
            {
                int Rise=K>0?Upper:FMath::Max(3,Upper-4-Pick(5,5));
                V P=O+A*(1190*K)+Axis(Pattern==0?1:0)*(441*K);
                double W=Pattern==0?2010.:3640.,D=5650.-W;
                Volume(P,W,D,Rise,K<0?1-Style:Style,37+K,Frame,Pattern==4?565:221,Pattern==4);
                Plant(P+Z*(345*Rise),7+K);
            }
            return;
        }
        double W=3280+Pick(15,870),D=3110+Pick(13,988);
        O+=V(Pick(25,658)-329,Pick(23,687)-343,0);
        int Crown=FMath::Min(Upper-2,2+Pick(45,4));
        int Rise=Upper-Crown;
        double Chamfer=Pattern==1?1250.:Pattern==2?575.:147.;
        Volume(O,W,D,Rise,Style,56,Frame,Chamfer,Pattern==1);
        V Top=O+Z*(345*Rise);
        Volume(Top,W-625,D-639,Crown,1-Style,63,Iron,Chamfer*.71,Pattern==1);
        Top+=Z*(Crown*345);
        Plant(Top,93);
        if(!Close())
        {
            // A screened crown and an offset service blade distinguish the skyline.
            Edge E=Side(Top,Axis(Pick(41,2)*2),D-715,W-715);
            for(int R=-4;R<=4;R++)
                E.Ledge(S,E.Length*.5+R*193,0,-345*Crown,41,77,345*Crown+189+(4-FMath::Abs(R))*55,Frame);
            if(Pattern==3)
            {
                Box(O+X*(W*.5),235,700,345*Rise+410,Frame);
                Box(O+X*(W*.5+20),223,361,345*Rise+611,Slate);
            }
        }
    }
    void Housing(int Levels)
    {
        bool Coastal=Zone==3;
        bool Market=Zone==0;
        int CutX=Pick(7,821)-410,CutY=Pick(8,901)-450;
        // Party walls track parcel breaks, so a long block reads as several
        // addresses. Small offsets form actual light wells between wings.
        int Count=(!Coastal && !Market && Pick(49,3)==0)?3:2;
        for(int K=0;K<Count;K++) for(int Sign:{-1,1})
        {
            int Key=307+K*97+Sign*37;
            double Lo=Count==2?(K==0?-2675:CutX):-2675+K*(5350./3.);
            double Hi=Count==2?(K==0?CutX:2675):Lo+5350./3.;
            double W=Hi-Lo-43,D=2675-CutY*Sign-27;
            V P=Center+V((Lo+Hi)*.5,(Sign*2675+CutY)*.5,410);
            int Rise=FMath::Max(2,Levels+Pick(Key,Market?8:4)-(Market?3:2));
            int Material=Market?Pick(Key+1,6):Coastal?(Pick(Key+1,2)?4:2):2+Pick(Key+1,4);
            C Paint=Coastal?(Pick(Key+2,2)?Patina:Chalk):Stone[Pick(Key+2,5)];
            int Type=Pick(Key+3,6);
            int Setback=Rise>=4 && (Coastal || Type==3 || Type==1)?(Coastal?2:1):0;
            double R=Type==0?473:Type==5?237:0;
            Volume(P,W,D,Rise-Setback,Material,Key+24,Paint,R,Type==0);
            V Top=P+Z*(345*(Rise-Setback));
            if(Setback)
            {
                double T=Coastal?391.:253.;
                Top+=Y*(-Sign*T*.59);
                W-=T;D-=T*1.72;
                Volume(Top,W,D,Setback,Type%2?1:Material,Key+37,Paint,R*.7,Type==0);
                Top+=Z*(345*Setback);
            }
            if(!Coastal && !Market && !R && Type!=2)
            {
                double Height=406+Pick(Key+5,226);
                Roof(Top,W+19,D+22,Height,Type!=4,Pick(Key+9,2)?Slate:Terra);
                if(Type==4) Dormers(Top,W+19,D+22,Height,Sign,Paint);
                if(!Close()) Box(Top+V(W*.281,-D*.16,0),125,116,711,Terra);
            }
            else if(Coastal && Type==4) Roof(Top,W,D,275,true,Patina);
            else Plant(Top,Key+32);
        }
    }
    void Build()
    {
        if(CityPlan::ImportedBuilding(I,J) && !Replace(I,J)) {Central();return;}
        if(!Close())
        {
            S.Walls(Center.X,Center.Y,385,5440,5440,25,Iron);
            S.Deck(Center.X,Center.Y,410,5440,5440,Slate);
        }
        for(int K=0;K<4;K++) Street(K);
        if(PrintArcade::OnPlot(I,J)) Gallery();
        auto Spec=CityPlan::Kit[Zone];
        int Levels=Spec.MinFloors+Pick(109,Spec.MaxFloors-Spec.MinFloors+1);
        if(Zone==1)
        {
            if(Center.X-FMath::Abs(Center.Y)<12000 || Center.X<58000) Levels=9+Pick(26,6);
            Heights(Levels);
        }
        else if(Zone==2) Foundry();
        else
        {
            if(Zone==4 && FMath::Abs(Center.X+3250)<21500 && FMath::Abs(Center.Y+72000)<20600)
                Levels=3+Pick(28,2);
            if(Zone==3 && I==-12 && J>=-4 && J<4) Levels=4+Pick(23,4);
            if(Zone==0) Levels=8+Pick(16,7);
            Housing(Levels);
        }
    }
};
// Close-range work is bounded independently of city size. Workers capture
// only lot coordinates. Every UObject access stays on the game thread.
struct DetailPool::FState
{
    struct Slot
    {
        FIntPoint Lot;
        UCitySurfaceComponent* Mesh;
        int LastUse;
    };
    struct Request
    {
        FIntPoint Lot;
        UE::Tasks::TTask<FCitySurfacePtr> Task;
    };
    TArray<Slot> Slots;
    TArray<Request> Jobs;
    V Last=V(1.e6,1.e6,0);
    int Pass=0,Built=0,Reused=0,Discarded=0;
    static constexpr int Capacity=22;
    ~FState()
    {
        for(auto& R:Jobs) R.Task.Wait();
    }
    void Attach(AActor* Owner,UMaterialInterface* Finish,FIntPoint Lot,FCitySurfacePtr Model)
    {
        Slot* Entry=nullptr;
        if(Slots.Num()>=Capacity)
        {
            for(auto& S:Slots)
                if(!S.Mesh->IsVisible() && (!Entry || Entry->LastUse>S.LastUse)) Entry=&S;
            if(!ensure(Entry)) return;
        }
        if(!Entry)
        {
            auto* Mesh=NewObject<UCitySurfaceComponent>(Owner);
            Mesh->SetAbsolute(true,true,true);
            Mesh->SetMobility(EComponentMobility::Static);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            Entry=&Slots.Add_GetRef({Lot,Mesh,Pass});
        }
        Entry->Lot=Lot;
        Entry->LastUse=Pass;
        auto* Mesh=Entry->Mesh;
        Mesh->Install(MoveTemp(Model));
        if(!Finish)
            Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BayCity_04/Materials/M_StreetBatch.M_StreetBatch"));
        Mesh->SetMaterial(0,Finish);
        Mesh->SetVisibility(true);
        if(!Mesh->IsRegistered()) Mesh->RegisterComponent();
        ++Built;
    }

    void Update(AActor* Owner,V Eye,UMaterialInterface* Finish)
    {
        if(Jobs.IsEmpty() && (Eye-Last).SizeSquared()<360000.) return;
        Last=Eye;
        ++Pass;
        auto Distance=[&](FIntPoint Lot)
        {
            return (Eye-V(CityPlan::North(Lot.X),CityPlan::East(Lot.Y),1200)).SizeSquared();
        };
        constexpr double Start=13800.,Leave=15600.;
        for(auto& S:Slots)
        {
            const bool WasVisible=S.Mesh->IsVisible();
            bool Wanted=Distance(S.Lot)<=FMath::Square(WasVisible?Leave:Start);
            if(Wanted!=WasVisible)
            {
                S.Mesh->SetVisibility(Wanted);
                if(Wanted) ++Reused;
            }
            if(Wanted) S.LastUse=Pass;
        }
        // Install at most one new lot per frame. Drop results that became
        // irrelevant during fast travel, even if the task finished first.
        for(int J=0;J<Jobs.Num();++J)
        {
            auto& R=Jobs[J];
            if(!R.Task.IsCompleted()) continue;
            if(Distance(R.Lot)<=FMath::Square(Leave))
            {
                auto Model=R.Task.GetResult();
                if(ensure(Model)) Attach(Owner,Finish,R.Lot,MoveTemp(Model));
            }
            else ++Discarded;
            Jobs.RemoveAt(J,1,EAllowShrinking::No);
            break;
        }
        if(Jobs.Num()>=2) return;
        constexpr int Span=CityPlan::Span;
        int A=FMath::RoundToInt((Eye.X-CityPlan::North(0))/CityPlan::Pitch);
        int B=FMath::RoundToInt((Eye.Y-CityPlan::East(0))/CityPlan::Pitch);
        TArray<FIntPoint,TInlineAllocator<20>> Missing;
        for(int I=A-2;I<=A+2;I++) for(int J=B-2;J<=B+2;J++)
        {
            FIntPoint Id(I,J);
            if(I< -Span || I>=Span || J< -Span || J>=Span || !Ordinary(I,J) ||
               Distance(Id)>FMath::Square(Start)) continue;
            if(Slots.ContainsByPredicate([&](const Slot& S){return S.Lot==Id;})) continue;
            if(Jobs.ContainsByPredicate([&](const Request& R){return R.Lot==Id;})) continue;
            Missing.Add(Id);
        }
        Missing.Sort([&](FIntPoint U,FIntPoint R){return Distance(U)<Distance(R);});
        for(FIntPoint Id:Missing)
        {
            if(Jobs.Num()>=2) break;
            Jobs.Add({Id,UE::Tasks::Launch(UE_SOURCE_LOCATION,[Id]()
            {
                Batch S;
                Plot(Id.X,Id.Y,nullptr,S).Build();
                // Plain hardware uses trim. Preserve the explicit bulb and
                // print codes authored by StreetFront in this same section.
                for(auto& C0:S.C) if(C0.A==255) C0.A=0;
                return UCitySurfaceComponent::Prepare(&S,1);
            },UE::Tasks::ETaskPriority::BackgroundHigh)});
        }
    }
};

void DetailPool::Update(AActor* Owner,FVector Eye,UMaterialInterface* Finish)
{
    if(!State) State=MakeShared<FState>();
    State->Update(Owner,Eye,Finish);
}
void DetailPool::Report() const
{
    if(!State) return;
    int Active=0;
    for(const auto& S:State->Slots) Active+=S.Mesh->IsVisible();
    UE_LOG(LogTemp,Display,TEXT("LUCID STREET active=%d cached=%d pending=%d built=%d reused=%d discarded=%d"),
           Active,State->Slots.Num(),State->Jobs.Num(),State->Built,State->Reused,State->Discarded);
}
}

void Districts::Building(Batch* Parts,int I,int J,TArray<FBox>& Cover,TArray<FBox>& Collision)
{
    Architecture::Plot(I,J,Parts,Parts[0],&Cover,&Collision).Build();
}
