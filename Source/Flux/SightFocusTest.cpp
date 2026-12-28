#include "OutputCabinet.h"
#include "Field.h"
#include "HudLayout.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSightFocusTest,"Flux.Filigree.SightFocus",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSightFocusTest::RunTest(const FString&)
{
 using namespace OutputDesk;
 FBoard Board;
 Board.Applied.Compact=1;Board.Applied.SightFocus=50;
 Board.Open();
 TestTrue(TEXT("Safe initial aim help"),Board.Applied.SightFocus==1&&Board.Applied.Compact==1);
 FKeys Picture;Picture.Sight=Picture.Accept=true;
 TestTrue(TEXT("Controller edits only the display draft"),Board.Step(Picture,0.f)==EAction::None&&Board.Active&&
   Board.Changed()&&Board.Applied.SightFocus==1&&!Board.Draft.SightFocus&&Board.Draft.Compact);
 Picture.Cancel=true;
 TestTrue(TEXT("Simultaneous cancel restores the original"),Board.Step(Picture,.1f)==EAction::Cancel&&!Board.Changed());
 Board.Open();Picture.Cancel=false;Board.Step(Picture,.2f);Picture.Sight=false;
 TestTrue(TEXT("Aim setting saved independently"),Board.Step(Picture,.4f)==EAction::Apply&&
    Board.Applied.SightFocus==0&&Board.Applied.Compact==1);
 FKeys Defaults;Defaults.Defaults=true;
 Board.Open();Board.Step(Defaults,.6f);
 TestTrue(TEXT("Preview defaults"),Board.Draft.SightFocus&&!Board.Draft.Compact&&Board.Changed());
 float Previous=1;
 for(int I=-100;I<=1100;++I){
  const float Aim=I*.001f;
  const auto Current=CampaignHud::Help(Aim,true,true,false);
  if(!(Current>=0&&Current<=Previous+.00001f&&Current<=1&&
   CampaignHud::Help(Aim,false,true,false)==1&&CampaignHud::Help(Aim,true,true,true)==1&&
   CampaignHud::Help(Aim,true,false,false)==1))
   return TestTrue(TEXT("Monotonic with aim, never hides the tutorial"),false);
  Previous=Current;
 }
 return TestTrue(TEXT("Legible at hip, clean at full aim"),Previous==0&&CampaignHud::Help(.005f,true,true,false)==1);
}
#endif

