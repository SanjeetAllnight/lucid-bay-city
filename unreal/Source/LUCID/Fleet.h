#pragma once
#include "RoadNetwork.h"

namespace Fleet
{
enum Model { Saloon, Pearl, Taxi, Garnet, Hatch, Estate, CityCab, Van, Truck, Bus, Count=Bus+Roads::HubCount };
struct Spec
{
    const char* Name;
    double Radius; // tyre radius in metres
    int HalfLength, HalfWidth, Height, LightHeight, LampOffset; // cm
    double Axle,Track,Roof; // half wheelbase, half track & roof in metres
};
constexpr Spec Models[]={
    {"saloon",.356,248,99,149,68,60,1.455,0.819,1.454},
    {"pearl",.385,239,100,177,81,61,1.410,0.844,1.713},
    {"taxi",.346,243,99,175,68,60,1.455,0.821,1.528},
    {"garnet",.358,241,100,139,63,58,1.441,0.848,1.343},
    {"hatch",.346,219,97,155,69,58,1.320,0.770,1.497},
    {"estate",.378,250,100,166,81,61,1.462,0.834,1.561},
    {"citycab",.36,238,99,189,69,61,1.478,0.827,1.710},
    {"van",.356,243,99,214,74,68,1.455,0.848,2.140},
    {"truck",.432,327,110,318,74,78,1.860,0.949,2.620},
    {"M1",.474,474,123,335,74,93,2.560,1.094,3.110},
    {"N2",.474,474,123,335,74,93,2.560,1.094,3.110},
    {"F3",.474,474,123,335,74,93,2.560,1.094,3.110},
    {"Q4",.474,474,123,335,74,93,2.560,1.094,3.110},
    {"W5",.474,474,123,335,74,93,2.560,1.094,3.110}
};
static_assert(sizeof(Models)/sizeof(*Models)==Count);
constexpr bool Cab(int M) {return M==Taxi || M==CityCab;}
// General traffic mix. Heavy vehicles follow dedicated service circuits.
constexpr int Moving(int Id)
{
    constexpr int Mix[]={Saloon,Hatch,Taxi,Van,Pearl,Saloon,Garnet,CityCab,Estate,Hatch,Saloon,Pearl,Taxi,Van,Hatch,Estate,Garnet};
    return Mix[(Id*7+Id/10*11)%17];
}
constexpr int Local(int Area,int Seed)
{
    constexpr int Mix[][6]={
        {Taxi,CityCab,Van,Hatch,Saloon,Taxi},
        {Saloon,Garnet,Pearl,Estate,Saloon,Garnet},
        {Van,Truck,Van,Estate,Truck,Pearl},
        {Estate,Hatch,CityCab,Van,Pearl,Hatch},
        {Hatch,Estate,Pearl,Saloon,Hatch,Van}
    };
    return Mix[Area][Seed%6];
}
}
