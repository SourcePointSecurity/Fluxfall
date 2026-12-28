#pragma once
#include "RailCards.h"
#include "LongreachRules.h"

namespace Railhead
{
struct FPlan
{
    int Id=-1;
    Longreach::FLane Track{};
    TArray<Longreach::FPort> Halls,Doors,Facades,Story,Markers,Stations;
    int Region()const{return Id/6;}
    bool Present()const{return Id>=0&&Id<Total;}
    FVector Pad(int I)const{return Track.At(I?1430.:-1430.,I?235.:-235.);}
};
}
