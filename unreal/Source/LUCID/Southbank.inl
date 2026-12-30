namespace Court
{
namespace
{
using namespace Southbank;
const FColor Marine(35,77,87), Buoy(191,68,36), Rope(197,171,120);

// Align ramp corners to the same expression used for the player's feet.
void BankPanel(Batch& B,double X,double Y,double W,double D)
{
    B.Deck(X+W*.5,Y+D*.5,0,W,D,Granite);
    for(int V=B.V.Num()-4;V<B.V.Num();V++)
    {
        FVector& P=B.V[V];
        P.Z+=Rise(P.X,P.Y,0);
    }
}
void Rail(Kit& K,FVector A,FVector B)
{
    FVector Span=B-A;
    FVector Size=Span.GetAbs();
    int Count=FMath::CeilToInt(Span.Size()/220.);
    for(int I=0;I<=Count;I++)
        Box(K.Shell[0],A+Span*(double(I)/Count)+Up*15,13,13,114,Marine);
    for(int H:{44,81,125}) Rod(K.Shell[0],A+Up*H,B+Up*H,H==125?10:5,H==125?Rope:Marine);
    K.Solid((A+B)*.5,Size.X+13,Size.Y+13,132);
}
// Build moored boats in a horizontal frame independent of the road grade.
void Mooring(Kit& K,FVector P,FColor Paint)
{
    auto& Hull=K.Shell[0];
    auto& M=K.Middle[0];
    P.Z=-237.-AtGrade(P).Z;
    auto Point=[P](double X,double Y,double Z)
    {
        return P+FVector(X,Y,Z-X*.00055-Y*.002);
    };
    const int Stations[]={-451,-315,30,280,462};
    const int Widths[]={83,134,153,109,2};
    for(int I=0;I<4;I++)
    {
        for(int J:{-1,1})
        {
            FVector A=Point(Stations[I],J*Widths[I],64);
            FVector B=Point(Stations[I+1],J*Widths[I+1],64);
            FVector D=Point(Stations[I],J*Widths[I]*.64,-42);
            FVector E=Point(Stations[I+1],J*Widths[I+1]*.64,-42);
            if(J<0) { Swap(A,B); Swap(D,E); }
            Hull.Face(A,B-A,D-A,Paint);
            Hull.V.Last()=AtGrade(E);
            Rod(M,A,B,13,Limestone);
        }
        FVector A=Point(Stations[I],-Widths[I],64);
        Hull.Face(A,Point(Stations[I+1],-Widths[I+1],64)-A,East*(2.*Widths[I]),Rope);
        Hull.V.Last()=AtGrade(Point(Stations[I+1],Widths[I+1],64));
    }
    Box(Hull,Point(-451,0,-30),9,166,94,Paint);
    Box(Hull,Point(-64,0,64),320,203,73,Limestone);
    Box(Hull,Point(-64,0,137),307,208,36,Marine);
    Box(Hull,Point(-64,0,173),329,211,13,Limestone);
    FVector Mast=Point(130,0,1280);
    Rod(Hull,Point(130,0,65),Mast,12,Zinc);
    Rod(M,Point(130,0,294),Point(-343,0,294),15,Zinc);
    Rod(M,Point(130,0,307),Point(-338,0,307),29,Paint);
    for(int J:{-1,1})
    {
        Rod(M,Mast,Point(-322,J*118,67),4,Zinc);
        Rod(M,Point(J*320,0,64),Point(J*415,-244,179),6,Rope);
    }
    Box(K.Shell[2],Mast,13,13,17,Warm);
    K.Solid(P,930,312,194);
    K.Solid(Point(-96,0,171),486,164,190);
    K.Solid(Point(130,0,62),32,32,1250);
    for(int I=0;I<6;I++)
        K.Solid(Point(-284+I*75,0,65+I*202),88,245-I*36,222);
}
void Boardwalk(Kit& K,int Y)
{
    FVector P(NorthLip-PierLength*.5,Y,0);
    Box(K.Shell[0],P-Up*58,PierLength,HalfPier*2,73,Wood);
    for(int I=-34;I<=34;I++)
        Box(K.Middle[0],P+North*(I*30.)+Up*15.3,2,HalfPier*2,1,Dark);
    for(int J:{-1,1})
    {
        FVector Edge=P+East*(J*(HalfPier-14.));
        Rail(K,Edge-North*(PierLength*.5),Edge+North*(PierLength*.5));
        for(int I=-2;I<=2;I++) Box(K.Shell[0],Edge+North*(I*460.)-Up*382,44,44,491,Wood);
        K.Lamp(Edge-North*786.-East*(J*68.));
        K.Bench(Edge-East*(J*85.),-East*J);
    }
    if(Y!=8000) Mooring(K,P+East*684.,Y<0?Marine:Buoy);
    FVector Tip=P-North*(PierLength*.5-10.);
    Rail(K,Tip-East*HalfPier,Tip+East*HalfPier);
}

void SpanBridge(Kit& K,int Y)
{
    FVector C(Centre,Y,0);
    auto& S=K.Shell[0]; auto& M=K.Middle[0]; auto& L=K.Shell[2];
    const FColor Paint=Y<0?Buoy:Marine;
    Box(S,C-Up*98,Bank*2,HalfDeck*2,113,Slate);
    for(int J:{-1,1})
    {
        FVector Edge=C+East*(J*(HalfDeck-20.));
        Rail(K,Edge-North*Bank,Edge+North*Bank);
        Box(S,Edge-Up*101,Bank*2,66,118,Paint);
        Box(M,C+East*(J*704.)+Up*15.3,6000,10,1,Rope);
        Box(L,Edge+Up*104,Bank*2,12,7,Warm);
        auto Arch=[Edge](int I)
        {
            double U=I/12.;
            return Edge+North*(U*Bank)+Up*(154.+1600.*(1.-U*U));
        };
        for(int I=-12;I<=12;I++)
        {
            FVector TopPoint=Arch(I), Foot=Edge+North*(I*250.);
            Rod(S,Foot,TopPoint,19,Paint);
            if(I==12) break;
            FVector Next=Arch(I+1);
            Rod(S,TopPoint,Next,92,Paint);
            Rod(L,TopPoint+Up*49,Next+Up*49,10,Warm);
            K.Solid(Foot+North*125.,260,104,FMath::Max(TopPoint.Z,Next.Z)+55);
        }
        for(int I:{-1,1})
        {
            FVector P=Edge+North*(I*2880.);
            Box(S,P-Up*360,237,186,627,Granite);
            K.Solid(P,237,186,272);
            K.Lamp(P-East*(J*205.));
        }
    }
    for(int I=-8;I<=8;I++)
    {
        double X=I*250.,H=154.+1600.*(1.-X*X/(Bank*Bank));
        if(I%4==0)
        {
            Box(S,C+North*X+Up*H,65,2160,60,Paint);
            K.Solid(C+North*X+Up*H,71,2160,62);
        }
        Box(M,C+North*X+Up*15.5,137,11,1,Limestone);
    }
}

void Inlet(Kit& K,UMaterialInterface** Materials)
{
    auto& S=K.Shell[0];
    for(int J:{-1,1})
    {
        const int Lip=Centre+J*Bank;
        Box(S,FVector(Lip+J*33,0,-410),66,HalfLength*2,424,Slate);
        for(int I=-60;I<=60;I++)
            Box(S,FVector(Lip-J*8,I*500,-340),24,39,347,Wood);
        Rail(K,FVector(SouthLip,J*(Bridge+HalfDeck),0),FVector(SouthLip,J*HalfLength,0));
        Rail(K,FVector(SouthLip,0,0),FVector(SouthLip,J*(Bridge-HalfDeck),0));
        for(int I=0;I<4;I++)
        {
            int A=I*8000+(I==2?HalfDeck:HalfPier);
            int B=I==3?HalfLength:(I+1)*8000-(I==1?HalfDeck:HalfPier);
            Rail(K,FVector(NorthLip,J*A,0),FVector(NorthLip,J*B,0));
        }
        Box(S,FVector(Centre,J*(HalfLength+26),-410),6000,52,425,Slate);
        Rail(K,FVector(SouthLip,J*HalfLength,0),FVector(NorthLip,J*HalfLength,0));
        SpanBridge(K,J*Bridge);
        Boardwalk(K,J*8000);
        Boardwalk(K,J*24000);
        for(int I=1;I<=3;I++) BankPanel(S,Top,J*8000*I-900,400,1800);
        BankPanel(S,Top,J<0?-32000:31100,400,900);
    }
    BankPanel(S,Top,-900,400,1800);
    Boardwalk(K,0);
    // Split at every change in slope. The two street ends descend to grade.
    const int Bounds[]={-32000,-31600,-HalfLength,HalfLength,31600,32000};
    for(int I=0;I<5;I++)
    {
        double Y=Bounds[I],D=Bounds[I+1]-Y;
        BankPanel(S,Bottom,Y,400,D);
        BankPanel(S,Bottom+400,Y,600,D);
        if(I!=2) BankPanel(S,SouthLip,Y,Bank*2,D);
        BankPanel(S,NorthLip,Y,Top-NorthLip,D);
    }
    // Water remains horizontal while the stone embankment follows the survey grade.
    Batch Water[4];
    auto& W=Water[0];
    W.Deck(Centre,0,0,Bank*2,HalfLength*2,Marine);
    for(auto& V:W.V) V.Z=-237;
    UMaterialInterface* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Southbank/M_Inlet.M_Inlet"));
    UMaterialInterface* WaterMaterials[]={Surface?Surface:Materials[0],nullptr,nullptr,nullptr};
    K.Submit(Water,WaterMaterials,105000,false);
}
void Lantern(Kit& K,FVector C)
{
    auto& S=K.Shell[0];
    // Tapering octagonal daymark with a red gallery and glazed lantern room.
    auto Ring=[&](int I,double Radius,double Z)
    {
        return C+FRotator(0,22.5+I*45.,0).Vector()*Radius+Up*Z;
    };
    const double Radii[]={490,490,347,323,299,275,251,381,381,223,223,260,21};
    const double Heights[]={0,286,286,861,1436,2011,2586,2586,2671,2671,3050,3050,3270};
    for(int I=0;I<8;I++)
    {
        for(int J=0;J<12;J++)
        {
            const FVector A=Ring(I,Radii[J],Heights[J]), B=Ring(I+1,Radii[J],Heights[J]);
            const FVector D=Ring(I,Radii[J+1],Heights[J+1]);
            auto& Mesh=J==9?K.Shell[2]:S;
            Mesh.Face(A,B-A,D-A,J==9?Warm:J>=10?Marine:(J==3 || J==5 || J==7)?Buoy:Limestone);
            Mesh.V.Last()=AtGrade(Ring(I+1,Radii[J+1],Heights[J+1]));
        }
        Rod(S,Ring(I,226,2668),Ring(I,226,3051),19,Marine);
        Rod(S,Ring(I,372,2670),Ring(I,372,2780),9,Marine);
        Rod(S,Ring(I,372,2780),Ring(I+1,372,2780),9,Marine);
    }
    Box(S,C+Up*3264,28,28,134,Bronze);
    K.Solid(C,921,921,290);
    K.Solid(C+Up*286,699,699,2300);
    K.Solid(C+Up*2586,764,764,220);
    K.Solid(C+Up*2806,529,529,600);
    auto Door=Side(C,2,930,930);
    Strip(S,Door,0,16,7,161,28,240,Marine);
    Strip(K.Middle[2],Door,0,271,21,190,8,10,Warm);
    K.Pool(Door.At(0,87,262),1240);
}

void Quay(Kit& K,int J)
{
    const FVector C(CityPlan::North(-10),CityPlan::East(J),0);
    const TCHAR* Labels[]={TEXT("S A I L   /   08"),TEXT("H A R B O U R    I N N"),TEXT("S A L T   H O U S E"),
        TEXT("T I D E    C A F E"),TEXT("P I E R    M A R K E T"),TEXT("L A N T E R N"),TEXT("T H E    S L I P"),TEXT("R I V E R   /   16")};
    const int I=J+4;
    K.MakeBuilding({1240.,I%2?765.:-765.,8,10,3+I%4,2, I%2?2:4,I%2?2:5,
        I%2?Marine:Limestone,I%2?Rope:Buoy,Labels[I]},C);
    if(J==1) Lantern(K,C-North*2020.);
    else
    {
        // A timber shade canopy with a clear route through the middle.
        FVector P=C-North*1700.;
        Box(K.Middle[0],P+Up*386,689,1560,36,Marine);
        K.Solid(P+Up*378,689,1560,52);
        K.Shelter(P+Up*386,689,1560);
        for(int A:{-1,1}) for(int B:{-1,1})
        {
            FVector Post=P+North*(A*285.)+East*(B*702.);
            Box(K.Middle[0],Post+Up*15,25,25,378,Wood);
            K.Solid(Post,25,25,395);
        }
        for(int N=-7;N<=7;N++) Box(K.Middle[0],P+East*(N*98.)+Up*421,748,14,28,Wood);
        Box(K.Middle[2],P+Up*379,27,1212,9,Warm);
        K.Pool(P+Up*371,2170);
    }
    for(int A:{-1,1})
    {
        for(int N=0;N<3;N++) K.Tree(C+North*(-2770.+N*736.)+East*(A*2310.));
        K.Bench(C-North*3390.+East*(A*1280.),-North);
        K.Lamp(C-North*3550.+East*(A*2100.));
        K.Lamp(C-North*4780.+East*(A*1630.));
        K.Bench(C-North*4550.+East*(A*2380.),-North);
    }
    for(int N=0;N<8;N++)
        Box(K.Middle[0],C-North*4170.+East*(N*1000.-3500.)+Up*15.5,7,920,1,Bronze);
}
}
void BuildSouthbank(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters)
{
    Kit Basin(Owner,Obstacles,Shelters);
    Inlet(Basin,Materials);
    Basin.Submit(Basin.Shell,Materials,105000,true);
    Basin.Submit(Basin.Middle,Materials,59000,true);
    Basin.Submit(Basin.Detail,Materials,41000,false);
    for(int J=-4;J<4;J++)
    {
        Kit K(Owner,Obstacles,Shelters);
        K.R.Initialize(4078+J);
        Quay(K,J);
        K.Submit(K.Shell,Materials,75000,true);
        K.Submit(K.Middle,Materials,27500,true);
        K.Submit(K.Detail,Materials,10800,false);
    }
}
}
