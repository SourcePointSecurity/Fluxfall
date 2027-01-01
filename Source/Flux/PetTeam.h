#pragma once
#include "CoreMinimal.h"
#include "PetBond.h"
#include "PetArtState.h"
#include "PetTraining.h"
#include "PartnerRules.h"

class AField;
class AActor;
class AFluxHUD;
class UCanvas;
struct FHostile;

struct FPetTeam
{
 int32 Id=0,Assists=0,Contacts=0,Stops=0,LastLevel=0;
 float Charge=0,Cooldown=0,Period=0,Follow=0,MarkTime=0,MarkScale=0,Flash=0;
 float RecentSpell=0,RecentDodge=0,RecentLoad=0,RecentHit=0,Focus=0,Toast=0,Joy=0;
 bool Releasing=false,Decorated=false;
 FieldPet::FSpellLink Link;
 FPetArtState Art;
 PetTraining::FPractice Training;
 void Shot(AField& F,const FHostile& B,bool Critical,unsigned Effects);
 void Strike(AField& F,AActor* Contact=nullptr,FVector Point=FVector::ZeroVector);
 int32 Answers=0;
 bool Matched=false;
 int32 Affinities=0,ArmoredHits=0,SoakedHits=0,FrostHits=0,Blinded=0,Scorched=0;
 float Siphoned=0;
 bool TrailLive()const{return Trails[0].Fire.Active()||Trails[1].Fire.Active();}
 float TravelTime=0,LabelTime=0,AnswerTime=0,ChargeAtHit=0;
 void LinkCast(AField& F,int School=INDEX_NONE);
 int32 Pair=-1;
 void Medal(AField& F);
 FString MedalText(const AField& F)const;
 TWeakObjectPtr<AActor> Pending,Marked;
 FieldPet::FAction Trigger;
 FVector Destination=FVector::ZeroVector;
 FString Result;
 void Reset(AField& F);
 void Sync(AField& F);
 void Tick(AField& F,float Dt);
 int32 Credit(AField& F,bool Boss,bool Storm=false,bool Relay=false,bool Chain=false);
 float Amplify(const FHostile& B,float Original)const;
 bool Playing(const AField& F)const;
 FVector Source(const AField& F)const;
 static FLinearColor Ink(int32 Species);
 static int32 Voice(int32 Species,int32 Cue){
  return FieldPet::Newcomer(Species)?FieldPet::MechanicalCue(Species,Cue):
   FieldPet::Valid(Species)&&Cue>=0&&Cue<4?800+4*(Species-1)+Cue:-1;
 }
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
private:
 // A regular wake and a Bond Art can overlap. Both are transient and
 // disappear on dismissal, profile changes, sector reset or death.
 struct FTrail
 {
  PartnerCombat::FEmbers Fire;
  FVector From=FVector::ZeroVector,To=FVector::ZeroVector;
  float DPS=0;
 };
 FTrail Trails[2]{};
 void Embers(AField& F,float Dt);
 bool Deliver(AField& F,int Index,float Amount,FVector From,PartnerCombat::FImpact Impact,bool Bond);
 struct FContact
 {
  TWeakObjectPtr<AActor> Actor;
  FVector Point=FVector::ZeroVector;
 };
 FContact TrainingHit[FieldPet::Trees]{};
 void Observe(AField& F,PetTraining::FEvent Event,AActor* Contact=nullptr,FVector Point=FVector::ZeroVector);
 void TrainingStep(AField& F);
 void Paint(AActor* Actor,float Scale,float Seconds);
 void ArmArt(AField& F,FieldPet::Arts::ECause Cause);
 void ArtStep(AField& F,float Dt);
 void ArtBeat(AField& F,int Beat);
 void ArtHit(AField& F,int Beat);
 int32 Target(const AField& F)const;
 void Release(AField& F,int32 Lead,bool Echo);
 void Benefit(AField& F,const FieldPet::FAction& Action);
};
