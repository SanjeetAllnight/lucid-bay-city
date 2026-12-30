    // A through route in the actual East Market shell. The openings are
    // permanent and only the reveals and fine metalwork stream with the lot.
    void GalleryDoor(const Edge& E,double A,double AxisA,double W)
    {
        using namespace PrintArcade;
        const C Lacquer(26,55,61),Gold(192,147,82);
        const double L=A-.5*W,R=A+.5*W;
        if(!Close())
        {
            for(double Sign:{-1.,1.})
            {
                const double Start=Sign<0?L:AxisA+Door;
                double Span=Sign<0?AxisA-Door-L:R-AxisA-Door;
                E.Ledge(S,Start+Span*.5,0,14,Span,24,303,Lacquer);
                E.Ledge(S,AxisA+Sign*(Door+9),23,14,18,13,302,Gold);
                E.Ledge(S,AxisA+Sign*(Door+9),25,14,21,16,32,Iron);
            }
            E.Ledge(S,A,0,314,W-2,48,87,Lacquer);
            E.Ledge(S,A,48,316,W-3,3,4,Gold);
            E.Ledge(S,A,48,393,W-3,3,4,Gold);
            E.Plate(Main[2],AxisA,52,309,Door*2.,4,C(156,114,62));
            Guard(E.At(A,24,308),E.N.X!=0?49.:W,E.N.X!=0?W:49.,94,true);
            return;
        }
        for(double Sign:{-1.,1.})
        {
            const double Extent=Sign<0?AxisA-Door-L:R-AxisA-Door;
            for(double D=29.;D<Extent-6.;D+=11.)
                E.Ledge(S,AxisA+Sign*(Door+D),24,19,4,5,292,Bronze);
            E.Ledge(S,AxisA+Sign*(Door+35),30,151,12,18,73,Iron);
            E.Plate(S,AxisA+Sign*(Door+35),49,155,7,65,C(167,109,55,85));
        }
        for(double Sign:{-1.,1.}) for(int Line=0;Line<4;Line++)
            E.Plate(S,AxisA+Sign*(177.+Line*9),52,337+Line*2,4,37-Line*4,Gold);
    }

    void Gallery()
    {
        using namespace PrintArcade;
        const V O(North,East,0);
        const C Dusk(31,54,58),Oak(142,91,56),Brass(185,143,89),Plaster(194,179,148);
        const C Lamp(154,112,73),Light(154,112,73,85);
        if(!Close())
        {
            // Cover, floor and furniture do not disappear with near trim.
            Guard(O+Z*Height,2*End,2*Width,25,true);
            S.Deck(North,East,16.,2*End,2*Width,C(86,81,76));
            S.Face(O+X*End-Y*Width+Z*Height,-X*(2*End),Y*(2*Width),Dusk);
            for(double Side:{-1.,1.})
            {
                // The entry passage widens into the double-sided exhibition.
                Edge Tunnel{O-Y*Side*Door,-Side*X,Y*Side,2*End};
                for(double Sign:{-1.,1.})
                    Tunnel.Plate(S,Sign*(End+Reveal)*.5,0,12,End-Reveal,Height-12,Dusk);
                Edge RevealWall{O+X*Side*Reveal,-Y*Side,-X*Side,Width*2};
                for(double Sign:{-1.,1.})
                    RevealWall.Plate(S,Sign*(Width+Door)*.5,0,12,Width-Door,Height-12,Oak);
                S.Face(O+X*(Side*End)+Y*(Side*Door)+Z*314,-Y*(Side*2.*Door),Z*(Height-314),Dusk);
                Edge Inner{O+Y*Side*Width,X*Side,-Y*Side,Reveal*2};
                Inner.Plate(S,0,0,12,Reveal*2,Height-12,Plaster);
                Inner.Plate(S,0,1,16,Reveal*2,55,Dusk);
                Inner.Ledge(S,0,1,69,Reveal*2,4,5,Brass);
                Inner.Ledge(S,0,1,297,Reveal*2,13,58,Dusk);
                // Entry baffles, hanging rails and concealed linear lights.
                for(double Sign:{-1.,1.})
                {
                    Tunnel.Ledge(S,Sign*2472,0,24,346,4,264,Oak);
                    Tunnel.Plate(Main[2],Sign*2472,5,229,339,3,Lamp);
                }
                for(int K=0;K<4;++K)
                {
                    const double At=Station(K)*Side;
                    if(Wall(K)==Side)
                    {
                        Inner.Ledge(S,At,0,76,319,7,199,Iron);
                        Inner.Ledge(S,At,7,79,313,7,193,Oak);
                        Inner.Plate(S,At,15,85,300,178,Chalk);
                        Inner.Plate(S,At,16,Centre-PaperHeight*.5,PaperWidth,PaperHeight,Dusk);
                        Inner.Ledge(S,At,16,79,229,2,19,Iron);
                    }
                    else
                    {
                        // A bench opposite each photo, outside the clear lane.
                        const V Foot=Inner.At(At,37,16);
                        Guard(Foot-Z*3,267,125,88);
                        for(double F:{-1.,1.})
                            Inner.Ledge(S,At+F*85,11,16,12,54,29,Iron);
                        for(int Jj=0;Jj<6;++Jj)
                            Inner.Ledge(S,At,9.+Jj*9.,43,208,8,5,Oak);
                        Inner.Ledge(S,At,5,73,210,9,24,Oak);
                        for(int Jj=-6;Jj<=6;++Jj)
                            Inner.Ledge(S,At+Jj*18.,1,97,14,3,189,C(119,86,60));
                    }
                }
            }
            for(int N=-5;N<=5;N++)
            {
                V Beam=O+X*(N*472.);
                const bool Entrance=FMath::Abs(N)==5;
                const double Span=Entrance?Door:Width;
                Box(Beam+Z*326,21,2*Span,29,Oak);
                for(double Sign:{-1.,1.})
                    Main[2].Face(Beam+X*7.+Y*(Sign*Span*.51-55.)+Z*325,-X*14.,Y*110.,Lamp);
            }
            return;
        }

        // Brass inlay, porcelain joints and dark timber. These are in the
        // existing detail cell, so the arcade adds no per-tile components.
        for(int Tile=-44;Tile<=44;Tile++)
        {
            double Along=Tile*60.,Half=FMath::Abs(Along)>Reveal?Door:Width;
            S.Deck(North+Along,East,16.19,1.25,Half*2,Iron);
        }
        for(int Col=-4;Col<=4;Col++)
            S.Deck(North,East+Col*60.,16.19,FMath::Abs(Col)<=2?End*2.:Reveal*2.,1.05,Iron);
        for(double Side:{-1.,1.})
        {
            for(double D:{102.,112.}) S.Deck(North,East+Side*D,16.4,2.*End,2.3,Brass);
            for(int F=-2;F<=2;F++)
            {
                const double D=F*1020.;
                const double Extent=Width-10;
                Edge Post{O+Y*(Side*Extent),X*Side,-Y*Side,Reveal*2};
                Post.Ledge(S,D,-11,16,23,27,312,Oak);
                Post.Ledge(S,D,16,17,30,7,55,Iron);
                Post.Ledge(S,D,16,76,7,1,211,Brass);
                Post.Ledge(S,D,16,205,12,15,39,Iron);
                Post.Plate(S,D,31.1,208,8,32,Light);
            }
            for(int I0=0;I0<8;++I0)
                Box(O+Y*Side*(I0*19.+5.)+Z*344,2*End,7,11,C(97,68,49));
            Edge Inner{O+Y*Side*Width,X*Side,-Y*Side,Reveal*2};
            for(int K=0;K<4;++K)
            {
                const double At=Station(K)*Side;
                if(Wall(K)==Side)
                {
                    for(double Sign:{-1.,1.}) Inner.Ledge(S,At+Sign*153,14,79,2,4,192,Brass);
                    Inner.Ledge(S,At,9,281,142,24,7,Iron);
                    Inner.Plate(S,At,33.4,282,126,3.5,Light);
                    continue;
                }
                // Advertise the four public shops opposite the prints.
                // The panels draw from the same atlas as the street signs.
                const StreetFront Front{Inner,StreetPattern::Side(I,J,K)};
                for(int N=-1;N<=1;N++)
                {
                    double A=At+N*72.;
                    Inner.Ledge(S,A,4,131,66,7,100,Iron);
                    Front.Print(S,A,12,134,61,94,((K*2+N+8)%8)*256,1280,256,384,24,94);
                }
            }
        }
    }
