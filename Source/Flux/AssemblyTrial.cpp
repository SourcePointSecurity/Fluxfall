#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace {
struct FAssemblyTrial
{
 int32 Stage=0,Views=0,Criticals=0;
 bool Set=false,Run=false,Tell=false,Hit=false,Shot=false;
 float Time=0,HitAt=0;
 FVector FirstFoot{};
};
}
void FluxAssemblyTrial(AField& F,float Prev)
{
 static FAssemblyTrial R;
 if(Prev<=0)R={};
 const bool Frames=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 const bool Old=FParse::Param(FCommandLine::Get(),TEXT("LegacyRigs"));
 auto End=[&](const TCHAR* Problem){
  if(Problem){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("AssemblyTrial FAIL %s stage=%d views=%d clock=%.3f"),Problem,R.Stage,R.Views,F.Clock);
  }else{
   UE_LOG(LogTemp,Display,TEXT("AssemblyTrial complete PASS legacy=%d views=%d criticals=%d"),int32(Old),R.Views,R.Criticals);
  }
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
  End(TEXT("offscreen trial needed"));return;
 }
 if(F.Clock>35){End(TEXT("timeout"));return;}
 F.Ready=true;
 if(F.Clock<.18f)return;
 const bool Busy=Frames&&FScreenshotRequest::IsScreenshotRequested();
 auto Capture=[&](const FString& View){
  if(Busy)return false;
  const FString Name=FString(Old?TEXT("Legacy"):TEXT("Rig"))+View;
  if(Frames)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
  UE_LOG(LogTemp,Display,TEXT("AssemblyTrial view %s clock=%.3f"),*Name,F.Clock);
  ++R.Views;return true;
 };
 auto* PC=CastChecked<APlayerController>(F.GetController());
 auto Aim=[&](const FVector& At){PC->SetControlRotation((At-F.Eye->GetComponentLocation()).Rotation());};
 auto Setup=[&](){
  for(auto& Unit:F.Bots)if(IsValid(Unit.Actor))Unit.Actor->Destroy();
  F.Bots.Reset();
  F.Squad.Reset();F.Spawn=999;F.Left=36;
  F.HasBoss=F.BossPending=false;
  F.Anomaly=0;F.SavePending=false;F.Evade=F.Bind=0;F.Shield=0;
  F.HP=F.P->MaxHP();F.SinceHit=4;F.ToastTime=0;
  F.Swap=F.Reload=F.Fire=F.Kick=0;
  F.GetCharacterMovement()->StopMovementImmediately();
  F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
  PC->SetControlRotation(FRotator::ZeroRotator);
  F.LodTimer=0;
  R.Set=true;R.Time=F.Clock;R.Run=R.Tell=R.Hit=R.Shot=false;
 };
 auto Spawn=[&](int32 Role,FVector Loc,float Delay){
  F.AddBot(Role);
  auto& B=F.Bots.Last();
  B.Prev=B.Pos=F.Nav.OnFloor(Loc);B.Attack=Delay;B.Wind=0;
  B.Turn=180;B.Lift=B.Phase=0;B.HP=B.Max=500;
  B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,180,0));
  return Old?B.Sight.Tier==INDEX_NONE:B.Sight.Tier>=0;
 };
 auto Valid=[&](const FHostile& B,int32 Tier){
  if(Old)return B.Sight.Tier==INDEX_NONE;
  if(B.Sight.Tier!=Tier||!B.Sight.Signal.IsValid())return false;
  for(int32 I=0;I<12;I++){
   auto* Part=B.Sight.Part[I];
   if(I>=SightlineVisual::Count(Tier)){if(Part)return false;continue;}
   if(!IsValid(Part)||Part->GetNumSections()<1||Part->GetComponentTransform().ContainsNaN()||
      Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Part->GetOwner()!=B.Actor)return false;
   if(I<4&&B.Limb[I]!=Part)return false;
  }
  return true;
 };
 if(R.Stage<3){
  static const TCHAR* Roles[]={TEXT("Vanguard"),TEXT("Lancer"),TEXT("Bulwark")};
  const FString Kind=Roles[R.Stage];
  if(!R.Set){
   if(Busy)return;
   Setup();
   if(!Spawn(R.Stage,FVector(R.Stage==2?599:528,0,0),.84f)){End(TEXT("assembly binding"));return;}
   return;
  }
  if(F.Bots.Num()!=1){End(TEXT("unit count"));return;}
  auto& B=F.Bots[0];
  const float Relative=F.Clock-R.Time;
  if(Relative>7.f){End(TEXT("missing combat state"));return;}
  Aim(B.At(R.Stage==1?97:114));
  if(Relative>.27f&&!R.Run){
   if(!Valid(B,0)){End(TEXT("close assembly"));return;}
   R.FirstFoot=B.Limb[0]->GetRelativeLocation();
   R.Run=Capture(Kind+TEXT("Run"));return;
  }
  if(R.Run&&!R.Tell&&B.Wind>0&&B.Wind<B.WindMax*.46f){
   if(!Valid(B,0)){End(TEXT("warning pose"));return;}
   R.Tell=Capture(Kind+TEXT("Wind"));return;
  }
  if(R.Tell&&!R.Hit&&B.Pattern>0&&B.Strike>.18f){
   R.Hit=Capture(Kind+TEXT("Strike"));R.HitAt=F.Clock;return;
  }
  if(R.Hit&&!R.Shot&&!Busy&&F.Clock-R.HitAt>.22f){
   const float Before=B.HP;
   const int32 Held=F.Ammo;
   Aim(Wildhunt::Sample(B,3).Center);F.Aim=1;F.ConfirmCrit=0;
   F.Shoot();F.Aim=0;
   if(B.HP>=Before||F.ConfirmCrit<=0||F.Ammo!=Held-1){End(TEXT("live rifle critical"));return;}
   ++R.Criticals;
   R.Shot=true;
  }
  if(R.Shot&&F.Clock-R.HitAt>.86f&&!Busy){R.Set=false;++R.Stage;}
  return;
 }
 if(R.Stage==3&&!Old){
  if(!R.Set){
   if(Busy)return;
   Setup();
   for(int I=0;I<18;++I){
    const FVector At(525+(I/6)*270,((I%6)-2.5)*135,0);
    if(!Spawn(I%3,At,22)){End(TEXT("crowd assembly"));return;}
    F.Bots.Last().Stun=3.f;
   }
   return;
  }
  const float Relative=F.Clock-R.Time;
  int Near=0,Mid=0,Far=0,Parts=0;
  for(const auto& B:F.Bots){
   if(!Valid(B,B.Sight.Tier)){End(TEXT("invalid tier after swap"));return;}
   Near+=B.Sight.Tier==0;Mid+=B.Sight.Tier==1;Far+=B.Sight.Tier==2;
   Parts+=SightlineVisual::Count(B.Sight.Tier);
  }
  if(Near>4||Near+Mid>11||Near+Mid+Far!=18||Parts>118){End(TEXT("crowd budgeting"));return;}
  if(Relative>1.43f&&!R.Run){
   if(Near!=4||Near+Mid!=11){End(TEXT("budget did not converge"));return;}
   R.Run=Capture(TEXT("Formation"));return;
  }
  if(Relative>1.66f&&!R.Hit){
   auto& B=F.Bots[0];
   auto* Anchor=B.Limb[0];const auto Body=Wildhunt::Sample(B,3).Center;
   for(int Tier:{2,1,0,2,0,1,0,2}){
    if(!SightlineVisual::Retier(B,Tier)||!Valid(B,Tier)||B.Limb[0]!=Anchor||
       !Body.Equals(Wildhunt::Sample(B,3).Center,.001)){End(TEXT("swapping changed attachment or target"));return;}
   }
   UE_LOG(LogTemp,Display,TEXT("AssemblyTrial crowd near=%d mid=%d far=%d components=%d"),Near,Mid,Far,Parts);
   R.Hit=true;
  }
  if(Relative<1.95f)return;
  ++R.Stage;
 }
 if(!Busy)End(R.Views==(Old?9:10)&&R.Criticals==3?nullptr:TEXT("capture count"));
}
#endif
