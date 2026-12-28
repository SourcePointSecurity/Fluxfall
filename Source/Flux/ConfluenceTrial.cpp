#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PassagePlan.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxConfluence -NoGamepad -RenderOffscreen [-FluxShots]
void FluxConfluenceTrial(AField& F,float Previous)
{
 struct FPlayback{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Tests=0,Views=0,XP=0;
  bool Done=false;
 };
 static FPlayback Run;
 if(Previous<=0||Run.Owner.Get()!=&F){Run=FPlayback{};Run.Owner=&F;Run.Profile=F.P.Get();}
 if(Run.Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto End=[&](bool Pass){
  Run.Done=true;
  if(!Pass||F.TrialFail){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Confluence complete FAIL tests=%d views=%d t=%.2f"),Run.Tests,Run.Views,T);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Confluence complete PASS tests=%d views=%d"),Run.Tests,Run.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||Run.Profile.Get()!=F.P.Get()||F.Practice||F.Proof.Active||
    F.Story||T>24||!FParse::Param(FCommandLine::Get(),TEXT("FluxConfluence"))||
    !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Button,float Hold=.08f){
  if(At(Time)||At(Time+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Button,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Text){
  ++Run.Tests;
  if(OK){UE_LOG(LogTemp,Display,TEXT("Confluence OK %s"),Text);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Confluence FAIL %s time=%.2f"),Text,T);}
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("One outstanding screenshot"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Run.Views;
 };

 auto& P=*F.P;auto& W=F.Trek.Routes;
 auto Safe=[&](){return P.Wave==5&&P.JourneyId==1&&P.TrekPaid==1&&!P.TrekLane&&!P.TrekHall&&!P.PeakAt;};
 if(At(.12f)){
  P.JourneyId=1;P.Wave=5;P.Level=24;P.CampaignSeed=F.Seed=7;
  P.CacheWave=P.TrekLane=P.TrekHall=0;P.TrekPaid=1;
  P.ConfluenceBook.Reset();P.RedoubtRun.Reset();P.RedoubtMedals.Init(0,6);
  P.RedoubtSerial=0;P.RedoubtThrough=0;
  P.Owned={0,1};P.Equipped=0;
  P.GunXP.Init(0,P.GunCount());P.Rolls.SetNum(P.GunCount());
  PassageBook::Release(P);PassageBook::Repair(P);RedoubtBank::Repair(P);
  P.RepairQuick();P.QuickFill(0);P.QuickEnabled=true;
  F.Ready=true;F.Sector();
 }
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 const auto OK=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto Draw=Confluence::Preview(P);
 const bool Pull=(T>2.86f&&T<3.12f)||(T>4.9f&&T<6.18f);
 PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_LeftTriggerAxis,Pull?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 Key(.49f,EKeys::Gamepad_Special_Right);
 if(At(.92f)){
  Check(Safe()&&W.Open&&Draw.Live&&Draw.Marked<0&&Draw.Offer.Has(Confluence::Wardrobe)&&
    Draw.Offer.Has(Confluence::Battery),TEXT("Atlas shows both fixtures before earning a stamp"));
  Snap(TEXT("ConfluenceStart"));
 }
 Key(1.15f,B);
 if(At(1.66f)){
  // A disposable first ticket uses the complete bank, including ordinary
  // waves and a duplicate request. The physical second return is interactive.
  RedoubtBank::FPass Visit;
  const int Part=PassageBook::Seek(PassageBook::Bag(P),8,1);
  if(!RedoubtBank::Sign(P,0,6,0,Visit)||!PassageBook::Sign(P,1,Part,1)){End(false);return;}
  auto Tix=PassageBook::Read(P);
  Check(PassageBook::Stamp(P,Tix,6000,false,false)&&PassageBook::Stamp(P,Tix,7000,false,false),TEXT("Independent armor chest reserved"));
  RedoubtBank::FPrize Prize;
  for(int I=1;I<=6;++I){
   Visit=RedoubtBank::Read(P);
   const auto Slip=Confluence::Observe(P,Confluence::Battery);
   if(!RedoubtBank::Bank(P,Visit,96,false,Prize)){End(false);return;}
   F.Trek.BonusCard.Deposit(F,Slip);
   if(Confluence::Preview(P).Marked!=(I==6?Confluence::Battery:-1)){End(false);return;}
   Check(!RedoubtBank::Bank(P,Visit,96,false,Prize)&&Slip.Finish(P)==Confluence::EChange::None,
     TEXT("Checkpoint rejects repeat bank and repeated award"));
  }
  Run.XP=P.GunXP[0];
  P.Equipped=1;P.CacheWave=0;F.Sector();
 }
 Key(2.04f,EKeys::M);
 if(At(2.43f)){
  Check(Safe()&&W.Open&&Draw.Marked==Confluence::Battery&&P.Equipped==1&&Draw.Target==0&&Draw.Round==0,
    TEXT("Original target survives a weapon swap and sector construction"));
  Snap(TEXT("ConfluenceMarked"));
 }
 Key(3.46f,EKeys::Gamepad_FaceButton_Left);
 if(At(3.73f))Check(F.Passage.Board&&Safe()&&!F.Passage.Active(),TEXT("Departures X opens the saved Passage"));
 Key(3.93f,OK);
 if(At(4.4f)){
  const auto* Site=PassagePlan::Read(F.GetWorld());
  if(!Site||!F.Passage.Active()||F.Passage.Ticket.Room!=3){End(false);return;}
  F.SetActorLocation(Site->Chest+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  F.GetCharacterMovement()->StopMovementImmediately();
  PC->SetControlRotation((Site->Boss-Site->Chest).Rotation());
 }
 if(At(6.55f))Check(F.Passage.Choosing&&!F.Passage.Confirm&&P.GunXP[0]==Run.XP,TEXT("Aim opens the unpaid chest"));
 Key(6.76f,OK,.45f);
 if(At(7.32f))Check(F.Passage.Confirm&&P.GunXP[0]==Run.XP,TEXT("Hold cannot commit"));
 Key(7.48f,B);
 if(At(7.77f))Check(!F.Passage.Confirm&&F.Passage.Choosing&&Draw.Round==0,TEXT("Cancel keeps one stamp"));
 Key(8.f,OK);Key(8.42f,EKeys::Enter);
 if(At(9.98f)){
  const auto* R=P.Findings.At(0);
  Check(F.Passage.Collected&&Safe()&&Draw.Round==1&&Draw.Last.ID==0&&Draw.Last.XP==400&&
    P.GunXP[0]==Run.XP+400&&F.Trek.BonusCard.Bonus&&R&&R->Source==VaultTrail::ESource::Confluence,
    TEXT("A fresh Enter commits the chest and exactly one award to gun zero"));
  Snap(TEXT("ConfluencePaid"));
 }
 Key(15.08f,EKeys::Gamepad_Special_Right);
 if(At(15.57f)){
  Check(W.Open&&Safe()&&Draw.Round==1&&Draw.Marked<0&&!PassageBook::Held(P)&&!RedoubtBank::Held(P)&&
    P.GunXP[0]==Run.XP+400&&Draw.Last.ID==0,TEXT("New rotation and latest award survive the return to Atlas"));
  Snap(TEXT("ConfluenceNext"));
 }
 if(At(16.07f))End(!Gallery||Run.Views==4);
}
#endif
