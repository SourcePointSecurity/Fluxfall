#pragma once
#include "LongreachRules.h"
#include "SkyCards.h"

namespace Skyvault
{
constexpr double Trigger=173.,Height=360.;
struct FPlan
{
    int Id=-1;
    Longreach::FLane Axis{};
    double Reach=2000.;
    TArray<Longreach::FPort> Doors, Facades, Towers, Consoles, Story;
    TArray<Longreach::FPort> Halls;
    int Region() const {return Id/6;}
    bool Present() const {return Id>=0&&Id<Total;}
    // 0/1 elevated. 2/3 launch from below to 0/1. Top pads feed each other.
    FVector Pad(int I) const {return Axis.At((I%2?1.:-1.)*(I<2?Reach:314.),0.,I<2?Height:0.);}
    int Goal(int I) const {return I>1?I-2:1-I;}
};
}
