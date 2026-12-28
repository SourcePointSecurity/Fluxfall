#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSignalPolicy,"Flux.Signal.Discovery",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FFluxSignalPolicy::RunTest(const FString&)
{
 using namespace SignalPad;
 int32 Cases=0;
 for(int32 Rate:{20,30,60,90,120,144,240}){
  FDiscovery D;
  int32 Scans=0;
  for(int Frame=0;Frame<Rate*20;++Frame){
   const double T=Frame/double(Rate);
   if(D.Due(T)&&D.Sample(T,true))++Scans;
  }
  TestEqual(TEXT("No duplicate polling of healthy slots"),Scans,0);
  D.Changed(true);
  TestTrue(TEXT("A missing device bypasses the timer"),D.Due(20.)&&D.Sample(20.,false));
  double Last=20.;
  for(int Frame=1;Frame<=Rate*90;++Frame){
   const double T=20.+Frame/double(Rate);
   if(D.Due(T)&&D.Sample(T,false)){
    if(T-Last>(T<25.?.145:.58))return TestTrue(TEXT("Bounded background discovery interval"),false);
    Last=T;++Scans;
   }
  }
  TestTrue(TEXT("Scans continue with no device-change notification"),Last>109.42&&Scans<285);
  D.Changed(false);
  TestTrue(TEXT("Connected slot can be used immediately"),D.Due(110.)&&!D.Sample(110.,true));
  for(int32 Loss=1;Loss<=Rate*2;++Loss){
   for(int32 Flags=0;Flags<4;++Flags){
    FProtection S;
    SignalPad::FFrame In;
    In.Ready=true;In.Playing=true;
    In.PadUse=!(Flags&1);In.KeyUse=!In.PadUse;
    S.Step(0.,In);
    In.Ready=In.KeyUse=In.PadUse=false;
    auto R=S.Step(1.,In);
    const bool Owned=(Flags&1)==0;
    if(R.Cut!=Owned||R.Suspend!=Owned)return TestTrue(TEXT("Only pause active gamepad play"),false);
    In.ConfirmPressed=In.ConfirmDown=(Flags&2)!=0;
    In.Ready=true;
    const double End=1.+Loss/double(Rate);
    R=S.Step(End,In);
    if(Owned&&End-1.<Grace&&(!R.Resumed||S.Visible()))return TestTrue(TEXT("Short dropout restores play"),false);
    if(Owned&&End-1.>=Grace){
     if(R.Resumed||!S.Visible())return TestTrue(TEXT("Held confirm is not a restart"),false);
     In.ConfirmPressed=In.ConfirmDown=false;
     S.Step(End+.1,In);
     S.Step(End+.18,In);
     In.ConfirmPressed=In.ConfirmDown=true;
     R=S.Step(End+.2,In);
     if(!R.Resumed||!R.Suspend||S.Visible())return TestTrue(TEXT("Fresh press resumes, consumes edge"),false);
    }
    ++Cases;
   }
  }
 }
 UE_LOG(LogTemp,Display,TEXT("FluxSignal policy %d disconnect/reconnect cases"),Cases);
 FTriggerGate Trigger;
 Trigger.Attach(4.);
 Trigger.Sample(4.02,false,false);
 TestTrue(TEXT("First neutral packet is provisional"),Trigger.Left&&Trigger.Right);
 Trigger.Sample(4.06,true,false);
 TestTrue(TEXT("One resting trigger is available independently"),Trigger.Left&&!Trigger.Right);
 Trigger.Sample(4.07,false,true);
 TestTrue(TEXT("Repress after a clean sample"),!Trigger.Left&&!Trigger.Right);
 // Cover the exact 20 Hz deadline, float drift, long frames, a short
 // frame inside the grace window and two rapid slot replacements.
 for(double Gap:{.001,.016,.041,.05,.050001,.067,.125,.6}){
  FTriggerGate Link;
  TestTrue(TEXT("Mapper attachment consumes the first edge"),Link.Receive(7.,true,false,false));
  TestTrue(TEXT("Deferred A cannot confirm a menu"),Link.Receive(7.+Gap,false,false,true));
  TestTrue(TEXT("Deferred trigger is still blocked"),Link.Right);
  if(Gap<.041)TestTrue(TEXT("Fast input retains the 50 ms window"),Link.Receive(7.041,false,false,true));
  TestFalse(TEXT("Fresh menu navigation is available"),Link.Receive(7.07+Gap,false,false,true));
  TestTrue(TEXT("Only the held trigger stays blocked"),!Link.Left&&Link.Right);
  TestFalse(TEXT("Releasing remains responsive"),Link.Receive(7.08+Gap,false,true,false));
  TestTrue(TEXT("Triggers recover independently"),!Link.Left&&!Link.Right);
  Link.Receive(8.,true,false,false);
  Link.Receive(8.1,true,false,false);
  TestTrue(TEXT("Second replacement gets its own guard"),Link.Receive(8.3,false,true,false));
  TestFalse(TEXT("Repeated replacement clears normally"),Link.Receive(8.4,false,false,false));
 }
 FProtection Guard;
 SignalPad::FFrame Action;
 Action.Ready=Action.Playing=Action.PadUse=true;
 Guard.Step(0.,Action);
 Action.PadUse=Action.Ready=false;
 Guard.Step(1.,Action);
 Action.Focused=false;Action.KeyboardContinue=true;
 TestFalse(TEXT("No background resume"),Guard.Step(2.,Action).Resumed);
 Action.Focused=true;
 TestTrue(TEXT("Keyboard is available while disconnected"),Guard.Step(2.1,Action).Keyboard&&!Guard.OnPad);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSignalLayout,"Flux.Signal.Controls",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FFluxSignalLayout::RunTest(const FString&)
{
 using namespace FluxTitle;
 for(FIntPoint Size:{FIntPoint(960,540),FIntPoint(1024,768),FIntPoint(1280,720),FIntPoint(1366,768),FIntPoint(1920,1080),FIntPoint(2560,1440),FIntPoint(3440,1440),FIntPoint(3840,2160),FIntPoint(5120,1440)}){
  FPointer Pointer;
  const float U=FMath::Min(Size.X/1280.f,Size.Y/720.f);
  for(auto Button:{EAction::Deploy,EAction::Practice,EAction::Range,EAction::Modes,EAction::Guide,EAction::Previous,EAction::Next,
      EAction::Settings,EAction::Invert,EAction::Exit,EAction::Stay,EAction::Save,EAction::Discard,EAction::Apply}){
   const auto R=Bounds(Button);
   for(float Frac:{.01f,.5f,.99f}){
    const float X=Size.X*.5f+(R.X+Frac*R.W-640.f)*U;
    const float Y=Size.Y*.5f+(R.Y+Frac*R.H-360.f)*U;
    const bool Modal=Button==EAction::Stay||Button==EAction::Save||Button==EAction::Discard;
    Pointer.Locate(X,Y,Size.X,Size.Y,true,Modal,Modal,Button==EAction::Apply);
    if(!Pointer.Click(Button))return TestTrue(TEXT("Every screen button hits at corners and center"),false);
    Pointer.Locate(X,Y,Size.X,Size.Y,false,Modal,Modal,Button==EAction::Apply);
    if(!Pointer.Is(Button)||!Pointer.Click(EAction::None))return TestTrue(TEXT("Hover never commits"),false);
   }
  }
 }
 FPointer P;
 P.Locate(550,476,1280,720,true,true,false,false);
 TestTrue(TEXT("Quit without saving is absent while healthy"),P.Click(EAction::None));
 P.Locate(330,468,1280,720,true,true,false,false);
 TestTrue(TEXT("Deploy cannot pass through the sheet"),P.Click(EAction::None));
 P.Locate(330,468,0,0,true,false,false,false);
 TestTrue(TEXT("No click during resize"),P.Click(EAction::None));
 TestTrue(TEXT("Drift suppressed"),FluxPad::Classic(.12,.13,true)==0);
 TestTrue(TEXT("20 percent look reads through a 13 percent dead zone"),FluxPad::Classic(.20,.13,true)>.04);
 TestTrue(TEXT("20 percent walk reads through a 13 percent dead zone"),FluxPad::Classic(.20,.13,false)>.08);
 TestTrue(TEXT("Normalized endpoints"),FluxPad::Classic(1.,.13,true)==1.&&FluxPad::Classic(-1.,.13,true)==-1.);
 int32 Last=0;
 for(int Wave=1;Wave<=4096;++Wave){
  const int32 Count=FOpeningRanks::Regulars(Wave);
  if(Count<Last||Count>60||FOpeningRanks::Cap(Wave)>18||FOpeningRanks::Interval(Wave)<.35f)
   return TestTrue(TEXT("Bounded increasing pressure"),false);
  Last=Count;
 }
 TestEqual(TEXT("First district excluding boss"),FOpeningRanks::Regulars(1),18);
 TestEqual(TEXT("Early campaign cap"),FOpeningRanks::Cap(1),10);
 FSightline QuickAim;
 QuickAim.Config.V[FluxPad::Mode]=1;
 QuickAim.Config.V[FluxPad::Curve]=FluxPad::Quick;
 QuickAim.Look={.42,-.15};FVector2D Prev(-1.,.2);
 const auto Snap=QuickAim.Step(Prev,1.f/120);
 TestTrue(TEXT("Quick immediately reverses and ignores old velocity"),Snap.Equals(FVector2D(.42,-.15),1.e-6)&&Prev.Equals(Snap));
 QuickAim.Look={};
 TestTrue(TEXT("Quick stops instantly"),QuickAim.Step(Prev,1.f/30).IsNearlyZero());
 FluxPad::FCalibration Cal;
 FluxPad::FConfig Before;
 Before.V[FluxPad::Curve]=3;Before.V[FluxPad::InvertX]=1;
 Cal.Start(0.);
 for(int32 I=0;I<200;I++)Cal.Step(I/100.,true,.08,.15);
 TestTrue(TEXT("No automatic setting changes"),!Before.Radial()&&Cal.Stage==FluxPad::EStage::Review);
 Cal.Step(2.2,false,0,0);
 TestTrue(TEXT("Disconnect cancels pending proposal"),!Cal.Commit(Before)&&!Before.Radial());
 Cal.Start(10.);Cal.Step(10.5,true,.28,.11);
 TestTrue(TEXT("Ignore a large tilt"),Cal.Stage==FluxPad::EStage::Unsteady&&!Cal.Commit(Before));
 Cal.Start(20.);
 for(int32 I=0;I<180;++I)Cal.Step(20.+I/100.,true,.012,.26);
 TestTrue(TEXT("Safe lower and upper bounds"),Cal.Commit(Before)&&Before.Radial()&&Before.V[FluxPad::MoveCenter]==.07f&&Before.V[FluxPad::LookCenter]==.29f);
 TestTrue(TEXT("Keep selected curve and orientation"),Before.V[FluxPad::Curve]==3&&Before.V[FluxPad::InvertX]==1);
 return true;
}
#endif
