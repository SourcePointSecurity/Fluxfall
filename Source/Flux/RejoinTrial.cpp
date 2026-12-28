#include "RejoinRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRejoinTest,"Flux.Launch.Rejoin",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRejoinTest::RunTest(const FString&)
{
 int Cases=0;
 for(int Mask=0;Mask<256;++Mask){
  const bool PadBefore=Mask&1,MouseBefore=Mask&2,PadNow=Mask&4,MouseNow=Mask&8;
  const bool Mine=Mask&16,Fast=Mask&32,Blur=Mask&64,Background=Mask&128;
  RejoinPolicy::FGate G;
  G.Claim(11);G.Step(true,PadBefore,MouseBefore);
  const int Key=Mine?11:12;
  G.Link(Key,false);G.Link(Key,false);
  if(Fast)G.Link(Key,true);
  if(Blur)G.Blur();
  const auto D=G.Step(!Background,PadNow,MouseNow);
  if(D.Cancel!=(Blur||Background||(Mine&&PadBefore&&!MouseBefore))||
     D.BlockPad!=(Background||((Mine||Blur)&&PadNow))||
     D.BlockMouse!=(Background||(Blur&&MouseNow)))
    return TestTrue(TEXT("The release belongs to the affected source"),false);
  if(!Fast)G.Link(Key,true);
  const auto Neutral=G.Step(true,false,false);
  const auto Fresh=G.Step(true,true,true);
  if(Neutral.Cancel||Fresh.Cancel||Fresh.BlockPad||Fresh.BlockMouse)
    return TestTrue(TEXT("A neutral sample restores both inputs without delay"),false);
  ++Cases;
 }
 TestEqual(TEXT("Transition cases"),Cases,256);
 RejoinPolicy::FGate U;
 U.Claim(-1);U.Step(true,true,false);U.Link(-1,false);
 TestFalse(TEXT("No identity never invents a disconnect"),U.Step(true,false,false).Cancel);
 U.Claim(1);U.Step(true,true,false);U.Link(1,false);U.Claim(2);
 const auto Other=U.Step(true,true,false);
 TestTrue(TEXT("Another pad can take over on the same frame"),Other.Cancel&&!Other.BlockPad);
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"

// -FluxTrial -FluxRejoin -RenderOffscreen -NoGamepad. Drive the fire sample where
// the real input guard starts. No viewport callbacks or hardware spoofing.
void FluxRejoinTrial(AField& F,float Previous)
{
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Start=0,Stopped=0;
  bool Done=false;
 };
 static FRun Run;
 if(Previous<=0||Run.Owner.Get()!=&F){
  Run=FRun{};Run.Owner=&F;Run.Profile=F.P.Get();
 }
 if(Run.Done)return;
 auto& Feed=F.Rejoin.Sim;
 auto& G=F.Rejoin.Synthetic();
 auto* PC=Cast<APlayerController>(F.GetController());
 const float T=F.Clock;
 auto Stop=[&](bool OK){
  Run.Done=true;
  Feed.Enabled=false;
  if(!OK||F.TrialFail){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Rejoin complete FAIL t=%.3f checks=%d"),T,Run.Checks);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Rejoin complete PASS checks=%d interruptions=%d"),Run.Checks,Feed.Interruptions);
  }
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Rejoin.Attached()||!PC||!F.P||Run.Profile.Get()!=F.P.Get()||
    F.Practice||F.Proof.Active||F.Story||F.Menu||F.TrialFail||F.Dead||F.Clear||T>12.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxRejoin"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto Check=[&](bool Pass,const TCHAR* Label){
  ++Run.Checks;
  if(Pass){UE_LOG(LogTemp,Display,TEXT("Rejoin OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Rejoin FAIL %s t=%.3f gun=%d ammo=%d blocked=%d cuts=%d"),Label,T,
    F.P->Equipped,F.Ammo,int(F.Rejoin.BlockPad),Feed.Interruptions);
  }
 };
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto In=[&](float A,float B){return T>=A&&T<B;};
 auto Select=[&](int Model){
  int Id=0;
  while(Id<F.P->GunCount()&&F.P->Gun(Id).Model!=Model)++Id;
  if(Id>=F.P->GunCount()){Check(false,TEXT("Catalog entry missing"));return;}
  F.P->Owned.AddUnique(Id);F.P->Equip(Id);F.Equip();
  F.Swap=F.Fire=F.Kick=0;F.FillMag();Run.Start=F.Ammo;
  PC->SetControlRotation(FRotator(55,0,0));
  Check(F.P->Gun().Model==Model&&Run.Start>=2,TEXT("Full fixture magazine"));
 };
 F.Evade=20;F.Spawn=90;Feed.Enabled=true;
 Feed.Focus=!In(4.52f,4.80f);
 Feed.Pressure=In(.35f,.65f)||In(.99f,1.32f)||In(1.55f,1.80f)||In(2.30f,2.58f)||
    In(3.22f,3.48f)||In(4.26f,5.02f)||In(5.33f,5.70f)||In(6.26f,6.95f)||
    In(7.15f,7.35f)||In(7.80f,8.56f)||In(9.41f,9.72f)?1.f:0.f;
 Feed.Click=In(2.44f,2.80f)||In(3.48f,3.74f)||In(8.65f,8.95f);

 if(At(.12f)){F.Ready=true;G.Claim(11);Select(28);}
 if(At(.56f))Check(F.Vector.Charging&&F.Ammo==Run.Start,TEXT("Dynamo charges"));
 if(At(.65f))G.Link(11,false);
 if(At(.81f))Check(!F.Vector.Charging&&F.Ammo==Run.Start&&Feed.Interruptions==1,TEXT("Disconnect at zero cancels before release"));
 if(At(.99f))G.Link(11,true);
 if(At(1.20f))Check(F.Rejoin.BlockPad&&!F.Vector.Charging&&F.Ammo==Run.Start,TEXT("Held on reconnect"));
 if(At(1.69f))G.Link(12,false);
 if(At(1.97f))Check(F.Ammo==Run.Start-1&&!F.Rejoin.BlockPad,TEXT("Fresh press releases normally despite another device dropping"));

 if(At(2.14f))Select(28);
 if(At(2.58f))G.Link(11,false);
 if(At(2.72f))Check(F.Vector.Charging&&Feed.Interruptions==1,TEXT("Mouse already holding keeps its charge"));
 if(At(2.96f))Check(F.Ammo==Run.Start-1,TEXT("Overlapping mouse release counted once"));
 if(At(3.08f)){G.Link(11,true);Select(28);}
 if(At(3.48f))G.Link(11,false);
 if(At(3.64f))Check(F.Vector.Charging&&F.Vector.Charge<.55f&&F.Ammo==Run.Start,TEXT("Fresh mouse starts a new draw on the loss frame"));
 if(At(3.95f))Check(F.Ammo==Run.Start-1,TEXT("Fresh mouse release works while unplugged"));

 if(At(4.07f)){G.Link(11,true);Select(37);}
 if(At(4.45f))Check(F.Glass.Charging(),TEXT("Shiver draw"));
 if(At(4.70f))Check(!F.Glass.Charging()&&F.Ammo==Run.Start,TEXT("Background cancels the blade fan"));
 if(At(4.97f))Check(F.Rejoin.BlockPad&&!F.Glass.Charging(),TEXT("Foreground with trigger depressed"));
 if(At(5.90f))Check(F.Ammo==Run.Start-2,TEXT("Only the deliberate two-blade fan fired"));

 if(At(6.02f))Select(40);
 if(At(6.52f)){
  Check(F.Lode.Charging,TEXT("Chasm draw"));
  G.Link(11,false);G.Link(11,true);
 }
 if(At(6.82f))Check(F.Rejoin.BlockPad&&!F.Lode.Charging&&F.Ammo==Run.Start,TEXT("Disconnect and reconnect within one tick"));
 if(At(7.53f))Check(F.Ammo==Run.Start-1,TEXT("Deliberate single shell after neutral"));

 if(At(7.64f))Select(0);
 if(At(8.12f)){Run.Stopped=F.Ammo;G.Blur();}
 if(At(8.40f))Check(Run.Stopped<Run.Start&&F.Ammo==Run.Stopped&&!F.Firing,TEXT("Same-tick focus bounce stops automatic fire"));
 if(At(9.07f))Check(F.Ammo<Run.Stopped,TEXT("Mouse fires after focus recovery"));

 if(At(9.18f))Select(46);
 if(At(9.72f)){
  Check(F.Brass.AirReady()&&F.Brass.InFlight(),TEXT("Shrike already armed in flight"));
  G.Link(11,false);
 }
 if(At(9.87f))Check(!F.Brass.Bursts&&!F.Brass.AirReady()&&F.Brass.InFlight(),TEXT("Rocket remains on impact fuse without remote command"));
 if(At(10.1f))Stop(Feed.Interruptions==6);
}
#endif
