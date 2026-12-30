// Street furniture shares the district material set and the live signal clock.
namespace Court
{
namespace
{
const FColor RouteBlue(28,66,112), RoadWhite(209,209,190), TaxiYellow(244,171,27);
const TCHAR* CrossNames[]={TEXT("CANAL AVE"),TEXT("EXCHANGE AVE"),TEXT("CANAL AVE"),TEXT("LANTERN QUAY"),TEXT("CANAL AVE")};
const FColor LineColour[]={Magenta,Cyan,Coral,GoldLight,Mint};

void PaintArrow(Batch& Paint,FVector OriginPoint,FVector Along,FVector Right,bool Turn)
{
    auto Bar=[&](FVector A,FVector B,double Width)
    {
        FVector Len=B-A;
        FVector Sideways=FVector::CrossProduct(Up,Len.GetSafeNormal())*Width;
        Paint.Face(A-Sideways*.5,Len,Sideways,RoadWhite);
    };
    FVector Bend=OriginPoint+Along*(Turn?65.:188.);
    Bar(OriginPoint-Along*128.,Bend,22);
    FVector Point=Bend;
    if(Turn) { Point+=Right*131.; Bar(Bend-Along*4.,Point-Along*4.,22); }
    for(int I:{-1,1})
        Bar(Point,Point-(Turn?Right:Along)*77.+(Turn?Along:Right)*(I*54.),22);
}

void CornerRamps(Kit& K,FVector C)
{
    using namespace Roads;
    auto& M=K.Middle[0];
    for(int D=0;D<4;D++)
    {
        FVector Out=Side(C,D,0,0).N, Along(-Out.Y,Out.X,0);
        for(int J:{-1,1})
        {
            FVector Start=C+Out*RampStart+Along*(J<0?-PadMax:PadMin);
            FVector Run=Out*(RampEnd-RampStart)+Up*15., Width=Along*(PadMax-PadMin);
            M.Face(Start,Run,Width,Granite);
            // Close the two triangular flanks without raising a wall above the slope.
            auto Flank=[&](FVector A,FVector B,FVector V)
            {
                M.Face(A,B,V,Slate);
                M.V.Last()=M.V[M.V.Num()-2];
            };
            Flank(Start,Out*180.,Run);
            Flank(Start+Width,Run,Out*180.);
            // Tactile warning strips across each flush crossing.
            M.Face(Start+Run*.73+Up*.6,Run*.24,Width,TaxiYellow);
            for(int I=0;I<10;I++)
                K.Detail[0].Face(Start+Run*.75+Up*1.+Along*(I*21.+6.),Run*.2,Along*6.,Bronze);
        }
    }
}

void SignalArm(Kit& K,FVector C,int Dir,bool Turns)
{
    auto& S=K.Shell[0]; auto& M=K.Middle[0]; auto& L=K.Shell[2];
    const FVector Travel=Side(C,Dir,0,0).N;
    const FVector Right(-Travel.Y,Travel.X,0);
    const FVector Base=C-Travel*952.+Right*938.;
    Box(S,Base+Up*15,33,33,74,Slate);
    Box(S,Base+Up*89,17,17,582,Zinc);
    K.Solid(Base,34,34,671);
    const FVector Joint=Base+Up*628;
    Rod(S,Joint,Joint-Right*888.,24,Slate);
    Rod(M,Joint-Up*109,Joint-Right*186.,13,Zinc);
    const bool NS=Dir%2==0;
    for(int I=0;I<(Turns?2:1);I++)
    {
        FVector Head=Joint-Right*(I?418.:751.)-Up*180;
        Box(S,Head,58,58,178,Dark);
        for(int J=0;J<3;J++)
        {
            FVector Lens=Head-Travel*30.+Up*(29.+J*48.);
            Box(M,Lens,NS?6:39,NS?39:6,39,Slate);
            Box(M,Lens-Travel*11.+Up*21,53,53,5,Dark);
        }
        // M_lamps slides this face by 48 cm per phase, as on the imported poles.
        FVector P=Head-Travel*37.+Up*(NS?109.:13.);
        L.Face(P+Right*16.,-Right*32.,Up*32.,NS?FColor(255,43,23):FColor(73,255,190));
    }
    FVector Arm=Joint-Right*446.-Up*184;
    K.Solid(Arm,NS?115:930,NS?930:115,213);
    Box(M,Base-Right*32.+Up*247,53,53,74,Dark);
    Box(L,Base-Right*60.+Up*265,NS?24:5,NS?5:24,29,FColor(255,99,50));
    if(Turns)
    {
        for(int Offset:{1760,2970})
            for(int LaneIndex=0;LaneIndex<2;LaneIndex++)
                PaintArrow(M,C-Travel*Offset+Right*(LaneIndex?516.:186.)+Up*1.4,Travel,Right,LaneIndex!=0);
        Rod(M,C-Travel*1370.+Right*347.+Up*.7,C-Travel*2440.+Right*347.+Up*.7,4,RoadWhite);
    }
}

void StopShelter(Kit& K,FVector C,int Id)
{
    const FVector Along=North*Roads::Facing(Id), Across=East*Roads::Facing(Id);
    auto& S=K.Shell[0]; auto& M=K.Middle[0]; auto& L=K.Middle[2];
    const FColor Hue=LineColour[Id%Roads::HubCount];
    // Keep the through walk behind the shelter. The paved apron occupies
    // the former gutter and its open face looks into the waiting bay.
    FVector P=C+Along*Roads::StopAlong+Across*898.;
    Box(S,P-Across*69.,1820,164,15,Granite);
    S.Face(P-Along*910.-Across*218.,Along*1820.,Across*67.+Up*15.,Granite);
    Box(S,P+Up*319,930,245,24,Marine);
    Box(M,P+Up*343,934,251,7,Zinc);
    Box(L,P-Across*123.+Up*323,931,5,12,Hue);
    Box(L,P-Across*51.+Up*312,675,8,7,Warm);
    K.Solid(P+Up*310,940,251,42);
    K.Shelter(P+Up*319,930,245);
    for(int Sign:{-1,1})
    {
        FVector Leg=P+Along*(Sign*411.);
        Box(S,Leg+Up*15,20,26,307,Marine);
        K.Solid(Leg,20,26,320);
        Rod(M,Leg+Up*232,Leg-Across*101.+Up*316,9,Marine);
    }
    Box(S,P+Across*22.+Up*155,849,18,142,RouteBlue);
    K.Solid(P+Across*22.+Up*155,849,18,142);
    K.Sign(P+Across*9.+Up*247,-Across,Districts::StopNames[Id],49);
    K.Sign(P+Across*35.+Up*247,Across,Districts::StopNames[Id],49);
    const FString Route=FString::Printf(TEXT("%s   /   TO %s"),Districts::BusLines[Id%Roads::HubCount],
                                        Districts::StopNames[Roads::Opposite(Id)]);
    for(int Sign:{-1,1})
    {
        const FVector Face=P+Across*(22.+Sign*12.);
        K.Sign(Face+Up*194,Across*Sign,*Route,30);
        Box(L,Face+Up*164,712,3,5,Hue);
    }
    K.Bench(P-Across*27.,-Across);
    K.Pool(P-Across*110.+Up*304,360,true);
    FVector Pole=P+Along*632.-Across*60.;
    Box(S,Pole+Up*15,13,13,326,Zinc);
    Box(S,Pole+Up*261,26,114,118,RouteBlue);
    Box(L,Pole+Up*365,31,119,11,Hue);
    for(int Sign:{-1,1}) K.Sign(Pole+Along*(Sign*17.)+Up*311,Along*Sign,Districts::BusLines[Id%Roads::HubCount],54);
    K.Solid(Pole,32,117,377);
    // Street names and a route badge on the outbound side.
    FVector Blade=C+Along*1460.+Across*945.;
    Box(S,Blade+Up*15,13,13,379,Slate);
    Box(S,Blade+Up*338,14,442,78,Marine);
    for(int Sign:{-1,1}) K.Sign(Blade+Along*(Sign*10.)+Up*377,Along*Sign,Id<Roads::HubCount?CrossNames[Id]:Districts::StopNames[Id],42);
    K.Solid(Blade,14,14,396);
    K.Solid(Blade+Up*337,14,442,82);
    for(int I=-6;I<=6;I++)
        Box(M,P+Along*(I*133.)-Across*507.+Up*1.,78,11,1,TaxiYellow);
    for(int I:{-1,1}) Box(M,P+Along*(I*895.)-Across*330.+Up*1.,13,357,1,TaxiYellow);
}

void CurbBay(Kit& K,FVector C,int Id,bool Taxi)
{
    const FVector Along=North*Roads::Facing(Id), Across=East*Roads::Facing(Id);
    auto& S=K.Shell[0]; auto& M=K.Middle[0];
    const bool Freight=Id==2 && !Taxi;
    const FColor Paint=Taxi?TaxiYellow:RoadWhite;
    const int Sign=Taxi?-1:1;
    FVector P=C+Along*(Taxi?Roads::TaxiAlong:Roads::ParkAlong)+Across*(Sign*553.);
    for(int I=-1;I<=1;I++)
    {
        FVector Line=P+Along*(I*745.);
        Box(M,Line+Up*1.,12,242,1,Paint);
        if(Taxi || Freight)
            for(int J=0;J<4;J++)
                Box(M,Line+Along*(J*131.-190.)+Across*(Sign*126.)+Up*1.,72,9,1,Paint);
    }
    for(int I=-4;I<=4;I++)
        Box(M,P+Along*(I*167.)-Across*(Sign*121.)+Up*1.,88,10,1,Paint);
    FVector Pole=P+Across*(Sign*390.);
    Box(S,Pole+Up*15,14,14,348,Zinc);
    Box(S,Pole+Up*265,15,165,104,Taxi?TaxiYellow:RouteBlue);
    K.Solid(Pole,16,16,369);
    K.Solid(Pole+Up*265,16,165,104);
    for(int J:{-1,1})
        K.Sign(Pole+Along*(J*11.)+Up*317,Along*J,Taxi?TEXT("TAXI"):Freight?TEXT("LOAD"):TEXT("P"),Taxi||Freight?47:76);
    // Keep the lane edge open at each entry. End caps show which side
    // to enter from while the kerb remains clear for passenger access.
    for(int I:{-1,1})
    {
        FVector End=P+Along*(I*745.)+Up*1.2;
        FVector Tip=End+Along*(I*260.)+Across*(Sign*119.);
        Rod(M,End-Across*(Sign*121.),Tip,8,Paint);
        for(int J=1;J<=3;J++)
            Box(M,End+Along*(I*58.*J)+Across*(Sign*57.),10,111-J*23,1,Paint);
    }
    if(!Taxi)
    {
        for(int I:{-1,1})
        {
            FVector Block=P+Along*(I*368.)+Across*95.+Up*1;
            Box(M,Block,170,19,11,Granite);
            for(int J:{-1,1}) Box(M,Block+Along*(J*46.)+Up*11.,34,19,1,TaxiYellow);
        }
    }
}
}
void BuildTransport(AActor* Owner,UMaterialInterface** Materials,TArray<FBox>& Obstacles,TArray<FBox>& Shelters)
{
    using namespace Roads;
    // Give signals and shelters local bounds, separate from adjacent streets.
    constexpr int Cluster=2;
    for(int X=-Extent;X<=Extent;X+=Cluster)
    for(int Y=-Extent;Y<=Extent;Y+=Cluster)
    {
        Kit K(Owner,Obstacles,Shelters);
        for(int I=X;I<X+Cluster;I++) for(int J=Y;J<Y+Cluster;J++)
        {
            Node A{I,J};
            if(!A.Valid()) continue;
            FVector C(A.X(),A.Y(),0);
            int Id=StationAt(A);
            if(Id>=0)
            {
                FVector Origin=C+North*(Id<HubCount?0.:double(Pitch));
                StopShelter(K,Origin,Id);
                CurbBay(K,Origin,Id,true);
                if(Id<HubCount) CurbBay(K,Origin,Id,false);
            }
            if(Quay(A) && !Roads::Bridge(A))
            {
                // The centre stays clear for people walking onto the pier.
                for(int Sign:{-1,1})
                {
                    FVector Gate=C+North*526.+East*(Sign*330.)+Up*15;
                    Box(K.Shell[0],Gate,25,25,104,Marine);
                    Box(K.Middle[2],Gate+Up*78,26,26,12,Warm);
                    K.Solid(Gate,25,25,104);
                }
                FVector Post=C+North*598.+East*719.+Up*15;
                Box(K.Shell[0],Post,16,16,312,Slate);
                Box(K.Shell[0],Post+Up*243,17,393,75,RouteBlue);
                K.Sign(Post+North*11.+Up*281,North,TEXT("FOOT ACCESS"),40);
                K.Solid(Post,16,16,318);
                K.Solid(Post+Up*243,17,393,75);
            }
            if(Ramps(A)) CornerRamps(K,C);
            if(!Controlled(A) || (AbsCoord(I)<=3 && AbsCoord(J)<=1)) continue;
            for(int D=0;D<4;D++)
            {
                Node From=A.Next((D+2)%4);
                if(!Link(From,D)) continue;
                SignalArm(K,C,D,TurnLane(From,D));
            }
        }
        if(K.Shell[0].V.IsEmpty() && K.Middle[0].V.IsEmpty()) continue;
        K.Submit(K.Shell,Materials,39800,true);
        K.Submit(K.Middle,Materials,29900,false);
        K.Submit(K.Detail,Materials,22700,false);
    }
}
}