#if !UE_BUILD_SHIPPING
void FluxSightTrial(AField& F,float Previous)
{
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.TrialMode||!F.Test||!PC||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
  !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))){
  F.TrialFail=true;FPlatformMisc::RequestExit(false);return;
 }
 const float T=F.Clock;
 auto& Panel=F.OutputCab;
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Button=[&](float When,FKey K){
  if(At(When)||At(When+.075f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool Good,const TCHAR* Why){
  if(Good){UE_LOG(LogTemp,Display,TEXT("FocusHUD OK %s"),Why);}
  else{
   UE_LOG(LogTemp,Error,TEXT("FocusHUD FAILED %s clock %.3f panel %d focus %d menu %d aim %.3f"),
    Why,T,int(Panel.Active),Panel.Applied.SightFocus,int(F.Menu),F.Aim);
   F.TrialFail=true;
  }
 };
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 if(At(.08f))Check(!F.Ready&&Panel.Applied.SightFocus&&!Panel.Applied.Compact,TEXT("original factory profile"));
 Button(.16f,EKeys::Gamepad_Special_Left);
 Button(.41f,EKeys::Gamepad_FaceButton_Left);
 Button(.67f,EKeys::Gamepad_RightShoulder);
 if(At(.88f)){
  Check(Panel.Active&&F.Menu&&F.Settings&&Panel.Applied.SightFocus&&!Panel.Draft.SightFocus&&Panel.Row==0,TEXT("RB preview"));
  Shot(TEXT("FocusDraft"));
 }
 Button(1.06f,EKeys::Gamepad_FaceButton_Right);
 Button(1.31f,EKeys::R);
 Button(1.59f,EKeys::E);
 if(At(1.83f))Check(Panel.Active&&!Panel.Draft.SightFocus&&Panel.Applied.SightFocus,TEXT("discard then edit with E"));
 Button(2.01f,EKeys::Enter);
 Button(2.22f,EKeys::Escape);
 if(At(2.49f)){
  Check(!Panel.Active&&!Panel.Applied.SightFocus&&!F.Menu&&!F.Ready,TEXT("saved on isolated settings instance"));
  F.P->Wave=9;F.P->JourneyId=1;F.P->CampaignSeed=F.Seed=757;
  F.P->TrekHall=F.P->TrekLane=F.P->PeakAt=F.P->CacheWave=0;F.P->TrekPaid=5;
  F.Ready=true;F.Sector();
 }
 Button(2.85f,EKeys::Gamepad_FaceButton_Bottom);
 const bool Zoom=(T>3.65f&&T<5.67f)||(T>7.9f&&T<9.4f);
 PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_LeftTriggerAxis,Zoom?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 if(F.Ready)F.Evade=9;
 if(At(3.38f)){
  Check(!F.Trek.Pending&&!F.Menu&&F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave&&!F.Firing,TEXT("ordinary active expedition"));
  Shot(TEXT("FocusHip"));
 }
 if(At(4.39f)){
  Check(F.Aim>.89f&&CampaignHud::HelpFor(F,false)==1.f,TEXT("LT retains full controls when off"));
  Shot(TEXT("FocusOriginal"));
 }
 if(At(4.55f))Panel.Applied.SightFocus=1;
 if(At(4.65f)){
  Check(F.Aim>.89f&&CampaignHud::HelpFor(F,false)==0.f&&CampaignHud::HelpFor(F,true)==1.f,
   TEXT("same aim and visible tutorial override"));
  Shot(TEXT("FocusClean"));
 }
 if(At(4.87f)){
  F.TomeTime=1.15f;F.DropGrade=3;F.TomeMessage=TEXT("Halo Pearl   /   Legendary");
  F.Rituals.Until=F.Age+1.1f;F.Rituals.Title=TEXT("FOCUS FOUND");F.Rituals.Detail=TEXT("Pearl setting");
 }
 if(At(5.19f)){
  const auto Stack=CampaignHud::Measure(F);
  Check(Stack.AwardTop>=Stack.TomeTop+52&&Stack.Bottom<=294&&F.TomeTime>0&&F.Rituals.Until>F.Age,TEXT("notices keep their lanes"));
  Shot(TEXT("FocusNotices"));
 }
 if(At(6.23f))Check(F.Aim<.07f&&CampaignHud::HelpFor(F,false)==1.f,TEXT("all controls return after releasing LT"));
 Button(6.4f,EKeys::O);Button(6.69f,EKeys::R);Button(6.96f,EKeys::Q);
 if(At(7.2f)){
  Check(Panel.Active&&Panel.Draft.Compact&&Panel.Draft.SightFocus,TEXT("compact draft does not disable focus"));
  Shot(TEXT("FocusBoth"));
 }
 Button(7.36f,EKeys::Enter);Button(7.57f,EKeys::Escape);
 if(At(8.57f)){
  Check(F.Aim>.89f&&Panel.Applied.Compact&&Panel.Applied.SightFocus&&CampaignHud::HelpFor(F,false)==0.f,
   TEXT("compact and sight focus together"));
  Shot(TEXT("FocusTight"));
 }
 if(At(10.13f)){
  Check(!F.Menu&&!F.Firing&&F.Aim<.07f&&CampaignHud::HelpFor(F,false)==1&&F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave,TEXT("no shot or navigation leak"));
  Shot(TEXT("FocusReturn"));
 }
 if(At(10.5f)){
  UE_LOG(LogTemp,Display,TEXT("FocusHUD complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
}
#endif
