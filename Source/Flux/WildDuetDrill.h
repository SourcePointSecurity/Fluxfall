#pragma once
#include "WildDuetRules.h"
#include "PetTraits.h"

// Shared by the disposable field trial and the engine-free automation run.
// Build a plausible opening, then fail it by changing just one instruction.
namespace WildDuet::Drill
{
 struct FSample
 {
  FHit Good,Poor;
  double Left=2.5,Miss=2.5;
 };
 constexpr FSample Example(int Role){
  FSample S;
  auto& H=S.Good;
  H.Distance=900;
  if(!C::Extended(Role)){
   S.Left=1.;S.Miss=4.;
   S.Poor.HealthBefore=.61f;S.Poor.Distance=900;
   H.Magazine=H.HP=H.Mana=.38f;H.Distance=Role==C::Fighter?240.f:1600.f;
   H.Shield=H.Burning=H.Cold=H.Charged=H.Bound=H.Kill=true;
   H.Still=H.Crit=H.Inside=H.Melee=H.OnBeat=H.Partner=H.Duel=H.Pack=true;
   return S;
  }
  using K=Encore::K;
  using Q=Encore::Q;
  const auto& Line=Encore::Read(Role);
  const auto First=FluxAspects::Rule(Role).First;
  FluxAspects::FSequence Act;
  Act.Start(Role);
  if(Encore::Setup(Role))Act.Offer(First);
  H.Prepared=Encore::Prepared(Role,Act);
  if(First==Encore::W::Assist)S.Left=1.;
  H.Melee=Line.Contact==K::Blade;
  H.Crit=Line.Contact==K::Crit;
  if(H.Melee)H.Distance=175;
  S.Poor=H;
  switch(Line.Test){
   case Q::Any:S.Poor.Melee=!H.Melee;S.Poor.Crit=false;break;
   case Q::Half:H.Magazine=.5f;S.Poor.Magazine=.51f;break;
   case Q::Soak:H.Soaked=true;break;
   case Q::Burn:H.Burning=true;S.Left=3.18;break;
   case Q::Chill:H.Cold=true;S.Left=2.9;break;
   case Q::Charge:H.Charged=true;S.Left=2.9;break;
   case Q::Shield:H.Shield=true;break;
   case Q::Early:S.Left=2.01;break;
   case Q::Late:S.Left=2.;break;
   case Q::Beat:H.OnBeat=true;break;
   case Q::Aim:H.Aiming=true;break;
   case Q::Far:H.Distance=1000;S.Poor.Distance=999;break;
   // The outer limit is valid for firearms, while a blade must also connect.
   case Q::Near:H.Distance=H.Melee?175.f:600.f;S.Poor.Distance=601;break;
   case Q::Middle:H.Distance=635;S.Poor.Distance=599;break;
   case Q::Moving:H.Moving=true;break;
   case Q::Still:H.Still=true;break;
   case Q::Wounded:H.HealthBefore=.50f;S.Poor.HealthBefore=.51f;break;
   case Q::Finish:H.HealthBefore=.40f;S.Poor.HealthBefore=.41f;break;
   case Q::Bound:H.Bound=true;break;
   case Q::Patch:H.Inside=true;break;
   case Q::Duel:H.Duel=true;break;
   case Q::Partner:H.Partner=true;break;
   case Q::Pack:H.Pack=true;break;
  }
  S.Miss=Line.Test==Q::Early?2.:Line.Test==Q::Late?2.01:S.Left;
  return S;
 }
 inline bool Check(FClock Room){
  const auto& Plan=Room.Plan;
  if(!Room.Primed()||!Plan.Valid())return false;
  const int Role=Plan.Role,Col=Plan.Col;
  const auto S=Example(Role);
  bool Strong=false;
  if(Col==Signature){
   if(S.Good.Distance>100.f*P::Call(Plan.Pet).Range)return false;
   if(Bonus(Role,Col,0,S.Miss,S.Poor))return false;
   Strong=Bonus(Role,Col,0,S.Left,S.Good);
   if(C::Extended(Role)){
    if(Plan.Hue!=FluxAspects::Rule(Role).Tone)return false;
    if(S.Good.Melee&&(S.Good.Crit||S.Good.Distance>220))return false;
    if(Encore::Setup(Role)){
     auto Early=S.Good;Early.Prepared=false;
     if(Bonus(Role,Col,0,S.Left,Early))return false;
    }
    const auto Kind=Encore::Read(Role).Contact;
    auto Wrong=S.Good;Wrong.Melee=!Wrong.Melee;
    if(Bonus(Role,Col,0,S.Left,Wrong)!=(Kind==Encore::K::Either))return false;
    if(Kind==Encore::K::Crit){
     Wrong=S.Good;Wrong.Crit=false;
     if(Bonus(Role,Col,0,S.Left,Wrong))return false;
    }
   }
  }else{
   const int Two=P::Upgrade(P::Upgrade(0,12,Col*5),12,Col*5);
   const int Three=P::Upgrade(Two,12,Col*5+1);
   if(Bonus(Role,Col,Two,1.,S.Good)||Bonus(Role,(Col+1)%3,Three,1.,S.Good))return false;
   Strong=Bonus(Role,Col,Three,1.,S.Poor);
  }
  if(!Strong)return false;
  // Test the ordinary payoff alongside the upgraded version. A paid
  // pulse cannot grant again, even when several targets share the beat.
  for(int Upgrade=0;Upgrade<2;++Upgrade){
   auto Clock=Room;
   Clock.Step(Window-S.Left);
   if(!Clock.Fire(true,Upgrade!=0)||Clock.Collect(true).Any())return false;
   Clock.Step(Plan.Move().Life);
   int Paid=0;
   for(int B=Clock.Take();B>=0;B=Clock.Take()){
    if(Plan.Reaches(B,900,900,0,0)&&!Clock.Hits&&!Clock.Confirm(1.f))return false;
    if(Clock.Collect(false).Any())return false;
    const auto Grant=Clock.Collect(true);
    if(!Grant.Any())continue;
    if(Plan.Pet==P::Nori&&B<1)return false;
    const auto Goal=Upgrade&&Col==Signature&&C::Extended(Role)?
     Encore::Share(Role).Pay:FluxTalents::FPrize{};
    if(Grant.Extra.Gain!=Goal.Gain||Grant.Extra.Value!=Goal.Value||++Paid!=1)return false;
   }
   if(Paid!=1||Clock.Collect(true).Any())return false;
  }
  return true;
 }
}
