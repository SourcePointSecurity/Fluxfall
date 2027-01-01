#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "VocationRules.h"

class UCanvas;
class UTexture2D;
class AField;
class APlayerController;
class AFluxHUD;

struct FClassDesk
{
 enum class EPrompt:uint8 {None,Discard,Clear,Path,Refund,Extend};
 EPrompt Prompt=EPrompt::None;
 int32 Id=0,Index=0,Stick=0;
 int64 Draft=0,Original=0,Proposal=0;
 int32 Pins=0,OriginalPins=0;
 int32 FormPick=-1;
 bool Compare=false,WatchHeld=false;
 // Defer a solo button until release so either order of a preview chord
 // is safe even when the controller reports its two halves a frame apart.
 struct FWatch {int32 Path=INDEX_NONE,Single=INDEX_NONE;bool Tap=false,Held=false,Blocked=false;};
 int32 WatchButton=INDEX_NONE,WatchContext=INDEX_NONE;
 float WatchSince=0;
 void ClearWatch(){WatchHeld=false;WatchSince=0;WatchButton=WatchContext=INDEX_NONE;}
 FWatch ReadWatch(APlayerController& PC,bool Available,int32 Context,float Now);
 FString Milestone(const AField& F)const;
 void ShowSignature(AField& F);
 int PreviewForm(int Col)const{
  return FormPick>=0&&Index%3==Col?FormPick:FluxClasses::Shape(Pins,Col);
 }
 void Show(AField& F,int Col,int Mode);
 void ShowSkill(AField& F,int N);
 int SeenNode()const{
  if(!Compare||Index<FluxClasses::Nodes)return Index;
  const int Slot=Index%FluxClasses::Cols;
  const int Step=FluxClasses::Echo(Draft,Slot);
  return Step<0?Index:FluxClasses::Nodes+Step*FluxClasses::Cols+Slot;
 }
 // VocationCastTrial records first casts with the full branch loan.
 static int RecordedRank(int N){
  return FluxClasses::Rank(FluxClasses::Plan(N%3,FluxClasses::Budget),N);
 }
 int SeenRank(int N)const{
  const int Own=FluxClasses::Rank(Draft,N);
  return Own>0&&Own<FluxClasses::Caps[N/3]&&!Compare?Own+1:FMath::Max(1,Own);
 }
 bool Dirty()const{return Draft!=Original||Pins!=OriginalPins;}
 void Revise(int64 Build){
  Draft=Build;Pins=FluxClasses::CleanFocus(Draft,Pins);
 }
 bool Active=false,Editing=false,PriorMenu=false,Armed=false,Equipment=false;
 int32 EarnedId=-1;
 float EarnedUntil=0;
 void Promotion(AField& F);
 float NextStep=0;
 TStrongObjectPtr<UTexture2D> Marks;
 TStrongObjectPtr<UTexture2D> Glyphs,Actions;
 TStrongObjectPtr<UTexture2D> SeaMarks,SeaGlyphs;
 void LoadEffects();
 FString Notice;
 void Open(AField& F);
 void Select(AField& F,int32 Class);
 void Close(AField& F,APlayerController& PC);
 void Apply(AField& F,APlayerController& PC);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD& H,AField& F,UCanvas& Canvas);
 FString Cost(const AField& F)const;
 static int32 Move(int32 Current,int32 Wide,int32 Total,int32 X,int32 Y);
};
