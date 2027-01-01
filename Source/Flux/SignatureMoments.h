#pragma once
#include "VocationRules.h"

// Frame to display after an RB / V seek. The visible beat is one sample
// after the stored cue, just like a branch cast. Coordinates refer to the
// original recordings or the live tactical displays, both at 18 Hz.
namespace FluxSignatures
{
 struct FMoment { int Class,Frame; const char* Caption; };
 inline constexpr FMoment Highlights[]={
  {FluxClasses::Gunner,65,"Reload to vent heat"},
  {FluxClasses::Medic,5,"Step into the recovery field"},
  {FluxClasses::Arcanist,22,"Chain the two spells"},
  {FluxClasses::Paladin,74,"Release the smite"},
  {FluxClasses::Sorcerer,46,"Switch from fire to frost"},
  {FluxClasses::Fighter,54,"Follow the shot with a strike"},
  {FluxClasses::Rogue,17,"Open from cover"},
  {FluxClasses::Berserker,35,"Keep the melee chain going"},
  {FluxClasses::Warlock,5,"Link the targets"},
  {FluxClasses::Necromancer,46,"Spectral gunners"},
  {FluxClasses::Ranger,30,"Aim at the marked target"},
  {FluxClasses::Engineer,22,"Sentry deployed"},
  {FluxClasses::Gunslinger,37,"Sweep to the next target"},
  {FluxClasses::Druid,12,"Root field"},
  {FluxClasses::Monk,54,"Charge the next wave"},
  {FluxClasses::Bard,30,"Strike on the beat"},
  {FluxClasses::Chronomancer,29,"Store damage in the field"},
  {FluxClasses::Beastmaster,22,"Hunting partner"},
  {FluxClasses::Duelist,6,"Mark the challenger"},
  {FluxClasses::Stormcaller,22,"Arc through the group"},
  {FluxClasses::Pyromancer,22,"Ignite the lane"},
  {FluxClasses::Cryomancer,22,"Freeze the front rank"},
  {FluxClasses::Demolitionist,14,"Scatter the mines"},
  {FluxClasses::Corsair,45,"Hit > Reload"},
  {FluxClasses::Hydromancer,45,"Cast > Hit"},
  {FluxClasses::Volcanist,45,"Evade > Cast"},
  {FluxClasses::Galvanist,45,"Cast > Crit"},
  {FluxClasses::Saltwright,45,"Take hit > Cast"},
  {FluxClasses::Firebrand,45,"Strike > Evade"},
  {FluxClasses::Thunderer,45,"Evade > Strike"},
  {FluxClasses::Rainsinger,45,"Heal > Cast"},
  {FluxClasses::Furnacer,45,"Reload > Hit"},
  {FluxClasses::Arclighter,45,"Hit > Evade"},
  {FluxClasses::Harpooner,45,"Crit > Reload"},
  {FluxClasses::Kilnkeeper,45,"Hit > Heal"},
  {FluxClasses::Skybreaker,45,"Hit > Cast"},
  {FluxClasses::Mistwalker,45,"Evade > Hit"},
  {FluxClasses::Glassblower,45,"Cast > Strike"},
  {FluxClasses::Aurorist,45,"Cast > Cast"},
  {FluxClasses::Undertaker,45,"Kill > Cast"},
  {FluxClasses::Coalrunner,45,"Hit > Strike"},
  {FluxClasses::Conduit,45,"Strike > Hit"},
  {FluxClasses::Tidekeeper,45,"Cast > Evade"},
  {FluxClasses::Ashspeaker,45,"Cast > Kill"},
  {FluxClasses::Railweaver,45,"Crit > Hit"},
  {FluxClasses::Rimeguard,45,"Evade > Take hit"},
  {FluxClasses::Greensinger,45,"Strike > Cast"},
  {FluxClasses::Astronomer,45,"Cast > Nova"},
  {FluxClasses::Sharpshooter,45,"Crit > Crit"},
  {FluxClasses::Gunsmith,45,"Hit > Reload"},
  {FluxClasses::Musketeer,45,"Reload > Crit"},
  {FluxClasses::Outrider,45,"Evade > Crit"},
  {FluxClasses::Bombardier,45,"Reload > Nova"},
  {FluxClasses::Scattergunner,45,"Strike > Reload"},
  {FluxClasses::Railgunner,45,"Hit > Crit"},
  {FluxClasses::Bowyer,45,"Hit > Kill"},
  {FluxClasses::Saboteur,45,"Evade > Reload"},
  {FluxClasses::Dragoon,45,"Evade > Strike"},
  {FluxClasses::Swordmaster,45,"Strike > Strike"},
  {FluxClasses::Reaver,45,"Strike > Kill"},
  {FluxClasses::Shieldbearer,45,"Take hit > Strike"},
  {FluxClasses::Pitfighter,45,"Strike > Crit"},
  {FluxClasses::Executioner,45,"Crit > Strike"},
  {FluxClasses::Whipmaster,45,"Strike > Evade"},
  {FluxClasses::Pikewarden,45,"Hit > Take hit"},
  {FluxClasses::Hammerhand,45,"Strike > Nova"},
  {FluxClasses::Bladesinger,45,"Hit > Strike"},
  {FluxClasses::Nightblade,45,"Crit > Evade"},
  {FluxClasses::Tactician,45,"Reload > Hit"},
  {FluxClasses::Valkyrie,45,"Evade > Hit"},
  {FluxClasses::Harrier,45,"Evade > Reload"},
  {FluxClasses::Warden,45,"Take hit > Hit"},
  {FluxClasses::Falconer,45,"Assist > Hit"},
  {FluxClasses::Kennelmaster,45,"Strike > Assist"},
  {FluxClasses::Reefcaller,45,"Cast > Assist"},
  {FluxClasses::Nestwarden,45,"Assist > Heal"},
  {FluxClasses::Swarmwright,45,"Hit > Assist"},
  {FluxClasses::Beastbinder,45,"Assist > Cast"},
  {FluxClasses::Sailmaker,45,"Evade > Cast"},
  {FluxClasses::Stormwing,45,"Evade > Reload"},
  {FluxClasses::Firetail,45,"Evade > Crit"},
  {FluxClasses::Veilkeeper,45,"Cast > Evade"},
  {FluxClasses::Sunweaver,45,"Heal > Evade"},
  {FluxClasses::Tailwind,45,"Strike > Evade"},
  {FluxClasses::Apothecary,45,"Cast > Heal"},
  {FluxClasses::Chaplain,45,"Take hit > Heal"},
  {FluxClasses::Alchemist,45,"Cast > Reload"},
  {FluxClasses::Oracle,45,"Cast > Crit"},
  {FluxClasses::Runesmith,45,"Cast > Hit"},
  {FluxClasses::Dreamcaller,45,"Cast > Nova"},
  {FluxClasses::Cartographer,45,"Hit > Cast"},
  {FluxClasses::Machinist,45,"Reload > Crit"},
  {FluxClasses::Bombsmith,45,"Hit > Nova"},
  {FluxClasses::Automaton,45,"Reload > Cast"},
  {FluxClasses::Clockmaker,45,"Reload > Evade"},
  {FluxClasses::Shipwright,45,"Reload > Strike"},
#include "VocationSeasMoments.inl"
 };
 constexpr bool InOrder(){
  if(sizeof(Highlights)/sizeof(*Highlights)!=FluxClasses::Count)return false;
  for(int I=0;I<FluxClasses::Count;++I){
   const auto& M=Highlights[I];
   if(M.Class!=I||M.Frame<2||M.Frame>=83||!M.Caption[0])return false;
  }
  return true;
 }
 static_assert(InOrder(),"Review the highlight in each class recording");
}

