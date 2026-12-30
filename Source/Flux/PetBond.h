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
        Mode==FluxJourney::Swarm?Tock:Alone;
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
 {5,7,EStat::Screen,3.f,"Erase 3 incoming bolts"}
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
  default:return "";
 }
}
}
