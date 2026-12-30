#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "FieldMotion.h"
#include "Blindside.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "UnrealClient.h"

extern void FluxArrivalProbe(AField& F,FHostile& B,uint32 Key);

void FluxArrivalTrial(AField& F,float Before)
{
 struct FRun {
  int Checks=0,Samples=0,Rear=0,Front=0,Port=0,Starboard=0,Suppressed=0,Guard=0;
  uint32 Ticket=0;
  float First=-1,Attack=0,Span=0,Travel=0,Last=0;
  bool Ready=false,Done=false,Warned=false,Turned=false,Released=false,Closed=false;
 };
 static FRun R;
 if(Before<=0)R={};
 if(R.Done)return;
 const auto Args=FCommandLine::Get();
 auto& G=F.EnemyMotion;auto& P=*F.P;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto End=[&](bool OK,const TCHAR* Reason){
  F.TrialFail|=!OK;R.Done=true;
  if(!OK){UE_LOG(LogTemp,Error,TEXT("Arrivals FAIL %s ticket=%u elapsed=%.2f age=%.2f direction=%d"),Reason,R.Ticket,R.Travel,F.Age,G.Rear);}
  UE_LOG(LogTemp,Display,TEXT("Arrivals complete %s samples=%d blocked=%d front=%d left=%d right=%d rear=%d turned=%d released=%d grace=%.2f first=%.2f telegraph=%.2f checks=%d"),
   OK?TEXT("PASS"):TEXT("FAIL"),R.Samples,R.Suppressed,R.Front,R.Port,R.Starboard,R.Rear,int(R.Turned),int(R.Released),
   R.Span,R.First,R.Attack,R.Checks);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Pass,const TCHAR* Why){++R.Checks;if(!Pass)End(false,Why);return Pass;};
 auto Snap=[&](const TCHAR* Name){
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(
   FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 if(!Check(F.Test&&F.TrialMode&&PC&&F.Eye&&!F.Automation&&!F.TrialFail&&!F.Practice&&!F.SaveFail&&!P.SaveRevision()&&
  FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("FluxSiege"))&&F.Clock<20.f,TEXT("isolated trial")))return;
 F.Ready=true;F.Menu=false;F.Wait=.42f;
 if(F.Clock<.31f)return;
 if(!R.Ready){
  R.Ready=true;
  P.Wave=3;P.JourneyId=0;F.Seed=P.CampaignSeed=757;
  F.Sector();F.Wait=.42f;
  for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
  F.Left=100;F.Spawn=999;F.Opening.Active=false;F.HasBoss=F.BossPending=false;
  F.Evade=F.Shield=F.Anomaly=0;F.ToastTime=0;F.SinceHit=5;F.HP=P.MaxHP();
  if(!Check(G.Active,TEXT("production director")))return;
  // Establish a clear and safe probe lane at the player's back. The chosen
  // arrival ticket is taken from ordinary in-game placement results below.
  F.Age=12.f;PC->SetControlRotation(FRotator(0,180,0));
  const auto Here=F.GetActorLocation();
  const auto Facing=F.GetControlRotation().Vector();
  const auto Front=F.Nav.OnFloor(Here+Facing*2380.);
  F.Nav.Update(Here);
  auto Probe=[&](FHostile& Sample,int Case,uint32 Key){
   F.HP=Case==1?P.MaxHP()*.25f:float(P.MaxHP());
   F.SinceHit=Case==2?.5f:5.f;
   F.Age=Case==3?4.f:12.f;
   G={};G.Active=true;
   if(Case==4)G.LastRear=F.Age-.35f;
   Sample.Pos=Sample.Prev=Front;Sample.Scale=1;Sample.Type=1;Sample.HP=Sample.Max=80;
   FluxArrivalProbe(F,Sample,Key);
  };
  for(int I=0;I<240;++I){
   const auto Ticket=LineMotion::Ticket(757,3,2,I,1);
   FHostile Sample;Probe(Sample,0,Ticket);
   const auto Range=FVector::Dist2D(Here,Sample.Pos);
   const double Bearing=(Sample.Pos-Here).GetSafeNormal2D()|Facing;
   if(!Check(Range>1760&&Range<3930&&Sample.Maneuver.Grace>=.8f&&Sample.Attack>=Sample.Maneuver.Grace&&
      F.Nav.Walkable(Sample.Pos)&&F.Nav.Connected(Sample.Pos),TEXT("safe destination")))return;
   ++R.Samples;R.Front+=G.Front;R.Port+=G.Left;R.Starboard+=G.Right;
   if(Sample.Maneuver.Rear){
    ++R.Rear;
    if(!Check(Bearing<-.37&&Range>=2200.&&Sample.Maneuver.Grace>=2.5f,TEXT("rear approach safety")))return;
    const bool Clear=!F.GetWorld()->LineTraceTestByChannel(Here,Sample.At(110),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
    if(!R.Ticket&&Clear&&Bearing<-.79)R.Ticket=Ticket;
    for(int Case=1;Case<=4;++Case){
     FHostile Protected;Probe(Protected,Case,Ticket);
     if(!Check(!Protected.Maneuver.Rear,TEXT("low health, recent hit, early sector or cooldown")))return;
     ++R.Suppressed;
    }
   }
  }
  if(!Check(R.Rear>=4&&R.Front>15&&R.Port>15&&R.Starboard>15&&R.Ticket,TEXT("four bearings and usable rear lane")))return;
  F.Age=0;F.HP=P.MaxHP();F.SinceHit=5;G={};G.Active=true;
  F.AddBot(1);
  if(!Check(F.Bots.Num()==1&&F.Bots[0].Maneuver.Enabled,TEXT("ordinary gunner")))return;
  FHostile Pending=F.Bots[0];F.Bots.Reset();
  Probe(Pending,0,R.Ticket);
  if(!Check(Pending.Maneuver.Rear,TEXT("replay ticket")))return;
  F.Doorways.Arrived(F,Pending);
  F.Anim(Pending,0,0);F.Bots.Add(MoveTemp(Pending));
  R.Span=F.Bots[0].Maneuver.Grace;
 }
 const float Dt=FMath::Clamp(F.Clock-Before,.001f,.05f);
 F.Age+=Dt;R.Travel+=Dt;F.SinceHit+=Dt;
 F.UpdateEnemies(Dt);
 if(!Check(F.Bots.Num()==1,TEXT("one shooter")))return;
 const auto& B=F.Bots[0];const auto& U=B.Maneuver;
 const double Dot=F.GetControlRotation().Vector()|(B.Pos-F.GetActorLocation()).GetSafeNormal2D();
 if(U.Grace>0){
  if(!Check(U.Rear&&Dot<0&&B.Wind<=0&&B.Readiness==0&&B.Pattern==0&&F.Bolts.Num()==0&&F.HP==P.MaxHP(),TEXT("approach does no damage")))return;
  ++R.Guard;
  if(!R.Warned&&U.Grace<=1.48f){R.Warned=true;Snap(TEXT("ArrivalNotice"));}
 }
 if(B.Wind>0&&!R.Turned){
  if(!Check(B.RearTell&&B.WindMax>=.90f&&Blindside::Progress(true,Dot,B.Wind,B.WindMax,B.Stun)>=0,TEXT("wind is advertised")))return;
  if(R.First<0){R.First=R.Travel;R.Attack=B.WindMax;Snap(TEXT("ArrivalWarning"));}
  if(R.Travel-R.First>.36f){
   PC->SetControlRotation((B.At(116)-F.Eye->GetComponentLocation()).Rotation());R.Turned=true;
   Snap(TEXT("ArrivalTurn"));
  }
 }else if(R.Turned&&B.Wind>0){
  if(!Check(Blindside::Progress(B.RearTell,Dot,B.Wind,B.WindMax,B.Stun)<0,TEXT("indicator retires when facing shooter")))return;
 }
 if(B.Pattern>0&&!R.Released){R.Released=true;R.Last=R.Travel;Snap(TEXT("ArrivalShot"));}
 if(R.Released&&R.Travel>R.Last+.17f){
  if(!Check(R.Turned&&R.Warned&&R.First>=R.Span-.02f&&R.Guard>=44&&R.Last>=R.First+.87f&&
    !B.RearTell&&B.Pattern==1,TEXT("one fair turn")))return;
  End(true,TEXT("verified"));return;
 }
 if(R.Travel>13.6f)End(false,TEXT("gunner failed to reacquire"));
}
#endif
