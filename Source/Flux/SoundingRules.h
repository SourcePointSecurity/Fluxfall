#pragma once
namespace Sounding
{
 constexpr int FirstWave=3,MaxSites=3,IntCap=2147483647;
 constexpr double Radius=165.,Duration=.65;
 enum EKind:int {Primary,Secondary,Mastery,Alloy,KindCount};
 constexpr bool Valid(int K){return K>=0&&K<KindCount;}
 constexpr bool ValidMask(int M){return M>=0&&M<=7;}
 constexpr int Bits(int M){return ValidMask(M)?(M&1)+((M>>1)&1)+((M>>2)&1):0;}
 constexpr int Bit(int I){return I>=0&&I<3?1<<I:0;}
 constexpr int Cap(int Quality,int Level){
  return Quality>=0&&Quality<=11&&Level>=1?5+2*Quality+(Level<45?Level/15:3):0;
 }
 constexpr int Amount(int Kind,int Count,int Wave){
  if(Count<1||Count>3||!Valid(Kind)||Wave<FirstWave)return 0;
  // The first chapter has smaller mobs and an inexpensive initial Forge.
  constexpr int XP[]={125,250,450},Metal[]={16,32,54};
  const int Base=Kind==Mastery?XP[Count-1]:Metal[Count-1];
  constexpr int StarterXP[]={75,150,250},StarterAlloy[]={8,15,24};
  if(Kind<=Secondary)return Count;
  return Wave<10?(Kind==Mastery?StarterXP[Count-1]:StarterAlloy[Count-1]):Base;
 }
 struct FOffer
 {
  int Wave=0,Mask=0,Kind=KindCount,Gun=-1,Stat=-1,Before=0,Ceiling=0;
  int Face()const{return Amount(Kind,Bits(Mask),Wave);}
  int Gain()const{
   if(Before<0||Before>=Ceiling)return 0;
   if(Kind<=Secondary&&(Before==0||Stat<0||Stat>=8))return 0;
   return Face()<Ceiling-Before?Face():Ceiling-Before;
  }
  int After()const{return Before+Gain();}
  bool Same(const FOffer& B)const{
   return Wave==B.Wave&&Mask==B.Mask&&Kind==B.Kind&&Gun==B.Gun&&Stat==B.Stat&&Before==B.Before&&Ceiling==B.Ceiling;
  }
 };
 struct FHold
 {
  int Nearby=-1;
  double Elapsed=0;
  bool Sample(int Site,double Dt){
   if(!Bit(Site)){Nearby=-1;Elapsed=0;return false;}
   if(Site!=Nearby){Elapsed=0;Nearby=Site;}
   if(Dt>0&&Elapsed<Duration){
    Elapsed+=Dt>.05?.05:Dt;
    if(Elapsed+.000001>=Duration){Elapsed=Duration;return true;}
   }
   return false;
  }
 };
 struct FLog
 {
  int Sector=0,Mask=0,Paid=0;
  void Repair(int Wave){
   if(Sector!=Wave||Wave<FirstWave){*this=FLog{};return;}
   // If the in-progress transaction is malformed, do not turn it back into a reward.
   if(!ValidMask(Mask)||Paid<0||Paid>KindCount||(Paid&&!Mask)){Mask=0;Paid=KindCount+1;}
  }
  bool Record(int Wave,int Site){
   if(Wave<FirstWave||!Bit(Site))return false;
   Repair(Wave);
   if(Paid||(Mask&Bit(Site)))return false;
   Sector=Wave;Mask|=Bit(Site);return true;
  }
  bool Open(int Wave)const{return Wave>=FirstWave&&Wave==Sector&&Bits(Mask)>0&&!Paid;}
  bool Commit(int Wave,const FOffer& A,const FOffer& Checked){
   if(!Open(Wave)||A.Wave!=Wave||A.Mask!=Mask||!A.Same(Checked)||A.Gain()<=0||!Valid(A.Kind))return false;
   Paid=A.Kind+1;return true;
  }
 };
}
