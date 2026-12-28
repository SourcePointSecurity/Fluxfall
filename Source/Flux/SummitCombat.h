#pragma once
#include "CoreMinimal.h"
#include "SummitDuel.h"
#include "SummitVisual.h"

class AField;
struct FHostile;
namespace Wildhunt { struct FBodySample; }

namespace SummitCombat
{
struct FState
{
    SummitDuel::FClock Beat;
    FVector From{},Dest{},Aim{},Foot{},Center{},Direction{};
    float SignalAt=0;
    int32 Pulse=0,Contacts=0,Signals=0;
    bool Hit=false,Arena=false;
    bool Keeper=false,Foyer=false;
    bool Passage=false,Atlas=false;
    FVector Anchor{};
    bool Cantor=false,Regalia=false;
    bool Estuary=false,Grown=false;
    int32 Verses=0;
};
void Start(AField& F,FHostile& B);
void Advance(AField& F,FHostile& B,float Dt);
void Change(AField& F,FHostile& B);
void Death(AField& F,FHostile& B);
bool Cut(AField& F,FHostile& B,int32 Slot);
float Limit(const FHostile& B,float Amount);
Wildhunt::FBodySample Sample(const FHostile& B,int32 Slot);
FVector Aim(const FHostile& B);
const TCHAR* Hint(const FHostile& B);
void Telegraph(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line);
}
