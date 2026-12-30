#pragma once
#include "SpellEvolutionSwitch.h"
#if FLUX_SPELL_EVOLUTIONS
#include "CoreMinimal.h"
#include "SpellEvolutionPatterns.h"
#include "SpellEvolutionDesk.h"

class AActor;
class AField;
class AFluxHUD;
class APlayerController;
class UFluxSave;
class UCanvas;
struct FHostile;
namespace SpellEvo
{
 struct FSketch;
 struct FSeed
 {
  FStamp Ticket;
  FVector Bearing=FVector::ForwardVector;
  unsigned Generation=0;
 };
 struct FPlot
 {
  FVector Center=FVector::ZeroVector;
  FVector Ahead=FVector::ForwardVector,Right=FVector::RightVector;
  double Floor=0;
  FPoint Local(const FVector& World)const{
   const auto Delta=World-Center;
   return {Delta|Ahead,Delta|Right};
  }
  FVector World(FPoint Point,double Height)const{
   return Center+Ahead*Point.X+Right*Point.Y+FVector::UpVector*(Height+Floor);
  }
 };
 struct FPass
 {
  FTimer Action;
  FPlot Place;
  FTally Result;
  TWeakObjectPtr<AActor> Source,Seen[MaxContacts]{};
  float Power=0;
  bool Finished=false;
  bool Used(AActor* Actor)const{
   for(const auto& Key:Seen)if(Key.Get()==Actor)return true;
   return false;
  }
 };
}

// Runtime state belongs to FArcCombat and is discarded on a sector reset.
// Only one packed choice in each FFluxSpellRecord is persisted.
struct FSpellEvolution
{
 static constexpr int MaxPasses=5;
 SpellEvo::FDraft Desk;
 SpellEvo::FLatch OpenStick;
 TWeakObjectPtr<UFluxSave> Owner,Reader;
 TSharedPtr<SpellEvo::FSketch> Sketch;
 TArray<SpellEvo::FPass,TInlineAllocator<MaxPasses>> Passes;
 SpellEvo::FLink Link;
 SpellEvo::FPlot Ring;
 FString Notice,Receipt;
 int Hero=-1,Wave=-1,Left=-1,Right=-1,LeftCode=0,RightCode=0;
 int Started=0,Fired=0,Linked=0,Contacts=0,LinkHits=0,Awards=0,Steps=0,Painted=0,Blocked=0;
 unsigned Generation=1,Issued=0;
 float DamageDone=0,NoteTime=0;
 bool Resolving=false,Training=false;
 bool Pending()const{return !Passes.IsEmpty();}
 bool IsCurrent(const AField& F)const;
 bool Playing(const AField& F)const;
 bool Target(const AField& F,const FHostile& B)const;
 SpellEvo::FSeed Pay(AField& F,int Id,float Power,FVector Direction);
 void Touch(AField& F,SpellEvo::FSeed& Seed,TWeakObjectPtr<AActor> Actor,FVector Contact);
 void Tick(AField& F,float Dt);
 void Post(AField& F);
 void Cancel();
 void Release();
 void Hide();
 bool Input(AField& F,APlayerController& PC,bool Accept,bool Back);
 void Draw(AFluxHUD& H,const AField& F,UCanvas& C)const;
 void Button(AFluxHUD& H,const AField& F,UCanvas& C,int School)const;
 FString Cue(const AField& F)const;
private:
 void Queue(AField& F,SpellEvo::FPlan Plan,float Power,const SpellEvo::FPlot& Plot,
            TWeakObjectPtr<AActor> Actor,bool Reply,double Span);
 void Sweep(AField& F,SpellEvo::FPass& Pass,int Step);
 void Finish(AField& F,SpellEvo::FPass& Pass);
};
#endif
