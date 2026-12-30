#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// Keep the player in the same room and run the normal production director.
// Clear individual front-line seats with Damage so actual reinforcement RNG,
// arrival spacing, squad reservations and telegraph budgets remain engaged.
void FluxMovementTrial(AField& F,float Before)
{
 struct FReview {
  int Checks=0,Cleared=0,Behind=0,Bearings=0,Air=0,Turned=0,Side=0,Hurt=0;
  int RearWinds=0,Recoveries=0,FrontWinds=0;
  float Next=7,Low=10,High=0,Peak=0,LastRear=-99,TurnAt=-1;
  uint32 RearKey=0;
  bool Done=false,JumpView=false,StepView=false,Start=false;
 };
 static FReview R;
 if(Before<=0)R={};
 if(R.Done)return;
 auto& P=*F.P;
 const auto& T=F.EnemyMotion;
 auto Finish=[&](bool OK,const TCHAR* Detail){
  F.TrialFail|=!OK;R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("Movement complete %s %s checks=%d spawned=%d flank=%d rear=%d front=%d jumps=%d dodges=%d landed=%d wind=%d back=%d turned=%d ranges=%.2f..%.2f peak=%.1f trials=%d age=%.3f"),
   OK?TEXT("PASS"):TEXT("FAIL"),Detail,R.Checks,T.Spawned,T.Flanks,T.Rear,T.Front,T.Leap,T.Slide,T.Land,
   R.FrontWinds,R.RearWinds,R.Turned,R.Low,R.High,R.Peak,T.Checks,F.Age);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* Detail){
  ++R.Checks;if(!OK)Finish(false,Detail);return OK;
 };
 const auto Args=FCommandLine::Get();
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.TrialFail&&!F.SaveFail&&!P.SaveRevision()&&F.Clock<32&&
   FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("FluxSiege")),TEXT("fixture")))return;
 if(!R.Start){
  if(F.Clock<.33f)return;
  P.Wave=3;P.JourneyId=0;F.Seed=P.CampaignSeed=757;
  F.Ready=true;F.Menu=false;F.Sector();R.Start=true;return;
 }
 if(!Check(T.Active&&F.Opening.Active&&!F.Practice&&!F.Dead,TEXT("active district")))return;
 if(F.HP<P.MaxHP())++R.Hurt;
 F.HP=P.MaxHP();
 auto Camera=[&](const FHostile& B){
  F.GetController()->SetControlRotation((B.At(96)-F.GetActorLocation()).Rotation());
 };
 auto Snap=[&](const TCHAR* File){
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(
   FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
 };
 int Choice=INDEX_NONE;
 double Closest=1.e10;
 for(int I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];const auto& U=B.Maneuver;
  if(!U.Enabled)continue;
  if(!Check(IsValid(B.Actor)&&!B.Pos.ContainsNaN()&&B.Scale>=.76f&&B.Scale<=1.54f&&B.Max>0,TEXT("live size")))return;
  if(U.Custom())continue;
  if(U.Grace>0||U.Busy()||U.Recovery>0){
   if(!Check(B.Wind<=0&&B.Dash<=0&&B.Readiness==0,TEXT("exclusive move, arrival or attack")))return;
  }
  R.Low=FMath::Min(R.Low,B.Scale);R.High=FMath::Max(R.High,B.Scale);
  if(B.Sight.Body.Air>1){
   ++R.Air;R.Peak=FMath::Max(R.Peak,B.Sight.Body.Air);
   if(!Check(!B.Flying()&&U.Busy()&&B.Lift>0&&B.Lift<=U.Apex+.01f&&F.Nav.Walkable(B.Pos),TEXT("air collision follows pose")))return;
   if(!R.JumpView&&B.Sight.Body.Air>.69f*U.Apex){R.JumpView=true;Camera(B);Snap(TEXT("Movement_Jump.png"));}
  }
  if(FMath::Abs(B.Sight.Body.Dodge)>.45f){
   ++R.Side;
   if(!R.StepView){R.StepView=true;Camera(B);Snap(TEXT("Movement_Dodge.png"));}
  }
  if(U.Recovery>0)++R.Recoveries;
  if(B.Wind>0){
   if(B.RearTell){++R.RearWinds;if(!Check(B.WindMax>=.90f,TEXT("rear telegraph")))return;}
   else ++R.FrontWinds;
  }
  if(U.Rear&&U.Grace>0){
   ++R.Behind;
   if(!Check(U.Approach>=2.5f,TEXT("flank warning")))return;
   if(U.Ticket!=R.RearKey){
    R.RearKey=U.Ticket;R.LastRear=F.Age;R.TurnAt=F.Age+.55f;
    Snap(TEXT("Movement_Approach.png"));
   }else if(R.TurnAt>0&&F.Age>=R.TurnAt){
    Camera(B);++R.Turned;R.TurnAt=-1;Snap(TEXT("Movement_Turn.png"));
   }
  }
  const auto D=FVector::Dist2D(F.GetActorLocation(),B.Pos);
  if(F.Age>=R.Next&&!U.Rear&&!B.Boss()&&!U.Busy()&&U.Grace<=0&&D<Closest){Closest=D;Choice=I;}
 }
 if(Choice>=0&&R.Cleared<9&&F.Left>0){
  ++R.Cleared;R.Next=F.Age+1.22f;
  F.Damage(Choice,F.Bots[Choice].Max*50.f);
 }
 if(F.Age>=22.f){
  if(!Check(R.High-R.Low>.12f&&R.FrontWinds>0&&R.Recoveries>0&&R.Air>3&&R.Peak>72&&R.Side>2&&T.Land>0&&T.Slide>0,TEXT("jump dodge land and shoot")))return;
  if(!Check(T.Flanks>0&&T.Front>0&&R.Cleared>3,TEXT("approach variety")))return;
  Finish(true,TEXT("district"));
 }
}
#endif

