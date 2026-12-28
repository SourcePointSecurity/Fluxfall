#include "Field.h"
#include "Undertow.h"
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarTangent,"Flux.Starfall.Intercept",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FStarTangent::RunTest(const FString&)
{
 using namespace FluxStar;
 const FVector Zero=FVector::ZeroVector;
 Undertow::FMachine Tide;
 Tide.Plan.Runs.Add(Undertow::FRun{FVector::ZeroVector,FVector::ForwardVector,400.});
 Tide.State=Undertow::EPhase::Live;
 const FVector From(-1580,0,64),To(1140,0,64);
 FVector Stop=To;
 TestTrue(TEXT("intercept with a live channel"),Tide.Block(From,To,Stop));
 TestTrue(TEXT("ward before current remains eligible"),Entry(From,Stop,{-930,0,64},105)>=0.);
 TestTrue(TEXT("ward beyond current cannot absorb blocked shot"),Entry(From,Stop,{70,0,64},105)<0.);
 TestEqual(TEXT("probing alone cannot count a stop"),Tide.Blocked,0);
 TestEqual(TEXT("tangent"),Entry({-20,10,0},{20,10,0},Zero,10),.5);
 TestEqual(TEXT("interior stop"),Entry({1,1,1},{1,1,1},Zero,10),0.);
 TestTrue(TEXT("outside stop"),Entry({11,0,0},{11,0,0},Zero,10)<0);
 TestTrue(TEXT("behind start"),Entry({-20,0,0},{-30,0,0},Zero,10)<0);
 TestTrue(TEXT("short of face"),Entry({-20,0,0},{-10.01,0,0},Zero,10)<0);
 TestTrue(TEXT("fast chord"),FMath::IsNearlyEqual(Entry({12000,0,0},{-10000,0,0},Zero,340),11660./22000.,.00001));
 int32 Failures=0;
 for(int J=0;J<120;++J){
  const FVector Axis=FRotator(J%59-28,J*3,0).Vector();
  const FVector Up=FVector::CrossProduct(Axis,FVector::UpVector).GetSafeNormal();
  for(int R:{260,305,350})for(int I=0;I<=101;++I){
   const FVector A=Axis*1600.+Up*(R*I/100.);
   const FVector B=A-Axis*3200.;
   const double Q=Entry(A,B,Zero,R);
   if(I<100&&(Q<0||FMath::Abs((A+(B-A)*Q).Size()-R)>.0001))++Failures;
   if(I>100&&Q>=0)++Failures;
  }
 }
 TestEqual(TEXT("sphere crossings in 120 orientations"),Failures,0);
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxStarfallTest(AField& F,float Prior)
{
 auto* PC=CastChecked<APlayerController>(F.Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 const float T=F.Clock;
 const bool Simple=FParse::Param(FCommandLine::Get(),TEXT("SimpleSigils"));
 auto At=[&](float X){return Prior<X&&T>=X;};
 auto& G=F.Constellation;
 auto Check=[&](bool OK,const TCHAR* What){
  if(OK)return;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("Starfall FAILED %s t=%.3f op=%d set=%d hits=%d taken=%d marks=%d missed=%d age=%.2f dmg=%.1f"),
   What,T,F.P->Hero,G.Kit.Hero,G.Hits,G.Charges,G.Marks.Num(),G.Missed,G.Elapsed,F.Proof.Current.Damage);
 };
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   const FString Path=FPaths::ProjectSavedDir()/TEXT("Screenshots")/((Simple?FString(TEXT("Simple")):FString(TEXT("Star")))+Name+TEXT(".png"));
   FScreenshotRequest::RequestScreenshot(Path,false,false);
  }
 };
 auto Button=[&](float X,FKey K){
  if(At(X)||At(X+.081f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(X)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Configure=[&](int32 Hero,int32 Mode){
  auto* P=F.P.Get();P->Hero=Hero;P->Shards=9;P->Equipped=0;
  P->HeroRanks.Init(0,Crew::RankSlots);P->HeroChoices.Init(0,Crew::ChoiceSlots);
  P->HeroChoices[Hero*3+2]=Mode;
  F.Proof.Setup.Lane=3;F.Proof.Setup.Distance=0;
  F.Proof.Restart(F);F.BadgeSwap();F.HeroCD=0;F.BlockTrigger=false;
 };
 if(At(.12f)){
  if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
   Check(false,TEXT("must be a disposable offscreen test"));FPlatformMisc::RequestExit(false);return;
  }
  F.Proof.Enter(F,true);Configure(Crew::Lyra,2);F.Tune[5]=0;F.Tune[6]=0;
 }
 if(T<=.13f)return;
 if(F.Bots.Num()!=3){Check(false,TEXT("three isolated targets"));FPlatformMisc::RequestExit(false);return;}
 bool Trigger=false;
 for(int A=0;A<3;++A){
  const float X=.97f+A*.64f;
  if(T>=X-.22f&&T<X+.35f)PC->SetControlRotation((F.Bots[A].At(110)-F.Eye->GetComponentLocation()).Rotation());
  if(T>X&&T<X+.128f)Trigger=true;
 }
 if(At(2.73f))PC->SetControlRotation((F.Bots[1].At(130)-F.Eye->GetComponentLocation()).Rotation());
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTriggerAxis,Trigger?.97f:0.f,T-Prior,1,FPlatformTime::Cycles64()));
 Button(.51f,EKeys::Gamepad_DPad_Down);
 if(At(.8f)){
  Check(G.Painting()&&G.Kit.Mode==2&&G.Kit.Targets==7&&F.Proof.Current.Started,TEXT("controller begins a measured weave"));
  Shot(TEXT("Loom"));
 }
 if(At(3.04f)){
  Check(G.Marks.Num()==3&&G.Used==3&&F.Proof.Current.Hits>=3,TEXT("three distinct gun marks"));
  for(const auto& Mark:G.Marks)Check(Mark.Compass.Shell.IsValid()!=Simple,TEXT("compass shader availability"));
  Shot(TEXT("Marks"));
 }
 if(At(6.63f))Shot(TEXT("Volley"));
 if(At(6.97f)){
  Check(!G.Active()&&G.Hits==3&&!G.Missed&&G.Marks.IsEmpty()&&F.Bots[0].Stun>0,TEXT("one hit and a stun per living mark"));
  Configure(Crew::Lyra,1);
 }
 Button(7.21f,EKeys::Z);
 if(At(7.46f)){
  G.Paint(F,F.Bots[0]);G.Paint(F,F.Bots[1]);G.Paint(F,F.Bots[0]);
  Check(G.Kit.Shots==3&&G.Marks.Num()==1,TEXT("single target cap and duplicate filter"));
  F.P->HeroChoices[Crew::Lyra*3+2]=2;
  G.Elapsed=5.79f;
 }
 if(T>7.54f&&T<8.1f)F.Bots[0].Pos=FVector(9000,0,0);
 if(At(7.98f)){
  Check(G.Returning&&!G.Hits&&G.Marks.Num()==1&&G.Marks[0].Hidden,TEXT("solid cover delays strike"));
  Shot(TEXT("Grace"));
 }
 if(At(8.19f))Shot(TEXT("Return"));
 if(At(8.6f)){
  Check(!G.Active()&&G.Hits==3&&G.Missed==0,TEXT("sight recovery preserves original burst"));
  Configure(Crew::Lyra,1);F.HeroCast();G.Paint(F,F.Bots[0]);G.Elapsed=5.98f;
 }
 if(T>=8.6f&&T<10.33f)F.Bots[0].Pos=FVector(9000,0,0);
 if(At(10.40f)){
  Check(!G.Active()&&G.Hits==0&&G.Missed==1,TEXT("occluded mark expires"));
  Configure(Crew::Beryl,0);
 }
 Button(10.67f,EKeys::Gamepad_DPad_Down);
 if(At(11.34f)){
  Check(G.Body.IsValid()&&G.Body->GetNumSections()>=3&&G.Orbit.IsValid()&&G.Orbit->GetNumSections()>=3,TEXT("two assembled ward meshes"));
  Check(G.Veil.Shell.IsValid()!=Simple&&G.Kit.Capacity==5,TEXT("responsive ward surface"));
  Shot(TEXT("Ward"));
 }
 auto Incoming=[&](float Y){F.Bolt(FVector(1050,Y,111),F.GetActorLocation(),1770,7);};
 if(At(11.51f))Incoming(-180);
 if(At(11.82f))Incoming(80);
 if(At(12.08f)){
  Check(G.Active()&&G.Charges==2&&F.Bolts.IsEmpty()&&F.HP==F.P->MaxHP(),TEXT("incoming bolts feed shield"));
  Shot(TEXT("Absorb"));
 }
 if(At(12.29f)){Incoming(240);Incoming(-175);Incoming(0);}
 if(At(12.58f))Shot(TEXT("Pulse"));
 if(At(12.99f)){
  Check(!G.Active()&&G.Charges==5&&G.Pulses==1&&G.Hits==3&&F.Proof.Current.Damage>3000,TEXT("full charge releases once"));
  Configure(Crew::Beryl,1);F.HeroCast();
 }
 if(At(13.19f)){Incoming(0);Incoming(70);}
 if(At(13.72f)){
  Check(G.Charges==2,TEXT("shield reserve"));
  G.Elapsed=G.Kit.Duration-.04f;
 }
 if(At(13.85f))Shot(TEXT("Recover"));
 if(At(14.05f)){
  Check(!G.Active()&&G.Pulses==1&&F.Proof.Current.Damage==0&&F.Shield>0,TEXT("shield mode stuns without damage on expiry"));
  Configure(Crew::Beryl,2);F.HeroCast();G.Elapsed=G.Kit.Duration-.015f;
 }
 if(At(14.27f)){
  Check(!G.Active()&&G.Pulses==0&&!G.Body.IsValid()&&!G.Orbit.IsValid()&&!G.Veil.Shell.IsValid(),TEXT("empty expiry and cleanup"));
  Configure(Crew::Beryl,2);F.HeroCast();
  F.Mobility.Reset(F);Check(!G.Active()&&!G.Body.IsValid()&&F.PowerTime==0,TEXT("switch cleanup"));
  F.Proof.Leave(F);
 }
 if(At(14.27f)){
  UE_LOG(LogTemp,Display,TEXT("Starfall complete %s simple=%d views=9"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),int(Simple));
  FPlatformMisc::RequestExit(false);
 }
}
#endif

