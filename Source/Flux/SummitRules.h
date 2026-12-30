#pragma once
#include "ArsenalBook.h"
#include "StrongholdRules.h"

// All durable state lives on the Expedition profile. An open ticket points
// at exactly one unsigned junction, never a second copy of an inventory.
namespace SummitRules
{
 constexpr int Zones=3,Grades=6,Limit=2147483647;
 constexpr bool Valid(int Z){return Z>=0&&Z<Zones;}
 constexpr int Chapters(int Wave){return Wave>0?(Wave-1)/Driftbound::Length:0;}
 constexpr bool Unlocked(int Wave,int Z){return Valid(Z)&&Chapters(Wave)>Z;}
 constexpr int Need(int T){return T==2?3:T==1?1:0;}
 constexpr int Rank(int Wins){return Wins>=3?2:Wins>0?1:0;}
 constexpr int CrestDelay(int Wins){return Wins>=6?8:Wins>=3?10:12;}
 constexpr int Extra(int Z,int T){return 10+Z*10+T*30;}
 constexpr int Adds(int Z,int T){return 3+Z+T;}
 constexpr int Earn(int T,int Marks){return 1+T+int(Marks==3);}
 constexpr int Due(int Stars,int T){return (Grades-Stars+T)/(1+T);}
 constexpr int Grade(int Z,int T,int Stars,int Marks){
  if(Stars+Earn(T,Marks)>=Grades)return 9;
  const int Floor=4+Z+T+Stars/3;
  return Floor>8?8:Floor;
 }
 constexpr int Family(int Model){
  if(Arsenal::Handles(Model))return Arsenal::Summit(Model);
  switch(Model){
   case 1: case 5: case 7: case 9: case 13: case 20: case 25: case 26:
   case 28: case 30: case 37: case 39: case 43: case 47: case 50: case 54: case 55: case 58: case 59: case 62: case 63: case 66: return 0; // precision, shard
   case 2: case 3: case 8: case 10: case 14: case 16: case 19: case 21:
   case 23: case 27: case 31: case 32: case 34: case 36: case 40: case 44:
   case 45: case 46: case 48: case 51: case 56: case 60: case 64: case 65: return 1; // scatter, heavy
   case 0: case 4: case 6: case 11: case 12: case 15: case 17: case 18:
   case 22: case 24: case 29: case 33: case 35: case 38: case 41: case 42: case 49: case 52: case 53: case 57: case 61:
    return 2; // automatic, burst, arc
   default:return -1;
  }
 }
 template<class S> bool Junction(const S& P){
  return P.JourneyId==1&&P.Wave>0&&!Driftbound::Signed(P)&&Driftbound::Step(P.Wave)==0;
 }
 template<class S> bool Available(const S& P,int Z,int Gun){
  return Valid(Z)&&Gun>=0&&Gun<P.GunCount()&&Family(P.Gun(Gun).Model)==Z&&
   P.CanFind(Gun);
 }
 template<class S> int Wins(const S& P,int Z){
  return Valid(Z)&&P.PeakWins.IsValidIndex(Z)&&P.PeakWins[Z]>0?P.PeakWins[Z]:0;
 }
 template<class S> int Stars(const S& P,int Z){
  return Valid(Z)&&P.PeakStars.IsValidIndex(Z)&&P.PeakStars[Z]>0&&P.PeakStars[Z]<Grades?P.PeakStars[Z]:0;
 }
 template<class S> bool CanEnter(const S& P,int Z,int T,int Gun){
  return Junction(P)&&Unlocked(P.Wave,Z)&&T>=0&&T<=Rank(Wins(P,Z))&&Available(P,Z,Gun);
 }
 template<class S> bool Active(const S& P){
  return P.PeakAt==P.Wave&&CanEnter(P,P.PeakZone,P.PeakRisk,P.PeakGun);
 }
 template<class S> void Close(S& P){
  P.PeakAt=P.PeakRisk=0;P.PeakGun=P.PeakZone=-1;
 }
 template<class S> bool Open(S& P,int Z,int T,int Gun){
  if(P.PeakAt||!CanEnter(P,Z,T,Gun))return false;
  P.PeakAt=P.Wave;P.PeakZone=Z;P.PeakRisk=T;P.PeakGun=Gun;
  return true;
 }
 template<class S> void Repair(S& P){
  if(P.JourneyId!=1)return;
  P.PeakWins.SetNumZeroed(Zones);P.PeakStars.SetNumZeroed(Zones);
  for(int Z=0;Z<Zones;++Z){
   P.PeakWins[Z]=Unlocked(P.Wave,Z)?Wins(P,Z):0;
   P.PeakStars[Z]=P.PeakWins[Z]?Stars(P,Z):0;
  }
  if(P.PeakCrest<1||P.PeakCrest>Zones||!Wins(P,P.PeakCrest-1))P.PeakCrest=0;
  if(!Active(P))Close(P);
 }
 template<class S> bool Wear(S& P,int Z){
  if(!Junction(P)||P.PeakAt||!Wins(P,Z))return false;
  P.PeakCrest=P.PeakCrest==Z+1?0:Z+1;return true;
 }

