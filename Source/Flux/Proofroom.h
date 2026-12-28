#pragma once
#include "CoreMinimal.h"
#include "Rehearsal.h"
#include "SightlineRules.h"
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
 int32 Lane=0,Distance=1;
 int32 Meters()const{return Distance==0?6:Distance==1?14:28;}
 const TCHAR* Name()const;
 FVector Location(int32 I,double Time)const;
 int32 Count()const{return Lane<2?1:3;}
 bool Same(const FProofSetup& Other)const{return Lane==Other.Lane&&Distance==Other.Distance;}
};
struct FProofResult
{
 FProofSetup Setup;
 FProofScore Score;
 int32 Gun=INDEX_NONE,Hero=0;
 FString Book;
};
struct FProofRoom
{
 bool Picker=false,Loan=true,Active=false,Leaving=false,Console=false,Built=false,Pending=false;
 bool MouseLatch=false,SpellContact=false,TitleLatch=false;
 float Tune[8]={};
 FluxPad::FConfig SavedPad;
 int32 Slot=0,Preview=0;
 double LaneClock=0,NextHitCue=0;
 bool LastHitCritical=false;
 FRehearsal Exercise;
 FProofScore Current;
 FProofSetup Setup,Next;
 FProofResult Runs[2];
 FRandomStream Spread;
 void Enter(AField& F,bool UseLoan,bool Drills=false);
 void Leave(AField& F);
 void Build(AField& F);
 void Restart(AField& F);
 void Arm(AField& F);
 void Start(AField& F);
 void Edit(AField& F);
 void Complete(AField& F);
 void Tick(AField& F,float Dt);
 void Position(AField& F,float Dt);
 bool Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 void DrawScore(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
};
