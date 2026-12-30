namespace Court
{
namespace
{
const FColor Brick(137,73,54), Sage(63,98,86), Cream(211,192,153), Turf(66,93,48), Copper(51,105,99);

void Crossing(Kit& K)
{
    // Match the 15 cm slabs. The approaches slope down along the traffic axis.
    auto& S=K.Shell[0];
    FVector P(CityPlan::CrossingX,CityPlan::CrossingY,15);
    S.Deck(P.X,P.Y,15,1800,550,Granite);
    for(int I:{-1,1})
    {
        FVector A=P+East*(I*275.)-North*(I*900.);
        S.Face(A,North*(I*1800.),East*(I*180.)-Up*15,Granite);
        for(int J:{-1,1})
            Box(K.Middle[0],P+North*(J*876.)+East*(I*172.)+Up*.4,44,170,1,Bronze);
    }
    for(int I=-8;I<=8;I++) Box(S,P+North*(I*101.)+Up*.4,49,470,1,Limestone);
}

void Bandstand(Kit& K,FVector C)
{
    auto& S=K.Shell[0]; auto& M=K.Middle[0];
    auto Unit=[](int I) {return FRotator(0,22.5+45.*I,0).Vector();};
    for(int I=0;I<8;I++)
    {
        FVector A=Unit(I),B=Unit(I+1);
        FVector P=C+A*617.;
        Box(S,P+Up*15,79,79,65,Granite);
        Box(S,P+Up*80,37,37,444,Cream);
        Box(M,P+Up*460,69,69,53,Cream);
        K.Solid(P,79,79,516);
        Rod(S,P+Up*498,C+B*617.+Up*498,43,Wood);
        Rod(M,P+Up*349,P+(B-A)*178.+Up*495,17,Cream);
        Rod(M,P+Up*349,P+(Unit(I-1)-A)*178.+Up*495,17,Cream);
        Rod(K.Middle[2],P+Up*470,C+B*617.+Up*470,7,Warm);
        // Eight triangular roof sectors meet at the lantern.
        for(int Tier=0;Tier<2;Tier++)
        {
            double Radius=Tier?185.:765., Rise=Tier?205.:278., Z=Tier?992.:523.;
            FVector O=C+Up*Z;
            FVector Delta=(A+B)*(-Radius*.5)+Up*Rise;
            // Duplicate the apex to close the triangular hip with correct UVs.
            auto& Roof=K.Shell[0];
            int V=Roof.V.Num();
            Roof.Face(O+A*Radius,(B-A)*Radius,Delta,Copper);
            FVector Apex=AtGrade(O+Up*Rise);
            Roof.V[V+2]=Roof.V[V+3]=Apex;
            Roof.I.SetNum(Roof.I.Num()-3);
            Rod(S,O+A*Radius,O+B*Radius,23,Bronze);
            Rod(S,O+A*Radius,O+Up*Rise,12,Bronze);
        }
        Rod(M,C+A*125.+Up*726,C+A*125.+Up*1008,23,Wood);
    }
    Box(K.Shell[2],C+Up*791,151,151,192,Warm);
    Box(S,C+Up*1180,11,11,171,Bronze);
    Box(S,C+Up*1335,26,26,27,Bronze);
    K.Solid(C+Up*478,1430,1430,331);
    K.Solid(C+Up*802,377,377,406);
    K.Solid(C+Up*1180,30,30,185);
    K.Shelter(C+Up*518,1020,1020);
    K.Pool(C+Up*465,5900);
}

void Park(Kit& K,FVector C,bool South)
{
    auto& M=K.Middle[0];
    for(int A:{-1,1}) for(int B:{-1,1})
    {
        FVector P=C+North*(A*1660.)+East*(B*1660.);
        Box(K.Shell[0],P+Up*15.25,2240,2240,1,Turf);
        for(int I:{-1,1})
        {
            Box(M,P+North*(I*1120.)+Up*16,10,2250,4,Limestone);
            Box(M,P+East*(I*1120.)+Up*16,2250,10,4,Limestone);
            K.Tree(P+North*(A*I*690.)+East*(B*680.));
            K.Tree(P+North*(A*694.)+East*(B*I*385.-B*505.));
        }
        K.Bench(P-North*(A*1220.),-North*A);
        K.Lamp(C+North*(A*388.)+East*(B*1090.));
        if(South)
        {
            for(int J=-1;J<=1;J++)
            {
                FVector Bed=P-North*(A*329.)+East*(J*386.-B*314.);
                Box(M,Bed+Up*16,1110,264,46,Wood);
                Box(M,Bed+Up*62,1080,236,3,FColor(65,46,32));
                K.Solid(Bed,1110,264,112);
                for(int I=-4;I<=4;I++)
                {
                    FVector Plant=Bed+North*(I*114.)+Up*92;
                    K.Leaves(Plant,72,34);
                    Box(K.Detail[0],Plant+Up*42,14,13,16,J?Cream:FColor(199,93,47));
                }
            }
        }
        else
        {
            K.Tree(P-North*(A*237.)-East*(B*273.));
            for(int I=-3;I<=3;I++) K.Leaves(P-East*(B*990.)+North*(I*199.)+Up*62,111,72);
        }
    }
    for(int I=0;I<4;I++)
    {
        auto F=Side(C,I,6200,6200);
        for(int J:{-1,1}) Strip(M,F,J*259,16,-1550,9,3090,1,Bronze);
    }
    if(!South)
    {
        Bandstand(K,C);
        Crossing(K);
        return;
    }
    // Timber pergola over the central path.
    for(int I:{-1,1})
    {
        for(int J:{-2,-1,1,2})
        {
            FVector Post=C+East*(I*309.)+North*(J*177.);
            Box(M,Post+Up*16,24,24,327,Wood);
            K.Solid(Post,24,24,346);
        }
        Box(M,C+East*(I*309.)+Up*328,824,29,30,Wood);
        Rod(K.Middle[2],C+East*(I*293.)-North*401.+Up*319,C+East*(I*293.)+North*401.+Up*319,6,Warm);
    }
    for(int I=-9;I<=9;I++) Box(M,C+North*(I*44.)+Up*358,13,774,21,Wood);
    K.Solid(C+Up*318,829,774,64);
}
void Terrace(Kit& K,FVector C)
{
    auto& S=K.Shell[0]; auto& M=K.Middle[0];
    K.MakeBuilding({-1680,-1550,6,5,2,0,2,2,Brick,Sage,TEXT("W I L L O W   B O O K S")},C);
    K.MakeBuilding({1540,-1550,7,5,3,0,4,5,Sage,Bronze,TEXT("H E A R T H    B A K E R Y")},C);
    const FColor Paint[]={Brick,Sage,FColor(116,79,70),Slate,Cream};
    for(int I=-3;I<=3;I++)
    {
        FVector P=C+North*(I*724.)+East*1660.;
        double H=I%3?1000:1070;
        FColor Hue=Paint[(I+3)%5];
        Box(S,P,720,1360,H,Hue);
        K.Solid(P,720,1360,H+42);
        Box(S,P+Up*(H-34),724,1420,53,Cream);
        Box(S,P+Up*(H+19),722,1410,16,Slate);
        Box(S,P+North*234.+Up*H,82,162,196,Brick);
        Box(M,P+North*234.+Up*(H+196),98,176,15,Granite);
        K.Solid(P+North*234.+Up*H,100,179,212);
        for(int SideIndex:{1,3})
        {
            auto F=Side(P,SideIndex,720,1360);
            for(int Floor=0;Floor<3;Floor++)
            {
                for(int J=-1;J<=1;J++)
                {
                    double A=J*221., Z=Floor*312.+89;
                    if(!Floor && J==1) continue;
                    Strip(M,F,A,Z-12,9,156,24,206,Cream);
                    Strip(M,F,A,Z,22,135,9,181,Dark);
                    Strip(K.Middle[2],F,A,Z+8,28,120,6,164,
                        (I*3+J+Floor+11)%4?FColor(31,37,41):FColor(117,78,44));
                    Strip(M,F,A,Z+5,33,7,6,171,Slate);
                    Strip(M,F,A,Z+107,33,127,6,7,Slate);
                    Strip(M,F,A,Z-19,23,177,46,12,Limestone);
                    if(Floor==1 && !J)
                    {
                        Strip(M,F,A,Z-5,54,151,49,26,Wood);
                        K.Leaves(F.At(A,56,Z+41),52,54);
                    }
                }
            }
            Strip(M,F,221,16,12,152,34,264,Cream);
            Strip(M,F,221,16,32,124,14,242,Dark);
            Strip(M,F,221,183,41,99,8,54,Zinc);
            Strip(M,F,221,113,44,46,8,8,Bronze);
            Strip(M,F,221,271,72,190,155,21,Slate);
            Strip(K.Middle[2],F,221,263,109,49,25,8,Warm);
            K.Solid(F.At(221,72,260),190,155,38);
            K.Shelter(F.At(221,72,270),190,155);
            if(SideIndex==3)
            {
                K.Sign(F.At(102,164,10),F.N,*FString::FromInt(27+I*2),29);
                K.Pool(F.At(221,93,257),530);
            }
            Strip(M,F,-92,16,266,448,328,21,Turf);
            Strip(M,F,-92,16,433,458,19,59,Brick);
            K.Solid(F.At(-92,433,0),458,19,78);
            for(int J=-2;J<=2;J++) K.Leaves(F.At(-92+J*82,360,82),82,58);
        }
    }
    for(int J:{-1,1})
    {
        K.Tree(C+North*(J*1530.)+East*236.);
        K.Bench(C+North*(J*1130.)+East*233.,-East);
        K.Lamp(C+North*(J*480.)-East*454.);
    }
}
#include "WillowPitch.inl"
void WillowSchool(Kit& K,FVector C)
{
    auto& S=K.Shell[0]; auto& M=K.Middle[0];
    const FVector P=C+East*1350.;
    const Building Hall{0,0,15,6,3,0,3,0,Brick,Cream,TEXT("WILLOW SCHOOL")};
    K.Floors(P+Up*16,15,6,3,Hall);
    Box(S,P,4470,1800,47,Brick);
    auto F=Side(P,3,15*BayWidth,6*BayWidth);
    Strip(S,F,0,16,64,963,155,609,Brick);
    Strip(M,F,0,16,145,563,16,298,Dark);
    for(int I=-2;I<=2;I++)
        Strip(K.Middle[2],F,I*102,48,155,91,5,244,FColor(68,76,68));
    Strip(S,F,0,337,279,1160,618,49,Sage);
    Strip(M,F,0,386,563,1157,52,129,Brick);
    K.Sign(F.At(0,590,447),-East,TEXT("W I L L O W    S C H O O L"),62);
    K.Solid(F.At(0,75,0),963,161,628);
    K.Solid(F.At(0,279,332),1160,618,184);
    K.Shelter(F.At(0,279,339),1160,618);
    K.Pool(F.At(0,331,329),2900);
    for(int J:{-1,1})
    {
        for(int I=0;I<3;I++) K.Tree(C+North*(J*2510.)+East*(-2190.+I*894.));
        K.Lamp(C+North*(J*657.)-East*499.);
        K.Bench(C+North*(J*742.)-East*989.,-East);
        if(J==1) {WillowPitch(K,C);continue;}
        Box(M,C+North*(J*1520.)-East*1280.+Up*15.3,1110,2350,1,Sage);
        for(int A:{-1,1})
        {
            Box(M,C+North*(J*1520.+A*483.)-East*1280.+Up*16.6,9,2110,1,Cream);
            Box(M,C+North*(J*1520.)+East*(-1280.+A*1055.)+Up*16.6,970,9,1,Cream);
            FVector Goal=C+North*(J*1520.)+East*(-1280.+A*1010.);
            for(int B:{-1,1}) Box(M,Goal+North*(B*141.)+Up*16,10,10,178,Cream);
            Box(M,Goal+Up*194,293,10,10,Cream);
            K.Solid(Goal,293,10,204);
        }
        Box(M,C+North*(J*1520.)-East*1280.+Up*16.6,970,9,1,Cream);
    }
}
}
void BuildWest(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters)
{
    for(int I=0;I<4;I++)
    {
        Kit K(Owner,Obstacles,Shelters);
        K.R.Initialize(6317+I);
        if(I==0) Park(K,Green(),false);
        if(I==1) Park(K,Gardens(),true);
        if(I==2) Terrace(K,RowHomes());
        if(I==3) WillowSchool(K,School());
        K.Submit(K.Shell,Materials,CityPlan::Cull,true);
        K.Submit(K.Middle,Materials,28200,true);
        K.Submit(K.Detail,Materials,10600,false);
    }
}
}
