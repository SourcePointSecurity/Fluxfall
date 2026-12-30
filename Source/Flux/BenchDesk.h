#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Bench.h"
#include "BenchStudio.h"
#include "BenchShowroom.h"
#include "BenchCard.h"
#include "BenchTiming.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UTexture2D;
struct FFluxOffense;
struct FHostile;

namespace BenchText
{
 const TCHAR* Slot(int Id);
 const TCHAR* Grade(int Tier);
 const TCHAR* Event(BenchRules::EEvent Effect);
 const TCHAR* Axis(BenchRules::EAxis Id);
 FLinearColor Color(int Tier);
 FString Name(int Slot,int Item);
 const TCHAR* Token(int Id);
 FString TokenBonus(int Id,int Tier);
 FString TokenNote(const AField& F);
}

struct FBenchDesk
{
 enum class EPrompt:uint8 {None,Discard,Purchase,Clear,Write,Restore,Switch,Replace};
 bool Active=false,Armory=false,Plans=false,Ideas=false;
 int Idea=0;
 FBenchStudio Studio;
 FBenchShowroom Showroom;
 FBenchCard Card;
 int Gun=0,Slot=0,Item=0,Page=0;
 int64 Draft=0,Proposal=0;
 EPrompt Prompt=EPrompt::None;
 TStrongObjectPtr<UTexture2D> Atlas,Tokens,Mechanisms;
 TStrongObjectPtr<UFluxSave> Trial;
 FString Notice;
 void Enter(AField& F,APlayerController& PC,int GunId,bool Shelf);
 void Input(AField& F,APlayerController& PC,bool Accept,bool TrackButton=false);
 void End(AField& F,APlayerController& PC);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas);
 void Refresh(AField& F);
 void Apply(AField& F,int64 Code);
 void TogglePart(AField& F);
 void Ask(AField& F,EPrompt Action);
 void Confirm(AField& F,APlayerController& PC);
};

struct FBenchFX
{
 FPartFind Last;
 Keepsakes::FCharge Pendant;
 BenchTiming::FClock Timing;
 void Stamp(AField& F,FFluxOffense& Shot);
 void Reload(AField& F,int Missing);
 float Rate(const AField& F) const;
 float TokenHit(AField& F,FHostile& B,const FFluxOffense& Shot,bool Crit,bool Held,bool First);
 float Visible=0;
 float AidUntil=0,ImpactUntil=0,MessageUntil=0,CutUntil=0;
 int Links=0,Finds=0,Shots=0;
 int LastSlot=-1;
 void Tick(AField& F,float Dt);
 void Credit(AField& F,bool Major,bool Officer=false);
 void Status(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
 void Report(AField& F,int Sound);
 float Contact(AField& F,FHostile& B,const FFluxOffense& Shot,bool Crit,float Distance,int Ammo,bool InHands,bool& Paid);
};

