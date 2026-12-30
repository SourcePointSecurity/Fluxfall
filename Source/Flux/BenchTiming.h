#pragma once
#include "BenchRules.h"

// Release conditions live in the shot's existing bit mask. A long flight,
// a quick swap and entering aim before impact cannot change those decisions.
namespace BenchTiming
{
 using namespace BenchRules;
 constexpr unsigned Flag(EEvent Event){return 1u<<int(Event);}
 constexpr unsigned Motion=Flag(RollShot)|Flag(Grounded)|Flag(AirTime)|Flag(Measured)|Flag(SideSight);
 constexpr int PowerLimit=18;
 struct FClock {
  float RollUntil=0,LandUntil=0,ShieldUntil=0,LastAge=0;
  bool WasAirborne=false;

  constexpr void Tick(float Age,bool Evading,bool Airborne){
   if(Age<LastAge)*this={};
   if(Evading)RollUntil=Age+1.2f;
   if(WasAirborne&&!Airborne)LandUntil=Age+1.4f;
   LastAge=Age;
   WasAirborne=Airborne;
  }
  constexpr unsigned Release(unsigned Mask,float Age,float Aim,bool Evading,bool Airborne)const{
   if(!(Mask&Motion))return Mask;
   if(Aim<.55f)Mask&=~Flag(Measured);
   if(Aim>.20f)Mask&=~Flag(SideSight);
   if(!Evading&&Age>=RollUntil)Mask&=~Flag(RollShot);
   if(!Airborne)Mask&=~Flag(AirTime);
   if(Airborne||Age>=LandUntil)Mask&=~Flag(Grounded);
   return Mask;
  }
  constexpr bool Reload(unsigned Mask,float Age,int MagazineSize,int Missing){
   if(!Has(Mask,Counterload)||MagazineSize<=0||Missing<=0||Missing>MagazineSize||
      Missing<MagazineSize-MagazineSize/2||Age<ShieldUntil)return false;
   ShieldUntil=Age+6.f;
   return true;
  }
 };
 // Contributions are additive with the other workbench passives. The new
 // timing perks share a separate ceiling, and repeating a perk earns it once.
 constexpr int Impact(unsigned Mask,int Ammo,int Mag,float Distance,bool Winding,bool Tracked){
  int Bonus=0;
  if(Has(Mask,FirstRound)&&Mag>0&&Ammo==Mag-1)Bonus+=9;
  if(Has(Mask,Measured)&&Distance>1200)Bonus+=9;
  if(Has(Mask,RollShot))Bonus+=11;
  if(Has(Mask,AirTime))Bonus+=9;
  if(Has(Mask,Grounded))Bonus+=10;
  if(Has(Mask,Overwatch)&&Winding)Bonus+=12;
  if(Has(Mask,Predator)&&Tracked)Bonus+=11;
  if(Has(Mask,SideSight)&&Distance<900)Bonus+=9;
  return Bonus>PowerLimit?PowerLimit:Bonus;
 }
 constexpr bool Discharge(unsigned Mask,bool Critical,bool Charged,float Wait){
  return Has(Mask,ArcBrake)&&Critical&&Charged&&Wait>0;
 }
}
