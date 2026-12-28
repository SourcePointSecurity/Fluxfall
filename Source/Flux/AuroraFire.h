#pragma once
#include "CoreMinimal.h"
#include "AuroraRules.h"
#include "ShotSweep.h"
class AFluxHUD;
class UCanvas;

struct FAuroraFire : AuroraBook::FAction
{
 struct FSplit
 {
  TWeakObjectPtr<AActor> Origin;
  FVector Point{};
  int Source=INDEX_NONE;
  float Power=0,Time=0;
  bool Solar=false;
 };
 TArray<FSplit> Splits;
 TWeakObjectPtr<AActor> Prior;
 int Gun=INDEX_NONE;
 int Fired[6]{},Landed[6]{},Tech[6]{},Secondary[6]{},Perks[3]{};
 float Flash=0,Cue=0;
 bool InFlight()const{return Pending||!Splits.IsEmpty();}
 void Reset(){*this=FAuroraFire{};}
 void Cancel(){ResetAction();Prior.Reset();Flash=0;}
 void Equip(AField& F);
 void Reload(bool Empty);
 void Sample(AField& F,float Depth);
 bool Request(AField& F,float Dt);
 void Shoot(AField& F);
 void Tick(AField& F,float Dt);
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
private:
 int Echo(AField& F,const FSplit& E,int Maximum,float Radius);
};
