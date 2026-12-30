    // Only active on the two close tiers. Cache facial weights and adjusted
    // rest normals in the wardrobe, never a copy of the face per walker.
    struct Expression
    {
        int Index;
        float Lid,Jaw;
    };
    TArray<Expression> ExpressionWeights;
    int EyesBegin=0,EyesEnd=0;
    static double Ramp(double A,double B,double Value)
    {
        double U=FMath::Clamp((Value-A)/(B-A),0.,1.);
        return U*U*(3.-2.*U);
    }
    static FColor Dye(FColor A,FColor B,double Mix)
    {
        auto Channel=[&](double L,double R){return uint8(L+(R-L)*Mix+.5);};
        return {Channel(A.R,B.R),Channel(A.G,B.G),Channel(A.B,B.B),255};
    }
    void Surface(int First,const ResidentAnatomy::Part& M,bool Mirror=false)
    {
        for(int I=0;I<M.Tri.Num();I+=3)
        {
            const int A=First+M.Tri[I],B=First+M.Tri[I+(Mirror?2:1)],C=First+M.Tri[I+(Mirror?1:2)];
            V N=V::CrossProduct(Rest[B]-Rest[A],Rest[C]-Rest[A]);
            Normals[A]+=N;Normals[B]+=N;Normals[C]+=N;
            Index.Append({A,C,B});
        }
        for(int I=First;I<Rest.Num();I++)
        {
            if(!Normals[I].Normalize()) Normals[I]=Z;
            Fill[I].X=(JointId==Head?.006:.003)*(.86+.14*Normals[I].Z);
        }
    }
    void ResidentHand(const Look& L,int J)
    {
        // Bend the fingers about the knuckles while retaining their thickness.
        const auto& Hand=Anatomy().Parts[Tier*2+1];
        const int First=Rest.Num();
        for(V P:Hand.P)
        {
            const double Angle=FMath::Max(0.,-P.Z-9.)*.098,Radius=8.65+P.Y*.89;
            V Palm(P.X*.86-1.92*Ramp(5,9,P.X),(J?1.:-1.)*(Radius*cos(Angle)-8.65),
                   FMath::Max(P.Z,-9.)*.86-Radius*sin(Angle));
            Vertex(Palm,V::ZeroVector,L.Skin,.87+.06*sin(P.X*1.5+P.Z*.44),.59);
        }
        Surface(First,Hand,J==0);
    }
    void ResidentFace(const Look& L,int Id)
    {
        const auto& Cranium=Anatomy().Parts[Tier*2];
        const int First=Rest.Num();
        const bool Bun=L.Style==2,Cap=L.Style==3,Beard=Cap || Id==1;
        const int Hair=L.Hair;
        // Vary jaw, cheekbones, nose and crown independently of body scale.
        constexpr double Jaw[]={-.05,.10,-.035,.11,-.10,.04,.015,-.045};
        constexpr double Nose[]={-.13,.4,.19,.30,-.21,.09,.28,-.05};
        const double Build=Jaw[Id%8];
        for(V Point:Cranium.P)
        {
            const double x=Point.X,y=FMath::Abs(Point.Y),z=Point.Z;
            const double Front=Ramp(5.,8.2,x);
            const double Mouth=exp(-FMath::Square((z-.84)/.82)-FMath::Square(FMath::Square(y/2.3)))*Front;
            const double Cheek=exp(-FMath::Square((z-5.)/2.34)-FMath::Square((y-4.)/2.6))*Ramp(3.,7.,x);
            const double Temple=Ramp(4.2,7.,y)*Ramp(-3.,1.,x);
            const double Stubble=Ramp(2.85,1.1,z-3.9*Temple)*Ramp(-3.7,1.,x)*(1.-.94*Mouth);
            const double Lid=Front*exp(-FMath::Square((z-7.93)/1.61)-FMath::Square((y-3.21)/2.12));
            const double Edge=FMath::Lerp(2.35,12.66,Ramp(-5.,8.,x))+
                1.24*Ramp(2.,6.,y)*Ramp(4.,8.,x)+.58*sin(.7*Point.Y+Id)-
                2.7*Ramp(9.,6.,x)*Ramp(3.,7.,y);
            const double Scalp=Ramp(Edge-1.,Edge+.32,z)*(1.-Ramp(7.53,8.64,y));
            const double Volume=Scalp*Ramp(6.,15.,z)*(Bun?1.86:Cap || L.Style==0?.52:1.45);
            Point.Y*=1.+Build*Ramp(6.,-.7,z)*Ramp(-6.,-2.,x);
            Point.X+=Nose[Id%8]*Ramp(8.9,10.4,x)*exp(-FMath::Square((z-4.)/1.75));
            Point.Z+=Build*6.*Ramp(3.,-2.,z)*Front+
                (Counter>=0?.43:.19)*Ramp(.5,2.4,y)*exp(-FMath::Square((z-.9)/1.12)-FMath::Square((y-2.)/2.4))*Front;
            Point+=V(x,Point.Y,z-8.).GetSafeNormal()*Volume*(1.+.13*sin(2.7*Point.Y+.45*z));
            const double Tone=1.-.27*Ramp(1.,8.,z)*Front-.26*Ramp(-3.,-8.,z)-.26*Lid;
            FColor Base=Pigment(L.Skin,Tone);
            Base=Dye(Base,Pigment(0xa84a3b),Cheek*.26);
            Base=Dye(Base,Pigment(Bun?0x883935:0x7f4136),Mouth);
            Base=Dye(Base,Pigment(Hair,.94+.17*sin(x+y*2.+z)),
                FMath::Max(Scalp,Stubble*(Beard?.82:.1)));
            Vertex(Point,V::ZeroVector,L.Skin,1.,Scalp>.6?.84:.56);
            Color.Last()=Base;
            // Eyelids follow the socket. The lower lip and jaw respond only
            // to a greeting, with no per-frame morph work for distant actors.
            if(Tier==0)
            {
                const double Blink=Lid*Ramp(6.8,8.2,z)*Ramp(9.84,8.5,z);
                const double Lower=Ramp(1.,.27,z)*Ramp(2.,8.,x)*Ramp(-6.,-2.,z);
                if(Blink+Lower>.01) ExpressionWeights.Add({Rest.Num()-1,float(Blink),float(Lower)});
            }
        }
        Surface(First,Cranium);
        EyesBegin=Rest.Num();
        for(double S:{-1.,1.})
        {
            Oval(0xbaac9e,{7.54,S*3.15,7.88},{1.21,1.23,1.18},10,.49);
            Oval(Id==3?0x454d3e:0x392920,{8.695,S*3.14,7.98},{.16,.547,.54},8,.4);
            if(Tier==0)
            {
                Oval(0x151315,{8.82,S*3.14,7.98},{.09,.27,.28},6,.35);
                Oval(0xf8e9cf,{8.91,S*3.14-.13,8.12},{.044,.078,.083},5,.35);
            }
        }
        EyesEnd=Rest.Num();
        for(double S:{-1.,1.})
        {
            const double Brow=9.68+.1*(Id%3);
            Cord(Hair,{9.67,1.64*S,9.44},{9.44,3.59*S,Brow},.235,.82);
            Cord(Hair,{9.44,3.59*S,Brow},{8.48,5.18*S,9.25},.186,.82);
            if(Bun)
                Oval(Brass,{-1.91,S*8.87,3.7},{.42,.38,Id==4?1.30:.53},7,.25);
        }
        if(L.Style==0 || Cap) Headwear(L);
        if(Cap && Tier==0)
        {
            Loft(L.Coat,{{12.3,10.12,8.97},{13.4,10.88,9.35},{13.7,10.81,9.33}},24,.84);
            Oval(L.Coat,{0,0,22.93},{1.31,1.31,.62},10);
            for(double S:{-1.,1.})
            {
                Cord(L.Coat,{10.7,0,13.5},{10.43,S*.07,18},.16);
                Cord(L.Coat,{8.1,S*6.1,13.5},{7.82,S*5.82,18},.16);
                Cord(L.Coat,{7.82,S*5.82,18},{5.63,S*4.78,22},.15);
                Cord(L.Trim,{11.05,-1.*S,15.7},{10.90,1.76*S,17.36},.22);
            }
        }
        if(Bun)
        {
            Oval(Hair,{-8.8,0,13.6},{4.4,7.36,6.2},16,.88);
            Oval(Hair,{-11.7,0,Id==4?17.3:12.8},{5.28,5.9,5.85},16,.86);
            if(Id==4) for(double S:{-1.,1.})
            {
                Cord(Hair,{5.,S*5.5,14.4},{3.8,S*7.11,11.6},.58,.85);
                Cord(Hair,{3.8,S*7.11,11.6},{2.28,S*7.63,6.4},.41,.86);
            }
        }
        // Wire frames with clear centres keep eyes visible behind the rim.
        if(Id==1 || Id==4 || Id==7)
        {
            const int Rim=Id==4?0x563328:Ink;
            for(double S:{-1.,1.})
            {
                const int Count=Tier==0?24:12;
                auto Lens=[&](int K){
                    const double Theta=Tau*K/Count;
                    const double Side=3.67+2.77*cos(Theta);
                    return V(10.47-.034*Side*Side,S*Side,7.96+1.94*sin(Theta)+.12*cos(Theta));
                };
                for(int K=0;K<Count;K++) Cord(Rim,Lens(K),Lens(K+1),K<Count/2?.16:.105,.36);
                Cord(Rim,Lens(0),{4.8,S*7.33,8.5},.16,.42);
                Cord(Rim,{4.8,S*7.33,8.5},{-.87,S*7.64,8.2},.14,.42);
                Cord(Rim,Lens(Count/2),{10.51,0,8.24},.15,.4);
            }
        }
    }
    void WorkShirt(const Look& L,const Uniform& Dress)
    {
        const int Tie=Dress.Apron?Dress.Apron:L.Trim;
        if(!Dress.Apron)
        {
            Loft(Counter==6?L.Trim:Ink,{{11,13.8,17.7},{15,13.66,17.36}});
            if(Counter==6) Loft(L.Trim,{{28,14.61,19.15,.59},{32,14.85,19.5,.6}},16,.42);
            if(Fine)
            {
                Cord(Charcoal,{14,0,-1},{13,0,18},.35);
                Cord(Charcoal,{13,0,18},{14.9,0,33},.35);
                for(double S:{-1.,1.})
                    Cord(Tie,{15.47,0,26.8},{8.,S*8.8,47},.52);
                Loft(0xdcd8c9,{{18.6,.68,3.9,14.44},{27.7,.66,3.9,15.33}},12);
                Cord(0x556163,{16.03,-2.8,24.9},{16.03,2.8,24.9},.31);
                Cord(Tie,{15.86,-2.8,21.1},{15.86,1.1,21.1},.41);
            }
            return;
        }
        // Draped canvas with separate shoulder ties, edge stitching,
        // breast pencil and lower pocket. Keep the back open at the hips.
        const int Cuts=Tier==0?16:Fine?10:6;
        struct Row {double H,Rad,Width,Spread;};
        const Row R[]={{-15,16.9,21.64,1.12},{-13.8,16.9,21.6,1.12},
            {6,15.04,20.6,1.23},{16,13.45,17.9,1.45},{18.8,13.78,18.,1.45},
            {20,14.1,18.,.87},{31.5,15.97,19.6,.72},{39.5,14.65,21.8,.56}};
        auto Hem=[&](int RowId,double Across){
            const auto& A=R[RowId];
            const double T=A.Spread*Across;
            return V(A.Rad*cos(T)+.38*cos(8*T+.035*A.H),A.Width*sin(T),A.H+.19*sin(13*T));
        };
        for(int I=0;I<UE_ARRAY_COUNT(R);++I) for(int K=0;K<=Cuts;++K)
        {
            const double Side=2.*K/Cuts-1.;
            const double T=Side*R[I].Spread;
            V Normal=V(cos(T),sin(T)*.77,.05).GetSafeNormal();
            Vertex(Hem(I,Side),Normal,Tie,.9+.09*cos(11*T+I*.17),.89);
            if(!I || !K) continue;
            const int N=Rest.Num()-1;
            Index.Append({N-Cuts-2,N-1,N,N-Cuts-2,N,N-Cuts-1});
        }
        if(!Fine) return;
        Loft(Tie,{{16,14.41,18.46},{19,14.7,18.65}},20,.85);
        for(double S:{-1.,1.})
        {
            V End=Hem(7,S*.78);
            Cord(Tie,End,{8.,S*10.,47.},1.18);
            Cord(Tie,{8.,S*10.,47.},{-1.,S*8.,50.},1.18);
            Cord(Tie,{-1.,S*8.,50.},{-13.,S*10.,33.},1.);
            Oval(Brass,End,{.48,.61,.61},6,.21);
            for(int K=0;K<4;K++) Cord(Tie,Hem(7,S*.25*K),Hem(7,S*.25*(K+1)),.31);
        }
        for(int K=-3;K<3;++K)
            Cord(Tie,Hem(2,K*.167)+X*.3,Hem(2,(K+1)*.167)+X*.3,.49);
        Cord(Brass,{15.42,-5.6,29.3},{14.12,-5.6,35.8},.43,.35);
        Cord(Tie,{15.81,-7.8,30.},{16.8,-.6,30.},.57);
        Cord(Tie,{16.8,-.6,30.},{14.85,-.6,22.5},.45);
    }
