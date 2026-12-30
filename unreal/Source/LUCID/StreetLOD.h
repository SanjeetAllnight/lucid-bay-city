#pragma once
#include <algorithm>
#include <cmath>

namespace StreetLOD
{
// Use the display resolution for silhouette decisions. Temporal upsampling
// may change the internal render size several times in a single street.
inline double Focal(int Width,double HorizontalDegrees)
{
    const double Pixels=Width>0?std::clamp(Width,1440,2560):1920;
    return (.5*Pixels)/std::tan(std::clamp(HorizontalDegrees,20.,120.)*.008726646259971648);
}

inline double Coverage(double Lens,double Height,double DistanceSquared)
{
    return Lens*Height/std::sqrt(std::max(1.,DistanceSquared));
}

// Start at the previous level to make the thresholds directional. Large
// camera cuts and scanner zooms can still cross several levels at once.
inline int Person(double Pixels,int Previous)
{
    constexpr double Edges[]={420.,156.,64.};
    int Tier=Previous<0?0:std::min(Previous,3);
    while(Tier>0 && Pixels>Edges[Tier-1]*1.09) --Tier;
    while(Tier<3 && Pixels<Edges[Tier]*(Previous<0?1.:.91)) ++Tier;
    return Tier;
}

// One local player can afford a longer full-detail range than the crowd.
// Retain the face, straps and footwear through normal follow-camera zoom.
inline int Player(double Pixels,int Previous)
{
    constexpr double Edges[]={248.,152.};
    int Tier=std::clamp(Previous,0,2);
    while(Tier>0 && Pixels>Edges[Tier-1]*1.08) --Tier;
    while(Tier<2 && Pixels<Edges[Tier]*(Previous<0?1.:.92)) ++Tier;
    return Tier;
}

// Geometry on the fleet already follows the four cooked UE screen sizes.
// Hysteresis here is for the cost of the glass, tyre and paint shaders.
inline bool CarClose(double Pixels,bool WasClose)
{
    return Pixels>(WasClose?49.:61.);
}
inline double WheelPeriod(double Pixels)
{
    return Pixels>=112.?0.:Pixels>=56.?1./24.:Pixels>=30.?1./12.:.25;
}
}
