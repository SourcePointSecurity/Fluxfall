#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxWayfinder -NoGamepad -RenderOffscreen [-FluxShots]
void FluxWayfinderTrial(AField& F,float Previous)
{
 struct FPlayback{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Tests=0,Views=0,Pick=-1;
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
   UE_LOG(LogTemp,Error,TEXT("Wayfinder complete FAIL tests=%d views=%d t=%.2f"),Run.Tests,Run.Views,T);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Wayfinder complete PASS tests=%d views=%d"),Run.Tests,Run.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||Run.Profile.Get()!=F.P.Get()||F.Practice||F.Proof.Active||
    F.Story||T>19||!FParse::Param(FCommandLine::Get(),TEXT("FluxWayfinder"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Button,float Hold=.08f){
  if(At(Time)||At(Time+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Button,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Text){
  ++Run.Tests;
  if(OK){UE_LOG(LogTemp,Display,TEXT("Wayfinder OK %s"),Text);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Wayfinder FAIL %s time=%.2f"),Text,T);}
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
  F.Ready=true;F.Sector();
 }
 Key(.45f,EKeys::Gamepad_Special_Right);
 Key(.45f,EKeys::Gamepad_FaceButton_Bottom,.36f);
 if(At(.67f)){
  Check(Safe()&&W.Open&&!W.Focus.Neutral&&W.Focus.Row==RouteCompass::Discovery,TEXT("Opening beats held sign"));
  Snap(TEXT("AtlasFirst"));
 }
 Key(1.08f,EKeys::Gamepad_DPad_Down);
 Key(1.08f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(1.27f))Check(Safe()&&W.Open&&W.Focus.Row==RouteCompass::Mastery,TEXT("Movement beats activation"));
 Key(1.42f,EKeys::Gamepad_FaceButton_Bottom,.4f);
 if(At(1.68f))Check(Safe()&&!W.Open&&!F.Trek.Neutral&&F.Trek.Lane==2,TEXT("Highlight Mastery without signing"));
 Key(2.07f,EKeys::M);
 Key(2.36f,EKeys::Gamepad_DPad_Down);
 Key(2.63f,EKeys::Gamepad_DPad_Down);
 if(At(2.83f)){
  Check(W.Open&&W.Focus.Row==RouteCompass::Dungeon&&W.Focus.Site==0&&W.Survey.Accessible[0],TEXT("Starter signature route"));
  Snap(TEXT("AtlasSignature"));
 }
 Key(3.07f,EKeys::Gamepad_DPad_Right);
 Key(3.38f,EKeys::Gamepad_FaceButton_Bottom,.31f);
 if(At(3.58f))Check(Safe()&&F.Dungeon.Open&&F.Dungeon.Row==1&&!W.Open&&!FDungeonTrail::Available(P,1),
   TEXT("Inspect Cinder Bore without booking"));
 Key(3.91f,EKeys::Gamepad_Special_Right);
 if(At(4.09f))Check(!W.Open&&F.Dungeon.Open&&Safe(),TEXT("Existing modal has priority"));
 Key(4.24f,EKeys::Gamepad_FaceButton_Right);
 Key(4.56f,EKeys::M);
 Key(4.83f,EKeys::Up);
 Key(5.06f,EKeys::Up);
 Key(5.29f,EKeys::Up);
 Key(5.52f,EKeys::Left);
 if(At(5.71f)){
  Check(W.Open&&W.Focus.Row==RouteCompass::Summit&&W.Focus.PeakSite==2,TEXT("Wrap to Celestial Loom"));
  Snap(TEXT("AtlasLocks"));
 }
 Key(5.91f,EKeys::Enter,.32f);
 if(At(6.14f))Check(F.Summit.Open&&F.Summit.Row==2&&!W.Open&&Safe(),TEXT("Locked Summit opens its own preview"));
 Key(6.47f,EKeys::Escape);
 Key(6.78f,EKeys::M);
 Key(7.08f,EKeys::Up);
 Key(7.35f,EKeys::Up);
 Key(7.6f,EKeys::Enter);
 if(At(7.78f))Check(F.Vigil.Open&&!W.Open&&!F.Vigil.SelectedTier()&&Safe(),TEXT("Scoring stays opt-in"));
 Key(7.94f,EKeys::Gamepad_FaceButton_Right);
 if(At(8.22f)){P.Kills=10;Check(Safe()&&!F.Vigil.Open,TEXT("Still at the junction"));}
 Key(8.41f,EKeys::Gamepad_Special_Right);
 if(At(8.64f)){
  Check(W.Open&&W.Focus.Row==RouteCompass::Parcels&&W.Parcel.Number==1,TEXT("Parcel before optional steps"));
  Snap(TEXT("AtlasParcel"));
 }
 Key(8.88f,EKeys::Gamepad_FaceButton_Bottom,.33f);
 if(At(9.16f))Check(F.Zenith.Open&&!P.ZenithPaid&&Safe()&&P.Owned.Num()==2,TEXT("Opening ranks cannot claim"));
 Key(9.48f,EKeys::Gamepad_FaceButton_Right);
 if(At(9.79f)){
  P.Wave=13;P.Level=52;P.TrekPaid=3;P.CacheWave=0;
  P.ZenithRank=P.ZenithPaid=3;
  P.DungeonStops[2].Run=1;P.DungeonStops[2].Chamber=1;P.DungeonStops[2].Cabinets=1;
  F.Sector();
 }
 Key(10.12f,EKeys::Gamepad_Special_Right);
 if(At(10.34f)){
  Check(Safe()&&W.Open&&W.Focus.Site==2&&W.Tip.Why==RouteCompass::Resume,TEXT("Return to room two"));
  Snap(TEXT("AtlasReturn"));
 }
 Key(10.56f,EKeys::Gamepad_DPad_Left);
 Key(10.84f,EKeys::Gamepad_FaceButton_Top);
 Key(11.13f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(11.33f)){
  Check(!W.Open&&F.Dungeon.Open&&F.Dungeon.Row==2&&Safe()&&P.DungeonStops[2].Cabinets==1,
   TEXT("Suggested restores saved room with cache"));
 }
 Key(11.55f,EKeys::Gamepad_FaceButton_Right);
 if(At(11.85f)){
  P.DungeonStops[2]=FDungeonRecord{};
  Check(P.DungeonPay(0,1,false)==407,TEXT("Real signature grant in transient fixture"));
  P.ZenithRank=P.ZenithPaid=4;
 }
 Key(12.05f,EKeys::M);
 if(At(12.27f)){
  Check(W.Open&&W.Focus.Row==RouteCompass::Summit&&W.Focus.PeakSite==0,TEXT("Reachable rank five target"));
  Run.Pick=W.Offers[0];
  Snap(TEXT("AtlasPeak"));
 }
 Key(12.54f,EKeys::Enter);
 if(At(12.76f))Check(F.Summit.Open&&F.Summit.Row==0&&Run.Pick>=0&&F.Summit.Pick==Run.Pick&&Safe(),
  TEXT("Preview and available Summit propose identical gun"));
 Key(13.02f,EKeys::Escape);
 Key(13.33f,EKeys::M);
 Key(13.62f,EKeys::Down);
 Key(13.91f,EKeys::Down);
 Key(14.20f,EKeys::Down);
 Key(14.49f,EKeys::Enter,.32f);
 if(At(14.74f)){
  Check(!W.Open&&Safe()&&F.Trek.Lane==1&&P.ZenithPaid==4,TEXT("Discovery highlighted with no commitment"));
  End(!Gallery||Run.Views==6);
 }
}
#endif
