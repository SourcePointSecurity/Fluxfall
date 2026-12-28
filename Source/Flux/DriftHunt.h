#pragma once
#include "CoreMinimal.h"

class AActor;
class AField;
class AFluxHUD;
class UCanvas;
struct FHostile;

// Progress for one life. Only the highest tier paid in the current sector is persisted.
namespace DriftTrail
{
 enum EStyle : int32 { Close=1, Distant=2, Critical=4, Control=8, Air=16, Surge=32 };
 constexpr int32 Routes[]={
  Close|Critical|Control, Distant|Critical|Control, Close|Air|Surge,
  Distant|Control|Air, Close|Critical|Surge, Distant|Critical|Surge,
  Close|Control|Air, Distant|Air|Surge
 };
 constexpr int32 Route(int32 Sector,int32 Seed){
  return Sector<=1?0:int32((uint32(Seed)*2654435761u+uint32(Sector)*5u)%UE_ARRAY_COUNT(Routes));
 }
 constexpr int32 Tags(float Range,bool Crit,bool Stunned,bool Falling,bool Power){
  return (Range<800?Close:Range>=1400?Distant:0)|(Crit?Critical:0)|(Stunned?Control:0)|
         (Falling?Air:0)|(Power?Surge:0);
 }
 struct FRun {
  int32 Kills=0,Qualified=0,Methods=0;
  int32 Finishes() const {return FMath::Min(Qualified,(Methods&(Methods-1))?2:1);}
  int32 Tier() const {
   if(Kills>=3&&Finishes()==2)return 3;
   return Kills>=2&&Qualified?2:Kills>0?1:0;
  }
  void Credit(int32 ValidTags){
   Kills=FMath::Min(3,Kills+1);
   if(ValidTags){Qualified=FMath::Min(2,Qualified+1);Methods|=ValidTags;}
  }
 };
}
struct FDriftHunt
{
 bool Enabled=false,Details=false,Quiet=false;
 int32 Route=0,Wave=0;
 DriftTrail::FRun Run;
 TWeakObjectPtr<AActor> Target;
 float Until=0;
 FString Notice;
 void Reset(AField& F);
 void Track(AField& F);
 int32 Evaluate(AField& F,const FHostile& B,bool Crit) const;
 void Finish(AField& F,int32 Tags,int32 SourceGun,FVector Point);
 bool Input(bool Toggle,bool Back,bool Accept);
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const;
};
