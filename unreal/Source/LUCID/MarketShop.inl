// Details for the four public entrances around the CHROMA walk. These go
// into the existing near-field lot mesh and share its printed and lit paint.
C MarketFinish(int Bay) const
{
    switch(F.Shop(Bay))
    {
        case 0: return C(129,47,30);   // bakery enamel
        case 3: return C(41,51,75);    // photo lab
        case 4: return C(27,78,71);    // ramen bar
        default: return C(47,112,124); // diner
    }
}

void PaperLantern(Batch& B,double A,double D) const
{
    V Center=E.At(A,D,261);
    E.Ledge(B,A,D-1,288,2,2,30,Iron);
    constexpr double Radii[]={11,13,18,20,20,18,13,11};
    constexpr double Heights[]={-29,-25,-18,-10,10,18,25,29};
    // Tapered paper on dark end rings. The outer silhouette remains rounded
    // from an angle as well as across the road.
    for(int J=0;J<12;++J)
    {
        auto Radial=[&](int I)
        {
            double T=I*UE_DOUBLE_PI/6.;
            return E.N*cos(T)+E.U*sin(T);
        };
        V R=Radial(J),Next=Radial(J+1);
        for(int I=0;I<7;++I)
        {
            const V L=Center+Z*Heights[I]+R*Radii[I];
            const V P=Center+Z*Heights[I]+Next*Radii[I];
            const V Q=Center+Z*Heights[I+1]+Next*Radii[I+1];
            const V T=Center+Z*Heights[I+1]+R*Radii[I+1];
            const C Paint=(I==0 || I==6)?Iron:C(J%3==0?132:148,52,23,85);
            Tri(B,L,P,Q,Paint);
            Tri(B,L,Q,T,Paint);
        }
        Tri(B,Center-Z*29,Center+Next*11-Z*29,Center+R*11-Z*29,Iron);
        for(int H=-9;H<10;H+=6)
            B.Face(Center+Z*H+R*20.3,(Next-R)*20.3,Z*1.4,C(114,42,16));
    }
}

