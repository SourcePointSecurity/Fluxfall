#pragma once
// Shared by the live combat director, the operator progression tests and the
// offline pacing model. No new persistent state is required for an old save.
namespace FluxWaymark
{
constexpr int Cost(int Level)
{
 const int L=Level<1?1:Level;
 const int Early=L<11?L-1:10;
 const int Mid=L<11?0:L<59?(L-11)/4:12;
 const int Late=L<59?0:L<459?(L-59)/50:8;
 return 280+40*Early+20*(Mid+Late);
}
constexpr int Rank(int Level){return Level<5?0:Level>=1200?49:1+Level/25;}
constexpr int Next(int Level){return Level<5?5:Level>=1200?0:25*Rank(Level);}
constexpr int Target(int Level){return 24-(Rank(Level)>0?(Rank(Level)-1)/4:0);}
struct FBenefit
{
 int ShieldPercent=0,Mana=0,AmmoPercent=0;
 float Recovery=0;
 bool Dash=false;
};
constexpr FBenefit Bonus(int Level,int Spec,bool Mend)
{
 const int R=Rank(Level);
 if(!R)return {};
 const int Depth=R-1;
 if(Mend)return {10+Depth/4+(Spec==1?7:0),Spec==2?15:0,Spec==0?35:0,0.f,true};
 return {Spec==1?8:0,16+Depth/2,Spec==0?60:0,1.f+float(Depth)/24.f+(Spec==2?1.f:0.f),false};
}
struct FCharge
{
 int Progress=0;
 bool Full(int Level)const{return Rank(Level)>0&&Progress>=Target(Level);}
 bool Gain(int Old,int Level,bool Boss)
 {
  if(!Rank(Level)||Full(Old))return false;
  // A one-time introduction at level five, not on every respawn.
  const int New=Progress+(Boss?6:1);
  Progress=!Rank(Old)||New>=Target(Level)?Target(Level):New;
  return Full(Level);
 }
 bool Spend(int Level)
 {
  if(!Full(Level))return false;
  Progress=0;
  return true;
 }
};
static_assert(Cost(1)==280&&Cost(11)==680&&Cost(59)==920&&Cost(1200)==1080);
static_assert(Rank(4)==0&&Rank(5)==1&&Rank(1200)==49&&Next(1199)==1200);
}
