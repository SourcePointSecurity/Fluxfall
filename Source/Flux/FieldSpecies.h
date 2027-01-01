#pragma once
#include "FieldLife.h"
#include "FieldMotion.h"
#include "Tactics.h"
#include "MechDossier.h"
#include "BreakshoreFaunaRules.h"
// Discovery and turn rules are independent of render quality, player input and frame rate.
namespace FluxLife {
 constexpr int MechIndex(EKind K){return Mech::Valid(int(K)-5)?int(K)-5:0;}
 constexpr bool Winged(EKind K){return K==EKind::Dart||K==EKind::Kite||Mech::Air(MechIndex(K))||BreakshoreFauna::Flying(int(K));}
 constexpr bool Machine(EKind K){return K==EKind::Crawler||K==EKind::Roller;}
 constexpr bool Lunges(EKind K){return K==EKind::Skitter||K==EKind::Roller||K==EKind::Rimehorn;}
 constexpr int Number(EKind K){return static_cast<int>(K);}
 static_assert(Number(EKind::Slipfin)==int(BreakshoreFauna::Slipfin)&&Number(EKind::Forkfin)==int(BreakshoreFauna::Forkfin));
 constexpr const TCHAR* Name(EKind K){
  if(const int Id=MechIndex(K))return Mech::Name(Id);
  switch(K){
   case EKind::Dart:return TEXT("NEEDLEWING");
   case EKind::Skitter:return TEXT("COAL SKITTER");
   case EKind::Kite:return TEXT("THUNDER KITE");
   case EKind::Crawler:return TEXT("BRASS STRIDER");
   case EKind::Roller:return TEXT("RIMCLAW");
   case EKind::Slipfin:return TEXT("SLIPFIN");
   case EKind::Embermoth:return TEXT("EMBERMOTH");
   case EKind::Rimehorn:return TEXT("RIMEHORN");
   case EKind::Forkfin:return TEXT("FORKFIN");
   default:return TEXT("");
  }
 }
 constexpr const TCHAR* Read(EKind K,int Pattern){
  if(const int Id=MechIndex(K))return Mech::Read(Id,Pattern);
  switch(K){
   case EKind::Dart:return Pattern%2?TEXT("PIN FAN"):TEXT("STINGER");
   case EKind::Skitter:return Pattern%2?TEXT("EMBER BITE"):TEXT("POUNCE");
   case EKind::Kite:return Pattern%2?TEXT("FORKED ARC"):TEXT("STORM RUN");
   case EKind::Crawler:return Pattern%2?TEXT("ROCKET FAN"):TEXT("SALVO");
   case EKind::Roller:return Pattern%2?TEXT("BACKHAND"):TEXT("SCYTHE");
   case EKind::Slipfin:return Pattern%2?TEXT("TIDE SPLIT"):TEXT("TWIN NEEDLES");
   case EKind::Embermoth:return Pattern%2?TEXT("FIRE FORK"):TEXT("EMBER TRAIL");
   case EKind::Rimehorn:return Pattern%2?TEXT("ICE STOMP"):TEXT("HORN RUSH");
   case EKind::Forkfin:return Pattern%2?TEXT("PRONG FAN"):TEXT("ARC GATE");
   default:return TEXT("");
  }
 }
 constexpr FluxTactics::FProfile Profile(EKind K,float Fold){
  if(BreakshoreFauna::Valid(int(K)))return BreakshoreFauna::Profile(int(K));
  if(const int Id=MechIndex(K))return Mech::Profile(Id);
  using namespace FluxTactics;
  switch(K){
   case EKind::Dart:return {1620.f,389.f,ERole::Skirmisher};
   case EKind::Skitter:return {720.f,406.f,ERole::Lancer};
   case EKind::Kite:return {1950.f,310.f,ERole::Artillery};
   case EKind::Crawler:return {2110.f,284.f-122.f*Fold,ERole::Gunner};
   case EKind::Roller:return {580.f,438.f-162.f*Fold,ERole::Lancer};
   default:return Profiles[0];
  }
 }
 constexpr float Health(EKind K){
  if(BreakshoreFauna::Valid(int(K)))return BreakshoreFauna::Health(int(K));
  if(const int Id=MechIndex(K))return Mech::Spec(Id).HP;
  return K==EKind::Dart?64:K==EKind::Skitter?76:K==EKind::Kite?111:K==EKind::Crawler?203:150;
 }
 constexpr float Windup(EKind K,int Beat){
  if(BreakshoreFauna::Valid(int(K)))return BreakshoreFauna::TellTime(int(K),Beat);
  if(const int Id=MechIndex(K))return Mech::Move(Id,Beat).Wind;
  return K==EKind::Dart?(Beat%2?.84f:.62f):K==EKind::Skitter?.66f:K==EKind::Kite?1.1f:
   K==EKind::Crawler?1.26f:Beat%2?.95f:.79f;
 }
 constexpr float Reload(EKind K,int Beat){
  if(BreakshoreFauna::Valid(int(K)))return BreakshoreFauna::RestTime(int(K),Beat);
  if(const int Id=MechIndex(K))return Mech::Move(Id,Beat).Rest;
  return K==EKind::Dart?(Beat%2?1.89f:1.37f):K==EKind::Skitter?1.68f:K==EKind::Kite?2.74f:
   K==EKind::Crawler?2.92f:2.02f;
 }
 constexpr float Extension(EKind K){return K==EKind::Crawler?1.45f:.95f;}
 constexpr int Capacity(int Sector,bool Swarm){return Swarm?5:Sector<3?2:Sector<7?3:4;}
 constexpr float DamageWindow(float Fold,bool Critical){
  // The tracking lamp stays vulnerable throughout deployment. Armour
  // opens with the legs. Wait for the unfolding frame, or aim precisely.
  return Critical?1.14f:Fold<.07f?.82f:Fold>.93f?1.f:1.18f;
 }
 constexpr int Host(int Type){
  return Type==3||Type==8||Type==17||Type==20?1:
    Type==0||Type==4||Type==7||Type==9||Type==16?2:
    Type==1||Type==2||Type==15||Type==18||Type==19?3:0;
 }
 constexpr int MaxKind(int Stage){return Stage>=3?5:Stage==2?4:3;}
 // Deal from a rotating set, preserving a mix of ranged and ground contacts.
 // The very first district shows the three fauna. Swarm uses the whole set.
 constexpr EKind Pick(unsigned Seed,int Stage,int Round,int Ordinal,int Released,int Type,bool Swarm,bool Opening,int Last){
  if(!Host(Type))return EKind::Regular;
  const int Span=MaxKind(Swarm?5:Stage);
  const unsigned Roll=LineMotion::Ticket(Seed,Stage,Round,Ordinal,Type);
  if(Opening){
   // Opening formations preserve the front-line rifle and two visible runners.
   if(Type!=3)return EKind::Regular;
   return Roll%3==1?EKind::Kite:EKind::Dart;
  }
  // Anticipate one new contact about every three ordinary reinforcements.
  if(Released>0&&Roll%100u>=(Swarm?44u:37u))return EKind::Regular;
  int Id=1+int(LineMotion::Mix(Seed+unsigned(Round)*3167u+unsigned(Stage)*19u)%unsigned(Span)+unsigned(Released))%Span;
  if(Stage==1&&Released==1)Id=2;
  if(Stage==2&&Released==1)Id=4;
  if(Stage==3&&Released==1)Id=5;
  if(Id==Last)Id=1+Id%Span;
  return static_cast<EKind>(Id);
 }
}

