#pragma once
#include "CoreMinimal.h"
#include "BrandRules.h"
class UFluxSave;
class AActor;
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UTexture2D;
struct FHostile;

struct FBossBrands
{
 HuntBrand::FMeter Meter;
 TWeakObjectPtr<AActor> Previous,Emitter;
 FVector Origin=FVector::ZeroVector;
 uint32 Epoch=0;
 int32 Equipped=INDEX_NONE,Activations=0,Hits=0,Pending=0;
 int32 Viewing=INDEX_NONE,Selected=0;
 float ArcPower=0,Pulse=0,Flash=0,ToastUntil=0,NoticeUntil=0;
 bool Active=false,Neutral=false,Centered=false,Prior=false;
 FString Toast,Notice,Detail;
 static int32 Tier(const UFluxSave& P,int Kind);
 static int32 Worn(const UFluxSave& P,int Id);
 static const TCHAR* Name(int Kind);
 static FLinearColor Ink(int Kind);
 static UTexture2D* Picture(int Kind);
 static bool CanView(const AField& F);
 void Bind(const AField& F,bool NewRoom=false);
 bool Live(const AField& F)const;
 uint32 Stamp(const AField& F)const{return Live(F)?Epoch:0;}
 float Strike(AField& F,FHostile& B,int32 Id,uint32 Stamp,bool Crit);
 void Resolve(AField& F,float Dt);
 void Open(AField& F,APlayerController& PC,int32 Id);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD& H,const AField& F,UCanvas& C)const;
 void Combat(AFluxHUD& H,const AField& F,UCanvas& C)const;
private:
 void Leave(AField& F,APlayerController& PC);
 void Apply(AField& F,int Kind);
};
