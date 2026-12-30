// A local graph follows each block face. Only zebra edges can enter traffic.
// The same geometry checks used by the player trim paths around the shop kit.
struct FPedestrians::Neighborhood
{
    struct Edge { int To, Crossing; };
    struct Point
    {
        V P;
        TArray<Edge> Links;
        bool Covered=false;
    };
    TArray<Point> Nodes;
    TArray<int> Shops,Refuges,Fronts;
    Roads::Node Junction;
    V Origin;
    int District=-1,Seat=-1,Queue=-1,Platform=-1,First=-1,Across=-1;
    int Station=-1;
    int Exhibit[4]={-1,-1,-1,-1};
    int PitchRail[3]={-1,-1,-1};
    int Display(int Node) const
    {
        if(Node>=0) for(int K=0;K<4;K++) if(Exhibit[K]==Node) return K;
        return -1;
    }
    V StopPoint(int Along,int Side) const
    {
        const auto P=Roads::Platform(Station,Along,Side);
        return V(P.X,P.Y,0);
    }
    int Capacity=0;
    ASurveyWalker* World=nullptr;
    int Add(V P)
    {
        for(int I=0;I<Nodes.Num();I++) if(Nodes[I].P.Equals(P,.1)) return I;
        if(World->StaticBlocked(P)) return -1;
        V Head=P+Z*(World->ActiveGround(P)+157.);
        bool Dry=World->Sheltered(Head);
        int I=Nodes.Add(Point{P,{},Dry});
        if(Dry) Refuges.Add(I);
        return I;
    }
    bool Link(int I,int J,int Box=-1)
    {
        if(I<0 || J<0 || I==J) return false;
        V A=Nodes[I].P,B=Nodes[J].P;
        int Steps=FMath::CeilToInt(V::Distance(A,B)/34.);
        for(int K=1;K<Steps;K++)
            if(World->StaticBlocked(FMath::Lerp(A,B,double(K)/Steps))) return false;
        Nodes[I].Links.Add({J,Box});Nodes[J].Links.Add({I,Box});
        return true;
    }
    void Spur(int Start,std::initializer_list<V> Path)
    {
        for(V P:Path)
        {
            int I=Add(P);
            if(!Link(Start,I)) break;
            Fronts.AddUnique(I);
            Start=I;
        }
    }
    int At(V P) const
    {
        for(int I=0;I<Nodes.Num();I++) if(Nodes[I].P.Equals(P,.1)) return I;
        return -1;
    }
    void Block(int SX,int SY)
    {
        V A=X*double(SX),B=Y*double(SY);
        int Last=-1,Start=-1;
        for(int Side=0;Side<4;Side++)
        {
            V Axis=Side%2?B:A, Other=Side%2?A:B;
            double Lane=(Side==1 || Side==2)?6990.:1010.;
            for(double D:{1010.,1110.,1790.,2830.,4000.,5340.,6320.,6890.,6990.})
            {
                double T=Side<2?D:8000.-D;
                int I=Add(Origin+Axis*T+Other*Lane);
                if(Start<0) Start=I;
                if(Last>=0 && I>=0 && Last!=I && !Link(Last,I))
                {
                    // Pass a pole on the building side, without using a traffic lane.
                    V Shift=Other*(Lane>4000?-165.:165.);
                    int U=Add(Nodes[Last].P+Shift);
                    int W=Add(Nodes[I].P+Shift);
                    if(Link(Last,U) && Link(U,W)) Link(W,I);
                }
                Last=I;
                if(I>=0 && D>=1790 && D<=6320) Shops.AddUnique(I);
            }
        }
        if(Last!=Start) Link(Last,Start);
    }
    Neighborhood(ASurveyWalker* In,Roads::Node A):Junction(A),Origin(A.X(),A.Y(),0),World(In)
    {
        District=Roads::HubAt(A);
        Station=Roads::StationAt(A);
        int Zone=CityPlan::District(Origin.X,Origin.Y);
        constexpr int Counts[]={24,20,14,19,18};
        Capacity=Counts[Zone];
        if(District<0 && !Roads::Controlled(A)) Capacity-=5;
        for(int I:{-1,1}) for(int J:{-1,1}) Block(I,J);
        if((A.I==PrintArcade::Row || A.I==PrintArcade::Row+1) &&
           (A.J==PrintArcade::Column || A.J==PrintArcade::Column+1))
        {
            auto Entry=[&](double Side){
                V Door(PrintArcade::North+Side*2990.,PrintArcade::East,0);
                const int Gate=Add(Door);
                for(int I=0;I<Gate;++I)
                    if(FMath::Abs(Nodes[I].P.X-Door.X)<3. && V::Dist2D(Nodes[I].P,Door)<700.)
                        Link(I,Gate);
                return Gate;
            };
            int Last=Entry(-1.);
            for(int K=0;K<4;K++)
            {
                int Face=(K+2)%4;
                V Center(PrintArcade::North+PrintArcade::Station(Face),PrintArcade::East,0);
                int Here=Add(Center);
                // Leave a clear sightline from the middle of the passage.
                int Look=Add(Center+(X*90.+Y*118.)*PrintArcade::Wall(Face));
                Link(Last,Here);
                if(Link(Here,Look))
                {
                    Exhibit[Face]=Look;
                    Fronts.AddUnique(Look);
                    Shops.AddUnique(Look);
                }
                Last=Here;
            }
            Link(Last,Entry(1.));
        }
        if((A.I==0 || A.I==-1) && (A.J==-9 || A.J==-8))
        {
            // Walk in from the school pavement, behind the backstop.
            // Spectators stay outside the rebound boards on both sides.
            auto PitchPoint=[](double U,double D)
            {
                V P=FWillowMatch::World({U,D,0.});P.Z=0.;
                return P;
            };
            for(int Side:{-1,1})
            {
                const double U=Side*614.;
                int OnPath=Add(PitchPoint(U,-700.));
                int Bend=Add(PitchPoint(U,-236.));
                int Spot=Add(PitchPoint(U,68.));
                bool Joined=false;
                for(int I=0;I<OnPath;I++)
                    if(FMath::Abs(Nodes[I].P.Y-Nodes[OnPath].P.Y)<2. &&
                       V::Dist2D(Nodes[I].P,Nodes[OnPath].P)<1090.)
                        Joined|=Link(I,OnPath);
                if(!Joined || !Link(OnPath,Bend) || !Link(Bend,Spot)) continue;
                PitchRail[Side<0?0:1]=Spot;
                if(Side<0)
                {
                    int Second=Add(PitchPoint(-630.,240.));
                    if(Link(Spot,Second)) PitchRail[2]=Second;
                }
            }
        }
        // Crossings are never placed over the inlet or rail supports.
        if(!Roads::Quay(A) && A.I!=-11)
        {
            for(V D:{X,Y,-X,-Y})
            {
                V R(-D.Y,D.X,0);
                int I=At(Origin+D*1110.+R*1010.),J=At(Origin+D*1110.-R*1010.);
                if(Link(I,J,A.Index()) && First<0) {First=I;Across=J;}
            }
        }
        if(Station>=0)
        {
            int End=At(StopPoint(1790,1010));
            int Entry=Add(StopPoint(1790,780));
            Link(End,Entry);
            Seat=Add(StopPoint(2520,780));
            int BenchEnd=Add(StopPoint(2270,780));
            Queue=Add(StopPoint(2820,780));
            Platform=Add(StopPoint(3149,724));
            Link(Entry,BenchEnd);Link(BenchEnd,Seat);Link(Seat,Queue);
            // Board from the pavement side of the stop flag.
            int Near=At(StopPoint(4000,1010));
            int Gate=Add(StopPoint(3350,754));
            Link(Near,Gate);Link(Gate,Platform);Link(Queue,Platform);
        }
        auto Branch=[&](V H,V D){
            V C=Origin+H;
            Spur(At(C-D*2990.),{C-D*1800.,C-D*810.,C,C+D*810.,C+D*1800.,C+D*2990.});
        };
        if(District==0)
        {
            for(double North:{4000.,-4000.})
                for(V D:{X,Y}) Branch(V(North,4000,0),D);
        }
        if(District==1) {Branch({4000,4000,0},X);Branch({4000,4000,0},Y);}
        if(District==2)
        {
            Branch({4000,4000,0},X);
            Spur(At(Origin+V(4000,1010,0)),{Origin+V(4000,3020,0),Origin+V(6990,3020,0)});
        }
        if(District==4)
        {
            Branch({4000,-4000,0},X);Branch({4000,-4000,0},Y);
            Branch({-4000,-4000,0},X);
        }
        // The quay is a pedestrian promenade, with separate, opposing
        // walking lines ending at the bridge approaches.
        if(District==3 || Roads::Quay(A))
        {
            for(double Offset:{-250.,-435.})
            {
                int Previous=-1;
                for(int I=-15;I<=15;I++)
                {
                    double East=Origin.Y+I*900.;
                    if(FMath::Abs(East)>30000. || Southbank::OnBridge(East)) { Previous=-1;continue; }
                    int Id=Add({Origin.X+Offset,East,0});
                    if(Link(Previous,Id)) {Fronts.AddUnique(Previous);Fronts.AddUnique(Id);}
                    if(Offset==-435.) Link(Id,At({Origin.X-250.,East,0}));
                    Previous=Id;
                }
            }
        }
        Shops.RemoveAll([&](int Id){return Nodes[Id].Links.IsEmpty();});
        Refuges.RemoveAll([&](int Id){return Nodes[Id].Links.IsEmpty() || Id==Seat || Id==Queue;});
    }
    // Return nodes in reverse travel order. Select the closest reachable
    // shelter if requested. The last step on a route is always a destination.
    TArray<Edge> Route(int Start,int Goal,bool Dry=false) const
    {
        TArray<Edge> Path;
        if(Start<0 || (Goal<0 && !Dry)) return Path;
        TArray<double> Cost;
        TArray<Edge> Parent;
        TArray<int> Pending;
        Cost.Init(1.e20,Nodes.Num());Parent.Init({-1,-1},Nodes.Num());
        Cost[Start]=0;Pending.Add(Start);
        while(!Pending.IsEmpty())
        {
            int Best=0;
            for(int I=1;I<Pending.Num();I++) if(Cost[Pending[I]]<Cost[Pending[Best]]) Best=I;
            int U=Pending[Best];Pending.RemoveAtSwap(Best);
            if(Dry?Refuges.Contains(U) && U!=Start:U==Goal)
            {
                while(U!=Start)
                {
                    Path.Add({U,Parent[U].Crossing}); U=Parent[U].To;
                }
                break;
            }
            for(auto E:Nodes[U].Links)
            {
                double D=Cost[U]+V::Distance(Nodes[U].P,Nodes[E.To].P)+(E.Crossing>=0?1750.:0.);
                if(D>=Cost[E.To]) continue;
                Parent[E.To]={U,E.Crossing};Cost[E.To]=D;Pending.AddUnique(E.To);
            }
        }
        return Path;
    }
};
