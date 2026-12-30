// Local fittings for a single street wall. A is measured along the frontage,
// D points out from it. Keep door-level fittings inside the solid footprint.
struct StreetFront
{
    Edge E;
    StreetPattern::Front F;
    bool Counter=false;
    C Accent() const
    {
        static const C Finish[][3]={
            {C(98,40,32),C(45,66,58),C(131,85,54)},
            {Bronze,C(61,75,81),C(123,136,141)},
            {C(182,99,54),C(64,95,109),C(199,146,56)},
            {Patina,C(71,98,119),C(157,113,80)},
            {C(69,87,62),C(137,78,55),C(85,58,56)}};
        return Finish[F.Area][F.Pick(91,3)];
    }
    // Pixel rectangles correspond to Tools/block_prints.py. A border of
    // matching ink on each tile keeps the mip chain clean at grazing angles.
    void Print(Batch& B,double A,double D,double H,double W,double Rise,
               int Left,int Top,int Width,int Height,uint8 Glow,uint8 Gloss) const
    {
        E.Plate(B,A,D,H,W,Rise,C(Glow,Gloss,0,Districts::PrintCode));
        for(int J=0;J<4;++J)
        {
            const double U=Left+((J&1)?6.:Width-6.);
            const double V0=Top+((J&2)?6.:Height-6.);
            B.UV[B.UV.Num()-4+J]=FVector2D(U,V0)/2048.;
        }
    }
    void Business(Batch& B,double A,double D,double H,double W,int Bay) const
    {
        int Index=F.Shop(Bay);
        Print(B,A,D,H,W,StreetPattern::FasciaHeight,(Index%4)*512,Index/4*128,512,128,F.Area==2?28:141,204);
    }
    void Notice(Batch& B,double A,double D,double H,double W,int Index) const
    {
        E.Plate(B,A,D,H-2,W+4,W*.5+4,Iron);
        Print(B,A,D+.65,H,W,W*.5,(Index%8)*256,1664+Index/8*128,256,128,5,135);
    }
    void Poster(Batch& B,double A,double D,double H,double W,int Bay) const
    {
        E.Plate(B,A,D,H-2.4,W+5,W*1.5+5,Iron);
        Print(B,A,D+.8,H,W,W*1.5,F.Poster(Bay)*256,1280,256,384,3,38);
    }
    void Number(Batch& B,double A,double D,double H,double Size,int Value) const
    {
        E.Ledge(B,A,D,H-2,Size*2.58+6,2.8,Size+4,Accent());
        E.Plate(B,A,D+3.1,H-1,Size*2.58+3,Size+2,Iron);
        for(int K=0;K<3;++K)
        {
            int Digit=Value%10;
            Value/=10;
            Print(B,A+(K-1)*Size*.86,D+3.6,H,Size*.86,Size,Digit*128,1920,128,128,27,145);
        }
    }
    // The deep metal lintel, number and worn impact stripes distinguish each
    // loading door from the public entrance. No floating bollards in the lane.
    void Dock(Batch& B,double A,double D,double W,int Bay) const
    {
        const int First=B.I.Num();
        E.Ledge(B,A,D+3,290,W-27,38,28,Iron);
        E.Plate(B,A,D+43,293,W-40,18,Accent());
        for(int Side:{-1,1})
        {
            double P=A+Side*(W*.5-38);
            E.Ledge(B,P,D+5,18,22,18,270,Slate);
            E.Plate(B,P,D+24,18,22,107,Iron);
            for(int R=0;R<3;++R)
                B.Face(E.At(P-11,D+25,24+R*33),22*E.U+Z*12,Z*13,C(214,148,44));
        }
        if(F.Pick(62+Bay,3)) Notice(B,A-W*.27,D+7,91,93,F.Pick(129+Bay,8));
        Number(B,A+W*.29,D+8,221,36,100+int(F.Address/10)%90*10+Bay);
        B.Through(First,Batch::Trim);
    }
    // A folded metal tray and irregular clusters of double-sided leaves.
    // Use a per-bay seed so adjacent windows do not share a repeated silhouette.
    void WindowBox(Batch& B,double A,double D,int Bay) const
    {
        const int First=B.I.Num();
        const int Key=1100+Bay*83;
        const C Pot=F.Pick(Key,2)?Terra:Accent();
        E.Ledge(B,A,D,49,113,28,22,Pot);
        E.Ledge(B,A,D,69,119,31,5,Pot);
        E.Plate(B,A,D+28.6,52,108,4,Iron);
        for(int I=0;I<21;++I)
        {
            const int Seed=Key+3*I;
            const double X0=A-50+5*I;
            double Side=F.Pick(Seed,23)-11,H=12+F.Pick(Seed+1,29);
            V P=E.At(X0,D+12+F.Pick(Seed+2,12),73.);
            V Tip=E.U*Side+Z*H+E.N*(3+F.Pick(Seed+19,14));
            V Width=E.U*(3.+F.Pick(Seed+29,5));
            C Leaf=I%3==0?C(69,106,50):I%2?C(47,80,46):C(109,125,68);
            Tri(B,P-Width,P+Width,P+Tip,Leaf);
            Tri(B,P-Width,P+Tip,P+Width,Leaf);
            if(I%5==1 && F.Area==4)
                E.Plate(B,X0+Side,D+28,69+H,6,6,I%2?C(196,116,84):Chalk);
        }
        B.Through(First,Batch::Hardware);
    }
    void Lamp(Batch& B,double A,double D,double H,bool CoolWhite) const
    {
        E.Ledge(B,A,D,H-5,18,5,28,Iron);
        E.Ledge(B,A,D+5,H,12,10,18,CoolWhite?C(109,127,140,85):C(154,112,67,85));
        for(int K:{0,18}) E.Ledge(B,A,D+4,H+K-2,17,14,3,Iron);
    }
    static C Shadow(C Paint)
    {
        return C(Paint.R*5/9,Paint.G*5/9,Paint.B*5/9);
    }
    // UVs refer to the full display, even on the recessed door and fanlight.
    // The structural surfaces stay in the existing opaque street batch.
    void Portal(Batch& B,Batch& Glass,double A,double D,double Leaf,double Width,
                double Half,double Head,C Tint,C Paint,bool Diner) const
    {
        auto Pane=[&](double L,double R,double Out,double Bottom,double Top,C GlassTint)
        {
            E.Plate(Glass,A+(L+R)*.5,Out,Bottom,R-L,Top-Bottom,GlassTint);
            for(int J=0;J<4;++J)
            {
                // Milk Glass shares the cafe tile with the bakery. Frame the
                // tables and booths on its right, clear of the pastry case.
                double U=.5-((J&1)?R:L)/Width;
                if(Diner) U=.36+.62*U;
                Glass.UV[Glass.UV.Num()-4+J]=FVector2D(U,(323.-((J&2)?Top:Bottom))/298.);
            }
        };
        Pane(-Width*.5,-Half,D,25,323,Tint);
        Pane(Half,Width*.5,D,25,323,Tint);
        Pane(-Half,Half,D,Head,323,Tint);
        Tint.B+=8;
        Pane(-Half,Half,Leaf,25,Head,Tint);
        const V Out=E.N*(D-Leaf),Span=E.U*(2*Half);
        const V Foot=E.At(A-Half,Leaf,16);
        // Jambs face the opening. Darken the inside corners with vertex
        // colour so the contact survives the laptop preset with AO off.
        for(int Side:{-1,1})
        {
            B.Face(E.At(A+Side*Half,Leaf,Side>0?16:Head),Out,Z*(Side*(Head-16)),Paint);
            for(int J:{0,2}) B.C[B.C.Num()-4+J]=Shadow(Paint);
        }
        B.Face(Foot+Z*(Head-16),Span,Out,Shadow(Paint));
        B.Face(Foot,Out,Span,Slate);
        for(int J:{0,2}) B.C[B.C.Num()-4+J]=Shadow(Slate);
        E.Plate(B,A,Leaf,15,2*Half,10,Iron);
        E.Plate(B,A,Leaf+1,25,2*Half,13,Iron);
        E.Plate(B,A,Leaf+1,38,5,Head-38,Iron);
        E.Plate(B,A,Leaf+1,250,2*Half,Head-250,Iron);
    }
    void Entrance(Batch& B,double A,double D,double W,int Bay,double Leaf,bool Market=false) const
    {
        const int Frame=B.I.Num();
        C Finish=Market?MarketFinish(Bay):Accent();
        const bool Office=F.Area==1;
        for(int Sgn:{-1,1})
        {
            E.Ledge(B,A+Sgn*110,D+2,17,15,26,251,Finish);
            E.Ledge(B,A+Sgn*110,D+2,16,18,30,28,Iron);
            if(Office) for(int K=0;K<4;++K)
                E.Ledge(B,A+Sgn*(131+K*14),D+1,22,6,18+K*4,242,Finish);
            if(F.Area==3)
            {
                E.Ledge(B,A+Sgn*110,D+23,53,12,9,197,Patina);
                for(int K=0;K<4;++K) E.Plate(B,A+Sgn*110,D+33,55+61*K,16,4,Bronze);
            }
        }
        E.Ledge(B,A,D+5,264,Office?382:250,33,24,Finish);
        E.Ledge(B,A,D+5,286,Office?394:264,38,7,Iron);
        B.Through(Frame,Batch::Trim);
        const int Hardware=B.I.Num();
        Number(B,A,D+38.6,267,17,F.Address);
        if(Office)
        {
            Notice(B,A+W*.345,D+7,127,79,12);
            for(int K=-2;K<=2;K++) E.Plate(B,A+W*.345,D+6,102+4*K,72,2,Bronze);
        }
        else if(F.Area==2) Notice(B,A+W*.31,D+8,135,99,5);
        else if(!Market) Poster(B,A-W*.31,D+6,102,62,Bay);
        if(!Office && F.Area!=2 && !Counter) Notice(B,A+52,Leaf+7,133,39,F.Pick(3,3)==1?10:9);
        for(int Sgn:{-1,1}) Lamp(B,A+Sgn*110,D+29,202,Office);
        B.Through(Hardware,Batch::Hardware);
    }
#include "MarketShop.inl"
    void Fit(Batch& B,double A,double D,double W,int Bay,bool Entry,bool Shutter,double Leaf) const
    {
        if(Shutter){ Dock(B,A,D,W,Bay); return; }
        if(Entry){ Entrance(B,A,D,W,Bay,Leaf); return; }
        if(F.Area==1)
        {
            if(F.Pick(109+Bay,3)==1)
            {
                int First=B.I.Num();
                for(int Slat=0;Slat<8;++Slat)
                    E.Ledge(B,A-W*.44+17*Slat,D+4,27,5,21,226,Accent());
                B.Through(First,Batch::Trim);
            }
            return;
        }
        int Seed=313+Bay*107;
        if((F.Area==4 || F.Area==3) && F.Pick(Seed,5)<3)
            WindowBox(B,A+W*.34,D+7,Bay);
        if(F.Pick(Seed+1,5)<2)
        {
            int First=B.I.Num();
            if(F.Area==2) Notice(B,A-W*.34,D+7,125,92,F.Pick(Seed+7,8));
            else Poster(B,A-W*.34,D+6,84+F.Pick(Seed+2,28),56+F.Pick(Seed+6,15),Bay);
            B.Through(First,Batch::Hardware);
        }
    }
    // Imported shop glass lies 27.412 m from block centre, with three bays
    // on each half. Only add flat window notices inside the existing jambs.
    void MarketGlass(Batch& B) const
    {
        int First=B.I.Num();
        for(int Half:{-1,1})
        {
            int Bay=F.Pick(311+Half,3);
            double A=E.Length*.5+Half*(1365+(Bay-1)*888);
            if(F.Pick(92+Half,4)==0) Notice(B,A+164,5,102,58,9);
            else Poster(B,A-163,5,97,62,Bay+(Half>0?3:0));
        }
        B.Through(First,Batch::Hardware);
    }
};
