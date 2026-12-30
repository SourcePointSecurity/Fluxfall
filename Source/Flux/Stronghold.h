#pragma once
#include "CoreMinimal.h"
#include "StrongholdRules.h"
#include "IsleRun.h"
#include "ThreadGate.h"
#include "ReserveRules.h"
#include "Wayfinder.h"
#include "Wake.h"
#include "CaravanGuide.h"
#include "ConfluenceCard.h"
#include "Encore.h"
#include "Crownfall.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;
struct FHostile;

struct FStronghold
{
 bool Mode(const AField& F)const;
 void Bind(AField& F);
 bool Choosing(const AField& F)const;
 bool Input(AField& F,APlayerController& PC,float Dt);
 void Contact(AField& F,const FHostile& Enemy,float& Amount,bool Crit);
 void Spell(AField& F);
 void ManualNova(const AField& F);
 FString EncorePrompt(const AField& F)const;
 float Health()const;
 void Finish(AField& F);

 FString Title(const AField& F)const;
 FString Aim(const AField& F)const;
 FString Brief(const AField& F)const;
 FString Hint(const AField& F)const;
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;

 ThreadGate::FSite Arch;
 FWayfinder Routes;
 FCaravanGuide Hunts;
 FConfluenceCard BonusCard;
 FWake Wake;
 Driftbound::FPlan Plan;
 Driftbound::FChallenge Progress;
 WardenEncore::FWindow Encore;
 Crownfall::FRun Crown;
 ReserveStudy::FHand Reserve;
 FString Receipt,ReserveReceipt,CrestReceipt;
 int32 Room=0,Lane=1,Find=-1,Chosen=-1,Repeat=0;
 bool Pending=false,Fresh=false,Neutral=false,StickReady=false;
 float RepeatTime=0;
 int32 Target(const UFluxSave& P,int32 Route)const;
 int32 Boss(int32 Route)const;
 int32 Objective(const UFluxSave& P)const;
private:
 friend struct FBossPact;
 friend struct BrassIsles::FRun;
 // Preview cache only. Bind clears this on every sector or profile change.
 mutable int PreviewLevel=-1,PreviewOwned=-1,PreviewFind=-1;
 friend struct FWayfinder;
 friend struct FLightkeeper;
 friend struct FEstuaryTravel;
 friend struct FOperaTravel;
 friend struct FPassageTravel;
 friend struct FRedoubt;
 friend struct FSummit;
 friend struct FDungeonTrail;
 friend struct FVigil;
 friend struct FZenith;
 bool Live(const AField& F)const;
 bool RegularWarden(const AField& F)const;
 void PrimeEncore(const AField& F,WardenEncore::EAction Action,bool OpenedByThisCast);
 void Mark(AField& F);
 void Leave(AField& F,APlayerController& PC);
};
