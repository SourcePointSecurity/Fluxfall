#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxDepartures -NoGamepad -RenderOffscreen [-FluxShots]
void FluxDeparturesTrial(AField& F,float Previous)
{
 struct FPlayback{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Tests=0,Views=0,Metal=0;
  FFluxPreset Worn,Saved;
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
   UE_LOG(LogTemp,Error,TEXT("Departures complete FAIL tests=%d views=%d t=%.2f"),Run.Tests,Run.Views,T);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Departures complete PASS tests=%d views=%d"),Run.Tests,Run.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||Run.Profile.Get()!=F.P.Get()||F.Practice||F.Proof.Active||
    F.Story||T>24||!FParse::Param(FCommandLine::Get(),TEXT("FluxDepartures"))||
    !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Button,float Hold=.08f){
  if(At(Time)||At(Time+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Button,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Text){
  ++Run.Tests;
  if(OK){UE_LOG(LogTemp,Display,TEXT("Departures OK %s"),Text);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Departures FAIL %s time=%.2f"),Text,T);}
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
  F.Trek.Lane=Driftbound::Temper;F.Trek.Chosen=1;
  FLoadoutRules::Repair(P);
  Run.Metal=P.Alloy;Run.Saved=Run.Worn=FLoadoutRules::Capture(P,0);
  Run.Saved.Gun=1;
  P.Presets[0]=Run.Saved;
  Check(FLoadoutRules::Blocked(F).IsEmpty(),TEXT("Synthetic lobby supports loadout swaps"));
 }

 auto& Hub=W.Hub;
 auto& N=Hub.Nav;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,T-Previous,1,FPlatformTime::Cycles64()));};
 Axis(EKeys::Gamepad_LeftTriggerAxis,(T>.31f&&T<.86f)||(T>1.16f&&T<1.38f)||(T>19.85f&&T<20.17f)?1.f:0.f);
 Axis(EKeys::Gamepad_LeftX,T>19.74f&&T<20.33f?.85f:0.f);
 const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,
  X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top,
  L3=EKeys::Gamepad_LeftThumbstick,R3=EKeys::Gamepad_RightThumbstick,
  LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
 Key(.46f,EKeys::Gamepad_Special_Right);
 if(At(.78f)){
  Check(Safe()&&W.Open&&!N.Open,TEXT("LT held on contracts cannot open a second board"));
  Snap(TEXT("DepartureAtlas"));
 }
 if(At(1.45f)){
  Check(Safe()&&W.Open&&N.Open&&N.Place==Departure::Keeps,TEXT("Fresh trigger reveals keep options"));
  Snap(TEXT("DepartureFirst"));
 }
 Key(1.60f,Y);Key(1.92f,EKeys::Enter);
 if(At(2.09f)){
  Check(N.Help&&N.Open&&Safe(),TEXT("Help consumes accept"));Snap(TEXT("DepartureHelp"));
 }
 Key(2.28f,B);
 Key(2.60f,EKeys::Gamepad_DPad_Down);Key(2.91f,EKeys::Gamepad_DPad_Left);
 if(At(3.11f)){
  Check(!N.Help&&N.Place==Departure::Theatre&&Hub.Cards[Departure::Theatre].Locked,TEXT("Theatre explains the sector five gate"));
  Snap(TEXT("DepartureLock"));
 }
 Key(3.31f,A,.34f);
 if(At(3.54f))Check(!W.Open&&F.Opera.Board&&!F.Opera.Active()&&Safe()&&!P.OperaAct,TEXT("Locked Theatre can be inspected without signing"));
 Key(3.96f,B);
 if(At(4.21f))Check(W.Open&&!N.Open&&!F.Opera.Board,TEXT("Theatre back to Atlas"));
 Key(4.36f,LB);
 if(At(4.56f))Check(F.Lantern.Reading&&!W.Open&&Safe(),TEXT("Historic LB shortcut"));
 Key(4.70f,B);Key(5.00f,X);
 if(At(5.21f))Check(F.Estuary.Board&&!W.Open&&Safe(),TEXT("Historic X shortcut"));
 Key(5.34f,B);Key(5.69f,EKeys::L);
 Key(6.00f,EKeys::Up);Key(6.29f,EKeys::Left);
 if(At(6.49f)){
  Check(N.Open&&N.Place==Departure::Builds&&P.QuickEnabled&&F.Trek.Lane==Driftbound::Temper&&F.Trek.Chosen==1,
   TEXT("Builds from Atlas with R3 quickdraw enabled"));Snap(TEXT("DeparturePrep"));
 }
 Key(6.62f,A,.46f);
 if(At(6.89f))Check(Hub.Dressing&&F.Builds.Active&&!Hub.Release&&!F.Quick.Active&&F.Menu&&F.HeroPage&&P.Equipped==0,TEXT("Opening hold cannot wear a saved kit"));
 Key(7.30f,L3);Key(7.60f,EKeys::Gamepad_DPad_Right);
 if(At(7.78f))Check(F.Builds.Guided&&F.Builds.BossPlan&&!F.Builds.Armed,TEXT("Compare boss build"));
 Key(7.94f,B);Key(8.28f,R3);
 if(At(8.49f))Check(F.Loom.Board.Active&&!F.Quick.Active&&!F.Zenith.Open,TEXT("R3 opens Loom only"));
 Key(8.64f,B);
 Key(8.96f,B);Key(8.96f,A,.24f);
 if(At(9.12f)){
  Check(Safe()&&W.Open&&N.Open&&!Hub.Dressing&&!F.Menu&&!F.Builds.Active&&!F.LoadoutPreview&&N.Place==Departure::Builds&&
   P.Equipped==0&&FLoadoutRules::Same(Run.Worn,FLoadoutRules::Capture(P,0))&&FLoadoutRules::Same(Run.Saved,P.Presets[0])&&
   F.Trek.Lane==Driftbound::Temper&&F.Trek.Chosen==1&&!P.ZenithPaid&&P.Alloy==Run.Metal,
   TEXT("Compare and back preserve both kit and pending unsigned choices"));
 }
 Key(9.41f,EKeys::SpaceBar);Key(9.78f,EKeys::Enter);
 if(At(10.02f))Check(Safe()&&N.Open&&!F.Builds.Active&&P.Equipped==1&&F.Swap<=0&&FLoadoutRules::Blocked(F).IsEmpty()&&
   F.Trek.Chosen==1&&P.Alloy==Run.Metal,TEXT("Deliberate recall returns equipped and available"));
 Key(10.23f,EKeys::Escape);Key(10.52f,EKeys::L);
 Key(10.82f,EKeys::Right);Key(11.11f,RB);Key(11.40f,EKeys::Enter,.31f);
 if(At(11.60f))Check(Safe()&&F.Dungeon.Open&&F.Dungeon.Row==1&&!W.Notes.Open()&&!W.Open,TEXT("Cycle to locked Cinder Bore and inspect"));
 Key(11.92f,B);Key(12.24f,EKeys::M);Key(12.55f,EKeys::L);Key(12.87f,EKeys::Left);Key(13.21f,EKeys::Enter);
 if(At(13.41f))Check(Safe()&&F.Summit.Open&&F.Summit.Row==0&&!W.Open,TEXT("Summit details"));
 Key(13.55f,B);Key(13.90f,EKeys::M);Key(14.23f,EKeys::L);Key(14.57f,EKeys::Up);Key(14.90f,A);
 if(At(15.12f))Check(Safe()&&F.Vigil.Open&&!W.Open,TEXT("Scoring details"));
 Key(15.25f,EKeys::Escape);Key(15.60f,EKeys::M);Key(15.92f,EKeys::L);
 Key(16.22f,EKeys::Up);Key(16.51f,EKeys::Right);Key(16.80f,A);
 if(At(17.01f))Check(Safe()&&F.Zenith.Open&&!P.ZenithPaid&&!W.Open,TEXT("Rank rewards unpaid"));
 Key(17.14f,B);Key(17.50f,EKeys::M);Key(17.80f,EKeys::L);Key(18.12f,RB);Key(18.45f,A,.41f);
 if(At(18.72f))Check(Safe()&&!W.Open&&!F.Trek.Neutral&&F.Trek.Lane==Driftbound::Temper&&P.Owned.Num()==2&&P.Alloy==Run.Metal,
  TEXT("Highlight Mastery without signing or spending"));
 if(At(19.15f)){
  P.Wave=5;P.CacheWave=0;P.TrekPaid=1;P.Level=16;P.Kills=50;
  Playbill::Repair(P);Playbill::FPass Pass;
  Check(Playbill::Sign(P,0,0,Pass),TEXT("Book synthetic ticket"));
  for(int I=0;I<4;I++)Check(Playbill::Bank(P,Pass,30.f),TEXT("Seal an act"));
  F.Sector();
  Check(FOperaTravel::Checkpoint(P)==4,TEXT("Stored chest still valid after sector reload"));
 }
 Key(19.49f,EKeys::Gamepad_Special_Right);
 if(At(20.29f)){
  Check(Safe()&&N.Open&&N.Place==Departure::Theatre&&Hub.Pick==N.Place&&Hub.Cards[N.Place].Ready&&!Hub.Cards[N.Place].Locked,
   TEXT("Stored chest leads even with incidental stick input and ranks due"));
  Snap(TEXT("DepartureEncore"));
 }
 Key(20.62f,A,.41f);
 if(At(20.89f))Check(Safe()&&F.Opera.Board&&!F.Opera.Active()&&!W.Open&&FOperaTravel::Checkpoint(P)==4&&
  P.Owned.Num()==2&&P.Alloy==Run.Metal&&!P.ZenithPaid,TEXT("Return to the theatre without consuming a chest"));
 Key(21.31f,B);
 if(At(21.63f)){
  Check(W.Open&&!N.Open&&Safe()&&FOperaTravel::Checkpoint(P)==4,TEXT("Back out without forfeiting the prize"));
  End(!Gallery||Run.Views==6);
 }
}
#endif
