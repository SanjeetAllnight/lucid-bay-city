#pragma once
#include "Fleet.h"
#include "TrafficLanes.h"
#include "CityClock.h"
#include <cstdint>

// Coordinates in centimetres. The middle of each directed road is parameterised
// by distance. A junction owns the last and first 13.4 m of adjacent streets.
namespace Street
{
using Roads::Node;
constexpr int Count=320, Services=3*Roads::HubCount;
constexpr double Entry=6660., Exit=1340.;
struct Person { double X,Y; int Crossing=-1; };
struct Car
{
    Node From{},Goal{};
    int Dir=0,Out=0,Model=0,Service=-1,Leg=0,Trips=0,Turns=0;
    unsigned Seed=1;
    double Along=0,Speed=0,Cruise=0,Travel=0,Water=0,Wait=0,Dwell=0;
    bool Diverted=false,Brake=false,Committed=false,Served=false,ExtraStop=false;
    int Indicator=0;
    Pose Body;
    LanePath Lanes;
    double X() const {return Body.X;}
    double Y() const {return Body.Y;}
    double Half() const {return Fleet::Models[Model].HalfLength;}
    double Width() const {return Fleet::Models[Model].HalfWidth;}
    int LinkId() const {return From.Index()*4+Dir;}
    bool Contains(double x,double y) const
    {
        if(std::abs(x-X())>600 || std::abs(y-Y())>600) return false;
        return std::abs(Body.Side(x,y))<Width()+37 && std::abs(Body.Ahead(x,y))<Half()+36;
    }
    unsigned Random() { Seed=1664525u*Seed+1013904223u; return Seed>>8; }
    bool AtCurb() const { return Served && Bay()>0 && std::abs(Along-Bay())<1.; }
    bool Pocket() const { return Out==(Dir+1)%4 && Roads::TurnLane(From,Dir); }
    // A trip is identified by the service, terminal and visit counter.
    // Parking and loading traffic still calls only at its home bay.
    int Terminal() const
    {
        if(Service<0 || Service>=Roads::StopCount) return -1;
        int Line=Service%Roads::HubCount;
        if(Leg==0) return Line;
        return Leg==ReturnLeg(Service)?Line+Roads::HubCount:-1;
    }
    static constexpr int ReturnLeg(int Id)
    {
        return Id<Roads::HubCount || Id%Roads::HubCount==3?5:3;
    }
    bool WaitingAt(int Stop) const {return Stop>=0 && Terminal()==Stop && AtCurb() && Dwell>0.;}
    double Bay() const
    {
        if(Service<0) return 0.;
        if(ExtraStop) return 4030.;
        if(Service>=Roads::StopCount) return Leg==0?Roads::ParkAlong:0.;
        if(Terminal()<0) return 0.;
        return Service<Roads::HubCount?Roads::StopAlong+265:8000-Roads::TaxiAlong+373;
    }
    double Lateral(double s) const
    {
        double Base=Roads::LaneOffset(From,Dir), GoalOffset=Roads::OuterOffset;
        double u=0;
        if(double Centre=Bay())
        {
            GoalOffset=Service<5?518:Service<10?553:520;
            // Return to the through lane before the connector takes over.
            const double Span=std::min(Service<5?1440.:1290.,s<Centre?Centre-Exit:Entry-Centre);
            u=1.-std::min(1.,std::abs(s-Centre)/Span);
        }
        else if(Pocket()) u=std::clamp((s-3170.)/1810.,0.,1.);
        else if(Lanes.Outer || Lanes.Changing())
            return Base+(GoalOffset-Base)*Lanes.Weight(s);
        return Base+(GoalOffset-Base)*u*u*(3.-2.*u);
    }
    // A quadratic centreline matches both lane tangents. Arc speed is
    // integrated from its derivative, including the long left turns.
    double Locate(double s,Pose& P) const
    {
        Node B=From.Next(Dir);
        double dx=B.I-From.I,dy=B.J-From.J;
        double vx=dx,vy=dy;
        if(s<=Entry)
        {
            double r=Lateral(s),slope=(Lateral(s+1)-Lateral(s-1))*.5;
            P.X=From.X()+dx*s-dy*r;
            P.Y=From.Y()+dy*s+dx*r;
            vx-=dy*slope; vy+=dx*slope;
        }
        else
        {
            const bool Outside=Lanes.EndsOutside();
            auto A=Roads::Lane(From,Dir,int(Entry),Pocket() || Outside);
            auto Z=Roads::Lane(B,Out,int(Exit),Outside);
            double t=(s-Entry)/(2.*Exit),u=1.-t;
            auto Curve=[&](double a,double b,double mid,double& v){
                if(Out==Dir) mid=(a+b)*.5;
                v=(u*(mid-a)+t*(b-mid))/Exit;
                return u*u*a+2.*t*u*mid+t*t*b;
            };
            P.X=Curve(A.X,Z.X,dx?Z.X:A.X,vx);
            P.Y=Curve(A.Y,Z.Y,dx?A.Y:Z.Y,vy);
        }
        double scale=std::sqrt(vx*vx+vy*vy);
        P.FX=vx/scale; P.FY=vy/scale;
        return scale;
    }
};
struct Flow
{
    std::array<Car,Count> Cars{};
    double Time=0,Rain=0;
    FCityClock Clock;
    bool Scheduled=false;
    double Busy=0;
    void Schedule(const FCityClock& In) { Scheduled=true;Clock=In;Busy=Clock.Rush(); }
    // Choose a small catchment, avoiding a single destination for all commuters.
    void Destination(Car& C)
    {
        int Zone=-1;
        double Draw=(C.Random()%100)*.01;
        if(C.Model==Fleet::Van && Draw<.69*Clock.Deliveries()) Zone=C.Trips%2?2:0;
        else if(Draw<.26*Clock.Shift()) Zone=2;
        else if(Draw<.42*Busy) Zone=Clock.Hour<12.?1:4;
        else if(Draw<.33*Clock.Late()) Zone=Fleet::Cab(C.Model)?0:3;
        else if(Draw<.16*Clock.Shops()) Zone=0;
        if(Zone<0) return;
        auto Hub=Roads::Hubs[Zone];
        C.Goal={Hub.I+int(C.Random()%5)-2,Hub.J+int(C.Random()%5)-2};
    }
    static constexpr double Cycle=52.;
    int Signal(bool north) const
    {
        double t=std::fmod(Time,Cycle)-(north?16.:0.);
        return t<0 || t>=14 ? 0 : t<11.5 ? 2 : 1;
    }
    bool Walk() const {double t=std::fmod(Time,Cycle);return t>=32 && t<36;}
    // Service circuits approach their assigned curb in the correct direction.
    // The quay loop uses Tide Bridge and the eastern end of the inlet.
    static int ServiceDirection(int id,int leg)
    {
        static constexpr int Ring[]={0,0,1,1,2,2,3,3};
        static constexpr int Quay[]={0,0,1,1,2,2,2,3,3,0};
        bool taxi=id>=5 && id<10;
        if(id%5==3)
        {
            // Reverse the same perimeter starting down the hub segment.
            return taxi?(Quay[(10-leg)%10]+2)%4:Quay[leg];
        }
        return taxi?(Ring[(8-leg)%8]+2)%4:Ring[leg];
    }
    static int Legs(int id) {return id%5==3?10:8;}
    void Plan(Car& c)
    {
        Node A=c.From.Next(c.Dir);
        if(c.Service>=0)
        {
            c.Out=ServiceDirection(c.Service,(c.Leg+1)%Legs(c.Service));
            return;
        }
        if(!c.Goal.Valid() || A.Index()==c.Goal.Index())
        {
            if(c.Goal.Valid()) c.Trips++;
            c.Diverted=false;
            do
            {
                c.Goal=Roads::FromIndex(c.Random()%Roads::Count);
                if(Scheduled) Destination(c);
            } while(Roads::Quay(c.Goal) || c.Goal.Index()==A.Index());
        }
        // Exact shortest paths around the inlet. Elsewhere Manhattan distance
        // is exact unless the trip starts or ends inside the waterfront.
        const bool coast=A.I<=-9 || c.Goal.I<=-10;
        Roads::Directions D;
        if(coast) D.Build(c.Goal,false);
        int best=100000;
        for(int j=0;j<4;j++)
        {
            if(!Roads::Allowed(A,c.Dir,j)) continue;
            Node B=A.Next(j);
            int distance=coast?D.Steps[B.Index()]:std::abs(B.I-c.Goal.I)+std::abs(B.J-c.Goal.J);
            int score=distance*16+(j==c.Dir?0:3)+int(c.Random()%6);
            // Divert before choosing a lane. Never change a reserved turn.
            if(Scheduled)
            {
                int Queue=0;
                for(int k=Head[A.Index()*4+j];k>=0;k=Next[k])
                    if(!Cars[k].AtCurb()) Queue++;
                score+=Queue*5+std::max(0,Queue-2)*19;
            }
            if(score<best) {best=score; c.Out=j;}
        }
    }
    Flow()
    {
        Owners.fill(-1);
        std::array<bool,Roads::Count*4> taken{};
        for(int i=0;i<Count;i++)
        {
            Car& c=Cars[i];
            c.Seed=157891u+13439u*i;
            c.Goal={99,99};
            if(i<Services)
            {
                c.Service=i;
                c.From=Roads::Hubs[i%5];
                c.Dir=ServiceDirection(i,0);
                if(c.Dir==2) c.From=c.From.Next(0);
                c.Model=i<5?Fleet::Bus+i:i<10?(i%2?Fleet::Taxi:Fleet::CityCab):
                    i==12?Fleet::Truck:i==10?Fleet::Van:i==11?Fleet::Garnet:i==13?Fleet::Estate:Fleet::Hatch;
                c.Along=c.Bay();
                c.Dwell=4.+(i*7)%13;
                c.Served=true;
            }
            else
            {
                int limit=i<94?4:12;
                do
                {
                    c.From={int(c.Random()%(limit*2+1))-limit,int(c.Random()%(limit*2+1))-limit};
                    c.Dir=c.Random()%4;
                } while(!Roads::Link(c.From,c.Dir) || taken[c.LinkId()] ||
                    (c.Dir==0 && Roads::HubAt(c.From)>=0) ||
                    (c.Dir==2 && Roads::HubAt(c.From.Next(2))>=0));
                int zone=CityPlan::District(c.From.X(),c.From.Y());
                c.Model=zone?Fleet::Local(zone,c.Random()%6):Fleet::Moving(i);
                if(c.Model==Fleet::Truck) c.Model=Fleet::Van;
                c.Along=2050+c.Random()%3450;
                c.Speed=375.;
            }
            taken[c.LinkId()]=true;
            c.Cruise=c.Model>=Fleet::Truck?845.:950.+c.Random()%375;
            Plan(c);
            c.Locate(c.Along,c.Body);
        }
    }
    bool Blocked(double x,double y,double clearance=0) const
    {
        for(const auto& c:Cars)
            if(c.Contains(x,y) && clearance<Fleet::Models[c.Model].Height+40) return true;
        return false;
    }
    // One owner per conflict area, held from front bumper entry until
    // the back bumper clears the outgoing zebra. Index queues by directed link.
    std::array<int,Roads::Count> Owners{};
    std::array<int,Roads::Count*4> Head{};
    std::array<int,Count> Next{};
#include "LanePlanning.inl"
    // A walk invitation is not clearance: an earlier turn can still own
    // the intersection. At unsignalled zebras also require a braking gap.
    bool CanEnter(int box) const
    {
        if(box<0 || box>=Roads::Count || Owners[box]>=0) return false;
        Node B=Roads::FromIndex(box);
        if(Roads::Controlled(B) && !Walk()) return false;
        for(const Car& C:Cars)
        {
            if(std::max(std::abs(C.X()-B.X()),std::abs(C.Y()-B.Y()))<1280+C.Half()) return false;
            if(C.From.Next(C.Dir).Index()==box &&
                (C.Committed || Entry-C.Half()-C.Along<C.Speed*C.Speed/420.)) return false;
        }
        return true;
    }
    bool CanMerge(const Car& c) const
    {
        // Check the rear gap before leaving a bay, including a vehicle
        // which has already been granted entry to the upstream junction.
        for(int j=Head[c.LinkId()];j>=0;j=Next[j])
        {
            const auto& a=Cars[j];
            if(&a==&c || a.AtCurb()) continue;
            double d=a.Along-c.Along;
            if(d<c.Half()+a.Half()+160 && -d<c.Half()+a.Half()+200+a.Speed*1.65) return false;
        }
        int owner=Owners[c.From.Index()];
        return owner<0 || Cars[owner].Out!=c.Dir || c.Along>4100.;
    }
    template<class Depth>
    void Step(double dt,double x,double y,Depth depth)
    {
        Person player{x,y};
        StepPeople(dt,&player,1,depth);
    }
    template<class Depth>
    void StepPeople(double dt,const Person* people,int total,Depth depth,
                    const VehicleFootprint* vehicles=nullptr,int vehicleCount=0)
    {
        Head.fill(-1);
        std::array<int,Roads::Count> requests;
        requests.fill(-1);
        std::array<double,Count> limit{},target{};
        for(int i=0;i<Count;i++)
        {
            auto& c=Cars[i];
            int edge=c.LinkId();
            Next[i]=Head[edge]; Head[edge]=i;
            if(Owners[c.From.Index()]==i && c.Along>Exit+c.Half()+35) Owners[c.From.Index()]=-1;
        }
        // Commit the paths before evaluating relative traffic gaps. A
        // following driver sees the same lane choice as the one in front.
        for(auto& c:Cars) if(!c.Lanes.Planned) PickLane(c);
        if(vehicleCount>0) for(int i=0;i<Count;++i)
            limit[i]=PlanBypass(Cars[i],vehicles,vehicleCount,people,total);
        for(int i=0;i<Count;i++)
        {
            Car& c=Cars[i];
            Node B=c.From.Next(c.Dir);
            int box=B.Index();
            double stopLine=Entry-c.Half()-35;
            double room=vehicleCount>0?limit[i]:1e6;
            c.Water=std::max(0.,double(depth(c.X(),c.Y())));
            double grip=std::clamp(1.-Rain*.19-c.Water*.005,.30,1.);
            double decel=320.*grip;
            double goal=grip*std::min(c.Cruise,Roads::SpeedKmh(c.From,c.Dir)/.036);
            bool heavy=c.Model>=Fleet::Truck;
            if(Scheduled) goal*=1.-.12*Busy;
            if(c.Lanes.Bypass && !c.Lanes.Settled(c.Along))
                goal=std::min(goal,(heavy?382.:505.)*grip);
            if(c.Out!=c.Dir)
            {
                double corner=heavy?302.:c.Pocket()?395.:502.;
                goal=std::min(goal,std::sqrt(corner*corner+2.*decel*std::max(0.,Entry-c.Along)));
            }
            auto Hold=[&](double gap){room=std::min(room,std::max(0.,gap));};
            for(int j=Head[c.LinkId()];j>=0;j=Next[j])
            {
                auto& a=Cars[j];
                if(a.Along<=c.Along || a.AtCurb() || Parallel(c,a)) continue;
                double gap=a.Along-c.Along-a.Half()-c.Half()-108;
                Hold(gap);
                goal=std::min(goal,std::sqrt(a.Speed*a.Speed+2*decel*std::max(0.,gap)));
            }
            if(c.Dwell>0) { c.Dwell=std::max(0.,c.Dwell-dt); Hold(0); }
            else if(c.AtCurb() && !CanMerge(c)) Hold(0);
            if(c.Bay())
            {
                // Ease in before leaving the through lane.
                double distance=std::abs(c.Bay()-c.Along);
                goal=std::min(goal,320.+std::max(0.,distance-1030.)*.33);
            }
            if(c.Bay() && !c.Served)
            {
                Hold(c.Bay()-c.Along);
                if(room<.5 && c.Bay()-c.Along<.5)
                {
                    c.Served=true;
                    c.Dwell=heavy?12.:7.;
                    if(Scheduled)
                    {
                        if(c.Service<5) c.Dwell=10.+23.*(1.-Clock.Day())*(1.-Clock.Late())-3.*Busy;
                        else if(c.Service<10) c.Dwell=17.-10.*std::max(Clock.Late(),Busy);
                        else if(c.Service==12 || c.Service==10) c.Dwell=48.-39.*Clock.Deliveries();
                        else c.Dwell=23.-14.*Busy;
                    }
                    if(c.ExtraStop) c.Dwell=3.;
                    else c.Trips++;
                }
            }
            bool crossing=false;
            for(int n=0;n<vehicleCount;++n) Hold(VehicleGap(c,vehicles[n],crossing));
            for(int n=0;n<total;n++)
            {
                const auto& p=people[n];
                if(p.Crossing==box) crossing=true;
                if(std::abs(p.X-c.X())>10500 || std::abs(p.Y-c.Y())>10500) continue;
                double dx=std::abs(p.X-B.X()),dy=std::abs(p.Y-B.Y());
                if(std::max(dx,dy)<1270 && std::min(dx,dy)<865) crossing=true;
                double forward=c.Body.Ahead(p.X,p.Y);
                if(forward>0 && std::abs(c.Body.Side(p.X,p.Y))<c.Width()+65 &&
                   (c.Out==c.Dir || forward<1600. || forward<Entry-c.Along))
                    Hold(forward-c.Half()-100.);
                if(c.Along<Entry && forward>0 && forward<2500 && (c.Bay() || c.Pocket() || c.Lanes.Changing()))
                {
                    for(double s=c.Along+50;s<Entry && s<c.Along+2450;s+=50)
                    {
                        Pose q; c.Locate(s,q);
                        if(std::abs(q.Ahead(p.X,p.Y))<c.Half()+72 && std::abs(q.Side(p.X,p.Y))<c.Width()+60)
                        {Hold(s-c.Along-50);break;}
                    }
                }
                // Sample ahead around a bend, including both sides of the exit.
                if(dx<1900 && dy<1900 && c.Along>4400)
                {
                    for(double s=c.Along+65;s<=8000+Exit;s+=65)
                    {
                        Pose q; c.Locate(s,q);
                        if(std::abs(q.Ahead(p.X,p.Y))<c.Half()+80 &&
                           std::abs(q.Side(p.X,p.Y))<c.Width()+60)
                        {Hold((s-c.Along-65)*.46);break;}
                    }
                }
            }
            if(!c.Committed && c.Along>2600)
            {
                bool open=!crossing && (!Roads::Controlled(B) || Signal(c.Dir%2==0)==2);
                for(int j=Head[box*4+c.Out];j>=0;j=Next[j])
                    if(!Cars[j].AtCurb() && Cars[j].Along<Exit+2*c.Half()+Cars[j].Half()+250) open=false;
                if(open && Owners[box]<0 && stopLine-c.Along<900 && room>stopLine-c.Along)
                {
                    int& pick=requests[box];
                    if(pick<0 || c.Wait>Cars[pick].Wait) pick=i;
                }
                if(!open || Owners[box]>=0) Hold(stopLine-c.Along);
            }
            limit[i]=room;
            target[i]=goal;
        }
        for(int i=0;i<Count;i++)
        {
            Car& c=Cars[i];
            int box=c.From.Next(c.Dir).Index();
            double stopLine=Entry-c.Half()-35;
            if(!c.Committed && requests[box]==i)
            {
                Owners[box]=i;
                c.Committed=true;
            }
            double gap=limit[i];
            if(!c.Committed)
            {
                // Approach a green junction at cruising speed until the
                // reservation window. A losing request must still stop.
                if(stopLine-c.Along<900) gap=std::min(gap,std::max(0.,stopLine-c.Along));
                c.Wait=stopLine-c.Along<900?c.Wait+dt:0.;
            }
            double accel=c.Model>=Fleet::Truck?133.:224.;
            double desired=std::max(target[i],c.Speed-dt*310.);
            double speed=std::min({desired,std::sqrt((560.-Rain*100.)*gap),c.Speed+dt*accel});
            if(gap<.25) speed=0.;
            c.Brake=speed<10 || speed<c.Speed-40*dt;
            double delta=std::min(gap,speed*dt);
            c.Speed=speed;
            double rate=c.Locate(c.Along,c.Body);
            c.Along+=delta/rate;
            c.Travel+=delta;
            if(c.Along>=8000.+Exit)
            {
                if(c.Dir!=c.Out) c.Turns++;
                c.From=c.From.Next(c.Dir);
                c.Dir=c.Out;
                c.Along-=8000.;
                c.Wait=0; c.Committed=false; c.Served=false; c.ExtraStop=false;
                c.Lanes=LanePath{c.Lanes.EndsOutside()};
                if(c.Service>=0) c.Leg=(c.Leg+1)%Legs(c.Service);
                Plan(c);
                // One diversion per trip. A negative sample means unsurveyed.
                if(Scheduled && c.Service<0 && !c.Diverted)
                {
                    Node At=c.From.Next(c.Dir);
                    auto Water=[&](int Dir){
                        Node NextNode=At.Next(Dir);
                        return depth((At.X()+NextNode.X())*.5,(At.Y()+NextNode.Y())*.5);
                    };
                    if(Water(c.Out)>58.)
                    {
                        int Best=999;
                        for(int D=0;D<4;D++) if(Roads::Allowed(At,c.Dir,D))
                        {
                            auto Z=Water(D);
                            Node B=At.Next(D);
                            int Cost=std::abs(B.I-c.Goal.I)+std::abs(B.J-c.Goal.J);
                            if(Z>=0 && Z<28 && Cost<Best) {Best=Cost;c.Out=D;c.Diverted=true;}
                        }
                    }
                }
            }
            c.Locate(c.Along,c.Body);
            c.Indicator=c.Lanes.Signal(c.Along);
            if(c.Along>=(c.Pocket()?2410.:4290.) && c.Out!=c.Dir)
                c.Indicator=(c.Dir+1)%4==c.Out?1:-1;
            if(c.Bay() && std::abs(c.Along-c.Bay())<1460)
                c.Indicator=c.Dwell>1?0:c.Served?-1:1;
        }
        Time+=dt;
    }
};
}
