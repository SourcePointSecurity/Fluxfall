#pragma once
#include "PetLaw.h"

// A pet earns these moves through regular bond XP. The shared recovery and
// player contact timer belong to the operator, never to a save or item.
namespace FieldPet
{
namespace Arts
{
constexpr int Unlock=2,Quick=8,Capacity=4;
constexpr double Wind=.46,Gate=1.5;
constexpr int Sound(int Id){return Newcomer(Id)?MechanicalCue(Id,2):Valid(Id)?1164+Id-1:-1;}
constexpr double Cooldown(int Bond){return Bond>=Quick?15.:17.;}
enum class ECause : uint8_t { Assist,Strike,Shot };
struct FCard
{
 const char* Name;
 const char* Guide;
 const char* Gift[Trees];
};
inline constexpr FCard Catalog[]={
 {"Gatehouse","Block incoming fire in three pulses.",{"Stagger nearby attackers","+5% shield floor","Block an extra bolt per pulse"}},
 {"Clockfire","Three blasts return ammo on hit.",{"+2% magazine per hit","+25% blast damage","Gain 3 mana per hit"}},
 {"Springwell","Three pulses heal and refill mana.",{"+1% HP per pulse","+3 mana per pulse","Block a bolt per pulse"}},
 {"High dive","Shoot the prey to call a talon.",{"One extra second to hit","+25% talon damage","Recover 1.5s of Evade"}},
 {"Storm hop","Leap between three separate foes.",{"Leap to a fourth foe","+0.25s stun per hop","Recover 0.6s of Nova per hop"}},
 {"Glass hunt","Pounce on two foes and freeze them.",{"+25% pounce damage","Leap to a third foe","Recover 0.7s of Evade per hit"}},
 {"Kiln spiral","Three blasts ignite a fire trail.",{"+2 trail pulses","Set a 10% shield floor","+25% blast damage"}},
 {"Reef relay","Carry a wave through three foes.",{"Arc to a fourth foe","Stun for 0.4s per hit","Gain 4 mana per hit"}},
 {"Quartz drill","Crack a seam with two strikes.",{"+8% damage to the mark","+25% strike damage","Set a 12% shield floor"}},
 {"Lantern drift","Three pulses drain and blind foes.",{"+1% drain per pulse","+0.5s blind per pulse","Block one bolt per pulse"}},
 {"Breakwater fan","Three pulses knock down incoming fire.",{"+4% shield per pulse","Stagger for 0.45s","Recover 0.5s of Heal"}},
 {"Aurora bell","Bounce a blinding pulse between foes.",{"+1s soak","+0.4s blind","Block one bolt per bounce"}},
 {"Diving run","Dive three times for rounds and frost.",{"+3% rounds per hit","+0.8s chill","Recover 0.4s of Evade"}},
 {"Hammer turn","Circle back for two armor-breaking bites.",{"+20% hit power","+6% armor mark","Drain 3% health per bite"}},
 {"Twin pincers","Catch a target between two claw strikes.",{"+0.5s stun","Block 2 bolts per hit","+25% second strike power"}},
 {"Prism flight","Dive across three separate targets.",{"+2s mark","+20% dive power","Recover 0.6s of Evade"}},
 {"Pressure drum","Three shock punches expose plated foes.",{"0.4s stun per hit","+7% mark on armor","Recover 0.5s of Nova"}},
 {"Deep spiral","Four short pulses replenish your mana.",{"+1% drain per pulse","+0.35s blind","+2 mana per pulse"}},
 {"Heat bloom","Burn a trail then stun its defenders.",{"+2 trail pulses","+0.4s stun","Recover 0.6s of Heal"}},
 {"Living wire","Arc across three different enemies.",{"Jump to a fourth foe","+1s soak","Set a 9% shield floor"}}
};
static_assert(sizeof(Catalog)/sizeof(FCard)==Count);
constexpr const FCard& Card(int Id){return Catalog[Valid(Id)?Id-1:0];}
constexpr bool Improved(int Code,int Tree){return Tree>=0&&Tree<Trees&&Spent(Code,Tree)>=3;}
struct FPlan
{
 int Id=0,Code=0;
 constexpr bool Gift(int I)const{return Improved(Code,I);}
 constexpr int Count()const{
  if(Id==Cirrus)return 1;
  if(Id==Mica||Id==Rasp||Id==Chit)return 2;
  if(Id==Coil)return 4;
  if(Id==Rime)return 2+int(Gift(1));
  return (Id==Tock||Id==Fin||Id==Silt)&&Gift(0)?4:3;
 }
 constexpr double Step()const{
  switch(Id){
   case Tock:return .26;
   case Gasket:return .45;
   case Faro:return .61;
   case Rime:return .41;
   case Brim:return .46;
   case Fin:return .32;
   case Mica:return .58;
   case Lux:return .53;
   case Nacre:return 0.54;
   case Ora:return 0.29;
   case Skip:return 0.43;
   case Rasp:return 0.59;
   case Chit:return 0.32;
   case Flit:return 0.33;
   case Pogo:return 0.37;
   case Coil:return 0.36;
   case Burr:return 0.57;
   case Silt:return 0.27;
   default:return .78;
  }
 }
 constexpr double Deadline(int Beat)const{return Wind+Step()*Beat;}
 constexpr double Life()const{return Id==Cirrus?Wind+(Gift(0)?4.:3.):Deadline(Count()-1)+.42;}
 constexpr float Strength()const{
  switch(Id){
   case Gasket:return Gift(1)?.1125f:.09f;
   case Cirrus:return Gift(1)?.45f:.36f;
   case Tock:return .19f;
   case Rime:return Gift(0)?.20f:.16f;
   case Brim:return Gift(2)?.10f:.08f;
   case Fin:return .155f;
   case Mica:return Gift(1)?.175f:.14f;
   case Lux:return .075f;
   case Nacre:return .074f;
   case Ora:return .141f;
   case Skip:return .091f;
   case Rasp:return Gift(0)?.18f:.15f;
   case Chit:return .155f;
   case Flit:return Gift(1)?.2136f:.178f;
   case Pogo:return .096f;
   case Coil:return .061f;
   case Burr:return .079f;
   case Silt:return .149f;
   default:return 0.f;
  }
 }
 constexpr float Limit(bool Boss)const{
  // Cap repeating pulses separately from attacks on distinct foes.
  if(Id==Gasket||Id==Brim||Id==Lux)return Boss?.0025f:.085f;
  if(Id==Coil)return Boss?.0019f:.065f;
  if(Id==Nacre||Id==Skip||Id==Pogo||Id==Burr)return Boss?.0025f:.085f;
  if(Id==Mica||Id==Rasp||Id==Chit)return Boss?.0038f:.125f;
  return Id==Cirrus?(Boss?.009f:.32f):(Boss?.005f:.23f);
 }
 constexpr bool Jumps()const{return Id==Tock||Id==Rime||Id==Fin||Id==Ora||Id==Flit||Id==Silt;}
};
struct FClock
{
 int Points=0;
 double Recovery=0,Contact=0;
 constexpr bool Full()const{return Points==Capacity;}
 constexpr bool Ready()const{return Full()&&Recovery<=0;}
 constexpr bool Feed(int Bond,ECause Cause,bool Eligible=true){
  if(Bond<Unlock||!Eligible||Full())return false;
  if(Cause!=ECause::Assist){
   if(Contact>0)return false;
   Contact=Gate;
  }
  ++Points;
  return true;
 }
 constexpr void Step(double Dt){
  if(!(Dt>0))return;
  Recovery=Recovery>Dt+1.e-6?Recovery-Dt:0.;
  Contact=Contact>Dt+1.e-6?Contact-Dt:0.;
 }
 // Payment happens at release. If a target ducks behind cover while the
 // pet prepares the move, no resource is lost and the pet can retarget.
 constexpr bool Pay(int Bond){
  if(!Ready()||Bond<Unlock)return false;
  Recovery=Cooldown(Bond);
  Points=0;
  return true;
 }
 constexpr void Swap(){Points=0;}
};
}
}
