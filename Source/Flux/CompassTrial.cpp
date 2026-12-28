#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxCompass -NoGamepad -RenderOffscreen [-FluxShots]
void FluxCompassTrial(AField& F,float Previous)
{
 struct FPlayback{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Tests=0,Views=0,Metal=0;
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
   UE_LOG(LogTemp,Error,TEXT("Compass complete FAIL tests=%d views=%d t=%.2f"),Run.Tests,Run.Views,T);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Compass complete PASS tests=%d views=%d"),Run.Tests,Run.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||Run.Profile.Get()!=F.P.Get()||F.Practice||F.Proof.Active||
    F.Story||T>24||!FParse::Param(FCommandLine::Get(),TEXT("FluxCompass"))||
    !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Button,float Hold=.08f){
  if(At(Time)||At(Time+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Button,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Text){
  ++Run.Tests;
  if(OK){UE_LOG(LogTemp,Display,TEXT("Compass OK %s"),Text);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Compass FAIL %s time=%.2f"),Text,T);}
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("One outstanding screenshot"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Run.Views;
 };

 auto& P=*F.P;auto& W=F.Trek.Routes;
 auto Safe=[&](){return F.Trek.Choosing(F)&&P.TrekHall==0&&!P.PeakAt&&!F.Dungeon.Active()&&!F.Summit.Active();};
 if(At(.12f)){
  P.JourneyId=1;P.Wave=1;P.Level=1;P.Kills=0;P.CampaignSeed=F.Seed=757;
  P.CacheWave=P.TrekHall=P.TrekLane=P.TrekPaid=P.ZenithRank=P.ZenithPaid=0;
  P.Owned={0,1};P.Equipped=0;P.PeakWins.Init(0,3);P.PeakStars.Init(0,3);
  P.DungeonReceipts.Init(0,3);P.DungeonStops.Init(FDungeonRecord{},3);
  P.RepairQuick();P.QuickFill(0);P.QuickEnabled=true;
  F.Ready=true;F.Sector();
  Run.Metal=P.Alloy;
 }
 auto& Hub=W.Hub;
 auto& N=Hub.Nav;
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 const auto LT=EKeys::Gamepad_LeftTriggerAxis;
 const auto X=EKeys::Gamepad_FaceButton_Left,B=EKeys::Gamepad_FaceButton_Right;
 const auto L3=EKeys::Gamepad_LeftThumbstick;
 PC->InputKey(FInputKeyEventArgs(nullptr,Pad,LT,T>.86f&&T<1.16f?.94f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 Key(.42f,EKeys::Gamepad_Special_Right);
 if(At(1.31f)){
  Check(Safe()&&W.Open&&N.Open&&!Hub.Gear.PartsOpen&&!Hub.Gear.DefenseOpen&&
    Hub.Suggested(Departure::Keeps)&&P.Wave==1,TEXT("First keep, both gear trips show the sector five requirement"));
  Snap(TEXT("CompassFirst"));
 }
 Key(1.57f,EKeys::Gamepad_RightShoulder);
 if(At(1.78f)){
  Check(!Hub.Suggested(Departure::Keeps)&&N.Open&&Safe(),TEXT("Other contract cannot inherit the suggested badge"));
  Snap(TEXT("CompassOption"));
 }
 Key(1.96f,EKeys::Gamepad_LeftShoulder);
 Key(2.26f,L3);Key(2.26f,X);
 if(At(2.46f))Check(Safe()&&N.Open&&Hub.Suggested(Departure::Keeps)&&!F.Redoubt.Board&&!F.Passage.Board,
  TEXT("Ambiguous shortcuts open neither desk"));
 Key(2.72f,L3,.22f);
 if(At(3.04f))Check(F.Redoubt.Board&&!F.Redoubt.Active()&&!RedoubtBank::Held(P)&&Safe(),TEXT("Locked preview only"));
 Key(3.28f,B);
 if(At(3.55f))Check(N.Open&&Safe()&&!F.Redoubt.Board,TEXT("Back to Departures"));
 Key(3.82f,EKeys::Escape);Key(4.09f,EKeys::Escape);
 if(At(4.45f)){
  Check(!N.Open&&!W.Open&&Safe()&&!P.ZenithPaid,TEXT("Back twice signs nothing"));
  P.Wave=5;P.TrekPaid=1;P.Level=22;P.Kills=44;P.CacheWave=0;
  P.TrekRepair();PassageBook::Repair(P);RedoubtBank::Repair(P);F.Sector();
 }
 Key(4.85f,EKeys::M);Key(5.21f,EKeys::L);
 if(At(5.5f)){
  Check(N.Open&&Hub.Gear.DefenseOpen&&Hub.Gear.PartsOpen&&!Hub.Gear.Room&&!Hub.Gear.Wave&&
   N.Place==Departure::Rewards&&!P.ZenithPaid&&Safe(),TEXT("Freshly unlocked choices and rank parcel retain priority"));
  Snap(TEXT("CompassGear"));
 }
 Key(5.94f,EKeys::R);
 if(At(6.16f))Check(F.Passage.Board&&!F.Passage.Active()&&!PassageBook::Held(P)&&Safe(),TEXT("R opens only the armor desk"));
 Key(6.4f,EKeys::Escape);
 Key(6.74f,EKeys::T);
 if(At(6.95f))Check(F.Redoubt.Board&&!F.Redoubt.Active()&&!RedoubtBank::Held(P)&&Safe(),TEXT("T opens only the weapon desk"));
 Key(7.12f,EKeys::Escape);Key(7.46f,EKeys::Escape);Key(7.79f,EKeys::Escape);
 if(At(8.15f)){
  Check(!N.Open&&!W.Open&&Safe()&&!P.ZenithPaid&&P.Alloy==Run.Metal,TEXT("Browsing never pays, signs or spends"));
  // Establish both independent saved orders. Travel still requires a desk input.
  P.Wave=37;P.TrekPaid=9;P.Level=85;P.CacheWave=0;P.TrekRepair();
  const int Part=PassageBook::Seek(PassageBook::Bag(P),8,1);
  Check(PassageBook::Sign(P,1,Part,1),TEXT("Reserve armor order"));
  auto Trip=PassageBook::Read(P);
  Check(PassageBook::Stamp(P,Trip,9000,false,false)&&PassageBook::Stamp(P,Trip,6000,false,false),TEXT("Save chest"));
  RedoubtBank::FPass Hold;RedoubtBank::FPrize Earned;
  Check(RedoubtBank::Sign(P,0,18,0,Hold)&&RedoubtBank::Bank(P,Hold,96,false,Earned),TEXT("Save wave two"));
  F.Sector();
 }
 Key(8.50f,EKeys::Gamepad_Special_Right);Key(8.84f,EKeys::L);
 if(At(9.19f)){
  Check(Safe()&&N.Open&&Hub.Gear.Room==3&&Hub.Gear.Wave==2&&Hub.Gear.Length==18&&Hub.Gear.Gun==0&&
   Hub.Gear.Target==PassageBook::Quote(P,PassageBook::Read(P)).Part,TEXT("Both live receipts survive sector creation"));
  Snap(TEXT("CompassSaved"));
 }
 Key(9.58f,X);
 if(At(9.83f))Check(F.Passage.Board&&!F.Passage.Active()&&F.Passage.Focus==Hub.Gear.Target,TEXT("No implicit claim"));
 Key(10.06f,B);Key(10.38f,L3);
 if(At(10.63f))Check(F.Redoubt.Board&&!F.Redoubt.Active()&&F.Redoubt.Focus==Hub.Gear.Gun,TEXT("No implicit resume"));
 Key(10.85f,B);
 if(At(11.22f)){
  Check(Safe()&&N.Open&&RedoubtBank::Read(P).Wave==2&&PassageBook::Read(P).Room==3&&
   !P.ZenithPaid&&P.Owned.Num()==2&&P.Alloy==Run.Metal,TEXT("Close desks without spending, launching or changing gear"));
  End(!Gallery||Run.Views==4);
 }
}
#endif
