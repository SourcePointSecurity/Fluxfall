#pragma once
#include "CoreMinimal.h"
#include "RehearsalRules.h"
#include "RangeSign.h"
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
struct FHostile;

struct FRehearsal
{
 bool Enabled=false,Ready=false,Centered=false,VerticalReady=false,Aborted=false,ResumeAfterEdit=false;
 int Study=0,Side=0,Seen=-1,Course=0,BestSlot=-1;
 float LastLoss=0,Paint=0,Glow=0;
 Rehearsal::FTrack Run,Scores[2];
 Rehearsal::Judge::FRecord Records[Rehearsal::Judge::Courses];
 FVector ShiftOrigin=FVector::ZeroVector;
 BrassSign::FSign Signs[Rehearsal::Plates];
 bool Isolated(const AField& F)const;
 bool Input(AField& F,APlayerController& PC,bool Accept);
 void Arm(AField& F);
 void Start(AField& F);
 void Complete(AField& F);
 void Tick(AField& F,float Dt);
 void Draw(AFluxHUD& H,AField& F,UCanvas& C)const;
 void Score(AFluxHUD& H,AField& F,UCanvas& C)const;
 void Mark(AField& F,FHostile& B);
 float Damage(AField& F,int Index,float Power,bool Crit,bool Spell);
 void BreakCue(AField& F,int Index);
 void Contact(AField& F,int Index,bool Magic);
 static FVector Position(int Study,int Id,double Time,int Course=0);
};
