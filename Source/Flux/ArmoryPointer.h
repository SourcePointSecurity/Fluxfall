#pragma once
#include "TitleActions.h"

// Menu actions use the same design coordinates as DrawArmory. A row
// selects a weapon for comparison. Only Equip commits the selection.
namespace FluxShelf
{
 enum class EKey
 {
  None,Workshop,Heroes,Skills,Title,Grid,Recent,
  Previous,Next,Request,Pin,Relics,Spec,Forge,Skins,
  PageBack,PageNext,Sort,Equip,Resume,Edges,Bench
 };
 using FluxTitle::FRect;
 constexpr FRect Area(EKey A)
 {
  switch(A){
   case EKey::Bench:return {375,41,153,35};
   case EKey::Edges:return {251,41,119,35};
   case EKey::Workshop:return {534,41,178,38};
   case EKey::Heroes:return {720,41,146,38};
   case EKey::Skills:return {878,41,141,38};
   case EKey::Title:return {1021,41,211,38};
   case EKey::Grid:return {245,76,93,24};
   case EKey::Recent:return {338,76,126,24};
   case EKey::Previous:return {55,107,36,38};
   case EKey::Next:return {246,107,36,38};
   case EKey::Request:return {56,145,175,32};
   case EKey::Pin:return {232,145,163,32};
   case EKey::Relics:return {901,475,322,98};
   case EKey::Spec:return {46,590,382,42};
   case EKey::Forge:return {436,590,287,42};
   case EKey::Skins:return {1066,590,175,42};
   case EKey::PageBack:return {44,645,185,36};
   case EKey::PageNext:return {231,645,206,36};
   case EKey::Sort:return {633,645,171,36};
   case EKey::Equip:return {813,645,204,36};
   case EKey::Resume:return {1023,645,209,36};
   default:return {0,0,0,0};
  }
 }
 constexpr FRect Row(int Slot){return {56,183.f+43.f*Slot,334,39};}
 inline bool Over(const FluxTitle::FPointer& P,EKey K){return Area(K).Has(P.X,P.Y);}
 inline bool Hit(const FluxTitle::FPointer& P,EKey K){return P.Pressed&&Over(P,K);}
 bool Active(const AField& F);
 int32 Select(const AField& F);
}
