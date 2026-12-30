// West End community pitch. Use the same line, frame and board positions
// as the kick simulation. Z in the kit is measured above the street grade.
void WillowPitch(Kit& K,FVector C)
{
    auto& M=K.Middle[0];
    auto& D=K.Detail[0];
    auto& L=K.Middle[2];
    const auto G=C+North*Willow::PitchNorth+East*Willow::GoalEast;
    const FColor Paint(239,226,192),Deep(18,54,57),PitchGreen(44,107,93),Orange(213,86,45);
    auto At=[&](double U,double Dist,double H=0.){return G+FVector(U,Dist,Willow::Surface+H);};
    const auto Mid=At(0,1010);
    M.Deck(Mid.X,Mid.Y,Willow::Surface-.9,1106,2348,Deep);
    for(int N=0;N<12;N++)
    {
        const auto P=At(0,(N+.5)*2020./12.);
        M.Deck(P.X,P.Y,Willow::Surface-.4,970,2020./12.+.02,N%2?FColor(52,103,82):FColor(58,112,89));
    }
    auto Line=[&](double U,double Dist,double W,double H)
    {
        const auto P=At(U,Dist);
        M.Deck(P.X,P.Y,Willow::Surface,W,H,Paint);
    };
    auto Arc=[&](double Dist,double R,double Angle,double Range)
    {
        constexpr int Segments=36;
        for(int I=0;I<Segments;++I)
        {
            double A=Angle+Range*I/Segments,B=Angle+Range*(I+1)/Segments;
            auto Outside=At(R*cos(A),Dist+R*sin(A),.15);
            auto Next=At(R*cos(B),Dist+R*sin(B),.15);
            M.Face(Outside,Next-Outside,FVector(-7*cos(A),-7*sin(A),0),Paint);
        }
    };
    Arc(0,327,0,PI);
    Arc(2020,327,PI,PI);
    Arc(1010,131,0,2*PI);
    for(double V:{0.,1010.,2020.}) Line(0,V,973,8);
    for(double V:{0.,2020.})
    {
        // Enamelled tubing, rear brace and a shallow anchored net box.
        const double Behind=V==0?-1.:1.;
        auto Pole=[&](FVector A,FVector Along)
        {
            FVector F,B;
            Along.GetSafeNormal().FindBestAxisVectors(F,B);
            auto Rim=[&](int I){return (F*cos(I*PI/6.)+B*sin(I*PI/6.))*Willow::Tube;};
            for(int I=0;I<12;I++) M.Face(A+Rim(I),Rim(I+1)-Rim(I),Along,Paint);
        };
        Pole(At(-146,V,Willow::Bar),North*292.);
        for(int I:{-1,1})
        {
            const double U=I*Willow::Post;
            Pole(At(U,V),Up*Willow::Bar);
            for(double H:{0.,Willow::Bar})
                Rod(M,At(U,V,H),At(U,V+Behind*Willow::NetDepth,H),4.,Paint);
            Rod(M,At(U,V+Behind*Willow::NetDepth),At(U,V+Behind*Willow::NetDepth,Willow::Bar),4.,Paint);
            Rod(M,At(U,V,125),At(U,V+Behind*47.,Willow::Bar),3.,Paint);
            Box(D,At(U,V,4),13,13,14,Orange);
        }
        for(double H:{0.,Willow::Bar})
            Rod(M,At(-141,V+Behind*Willow::NetDepth,H),At(141,V+Behind*Willow::NetDepth,H),3.,Paint);
        K.Solid(At(0,V+Behind*34.,-3),293,78,194);
        if(V>0)
        {
            for(int I=-9;I<=9;I++) Rod(D,At(I*15.,V+68),At(I*15.,V+68,182),1.2,Paint);
            for(int I=1;I<12;I++) Rod(D,At(-141,V+68,I*15.),At(141,V+68,I*15.),1.2,Paint);
        }
    }
    // Padded boards and contrasting rub rails. Leave two real walk-in gaps.
    for(int I:{-1,1})
    {
        Line(I*483.,1010,8,2020);
        for(double Pos:{302.,1718.})
        {
            auto P=At(I*509.,Pos);
            Box(M,P,18,891,92,Deep);
            Box(M,P+Up*91,21,891,7,Orange);
            K.Solid(P,18,891,100);
            for(int N=-2;N<=2;N++)
            {
                Box(M,P+East*(N*171.)-North*(I*10.)+Up*8,2,161,69,PitchGreen);
                for(int J=-1;J<=1;J++)
                    Rod(D,P+East*(N*171.+J*26.-15.)-North*(I*13.)+Up*21,
                        P+East*(N*171.+J*26.+13.)-North*(I*13.)+Up*64,7,Paint);
            }
        }
        auto Mast=At(I*519.,516.);
        Box(M,Mast,15,15,644,Dark);
        Box(M,Mast+Up*622,32,135,41,Deep);
        K.Solid(Mast,16,16,665);
        for(int J=-2;J<=2;J++)
            Box(L,Mast+East*(J*25.)-North*(I*16.)+Up*626,6,21,30,FColor(160,182,178));
        K.Pool(Mast+Up*603.-North*(I*224.),10200,true);
    }
    // Mesh backstop and double-sided club sign.
    Box(M,At(0,-153),1040,13,102,Deep);
    K.Solid(At(0,-153),1040,13,481);
    for(int I=-2;I<=2;I++)
    {
        auto P=At(I*257.,-153.);
        Box(M,P,10,10,481,Bronze);
        Box(M,P+Up*469.,14,14,16,Orange);
    }
    for(int I=0;I<4;I++)
        Rod(M,At(-514,-153,102.+125.*I),At(514,-153,102.+125.*I),5,Bronze);
    for(int I=-25;I<=25;I++) Rod(D,At(I*20.,-153,104),At(I*20.,-153,474),1.7,Deep);
    for(int I=1;I<=17;I++) Rod(D,At(-514,-153,103.+I*21.),At(514,-153,103.+I*21.),1.5,Deep);
    Box(M,At(0,-153,251),544,22,130,Deep);
    Box(M,At(0,-153,252),548,25,6,Orange);
    Box(M,At(0,-153,381),545,26,8,PitchGreen);
    for(double I:{-1.,1.})
    {
        K.Sign(At(0,-153+I*12.,335),East*I,TEXT("W I L L O W   /   F I V E"),45);
        K.Sign(At(0,-153+I*12.,283),East*I,TEXT("OPEN PLAY     +     FLOODLIGHTS   17 - 22"),18);
    }
}
