#pragma once
#include "CoreMinimal.h"
#include "PetTraits.h"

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
 static int32 Voice(int32 Species,int32 Cue){return 800+4*(Species-1)+Cue;}
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
private:
 int32 Target(const AField& F)const;
 void Release(AField& F,int32 Lead,bool Echo);
 void Benefit(AField& F,const FieldPet::FAction& Action);
};
