#pragma once
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

namespace StreetVisibility
{
// LastRenderTimeOnScreen is refreshed after UE's per-view visibility tests;
// a shadow draw alone does not refresh it. Never hide a component based on
// its history: it needs current bounds so the renderer can rediscover it.
// The near guard also covers the chase camera and close offscreen shadows.
inline bool NeedsPose(const UPrimitiveComponent& Body,double DistanceSquared)
{
    if(DistanceSquared<1600.*1600.) return true;
    const double Now=Body.GetWorld()->GetTimeSeconds();
    return Now<.25 || Now-Body.GetLastRenderTimeOnScreen()<.20;
}
}
