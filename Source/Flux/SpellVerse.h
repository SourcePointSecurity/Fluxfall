#pragma once
#include "SpellVerseSwitch.h"
#if FLUX_SPELL_VERSES
#include "CoreMinimal.h"
#include "SpellVerseDesk.h"
#include "SpellVerseStage.h"

class AField;
class AFluxHUD;
class AActor;
class APlayerController;
class UCanvas;
class UFluxSave;
struct FFluxSpellStats;
struct FHostile;

namespace FluxVerses
{
 struct FSketch;
 struct FTicket {
  FTrack Track;
  TWeakObjectPtr<AActor> Target;
 };
 struct FHit {
  TWeakObjectPtr<AActor> Target;
  FEnemy Record;
 };
 struct FVoice {
  FTrack Track;
  TWeakObjectPtr<AActor> Target;
  TWeakObjectPtr<UFluxSave> Owner;
  TArray<FHit> Hits;
  int PickedAt=0,Stage=-1,Hero=-1,Slot=-1;
  bool Practice=false,Running=false;
  const FHit* Find(const AActor* Actor)const;
  bool Active()const{return Running&&Track.Active();}
 };
 FPlan Plan(const UFluxSave& P,int Id,int Form,int MK);
 FString Label(const UFluxSave& P,int Id);
 FString Perk(const UFluxSave& P,int Id,int N);
 FString Forecast(const UFluxSave& P,int Id);
}

struct FSpellVerse
{
 // Track history belongs to the arena. Keep the fixed eight records
 // out of AField's reflected layout and the combat reset stack frame.
 TArray<FluxVerses::FVoice> Voices;
 FSpellVerse(){Voices.SetNum(FluxVerses::Schools);}
 FluxVerses::FDesk Desk;
 TWeakObjectPtr<UFluxSave> Reader;
 TSharedPtr<FluxVerses::FSketch> Sketch;
 FString Notice;
 int Launches=0,Pulses=0,Contacts=0,Awards=0,Misses=0,Retired=0,Painted=0,Stops=0;
 double Raw=0;
 bool Pending()const;
 bool Prepare(AField& F,int School,FluxVerses::FTicket& Ticket);
 void Start(AField& F,const FluxVerses::FTicket& Ticket);
 void Tick(AField& F,float Dt);
 void Cancel(AField& F,int School);
 void Release();
 void Hide();
 void Post(AField& F);
 bool Input(AField& F,APlayerController& PC,bool Accept,bool Back);
 void Draw(AFluxHUD& H,const AField& F,UCanvas& C)const;
 void Button(AFluxHUD& H,const AField& F,UCanvas& C,int School)const;
private:
 bool Current(const AField& F,int School)const;
 FluxVerses::FSample Observe(AField& F,FluxVerses::FVoice& Voice);
 bool Pulse(AField& F,FluxVerses::FVoice& Voice,const FluxVerses::FMap& Hit);
};
#endif
