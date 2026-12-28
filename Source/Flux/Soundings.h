#pragma once
#include "CoreMinimal.h"
#include "SoundingRules.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;
class AActor;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

struct FSoundings
{
 TWeakObjectPtr<AActor> Rig[3];
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[3],Lens[3];
 TWeakObjectPtr<UProceduralMeshComponent> Head[3];
 double Bearing[3]{};
 void Swing(AField& F,float Dt);
 FVector Site[3]{};
 int Light[3]={-1,-1,-1};
 int Wave=0,Count=0,Cursor=0,Next=-1;
 bool Track=false,Panel=false,Confirm=false,LineOfSight=false;
 float NextPing=0,ShowUntil=0,NextLight=0;
 Sounding::FHold Hold;
 Sounding::FOffer Pending;
 FString Note,Receipt;

 void Reset();
 void Build(AField& F);
 void Tick(AField& F,float Dt);
 void Finish(AField& F);
 bool Input(AField& F,APlayerController& PC,bool Accept,bool Close);
 void Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const;
 void Chart(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const;
 FString NavHint(const AField& F)const;

private:
 bool Valid(const AField& F)const;
 bool Visible(AField& F,int I)const;
 void Guide(AField& F);
 void Paint(AField& F);
 bool Redeem(AField& F,const Sounding::FOffer& Offer,bool End);
};
