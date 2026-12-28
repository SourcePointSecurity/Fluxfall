#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxZenith -NoGamepad -RenderOffscreen [-FluxShots]
void FluxZenithTrial(AField& F,float Previous)
{
 struct FPlayback{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Tests=0,Views=0,Gun=-1,Count=0;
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
   UE_LOG(LogTemp,Error,TEXT("Zenith complete FAIL tests=%d views=%d t=%.2f"),Run.Tests,Run.Views,T);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Zenith complete PASS tests=%d views=%d"),Run.Tests,Run.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||Run.Profile.Get()!=F.P.Get()||F.Practice||F.Proof.Active||
    F.Story||T>13||!FParse::Param(FCommandLine::Get(),TEXT("FluxZenith"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Button,float Hold=.08f){
  if(At(Time)||At(Time+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Button,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Text){
  ++Run.Tests;
  if(OK){UE_LOG(LogTemp,Display,TEXT("Zenith OK %s"),Text);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Zenith FAIL %s time=%.2f"),Text,T);}
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("One outstanding screenshot"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Run.Views;
 };
 auto& S=*F.P;auto& B=F.Zenith;
 if(At(.12f)){
  S.JourneyId=1;S.Wave=1;S.Level=1;S.Kills=2;S.CampaignSeed=757;
  S.TrekHall=S.TrekLane=S.TrekPaid=S.ZenithRank=S.ZenithPaid=0;S.Owned={0,1};S.Equipped=0;
  F.Ready=true;F.Sector();
 }
 Key(.43f,EKeys::Gamepad_RightThumbstick);
 if(At(.72f)){
  Check(B.Open&&B.Row==1&&F.Trek.Choosing(F)&&!S.TrekHall,TEXT("Open unfired contract"));
  Snap(TEXT("ZenithJourney"));
 }
 Key(.92f,EKeys::Gamepad_FaceButton_Left);
 Key(1.18f,EKeys::Gamepad_RightShoulder);
 if(At(1.47f))Check(B.Row==4&&!S.ZenithPaid&&!F.Summit.Open,TEXT("Blocked rank and jump forward"));
 Key(1.63f,EKeys::Gamepad_FaceButton_Right);
 if(At(1.94f)){
  Check(!B.Open&&F.Trek.Choosing(F)&&!F.Dungeon.Open,TEXT("Back stays at route fork"));
  S.Wave=37;S.Level=275;S.Kills=823;S.TrekPaid=9;
  S.PeakWins={3,2,1};S.PeakStars={2,1,0};S.DungeonReceipts={2,2,2};S.DungeonAscended=7;
  for(int Z=0;Z<3;++Z)S.Owned.AddUnique(AuroraBook::Weapon(Z));
  S.CacheWave=0;F.Sector();Run.Count=S.Owned.Num();Run.Gun=Rankbook::Offer(S,1).Id;
 }
 Key(2.32f,EKeys::Gamepad_RightThumbstick);
 Key(2.32f,EKeys::Gamepad_FaceButton_Left,.37f);
 if(At(2.95f)){
  Check(B.Open&&!S.ZenithPaid&&B.Row==1&&Run.Gun>=0&&Rankbook::History(S).Rank==9,TEXT("Catch up and suppress held X"));
  Snap(TEXT("ZenithCatchup"));
 }
 Key(3.22f,EKeys::Gamepad_FaceButton_Left,.48f);
 if(At(3.94f)){
  Check(B.Open&&S.ZenithPaid==1&&S.Owned.Num()==Run.Count+1&&S.Owned.Contains(Run.Gun)&&
   S.Equipped==0&&S.DungeonAscended==7,TEXT("Held X consumes one and preserves build"));
  Snap(TEXT("ZenithClaim"));
 }
 Key(4.19f,EKeys::Gamepad_DPad_Down);
 Key(4.44f,EKeys::Gamepad_FaceButton_Left);
 Key(4.44f,EKeys::Gamepad_FaceButton_Right);
 if(At(4.72f))Check(!B.Open&&S.ZenithPaid==1&&!F.Summit.Open,TEXT("Cancel wins claim chord"));
 Key(4.96f,EKeys::T);
 Key(5.26f,EKeys::F);
 if(At(5.54f))Check(B.Open&&S.ZenithPaid==2&&B.Row==2,TEXT("Keyboard claim"));
 Key(5.72f,EKeys::E);Key(5.99f,EKeys::E);Key(6.26f,EKeys::Down);
 if(At(6.6f)){
  Check(B.Row==9&&S.ZenithPaid==2&&S.Owned.Num()==Run.Count+2,TEXT("Highest rank path"));
  Snap(TEXT("ZenithApex"));
 }
 Key(6.84f,EKeys::Escape);Key(7.14f,EKeys::Gamepad_FaceButton_Left);
 if(At(7.48f))Check(!B.Open&&F.Summit.Open&&!F.Dungeon.Open,TEXT("Summit still owns X at junction"));
 Key(7.65f,EKeys::Gamepad_FaceButton_Right);Key(7.98f,EKeys::V);
 if(At(8.32f))Check(!B.Open&&!F.Summit.Open&&F.Dungeon.Open,TEXT("Dungeon still owns V"));
 Key(8.57f,EKeys::Escape);
 if(At(8.95f)){
  Check(!B.Open&&!F.Summit.Open&&!F.Dungeon.Open&&F.Trek.Choosing(F)&&S.Wave==37&&!S.TrekHall&&
   S.ZenithPaid==2&&S.PeakWins[0]==3&&S.DungeonReceipts[1]==2,TEXT("Signed state and prior receipts untouched"));
  End(!Gallery||Run.Views==4);
 }
}
#endif