 struct FOrder
 {
  int At=0,Zone=-1,Threat=0,Weapon=-1,Prior=0,Stars=0;
  template<class S> bool Match(const S& P)const{
   return At>0&&P.PeakAt==At&&P.PeakZone==Zone&&P.PeakRisk==Threat&&P.PeakGun==Weapon&&
    Active(P)&&Wins(P,Zone)==Prior&&SummitRules::Stars(P,Zone)==Stars;
  }
 };
 template<class S> FOrder Read(const S& P){
  if(!Active(P))return {};
  return {P.Wave,P.PeakZone,P.PeakRisk,P.PeakGun,Wins(P,P.PeakZone),Stars(P,P.PeakZone)};
 }
 struct FPrize
 {
  int Floor=0,Grade=0,OperatorXP=0,WeaponXP=0,Metal=0,Stars=0;
  bool Duplicate=false;
 };
 template<class S> FPrize Offer(const S& P,int Z,int T,int Id,int Marks){
  if(!Available(P,Z,Id)||T<0||T>2||Marks<0||Marks>3)return {};
  const int Bank=Stars(P,Z),Floor=Grade(Z,T,Bank,Marks);
  const bool Owned=P.Owned.Contains(Id);
  const int MK=P.GunLevel(Id);
  const int Value=P.GunXP.IsValidIndex(Id)?P.GunXP[Id]:0;
  const int Target=(20*MK+60)*(1+T);
  const int Training=Target<180?180:Target;
  const int Money=65+35*T+15*Marks+(Owned?55:0);
  return {Floor,Owned&&P.Rarity(Id)>Floor?P.Rarity(Id):Floor,
   P.Level>=100000000?0:80+20*T+15*Marks,
   Limit-Value<Training?Limit-Value:Training,
   Limit-P.Alloy<Money?Limit-P.Alloy:Money,
   (Bank+Earn(T,Marks))%Grades,Owned};
 }
 // Unbanked time belongs to one seal on this life only. Capture is automatic
 // on foot. No menu or teleport can complete somebody else's partial channel.
 struct FSeals
 {
  int Mask=0,Site=-1;
  float Time=0;
  bool Lit(int I)const{return Valid(I)&&(Mask&(1<<I))!=0;}
  int Count()const{return Driftbound::Count(Mask);}
  float Fill()const{return Time/.8f;}
  bool Step(int Nearby,float Dt){
   if(!Valid(Nearby)||Lit(Nearby)){Time=0;Site=-1;return false;}
   if(Site!=Nearby){Time=0;Site=Nearby;}
   if(Dt>0)Time+=Dt<.1f?Dt:.1f;
   if(Time+.00001f<.8f)return false;
   Mask|=1<<Site;Site=-1;Time=0;return true;
  }
 };
}
