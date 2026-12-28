#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "CaravanRules.h"
#include "CaravanLaw.h"
#include "CaravanLoot.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxHuntGuideTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Frames=0,Lead=0,Before=0,Ammo=0,Pin=0;
  bool Finished=false;
 };
 static FRun J;
 if(J.Owner.Get()!=&F||Previous<=0){J={};J.Owner=&F;}
 if(J.Finished)return;
 using Page=FCaravanGuide::EPage;
 const float T=F.Clock;
 auto Stop=[&](bool Success){
  F.TrialFail|=!Success;J.Finished=true;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("HuntGuide complete FAIL t=%.2f checks=%d"),T,J.Checks);}
  else{UE_LOG(LogTemp,Display,TEXT("HuntGuide complete PASS checks=%d views=%d profiles=1"),J.Checks,J.Frames);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Flags=FCommandLine::Get();
 if(!PC||!F.P||F.Practice||F.Automation||F.Story||!F.Test||!F.TrialMode||F.TrialFail||F.P->ReadOnly()||
    F.P->GetOuter()!=GetTransientPackage()||F.SaveFail||F.P->SaveRevision()||T>14||
    !FParse::Param(Flags,TEXT("FluxHuntGuide"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){Stop(false);return;}
 auto& P=*F.P;
 auto& G=F.Trek.Hunts;
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey Code,float Hold=.079f){
  if(At(When)||At(When+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Code,
   At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Require=[&](bool OK,const TCHAR* What){
  J.Checks++;
  if(OK){UE_LOG(LogTemp,Display,TEXT("HuntGuide OK %s"),What);}
  else{
   UE_LOG(LogTemp,Error,TEXT("HuntGuide FAIL %s page=%d sector=%d t=%.2f pick=%d"),What,int(G.Page),P.Wave,T,G.Pick);
   F.TrialFail=true;
  }
  return OK;
 };
 auto Snap=[&](const TCHAR* Label){
  ++J.Frames;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("HuntGuide"))+Label+TEXT(".png")),false,false);
 };
 const auto RT=EKeys::Gamepad_RightTrigger,Back=EKeys::Gamepad_FaceButton_Right,OK=EKeys::Gamepad_FaceButton_Bottom;
 const auto Next=EKeys::Gamepad_DPad_Right,Down=EKeys::Gamepad_DPad_Down,Y=EKeys::Gamepad_FaceButton_Top;
 Key(.39f,EKeys::Gamepad_DPad_Up);Key(.72f,Next);Key(1.f,OK);
 if(At(1.4f)){
  if(!Require(!F.Ready&&P.CampaignSeed==758&&F.Trek.Mode(F)&&P.Wave==1,TEXT("Expedition start")))return;
  P.Wave=5;P.TrekPaid=1;P.Level=7;P.TrekHall=P.TrekLane=0;P.TrekGun=-1;
  F.Sector();F.Spawn=999;
  J.Profile=F.P.Get();J.Lead=Caravan::KindFor(uint32(P.CampaignSeed),P.Wave,0);
  for(int K=1;K<=3;K++){
   Require(G.Portrait(K)!=nullptr,TEXT("Portrait imported"));
   const TCHAR* Prize=CaravanLoot::Preview(F,K);
   Require(Prize&&FCString::Stricmp(Prize,FWeaponPatterns::Name(CaravanLaw::Giltspike+K-1))==0,TEXT("Preview matches first core"));
  }
 }
 if(T>1.4f&&(F.P.Get()!=J.Profile.Get()||P.Wave!=5||P.CaravanPaid||P.CaravanCores||F.SaveFail)){
  Stop(false);return;
 }
 Key(1.54f,RT,.66f);Key(1.72f,OK);
 if(At(2.05f)){
  Require(F.Trek.Choosing(F)&&!G.Open()&&!Driftbound::Signed(P),TEXT("Held trigger ignored"));
  J.Before=F.Trek.Lane;J.Ammo=F.Ammo;J.Pin=P.DossierPin;
  Snap(TEXT("Board"));
 }
 Key(2.54f,RT);Key(2.54f,OK);
 if(At(2.83f)){
  Require(G.Page==Page::Contract&&G.Pick==J.Lead&&!Driftbound::Signed(P),TEXT("Trigger opens preview before confirm"));
  Snap(TEXT("First"));
 }
 Key(3.09f,Next);Key(3.09f,EKeys::Gamepad_RightShoulder);
 if(At(3.40f)){
  Require(G.Pick==1+J.Lead%3&&F.Trek.Lane==J.Before,TEXT("One step on simultaneous inputs"));
  Snap(TEXT("Next"));
 }
 Key(3.68f,EKeys::Right);
 if(At(4.06f)){
  Require(G.Pick==1+(J.Lead+1)%3,TEXT("Keyboard browse"));
  Snap(TEXT("Last"));
 }
 Key(4.28f,EKeys::Gamepad_LeftShoulder);Key(4.58f,Back);Key(4.58f,OK);
 if(At(4.87f))Require(!G.Open()&&F.Trek.Choosing(F)&&!Driftbound::Signed(P)&&F.Ammo==J.Ammo,
   TEXT("Back cannot sign or fire"));
 Key(5.09f,EKeys::H);
 if(At(5.32f))Require(G.Page==Page::Contract&&G.Pick==J.Lead,TEXT("Keyboard open"));
 Key(5.55f,EKeys::Escape);Key(5.95f,OK);
 if(At(6.25f))Require(!G.Open()&&!F.Trek.Choosing(F)&&Driftbound::Signed(P)&&F.Ammo==J.Ammo,TEXT("Separate confirm commits"));
 Key(6.47f,Next);Key(6.86f,Down);
 if(At(7.12f)){
  Require(F.Menu&&F.Chart&&F.Dossier.Active&&!G.Open(),TEXT("Map to dossier"));
  Snap(TEXT("Dossier"));
 }
 Key(7.35f,Y);
 if(At(7.66f)){
  Require(G.Page==Page::Field&&F.Dossier.Active,TEXT("Dossier to guide"));
  Snap(TEXT("Field"));
 }
 Key(7.82f,OK);Key(8.02f,Back);
 if(At(8.33f))Require(!G.Open()&&F.Dossier.Active&&F.Menu&&F.Chart&&P.DossierPin==J.Pin,TEXT("Dossier preserved"));
 Key(8.54f,EKeys::H);Key(8.87f,EKeys::Gamepad_Special_Right);
 if(At(9.18f)){
  Require(!G.Open()&&!F.Menu&&!F.Chart&&!F.Dossier.Active&&F.Ammo==J.Ammo&&P.DossierPin==J.Pin&&F.Ready&&!F.Dead&&!F.Clear&&Driftbound::Signed(P),
    TEXT("Menu returns to play without firing"));
  Stop(true);
 }
}
#endif
