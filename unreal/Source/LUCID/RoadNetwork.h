#pragma once
#include "CityPlan.h"
#include <array>
#include <algorithm>
#include <cmath>

// Integer street intersections, north first. A segment is 80 metres long.
// Direction order is clockwise. A driver keeps to the right of the centreline.
namespace Roads
{
using namespace CityPlan;
constexpr int Extent=12, Width=2*Extent+1, Count=Width*Width;
struct Node
{
    int I,J;
    constexpr int X() const { return NorthOffset+I*Pitch; }
    constexpr int Y() const { return J*Pitch; }
    constexpr bool Valid() const { return AbsCoord(I)<=Extent && AbsCoord(J)<=Extent; }
    constexpr int Index() const { return (I+Extent)*Width+J+Extent; }
    constexpr Node Next(int Dir) const
    {
        return {I+(Dir==0)-(Dir==2),J+(Dir==1)-(Dir==3)};
    }
};
constexpr Node FromIndex(int Id) { return {Id/Width-Extent,Id%Width-Extent}; }
constexpr Node Hubs[]={{0,4},{8,0},{0,9},{-10,2},{0,-9}};
constexpr int HubCount=sizeof(Hubs)/sizeof(*Hubs);
constexpr int HubAt(Node A)
{
    for(int K=0;K<HubCount;K++) if(Hubs[K].Index()==A.Index()) return K;
    return -1;
}
// Both directions use the same layout in the driver's local frame. The
// second stop is two blocks east, facing south. Its taxi rank faces north.
constexpr int StopCount=HubCount*2;
constexpr int Opposite(int Id) { return (Id+HubCount)%StopCount; }
constexpr int Facing(int Id) { return Id<HubCount?1:-1; }
constexpr Node StopNode(int Id)
{
    Node A=Hubs[Id%HubCount];
    if(Id>=HubCount) A.J+=2;
    return A;
}
constexpr int StationAt(Node A)
{
    if(int Id=HubAt(A);Id>=0) return Id;
    int Id=HubAt({A.I,A.J-2});
    return Id<0?-1:Id+HubCount;
}
constexpr Point Platform(int Id,int Forward,int Right)
{
    auto A=StopNode(Id);
    const int S=Facing(Id);
    return {A.X()+(S<0?Pitch:0)+S*Forward,A.Y()+S*Right};
}
constexpr bool Quay(Node A) { return A.I==-10 && AbsCoord(A.J)<4; }
constexpr bool Bridge(Node A) { return Southbank::OnBridge(A.Y()); }
constexpr bool Link(Node A,int Dir,bool Foot=false)
{
    Node B=A.Next(Dir);
    if(!A.Valid() || !B.Valid()) return false;
    if(!Quay(A) && !Quay(B)) return true;
    if(A.I==B.I) return Foot; // Lantern Quay is pedestrianised.
    if(A.I==-11 || B.I==-11) return Bridge(A);
    return Foot || Bridge(A);
}
constexpr Road Class(Node A,int Dir)
{
    if(!(Dir%2) && Bridge(A) && A.I<=-9) return Road::Collector;
    return Classify(Dir%2?A.I:A.J);
}
constexpr bool Controlled(Node A)
{
    if(Quay(A) || (A.I==-11 && AbsCoord(A.J)<4)) return false;
    if(AbsCoord(A.I)<=3 && AbsCoord(A.J)<=1) return true;
    if(HubAt(A)>=0 || (A.I==-9 && Bridge(A))) return true;
    return Classify(A.I)!=Road::Local && Classify(A.J)!=Road::Local;
}
constexpr bool TurnLane(Node A,int Dir)
{
    Node End=A.Next(Dir);
    // A dedicated right pocket needs both exits and a clear approach.
    if((Dir==2 && StationAt(End)>=0) || (Dir==0 && StationAt(A)>=0)) return false;
    // The original survey reserves the outer lanes for parked vehicles.
    if(AbsCoord(A.I)<=4 && AbsCoord(A.J)<=2 && AbsCoord(End.I)<=4 && AbsCoord(End.J)<=2) return false;
    if(Dir%2 && A.I==1 && AbsCoord(A.J)<=6) return false; // railway piers
    return Link(A,Dir) && Controlled(End) && Class(A,Dir)!=Road::Local
        && Link(End,Dir) && Link(End,(Dir+1)%4);
}
// The dashed line at 348 cm divides the two 3.3 m lanes. Only release
// the outer one to through traffic where it is clear over the whole link.
// Check each direction separately since the right-turn pocket is one-way.
constexpr bool TwoThroughLanes(Node A,int Dir)
{
    Node End=A.Next(Dir);
    if(!Link(A,Dir) || Class(A,Dir)==Road::Local || TurnLane(A,Dir)) return false;
    if((A.I<=-10 || End.I<=-10) && (AbsCoord(A.J)<=4 || AbsCoord(End.J)<=4)) return false;
    if(Dir%2 && A.I==1) return false;
    if(!(Dir%2) && StationAt(Dir==0?A:End)>=0) return false;
    // The original parked fleet straddles the edges of the imported grid.
    return (AbsCoord(A.I)>4 || AbsCoord(A.J)>4) &&
           (AbsCoord(End.I)>4 || AbsCoord(End.J)>4);
}
constexpr int OuterOffset=517;
constexpr bool Allowed(Node At,int Heading,int Exit)
{
    return Link(At,(Heading+2)%4) && Link(At,Exit) && Exit!=(Heading+2)%4;
}
constexpr int LaneOffset(Node A,int Dir)
{
    if(Dir==3 && A.I==1) return 125;
    return 187;
}
constexpr Point Lane(Node A,int Dir,int Along,bool Turn=false)
{
    int Right=Turn?OuterOffset:LaneOffset(A,Dir);
    Node B=A.Next(Dir);
    return {A.X()+(B.I-A.I)*Along-(B.J-A.J)*Right,
            A.Y()+(B.J-A.J)*Along+(B.I-A.I)*Right};
}
// Rounded connectors run from the stop bar to the far side of the box.
// Both tangents meet at the intersection of the two lane centrelines.
inline Point Connector(Node At,int In,int Out,double T)
{
    Node Prev=At.Next((In+2)%4);
    bool Pocket=Out==(In+1)%4 && TurnLane(Prev,In);
    Point A=Lane(Prev,In,Pitch-1340,Pocket), B=Lane(At,Out,1340);
    if(In==Out) return {int(std::round(A.X+(B.X-A.X)*T)),int(std::round(A.Y+(B.Y-A.Y)*T))};
    Point Corner=In%2?Point{A.X,B.Y}:Point{B.X,A.Y};
    auto Curve=[T](int Start,int Mid,int End){
        double U=1.-T;
        return int(std::round(U*U*Start+2.*T*U*Mid+T*T*End));
    };
    return {Curve(A.X,Corner.X,B.X),Curve(A.Y,Corner.Y,B.Y)};
}
constexpr int WalkLine=1010;
constexpr int StopAlong=2520, TaxiAlong=2700, ParkAlong=5110;
constexpr Point Access(Node Hub,int Kind)
{
    return {Hub.X()+(Kind==0?StopAlong:Kind==1?TaxiAlong:ParkAlong),Hub.Y()+(Kind==1?-WalkLine:WalkLine)};
}
constexpr Point StopAccess(int Id,int Kind)
{
    return Kind==2?Access(Hubs[Id%HubCount],Kind):
        Platform(Id,Kind==0?StopAlong:TaxiAlong,Kind==0?WalkLine:-WalkLine);
}
// T runs from -1 on approach through 0 in a marked berth to +1 at exit.
inline Point Berth(Node Hub,bool Taxi,int Slot,double T)
{
    int Dir=Taxi?-1:1;
    double U=std::abs(T);
    double Offset=553.-366.*U*U*(3.-2.*U);
    int Centre=Taxi?TaxiAlong:ParkAlong;
    return {Hub.X()+Centre+(Slot?373:-373)+int(Dir*950*T),Hub.Y()+int(Dir*Offset)};
}
// Corner ramps stop at the 9 m pavement edge. Keep the surveyed crown
// and the waterfront's continuous raised promenade on their own grades.
constexpr bool Ramps(Node A)
{
    return A.Valid() && Controlled(A) && (A.J!=0 || AbsCoord(A.I)>4)
        && !(A.I<=-10 && AbsCoord(A.J)<=4);
}
constexpr int RampStart=720, RampEnd=900, PadMin=1010, PadMax=1220;
inline double CurbRise(double X,double Y)
{
    Node A{int(std::round((X-NorthOffset)/Pitch)),int(std::round(Y/Pitch))};
    double DX=std::abs(X-A.X()),DY=std::abs(Y-A.Y());
    double Along=std::max(DX,DY),Across=std::min(DX,DY);
    if(Along<PadMin || Along>PadMax || Across<RampStart || Across>RampEnd || !Ramps(A)) return -1.;
    return 15.*(Across-RampStart)/(RampEnd-RampStart);
}
constexpr int SpeedKmh(Node A,int Dir)
{
    return Class(A,Dir)==Road::Arterial?50:Class(A,Dir)==Road::Collector?40:30;
}
// Reverse breadth-first search. Build once per selected destination. Each
// reachable junction points to its next legal link, including bridge detours.
struct Directions
{
    std::array<int,Count> Next{}, Steps{};
    bool Walking=false;
    void Build(Node Target,bool Foot)
    {
        Walking=Foot;
        Next.fill(-1); Steps.fill(-1);
        if(!Target.Valid()) return;
        std::array<Node,Count> Queue{};
        int Tail=0;
        Queue[Tail++]=Target;
        Steps[Target.Index()]=0;
        for(int Head=0;Head<Tail;Head++)
        {
            Node A=Queue[Head];
            for(int D=0;D<4;D++)
            {
                Node B=A.Next(D);
                if(!Link(A,D,Foot) || Steps[B.Index()]>=0) continue;
                Steps[B.Index()]=Steps[A.Index()]+1;
                Next[B.Index()]=A.Index();
                Queue[Tail++]=B;
            }
        }
    }
    // Join the closest street at the end that leads towards the destination.
    int Join(double X,double Y) const
    {
        double U=(X-NorthOffset)/Pitch,V=Y/Pitch;
        auto Line=[](double Q){ return std::clamp(int(std::round(Q)),-Extent,Extent); };
        Node A{Line(U),Line(V)};
        bool NS=std::abs(V-A.J)<std::abs(U-A.I);
        int Dir=NS?(U>A.I?0:2):(V>A.J?1:3);
        Node B=A.Next(Dir);
        int Id=A.Index();
        // Equal-length grid paths can start in two directions. Prefer
        // continuing along the current block over doubling back to A.
        if(Link(A,Dir,Walking) && Steps[Id]>0 && Steps[B.Index()]==Steps[Id]-1 &&
           (NS?std::abs(U-A.I):std::abs(V-A.J))>.17)
            return B.Index();
        return Id;
    }
};
}
