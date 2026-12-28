#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Observe actual unopposed arrivals. The progression trial clears each
// portal immediately, so it cannot measure the opening group's density.
void FluxSurgeTrial(AField& F,float Previous)
{
 struct FRun
 {
  int32 Sample=-1,Emitted=0,Warnings=0,First=0,Visible=0,Active=0,Worst=100;
  bool Marked=false;
  float Start=-4,At=0,Shortest=100;
 };
 static FRun Run;
 if(Previous<=0)Run={};
 auto& P=*F.P;
 auto& S=F.Swarm;
 const float Elapsed=F.Clock-Run.Start;
 auto Check=[&](bool Ok,const TCHAR* Reason){
  if(Ok)return;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("FluxSurge FAIL %s map=%d wave=%d elapsed=%.3f issued=%d hp=%.1f"),
    Reason,Run.Sample,P.Wave,Elapsed,S.Emitted,F.HP);
 };
 if(!F.Test||!F.TrialMode||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||F.Clock>120.f){
  Check(false,TEXT("invalid test context"));FPlatformMisc::RequestExit(false);return;
 }
 if(Run.Sample>=0){
  if(S.Pending&&!Run.Marked){Run.Marked=true;Run.At=F.Clock;}
  if(S.Emitted>Run.Emitted){
   const float Warn=F.Clock-Run.At;
   Check(Run.Marked&&Warn>=.418f&&S.Emitted==Run.Emitted+1,TEXT("portal warning"));
   Run.Shortest=FMath::Min(Run.Shortest,Warn);
   Run.Emitted=S.Emitted;Run.Marked=false;++Run.Warnings;
   Check(!F.Bots.IsEmpty()&&FVector::Dist2D(F.Bots.Last().Pos,F.GetActorLocation())>=1750.,TEXT("entry distance"));
   if(S.Emitted==1){
    Check(Elapsed<.85f&&F.HP==P.MaxHP(),TEXT("first arrival within one second"));
    ++Run.First;
   }
  }
  if(Elapsed<3.20f)return;
  const int32 Count=F.Bots.Num();
  const FVector Eye=F.Eye->GetComponentLocation(),Facing=F.GetControlRotation().Vector();
  int32 Seen=0;
  for(const auto& B:F.Bots){
   const FVector Aim=B.At(104);
   if(FVector::DotProduct(Facing,(Aim-Eye).GetSafeNormal())>.80&&
    !F.GetWorld()->LineTraceTestByChannel(Eye,Aim,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))++Seen;
  }
  Check(!F.Dead&&F.HP>0&&!S.Clock.Finale&&Count>=4&&Count<=Endless::Cap(P.Wave,0,false),TEXT("opening front pressure"));
  Check(Count+F.Left==Endless::Horde(P.Wave)&&F.BossPending,TEXT("early quota and boss"));
  Check(Seen>=3,TEXT("facing the first group"));
  Run.Active+=Count;Run.Visible+=Seen;Run.Worst=FMath::Min(Run.Worst,Seen);
  if(Run.Sample%10==0&&FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Surge%d.png"),Run.Sample),false,false);
 }
 if(++Run.Sample==30){
  Check(Run.First==Run.Sample&&Run.Visible>=Run.Sample*4,TEXT("opening coverage"));
  UE_LOG(LogTemp,Display,TEXT("FluxSurge complete %s maps=%d active=%d visible=%d worst=%d warnings=%d shortest=%.3f"),
    F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Run.Sample,Run.Active,Run.Visible,Run.Worst,Run.Warnings,Run.Shortest);
  FPlatformMisc::RequestExit(false);return;
 }
 Run.Start=F.Clock;Run.Marked=false;Run.Emitted=0;
 F.Ready=true;F.Menu=false;P.JourneyId=2;
 P.Wave=Run.Sample%10+1;
 F.Seed=P.CampaignSeed=757+Run.Sample*11287;
 F.Sector();
 Check(S.Active(F)&&S.District==P.Wave&&!F.Opening.Active,TEXT("dedicated swarm director"));
}
#endif
