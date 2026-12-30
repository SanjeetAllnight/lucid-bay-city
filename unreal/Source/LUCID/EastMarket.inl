namespace Court
{
namespace
{
const FColor Coral(204,47,42), Indigo(51,45,74), Cyan(24,164,183),
    Magenta(203,38,102), GoldLight(217,137,49), Mint(54,157,112);

// The peripheral imported towers have a blank 5 m base. Keep their original
// materials above the lintel and batch the ground-floor bays with the street.
void ShopRun(Batch* Parts,const Frontage& F,int SideIndex,int Count,int Seed,bool Night)
{
    auto& Glass=Parts[3]; auto& L=Parts[2]; auto& S=Parts[0];
    const FColor Palette[]={Cyan,GoldLight,Coral,Mint,Magenta,Warm};
    double Width=F.Span/Count;
    int Units=Count/3;
    for(int I=0;I<Units;I++)
    {
        const int Code=(Seed+I*7+SideIndex*3)%24;
        const FColor Glow=Palette[Code%6];
        double Start=I*3*Width-F.Span*.5;
        for(int J=0;J<3;J++)
        {
            double A=Start+J*Width;
            Glass.Face(F.At(A,7,28),F.U*Width,Up*304,FColor(16+32*(Code%8),88+Code*3,((6-SideIndex)%4)*64));
            Glass.ShopUV(J,3);
            if(Night) Strip(S,F,A,15,13,17,21,327,Slate);
            else S.Face(F.At(A-8,12,15),F.U*17,Up*327,Slate);
            if(Night)
            {
                Strip(S,F,A+Width*.5,262,16,Width,13,9,Slate);
                if(J==1)
                {
                    Strip(S,F,A+Width*.5,28,17,6,15,233,Zinc);
                    for(int Dir:{-1,1}) Strip(S,F,A+Width*.5+Dir*17,94,28,4,8,67,Limestone);
                }
            }
        }
        const double Mid=Start+1.5*Width;
        if(!Night)
        {
            // The outer shops sit against opaque podiums. Only expose the
            // fascia, lip, soffit and top of each canopy to the street.
            const FVector Span=F.U*(Width*3);
            S.Face(F.At(Start,26,335),Span,Up*121,Code%2?Indigo:Dark);
            L.Face(F.At(Start+14,29,344),F.U*(Width*3-28),Up*7,Glow);
            S.Face(F.At(Start,114,318),Span,Up*19,Slate);
            S.Face(F.At(Start,114,337),Span,-F.N*113,Zinc);
            S.Face(F.At(Start,1,318),Span,F.N*113,Slate);
            L.Face(F.At(Start+Width*.5,77,316),F.U*(Width*2),F.N*15,Code%3?Warm:Glow);
            continue;
        }
        Strip(S,F,Mid,335,9,Width*3,34,121,Code%2?Indigo:Dark);
        Strip(L,F,Mid,344,28,Width*3-29,6,7,Glow);
        Strip(S,F,Mid,318,52,Width*3-5,124,19,Code%2?Zinc:Slate);
        Strip(L,F,Mid,309,88,Width*2,13,9,Code%3?Warm:Glow);
        if(Night)
        {
            Strip(L,F,Mid,438,29,Width*3-29,6,6,Glow);
            for(int J:{-1,1}) Strip(L,F,Mid+J*(Width*1.5-17),350,29,6,5,90,Glow);
        }
    }
    Strip(S,F,0,15,7,F.Span,26,18,Granite);
    Strip(S,F,0,453,12,F.Span,51,24,Zinc);
}
void LanternString(Kit& K,FVector OriginPoint,FVector Along,FColor Hue)
{
    K.Pool(OriginPoint+Up*305,2650,Along.X>.5);
    auto Point=[&](int J){ return OriginPoint+Along*(J*83.)+Up*(365.+J*J*1.73); };
    for(int J=-5;J<=5;J++)
    {
        if(J<5) Rod(K.Middle[0],Point(J),Point(J+1),3,Slate);
        if(J%2==0)
        {
            Box(K.Middle[0],Point(J)-Up*11,23,23,11,Dark);
            Box(K.Middle[2],Point(J)-Up*48,34,34,37,Hue);
            Box(K.Middle[0],Point(J)-Up*53,24,24,5,Dark);
        }
    }
}
void Concession(Kit& K,FVector P,int Sign,int Variant)
{
    auto& M=K.Middle[0];
    const auto F=Side(P,Sign>0?2:0,121,388);
    Box(M,P+Up*15,121,388,87,Variant%2?Indigo:Wood);
    Box(M,P+Up*102,138,405,9,Limestone);
    for(int J:{-1,1}) Strip(M,F,J*180,104,-69,9,9,158,Wood);
    Strip(M,F,0,247,-45,432,194,27,Variant%2?Marine:Coral);
    for(int J=-4;J<=4;J+=2) Strip(M,F,J*46,244,-45,19,196,32,Cream);
    Strip(K.Detail[2],F,0,230,4,311,8,12,Warm);
    for(int I=-2;I<=2;I++)
    {
        Strip(M,F,I*67,111,-49,62,78,13,Wood);
        for(int J=-1;J<=1;J++)
            Strip(K.Detail[0],F,I*67+J*17,124,-45,13,37,16,I%2?Coral:Rope);
    }
    K.Solid(P,151,417,274);
}
void Palace(Kit& K,FVector C)
{
    auto F=Side(C,0,5450,5450);
    auto& M=K.Middle[0]; auto& L=K.Middle[2];
    // Twin neon fins frame the entry. Keep the centre open to the arcade.
    for(int Sign:{-1,1})
    {
        double A=Sign*626.;
        Strip(M,F,A,15,127,155,249,1820,Indigo);
        K.Solid(F.At(A,127,0),249,155,1840);
        for(int J=-1;J<=1;J++)
            Strip(L,F,A+J*43,82,257,16,9,1810-143*FMath::Abs(J),J?Coral:GoldLight);
        Strip(L,F,A,1740,128,161,259,11,GoldLight);
    }
    for(int J=0;J<3;J++)
    {
        Strip(M,F,0,472+J*56,185,1540-J*86,374,51,Indigo);
        Strip(L,F,0,475+J*56,375,1538-J*86,12,15,Magenta);
    }
    Strip(M,F,0,641,124,1190,241,291,Slate);
    Strip(L,F,0,932,126,1200,254,21,GoldLight);
    K.Sign(F.At(0,249,793),North,TEXT("P A L A C E"),135);
    K.Sign(F.At(0,384,559),North,TEXT("LATE SHOW     /     SCREEN  02"),44);
    for(int J=-11;J<=11;J++) Strip(L,F,J*54,459,316,13,13,16,Warm);
    K.Solid(F.At(0,185,451),390,1540,501);
    K.Shelter(F.At(0,185,466),372,1260);
    K.Pool(F.At(0,272,441),3400);
}
void MarketHall(Kit& K,FVector C,bool Cinema)
{
    const TCHAR* Shops[]={TEXT("ORCHARD"),TEXT("RADIO  8"),TEXT("MOON TEA"),TEXT("LITTLE SEOUL"),
        TEXT("VINYL CLUB"),TEXT("REFLEX"),TEXT("NIGHT OWL"),TEXT("RED LANTERN"),
        TEXT("LOTUS"),TEXT("LENS LAB"),TEXT("TICKET OFFICE"),TEXT("PINBALL")};
    for(int X:{-1,1}) for(int Y:{-1,1})
    {
        FVector P=C+FVector(X*1570.,Y*1570.,0);
        Box(K.Shell[0],P,2270,2270,498,Dark);
        K.Solid(P,2270,2270,500,56);
        for(int I=0;I<4;I++)
        {
            auto Face=Side(P,I,2270,2270);
            const int Seed=(Cinema?11:2)+(X+1)*2+Y+1+I*3;
            ShopRun(K.Middle,Face,I,9,Seed,true);
            for(int J=-1;J<=1;J++)
            {
                K.Sign(Face.At(J*2270./3.,33,393),Face.N,Shops[(Seed+J+12)%12],54);
                if(J==0) K.Pool(Face.At(0,90,301),840,Seed%2==0);
            }
        }
    }
    // Close the gap underneath the preserved four-tower skyline.
    Box(K.Shell[0],C+Up*468,5410,5410,55,Indigo);
    K.Solid(C+Up*302,5420,5420,223);
    K.Solid(C+Up*510,5480,5480,Cinema?5340:6360);
    K.Shelter(C+Up*452,5410,5410);
    for(int I=-3;I<=3;I++)
    {
        if(I==0) continue;
        LanternString(K,C+North*(I*730.),East,Cinema?Magenta:GoldLight);
        LanternString(K,C+East*(I*730.),North,I%2?Cyan:Coral);
        for(int J:{-1,1}) Concession(K,C+East*(I*730.)+North*(J*291.),J,I+4);
    }
    for(int I:{0,1,2,3})
    {
        auto F=Side(C,I,6190,6190);
        Strip(K.Middle[0],F,0,15.3,-1545,383,3090,1,Granite);
        for(int J:{-1,1}) Strip(K.Middle[2],F,J*187,16.5,-1600,4,2880,1,Cinema?Magenta:Warm);
        if(Cinema && I==0) continue;
        Strip(K.Middle[0],F,0,409,-268,963,169,122,Indigo);
        Strip(K.Middle[2],F,0,522,-268,990,176,9,Cinema?Cyan:Coral);
        K.Sign(F.At(0,-178,468),F.N,Cinema?TEXT("P A L A C E    L A N E"):TEXT("L A N T E R N    A R C A D E"),56);
        auto D=F.Size(967,175);
        K.Solid(F.At(0,-268,409),D.X,D.Y,129);
    }
    if(Cinema) Palace(K,C);
    for(int I:{-1,1})
    {
        // Illuminated wayfinding panels under the two dark cross passages.
        FVector P=C+North*(I*1350.)+Up*401;
        Box(K.Middle[0],P,38,716,65,Indigo);
        Box(K.Middle[2],P-Up*5,43,723,6,Cyan);
        K.Sign(P-North*23.+Up*33,-North,
            Cinema?TEXT("LANTERN ARCADE   /   METRO"):TEXT("EAST MARKET   /   METRO"),36);
        K.Sign(P+North*23.+Up*33,North,
            Cinema?TEXT("THEATRE   /   BOX OFFICE"):TEXT("PALACE LANE   /   CINEMA"),36);
        Rod(K.Middle[0],P,P+Up*82,8,Zinc);
    }
}
void MarketStation(Kit& K)
{
    // Platform tracks the fixed-height railway, independent of street grade.
    auto& S=K.Shell[0]; auto& M=K.Middle[0]; auto& L=K.Middle[2];
    const FVector P(4490,36000,0);
    Box(S,P+Up*685,667,5520,82,Marine);
    for(int I=-5;I<=5;I++)
    {
        Box(S,P+East*(I*480.)+Up*658,662,24,29,Zinc);
        Box(L,P+East*(I*480.)+Up*650,421,11,8,Cyan);
    }
    Box(M,P-North*330.+Up*548,44,1720,146,Indigo);
    Box(L,P-North*330.+Up*539,54,1730,9,Cyan);
    K.Sign(P-North*357.+Up*616,-North,TEXT("M   /   EAST MARKET"),94);
    K.Solid(P-North*330.+Up*539,54,1730,150);
    Box(S,P+Up*767,682,5520,17,Limestone);
    Box(L,P+North*305.+Up*785,14,5520,4,GoldLight);
    Box(S,P+Up*1235,745,5570,46,Marine);
    for(int Sign:{-1,1})
    {
        Box(L,P+North*(Sign*364.)+Up*1243,21,5570,12,Cyan);
        Box(L,P+North*(Sign*204.)+Up*1226,39,5490,11,Warm);
        Box(S,P+North*(Sign*181.)+Up*1240,114,5480,79,Zinc);
    }
    for(int I=-5;I<=5;I++)
    {
        FVector Q=P+East*(I*510.);
        Box(S,Q-North*252.+Up*780,33,33,460,Marine);
        Box(S,Q+Up*1191,656,35,44,Marine);
        Box(M,Q-North*317.+Up*783,15,503,99,Slate);
        if(I%2==0) Box(M,Q-North*111.+Up*818,71,321,29,Wood);
        if(I%2==0) K.Pool(Q+Up*678,4380,true);
    }
    for(int I:{-1,1})
    {
        FVector Q=P+East*(I*2260.);
        Box(S,Q-North*402.+Up*16,272,565,765,Slate);
        Box(M,Q-North*543.+Up*27,23,247,267,Zinc);
        Box(L,Q-North*558.+Up*272,11,272,15,Cyan);
        Box(M,Q-North*549.+Up*318,24,517,113,Indigo);
        K.Sign(Q-North*565.+Up*372,-North,TEXT("M   /   MARKET"),52);
        K.Solid(Q-North*402.,297,565,785);
    }
    Box(M,P-North*336.+Up*890,38,2250,293,Indigo);
    K.Sign(P-North*360.+Up*1032,-North,TEXT("E A S T    M A R K E T"),144);
    Box(L,P-North*359.+Up*904,12,2220,9,GoldLight);
    K.Solid(P+Up*674,775,5590,660);
    for(int I:{-1,1})
    {
        FVector Q=P+East*(I*1400.);
        K.Solid(Q+North*610.,222,147,795);
        Box(S,Q+North*324.+Up*633,621,133,76,Marine);
    }
    K.Shelter(P+Up*604,682,5520);
}
void Directory(Kit& K,FVector P,FVector Direction)
{
    Frontage F{P,Direction,FVector(-Direction.Y,Direction.X,0),294};
    Strip(K.Middle[0],F,0,16,0,312,31,255,Indigo);
    Strip(K.Middle[2],F,0,268,0,325,36,7,Cyan);
    const TCHAR* Lines[]={TEXT("N    NORTH HEIGHTS"),TEXT("E    FOUNDRY EAST"),TEXT("S    SOUTHBANK"),TEXT("W    WEST END")};
    for(int I=0;I<4;I++) K.Sign(F.At(0,18,220-I*48),Direction,Lines[I],25);
    FVector Size=F.Size(312,31);
    K.Solid(P,Size.X,Size.Y,277);
}
}
void BuildMarket(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters)
{
    // Mount station names directly on the existing West Station girders.
    // The original rail is level at 8 m, independent of the survey slope.
    Kit West(Owner,Obstacles,Shelters);
    for(int Sign:{-1,1})
    {
        const FVector N=North*Sign;
        for(int J:{-1,1})
        {
            FVector P=FVector(5100,J*2210.,0)+N*276.;
            P.Z=747.-AtGrade(P).Z;
            Box(West.Shell[0],P,21,1550,118,Indigo);
            Box(West.Shell[2],P+Up*4,29,1556,7,Cyan);
            West.Sign(P+N*13.+Up*62,N,TEXT("M    WEST STATION    /    02"),75);
        }
    }
    West.Submit(West.Shell,Materials,14500,false);
    for(int I=0;I<2;I++)
    {
        Kit K(Owner,Obstacles,Shelters);
        FVector C=I?Theatre():Arcade();
        MarketHall(K,C,I!=0);
        if(!I) MarketStation(K);
        Directory(K,C-North*2950.+East*928.,-North);
        for(int J:{-1,1})
        {
            K.Tree(C+North*(J*2830.)-East*2820.);
            K.Bench(C+North*(J*2910.)-East*2320.,North*J);
        }
        K.Submit(K.Shell,Materials,34000,true);
        K.Submit(K.Middle,Materials,18600,true);
        K.Submit(K.Detail,Materials,7200,false);
    }
}
void MarketFront(Batch* Parts,FVector C,int Seed)
{
    for(int I=0;I<4;I++)
    {
        const auto F=Side(C,I,5412,5412);
        ShopRun(Parts,F,I,15,Seed,false);
        for(int J:{-1,1})
        {
            double A=J*2380.;
            Strip(Parts[0],F,A,416,83,46,164,547,Indigo);
            Strip(Parts[2],F,A,459,158,49,11,456,(Seed+I)%2?Coral:Cyan);
            for(int H=0;H<4;H++)
                Strip(Parts[2],F,A,471+H*112,89,49,78,54,(Seed+I)%2?Warm:Magenta);
        }
    }
}
}
