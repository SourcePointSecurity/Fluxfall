#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// Disposable controller-driven socket, sight, firing and reload checks.
// Inventory and meter conditions are injected only on the transient test pawn.
void FluxBrandCharmTrial(AField& F,float Previous)
{
 struct FRun
 {
  TWeakObjectPtr<AField> Owner;
  bool Finished=false;
  float BaseFOV=0;
  int Checks=0,Views=0,Before=0,Family=0;
  const UProceduralMeshComponent* Holder=nullptr;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 constexpr float SwapStart=10.02f;
 constexpr float Deadline=SwapStart+(Highwater::ModelCount+1)*.05f+1.f;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& M=F.Brands;
 auto& C=F.Tally;
 auto End=[&](bool Good)
 {
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("BrandCharm complete FAIL checks=%d t=%.3f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("BrandCharm complete PASS families=%d checks=%d views=%d saves=0"),S.Family,S.Checks,S.Views);}
  FPlatformMisc::RequestExit(false);
 };
 const auto* Flags=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
    F.Dead||T>Deadline||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxBrandCharm"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool OK,const TCHAR* Label){
  ++S.Checks;
  if(!OK)
  {
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("BrandCharm FAIL %s t=%.3f gun=%d meter=%d marks=%d mount=%d shown=%d menu=%d"),
          Label,T,P.Equipped,M.Meter.Kind,C.Marks(),C.MountMode(),C.Shown(),F.Menu);
  }
  return OK;
 };
 auto Snap=[&](const TCHAR* Label){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("BrandCharm"))+Label+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Stamp,FKey K,float Hold=.075f){
  if(At(Stamp)||At(Stamp+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Stamp)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 const auto Back=EKeys::Gamepad_FaceButton_Right,LS=EKeys::Gamepad_LeftThumbstick;
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,T>=3.04f&&T<4.65f?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTriggerAxis,T>=5.05f&&T<5.32f?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 if(At(.17f))
 {
  if(!Check(!F.Ready&&!P.PursuitWave&&!M.Tier(P,1)&&!M.Tier(P,2),TEXT("blank fixture")))return;
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=9;P.Equipped=0;P.Wave=1;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  for(auto& V:F.Bots)V.Stun=80;
  S.Before=F.Ammo;
  P.HuntRanks={1,3};
  Check(P.HuntFitted.IsValidIndex(1)&&!M.Live(F)&&!C.Shown()&&!C.Component(0),TEXT("no idle allocation"));
 }
 Key(.44f,EKeys::Gamepad_Special_Right);Key(.68f,LS);
 Key(1.04f,EKeys::Gamepad_RightTrigger,.15f);
 if(At(1.31f))Check(M.Active&&M.Neutral&&M.Viewing==0&&M.Selected==1&&!C.Shown(),TEXT("forge controller entry"));
 Key(1.43f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(1.67f))Check(M.Worn(P,0)==1&&!C.Shown(),TEXT("fit rank one"));
 Key(1.82f,Back);Key(2.12f,Back);Key(2.40f,Back);
 if(At(2.79f))
 {
  Check(F.Ammo==S.Before&&C.Valid(F)&&C.Marks()==1&&!C.MountMode(),TEXT("bare rifle mount"));
  S.Holder=C.Component(0);Snap(TEXT("Kiln"));
 }
 if(At(3.67f))
 {
  Check(F.Aim>.9f&&C.Valid(F),TEXT("aim"));
  S.BaseFOV=F.Eye->FieldOfView;Snap(TEXT("Sight"));
 }
 Key(3.82f,LS);
 if(At(4.43f))
 {
  Check(F.Aim>.9f&&F.Eye->FieldOfView<S.BaseFOV&&C.Valid(F),TEXT("booster"));
  Snap(TEXT("Boost"));
 }
 if(At(5.21f))Snap(TEXT("Impulse"));
 if(At(5.46f))
 {
  Check(F.Ammo<S.Before&&C.Valid(F),TEXT("actual trigger"));
  for(int I=0;I<4;++I)M.Meter.Hit(F.Age,true,true,false);
  M.Flash=.42f;
 }
 Key(5.62f,EKeys::Gamepad_FaceButton_Left);
 if(At(5.95f))
 {
  Check(F.Reload>0&&M.Meter.Active(F.Age)&&C.Valid(F)&&C.Motion().Open<0,TEXT("reload with vent open"));
  Snap(TEXT("Bellows"));
 }
 if(At(7.70f))
 {
  P.JourneyId=1;P.Wave=7;P.CaravanCores=(7<<6)|21;P.CaravanPaid=7;
  P.PatternCuts.SetNumZeroed(P.GunCount());P.PatternCuts[0]=5;
  P.PrismMask=255;P.PrismRepair();
  if(!Check(P.PrismFit(0,6),TEXT("coupler and rail")))return;
  P.HuntFitted[0]=2;F.Equip();
 }
 if(At(8.12f))
 {
  Check(C.Valid(F)&&C.Component(0)==S.Holder&&C.Marks()==3&&C.MountMode()==3,TEXT("Prism and Caravan"));
  Check(M.Meter.Lock>F.Age&&!M.Meter.Hit(F.Age,false,false,false)&&M.Meter.Charge==0,
        TEXT("Kilnheart lock survives fitting Stormwake"));
 }
 if(At(8.74f))
 {
  Check(M.Meter.Lock<=F.Age,TEXT("cooldown passed before Rayvolt charge"));
  M.Meter.Hit(F.Age,false,false,false);M.Meter.Hit(F.Age,false,true,false);
 }
 if(At(9.02f))
 {
  Check(M.Meter.Charge==3&&C.Motion().Open<0,TEXT("wing charge"));
  Snap(TEXT("Storm"));
 }
 if(At(9.20f))
 {
  const auto OldTune=F.Tune[6];
  const auto OldFlash=F.OutputCab.Applied.Flash;
  F.Tune[6]=0;F.OutputCab.Applied.Flash=25;M.Flash=.42f;
  C.Pose(F,.02f);
  Check(C.Valid(F)&&C.Motion().Swing==0&&C.Motion().Glow<1.3,TEXT("comfort"));
  F.OutputCab.Applied.Flash=OldFlash;F.Tune[6]=OldTune;
 }
 if(At(9.34f))
 {
  P.HuntRanks[1]=2;M.Bind(F,false);
 }
 if(At(9.56f))
 {
  Check(C.Marks()==2&&C.Valid(F),TEXT("reband"));
  P.HuntFitted[0]=0;M.Bind(F,false);
 }
 if(At(9.78f))Check(!C.Shown()&&C.Component(0)==S.Holder,TEXT("removal"));
 if(T>=SwapStart)
 {
  // One new family per frame. Verify the previous normal gameplay tick.
  if(S.Family&&!Check(C.Valid(F)&&C.Component(0)==S.Holder,TEXT("swap and reuse")))return;
  if(S.Family==Highwater::ModelCount){End(S.Views==6&&!P.SaveRevision());return;}
  int32 Id=0;
  while(Id<P.GunCount()&&P.Gun(Id).Model!=S.Family)++Id;
  if(!Check(Id<P.GunCount()&&P.HuntFitted.IsValidIndex(Id),TEXT("family catalogue")))return;
  P.Owned.AddUnique(Id);P.Equipped=Id;P.HuntFitted[Id]=S.Family<26?1:2;
  F.Equip();++S.Family;
 }
}
#endif
