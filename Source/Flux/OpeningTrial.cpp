#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Real sector setup and normal player/AI ticks. The observer does not shoot,
// inject enemies, alter health, or move actors after a sector is built.
void FluxOpeningTrial(AField& F,float Previous)
{
 struct FReview
 {
  int32 Sample=-1,Observed=0,Guards=0,AtStart=0,AtThree=0,Peak=0,Worst=100,Perfect=0,Clear=0,NoShot=0,Centered=0;
  float Start=-5;
  bool Sampled=false,Later=false;
 };
 static FReview Run;
 if(Previous<=0)Run={};
 const float Elapsed=F.Clock-Run.Start;
 const bool Delayed=FParse::Param(FCommandLine::Get(),TEXT("FluxSiege"));
 auto& P=*F.P;
 auto Check=[&](bool Success,const TCHAR* Reason){
  if(Success)return;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("FluxOpening FAIL %s map=%d mode=%d seed=%d wave=%d time=%.3f placed=%d active=%d left=%d hp=%.1f"),
   Reason,Run.Sample,P.JourneyId,F.Seed,P.Wave,Elapsed,F.Opening.Placed,F.Bots.Num(),F.Left,F.HP);
 };
 if(!F.Test||!F.TrialMode||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||F.Clock>225.f){
  Check(false,TEXT("fixture guard"));FPlatformMisc::RequestExit(false);return;
 }
 if(Elapsed>=3.25f||(Run.Sample>=0&&F.HasBoss&&!Delayed&&Elapsed>=.8f)){
  ++Run.Sample;
  if(Run.Sample==60){
   Check(Run.Observed>=40&&Run.Guards>=6,TEXT("both regular and boss openings"));
   Check(Run.AtStart>=Run.Observed*4&&Run.Perfect*2>=Run.Observed,TEXT("opening sightlines"));
   Check(Run.NoShot==Run.Observed,TEXT("first volley is staggered"));
   Check(Run.Centered>=Run.Observed*4.5,TEXT("contacts clear of side cards"));
   UE_LOG(LogTemp,Display,TEXT("FluxOpening complete %s maps=%d regular=%d boss=%d firstVisible=%d minVisible=%d fiveVisible=%d atThree=%d peak=%d safe=%d centered=%d"),
    F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Run.Sample,Run.Observed,Run.Guards,Run.AtStart,Run.Worst,Run.Perfect,Run.AtThree,Run.Peak,Run.NoShot,Run.Centered);
   FPlatformMisc::RequestExit(false);return;
  }
  Run.Start=F.Clock;Run.Sampled=Run.Later=false;
  F.Ready=true;F.Menu=false;
  constexpr int32 Waves[]={1,1,2,3,4,5,6,7,8,9};
  P.Wave=Waves[Run.Sample%10];
  P.JourneyId=(Run.Sample/10)%2;
  F.Seed=P.CampaignSeed=757+Run.Sample*15217;
  P.TrekPaid=(P.Wave-1)/4;P.TrekHall=P.TrekPaid+1;
  P.TrekLane=2;P.TrekGun=0;P.TrekSeals=0;P.CacheWave=0;
  F.Sector();
  Check(!F.Trek.Pending&&!F.Practice&&!F.Dungeon.Active(),TEXT("ordinary district"));
  Check(Delayed?(F.Opening.Active&&F.BossPending&&F.Opening.Siege.Total>0):F.HasBoss!=F.Opening.Active,TEXT("separate warden director"));
  return;
 }
 if(F.HasBoss&&!Delayed){
  if(!Run.Sampled&&Elapsed>=.60f){
   Check(F.Bots.Num()==1&&F.Bots[0].Boss()&&F.Opening.Issued==0,TEXT("warden stays solo until escorts"));
   Run.Sampled=true;++Run.Guards;
  }
  return;
 }
 if(!Run.Sampled&&Elapsed>=.68f){
  Run.Sampled=true;++Run.Observed;
  if(Delayed&&F.HasBoss)++Run.Guards;
  Check(F.Bots.Num()==5&&F.Left+F.Bots.Num()==FOpeningRanks::Regulars(P.Wave)&&F.BossPending,TEXT("opening quota"));
  const FVector Eye=F.Eye->GetComponentLocation(),Facing=F.GetControlRotation().Vector();
  int Visible=0;
  for(int32 Index=0;Index<F.Bots.Num();++Index){
   const auto& Enemy=F.Bots[Index];
   const auto Target=Enemy.At(106);
   const double Angle=FVector::DotProduct(Facing,(Target-Eye).GetSafeNormal());
   if(Angle>.75&&!F.GetWorld()->LineTraceTestByChannel(Eye,Target,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))){
    ++Visible;
    // A 94-degree horizontal view at 16:9 leaves the middle 52% free
    // of the two upper hint cards. Count with an extra edge margin.
    const double Right=FMath::Abs(FVector::DotProduct(FRotator(0,90+F.GetControlRotation().Yaw,0).Vector(),Target-Eye));
    if(Right<.54*FVector::DotProduct(Facing,Target-Eye))++Run.Centered;
   }
   Check(FVector::Dist2D(F.GetActorLocation(),Enemy.Pos)>1150,TEXT("no point-blank entrance"));
   for(int32 J=0;J<Index;++J)Check(FVector::Dist2D(Enemy.Pos,F.Bots[J].Pos)>115,TEXT("distinct opening positions"));
  }
  Run.AtStart+=Visible;
  Run.Perfect+=Visible>=5;
  Run.Worst=FMath::Min(Run.Worst,Visible);
  Run.NoShot+=F.HP==P.MaxHP();
  if(Visible<4)UE_LOG(LogTemp,Display,TEXT("FluxOpening restricted sample=%d visible=%d placed=%d"),Run.Sample,Visible,F.Opening.Placed);
  if(Run.Sample%10==0&&FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Opening%d.png"),Run.Sample),false,false);
 }
 if(!Run.Later&&Elapsed>=3.f){
  Run.Later=true;Run.AtThree+=F.Bots.Num();
  Run.Peak=FMath::Max(Run.Peak,F.Bots.Num());
  Check(F.Bots.Num()>=5&&F.Bots.Num()<=FOpeningRanks::Cap(P.Wave)&&!F.Dead,TEXT("reinforcements within budget"));
 }
}
#endif
