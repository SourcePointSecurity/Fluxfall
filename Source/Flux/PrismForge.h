#pragma once
#include "CoreMinimal.h"
#include "PrismRules.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
struct FHostile;

struct FPrismForge
{
 bool Active=false;
 int32 Gun=-1,Row=1,Favorite=0,Confirm=-1;
 FString Note,Receipt;
 float ReceiptUntil=0,PulseUntil=0,SoundAfter=0;
 int32 LastBonus=0;
 uint32 Session=1;
 Prism::FRelease Shot;
 Prism::FMotion Motion;
 TWeakObjectPtr<AActor> Target;

 void Reset(AField& F);
 void Changed();
 void Reward(AField& F);
 void Launch(AField& F);
 void Tick(AField& F,float Dt);
 void Cast(AField& F);
 int Contact(AField& F,FHostile& Bot,int32 Weapon,Prism::FRelease Trigger);
 float Spread()const{return Prism::RailScale(Prism::Part(Shot.Kit,0),Shot.RailReady);}
 void Open(AField& F,int32 Id);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas) const;
 FString Status(const AField& F) const;
};
