#pragma once
#include "CoreMinimal.h"
#include "Rehearsal.h"
#include "RangeHouseRules.h"
#include "SightlineRules.h"
#include "SpellGarden.h"
#include "ClassLabRules.h"
class AField;
class APlayerController;
class UCanvas;
class AFluxHUD;
class UFluxSave;

struct FProofScore
{
 double Limit=10.;
 double Elapsed=0,Damage=0,Burst=0,Spells=0;
 int32 Shots=0,Hits=0,Crits=0,Casts=0;
 bool Started=false,Done=false,Interrupted=false;
 bool Live()const{return Started&&!Done&&!Interrupted&&Elapsed<Limit;}
 void Round(){if(Live())++Shots;}
 void Contact(bool Critical){
  if(!Live()||Hits>=Shots)return;
  ++Hits;if(Critical)++Crits;
 }
 void Hit(float Amount,bool Spell){
  if(!Live()||Amount<=0||!FMath::IsFinite(Amount))return;
  Damage+=Amount;
  if(Elapsed<1.)Burst+=Amount;
  if(Spell)Spells+=Amount;
 }
 double Rate()const{return Damage/Limit;}
 double DisplayRate()const{return FMath::RoundToDouble(Rate()*10.)/10.;}
 FString RateLabel()const{
  const double D=DisplayRate();
  return D>=1.e9?FString::Printf(TEXT("%.2fB"),D/1.e9):D>=1.e6?FString::Printf(TEXT("%.2fM"),D/1.e6):
   D>=10000.?FString::Printf(TEXT("%.1fk"),D/1000.):FString::Printf(TEXT("%.1f"),D);
 }
 double Accuracy()const{return Shots?100.*Hits/Shots:0.;}
 void Step(float Dt){
  if(!Live())return;
  Elapsed+=double(Dt);
  // Quantized simulation ticks can land a few microseconds before an exact boundary.
  if(FMath::Abs(Elapsed-1.)<.00001)Elapsed=1.;
  if(Elapsed>=Limit-.00001)Elapsed=Limit;
 }
};

struct FProofSetup
{
 int32 Lane=0,Distance=1,Wing=0;
 int32 Meters()const{return Lane==RangeHouse::Close?2:Distance==0?6:Distance==1?14:28;}
 const TCHAR* Name()const;
 const TCHAR* Tip()const;
 FVector Location(int32 I,double Time)const;
 int32 Count()const{return RangeHouse::Count(Lane);}
 bool Drill()const{return RangeHouse::Drill(Lane);}
 bool Same(const FProofSetup& Other)const{return Wing==Other.Wing&&Lane==Other.Lane&&Meters()==Other.Meters();}
};
struct FProofResult
{
 FProofSetup Setup;
 FProofScore Score;
 RangeHouse::FTrack Marks;
 int32 Gun=INDEX_NONE,Hero=0;
 FString Book;
};
struct FClassLabSample
{
 FProofScore Score;
 FluxClassLab::FFeedback Feedback;
 FluxClasses::Code Tree=0;
 int32 Focus=0;
 int32 Role=0,Hero=0,Pattern=0,Grade=1,Points=0,Branch=0;
 bool Loan=false;
};
struct FClassLabSession
{
 bool Active=false,Editing=false;
 FluxClassLab::FDesk Desk;
 FluxClassLab::FCard Running;
 FluxClassLab::FRun Round;
 FClassLabSample Results[2];
};
struct FProofRoom
{
 bool Picker=false,Loan=true,Active=false,Leaving=false,Console=false,Built=false,Pending=false;
 bool MouseLatch=false,SpellContact=false,TitleLatch=false,FromHome=false,StickArmed=false,WingHeld=true;
 float WingSince=-1.f;
 bool HomePending=false;
 int32 HomePage=0;
 TWeakObjectPtr<UFluxSave> Visitor;
 UFluxSave* SavedBuild(const AField& F)const;
 float Tune[8]={};
 FluxPad::FConfig SavedPad;
 int32 Slot=0,Preview=0;
 double LaneClock=0,NextHitCue=0;
 bool LastHitCritical=false;
 FRehearsal Exercise;
 FProofScore Current;
 FProofSetup Setup,Next;
 SpellGarden::FStand Garden;
 FClassLabSession Lab;
 FProofSetup Parked;
 FProofResult Runs[2];
 RangeHouse::FTrack Marks;
 BrassSign::FSign Signs[RangeHouse::MaxBots];
 int32 LastTarget=-1,Shown[RangeHouse::MaxBots]={};
 double MarkTime=-1,CueTime=0;
 bool Warned=false;
 FString Note;
 FRandomStream Spread;
 static UFluxSave* MakeLoan();
 void Enter(AField& F,bool UseLoan,bool Drills=false,UFluxSave* CopySlot=nullptr);
 void Leave(AField& F);
 bool GardenActive()const{return Active&&Loan&&Garden.Active&&!Leaving&&!Exercise.Enabled;}
 bool ClassLabActive()const{return Active&&Lab.Active&&!Leaving&&!Exercise.Enabled&&!Garden.Active;}
 bool PowersActive()const{return GardenActive()||ClassLabActive();}
 void ToggleClassLab(AField& F);
 void ClassLoad(AField& F,bool Desk);
 void ClassReadback(AField& F);
 void ClassLabView(AFluxHUD* HUD,AField& F,UCanvas* Canvas,bool Desk)const;
 void Plate(AField& F,int32 Target,float Amount,bool Crit);
 void Talent(unsigned Mask);
 void ClassFinish(AField& F);
 void ToggleGarden(AField& F);
 void PlantGarden(AField& F);
 void GardenView(AFluxHUD* HUD,AField& F,UCanvas* Canvas,bool Desk)const;
 void Build(AField& F);
 void Restart(AField& F);
 void Arm(AField& F);
 void Start(AField& F);
 void Edit(AField& F);
 void Complete(AField& F);
 void Tick(AField& F,float Dt);
 void Position(AField& F,float Dt);
 void PracticeTargets(AField& F,float Dt);
 void Mark(AField& F,int32 Index,bool Critical);
 void BrowseWeapon(const UFluxSave& P,int32 Models,int32 Variants);
 bool Input(AField& F,APlayerController& PC,bool Accept,bool SpellChord);
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 void DrawScore(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
};
