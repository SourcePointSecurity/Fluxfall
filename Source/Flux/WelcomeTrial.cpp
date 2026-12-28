#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxWelcome -NoGamepad -RenderOffscreen [-FluxShots]
void FluxWelcomeTrial(AField& F,float Previous)
{
 using namespace FluxJourney;
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Original,Trip;
  int Views=0,Start=-1;
  bool Done=false;
 };
 static FRun Run;
 if(Run.Owner.Get()!=&F||Previous<=0){Run={};Run.Owner=&F;}
 if(Run.Done)return;
 const float Time=F.Clock;
 auto Stop=[&](bool OK){
  Run.Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Welcome complete FAIL t=%.2f views=%d"),Time,Run.Views);}
  else{UE_LOG(LogTemp,Display,TEXT("Welcome complete PASS views=%d"),Run.Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Proof.Active||!PC||!F.P||
    F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.SaveFail||F.TrialFail||Time>17||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxWelcome"))||
    !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&Time>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.08f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,
    At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Welcome OK %s"),Label);return;}
  UE_LOG(LogTemp,Error,TEXT("Welcome FAILED %s mode=%d sector=%d t=%.2f"),Label,F.P->JourneyId,F.P->Wave,Time);
  F.TrialFail=true;
 };
 auto Capture=[&](const TCHAR* Label){
  ++Run.Views;
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Welcome"))+Label+TEXT(".png")),false,false);
 };
 const auto Up=EKeys::Gamepad_DPad_Up,Down=EKeys::Gamepad_DPad_Down;
 const auto Left=EKeys::Gamepad_DPad_Left,Right=EKeys::Gamepad_DPad_Right;
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left;
 auto& Book=F.Lighthouse.Book;
 auto& Atlas=F.Trek.Routes;
 auto& Hub=Atlas.Hub;
 if(At(.22f)){
  if(F.Ready||F.Menu||F.P->JourneyId!=Campaign||F.P->CampaignSeed!=757){Stop(false);return;}
  Run.Original=F.P.Get();
  // Start as a returning player. Only the disposable title profile is changed.
  F.P->Kills=75;F.P->Level=4;
  F.Lighthouse=FLighthouse{};F.Lighthouse.Begin(F);
  Check(!Book.Fresh&&F.Deck.Visible,TEXT("Returning Campaign"));
 }
 Key(.44f,Up);Key(.72f,Right);Key(1.f,A);
 if(At(1.38f)){
  Check(!F.Ready&&F.Deck.Visible&&F.Trek.Mode(F)&&Book.Teaching(1)&&!Book.Seen&&!Book.Queue,
   TEXT("Fresh Expedition has its own lessons"));
  Run.Trip=F.P.Get();Capture(TEXT("Title"));
  // Feed movement and an interrupted first pickup into the regular guide.
  BeaconGuide::Frame S;S.Wave=1;S.Moving=S.Firing=S.NewGun=S.Danger=true;
  Book.Tick(S,.02f);
 }
 Key(1.65f,Down);
 if(At(1.98f)){Check(F.Menu&&Book.Page==0,TEXT("Field guide"));Capture(TEXT("Guide"));}
 Key(2.17f,X);Key(2.45f,B);
 if(At(2.69f))Check(!F.Menu&&Book.Muted&&!Book.Active(),TEXT("Session mute"));
 Key(2.83f,Up);Key(3.11f,Left);Key(3.39f,A);
 if(At(3.73f))Check(F.P.Get()==Run.Original.Get()&&!Book.Fresh&&Book.Muted&&!Book.Queue&&!Book.Seen&&
  !F.Lighthouse.Lessons.NewGun(F.P->Owned.Num()),TEXT("Original profile excludes the Expedition pickup"));
 Key(3.90f,Up);Key(4.18f,Left);Key(4.46f,A);
 if(At(4.82f))Check(F.P->JourneyId==Swarm&&Book.Fresh&&Book.Muted&&!Book.Seen&&!Book.Queue,
  TEXT("Swarm starts separately and respects mute"));
 Key(5.f,Up);Key(5.28f,Left);Key(5.56f,A);
 if(At(5.92f))Check(F.P.Get()==Run.Trip.Get()&&Book.Fresh&&Book.Muted&&
  Book.Queue==BeaconGuide::Bit(BeaconGuide::Tip::Find)&&
  Book.Seen==(BeaconGuide::Bit(BeaconGuide::Tip::Walk)|BeaconGuide::Bit(BeaconGuide::Tip::Aim)),
  TEXT("Expedition restores its seen tips and pending find"));
 Key(6.08f,Down);Key(6.36f,X);Key(6.64f,B);Key(6.94f,A);
 if(At(7.32f)){
  Check(F.Trek.Choosing(F)&&Book.Teaching(1)&&F.Trek.Neutral,TEXT("Deploy reaches unsigned board"));
  Capture(TEXT("Board"));
 }
 Key(7.55f,A);Key(7.92f,Right);
 if(At(8.25f)){
  Check(F.Chart&&F.Menu&&Driftbound::Signed(*F.P)&&F.Trek.Plan.Room==0,TEXT("District map after signing"));
  Capture(TEXT("District"));
 }
 Key(8.50f,B);
 if(At(8.82f)){
  if(F.Menu||F.Chart||!F.Ready||!Driftbound::Signed(*F.P)||F.P.Get()!=Run.Trip.Get()){Stop(false);return;}
  // Skip the intervening fights and use the ordinary warden clear and receipt.
  F.P->Wave=4;F.Sector();
 }
 Key(9.18f,Right);
 if(At(9.48f)){
  Check(F.Chart&&F.HasBoss&&F.Trek.Plan.Room==3,TEXT("Warden map and break action"));
  Capture(TEXT("Warden"));
 }
 Key(9.70f,B);
 if(At(10.f)){
  if(F.Menu||!F.Ready||!F.HasBoss||!F.Bots.Num()||!Driftbound::Signed(*F.P)){Stop(false);return;}
  F.Left=0;
  for(int I=0;I<50&&F.Bots.Num();++I)F.Damage(0,100000.f,true);
 }
 if(At(10.4f)){
  Check(F.Clear&&F.P->Wave==5&&SpellLoom::Keeps(*F.P)==1&&!F.Trek.Receipt.IsEmpty(),TEXT("First Loom unlock"));
  Capture(TEXT("Reward"));
 }
 if(At(10.71f))F.Wait=.05f;
 if(At(11.09f))Check(F.Trek.Choosing(F)&&F.Trek.Neutral,TEXT("Next contract remains unsigned"));
 Key(11.24f,EKeys::Gamepad_Special_Right);
 if(At(11.59f)){
  Check(Atlas.Open&&!Hub.Nav.Open&&Confluence::Preview(*F.P).Live,TEXT("Atlas offers three Confluence choices"));
  Capture(TEXT("Atlas"));
 }
 Key(11.86f,EKeys::Gamepad_LeftTrigger);
 if(At(12.18f)){
  Check(Hub.Nav.Open&&Hub.Nav.Neutral,TEXT("Fresh LT opens Departures"));
  Run.Start=Hub.Nav.Place;
 }
 // The starting suggestion depends on the recent reward. Follow the 3 by 3 grid.
 if(Run.Start>=0&&Run.Start%3!=2)Key(12.40f,Run.Start%3==0?Left:Right);
 if(Run.Start>=0&&Run.Start/3!=2)Key(12.70f,Run.Start/3==0?Up:Down);
 if(At(13.04f)){
  Check(Hub.Nav.Place==Departure::Builds,TEXT("Find Loadouts with D-pad"));Capture(TEXT("Loadouts"));
 }
 Key(13.27f,A);
 if(At(13.63f))Check(Hub.Dressing&&Hub.Release&&F.Builds.Active,TEXT("Open Loadouts without signing"));
 Key(13.81f,EKeys::Gamepad_RightThumbstick);
 if(At(14.14f)){
  Check(F.Loom.Board.Active&&F.P->Wave==5&&!Driftbound::Signed(*F.P),TEXT("R3 opens Spell Loom from the board"));
  Capture(TEXT("Loom"));
 }
 Key(14.43f,B);Key(14.74f,B);Key(15.08f,B);Key(15.42f,B);
 if(At(15.83f))Stop(Run.Views==9&&F.Trek.Choosing(F)&&!Atlas.Open&&!F.Loom.Board.Active&&
  F.P.Get()==Run.Trip.Get()&&Run.Original.IsValid()&&Run.Original->Kills==75&&!Driftbound::Signed(*F.P));
}
#endif
