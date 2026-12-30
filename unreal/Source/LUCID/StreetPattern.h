#pragma once
#include "CityPlan.h"
#include <cstdint>

namespace StreetPattern
{
// No stream state. Visiting a block from a different direction, rebuilding
// only its hardware or waiting on another worker cannot change the result.
constexpr uint32_t Mix(uint32_t A)
{
    A^=A>>16; A*=0x7feb352du; A^=A>>15; A*=0x846ca68bu;
    return A^(A>>16);
}
constexpr uint32_t PlotSeed(int I,int J)
{
    return Mix(uint32_t(I+30)*18731u+uint32_t(J+30)*3751u);
}
// The renderer, the walking survey and CHROMA all refer to the same sign.
constexpr double WallLength=5370., EntryAwning=194., FasciaBase=310., FasciaHeight=72., ShopWidth=398.;
constexpr int MarketRow=0, MarketColumn=5;
constexpr bool MarketSubject(int Shop){return Shop==0 || Shop==6 || Shop==3 || Shop==4;}
constexpr double SignDepth(double Awning){return 27.+Awning+1.;}
constexpr double DoorInset(int I,int J,int Face)
{
    if(I==MarketRow && J==MarketColumn) return 72.;
    return 36.+6.*(Mix(PlotSeed(I,J)+uint32_t(42+Face*73)*0x9e3779b9u)%4);
}
constexpr int Bays(int I,int J,int K)
{
    const uint32_t V=Mix(PlotSeed(I,J)+uint32_t(11+73*K)*0x9e3779b9u);
    return CityPlan::District(CityPlan::North(I),CityPlan::East(J))==2?5+int(V%3):6+int(V%4);
}
constexpr double EntryOffset(int Count)
{
    return ((Count/2+.5)/Count-.5)*WallLength;
}
struct Front
{
    uint32_t Seed;
    int Area,Address;
    constexpr int Pick(int Salt,int Count) const
    {
        return int(Mix(Seed+uint32_t(Salt)*0x9e3779b9u)%uint32_t(Count));
    }
    // An odd stride visits each of the eight local businesses exactly once.
    constexpr int Shop(int Bay) const
    {
        return Area*8+(Pick(4,8)+Bay*(2*Pick(7,4)+1))%8;
    }
    // Use the closest furnished view in Interiors.png for each fascia in
    // BlockPrints. A distant window and its near door must agree on the use.
    constexpr int Room(int Bay) const
    {
        enum {Lobby,Arcade,Cafe,Office,Grocery,Records,Theatre,Kitchen};
        constexpr int Interior[][8]={
            {Cafe,Lobby,Cafe,Records,Kitchen,Records,Cafe,Grocery},
            {Lobby,Office,Office,Lobby,Lobby,Office,Lobby,Cafe},
            {Office,Office,Office,Office,Office,Office,Office,Office},
            {Kitchen,Office,Lobby,Cafe,Lobby,Grocery,Lobby,Office},
            {Grocery,Records,Lobby,Office,Grocery,Cafe,Kitchen,Office}};
        return Interior[Area][Shop(Bay)%8];
    }
    constexpr int Poster(int Bay) const
    {
        constexpr int Choices[][4]={{4,7,0,5},{5,3,1,4},{0,3,5,7},{1,6,3,0},{2,7,6,3}};
        return Choices[Area][(Pick(8,4)+Bay)%4];
    }
};
constexpr Front Side(int I,int J,int K)
{
    const uint32_t Seed=Mix(PlotSeed(I,J)+uint32_t(K+1)*0xd1b54a35u);
    // Address numbers increase north and east. Opposite sides of each
    // street have opposite parity, with room for 16 doors per side.
    const int Along=((K&1)?I:J)+CityPlan::Span;
    const int Address=100+Along*32+int((Seed>>9)&15u)*2+(K>>1);
    return {Seed,CityPlan::District(CityPlan::North(I),CityPlan::East(J)),Address};
}
}
