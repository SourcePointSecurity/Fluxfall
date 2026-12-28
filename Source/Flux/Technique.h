#pragma once
#include "CoreMinimal.h"
#include "LensRules.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;
struct FHostile;

struct FTechnique
{
 Lens::FRun Run;
 float Flash=0,LastCue=-1,IntroUntil=0;
 int ShownLevel=0;
 FVector Origin=FVector::ZeroVector;
 bool Board=false;
 int Row=0,Col=0;
 FString Note;

 static const TCHAR* Choice(int Spec,int Row,int Side);
 bool Enabled(const AField& F)const;
 bool Ready(const AField& F)const;
 bool Live(const AField& F)const;
 float Dial(const AField& F)const;
 FString Hint(const AField& F)const;
 void Tick(AField& F,float Dt);
 void Change(AField& F);
 void Clear();
 void Act(AField& F,Lens::EStep Action,int School=-1);
 void Spend(AField& F,bool Heal);
 float Intercept(AField& F,float Damage);
 unsigned Stamp(const AField& F)const;
 struct FShot {bool Used=false; unsigned Target=0;float Mult=1;};
 float Contact(AField& F,FHostile& B,unsigned Tag,FShot& Shot);
 void Open(AField& F);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const;
private:
 void Announce(AField& F);
 void Apply(AField& F,const Lens::FRider& Out);
};
