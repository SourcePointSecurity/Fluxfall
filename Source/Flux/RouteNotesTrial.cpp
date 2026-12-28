#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxFieldNotes -NoGamepad -RenderOffscreen [-FluxShots]
void FluxFieldNotesTrial(AField& F,float Previous)
{
 struct FPlayback{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Tests=0,Views=0;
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
   UE_LOG(LogTemp,Error,TEXT("FieldNotes complete FAIL tests=%d views=%d t=%.2f"),Run.Tests,Run.Views,T);
  }else{
   UE_LOG(LogTemp,Display,TEXT("FieldNotes complete PASS tests=%d views=%d"),Run.Tests,Run.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||Run.Profile.Get()!=F.P.Get()||F.Practice||F.Proof.Active||
    F.Story||T>19||!FParse::Param(FCommandLine::Get(),TEXT("FluxFieldNotes"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Button,float Hold=.08f){
  if(At(Time)||At(Time+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Button,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Text){
  ++Run.Tests;
  if(OK){UE_LOG(LogTemp,Display,TEXT("FieldNotes OK %s"),Text);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("FieldNotes FAIL %s time=%.2f"),Text,T);}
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
 auto Expect=[&](int32 Page){
  Check(Safe()&&W.Open&&W.Notes.Open()&&W.Notes.Page==Page&&W.Focus.Row==RouteCompass::Discovery&&
   W.Notes.PortraitReady(),TEXT("Expected page, art, route focus and no signed contract"));
  const FString Name=FString::Printf(TEXT("Guide%02d"),Page);
  Snap(*Name);
 };
 Key(.43f,EKeys::Gamepad_Special_Right);
 Key(.77f,EKeys::Gamepad_RightShoulder);
 if(At(1.f))Expect(0);
 for(int32 I=1;I<FRouteNotes::Pages;++I)
 {
  const float Time=.92f+.34f*I;
  Key(Time,I%2?EKeys::Gamepad_DPad_Right:EKeys::Down);
  if(At(Time+.17f))Expect(I);
 }
 Key(3.f,EKeys::Gamepad_DPad_Down);
 Key(3.f,EKeys::Gamepad_FaceButton_Bottom,.53f);
 if(At(3.18f))Check(Safe()&&W.Notes.Open()&&W.Notes.Page==0,TEXT("Wrap beats confirm"));
 Key(3.33f,EKeys::Gamepad_FaceButton_Right);
 if(At(3.46f))Check(Safe()&&W.Open&&!W.Notes.Open()&&!W.Focus.Neutral,TEXT("Return while confirm is still down"));
 Key(3.87f,EKeys::E);
 Key(4.17f,EKeys::Left);
 if(At(4.37f))Check(W.Notes.Open()&&W.Notes.Page==FRouteNotes::Pages-1,TEXT("Keyboard reverse wrap"));
 Key(4.55f,EKeys::E);
 if(At(4.76f))Check(Safe()&&W.Open&&!W.Notes.Open(),TEXT("Return via shortcut"));
 Key(4.97f,EKeys::Escape);
 if(At(5.23f)){
  Check(Safe()&&!W.Open&&P.Owned.Num()==2&&P.Equipped==0&&P.Kills==0&&P.TrekPaid==0&&P.Wave==1&&
    (!Gallery||Run.Views==FRouteNotes::Pages),TEXT("Field notes are read only"));
  End(!F.TrialFail);
 }
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRouteNotesTest,"Flux.Aether.Guide",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
bool FFluxRouteNotesTest::RunTest(const FString&)
{
 FRouteNotes C;
 TestFalse(TEXT("Notes start closed"),C.Open());
 C.Read();
 TestFalse(TEXT("Held stick after open"),C.Turn(0,0,1.,0.));
 TestFalse(TEXT("Rearm in center"),C.Turn(0,0,.11,.23));
 TestTrue(TEXT("Move from center"),C.Turn(0,0,-.8,.08));
 TestEqual(TEXT("Previous from zero"),C.Page,5);
 TestFalse(TEXT("One turn per flick"),C.Turn(0,0,-.94,.03));
 TestTrue(TEXT("Forward wraps"),C.Turn(0,1,0.,0.));
 TestEqual(TEXT("First page"),C.Page,0);
 C.Hide();
 TestFalse(TEXT("Closed stays closed"),C.Turn(1,0,0.,0.));
 return true;
}
#endif
