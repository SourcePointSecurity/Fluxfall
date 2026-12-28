#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

void FluxAfterstormGunsTrial(AField& F,float Previous)
{
 using namespace AfterstormBook;
 struct FSession
 {
  TWeakObjectPtr<AField> Owner;
  int32 Model=Mainspring,Stock=0,Checks=0,Photos=0;
  bool Closed=false,Ready=false,Given=false,Trigger=false,Stroke=false,Fired=false,Exchange=false,Load=false;
  float Start=0,Narrow=0;
 };
 static FSession S;
 if(S.Owner.Get()!=&F||Previous<=0){S=FSession{};S.Owner=&F;}
 if(S.Closed)return;
 const int32 M=S.Model;
 const float Time=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 const bool Photos=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 const bool Classic=FOpticMount::Classic();
 auto Check=[&](bool Yes,const TCHAR* Note)
 {
  ++S.Checks;
  if(Yes||F.TrialFail)return;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("AfterstormGuns FAIL %s model=%d t=%.3f at=%.3f reload=%.3f ammo=%d shots=%d contacts=%d"),
      Note,M,Time,Time-S.Start,F.Reload,F.Ammo,F.Afterstorm.Shots,F.Afterstorm.Contacts);
 };
 auto Finish=[&]()
 {
  S.Closed=true;
  UE_LOG(LogTemp,Display,TEXT("AfterstormGuns complete %s views=%d assertions=%d classic=%d"),
     F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Photos,S.Checks,int(Classic));
  FPlatformMisc::RequestExit(false);
 };
 Check(F.Test&&F.TrialMode&&PC&&F.P&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&Time<44,
       TEXT("requires disposable offscreen profile"));
 if(F.TrialFail){Finish();return;}
 if(Time<.22f)return;
 if(!S.Ready)
 {
  F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
  F.Proof.Setup.Lane=2;F.Proof.Setup.Distance=1;F.Proof.Restart(F);
  Check(F.Proof.Active&&F.Proof.Loan&&F.P!=F.Story&&F.P->GunCount()>=End,TEXT("loaner catalog"));
  if(F.TrialFail){Finish();return;}
  auto& P=*F.P;
  P.StyleBits=4095;P.PrismMask=255;P.PrismRepair();
  for(int I=First;I<End;++I)
  {
   const auto& G=P.Gun(I);
   Check(G.Model==ModelFor(I)&&P.Owned.Contains(I)&&P.Skins.IsValidIndex(I)&&
     P.IntervalFor(I)>0&&P.DamageFor(I)>0&&G.Pellets==(G.Model==Palisade?9:1),TEXT("inventory and stats"));
  }
  S.Ready=true;
 }
 if(M>Palisade)
 {
  if(FScreenshotRequest::IsScreenshotRequested())return;
  F.P->Equip(0);F.Equip();
  Check(!F.AfterstormView.Active()&&!F.AfterstormView.Drive.IsValid(),TEXT("switch releases rig"));
  for(auto& Part:F.VectorParts)Check(!Part->IsVisible(),TEXT("no loose hardware"));
  Check(S.Photos==24,TEXT("all views"));Finish();return;
 }
 const int32 Index=M-Mainspring;
 const int32 Id=First+Index*Variants;
 auto& P=*F.P;
 auto& Rig=F.AfterstormView;
 if(!S.Given)
 {
  if(F.TrialFail){Finish();return;}
  P.Skins[Id]=0;
  if(Index==1||Index==3)Check(P.PrismFit(Id,Prism::Pair(Index,4+Index)),TEXT("lens and coupler"));
  Check(P.Equip(Id),TEXT("equip"));
  F.Equip();F.FillMag();F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=0;
  F.BlockTrigger=false;F.ToastTime=0;F.Cursor=P.Owned.IndexOfByKey(Id);
  PC->SetControlRotation(FRotator::ZeroRotator);
  S.Start=Time;S.Stock=F.Ammo;S.Given=true;
  S.Trigger=S.Stroke=S.Fired=S.Load=S.Exchange=false;
  Check(Rig.Active()&&Rig.Model==M&&Rig.Drive.IsValid(),TEXT("receiver assembled"));
  if(F.TrialFail){Finish();return;}
 }
 const float U=Time-S.Start;
 auto At=[&](float T){return Previous-S.Start<T&&U>=T;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Axis=[&](FKey Key,bool On)
 {
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,On?1.f:0.f,Time-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Press=[&](FKey Key,float T)
 {
  if(At(T)||At(T+.09f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Snap=[&](const TCHAR* Pose)
 {
  ++S.Photos;
  if(!Photos)return;
  Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("separate views"));
  const auto File=FString(Classic?TEXT("StormIron"):TEXT("Storm"))+FamilyName(M)+Pose+TEXT(".png");
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
 };
 Axis(EKeys::Gamepad_LeftTriggerAxis,U>.41f&&U<2.04f);
 Axis(EKeys::Gamepad_RightTriggerAxis,U>1.69f&&U<(M==Mainspring?2.12f:1.85f));
 Press(EKeys::Gamepad_LeftThumbstick,1.02f);
 Press(EKeys::Gamepad_FaceButton_Left,2.99f);
 if(At(.309f))
 {
  Check(Rig.Lamps[0].IsValid()&&F.Hands.DebugState(F).Valid,TEXT("lamps and wrists"));
  for(int I=0;I<6;++I)
  {
   const auto* Part=F.VectorParts[I].Get();
   Check(Part->IsVisible()==(I!=5||Classic)&&Part->GetNumSections()>0&&Part->GetAttachParent()==F.Weapon.Get(),TEXT("moving assembly"));
  }
  const auto Local=F.Weapon->GetComponentTransform().InverseTransformPosition(Rig.Tip(F));
  Check(Local.Equals(FVector(AfterstormFrame::Barrel[Index],0,2.5),.01),TEXT("muzzle plane"));
  Snap(TEXT("Ready"));
 }
 if(At(.915f)||At(1.402f))
 {
  const bool Boost=U>1.f;
  Check(F.Aim>.98f&&F.Optic.Ring.High==(Boost&&!Classic)&&F.Sights.Ready()!=Classic,TEXT("aim power and sight"));
  if(!Boost)S.Narrow=F.Eye->FieldOfView;
  if(!Classic)
  {
   const auto Eye=F.Eye->GetComponentTransform().Inverse();
   const auto Sight=Eye.TransformPosition(F.Sights.Center());
   const double Radius=FVector::Distance(Sight,Eye.TransformPosition(F.Sights.Rim()));
   Check(Sight.X>2&&Radius/Sight.X>.03&&FMath::Sqrt(Sight.Y*Sight.Y+Sight.Z*Sight.Z)<Radius*.22,TEXT("aligned lens"));
   if(Boost)Check(F.Eye->FieldOfView<S.Narrow-3,TEXT("second power"));
  }
  if(M==Palisade)Check(F.Afterstorm.Cycle.Angle>=89,TEXT("upright bores"));
  Snap(Boost?TEXT("Boost"):TEXT("Aim"));
 }
 if(U>1.65f&&U<2.85f)
 {
  const auto Hand=F.Hands.DebugState(F);
  const double Pull=F.VectorParts[3]->GetRelativeRotation().Pitch;
  if(Hand.TriggerYaw<-1&&FMath::Abs(Pull-1.2*Hand.TriggerYaw)<.08)S.Trigger=true;
  if(Rig.Drive.IsValid()&&Rig.Drive->GetRelativeLocation().X<-.071)S.Stroke=true;
  if(!S.Fired&&F.Afterstorm.Shots>0)
  {
   Check(F.Ammo==S.Stock-F.Afterstorm.Shots,TEXT("single round per shot"));
   if(M==Crosstie)Check(F.Afterstorm.Passes==2,TEXT("three dummies on the line"));
   S.Fired=true;Snap(TEXT("Cycle"));
  }
 }
 if(F.Reload>0)
 {
  const float R=1.f-F.Reload/F.P->ReloadTime();
  if(R>.417f&&!S.Exchange){S.Exchange=true;Snap(TEXT("Exchange"));}
  if(R>.646f&&!S.Load)
  {
   Check(F.Hands.DebugState(F).ContactError<.01,TEXT("load contact"));
   S.Load=true;Snap(TEXT("Seat"));
  }
 }
 else if(U>3.36f)
 {
  Check(S.Stroke&&S.Trigger&&S.Fired&&F.Afterstorm.Contacts>0,TEXT("trigger, slide and hit"));
  Check(S.Exchange&&S.Load&&F.Ammo==P.Magazine(),TEXT("reload settled"));
  S.Given=false;++S.Model;
 }
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Finish.h"
#include "Gunplay.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAfterstormReceiverTrial,"Flux.Afterstorm.Receivers",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FAfterstormReceiverTrial::RunTest(const FString&)
{
 using namespace AfterstormBook;
 for(int M=Mainspring;M<=Palisade;++M)
 {
  const FString Prefix=Enamel::Model(M);
  TestEqual(TEXT("receiver family"),FAfterstormRig::Identify(Prefix+TEXT("_frame")),M);
  TestTrue(TEXT("socket"),Gunplay::Detachable(M)&&FFluxHandRig::Supports(M));
  AfterstormFrame::FDrive D;
  AfterstormFrame::FFireState C;
  const int Id=First+(M-Mainspring)*Variants;
  for(int I=0;I<180;++I)
  {
   const float T=float(I)/179;
   C.Advance(Id,.016f,T,275,7,8);
   if(I==17)D.Fire(M,.17f,true);
   D.Advance(.016f);
   const auto R=D.Solve(M,C,T,7,8);
   TestTrue(TEXT("finite receiver"),FMath::IsFinite(R.Slide.X)&&R.Slide.X>=-5.06f&&R.Slide.X<=0.f);
  }
 }
 return true;
}
#endif
