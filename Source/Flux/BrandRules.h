#pragma once

// No game-clock or random source here. One mark per successful trigger, even
// when it contains many pellets. Cooldown uses combat time and survives swaps.
namespace HuntBrand
{
 enum EKind:int { Bare, Kilnheart, Stormwake };
 constexpr bool Valid(int K){return K==Kilnheart||K==Stormwake;}
 constexpr bool Rank(int R){return R>0&&R<=3;}
 constexpr int Bonus(int R){return Rank(R)?16+6*R:0;}
 constexpr float Duration=2.1f;
 constexpr float Memory=3.2f;
 constexpr float Recovery=2.9f;
 constexpr float ArcRest=1.35f;
 constexpr int Slots=4;
 constexpr int Reach(int R){return Rank(R)?540+70*R:0;}
 constexpr int Refund(int R){return Rank(R)?5+3*R:0;}
 constexpr int Percent(int R){return Rank(R)?14+4*R:0;}
 constexpr int Grade(int Wave,int Breaks)
 {
  const int Base=Wave>=128?5:Wave>=48?4:Wave>=16?3:2;
  return Base+(Breaks>0?1:0);
 }
 struct FBooty
 {
  int Alloy,XP,Mastery,Sparks,Minimum;
 };
 constexpr bool Precision(int Breaks,int Grounds)
 {
  return Grounds>=2||(Grounds==1&&Breaks>0);
 }
 constexpr FBooty Reward(int W,int Breaks,bool Full,bool Storm=false,bool Relay=false,int Grounds=0)
 {
  const int Cuts=Breaks<0?0:Breaks>3?3:Breaks;
  const int Age=W<2?0:W>=100?25:W/4;
  // A Stormfront raises the guaranteed grade before affixes and requests
  // are resolved. This is one weapon, one receipt and one progression event.
  const bool Elite=Storm&&W>=10;
  const bool Dual=Elite&&Relay&&W>=17;
  const bool Chain=Dual&&Precision(Breaks,Grounds);
  return {42+Age+Cuts*14+(Full?36:0)+(Elite?60:0)+(Dual?80:0)+(Chain?40:0),
          38+8*Cuts+(Elite?48:0)+(Dual?20:0)+(Chain?8:0),
          95+55*Cuts+(Full?110:0)+(Elite?150:0)+(Dual?210:0)+(Chain?120:0),
          1+(Cuts>0?1:0)+(Full?1:0)+(Elite?2:0)+(Dual?2:0)+(Chain?1:0),
          Grade(W,Cuts)+(Elite?1:0)+(Chain?1:0)};
 }
 struct FMeter
 {
  int Kind=0,Tier=0,Charge=0;
  float Last=-10,Until=0,Lock=0;
  constexpr void Fit(int K,int R)
  {
   // A swap drops partial charge, never a live lockout.
   Kind=Valid(K)&&Rank(R)?K:0;Tier=Kind?R:0;
   Charge=0;Until=0;Last=-10;
  }
  constexpr void Step(float Age)
  {
   if(Age-Last>Memory)Charge=0;
  }
  constexpr bool Active(float Age)const{return Kind==Kilnheart&&Age<Until;}
  constexpr bool Hit(float Age,bool Same,bool Prior,bool Crit)
  {
   Step(Age);
   if(Kind==Bare||Age<Lock||Age<Last)return false;
   // Concentrate on one target for fire, move fire between targets for arcs.
   if(Kind==Kilnheart&&!Same)Charge=0;
   const bool Chain=Kind==Stormwake&&Prior&&!Same&&Charge>0;
   Charge+=(Chain||Crit)?2:1;
   Last=Age;
   if(Charge<Slots)return false;
   Charge=0;
   Lock=Age+(Kind==Kilnheart?Recovery:ArcRest);
   Until=Kind==Kilnheart?Age+Duration:0;
   return true;
  }
 };
}
