#pragma once
#include "MechRules.h"

namespace Mech
{
constexpr const TCHAR* Name(int K)
{
    constexpr const TCHAR* Labels[]={TEXT("RASPJAW"),TEXT("GRAVEBELL"),TEXT("DREADWING"),
        TEXT("BLIND SUN"),TEXT("RED HEADSMAN")};
    return Valid(K)?Labels[K-1]:TEXT("");
}
constexpr const TCHAR* Read(int K,int Pattern)
{
    constexpr const TCHAR* Warnings[Last][Stages]={
        {TEXT("JAW RUSH"),TEXT("RIPPING RUN"),TEXT("RUSH + FIRE")},
        {TEXT("BELL STRIKE"),TEXT("SPLIT SALVO"),TEXT("FOUR MARKS")},
        {TEXT("NEEDLE"),TEXT("TWIN BOLTS"),TEXT("FIVE BOLTS")},
        {TEXT("SUN RAY"),TEXT("TWIN RAYS"),TEXT("THREE RAYS")},
        {TEXT("CLEAVE"),TEXT("HELM SPLIT"),TEXT("WIDE REAP")}
    };
    return Valid(K)?Warnings[K-1][Beat(Pattern)]:TEXT("");
}
constexpr const TCHAR* Hint(int K,int Pattern)
{
    return Required(K,Pattern)>1?TEXT("TWO LENS HITS"):
        K==Rasp?TEXT("DODGE SIDEWAYS"):K==Grave?TEXT("LEAVE THE MARK"):
        K==Wing?TEXT("CROSS THE FAN"):K==Sun?TEXT("DODGE THE RAY"):TEXT("DASH BEHIND");
}
}
