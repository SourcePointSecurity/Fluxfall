#include "Field.h"
#include "BlastCue.h"
#if !UE_BUILD_SHIPPING
#include "Standard.h"
#include "Tactics.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Three scheduled waves on an isolated street. Freeze the sector director,
// run the actual charge/release, then route counters and drops through Damage.
void FluxStandardTrial(AField& F,float Previous)
{
 using namespace FluxStandards;
 struct FStudy {
  int Set=0,StepIndex=0,Checks=0,Views=0,Mask=0,Zones=0,Bolts=0,Hits=0;
  bool Ready=false,Done=false;
  float Running=0,Grace=0,FirstTell=0;
 };
 static FStudy R;
 if(Previous<=0)R={};
 if(R.Done)return;
 const TCHAR* Args=FCommandLine::Get();
 auto& P=*F.P;auto& M=F.EnemyMotion;
 const bool Shots=FParse::Param(Args,TEXT("FluxShots"));
 auto Finish=[&](bool OK,const TCHAR* What){
  F.TrialFail|=!OK;R.Done=true;
  if(!OK)UE_LOG(LogTemp,Error,TEXT("Captains FAIL %s set=%d step=%d t=%.2f mobs=%d heat=%d bolts=%d"),
    What,R.Set,R.StepIndex,R.Running,F.Bots.Num(),F.Zones.Num(),F.Bolts.Num());
  UE_LOG(LogTemp,Display,TEXT("Captains complete %s issued=%d signals=%d breaks=%d defeats=%d parts=%d armor=%d counters=%d checks=%d views=%d"),
    OK?TEXT("PASS"):TEXT("FAIL"),M.Officers,M.Signals,M.Broken,M.Defeated,F.BenchFX.Finds,F.Ward.Kit.Rolls,R.Hits,R.Checks,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Pass=[&](bool OK,const TCHAR* Why){++R.Checks;if(!OK)Finish(false,Why);return OK;};
 auto View=[&](const TCHAR* Key,int Which){
  if(!Shots)return;
  ++R.Views;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    FString::Printf(TEXT("Captain%d%s.png"),Which,Key),false,false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!Pass(PC&&F.Eye&&F.TrialMode&&F.Test&&!F.Automation&&FParse::Param(Args,TEXT("FluxSiege"))&&
   FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad"))&&!P.SaveRevision()&&
   F.Clock<38.f&&!F.TrialFail&&!F.SaveFail&&!F.Practice&&!F.Dead,TEXT("isolated profile")))return;
 F.Wait=.45f;F.Ready=true;F.Menu=false;
 if(F.Clock<.28f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
 if(!R.Ready){
  R.Ready=true;P.Wave=1;F.Seed=P.CampaignSeed=757;F.Sector();
  F.Wait=.45f;F.Opening.Active=false;F.Left=100;F.Spawn=999;
  F.BossPending=true;F.Age=5;F.ToastTime=0;F.Fire=F.Evade=F.Bind=0;F.HP=P.MaxHP();
  F.GetCharacterMovement()->StopMovementImmediately();F.GetCharacterMovement()->DisableMovement();
  if(!Pass(FluxStandards::Enabled(F)&&M.Officers==0,TEXT("admission conditions")))return;
  // A warning starts at most one second before contact. Check the
  // estimate against the real swept ring for close and distant players.
  {
   using namespace FluxTactics;
   if(!Pass(QuakeLead(3.1f,34)<0&&QuakeLead(.00001f,2766)<0&&QuakeLead(0,2700)<0&&
      QuakeLead(2.f,450)<0&&QuakeLead(3.87f,190)<0,TEXT("no out-of-range or stale warning")))return;
   for(int Rate:{20,30,60,120})for(int Cm=35;Cm<2766;Cm+=7){
    const float StepTime=1.f/Rate;
    bool Contact=false;float Lead=-1;
    for(int N=0;N<=4*Rate;++N){
     const float Left=3.1f-N*StepTime;
     if(QuakeTouches(Left,Left+StepTime,QuakeRadius(Left),Cm)){
      if(!Pass(Lead>=0&&Lead<=StepTime+.0001f,TEXT("arrival prediction matches actual contact")))return;
      Contact=true;break;
     }
     Lead=QuakeLead(Left,Cm);
    }
    if(!Pass(Contact,TEXT("complete wave crosses every announced radius")))return;
   }
  }
  // A spawn must have time for a full signal and cannot hurt someone
  // during entry grace. The forward opening is always within label range.
  for(auto K:{ERole::Pyre,ERole::Coil,ERole::Shelter})for(int C=0;C<=315;++C){
   const float G=C*.01f,Start=ArrivalDelay(K,G);
   if(!Pass(Start>=.21f&&Start+Warning(K)>=G+.1799f&&Warning(K)>=1.48f&&
        (G>1.28f||Start<=.22f),TEXT("entry grace and counter duration")))return;
  }
  if(!Pass(Bearing(.81f,2510,true)&&!Bearing(.61f,2510,true)&&!Bearing(1,2600,true)&&
    !Bearing(1,110,true)&&!Bearing(-1,750,true)&&!Bearing(.92f,2510)&&Bearing(.19f,1970),TEXT("readable range")))return;
  for(int Seed=0;Seed<37;++Seed)for(int Wave=1;Wave<300;Wave+=3)for(int Sw=0;Sw<2;++Sw){
   int Issued=0,Roles=0;
   for(int I=1;I<=15;++I){
    const auto RankId=Rank(Seed,Wave,I,Sw>0);
    if(RankId!=ERole::None){++Issued;Roles|=1<<int(RankId);}
    if(!Pass(Defense(Wave,I,Sw>0,false)<=1.241f&&Force(Wave,I,Sw>0)<=1.16f&&Rally(Wave,I,Sw>0)>.89f,TEXT("late wave ceilings")))return;
   }
   if(!Pass(Issued==(Sw?2:4)&&(Sw?FMath::CountBits(uint32(Roles))==2:Roles==14),TEXT("role rotation")))return;
  }
 }
 if(R.Set>=3){
  if(!Pass(R.Mask==14&&M.Officers==3&&M.Signals==4&&M.Broken==6&&M.Defeated==3&&R.Hits==6&&
         F.BenchFX.Finds==3&&F.Ward.Kit.Rolls==3,TEXT("full series rewards")))return;
  if(R.StepIndex<2){
   const FVector Here=F.GetActorLocation();
   const bool Close=R.StepIndex==1;
   if(!Close){
    F.ResetFX();F.Wait=0;F.ToastTime=0;
    F.Zone(Here+FVector(820,0,0),880,20,2.7f);
    auto& Edge=F.Zones.Last();
    Edge.Wave=true;
    if(!Pass(FluxContact::GroundPath(&F,Edge.Pos,Here),TEXT("open street quake")))return;
    PC->SetControlRotation(FRotator(-17,0,0));
   }
   F.Wait=0;
   auto& Edge=F.Zones[0];
   Edge.Life=Close?2.23f:2.7f;
   Edge.Ring->SetWorldScale3D(FVector(FluxTactics::QuakeRadius(Edge.Life)/880,FluxTactics::QuakeRadius(Edge.Life)/880,1));
   const float Left=FluxTactics::QuakeLead(Edge.Life,FVector::Dist2D(Here,Edge.Pos));
   if(!Pass(Left>0&&Close==(Left<=FluxTactics::QuakeJump),TEXT("approach then jump cue")))return;
   if(Close){
    F.Zone(Here+FVector(110,50,0),230,12,.41f);
    auto& Blast=F.Zones.Last();
    Blast.Thunder=true;
    if(!Pass(FluxContact::BlastReaches(&F,Blast,Here)&&!FluxContact::BlastReaches(&F,Blast,Here+FVector(0,0,280))&&
       !FluxContact::BlastReaches(&F,Blast,Here+FVector(0,400,0)),TEXT("warning shares platform and radius rules")))return;
   }
   View(Close?TEXT("Jump"):TEXT("Approach"),0);
   ++R.StepIndex;return;
  }
  if(R.StepIndex==2){
   F.Wait=0;F.ClearHazards();
   F.AddBot(22);
   if(!Pass(!F.Bots.IsEmpty()&&F.Bots.Last().Type==22,TEXT("regent spawned")))return;
   auto& Regent=F.Bots.Last();
   const FVector Here=F.GetActorLocation();
   Regent.Pos=Regent.Prev=F.Nav.OnFloor(Here+FVector(820,0,0));
   Regent.Actor->SetActorLocationAndRotation(Regent.At(85),FRotator(0,180,0));
   Regent.HP=Regent.Max*.75f;Regent.Wind=0;
   F.Signature(Regent);
   if(!Pass(F.Zones.Num()==12,TEXT("two ranks before enrage")))return;
   Regent.HP=Regent.Max*.49f;
   F.Overload(Regent);
   if(!Pass(Regent.Enraged&&F.Zones.Num()==12,TEXT("enrage does not duplicate live ranks")))return;
   F.ClearHazards();Regent.Enraged=false;Regent.Wind=.39f;
   F.Overload(Regent);
   if(!Pass(F.Zones.IsEmpty()&&Regent.Wind==.39f,TEXT("phase change respects windup")))return;
   Regent.Pattern=0;Regent.Enraged=false;Regent.Wind=0;
   F.Overload(Regent);
   if(!Pass(Regent.Attack>=1.95f&&Regent.Pattern==1&&F.Zones.Num()==18,TEXT("three ranks on a clear street")))return;
   int Threats=0;
   for(const auto& Mark:F.Zones){
    if(!Pass(Mark.Royal&&Mark.BossStrike&&
        !FluxContact::BlastReaches(&F,Mark,Here+FVector(288,0,0)),TEXT("forward escape stays clear")))return;
    if(FluxContact::BlastReaches(&F,Mark,Here))++Threats;
   }
   if(!Pass(Threats==1,TEXT("royal guard has one immediate target")))return;
   const auto Front=FluxContact::BlastCue(F,Here);
   const auto Back=FluxContact::BlastCue(F,Here-FVector(350,0,0));
   if(!Pass(Front.Ranks&&Front.Step.X>280.&&Front.Life>1.3f&&Back.Ranks&&Back.Step.IsNearlyZero()&&
     Back.Life>Front.Life&&FluxContact::Crossing(F),TEXT("only the leading rank recommends advancing")))return;
   PC->SetControlRotation(FRotator(-13,0,0));
   View(TEXT("Royal"),0);++R.StepIndex;return;
  }
  if(R.StepIndex==3){
   F.Wait=0;F.ClearHazards();
   for(auto& O:F.Bots)if(IsValid(O.Actor))O.Actor->Destroy();
   F.Bots.Reset();F.Squad.Reset();F.Packs.Reset();F.Orders.Reset(F);
   F.AddBot(23);
   if(!Pass(F.Bots.Num()==1&&F.Bots.Last().Type==23,TEXT("Eclipse spawned")))return;
   auto& Mote=F.Bots.Last();const FVector Here=F.GetActorLocation();
   Mote.Pos=Mote.Prev=F.Nav.OnFloor(Here+FVector(1000,0,0));
   Mote.Actor->SetActorLocationAndRotation(Mote.At(85),FRotator(0,180,0));
   Mote.Wind=0;Mote.Attack=.9f;Mote.Pattern=0;Mote.Enraged=false;Mote.HP=Mote.Max*.8f;
   F.EnemyAttack(Mote);
   if(!Pass(F.Zones.Num()==7&&F.Bolts.Num()==7&&F.Zones.Last().Umbra&&F.Zones.Last().Seam.Y>300&&
     Mote.Pattern==1,TEXT("first crescent leaves the right exit")))return;
   const auto First=FluxContact::BlastCue(F,Here);
   if(!Pass(!First.Ranks&&First.Step.Y>300&&FMath::IsNearlyEqual(First.Life,1.86f),TEXT("HUD selects right gap")))return;
   const float Remaining=F.Zones.Last().Life;Mote.HP=Mote.Max*.49f;F.Overload(Mote);
   if(!Pass(Mote.Enraged&&Mote.Pattern==3&&F.Zones.Num()==7&&F.Bolts.Num()==7&&
     Mote.Attack+FluxTactics::Warning(23)>Remaining,TEXT("windup delays the second crescent")))return;
   F.ResetFX();F.Wait=0;F.EnemyAttack(Mote);
   if(!Pass(F.Zones.Num()==10&&F.Bolts.Num()==7&&F.Zones.Last().Umbra&&F.Zones.Last().Seam.Y<-300&&
     Mote.Pattern==4,TEXT("enraged spiral leaves the left exit")))return;
   const auto Alert=FluxContact::BlastCue(F,Here);
   if(!Pass(!Alert.Ranks&&Alert.Step.Y<-300&&FMath::IsNearlyEqual(Alert.Life,1.97f,.001f)&&
      FluxContact::Crossing(F),TEXT("HUD combines first inner detonation with the actual left exit")))return;
   for(const auto& Arc:F.Bolts){
    const FVector Flow=Arc.Velocity.GetSafeNormal2D();
    const FVector ToGap=(Here+F.Zones.Last().Seam-Arc.Pos).GetSafeNormal2D();
    if(!Pass((Flow|ToGap)<.96,TEXT("the chevrons point between actual bolts")))return;
   }
   PC->SetControlRotation(FRotator(-14,0,0));
   View(TEXT("Seam"),0);++R.StepIndex;return;
  }
  if(R.StepIndex==4){
   F.Wait=0;F.ClearHazards();
   const FVector Here=F.GetActorLocation();
   auto& Mote=F.Bots.Last();
   // Both sides of the spiral leave the full run clear, even in
   // the final phase. A target right on top of the player gets no arrow.
   for(int Phase:{0,1})for(int Range:{337,525,865,1000,2000,2600}){
    Mote.Pos=Mote.Prev=F.Nav.OnFloor(Here+FVector(Range,0,0));
    Mote.Pattern=Phase*3;Mote.Enraged=true;F.EnemyAttack(Mote);
    if(!Pass(F.Zones.Num()==10&&F.Bolts.Num()==7,TEXT("complete crescent")))return;
    const FVector Along(0,Phase?-1:1,0);
    for(int Cm=280;Cm<=800;Cm+=10){
     for(const auto& Mark:F.Zones)
      if(!Pass(FVector::Dist2D(Here+Along*double(Cm),Mark.Pos)>=Mark.Radius+25.,TEXT("exit clear of successive circles")))return;
    }
    const auto Alert=FluxContact::BlastCue(F,Here);
    if(Range<525){
     if(!Pass(Alert.Step.IsNearlyZero(),TEXT("no close range gap promise")))return;
    }else if(!Alert.Step.IsNearlyZero()){
     if(!Pass((Alert.Step|Along)>279.,TEXT("gap side matches omitted bolts")))return;
     for(const auto& Arc:F.Bolts){
      const FVector Flow=Arc.Velocity.GetSafeNormal2D();
      const FVector Target=Here+Alert.Step-Arc.Pos;
      if(!Pass((Target-Flow*(Target|Flow)).Size2D()>75.,TEXT("endpoint outside the live bolt radius")))return;
     }
    }
    F.ClearHazards();
   }
   // Find real cover in this seed. The fan must still fire in full,
   // but no HUD arrow may direct the player into a parked crate.
   bool Covered=false;
   for(int N=0;N<48&&!Covered;++N){
    const FVector Side=FVector(0,1,0).RotateAngleAxis(N*7.5,FVector::UpVector);
    for(int Cm=96;Cm<=3100;Cm+=64){
     const FVector Exit=F.Nav.OnFloor(Here+Side*(Cm+325.));
     if(F.Nav.Walkable(Exit))continue;
     const FVector Test=F.Nav.OnFloor(Here+Side*double(Cm))+FVector(0,0,88);
     if(!F.Nav.Walkable(Test))break;
     F.SetActorLocation(Test,false,nullptr,ETeleportType::TeleportPhysics);
     Mote.Pos=Mote.Prev=Test+FVector(Side.Y,-Side.X,0)*1000.;
     Mote.Pattern=0;Mote.Enraged=false;F.EnemyAttack(Mote);
     if(!Pass(F.Zones.Num()==7&&F.Bolts.Num()==7&&F.Zones.Last().Umbra&&F.Zones.Last().Seam.IsNearlyZero()&&
       FluxContact::BlastCue(F,Test).Step.IsNearlyZero(),
       TEXT("no arrow into cover")))return;
     F.SetActorLocation(Here,false,nullptr,ETeleportType::TeleportPhysics);
     Covered=true;break;
    }
   }
   if(!Pass(Covered,TEXT("tested against an occupied cell")))return;
   UE_LOG(LogTemp,Display,TEXT("Blast cues PASS patterns=12 blocked=1 early=1.97 close=hidden rear=neutral"));
  }
  Finish(true,TEXT("verified"));return;
 }
 const float Dt=FMath::Clamp(F.Clock-Previous,.001f,.05f);
 F.Age+=Dt;F.HP=P.MaxHP();
 TGuardValue<float> NoPause(F.Wait,0.f);
 if(!R.StepIndex){
  for(auto& O:F.Bots)if(IsValid(O.Actor))O.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.Packs.Reset();F.Orders.Reset(F);
  F.Opening.Siege.Round=R.Set==0?3:R.Set==1?6:8;
  R.Grace=R.Set==0?.89f:R.Set==1?1.28f:3.15f;
  for(int I=0;I<2;++I){
   F.AddBot(1);
   if(!Pass(F.Bots.Num()==I+1,TEXT("infantry seats")))return;
   auto& O=F.Bots[I];
   O.Prev=O.Pos=F.Nav.OnFloor(F.GetActorLocation()+FVector(I?685.:510.,I?216.:0.,0));
   O.Turn=(F.GetActorLocation()-O.Pos).Rotation().Yaw;
   O.Actor->SetActorLocationAndRotation(O.At(85),FRotator(0,O.Turn,0));
   O.Maneuver.Enabled=true;O.Maneuver.Grace=R.Grace;O.Maneuver.Rear=false;
   O.Stun=O.Wind=O.Dash=0;
   if(!Pass(!O.Maneuver.Standard&&!O.Maneuver.Custom(),TEXT("no change to reserved recruits")))return;
   const float Base=O.Max;
   Admit(F,O,-1);
   if(!Pass(I?!O.Maneuver.Standard:O.Maneuver.Standard.IsValid()&&O.Max>Base*3.35f,TEXT("one leader per wave")))return;
  }
  if(!Pass(M.Officers==R.Set+1,TEXT("admission cap")))return;
  R.StepIndex=1;R.Running=0;
 }
 if(!Pass(F.Bots.Num()==2&&F.Bots[0].Maneuver.Standard.IsValid(),TEXT("captain present")))return;
 auto& B=F.Bots[0];auto& S=*B.Maneuver.Standard;auto& Ally=F.Bots[1];
 R.Mask|=1<<int(S.Role);
 const auto Aim=(B.At(129)-F.Eye->GetComponentLocation()).Rotation();
 PC->SetControlRotation(Aim);F.ToastTime=0;
 if(FApp::CanEverRender())for(auto& Wing:S.Wing){
  if(!Pass(Wing.IsValid()&&Wing->GetNumSections()>0&&Wing->GetOwner()==B.Actor&&
     !Wing->GetComponentTransform().ContainsNaN()&&Wing->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("moving banner rig")))return;
 }
 R.Running+=Dt;
 B.Maneuver.Grace=FMath::Max(0.f,R.Grace-R.Running);
 if(!Pass(R.Running<12,TEXT("timely attack")))return;
 if(R.StepIndex==1){
  // A newly arrived leader cannot open an invisible cast behind the player.
  const float Hold=S.Delay;
  S.Delay=0;PC->SetControlRotation(FRotator(0,Aim.Yaw+180,0));Step(F,B,Dt);
  if(!Pass(!Charging(B)&&S.Casts==0,TEXT("fair rear arrival")))return;
  PC->SetControlRotation(Aim);
  B.Maneuver.Rear=true;Step(F,B,Dt);B.Maneuver.Rear=false;
  if(!Pass(!Charging(B)&&!S.Warnings,TEXT("rear grace survives turn")))return;
  S.Delay=Hold;R.StepIndex=2;
 }
 // Older projectiles and warnings still expire while this unit winds
 // up. Compare release against the live counts on this exact tick.
 R.Zones=F.Zones.Num();R.Bolts=F.Bolts.Num();
 Step(F,B,Dt);
 if(R.StepIndex==2&&Charging(B)){
  R.FirstTell=R.Running;
  if(!Pass(R.FirstTell>=.20f&&R.FirstTell<=ArrivalDelay(S.Role,R.Grace)+.06f&&
     S.Warnings==1&&S.Wind==Warning(S.Role)&&S.Aim.Equals(F.GetActorLocation(),.01),TEXT("visible cast window")))return;
  R.StepIndex=3;
 }else if(R.StepIndex==3&&S.Wind<.51f){
  if(FApp::CanEverRender()&&!Pass(S.Wing[1]->GetRelativeLocation().Z>55,TEXT("charge animates banner")))return;
  View(TEXT("Tell"),int(S.Role));R.StepIndex=4;
 }else if(R.StepIndex==4&&S.Casts){
  if(!Pass(R.Running>R.Grace+.16f&&R.Running-R.FirstTell>=Warning(S.Role)-.001f&&
     S.Casts==1&&S.Warnings==1&&!S.Cancelled,TEXT("no early shot")))return;
  const bool Pyre=S.Role==ERole::Pyre,Coil=S.Role==ERole::Coil;
  if(!Pass(F.Zones.Num()-R.Zones==(Pyre?3:0)&&F.Bolts.Num()-R.Bolts==(Coil?5:0)&&
     (Ally.Maneuver.ShelteredUntil>F.Age)==(S.Role==ERole::Shelter),TEXT("cast payload")))return;
  if(!Pass(Hit(F,Ally,100,true)==100&&FMath::IsNearlyEqual(Hit(F,Ally,100,false),Pyre||Coil?100.f:72.f),TEXT("pierce shelter")))return;
  if(!Pass(B.Maneuver.ShelteredUntil<=F.Age,TEXT("no self cover when sharing the Ward")))return;
  View(TEXT("Signal"),int(S.Role));R.StepIndex=5;
  if(S.Role==ERole::Shelter){
   Ally.Maneuver.Enabled=false;
   B.Stun=B.Wind=B.Dash=0;S.Delay=0;R.StepIndex=7;
  }
 }else if(R.StepIndex==7){
  if(!Pass(S.Warnings==2,TEXT("a lone Ward signals")))return;
  if(S.Casts==2){
   if(!Pass(B.Maneuver.ShelteredUntil>F.Age+4.19f&&Hit(F,B,100,false)==72.f&&Hit(F,B,100,true)==100.f,
       TEXT("critical shot pierces the solo ward")))return;
   R.StepIndex=8;View(TEXT("Guard"),int(S.Role));
  }
 }else if(R.StepIndex==8){
  if(B.Maneuver.ShelteredUntil<=F.Age){
   if(!Pass(Hit(F,B,100,false)==100.f,TEXT("solo ward expires")))return;
   Ally.Maneuver.Enabled=true;R.StepIndex=5;
  }
 }else if(R.StepIndex>=5){
  const int Releases=S.Role==ERole::Shelter?2:1;
  const bool Element=R.StepIndex==5;
  B.Stun=0;B.Wind=B.Dash=0;S.Delay=0;S.Open=0;
  Step(F,B,Dt);
  if(!Pass(Charging(B),TEXT("second cast")))return;
  if(Element){
   if(S.Role==ERole::Pyre)B.ChilledUntil=F.Age+.1f;
   if(S.Role==ERole::Coil)B.Burn=.1f;
   if(S.Role==ERole::Shelter)B.ArcUntil=F.Age+.1f;
  }
  const float Before=B.HP;
  F.Damage(0,1.f,!Element);
  if(!Pass(B.HP<Before&&S.Casts==Releases&&!Charging(B)&&S.Open>2.7f&&S.Delay>4.7f&&B.Stun>0&&
    Hit(F,B,100.f,false)>130.f,TEXT("interrupt opens vulnerability")))return;
  ++R.Hits;B.ChilledUntil=B.Burn=B.ArcUntil=0;
  if(Element){++R.StepIndex;return;}
  if(!Pass(S.Warnings==Releases+2&&S.Casts==Releases&&S.Breaks==2&&!S.Cancelled,TEXT("all signals accounted for")))return;
  const int Kills=P.Kills,Parts=F.BenchFX.Finds,Plates=F.Ward.Kit.Rolls;
  F.Damage(0,999999.f);
  if(!Pass(P.Kills==Kills+1&&F.Bots.Num()==1&&F.BenchFX.Finds==Parts+1&&F.Ward.Kit.Rolls==Plates+1,
       TEXT("defeat awards one part and one armor roll")))return;
  ++R.Set;R.StepIndex=0;
 }
}
#endif
