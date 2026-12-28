#pragma once
#include "CoreMinimal.h"

class AField;
class AFluxHUD;
class APlayerController;
class UTexture2D;
class UCanvas;
class UFluxSave;

struct FCourtGift
{
 int32 Weapon=-1,Grade=0,XP=0,Alloy=0,Mastery=0,Sparks=0,Breaks=0,Bond=0;
 bool Bonus=false,Fresh=false,Promotion=false;
 float Seconds=0;
};

struct FAirGate
{
 enum class EView:uint8 { Brief,Retry,Prize };
 EView View=EView::Brief;
 bool Open=false;
 FCourtGift Gift;
 bool Input(AField& F,APlayerController& PC);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
 void Restored(AField& F,bool Victory,bool Unavailable);
 static UTexture2D* Portrait();
private:
 TWeakObjectPtr<UFluxSave> Profile;
 int32 Wave=0,Seed=0;
 bool Neutral=false;
 float Opened=0;
 void Start(AField& F,EView Page);
 bool Same(const AField& F)const;
 static bool Enabled(const AField& F);
};
