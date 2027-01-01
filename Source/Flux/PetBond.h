#pragma once
#include "PetTraits.h"
#include "JourneyRules.h"

// Preview and clock rules are shared by the deck, the live assist and the
// headless tests. Do not infer "new" from a pet being absent. Solo is a choice.
namespace FieldPet
{
constexpr int Starter(int Mode)
{
 return Mode==FluxJourney::Campaign?Nori:Mode==FluxJourney::Expedition?Cirrus:
        Mode==FluxJourney::Swarm?Tock:
        Mode==FluxJourney::Lifeline?Gasket:Mode==FluxJourney::Outlands?Faro:Alone;
}
template<class T> bool Enroll(T& P)
{
 if(P.CampaignSeed||P.SaveRevision()||P.ReadOnly()||P.PetSlot!=Alone||P.Kills||
    !FluxJourney::Valid(P.JourneyId)||!FluxJourney::ValidProfile(P.ProfileSlot))return false;
 for(int I=1;I<=Count;++I)
  if(XP(P,I)>0||Code(P,I)>0)return false;
 P.PetSlot=Starter(P.JourneyId);
 return true;
}
constexpr int BrowsePartner(int Id,int Direction)
{
 constexpr int Choices=Count+1;
 if(!Valid(Id))Id=Alone;
 return (Id+(Direction<0?-1:Direction>0?1:0)+Choices)%Choices;
}
constexpr int ArriveCue(int Id){return Newcomer(Id)?MechanicalCue(Id,0):Valid(Id)?946+Id-1:-1;}
constexpr int AnswerCue(int Id){return Newcomer(Id)?MechanicalCue(Id,1):Valid(Id)?951+Id-1:-1;}

// Every paid school primes a reply. A matching school adds a second,
// independent benefit. The school belongs to the cast, never the slot.
struct FMatch
{
 int First,Second;
 EStat Bonus;
 float Value;
 const char* Effect;
};
inline constexpr FMatch Affinities[]={
 {2,3,EStat::Evade,1.2f,"Recover Evade 1.2s sooner"},
 {1,7,EStat::Rounds,12.f,"Refill 12% of your magazine"},
 {0,4,EStat::Mana,9.f,"Restore 9 mana"},
 {3,6,EStat::Guard,9.f,"Set a 9% shield floor"},
 {5,7,EStat::Screen,3.f,"Erase 3 incoming bolts"},
 {0,2,EStat::Mana,10.f,"Restore 10 mana"},
 {4,6,EStat::Rounds,12.f,"Refill 12% of your magazine"},
 {1,4,EStat::Guard,9.f,"Set a 9% shield floor"},
 {1,5,EStat::Nova,1.5f,"Recover Nova 1.5s sooner"},
 {2,6,EStat::Rounds,10.f,"Refill 10% of your magazine"},
 {3,5,EStat::Mana,9.f,"Restore 9 mana"},
 {0,1,EStat::Screen,3.f,"Erase 3 incoming bolts"},
 {0,7,EStat::Guard,10.f,"Set a 10% shield floor"},
 {1,6,EStat::Evade,1.2f,"Recover Evade 1.2s sooner"},
 {3,7,EStat::Nova,1.3f,"Recover Nova 1.3s sooner"}
};
static_assert(sizeof(Affinities)/sizeof(*Affinities)==Count-Tock);
constexpr const FMatch& Match(int Id){return Affinities[Newcomer(Id)?Id-Rime:0];}
constexpr bool Suits(int Id,int School)
{
 return Newcomer(Id)&&(School==Match(Id).First||School==Match(Id).Second);
}

// Each paid spell can invite one enhanced assist. This is a shared lockout
// across every companion, even if the player dismisses or swaps one.
struct FSpellLink
{
 float Left=0,Rest=0;
 int Pet=Alone,School=-1;
 static constexpr float Window=5.f,Recovery=10.f;
 constexpr bool Ready()const{return Rest<=0;}
 constexpr bool Live(int Id)const{return Valid(Id)&&Pet==Id&&Left>0;}
 constexpr void ResetAction(){Left=0;Pet=Alone;School=-1;}
 constexpr void Advance(float Dt)
 {
  if(Dt<=0)return;
  Left=Left>Dt?Left-Dt:0;
  Rest=Rest>Dt?Rest-Dt:0;
  if(Left<=0)ResetAction();
 }
 constexpr bool Arm(int Id,float& Wait,int PaidSchool=-1)
 {
  if(!Valid(Id)||!Ready())return false;
  Pet=Id;Left=Window;Rest=Recovery;School=PaidSchool>=0&&PaidSchool<8?PaidSchool:-1;
  if(Wait>.72f)Wait=.72f;
  return true;
 }
 constexpr bool Answer(int Id,FAction& A)
 {
  if(!Live(Id))return false;
  switch(Id){
   case Faro: A.Add(EStat::Screen,2);A.Add(EStat::Guard,5);break;
   case Gasket: A.Add(EStat::Rounds,18);A.Add(EStat::Power,.30f);break;
   case Nori: A.Add(EStat::Cure,6);A.Add(EStat::Mana,12);break;
   case Cirrus: A.Add(EStat::Mark,8);A.Add(EStat::Duration,1.5f);break;
   case Tock: A.Add(EStat::Chain,1);A.Add(EStat::Stun,.25f);break;
   case Rime: A.Add(EStat::Chain,1);A.Add(EStat::Chill,1.5f);break;
   case Brim: A.Add(EStat::Cinders,2);A.Add(EStat::Power,.25f);break;
   case Fin: A.Add(EStat::Soak,1.5f);A.Add(EStat::Stun,.45f);break;
   case Mica: A.Add(EStat::Breach,8);A.Add(EStat::Duration,1.5f);break;
   case Lux: A.Add(EStat::Drain,3);A.Add(EStat::Daze,.5f);break;
   case Nacre: A.Add(EStat::Guard,5.f);A.Add(EStat::Stun,.4f);break;
   case Ora: A.Add(EStat::Chain,1.f);A.Add(EStat::Soak,1.5f);break;
   case Skip: A.Add(EStat::Rounds,16.f);A.Add(EStat::Chill,1.f);break;
   case Rasp: A.Add(EStat::Mark,6.f);A.Add(EStat::Drain,4.f);break;
   case Chit: A.Add(EStat::Chain,1.f);A.Add(EStat::Stun,.45f);break;
   case Flit: A.Add(EStat::Mark,8.f);A.Add(EStat::Evade,.7f);break;
   case Pogo: A.Add(EStat::Breach,8.f);A.Add(EStat::Stun,.5f);break;
   case Coil: A.Add(EStat::Drain,4.f);A.Add(EStat::Daze,.5f);break;
   case Burr: A.Add(EStat::Cinders,2.f);A.Add(EStat::Power,.25f);break;
   case Silt: A.Add(EStat::Chain,1.f);A.Add(EStat::Stun,.35f);break;
   default:return false;
  }
  if(Suits(Id,School))A.Add(Match(Id).Bonus,Match(Id).Value);
  ResetAction();
  return true;
 }
};
constexpr const char* Reply(int Id)
{
 switch(Id){
  case Faro: return "Breakwater";
  case Gasket: return "Hot reload";
  case Nori: return "Spring tide";
  case Cirrus: return "Keen eye";
  case Tock: return "Forked bolt";
  case Rime: return "Frost twins";
  case Brim: return "Firewalk";
  case Fin: return "High tide";
  case Mica: return "Deep cut";
  case Lux: return "Dusk sip";
  case Nacre: return "Pearl wall";
  case Ora: return "Moon bloom";
  case Skip: return "Cold haul";
  case Rasp: return "Blood scent";
  case Chit: return "Second claw";
  case Flit: return "Shining line";
  case Pogo: return "Sonic shell";
  case Coil: return "Chamber song";
  case Burr: return "Scorch line";
  case Silt: return "Storm thread";
  default:return "";
 }
}
constexpr const char* ReplyHelp(int Id)
{
 switch(Id){
  case Faro: return "+5% shield and block 2 shots";
  case Gasket: return "+18% ammo and +30% power";
  case Nori: return "+6% health and +12 mana";
  case Cirrus: return "+8% mark for 1.5s longer";
  case Tock: return "+1 target and +0.25s stun";
  case Rime: return "+1 target and +1.5s chill";
  case Brim: return "+2 fire pulses and +25% power";
  case Fin: return "+1.5s soak and 0.45s stun";
  case Mica: return "+8% vs armor, +1.5s mark";
  case Lux: return "+3% drain and +0.5s blind";
  case Nacre: return "+5% shield and +0.4s stun";
  case Ora: return "+1 target and +1.5s soak";
  case Skip: return "+16% ammo and +1s chill";
  case Rasp: return "+6% mark and +4% drain";
  case Chit: return "+1 target and +0.45s stun";
  case Flit: return "+8% mark and +0.7s Evade";
  case Pogo: return "+8% vs armor and +0.5s stun";
  case Coil: return "+4% drain and +0.5s blind";
  case Burr: return "+2 fire pulses and +25% power";
  case Silt: return "+1 target and +0.35s stun";
  default:return "";
 }
}
}
