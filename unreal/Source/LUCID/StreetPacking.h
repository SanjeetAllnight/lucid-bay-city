#pragma once
#include <cmath>
#include <cstdint>

namespace StreetPacking
{
// One city-wide 1/16 cm lattice. The high byte of each biased axis is
// shared by vertices in the same 40.96 m page. Adjacent lots therefore
// round a common corner identically, including on the negative axes.
constexpr int Bias=1<<23;
constexpr float Step=1.f/16.f;
constexpr double Limit=(Bias-1)*Step;
inline uint32_t Grid(double Position)
{
    return static_cast<uint32_t>(std::floor(Position*16.+.5)+Bias);
}
inline uint32_t Page(uint32_t X,uint32_t Y,uint32_t Z)
{
    return (X>>16) | ((Y>>16)<<8) | ((Z>>16)<<16);
}
inline float Origin(uint32_t Key,int Axis)
{
    return (int((Key>>(8*Axis))&255u)*65536-Bias)*Step;
}
inline float Decode(uint16_t Low,uint32_t Key,int Axis)
{
    return Origin(Key,Axis)+Low*Step;
}
}
