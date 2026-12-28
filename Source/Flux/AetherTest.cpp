#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// Paired, fixed camera renders. The classic run has the same timings, map and equipment.
void FluxMotesTrial(AField& F,float Previous)
{
 using AetherFX::ECue;
 static TWeakObjectPtr<AField> Owner;
 static int32 Frame,Views,Peak,Admitted;
 static bool Done;
 if(Owner.Get()!=&F||Previous<=0)
 {
  Owner=&F;Frame=Views=Peak=Admitted=0;Done=false;
 }
 if(Done)return;
 const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicMotes"));
 auto Exit=[&](const TCHAR* Why)
 {
  Done=true;
  if(Why)
  {
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Motes FAIL %s frame=%d accepted=%d loaded=%d active=%d particles=%d"),
    Why,Frame,Admitted,F.Motes.LoadCount(),F.Motes.Busy(),F.Motes.Particles());
  }
  else UE_LOG(LogTemp,Display,TEXT("Motes complete PASS classic=%d views=%d loaded=%d accepted=%d peak=%d"),
    int(Classic),Views,F.Motes.LoadCount(),Admitted,Peak);
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.TrialFail||!F.P||!F.Eye||F.Clock>24.f||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Exit(TEXT("requires disposable offscreen process"));return;}
 auto* PC=Cast<APlayerController>(F.Controller);
 if(!PC){Exit(TEXT("controller"));return;}
 if(Frame==0)
 {
  F.Ready=true;F.Practice=false;F.Sector();
  F.Anomaly=0;F.BossPending=false;F.Left=20;F.Spawn=999;F.Menu=false;
  for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.ResetFX();
  F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  PC->SetControlRotation(FRotator::ZeroRotator);
  F.OutputCab.Applied.Flash=100;
  if(F.Motes.LoadCount()!=(Classic?0:AetherFX::Count)){Exit(TEXT("load all systems"));return;}
 }
 F.ToastTime=0;
 const int32 N=Frame++;
 if(N<36)return;
 const auto O=F.Eye->GetComponentLocation();
 const auto D=F.Eye->GetForwardVector();
 const auto R=F.Eye->GetRightVector();
 const auto Center=O+D*319.+FVector(0,0,14);
 auto& FX=F.Motes;
 if(N==36)
 {
  F.OutputCab.Applied.Flash=50;
  const bool Reduced=FX.Emit(F,ECue::Lock,Center);
  F.OutputCab.Applied.Flash=100;
  if(Reduced||FX.Emit(F,ECue::Lock,O+D*12.)||FX.Emit(F,ECue::Lock,O-D*300.)||
     FX.Emit(F,ECue::Lock,O+D*7200.)||FX.Emit(F,ECue::Total,Center)||FX.Busy())
  {Exit(TEXT("comfort and distance gates"));return;}
 }
 constexpr int32 Beat=46,Duets=AetherFX::Count/2;
 int32 Test=N-36;
 if(Test<Beat*Duets)
 {
  const int32 Pair=Test/Beat,Step=Test%Beat;
  if(Step==0)
  {
   FX.Clear();
   for(int32 I=0;I<2;++I)
   {
    const auto Cue=ECue(2*Pair+I);
    const auto At=Center+(I?105.:-105.)*R;
    const bool On=FX.Emit(F,Cue,At);
    if(On==Classic||FX.Emit(F,Cue,At)){Exit(TEXT("load, visibility or debounce"));return;}
    Admitted+=int(On);
   }
   Peak=FMath::Max(Peak,FX.Particles());
  }
  if(Step==6)
  {
   if(!Classic&&FX.Busy()!=2){Exit(TEXT("expected active pair"));return;}
   ++Views;
   if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   {
    if(FScreenshotRequest::IsScreenshotRequested()){Exit(TEXT("capture overlap"));return;}
    const auto Name=FString::Printf(TEXT("Motes%s%02d.png"),Classic?TEXT("Classic"):TEXT(""),Pair);
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
   }
  }
  return;
 }
 Test-=Beat*Duets;
 if(Test<110)
 {
  for(int32 J=0;J<26;++J)
  {
   const auto Cue=ECue((J+Test)%AetherFX::Count);
   if(FX.Emit(F,Cue,Center+R*double(J*9-110)))++Admitted;
  }
  Peak=FMath::Max(Peak,FX.Particles());
  if(FX.Busy()>AetherFX::MaxSlots||Peak>AetherFX::TotalParticles){Exit(TEXT("overflow"));return;}
  if(Test==44){F.Menu=true;return;}
  if(Test==45)
  {
   if(FX.Busy()){Exit(TEXT("menu cleanup"));return;}
   F.Menu=false;
  }
  if(Test==78)
  {
   F.ResetFX();
   if(FX.Busy()||FX.Particles()){Exit(TEXT("sector cleanup"));return;}
  }
  return;
 }
 if(Test<211)return;
 if(Views!=Duets||FX.Busy()||FX.Particles()||(Classic?Admitted!=0:Admitted<=AetherFX::Count))
 {Exit(TEXT("natural expiry and complete cold/hot coverage"));return;}
 Exit(nullptr);
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxMotesBudgetTest,"Flux.Aether.Bursts",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
bool FFluxMotesBudgetTest::RunTest(const FString&)
{
 using AetherFX::ECue;
 AetherFX::FBudget Rate;
 TestTrue(TEXT("visible impact"),Rate.Allow(ECue::Crit,0,0));
 Rate.Spend(ECue::Crit);
 TestFalse(TEXT("one roll per volley"),Rate.Allow(ECue::Crit,1,15));
 TestFalse(TEXT("distant"),AetherFX::Visible(6800.*6800.,1.));
 TestFalse(TEXT("cosmetic headroom"),Rate.Allow(ECue::Spark,12,152));
 TestTrue(TEXT("priority headroom"),Rate.Allow(ECue::Anvil,12,152));
 TestFalse(TEXT("priority hard cap"),Rate.Allow(ECue::Anvil,12,201));
 TestFalse(TEXT("bad cue"),Rate.Allow(ECue::Total,0,0));
 return true;
}
#endif
