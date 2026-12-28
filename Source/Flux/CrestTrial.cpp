#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "WardenCrest.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "UObject/Package.h"

// The stand-alone game has no switches to unlock, equip or claim a crest.
void FluxCrestTrial(AField& F,float Previous)
{
 struct FVisit
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  bool Done=false;
  int Checks=0,Views=0,Source=0,Row=0,Marks=0;
 };
 static FVisit V;
 if(V.Owner.Get()!=&F||Previous<=0){V={};V.Owner=&F;}
 if(V.Done)return;
 const float T=F.Clock;
 auto Stop=[&](bool OK){
  V.Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Crest complete FAIL t=%.2f checks=%d views=%d"),T,V.Checks,V.Views);}
  else{UE_LOG(LogTemp,Display,TEXT("Crest complete PASS checks=%d views=%d writes=0"),V.Checks,V.Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Proof.Active||!PC||!F.P||
    F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.SaveFail||F.TrialFail||T>12||
    !FParse::Param(Args,TEXT("FluxTrial"))||!FParse::Param(Args,TEXT("FluxCrest"))||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
    FParse::Param(Args,TEXT("FluxResume"))){Stop(false);return;}
 auto& P=*F.P;auto& W=F.Trek.Routes;auto& H=W.Crests;
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K,float Hold=.075f){
  if(At(When)||At(When+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,
   At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Name){
  ++V.Checks;
  if(OK)return;
  UE_LOG(LogTemp,Error,TEXT("Crest FAIL %s t=%.2f sector=%d atlas=%d open=%d row=%d id=%d"),Name,T,P.Wave,W.Open,H.Open,W.Focus.Row,H.Id);
  F.TrialFail=true;
 };
 auto Snap=[&](const TCHAR* Name){
  ++V.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Crest"))+Name+TEXT(".png")),false,false);
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto Up=EKeys::Gamepad_DPad_Up,Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right;
 const auto Menu=EKeys::Gamepad_Special_Right,Open=EKeys::Gamepad_RightThumbstick;
 if(At(.2f))Check(!F.Ready&&!F.Menu&&!P.JourneyId,TEXT("clean title"));
 Key(.44f,Up);Key(.72f,Right);Key(1.f,A);
 if(At(1.4f)){
  Check(!F.Ready&&!F.Journey.Screen.Open&&F.Trek.Mode(F)&&P.Wave==1&&P.Owned.Num()==2&&P.SaveRevision()==0,TEXT("expedition fork"));
  if(F.TrialFail){Stop(false);return;}
  V.Profile=F.P.Get();
  P.Wave=129;P.Level=168;P.TrekPaid=32;P.CrestThrough=32;
  WardenCrest::Repair(P);
  for(int Id=1;Id<=15;++Id)P.WardenCrests[Id-1]=Id%5==0?0:Id%4==0?63:Id%2?25:6;
  F.Sector();
  P.WardenCrests[FluxRelic::Core(F.Trek.Boss(1))-1]=21;
  P.WardenCrests[FluxRelic::Core(F.Trek.Boss(2))-1]=63;
  V.Marks=WardenCrest::Learned(P);
 }
 if(T>=1.4f&&V.Profile.Get()!=F.P.Get()){Stop(false);return;}
 F.Evade=30;F.Spawn=99;
 Key(1.66f,A);
 if(At(2.01f)){Check(F.Trek.Choosing(F)&&F.Trek.Neutral,TEXT("contracts"));Snap(TEXT("Contracts"));}
 Key(2.14f,Menu);Key(2.14f,Open,.42f);
 if(At(2.47f))Check(W.Open&&!H.Open,TEXT("held on entry"));
 if(At(2.75f)){Check(W.Open&&!F.Zenith.Open,TEXT("no rank jump"));V.Row=int(W.Focus.Row);Snap(TEXT("Atlas"));}
 Key(2.95f,Open,.33f);
 if(At(3.19f)){Check(W.Open&&H.Open&&!H.Ready,TEXT("release stick"));V.Source=H.Id;}
 if(At(3.5f))Check(H.Ready&&FluxRelic::Valid(H.Id),TEXT("ready"));
 Key(3.72f,Right,.24f);
 if(At(3.93f))Check(H.Id!=V.Source&&H.Open,TEXT("right"));
 Key(4.11f,EKeys::Left);
 if(At(4.32f))Check(H.Id==V.Source,TEXT("left restored"));
 Key(4.49f,Down);Key(4.81f,Up);
 if(At(5.03f))Check(H.Id==V.Source,TEXT("vertical rotation"));
 Key(5.23f,A,.37f);
 if(At(5.51f)){
  Check(W.Open&&H.Open&&H.Id!=V.Source&&F.Trek.Pending,TEXT("compare other"));
  Snap(H.Id==FluxRelic::Core(F.Trek.Boss(1))?TEXT("Marks"):TEXT("Reprise"));
 }
 Key(5.79f,EKeys::Enter);
 if(At(6.04f)){
  Check(W.Open&&H.Open&&H.Id==V.Source&&!P.TrekHall,TEXT("compare offer"));
  Snap(H.Id==FluxRelic::Core(F.Trek.Boss(1))?TEXT("Marks"):TEXT("Reprise"));
 }
 Key(6.32f,B);
 if(At(6.59f))Check(W.Open&&!H.Open&&V.Row==W.Focus.Row,TEXT("atlas restored"));
 Key(6.81f,EKeys::T);
 if(At(7.04f))Check(H.Open&&!W.Hub.Nav.Open&&!W.Finder.Open,TEXT("keyboard reopen"));
 Key(7.20f,EKeys::Escape);Key(7.51f,B);
 if(At(7.89f)){
  Check(F.Trek.Choosing(F)&&F.Trek.Neutral&&!W.Open&&!H.Open&&!P.TrekHall&&P.TrekPaid==32&&P.Wave==129&&
   WardenCrest::Learned(P)==V.Marks&&P.SaveRevision()==0,TEXT("no signing or reward"));
  Stop(V.Views==4&&V.Checks>=14);
 }
}
#endif
