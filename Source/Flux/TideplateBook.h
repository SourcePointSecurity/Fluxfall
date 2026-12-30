#pragma once

#include "MantleBook.h"

// Existing coats retain their order and page, including the four Heroic
// rewards restricted to Expedition. Every mode has a separate Isles page.
// Use the same normalized victory ledger as the operator's Victory Mantles.
namespace Tideplate
{
constexpr int First=20,Count=4,Limit=First+Count;
struct FPattern
{
    int Wins,Guardians;
    unsigned Wire;
};
constexpr FPattern Patterns[]={
    {1,1,0xefdda7u},{5,2,0xffce7au},{10,4,0xd2aeffu},{16,7,0xfff1ceu}
};
static_assert(sizeof(Patterns)/sizeof(*Patterns)==Count);
constexpr bool Printed(int Id){return Id>=First&&Id<Limit;}
constexpr int Offset(int Id){return Printed(Id)?Id-First:0;}
constexpr FPattern Spec(int Id){return Patterns[Offset(Id)];}
constexpr bool Earned(VictoryMantles::FHistory History,int Id)
{
    if(!Printed(Id))return false;
    const FPattern P=Spec(Id);
    return History.Loan||History.Wardens>=P.Wins||(History.Guardians&P.Guardians)==P.Guardians;
}
constexpr int Switch(int Pick,int Fitted)
{
    if(Printed(Pick))return Fitted>=0&&Fitted<First?Fitted:0;
    return Printed(Fitted)?Fitted:First;
}
constexpr int Browse(int Pick,int Step)
{
    return First+(Offset(Pick)+Count+int(Step>0)-int(Step<0))%Count;
}
constexpr int OwnedStep(VictoryMantles::FHistory History,int Pick,int Step)
{
    if(!Printed(Pick)||!Step)return Pick;
    int Pending=Pick;
    for(int I=0;I<Count;++I){
        Pending=Browse(Pending,Step);
        if(Earned(History,Pending))return Pending;
    }
    return Pick;
}
constexpr int Light(bool Motion,int Flash)
{
    // Disable the glint entirely at the two lowest flash settings.
    return !Motion||Flash<=25?0:Flash>=100?100:Flash;
}
}
