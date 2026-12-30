// Animated detail shares the kit's grade and local frames. Only rebuild
// topology when the player moves between neighbourhoods.
namespace Court
{
void Animate(UProceduralMeshComponent* Mesh,FVector Eye,double T,double Shift,
    float Rain,float Work,float Stores,float Night)
{
    Batch Solid,Light;
    const FColor Steel(75,88,95),Yellow(228,153,48),Rust(153,60,33);
    auto Near=[&](FVector P){return FVector::DistSquared2D(Eye,P)<16000.*16000.;};
    const double Wind=.42+.58*Rain;
    if(Near(Freight()))
    {
        FVector Lift=Freight()+North*896.;
        double LiftZ=808+629*(1.-cos(Shift*.39));
        for(int I:{-1,1}) for(int J:{-1,1})
        {
            FVector A=Lift+North*(I*108.)+East*(J*277.);
            Rod(Solid,A+Up*(LiftZ+260),A+Up*3080,9,Dark);
        }
        FVector P=Lift+Up*LiftZ;
        Box(Solid,P+Up*258,267,628,74,Yellow);
        Box(Solid,P,244,606,258,Rust);
        for(int Sign:{-1,1})
        {
            for(int J=-11;J<=11;J++) Box(Solid,P+North*(Sign*123.)+East*(J*25.)+Up*10,6,10,238,Rust);
            for(int J:{25,88}) Box(Solid,P+North*(Sign*J)+East*307+Up*5,4,5,247,Zinc);
        }
    }
    if(Near(Depot()))
    {
        for(int Wing:{-1,1})
        {
            FVector C=Depot()+North*(Wing*1540.)-East*870.;
            auto F=Side(C,1,2210,3580);
            double H=304-296*Work;
            Strip(Solid,F,0,425-H,67,409,14,H,Zinc);
            for(int I=0;I<17;I++) Strip(Solid,F,0,425-H*(I+.5)/17,76,408,7,H*.012,Steel);
            FVector Vent=C+East*1799+Up*(Wing>0?1170.:780.);
            Box(Solid,Vent-North*8,286,32,280,Dark);
            Vent+=Up*140+East*25;
            for(int I=0;I<7;I++)
            {
                double A=I*2.*UE_PI/7+Shift*4.;
                FVector R=North*cos(A)+Up*sin(A);
                Rod(Solid,Vent+R*25,Vent+R*121,26,Zinc);
            }
            Rod(Solid,Vent-East*26,Vent+East*16,53,Steel);
        }
        // Lattice construction crane bolted to the production hall.
        FVector Base=Depot()+North*1540-East*870+Up*1600;
        FVector Head=Base+Up*1950;
        for(int I:{-1,1}) for(int J:{-1,1})
            Rod(Solid,Base+FVector(86*I,86*J,0),Head+FVector(86*I,86*J,0),19,Yellow);
        for(int I=0;I<10;I++) for(int J:{-1,1})
        {
            FVector A=Base+Up*(195*I);
            double K=I%2?86.:-86.;
            Rod(Solid,A+FVector(K,86*J,0),A+FVector(-K,86*J,195),10,Yellow);
            Rod(Solid,A+FVector(86*J,K,0),A+FVector(86*J,-K,195),10,Yellow);
        }
        FVector Axis=FRotator(0,70+42*sin(Shift*.074),0).Vector();
        Rod(Solid,Head,Head+Up*530,58,Yellow);
        Rod(Solid,Head-Axis*835,Head+Axis*2580,96,Yellow);
        Rod(Solid,Head+Up*520,Head+Axis*2360,10,Dark);
        Rod(Solid,Head+Up*520,Head-Axis*775,10,Dark);
        Box(Solid,Head-Axis*765-Up*182,205,203,154,Zinc);
        FVector Hook=Head+Axis*(1620+520*sin(Shift*.22))-Up*(608+265*cos(Shift*.29));
        Rod(Solid,Hook,Hook+Up*(608+265*cos(Shift*.29)),7,Dark);
        Box(Solid,Hook-Up*86,64,64,86,Yellow);
        Box(Light,Head+Up*530,34,34,35,sin(T*4)>0?FColor::Red:Rust);
    }
    if(Near(Plaza()))
    {
        // Silk pennants stream from the outer edges of the brass portals.
        for(int S:{-1,1}) for(int J=0;J<12;J++)
        {
            auto Edge=[&](int K){return Plaza()+East*(S*(689.+K*19.))+Up*1010+
                North*(172+Wind*K*4*sin(T*3.-K*.57+S))-Up*(K*.97);};
            FVector A=Edge(J),B=Edge(J+1);
            for(int K=0;K<3;K++)
            {
                FVector P=A-Up*(K*42.);
                FColor Hue=K==1?Limestone:FColor(27,94,106);
                Solid.Face(P,B-A,-Up*42.,Hue);Solid.Face(P,-Up*42.,B-A,Hue);
            }
        }
    }
    for(FVector C:{Green(),Gardens()}) if(Near(C))
    {
        FRandomStream R(317);
        for(int I:{-1,1}) for(int J:{-1,1}) for(int K:{-1,1})
        {
            FVector Tree=C+North*(I*(1660+K*690))+East*(J*2340);
            for(int Leaf=0;Leaf<54;Leaf++)
            {
                double A=Leaf*2.39996, Gust=sin(T*2.8+A+Tree.Y*.005)*Wind;
                FVector P=Tree+FVector(149*cos(A)+Gust*22,149*sin(A),R.FRandRange(395,570)+Gust*8);
                FVector U=FVector(cos(A),sin(A),.34+Gust*.5)*43., V=FVector(-sin(A),cos(A),-.4)*22.;
                FColor Hue(81+Leaf%33,109+Leaf%38,55);
                Solid.Face(P,U,V,Hue); Solid.Face(P,V,U,Hue);
            }
        }
    }
    if(Near(Theatre()))
    {
        auto F=Side(Theatre(),0,5450,5450);
        Strip(Solid,F,0,973,109,1016,32,484,Dark);
        // A moving sunrise over a cut-paper skyline on the Palace marquee.
        double Phase=FMath::Frac(T/11.);
        FColor Ink=Phase<.5?FColor(32,133,176):FColor(177,52,80);
        for(int J=-30;J<=30;J++)
        {
            double X=J*16., H=87+104*FMath::Frac(17.71*floor(J*.33));
            double Disc=sqrt(FMath::Max(0.,142.*142.-FMath::Square(X-690.*(Phase-.5))));
            Strip(Light,F,X,992+H,129,16.2,3,447-H,Ink);
            Strip(Light,F,X,1260-Disc,133,16.2,3,.1+Disc*2,FColor(255,197,73));
            Strip(Light,F,X,1007+J%3*3,136,12,3,5,Stores>.4?Warm:Dark);
        }
    }
    if(Near(FVector(Southbank::Centre,Eye.Y,0)))
    {
        for(int I=-3;I<=3;I+=2)
        {
            FVector P(Southbank::Centre+510*sin(T*.51+I)*.04,8000*I,-237+8*sin(T*2.1+I));
            P.Z-=P.X*.00055+P.Y*.002;
            FVector D(13*sin(T*1.1+I),3,96);
            Rod(Solid,P-Up*26,P+Up*27,91,Rust);
            Rod(Solid,P,P+D,32,Limestone);
            Rod(Light,P+D,P+D+Up*19,21,sin(T*3+I)>.35?FColor(255,66,22):Rust);
        }
    }
    for(FVector C:{Green(),Plaza(),FVector(Southbank::Centre,8000,0)}) if(Near(C))
    {
        for(int I=0;I<8;I++)
        {
            double A=T*.23+I*.24,Flap=sin(T*8+I)*.62;
            FVector Bird=C+FVector(1300*cos(A)+I*88,2180*sin(A),1490+I*84+193*sin(A*3));
            FVector Forward(-sin(A),cos(A),0);
            for(int J:{-1,1})
            {
                FVector Tip=Bird+FVector(cos(A),sin(A),Flap)*(J*54.)+Up*(J<0?108*Flap:0);
                Rod(Solid,Bird,Tip,9,Night>.5?Dark:Limestone);
                Rod(Solid,Tip,Tip-Forward*33-Up*13,6,Dark);
            }
        }
    }
    for(int I:{0,1})
    {
        Batch& B=I?Light:Solid;
        auto* Old=Mesh->GetProcMeshSection(I);
        if(B.V.IsEmpty()){if(Old && Old->ProcVertexBuffer.Num()) Mesh->ClearMeshSection(I);continue;}
        if(!Old || Old->ProcVertexBuffer.Num()!=B.V.Num())
            Mesh->CreateMeshSection(I,B.V,B.I,B.N,B.UV,B.C,B.T,false);
        else Mesh->UpdateMeshSection(I,B.V,B.N,B.UV,B.C,B.T);
    }
}
}
