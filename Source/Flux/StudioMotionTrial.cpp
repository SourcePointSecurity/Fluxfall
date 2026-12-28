#include "Field.h"
#include "StudioMotion.h"
#include "Finish.h"
#include "BattalionMotion.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStudioContactTest,"Flux.Studio.Contact",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FStudioContactTest::RunTest(const FString& Parameters)
{
 for(int Hz:{20,30,60,90,120,144,240}){
  const float Dt=1.f/Hz;
  StudioMotion::FStock Stock;
  float Angle=0;
  TestTrue(TEXT("Immediate stock travel"),FMath::IsNearlyEqual(Stock.Difference(0,1,0,Dt,true,Angle),-3.75f)&&Angle==3.f);
  TestTrue(TEXT("Reduced motion unchanged"),Stock.Difference(1,1,1,Dt,false,Angle)==0&&Angle==0);
  StudioMotion::FStride Gait;
  SightlineMotion::FJoint Old[12]{},New[12]{};
  double Error=0;
  int32 Samples=0;
  for(int N=0;N<Hz*2;N++){
   Gait.Step(-150*Dt,0,Dt,true);
   SightlineMotion::FInput I={9,0,150*.038f*N*Dt,.6f,0,N*Dt,0,0,0,0,0,1};
   const auto Last=New[8];
   BattalionMotion::Evaluate(I,0,0,Old);
   BattalionMotion::Evaluate(I,0,0,New,&Gait);
   for(int J:{2,3,4,5,10,11})
    if(FMemory::Memcmp(Old+J,New+J,sizeof(New[J])))return false;
   if(N>Hz&&New[8].Z<=-74.99f&&Last.Z<=-74.99f){
    Error+=FMath::Abs(New[8].X-Last.X-150*Dt);++Samples;
   }
  }
  TestTrue(TEXT("Retreat contact"),Samples>0&&Error<.15*Samples);
 }
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxMotionAudit(AField& F,float Previous)
{
 struct FSession{int32 Stage=0,Photos=0,Steps=0;float Rest=0,Peak=0;};
 static FSession S;
 if(Previous<=0)S=FSession{};
 const float T=F.Clock,Dt=T-Previous;
 auto End=[&](const TCHAR* What){
  if(What){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("MotionAudit FAIL %s t=%.3f stage=%d peak=%.3f"),What,T,S.Stage,S.Peak);
  }else UE_LOG(LogTemp,Display,TEXT("MotionAudit complete PASS classic=%d recoil=%.3f steps=%d views=%d"),
    int32(StudioMotion::Legacy()),S.Peak,S.Steps,S.Photos);
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(TEXT("offscreen disposable profile required"));return;}
 auto* PC=CastChecked<APlayerController>(F.GetController());
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Due=[&](float At){return Previous<At&&T>=At;};
 auto Snap=[&](const TCHAR* Label){
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  const FString Name=FString(StudioMotion::Legacy()?TEXT("LegacyMotion"):TEXT("Motion"))+Label;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
  S.Photos++;
 };
 F.Ready=true;F.Spawn=999;F.BossPending=F.HasBoss=false;F.Left=99;
 if(T>10){End(TEXT("timeout"));return;}
 if(S.Stage==0){
  for(auto& Bot:F.Bots)if(IsValid(Bot.Actor))Bot.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.P->Equipped=0;F.Equip();F.FillMag();
  F.Swap=F.Kick=F.Fire=F.Reload=F.Aim=F.Cast=0;F.Tune[6]=1;
  PC->SetControlRotation(FRotator::ZeroRotator);
  S.Stage=1;
 }
 if(T<3.9f){
  auto Axis=[&](FKey Key,float Value){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,Dt,1,FPlatformTime::Cycles64()));};
  Axis(EKeys::Gamepad_RightTriggerAxis,T>.71f&&T<.80f?1.f:0.f);
  Axis(EKeys::Gamepad_LeftTriggerAxis,T>1.07f&&T<1.68f?1.f:0.f);
  if(Due(.51f)){S.Rest=float(F.Weapon->GetRelativeLocation().X);Snap(TEXT("Ready"));}
  if(T>.69f&&T<1.05f&&F.Ammo<F.P->Magazine()){
   S.Peak=FMath::Max(S.Peak,S.Rest-float(F.Weapon->GetRelativeLocation().X));
   if(S.Stage==1){
    Snap(TEXT("Report"));S.Stage=2;
    if(!StudioMotion::Legacy()&&Enamel::HeroReady(0)){
     const auto* Carrier=Cast<UProceduralMeshComponent>(F.GetDefaultSubobjectByName(TEXT("Action")));
     if(!Carrier||FMath::Abs(Carrier->GetRelativeLocation().X+2.85)>.025){End(TEXT("matched action travel"));return;}
    }
    if(!StudioMotion::Legacy()&&!FMath::IsNearlyEqual(S.Peak,3.75f,.04f)){End(TEXT("same-frame recoil"));return;}
   }
  }
  if(Due(1.46f)){
   if(S.Stage!=2||F.Aim<.96f||S.Peak<.7f){End(TEXT("trigger or ADS"));return;}
   Snap(TEXT("Sight"));
  }
  if(Due(1.85f)||Due(1.94f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_FaceButton_Left,Due(1.85f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  if(F.Reload>0&&S.Stage==2){
   const float Progress=1-F.Reload/F.P->ReloadTime();
   if(Progress>.24f&&Progress<.37f){
    const auto State=F.Hands.DebugState(F);
    if(!State.Valid||State.ContactError>.02f){End(TEXT("magazine contact"));return;}
    Snap(TEXT("Magazine"));S.Stage=3;
   }
  }
  return;
 }
 // Scripted floor travel through the real actor adapter. Keep AI steering,
 // path selection and competing attacks out of this visual comparison.
 F.Wait=.35f;
 if(S.Stage==3){
  if(F.Ammo!=F.P->Magazine()){End(TEXT("reload"));return;}
  F.AddBot(0);F.AddBot(9);F.AddBot(7);S.Stage=4;
  for(auto& Bot:F.Bots)if(!SightlineVisual::Retier(Bot,0)){End(TEXT("close rig"));return;}
 }
 if(S.Stage!=4||F.Bots.Num()!=3){End(TEXT("setup"));return;}
 const float Travel=T-3.90f;
 PC->SetControlRotation((FVector(630,0,95)-F.Eye->GetComponentLocation()).Rotation());
 for(int I=0;I<3;++I){
  auto& B=F.Bots[I];
  const float D=Travel<=1.5f?Travel:Travel<=3?3-Travel:0;
  const float Dir=I==1?1.f:-1.f;
  B.Pos=B.Prev=FVector(625-Dir*100+Dir*D*143,(I-1)*198,0);
  B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
  B.Wind=B.Dash=B.Flash=B.Strike=B.Stun=0;
  F.Anim(B,Dt,Travel<3?143:0);
  if(B.Sight.Tier==INDEX_NONE||!B.Sight.Part[0]||!B.Sight.Part[0]->IsVisible()||
     B.Sight.Part[0]->GetRelativeTransform().ContainsNaN()){End(TEXT("articulated gait"));return;}
  if(Travel>.58f&&Travel<1.36f&&!StudioMotion::Legacy()){
   if(B.Sight.Feet.X*Dir>=-1){End(TEXT("signed stride"));return;}
   ++S.Steps;
  }
 }
 if(Due(4.65f))Snap(TEXT("Step"));
 if(Due(5.98f))Snap(TEXT("Reverse"));
 if(Due(7.38f)){
  if(!StudioMotion::Legacy()&&F.Bots[0].Sight.Feet.Blend>.01f){End(TEXT("idle settle"));return;}
  Snap(TEXT("Plant"));
 }
 if(Due(7.70f))End(nullptr);
}
#endif