void MarketShop(Batch& B,double A,double D,double W,int Bay,double Leaf) const
{
    Entrance(B,A,D,W,Bay,Leaf,true);
    const int First=B.I.Num();
    const int Shop=F.Shop(Bay);
    const double Lip=StreetPattern::SignDepth(StreetPattern::EntryAwning);
    const C Finish=MarketFinish(Bay),Brass(170,126,73),Cream(222,202,156);
    const C Bulb(119,84,49,85),Mint(61,138,135,85);
    const double Span=W-56;
    // Flush tile threshold with a brass perimeter. Patterns and materials
    // carry the shop identity below the sign, at walking height.
    const C Metal=Shop==6?Chalk:Brass;
    const C Timber(127,77,49);
    auto Tile=[&](double X0,double Y0,double H,double Width,double Depth,C Color)
    {
        B.Face(E.At(A+X0-Width*.5,Y0,H),E.N*Depth,E.U*Width,Color);
    };
    Tile(0,Leaf,16.5,200,90,Metal);
    Tile(0,Leaf+2,16.9,196,86,Iron);
    for(int Row=0;Row<5;++Row) for(int Col=0;Col<12;++Col)
    {
        const double Along=(Col-5.5)*16.;
        const bool Check=(Row+Col)%2==0;
        C Paint=Shop==6?(Check?Cream:Finish):Shop==0?(Row==2 && Check?Finish:Cream):
                Shop==4?(Col%3?Timber:Terra):(Row==3?Slate:Finish);
        Tile(Along,Leaf+5+Row*16,17.3,15.4,15.4,Paint);
    }
    Tile(0,23,15.8,184,92,Iron);
    for(int I=0;I<7;++I) Tile(0,32+12*I,16.1,174,2,Finish);

    // A shallow light trough with a diffuser under the canopy. The single
    // downlight on each frontage is centred between these two strips.
    E.Ledge(B,A,74,310,360,37,8,Iron);
    for(int Sgn:{-1,1})
    {
        const double Along=A+Sgn*99;
        B.Face(E.At(Along-73,81,309.4),E.U*146,E.N*22,Shop==3?C(99,104,119,85):Bulb);
        // Solid pivot mounts, kick plates, finger guards and recessed trim.
        E.Ledge(B,A+Sgn*48,Leaf+2,24,86,3,17,Metal);
        E.Ledge(B,A+Sgn*4,Leaf+2,40,4,5,210,Finish);
        for(int H:{104,159})
            E.Ledge(B,A+Sgn*14,Leaf+1,H,6,8,4,Metal);
        for(int H:{50,137,221})
            E.Ledge(B,A+Sgn*88,Leaf+9,H,4,10,13,Metal);
        E.Ledge(B,A+Sgn*98,Leaf+16,18,5,5,243,Metal);
        E.Ledge(B,A+Sgn*98,D-8,18,5,9,243,Finish);
        for(int H:{48,219})
            B.Face(E.At(A+Sgn*100,Leaf+19,H),E.N*43,Z*(Sgn*3),Metal);
    }
    if(Shop==4)
        for(int J=0;J<8;++J) E.Ledge(B,A,Leaf+6+J*8,258,196,5,5,Timber);
    else
        E.Ledge(B,A,Leaf+12,258,194,42,5,Finish);
    for(int Sgn:{-1,1})
    {
        const double Along=A+Sgn*(W*.5-44);
        E.Ledge(B,Along,8,17,32,33,296,Finish);
        E.Ledge(B,Along,24,17,36,20,41,Iron);
        E.Ledge(B,Along,41,57,25,3,232,Shop==6?Chalk:Brass);
        E.Ledge(B,Along,44,62,17,3,221,Finish);
    }
    if(Shop==3)
    {
        // Film perforations along the light box and two framed poster pairs.
        for(int H:{299,383})
        {
            E.Ledge(B,A,Lip-6,H,419,8,12,Finish);
            for(int I=-13;I<=13;++I) E.Plate(B,A+15*I,Lip+2.5,H+3,9,6,Bulb);
        }
        for(int I=0;I<4;++I)
        {
            const double Along=A+(I<2?-1:1)*(160+78*(I%2));
            E.Ledge(B,Along,13,84,72,11,107,Iron);
            E.Plate(B,Along,24.5,87,66,101,Chalk);
            constexpr int Art[]={4,5,0,1};
            Print(B,Along,25,94,55,84,Art[I]*256,1280,256,384,35,160);
            for(int Side:{-1,1}) E.Plate(B,Along+Side*23,21,191,2,58,Bronze);
        }
        for(int Sgn:{-1,1}) E.Ledge(B,A+Sgn*205,Lip-8,310,7,10,73,Brass);
    }
    else if(Shop==4)
    {
        // Short split curtains above the entry and cedar screens beside it.
        E.Ledge(B,A,44,243,245,9,6,Bronze);
        for(int I=-2;I<=2;++I)
        {
            E.Plate(B,A+I*44,54,196,42,49,Finish);
            E.Plate(B,A+I*44,55,201,42,2,Cream);
            E.Plate(B,A+I*44,55,206,42,1,Cream);
        }
        for(int Sgn:{-1,1})
        {
            for(int I=0;I<8;++I) E.Ledge(B,A+Sgn*(135+I*13),16,38,5,14,190,C(132,77,44));
            PaperLantern(B,A+Sgn*157,64);
            PaperLantern(B,A+Sgn*219,64);
        }
    }
    else if(Shop==0)
    {
        // A striped fabric valance with scalloped lower edges and a brass
        // rail. Keep a clear opening under the canopy at the main door.
        constexpr int Strips=21;
        const double Step=Span/Strips;
        for(int I=0;I<Strips;++I)
        {
            const double Along=A-Span*.5+Step*I;
            const C Paint=I%2?Cream:Finish;
            E.Plate(B,Along+Step*.5,Lip+.5,276,Step,33,Paint);
            const V O=E.At(Along+Step*.5,Lip+.5,276);
            for(int J=0;J<6;++J)
            {
                auto Hem=[&](int K){return O-E.U*(Step*.5*cos(K*UE_DOUBLE_PI/6.))-Z*(10*sin(K*UE_DOUBLE_PI/6.));};
                Tri(B,O,Hem(J),Hem(J+1),Paint);
            }
        }
        E.Ledge(B,A,Lip-3,307,Span,6,3,Brass);
        for(int Sgn:{-1,1})
        {
            const double Along=A+Sgn*210;
            E.Ledge(B,Along,14,112,176,13,6,Brass);
            E.Ledge(B,Along,14,174,176,13,6,Brass);
            for(int I=-1;I<=1;++I) E.Plate(B,Along+I*47,16,55,4,195,Cream);
        }
    }
    else
    {
        // Milk Glass has a stepped chrome brow and turquoise light tubes.
        E.Ledge(B,A,Lip-14,284,Span,17,23,Finish);
        for(int I=0;I<3;++I)
        {
            E.Ledge(B,A,Lip+3,286+I*7,Span-29*I,3,4,Chalk);
            E.Plate(B,A,Lip+6.5,287+I*7,Span-29*I,2,Mint);
        }
        for(int Sgn:{-1,1})
        {
            const double Along=A+Sgn*(W*.25+41);
            const double Wide=W*.5-160;
            E.Ledge(B,Along,15,17,Wide,24,70,Finish);
            for(int I=0;I<4;++I) E.Plate(B,Along,40,22+I*16,Wide,4,Chalk);
            for(int I=0;I<6;++I) E.Ledge(B,Along,13,188+I*10,Wide,16,5,Cream);
            for(int I=0;I<11;++I) E.Plate(B,Along-Wide*.45+I*Wide*.09,31,250,5,5,Bulb);
        }
    }
    B.Through(First,Batch::Trim);
    if(Shop==0) for(int Sgn:{-1,1}) WindowBox(B,A+Sgn*205,15,Bay);
}
