#pragma once
#include "CoreMinimal.h"
#include "RelicRules.h"
#include "Cultivar.h"
#include "Tidepool.h"

class UFluxSave;
class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
struct FHostile;
struct FFluxOffense;

struct FFluxRelics : FluxRelic::FClock
{
 Cultivar::FState Garden;
 Tidepool::FRun Tide;
 FVector WaveOrigin=FVector::ZeroVector;
 float RoutedForce=0,ShowTide=0;
 int RoutedCount=0,BloodCount=0;
 bool ClassicBlood(const AField& F)const;
 void PrimeTide(AField& F,int Core);
 void FlushTide(AField& F);
 FVector Soil=FVector::ZeroVector;
 bool Grafting=false;
 int Activations=0,SourceGun=-1;
 float NextLeaf=0,ShowGrowth=0;
 FString Growth;
 void Switch();
 void Sprout(AField& F,int Trigger);
 void Sow(AField& F,bool Graft,float Power);
 void Tend(AField& F);
 bool Active=false,Confirm=false;
 int Row=1,TrialType=-1,TrialWave=0,TrialFace=0;
 int Dossier=0,Visage=0,Verse=0;
 double ReadSince=0;
 void Study(AField& F);
 void Choose(AField& F,APlayerController& PC,bool Accept);
 void Roster(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 FString Notice,Receipt,Destination;
 float ReceiptUntil=0, EchoForce=.8f;
 static const TCHAR* Name(int Id);
 static FString Summary(const UFluxSave& P);
 static FString Short(int Id);
 void Reset(AField& F);
 void Open(AField& F);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 void Status(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 void Reward(AField& F,int Type,int Broken=0,int Interrupts=0);
 void Contact(AField& F,FHostile& Bot,const FFluxOffense& Shot,bool Critical,bool& Used);
 void OnSpell(AField& F,int Id);
 void OnReload(AField& F,int Received);
 void OnDash(AField& F);
 void OnKill(AField& F);
 void OnBreak(AField& F);
 void Update(AField& F);
};
