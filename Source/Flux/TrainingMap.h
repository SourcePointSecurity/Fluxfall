#pragma once
#include "TrainingMapSwitch.h"
#if FLUX_TRAINING_MAP
#include "CoreMinimal.h"
#include "TrainingMapRules.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;
struct FFluxTalentDesk;

namespace FluxTraining
{
 FGoal Goal(const UFluxSave& P);
 FIntVector SaveKey(FGoal Value);
 bool CanPin(const AField& F);
 FRow Read(const UFluxSave& P,EBoard Board,int Id,FGoal Pin);
 FString Subject(const UFluxSave& P,const FRow& Row);
 FString Label(const FRow& Row);
 FString Rank(const FRow& Row,int Value);
 FString Allowance(const FRow& Row);
 FString GoalText(const FRow& Row);
 FString Needed(const FRow& Row);
 FString Role(const UFluxSave& P,const FRow& Row);
 FString Earn(const UFluxSave& P,const FRow& Row);
 FString Link(const UFluxSave& P,const FRow& Row);
 FString Destination(const FRow& Row);
 const char* SpellHint(int Id,int Form);
 struct FKit {
  int Journey=0,Slot=0,Seed=0,ClassId=0,Base=0,Hero=0,Pet=0,Gun=0,Blade=0,Plate=0,Left=0,Right=0;
  bool Loan=false,Locked=false;
  FGoal Pin;
  static FKit Of(const UFluxSave& P);
  bool Same(const FKit& Other)const;
 };
}

// Allocated only while the map is open. No per-frame scan of the inventory,
// no UObject ownership of the save and no extra simulation history on AField.
struct FTrainingMap
{
 TWeakObjectPtr<UFluxSave> Reader;
 FluxTraining::FKit Kit;
 FluxTraining::FRow Rows[FluxTraining::MaxRows]{};
 FluxTraining::FOrder Order;
 FluxTraining::FGate Gate;
 int Count=0,PinRow=-1,Ready=0;
 FString Message;
 float Until=0;
 bool Warning=false,Direct=false;
 static bool Shortcut(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,bool Other);
 static bool Handle(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,bool Accept,bool Finish,float Dt);
 static void Badge(AFluxHUD& HUD,const AField& F,UCanvas& C);
 static void Invitation(AFluxHUD& HUD,const AField& F,UCanvas& C);
 static void Repair(UFluxSave& P);
 void Gather(const UFluxSave& P,FluxTraining::EPage Page=FluxTraining::EPage::Start,
             FluxTraining::FGoal Stay={});
 int Find(FluxTraining::EBoard Board,int Subject)const;
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
private:
 static void OpenMap(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,bool FromSkills);
 void Say(AField& F,const FString& What,bool Warn=false);
 void Close(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,bool Leave);
 void Visit(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,FluxTraining::FRow Row);
 void Input(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,float Dt);
};
#endif
