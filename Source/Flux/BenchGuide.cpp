#include "BenchGuide.h"
#include "Progress.h"

namespace BenchGuide
{
 struct FStyle {
  const TCHAR *Name,*Goal,*Tip;
  int Value[BenchRules::Axes];
  BenchRules::EEvent Primary,Secondary,Tertiary;
 };
 // Power, cycle, reload, precision, draw, stability, magazine and movement.
 // Values compare a percentage point in different axes, not raw item grade.
 using namespace BenchRules;
 static constexpr FStyle Styles[]={
  {TEXT("Patrol"),TEXT("Steady aim"),TEXT("Balance recoil and handling for fast follow-ups."),
    {15,10,8,7,6,6,3,7},Quiet,Tempo,Head},
  {TEXT("Lookout"),TEXT("Long range"),TEXT("Take distant shots from a steady firing position."),
    {13,4,4,13,1,5,1,4},Far,Head,SteadyHands},
  {TEXT("Siege"),TEXT("Crowd control"),TEXT("Spend less time reloading under pressure."),
    {10,11,13,3,2,4,7,3},Tempo,Frost,Spark},
  {TEXT("Pack tactics"),TEXT("Companion"),TEXT("Prioritize pet recovery, then freeze the pack."),
    {10,9,7,7,4,5,3,12},Summon,Frost,Guard},
  {TEXT("Knife work"),TEXT("Close range"),TEXT("Stay mobile and follow a strike with gunfire."),
    {12,9,4,1,6,2,2,22},Cut,Close,Finish},
  {TEXT("Conduit"),TEXT("Spell combos"),TEXT("Pair spell recovery with elemental impacts."),
    {9,9,7,6,5,3,2,7},Surge,Steal,Shatter},
  {TEXT("Warden hunt"),TEXT("Boss damage"),TEXT("Favor weak points and finishing power."),
    {20,12,7,6,1,3,2,4},Duel,Finish,Head},
  {TEXT("Lifeline"),TEXT("Survival"),TEXT("Seek protection and healing while on the move."),
    {7,7,8,6,3,5,3,14},Mercy,Guard,Frost}
 };
 static_assert(UE_ARRAY_COUNT(Styles)==Roles);
 const TCHAR* Role(int Index){return Styles[FMath::Clamp(Index,0,int(Roles)-1)].Name;}
 const TCHAR* Focus(int Index){return Styles[FMath::Clamp(Index,0,int(Roles)-1)].Goal;}
 const TCHAR* Advice(int Index){return Styles[FMath::Clamp(Index,0,int(Roles)-1)].Tip;}

 // One option per socket. Keep a candidate for each exact point cost and
 // use that candidate's actual capped bonuses. Repeated perks never stack.
 int64 Suggest(const UFluxSave& P,int Gun,int RoleId,int64 Draft)
 {
  const auto& B=P.Bench;
  if(RoleId<0||RoleId>=Roles||!Shape(Draft)||!B.CanFit(P,Gun,0))return 0;
  const auto& GunData=P.Gun(Gun);
  const int Budget=B.Capacity(P,Gun);
  const float MagBase=P.MagazineBase(Gun);
  const int FactoryMag=FMath::CeilToInt(MagBase-.0001f);
  FStyle Style=Styles[RoleId];
  if(GunData.Pellets>1){Style.Value[Group]+=3;Style.Value[Cycle]+=2;}
  if(GunData.Spread<.4f){Style.Value[Group]/=2;Style.Value[Power]+=3;}
  if(GunData.Interval<.11f)Style.Value[Steady]+=3;
  if(GunData.Mag*GunData.Interval<2*GunData.Reload){Style.Value[Load]+=4;Style.Value[Size]+=2;}
  if(GunData.Mag<=3){Style.Value[Load]+=4;Style.Value[Size]=5;}
  struct FChoice {int64 Code=0;FStats Stats;int Score=-1;};
  FChoice Picks[Cap+1];
  const int Token=Read(Draft,Charm);
  Picks[0].Code=Set(Set(Set(0,Charm,B.Tier(Charm,Token)?Token:0),Reticle,Read(Draft,Reticle)),Tint,Read(Draft,Tint));
  Picks[0].Score=0;
  for(int S=0;S<Functional;++S){
   // Descending costs keep each update independent of the current socket.
   for(int SpendNow=Budget;SpendNow>0;--SpendNow){
    for(int I=1;I<=Items;++I){
     const auto& Part=Guide[S][I-1];
     const int Tier=B.Tier(S,I),Left=SpendNow-Part.Cost;
     if(!Tier||Left<0||Picks[Left].Score<0)continue;
     const auto& Previous=Picks[Left];
     FChoice Trial=Previous;
     Trial.Code=Set(Previous.Code,S,I);Trial.Stats.Add(Part,Tier);
     auto Relative=[&](BenchRules::EAxis Axis,const FStats& Stats){
      constexpr int Low[]={-36,-35,-39,-32,-45,-34,-45,-20};
      constexpr int High[]={55,52,76,130,80,105,120,19};
      const int N=FMath::Clamp(Stats.Points[Axis],Low[Axis],High[Axis]);
      if(Axis==Size)return FMath::Min(120,100*(FMath::Max(1,FMath::CeilToInt(MagBase*Stats.CapacityScale()-.0001f))-FactoryMag)/FactoryMag);
      return N;
     };
     auto Merit=[&](BenchRules::EAxis Axis){
      return (Relative(Axis,Trial.Stats)-Relative(Axis,Previous.Stats))*Style.Value[Axis];
     };
     Trial.Score+=Merit(Part.Gain)+Merit(Part.Lose);
     if(Part.Effect!=Plain&&!Has(Previous.Stats.Effects,Part.Effect)){
      Trial.Score+=Part.Effect==Style.Primary?560:Part.Effect==Style.Secondary?400:Part.Effect==Style.Tertiary?290:34;
      if(RoleId==Conduit&&(Part.Effect==Scorch||Part.Effect==Frost||Part.Effect==Spark))Trial.Score+=180;
     }
     if(S==Optic){
      if(RoleId==Lookout)Trial.Score+=I>=7?280:I>=4?165:80;
      else if(RoleId==Patrol||RoleId==Knife)Trial.Score+=I==2||I==3?100:0;
     }
     if(Trial.Score>Picks[SpendNow].Score)Picks[SpendNow]=Trial;
    }
   }
  }
  int Best=0;
  for(int I=1;I<=Budget;++I)if(Picks[I].Score>Picks[Best].Score)Best=I;
  const int64 Result=Picks[Best].Code;
  return B.CanFit(P,Gun,Result)?Result:Picks[0].Code;
 }
}

