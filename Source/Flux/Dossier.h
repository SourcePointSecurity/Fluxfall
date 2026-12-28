#pragma once
#include "CoreMinimal.h"
#include "DossierRules.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UFluxSave;

struct FBattleDossier
{
 bool Active=false;
 FString Receipt;
 BattalionBook::FPage Page;
 int32 Observed=0,Defeated=0,Live=0,Recent=0,SightCursor=0;
 float Scan=0,Chime=0;
 static void Repair(UFluxSave& P);
 static BattalionBook::FRecord Record(const UFluxSave& P);
 static BattalionBook::FGrant Credit(UFluxSave& P,int32 Bits,bool Eligible);
 void Reset(){*this=FBattleDossier{};}
 void Defeat(AField& F,int32 Type);
 void Sight(AField& F,float Dt);
 void Resolve(AField& F);
 bool Available(const AField& F)const;
 bool TryOpen(AField& F,APlayerController& PC);
 void Input(AField& F,APlayerController& PC);
 FString MapHint(const UFluxSave& P)const;
 void Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const;
private:
 void Identify(AField& F,int32 Bit);
};
