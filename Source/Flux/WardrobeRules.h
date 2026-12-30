#pragma once
// Stable per-operator cosmetic choices. Index zero always preserves the artist's
// original coating. Old and uninitialized profiles therefore look unchanged.
#include "CrewRules.h"

namespace FluxWardrobe
{
 enum ELook : int { Standard, Cerulean, Gilt, Mangrove, Arcadia, Kintsugi, Ember, Count };
 // Authored sRGB swatches, local repeat in centimetres and relief multiplier.
 // Art/WardrobeTiles.py reads this table to preview the shipped palette.
 struct FPalette {
  const char *Name,*Motif;
  unsigned Base,Print,Foil,Binding;
  float Repeat,Relief;
 };
 constexpr FPalette Livery[]={
  {"Original","Operator issue",0x69849a,0x243541,0xead6ad,0x121a23,24.f,1.f},
  {"Cerulean","Tidal scales",0x114568,0x18b9ba,0xd0f5ff,0x112639,21.f,1.15f},
  {"Gilt Meridian","Celestial brass",0x14192e,0x4c5479,0xffc969,0x322641,26.f,1.f},
  {"Mangrove","Contour camo",0x15332f,0x91ab5d,0xe7db9d,0x112a25,24.f,.86f},
  {"Arcadia","Star brocade",0x482451,0xd83b70,0xffdcac,0x261938,22.f,1.1f},
  {"Kintsugi","Gilded porcelain",0xc7d7dc,0x40556c,0xffb853,0x263448,25.f,1.14f},
  {"Ember Rail","Track carbon",0x302c34,0xed4920,0xffcd65,0x321d20,29.f,1.03f}
 };
 static_assert(sizeof(Livery)/sizeof(*Livery)==Count);
 constexpr bool Valid(int Id){return Id>=0&&Id<Count;}
 constexpr int Safe(int Id){return Valid(Id)?Id:int(Standard);}
 constexpr int Cycle(int Id,int Direction){
  return (Safe(Id)+(Direction<0?Count-1:Direction>0?1:0))%Count;
 }
 template<class Slots> inline int Read(const Slots& Ids,int Hero){
  return Crew::Valid(Hero)&&Ids.IsValidIndex(Hero)?Safe(Ids[Hero]):int(Standard);
 }
 template<class Slots> inline void Repair(Slots& Ids){
  Ids.SetNumZeroed(Crew::Count);
  for(auto& Id:Ids)if(!Valid(Id))Id=0;
 }
 template<class Slots> inline bool Equip(Slots& Ids,int Hero,int Id){
  if(!Crew::Valid(Hero)||!Valid(Id)||Read(Ids,Hero)==Id)return false;
  Repair(Ids);
  Ids[Hero]=static_cast<unsigned char>(Id);
  return true;
 }
}

