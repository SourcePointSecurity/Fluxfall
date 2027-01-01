#pragma once
#include "VocationAspects.h"

namespace WildDuet
{
 struct FHit
 {
  float Magazine=1,HP=1,Mana=1,HealthBefore=1,Distance=0;
  bool Shield=false,Burning=false,Cold=false,Charged=false,Bound=false,Kill=false;
  bool Still=false,Crit=false,Inside=false,Melee=false,OnBeat=false;
  bool Partner=false,Duel=false,Pack=false;
  bool Moving=false,Aiming=false,Soaked=false,Prepared=false;
 };
}

// A direct hit spends the opening. Never require a second gun or blade hit
// before it. A preparatory action must belong to this exact signature cast.
namespace WildDuet::Encore
{
 namespace C=FluxClasses;
 using W=FluxTalents::EWhen;
 using G=FluxTalents::EGain;
 enum class EContact : unsigned char {Either,Gun,Crit,Blade};
 enum class ETest : unsigned char {
  Any,Half,Soak,Burn,Charge,Chill,Shield,Early,Late,Beat,Aim,Far,Near,Middle,
  Moving,Still,Wounded,Finish,Bound,Patch,Duel,Partner,Pack
 };
 struct FLine
 {
  int Role;
  EContact Contact;
  ETest Test;
  const char* Hint;
 };
 using K=EContact;
 using Q=ETest;
 inline constexpr FLine Lines[]={
  {C::Corsair,      K::Gun,   Q::Half,   "Shoot at half ammo or less"},
  {C::Hydromancer,  K::Gun,   Q::Soak,   "Spell > shoot a soaked foe"},
  {C::Volcanist,    K::Either,Q::Burn,   "Evade > hit a burning foe"},
  {C::Galvanist,    K::Crit,  Q::Charge, "Spell > crit a charged foe"},
  {C::Saltwright,   K::Either,Q::Shield, "Take hit > hit with shield"},
  {C::Firebrand,    K::Blade, Q::Burn,   "Melee a burning foe"},
  {C::Thunderer,    K::Blade, Q::Charge, "Evade > melee a charged foe"},
  {C::Rainsinger,   K::Either,Q::Beat,   "Heal > hit on the beat"},
  {C::Furnacer,     K::Gun,   Q::Aim,    "Reload > aim and shoot"},
  {C::Arclighter,   K::Gun,   Q::Charge, "Shoot a charged foe"},
  {C::Harpooner,    K::Crit,  Q::Far,    "Gun crit at 10 m or more"},
  {C::Kilnkeeper,   K::Gun,   Q::Shield, "Shoot while shielded"},
  {C::Skybreaker,   K::Gun,   Q::Moving, "Shoot while moving"},
  {C::Mistwalker,   K::Gun,   Q::Soak,   "Evade > shoot a soaked foe"},
  {C::Glassblower,  K::Blade, Q::Any,    "Spell > melee"},
  {C::Aurorist,     K::Gun,   Q::Charge, "Spell > shoot a charged foe"},
  {C::Undertaker,   K::Either,Q::Finish, "Kill or hit a foe at 40% HP or less"},
  {C::Coalrunner,   K::Gun,   Q::Near,   "Shoot within 6 m"},
  {C::Conduit,      K::Blade, Q::Bound,  "Melee a bound foe"},
  {C::Tidekeeper,   K::Either,Q::Late,   "Spell > hit in last 2s"},
  {C::Ashspeaker,   K::Either,Q::Wounded,"Spell > hit foe at 50% HP or less"},
  {C::Railweaver,   K::Crit,  Q::Charge, "Gun crit on a charged foe"},
  {C::Rimeguard,    K::Either,Q::Chill,  "Evade > hit a chilled foe"},
  {C::Greensinger,  K::Blade, Q::Patch,  "Melee from your grove"},
  {C::Astronomer,   K::Either,Q::Still,  "Spell > stand still and hit"},
  {C::Sharpshooter, K::Crit,  Q::Aim,    "Aim for a gun crit"},
  {C::Gunsmith,     K::Gun,   Q::Still,  "Stand still and shoot"},
  {C::Musketeer,    K::Crit,  Q::Any,    "Reload > gun crit"},
  {C::Outrider,     K::Crit,  Q::Any,    "Evade > gun crit"},
  {C::Bombardier,   K::Gun,   Q::Near,   "Reload > shoot within 6 m"},
  {C::Scattergunner,K::Blade, Q::Half,   "Melee at half ammo or less"},
  {C::Railgunner,   K::Gun,   Q::Far,    "Shoot at 10 m or more"},
  {C::Bowyer,       K::Gun,   Q::Wounded,"Shoot a foe at 50% HP or less"},
  {C::Saboteur,     K::Gun,   Q::Half,   "Evade > shoot at half ammo or less"},
  {C::Dragoon,      K::Blade, Q::Early,  "Evade > melee in first 2s"},
  {C::Swordmaster,  K::Blade, Q::Duel,   "Melee your challenged foe"},
  {C::Reaver,       K::Blade, Q::Wounded,"Melee a foe at 50% HP or less"},
  {C::Shieldbearer, K::Blade, Q::Any,    "Take hit > melee"},
  {C::Pitfighter,   K::Blade, Q::Shield, "Melee while shielded"},
  {C::Executioner,  K::Crit,  Q::Near,   "Gun crit within 6 m"},
  {C::Whipmaster,   K::Blade, Q::Late,   "Melee in last 2s"},
  {C::Pikewarden,   K::Gun,   Q::Middle, "Shoot from 6 to 10 m"},
  {C::Hammerhand,   K::Blade, Q::Soak,   "Melee a soaked foe"},
  {C::Bladesinger,  K::Gun,   Q::Beat,   "Shoot on the beat"},
  {C::Nightblade,   K::Crit,  Q::Early,  "Gun crit in first 2s"},
  {C::Tactician,    K::Gun,   Q::Still,  "Reload > stand still and shoot"},
  {C::Valkyrie,     K::Gun,   Q::Far,    "Evade > shoot at 10 m or more"},
  {C::Harrier,      K::Gun,   Q::Moving, "Evade > shoot while moving"},
  {C::Warden,       K::Gun,   Q::Duel,   "Take hit > shoot challenged foe"},
  {C::Falconer,     K::Gun,   Q::Partner,"Assist > shoot same foe in 3s"},
  {C::Kennelmaster, K::Blade, Q::Partner,"Melee pet's target within 3s"},
  {C::Reefcaller,   K::Either,Q::Partner,"Spell > hit pet's target within 3s"},
  {C::Nestwarden,   K::Either,Q::Shield, "Assist > hit while shielded"},
  {C::Swarmwright,  K::Gun,   Q::Early,  "Shoot in first 2s"},
  {C::Beastbinder,  K::Either,Q::Bound,  "Assist > hit a bound foe"},
  {C::Sailmaker,    K::Either,Q::Patch,  "Evade > hit from your grove"},
  {C::Stormwing,    K::Gun,   Q::Charge, "Evade > shoot a charged foe"},
  {C::Firetail,     K::Crit,  Q::Burn,   "Evade > crit a burning foe"},
  {C::Veilkeeper,   K::Gun,   Q::Moving, "Spell > shoot while moving"},
  {C::Sunweaver,    K::Gun,   Q::Moving, "Heal > shoot while moving"},
  {C::Tailwind,     K::Blade, Q::Moving, "Melee while moving"},
  {C::Apothecary,   K::Either,Q::Shield, "Spell > hit while shielded"},
  {C::Chaplain,     K::Either,Q::Still,  "Take hit > stand still and hit"},
  {C::Alchemist,    K::Gun,   Q::Half,   "Spell > shoot at half ammo or less"},
  {C::Oracle,       K::Crit,  Q::Aim,    "Spell > aim for gun crit"},
  {C::Runesmith,    K::Gun,   Q::Chill,  "Spell > shoot a chilled foe"},
  {C::Dreamcaller,  K::Either,Q::Bound,  "Spell > hit a bound foe"},
  {C::Cartographer, K::Gun,   Q::Late,   "Shoot in last 2s"},
  {C::Machinist,    K::Crit,  Q::Aim,    "Reload > aim for gun crit"},
  {C::Bombsmith,    K::Gun,   Q::Pack,   "Shoot a foe with two within 6 m"},
  {C::Automaton,    K::Gun,   Q::Far,    "Reload > shoot at 10 m or more"},
  {C::Clockmaker,   K::Either,Q::Late,   "Reload > hit in last 2s"},
  {C::Shipwright,   K::Blade, Q::Any,    "Reload > melee"},
#include "VocationSeasDuets.inl"
 };
 static_assert(sizeof(Lines)/sizeof(*Lines)==C::Count-C::Original);
 inline constexpr FLine Empty{-1,K::Either,Q::Any,""};
 constexpr const FLine& Read(int Role){return C::Extended(Role)?Lines[Role-C::Original]:Empty;}
 constexpr bool Setup(int Role){
  switch(FluxAspects::Rule(Role).First){
   case W::Cast:case W::Dash:case W::Reload:case W::Hurt:case W::Heal:case W::Assist:return true;
   default:return false;
  }
 }
 constexpr bool Prepared(int Role,const FluxAspects::FSequence& Act){
  return Setup(Role)&&Act.Role==Role&&Act.Stage>0;
 }
 constexpr bool Fits(int Role,double Left,const FHit& Hit){
  const auto& Line=Read(Role);
  if(Line.Role<0||(Setup(Role)&&!Hit.Prepared))return false;
  if(Line.Contact==K::Blade&&!Hit.Melee)return false;
  if(Line.Contact==K::Gun&&Hit.Melee)return false;
  if(Line.Contact==K::Crit&&(Hit.Melee||!Hit.Crit))return false;
  switch(Line.Test){
   case Q::Any:return true;
   case Q::Half:return Hit.Magazine<=.5f;
   case Q::Soak:return Hit.Soaked;
   case Q::Burn:return Hit.Burning;
   case Q::Charge:return Hit.Charged;
   case Q::Chill:return Hit.Cold;
   case Q::Shield:return Hit.Shield;
   case Q::Early:return Left>2.;
   case Q::Late:return Left<=2.;
   case Q::Beat:return Hit.OnBeat;
   case Q::Aim:return Hit.Aiming;
   case Q::Far:return Hit.Distance>=1000;
   case Q::Near:return Hit.Distance<=600;
   case Q::Middle:return Hit.Distance>=600&&Hit.Distance<=1000;
   case Q::Moving:return Hit.Moving;
   case Q::Still:return Hit.Still;
   case Q::Wounded:return Hit.HealthBefore<=.5f;
   case Q::Finish:return Hit.Kill||Hit.HealthBefore<=.4f;
   case Q::Bound:return Hit.Bound;
   case Q::Patch:return Hit.Inside;
   case Q::Duel:return Hit.Duel;
   case Q::Partner:return Hit.Partner;
   case Q::Pack:return Hit.Pack;
   default:return false;
  }
 }

