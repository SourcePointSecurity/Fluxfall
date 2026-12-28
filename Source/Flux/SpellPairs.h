#pragma once
#include "Progress.h"
#include "Resonance.h"

class AField;

namespace SpellPairs
{
 enum class EBind { Invalid, Keep, Swap, Replace };

 // A preview never edits the profile or spends mana. The pair rule and both
 // costs come from the same sources as the next casts, including equipped gear.
 struct FChoice
 {
  int32 Left=INDEX_NONE,Right=INDEX_NONE;
  EBind Change=EBind::Invalid;
  const ArcPair::FRule* Rule=nullptr;
  float Cost=0.f;
 };

 inline FChoice Project(int32 Left,int32 Right,int32 School,int32 Slot,
                        float CostLeft,float CostRight,float CostNew)
 {
  const auto* Current=ArcPair::Rule(Left,Right);
  if((Slot!=0&&Slot!=1)||School<0||School>=UFluxSave::SchoolCount||!Current)return {};
  FChoice Out{Left,Right,EBind::Keep,Current,CostLeft+CostRight};
  if((Slot?Right:Left)==School)return Out;
  if((Slot?Left:Right)==School){
   Out.Change=EBind::Swap;
   Out.Left=Right;Out.Right=Left;
  }else{
   Out.Change=EBind::Replace;
   if(Slot)Out.Right=School;else Out.Left=School;
   Out.Cost=CostNew+(Slot?CostLeft:CostRight);
   Out.Rule=ArcPair::Rule(Out.Left,Out.Right);
  }
  return Out;
 }

 // Called after the normal cooldown and mana checks have passed.
 inline const TCHAR* CastHint(int32 K,bool TideActive,bool GateActive)
 {
  switch(K){
   case 0:return TEXT("Aim at a visible enemy");
   case 1:return TEXT("Wait for active fireballs to clear");
   case 2:return TEXT("Aim at open ground");
   case 3:return TEXT("Move into open space for the pack");
   case 4:return TideActive?TEXT("Undertide is already active"):TEXT("Stand on clear ground and face open space");
   case 5:return GateActive?TEXT("Moon Gate is already active"):TEXT("Wait for the blades to return");
   case 6:return TEXT("Find clear ground for a fresh hedge");
   case 7:return TEXT("Use your remaining light first");
   default:return TEXT("Spell unavailable");
  }
 }

#if !UE_BUILD_SHIPPING
 bool Before(const AField& F);
#endif
}
