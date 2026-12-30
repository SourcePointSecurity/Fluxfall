#pragma once
#include "CoreMinimal.h"
#include "BenchRules.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UFluxSave;
struct FBenchDesk;

// FF1 and FF2 describe choices only. Never transfer the owner's rolls, inventory,
// tiers, resources or gun. Every import is a preview on the receiving gun.
namespace FluxFitting
{
 FString Write(int64 Code);
 bool ReadCard(const FString& Line,int64& Out);
 struct FMatch {
  int64 Code=0;
  int Missing=0,Omitted=0,First=INDEX_NONE;
 };
 FMatch Match(const UFluxSave& P,int Gun,int64 Request);
}

struct FBenchCard
{
 bool Active=false,Confirm=false;
 int Cursor=0;
 int64 Code=0;
 FString Notice;
 void Open(int64 Draft);
 void Input(FBenchDesk& Desk,AField& F,APlayerController& PC,bool Accept,bool TrackButton);
 void Draw(const FBenchDesk& Desk,AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
};
