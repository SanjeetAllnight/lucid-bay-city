#pragma once
#include "StreetPattern.h"

// East Market's public print gallery runs north/south. Both apertures,
// pedestrian links and the walking volume use this same datum in cm.
namespace PrintArcade
{
constexpr int Row=StreetPattern::MarketRow,Column=StreetPattern::MarketColumn;
constexpr double North=CityPlan::North(Row),Offset=1105.,East=CityPlan::East(Column)+Offset;
constexpr double End=StreetPattern::WallLength*.5,Reveal=2285.,Door=171.,Width=298.,Height=355.;
constexpr double Abs(double V){return V<0.?-V:V;}
constexpr bool OnPlot(int I,int J){return I==Row && J==Column;}
constexpr int Bay(int Face)
{
    if(Face!=0 && Face!=2) return -1;
    const double Side=Face==0?Offset:-Offset;
    return int((.5+Side/StreetPattern::WallLength)*StreetPattern::Bays(Row,Column,Face));
}
constexpr bool Fits(int Face)
{
    const double Span=StreetPattern::WallLength/StreetPattern::Bays(Row,Column,Face);
    const double A=End+(Face==0?Offset:-Offset);
    return Bay(Face)!=StreetPattern::Bays(Row,Column,Face)/2 &&
        Abs(A-(Bay(Face)+.5)*Span)+Door+33.<Span*.5;
}
static_assert(Fits(0) && Fits(2),"Keep both public passage openings in their reserved bays");
constexpr bool Walk(double X,double Y)
{
    const double Along=Abs(X-North);
    return Along<=End+175. && Abs(Y-East)<(Along>=Reveal-40.?Door-39.:Width-45.);
}
constexpr bool Nearby(double X,double Y)
{
    return Abs(X-North)<End+1200 && Abs(Y-East)<1610;
}
constexpr bool Inside(double X,double Y)
{
    return Abs(X-North)<=End && Walk(X,Y);
}
// Walking order from CHROMA at the south end. Alternate walls.
constexpr double Station(int Face){return (int((Face+2)%4)-1.5)*1020.;}
constexpr int Wall(int Face){return Face%2?1:-1;}
constexpr bool Showing(double Hour){return Hour>=18. && Hour<22.;}
constexpr double PaperHeight=141.75,PaperWidth=252.,Centre=174.,Mount=Width-19.;
}