 // The small second payout uses the same resource and units as this
 // class's transformation. Keep descriptions beside the actual amounts.
 struct FShare {FluxTalents::FPrize Pay;const char* Label;};
 constexpr FShare Share(int Role){
  switch(FluxAspects::Rule(Role).Gift){
   case G::Ammo:return {{G::Ammo,7},"+7% magazine"};
   case G::Spell:return {{G::Spell,6},"Spells -0.6s"};
   case G::Nova:return {{G::Nova,8},"Nova -0.8s"};
   case G::Mana:return {{G::Mana,6},"+6 mana"};
   case G::Guard:return {{G::Guard,5},"+5% shield"};
   case G::HP:return {{G::HP,3},"+3% health"};
   case G::Dash:return {{G::Dash,6},"Evade -0.6s"};
   case G::Heal:return {{G::Heal,9},"Heal -0.9s"};
   case G::Reload:return {{G::Reload,5},"Reload -0.5s"};
   case G::Art:return {{G::Art,6},"Branches -0.6s"};
   case G::Cape:return {{G::Cape,11},"Cape -1.1s"};
   case G::Barrier:return {{G::Barrier,5},"Bolt guard +0.5s"};
   case G::Pet:return {{G::Pet,7},"Assist -0.7s"};
   case G::Hero:return {{G::Hero,9},"Operator -0.9s"};
   case G::Reply:return {{G::Reply,8},"Spell link -0.8s"};
   case G::Bond:return {{G::Bond,9},"Bond art -0.9s"};
   case G::Duet:return {{G::Duet,7},"Duet -0.7s"};
   default:return {{},""};
  }
 }
 constexpr bool Catalogue(){
  for(const auto& L:Lines){
   const auto& R=FluxAspects::Rule(L.Role);
   const auto S=Share(L.Role);
   if(!C::Extended(L.Role)||&Read(L.Role)!=&L||!L.Hint[0]||!S.Label[0]||
      S.Pay.Gain!=R.Gift||S.Pay.Value!=(R.Amount+1)/3||C::Roster[L.Role].Duration<4)return false;
   if(!Setup(L.Role)&&!((R.First==W::Shot&&L.Contact==K::Gun)||
      (R.First==W::Crit&&L.Contact==K::Crit)||(R.First==W::Melee&&L.Contact==K::Blade)||
      (R.First==W::Kill&&L.Test==Q::Finish)))return false;
   if((L.Test==Q::Partner&&R.Drive!=C::Beastmaster)||(L.Test==Q::Pack&&R.Drive!=C::Demolitionist)||
      (L.Test==Q::Patch&&R.Drive!=C::Druid)||(L.Test==Q::Beat&&R.Drive!=C::Bard)||
      (L.Test==Q::Duel&&R.Drive!=C::Duelist)||(L.Test==Q::Bound&&R.Drive!=C::Warlock))return false;
   for(int I=C::Original;I<L.Role;++I){
    const auto& Other=Read(I);
    if(Other.Contact==L.Contact&&Other.Test==L.Test&&FluxAspects::Rule(I).First==R.First)return false;
   }
  }
  return true;
 }
 static_assert(Catalogue());
}
