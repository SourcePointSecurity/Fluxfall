#pragma once
#include "CoreMinimal.h"
#include "InlayHeart.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UProceduralMeshComponent;
struct FHostile;

struct FInlayViewer
{
 TWeakObjectPtr<UProceduralMeshComponent> Piece;
 int Id=-1;
 bool Viewing=false,Turned=false,Released=false,Dragging=false;
 bool WallSeen=false,GunHidden=false;
 float PreviousFOV=94,Light=0,Flash=0;
 FVector LightAt=FVector::ZeroVector,WallScale=FVector::OneVector;
 float Spin=0,Yaw=0,Tilt=0;
 bool Start(AField& F,int Selected);
 void Step(AField& F,APlayerController& PC,float Dt);
 void Stop(AField& F);
};

struct FInlay
{
 // The tray owns no plates, inventory objects or mutable mesh assets.
 Filigree::FPointer Cursor;
 Filigree::FChange Change;
 Filigree::FTrigger Entry;
 FInlayViewer Viewer;
 bool Active=false,Redo=false;
 FString Reward,Notice;
 int NoticeId=-1;
 float NoticeTime=0;
 bool Input(AField& F,APlayerController& PC,bool Accept,float Dt);
 void Close(AField& F);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
 static FLinearColor Tint(int Set);
 static const TCHAR* Name(int Set);
 static FString Item(int Id);
 static FString Summary(int Code);
 static const TCHAR* SocketName(int Slot);
 static bool Portrait(AFluxHUD& H,int Id,float X,float Y,float Side,bool Bright,int& Budget);

 Filigree::FBeat Beat;
 void Reset(AField& F);
 int Settle(AField& F,int FirstAward=INDEX_NONE);
 void Bind(AField& F);
 void Tick(AField& F,float Dt);
 void BeginReload(AField& F);
 void Reload(AField& F,int Filled);
 void Wound(AField& F,float Loss);
 void Dash(AField& F);
 void Cast(AField& F,int School);
 uint32 Ticket(const AField& F)const;
 void Hit(AField& F,FHostile& B,uint32 Stamp,bool Crit);
 FString Status(const AField& F)const;
#if !UE_BUILD_SHIPPING
 struct FTrace { int Fired[6]={},Locked=0,Pulses=0,Hits=0,Hushed=0,Rounds=0;float Heat=0; } Trace;
#endif
private:
 bool Live(const AField& F)const;
 void Cue(AField& F,int Set,const FString& What,FVector Where);
 void Burn(AField& F);
 void Quiet(AField& F);
 bool FromReload=false;
 float Brief=0,Chime=0;
 FString Feedback,Follow;
 float PrizeTime=0;
 struct FCinderField
 {
  TWeakObjectPtr<AActor> Direct;
  FVector Center=FVector::ZeroVector;
  int MaxHits=0,Left=0,Id=-1;
  float Strength=0,Next=0;
 } Embers;
 int Hush=0;
};
