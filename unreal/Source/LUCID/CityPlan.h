#pragma once

// Shared with the offline layout checks. All distances are centimetres.
// North = X, east = Y. Block (i,j) uses its building centre, not road tile origin.
namespace CityPlan
{
constexpr int Limit=100000, Core=48000, Pitch=8000, NorthOffset=-3250;
constexpr int GroupSide=4, Span=14, Cull=58000;
constexpr int Sidewalk=6200, Front=5450, Tower=5350, Storey=345;
constexpr int AbsCoord(int V) { return V<0?-V:V; }
constexpr int North(int I) { return I*Pitch+NorthOffset+Pitch/2; }
constexpr int East(int J) { return J*Pitch+Pitch/2; }
constexpr int District(double X,double Y)
{
    const double A=X<0?-X:X, B=Y<0?-Y:Y;
    if(A<Core && B<Core) return 0;
    return A>B?(X>0?1:3):(Y>0?2:4);
}
struct Point { int X,Y; };
constexpr Point Stops[]={{-2300,36000},{69000,1080},{750,73030},{-85900,8000},{750,-73150}};
struct Palette { int MinFloors, MaxFloors, Facade; bool Industrial; };
constexpr Palette Kit[]={{4,7,3,false},{14,29,0,false},{2,4,2,true},{7,13,4,false},{4,7,3,false}};
constexpr bool ImportedRoad(int I,int J) { return I>=-4 && I<4 && J>=-4 && J<4; }
constexpr bool ImportedWalk(int I,int J) { return I>=-4 && I<=4 && J>=-4 && J<4; }
constexpr bool ImportedBuilding(int I,int J) { return I>=-6 && I<6 && J>=-6 && J<6; }

// Planning overlays only. Keep the current lots intact until their district review.
constexpr int CrossingX=North(-1)+Pitch/2, CrossingY=East(-10);
enum class Use { Standard, Tower, Plaza, Freight, Depot, Park, School, Quay, Inlet };
constexpr Use Reserve(int I,int J)
{
    if(I==9 && J==0) return Use::Tower;
    if(I==8 && J==0) return Use::Plaza;
    if(I==0 && J==9) return Use::Freight;
    if(I==1 && J==9) return Use::Depot;
    if((I==-1 || I==0) && J==-10) return Use::Park;
    if(I==-1 && J==-9) return Use::School;
    if(J>=-4 && J<4 && I==-10) return Use::Quay;
    if(J>=-4 && J<4 && I==-11) return Use::Inlet;
    return Use::Standard;
}
// Road lines numbered in the same direction as their perpendicular coordinate.
enum class Road { Local, Collector, Arterial };
constexpr Road Classify(int Line)
{
    return Line%8==0 ? Road::Arterial : Line%4==0 ? Road::Collector : Road::Local;
}
static_assert((2*Span)%GroupSide==0);
}

namespace Southbank
{
constexpr int Centre=CityPlan::North(-11), Bank=3000, HalfLength=30300;
constexpr int NorthLip=Centre+Bank, SouthLip=Centre-Bank;
constexpr int Top=Centre+4900, Bottom=Centre-4000;
constexpr int Bridge=16000, HalfDeck=1100, PierLength=2100, HalfPier=440;
constexpr double Abs(double X) { return X<0?-X:X; }
constexpr bool InDistrict(double X,double Y)
{
    return X>=Bottom && X<=CityPlan::North(-10)+3100 && Abs(Y)<=32000;
}
constexpr bool OnBridge(double Y) { return Abs(Abs(Y)-Bridge)<=HalfDeck; }
constexpr bool OnPier(double X,double Y)
{
    if(X<NorthLip-PierLength || X>NorthLip) return false;
    return Abs(Y)<=HalfPier || Abs(Abs(Y)-8000)<=HalfPier || Abs(Abs(Y)-24000)<=HalfPier;
}
constexpr bool OpenWater(double X,double Y)
{
    return Abs(X-Centre)<Bank && Abs(Y)<HalfLength && !OnBridge(Y) && !OnPier(X,Y);
}
// Ramps connect the 15 cm promenade to the old grid at all street mouths.
constexpr double Rise(double X,double Y,double RoadOffset)
{
    if(X>=Top && RoadOffset<900) return X>=Top+400?0.:15.*(Top+400-X)/400.;
    if(X>Top) return 15.;
    double Z=X<Bottom+400?15.*(X-Bottom)/400.:15.;
    if(Abs(Y)>31600) Z*= (32000-Abs(Y))/400.;
    return Z;
}
}
