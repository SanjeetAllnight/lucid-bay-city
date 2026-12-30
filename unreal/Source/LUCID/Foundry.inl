namespace Court
{
namespace
{
const FColor Oxide(166,62,34), Safety(238,163,45), Enamel(39,88,94), Iron(54,63,66);
void Cargo(Kit& K,FVector P,FColor Paint)
{
    // Twenty-foot freight box. Doors and locking bars face the service road.
    auto& S=K.Shell[0]; auto& M=K.Middle[0]; auto& D=K.Detail[0];
    Box(S,P,244,606,258,Paint);
    K.Solid(P,244,606,258);
    for(int Sign:{-1,1})
    {
        for(int J=-11;J<=11;J++)
            Box(M,P+North*(Sign*123.)+East*(J*25.)+Up*10,6,10,238,Paint);
        for(int Z:{0,246})
            Box(M,P+North*(Sign*121.)+Up*Z,14,613,12,Iron);
        for(int End:{-1,1}) Box(M,P+North*(Sign*117.)+East*(End*299.),13,14,258,Iron);
        Box(M,P+North*(Sign*55.)+East*304+Up*10,106,6,238,Paint);
        for(int J:{25,88})
        {
            FVector Bar=P+North*(Sign*J)+East*310;
            Box(D,Bar+Up*5,4,5,247,Zinc);
            Box(D,Bar+Up*86,26,7,5,Limestone);
        }
    }
    Box(D,P+North*52+East*309+Up*182,40,3,30,Limestone);
}
void Gantry(Kit& K,FVector C)
{
    auto& S=K.Shell[0]; auto& M=K.Middle[0]; auto& L=K.Shell[2];
    for(int Sign:{-1,1})
    {
        FVector Foot=C+North*(Sign*2030.);
        Box(S,Foot+Up*16,38,5510,6,Zinc);
        Box(S,Foot+Up*30,170,1410,128,Oxide);
        K.Solid(Foot,186,1420,165);
        for(int J:{-1,1})
        {
            FVector A=Foot+East*(J*577.);
            Box(M,A+Up*20,198,236,88,Iron);
            for(int I=-3;I<=3;I++) Box(M,A+Up*112+East*(I*30.),176,13,38,Safety);
            FVector B=Foot+East*(J*197.)+Up*2650;
            Rod(S,A+Up*125,B,116,Oxide);
            for(int I=0;I<6;I++)
            {
                double T=(I+.5)/6.;
                K.Solid(Foot+East*(J*(577.-380*T))+Up*(125+420*I),160,222,450);
            }
            Rod(S,Foot+East*(J*510.)+Up*570,Foot-East*(J*265.)+Up*2200,39,Oxide);
        }
        K.Solid(Foot+Up*530,120,1020,1730);
        Box(L,Foot+Up*3106,26,26,34,FColor(229,49,25));
        FVector Beam=C+East*(Sign*197.);
        for(int Z:{2620,2980}) Box(S,Beam+Up*Z,5490,90,98,Oxide);
        for(int I=-9;I<9;I++)
            Rod(S,Beam+North*(300*I)+Up*(I%2?2680:3020),
                Beam+North*(300*(I+1))+Up*(I%2?3020:2680),38,Safety);
        Box(S,Beam+North*(-880)+Up*2680,1140,96,300,Oxide);
        K.Sign(Beam+North*(-880)+East*(Sign*53.)+Up*2830,East*Sign,TEXT("BAY   /   09"),130);
        for(int I=-13;I<=13;I++) Box(M,Beam+North*(200*I)+Up*3076,6,6,99,Zinc);
        Box(M,Beam+Up*3173,5410,7,7,Safety);
        for(int I=-2;I<=2;I++) Box(L,Beam+North*(I*860.)+Up*2602,112,46,19,Warm);
    }
    K.Solid(C+Up*2590,5500,490,600);
    for(int I=-6;I<=6;I++) Box(S,C+North*(I*439.)+Up*2650,42,395,60,Oxide);
    const FVector Lift=C+North*896;
    Box(S,Lift+Up*3060,570,620,205,Iron);
    Box(S,Lift+Up*3265,414,445,63,Safety);
    K.Solid(Lift+Up*3050,570,620,284);
    FVector Cab=Lift-East*410+Up*2390;
    Box(S,Cab,305,288,320,Enamel);
    Box(S,Cab+Up*84,310,296,192,FColor(54,76,84));
    for(int J:{-1,1}) Box(M,Cab+North*(J*142.)+Up*76,17,300,229,Safety);
    Box(S,Cab+Up*294,340,326,36,Safety);
    K.Solid(Cab,340,326,330);
    // Animated spreader and suspended load use the entire vertical shaft.
    K.Solid(Lift+Up*808,268,630,258);
    K.Solid(Lift+Up*1066,268,630,2010);
}
void FreightYard(Kit& K)
{
    const FVector C=Freight();
    Gantry(K,C);
    auto& M=K.Middle[0];
    const FColor Paint[]={Oxide,Enamel,Zinc,FColor(43,69,101),Bronze,FColor(112,47,39)};
    for(int I:{-1,1})
    {
        for(int J:{-1,1})
        {
            for(int RowIndex=0;RowIndex<4;RowIndex++)
                for(int Stack=0;Stack<1+(RowIndex+I+J+5)%3;Stack++)
                    Cargo(K,C+North*(I*(780+RowIndex*288.))+East*(J*1580.)+Up*(16+Stack*258.),
                        Paint[(RowIndex*7+Stack*5+I+2*J+6)%6]);
            K.Lamp(C+North*(I*2250.)+East*(J*2200.));
            K.Tree(C+North*(I*2510.)+East*(J*2610.));
            Box(M,C+North*(I*2580.)+East*(J*1680.)+Up*16,52,870,70,Granite);
            K.Solid(C+North*(I*2580.)+East*(J*1680.),52,870,86);
        }
        Box(M,C+North*(I*487.)+Up*15.5,12,6100,1,Safety);
        for(int J=-18;J<=18;J++)
            Box(M,C+East*(J*164.)+North*(I*524.)+Up*15.6,52,67,1,Limestone);
        K.Lamp(C+North*(I*690.)+East*2800.);
        K.Pool(C+North*(I*2030.)+East*563.+Up*680,3700,true);
    }
    // Cross-track path to the depot between the western stacks and the bridge.
    for(int I:{-1,1}) Box(M,C+East*(-980+I*143.)+Up*15.5,6130,7,1,Limestone);
    K.Sign(C-East*2770+North*735+Up*163,-East,TEXT("EAST   /   09"),43);
    Box(M,C-East*2760+North*735+Up*15,439,18,199,Iron);
    K.Solid(C-East*2760+North*735,439,18,214);
}
void Workshop(Kit& K,FVector C,int Wing)
{
    auto& S=K.Shell[0]; auto& M=K.Middle[0]; auto& D=K.Detail[0];
    const FColor Clad=Wing>0?Enamel:FColor(117,68,47);
    const double H=Wing>0?1370:980;
    Box(S,C,2210,3580,H,Clad);
    K.Solid(C,2210,3580,H,52);
    Box(S,C,2250,3620,155,Granite);
    for(int I=0;I<4;I++)
    {
        const auto Wall=Side(C,I,2210,3580);
        Strip(S,Wall,0,H-77,0,Wall.Span+88,78,103,Iron);
        Strip(M,Wall,0,H-417,6,Wall.Span,14,264,Dark);
        int Bays=I%2?8:12;
        double Width=Wall.Span/Bays;
        for(int J=0;J<Bays;J++)
        {
            const double A=(J+.5)*Width-Wall.Span*.5;
            Strip(K.Middle[2],Wall,A,H-404,15,Width-35,6,232,
                (J+I+Wing+2)%5?FColor(71,72,64):FColor(116,88,51));
            Strip(M,Wall,A,H-300,20,Width,8,14,Iron);
            Strip(M,Wall,A,H-404,20,8,9,232,Iron);
            Strip(M,Wall,A-Width*.5,16,21,24,42,H-45,Iron);
            if(I!=1) for(int Rib=1;Rib<9;Rib++)
                Strip(D,Wall,A-Width*.5+Rib*Width/9,155,4,6,10,H-580,Clad);
        }
    }
    // North lights on the production hall roof.
    for(int J=-2;J<=2;J++)
    {
        FVector P=C+East*(J*660.)+Up*H;
        Box(S,P,2110,516,236,Iron);
        Box(S,P-East*259+Up*21,2040,6,181,Enamel);
        for(int I=-5;I<=5;I++) Box(M,P-East*263+North*(I*190.)+Up*16,10,9,196,Zinc);
        Box(S,P+Up*236,2150,550,22,Zinc);
        K.Solid(P,2150,550,258);
    }
    auto Face=Side(C,1,2210,3580);
    Strip(S,Face,0,488,215,2240,480,48,Iron);
    Strip(M,Face,0,488,455,2240,9,51,Safety);
    K.Solid(Face.At(0,215,480),2240,478,62);
    K.Shelter(Face.At(0,215,488),2240,480);
    for(int J=-1;J<=1;J++)
    {
        double A=J*690.;
        Strip(M,Face,A,15,40,504,46,439,Dark);
        if(J!=0) Strip(M,Face,A,121,67,409,14,304,Zinc);
        if(J!=0) for(int I=0;I<17;I++) Strip(D,Face,A,133+I*17,76,408,7,4,Iron);
        Strip(M,Face,A,15,154,509,311,106,Granite);
        K.Solid(Face.At(A,154,0),510,312,121);
        for(int I:{-1,1})
        {
            Strip(M,Face,A+I*229,16,312,41,22,130,Dark);
            Strip(M,Face,A+I*264,16,393,28,28,122,Safety);
            Strip(M,Face,A+I*264,91,393,30,30,22,Iron);
            K.Solid(Face.At(A+I*264,393,0),30,30,138);
            Strip(M,Face,A+I*264,15.5,1190,11,1520,1,Safety);
            Strip(M,Face,A+I*119,282,79,88,7,53,Dark);
        }
        K.Sign(Face.At(A,461,84),East,*FString::Printf(TEXT("DOCK   %02d"),(Wing>0?5:2)+J),42);
        Strip(K.Middle[2],Face,A,478,290,178,22,10,Warm);
        K.Pool(Face.At(A,290,475),3100,Wing>0);
    }
    auto West=Side(C,3,2210,3580);
    Strip(M,West,0,195,51,1840,24,290,Iron);
    K.Sign(West.At(0,340,68),-East,Wing>0?TEXT("BAY   TOOL   WORKS"):TEXT("DISPATCH    /    09"),118);
}
void Works(Kit& K)
{
    FVector C=Depot();
    for(int I:{-1,1})
    {
        Workshop(K,C+North*(I*1540.)-East*870.,I);
        K.Tree(C+North*(I*813.)-East*2870.);
        K.Bench(C+North*(I*1300.)-East*2870.,-East);
        K.Lamp(C+North*(I*2680.)+East*2400.);
        Box(K.Middle[0],C+North*(I*309.)+Up*15.3,12,6040,1,Safety);
        for(int Z:{716,817})
            Box(K.Shell[0],C+East*(-160.+I*79.)+Up*Z,920,59,64,Zinc);
    }
    // Wall-mounted service jib beside the north dispatch bay.
    FVector Base=C+North*2540.+East*955.;
    auto& S=K.Shell[0];
    Box(S,Base+Up*532,85,95,815,Oxide);
    Box(S,Base+East*700.+Up*982,79,1460,92,Safety);
    Rod(S,Base+Up*1310,Base+East*1340.+Up*1050,32,Iron);
    K.Solid(Base+Up*532,85,95,815);
    K.Solid(Base+East*700.+Up*980,79,1460,367);
    const FVector Hook=Base+East*1180.;
    Box(S,Hook+Up*878,119,177,109,Oxide);
    for(int I:{-1,1}) Rod(K.Middle[0],Hook+East*(I*41.)+Up*355,Hook+East*(I*41.)+Up*895,7,Dark);
    Box(S,Hook+Up*313,54,120,75,Safety);
    Rod(K.Middle[0],Hook+Up*323,Hook+Up*267,13,Dark);
    Rod(K.Middle[0],Hook+Up*267,Hook+Up*283+East*28.,12,Dark);
    K.Solid(Hook+Up*255,119,177,730);
    Box(K.Shell[0],C-East*160.+Up*650,920,398,62,Oxide);
    K.Solid(C-East*160.+Up*650,920,398,240);
    for(int J=-3;J<=3;J++) Box(K.Middle[0],C+North*(J*138.)-East*160+Up*710,16,329,191,Iron);
}
}
void BuildFoundry(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters)
{
    for(int I=0;I<2;I++)
    {
        Kit K(Owner,Obstacles,Shelters);
        K.R.Initialize(9021+I);
        if(I==0) FreightYard(K); else Works(K);
        K.Submit(K.Shell,Materials,I==0?86000:CityPlan::Cull,true);
        K.Submit(K.Middle,Materials,27000,true);
        K.Submit(K.Detail,Materials,9400,false);
    }
}
}
