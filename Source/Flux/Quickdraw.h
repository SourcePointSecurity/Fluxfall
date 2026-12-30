#pragma once
#include "CoreMinimal.h"
#include "QuickRules.h"

class APlayerController;
class AField;
class UCanvas;
class AFluxHUD;
struct FKey;

struct FQuickdraw
{
 QuickRules::FPointer Pointer;
 bool Active=false,Setup=false,CloseLook=false,Visible=false;
#if !UE_BUILD_SHIPPING
 // Explicit hold input during the isolated modifier-key segment only.
 bool TrialModifiers=false;
#endif
 int At=0,Candidate=-1,Remember=-1,InHand=-1,Confirm=0,BlockKeys=0;
 float Pulse=0,Noise=0;
 double Distance=15;
 FString Notice;
 void Reset();
 void Equip(int Id);
 bool Blocked(FKey Key)const;
 void Release(APlayerController& PC);
 void Fence(AField& F,APlayerController& PC);
 bool TryOpen(AField& F,APlayerController& PC);
 void Configure(AField& F,APlayerController& PC,int Id);
 void Input(AField& F,APlayerController& PC,float Dt,bool Accept);
 void Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const;
private:
 void Enter(AField& F,APlayerController& PC,int Id);
 void Leave(AField& F,APlayerController& PC);
 void Commit(AField& F,APlayerController& PC,int Id);
 void Edit(AField& F,APlayerController& PC,bool Accept);
};
