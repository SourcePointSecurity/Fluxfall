#include "Field.h"
#include "WindstepRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWindstepControlCheck,"Flux.Windstep.AirControl",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FWindstepControlCheck::RunTest(const FString&)
{
 using namespace Windstep;
 int Pairs=0;
 for(int Hz:{20,24,30,45,60,80,90,120,144,240})
 for(int Spec=0;Spec<=2;++Spec)
 for(int Variation=0;Variation<9;++Variation)
 {
  FInAir Input;
  int Actions=0,Contacts=0;
  const double Interval=1./Hz;
  Input.Update(Spec,Interval,true,false,Variation!=2,true,true,false);
  for(int I=1;I<=Hz*2;++I)
  {
   const bool Mid=I==Hz/4;
   const bool Edge=I==Hz/2||I==Hz*2/3;
   const bool Ended=I==Hz*2;
   const auto Event=Input.Update(Spec+int(Mid&&Variation==5),Variation==8&&Mid?.52:Interval,
     Ended,!Ended,Edge,I<3||Variation==1||Edge,Variation!=3||!Mid,Variation==4&&Mid);
   Actions+=int(Event==EEdge::Push);
   Contacts+=int(Event==EEdge::Land);
   if(Variation==7&&I==Hz)Input.End();
  }
  const bool Issued=Variation==0||Variation==6||Variation==7;
  if(Actions!=int(Issued)||Contacts!=int(Issued&&Variation!=7)||Input.Path!=-1)
   return TestTrue(TEXT("Hold, seizure, menu, change, rejoin and single release"),false);
  ++Pairs;
 }
 TestEqual(TEXT("Three specs, ten rates, nine edge patterns"),Pairs,270);
 const auto Side=Plan(0,900.,0.,30.,-1.,0.,116.,980.,200.);
 const auto Brake=Plan(1,900.,0.,30.,0.,0.,116.,980.,200.);
 const auto Lift=Plan(2,900.,0.,30.,0.,0.,116.,980.,200.);
 TestTrue(TEXT("Reverse, brake and lift produce different trajectories"),
     Side.Ok&&Side.X<=-1100.&&Brake.Ok&&Brake.X<130.&&Lift.Ok&&Lift.Z>420.);
 for(int I=0;I<=2;++I)
 {
  TestFalse(TEXT("No room above the capsule"),Plan(I,280.,0.,0.,1.,0.,97.,980.,11.).Ok);
  TestFalse(TEXT("Cannot climb back out of a fall"),Plan(I,280.,0.,-515.,1.,0.,-402.,980.,124.).Ok);
  for(int H=12;H<268;++H)
  {
   const auto Test=Plan(I,500.,0.,-30.,.1,.95,190.,588.,H);
   if(Test.Ok&&Test.Z*Test.Z/(2.*588.)>FMath::Min(double(H)-11.99,116.01))
    return TestTrue(TEXT("Ceiling margin and low-gravity cap"),false);
  }
 }
 return !HasAnyErrors();
}
#endif
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

// A disposable unsigned junction. Switch to a different spec on each
// identical test lane. Every jump, dash and shot is an input edge.
void FluxWindstepTrial(AField& F,float Previous)
{
 struct FTest
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Pilot;
  int Checks=0,Views=0,Cycles=0,Spec=0,Ammo=0;
  bool Closed=false;
  double Base=0,Top=0,After=0;
 };
 static FTest Run;
 if(Previous<=0||Run.Owner.Get()!=&F){Run=FTest{};Run.Owner=&F;Run.Pilot=F.P.Get();}
 if(Run.Closed)return;
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 const bool Quiet=FParse::Param(FCommandLine::Get(),TEXT("ClassicAirware"));
 const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("ClassicWindstep"));
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto Stop=[&](bool OK)
 {
  Run.Closed=true;
  if(!OK||F.TrialFail){
   UE_LOG(LogTemp,Error,TEXT("Windstep complete FAIL cycles=%d checks=%d views=%d t=%.3f"),
     Run.Cycles,Run.Checks,Run.Views,T);F.TrialFail=true;
  }else{
   UE_LOG(LogTemp,Display,TEXT("Windstep complete PASS cycles=%d checks=%d views=%d plain=%d quiet=%d"),
     Run.Cycles,Run.Checks,Run.Views,int(Plain),int(Quiet));
  }
  FPlatformMisc::RequestExit(false);
 };
 if(!F.P||!F.Test||!F.TrialMode||F.Story||F.Proof.Active||F.Practice||F.TrialFail||T>23||
    !PC||Run.Pilot.Get()!=F.P.Get()||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey Button,float Duration=.075f){
  if(At(When)||At(When+Duration))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
    Button,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Button,float Strength){
  PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
    Button,Strength,T-Previous,1,FPlatformTime::Cycles64()));
 };
 auto& P=*F.P;
 const auto& Air=F.AirStep;
 auto* M=F.GetCharacterMovement();
 auto Check=[&](bool OK,const TCHAR* Name)
 {
  ++Run.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Windstep FAIL %s time=%.3f case=%d path=%d starts=%d lands=%d loc=%s velocity=%s"),
    Name,T,Run.Cycles,Air.State.Path,Air.Launches,Air.Landings,*F.GetActorLocation().ToCompactString(),
    *M->Velocity.ToCompactString());
  }
 };
 auto Snap=[&](const TCHAR* Tag){
  if(!Capture||Plain)return;
  Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("previous frame saved"));
  const FString File=FString::Printf(TEXT("Windstep%s%d%s.png"),Quiet?TEXT("Quiet"):TEXT(""),Run.Spec,Tag);
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
  ++Run.Views;
 };
 if(At(.09f)){
  P.JourneyId=1;P.Wave=1;P.CampaignSeed=F.Seed=757;
  P.CacheWave=P.TrekHall=P.TrekLane=P.TrekPaid=0;
  P.Owned={0,1};P.Equipped=0;P.Spec=0;P.Hero=0;
  F.Ready=true;F.Sector();
 }
 F.Spawn=120;
 if(At(.44f))Check(F.Trek.Choosing(F),TEXT("fresh contract"));
 Key(.62f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(.97f))Check(!F.Trek.Pending&&P.TrekLane&&F.Ready,TEXT("signed with A"));
 const FKey A=EKeys::Gamepad_FaceButton_Bottom;
 if(T<1.25f)return;
 for(int N=0;N<5;++N)
 {
  const float Start=1.26f+N*3.68f;
  const float S=T-Start;
  if(S<0||S>=3.68f)continue;
  auto On=[&](float J){return At(Start+J);};
  if(On(0)){
   P.Spec=Run.Spec=N%3;
   F.Sector();F.Spawn=120;
   Run.Top=Run.After=0.;
   Check(!F.Menu&&!F.Trek.Choosing(F)&&Air.State.Path<0&&!Air.Launches,TEXT("reset for signed room"));
  }
  if(On(.24f)){
   Run.Base=F.GetActorLocation().Z;
   Run.Ammo=F.Ammo;
   Check(M->IsMovingOnGround()&&!F.Dead&&!F.Clear&&M->PendingLaunchVelocity.IsNearlyZero(),TEXT("ground and neutral"));
  }
  const bool Horizontal=N==0&&S>.61f&&S<1.02f;
  const bool Moving=N==1&&S>.25f&&S<.79f;
  Axis(EKeys::Gamepad_LeftX,Horizontal?.96f:0.f);
  Axis(EKeys::Gamepad_LeftY,Moving?.84f:0.f);
  Axis(EKeys::Gamepad_RightTriggerAxis,N<=2&&S>1.14f&&S<1.22f?.86f:0.f);
  Key(Start+.43f,N==2?EKeys::SpaceBar:A,N==3?1.19f:.07f);
  if(S>.5f&&S<2.58f)
  {
   Run.Top=FMath::Max(Run.Top,F.GetActorLocation().Z-Run.Base);
   if(S>.93f)Run.After=FMath::Max(Run.After,F.GetActorLocation().Z-Run.Base);
  }
  if(On(.768f)){
   Check(M->IsFalling()&&Run.Top>65&&Air.Launches==0,TEXT("ordinary launch"));
   if(N<=2){Check(Plain||Air.Hint(),TEXT("second edge ready"));Snap(TEXT("Ready"));}
  }
  if(N!=3)Key(Start+.883f,N==2?EKeys::SpaceBar:A);
  if(N==4)Key(Start+.883f,EKeys::Gamepad_FaceButton_Right);
  if(On(1.008f)){
   if(N<=2){
    Check(Air.Launches==int(!Plain),TEXT("single class impulse"));
    if(!Plain){
     if(N==0)Check(M->Velocity.Y>765,TEXT("lateral sidejet"));
     if(N==1)Check(M->Velocity.Size2D()<305,TEXT("air brake"));
     if(N==2)Check(M->Velocity.Z>198,TEXT("arc lift"));
    }
    Snap(TEXT("Push"));
   }else if(N==4)Check(F.Evade>0&&F.Slide>0&&!Air.Launches,TEXT("dash owns simultaneous tap"));
  }
  if(N<=2)Key(Start+1.207f,A);
  if(On(1.35f)&&N<=2)Snap(TEXT("Fire"));
  if(On(2.57f)){
   Check(Air.Launches==int(!Plain&&N<=2)&&M->IsMovingOnGround()&&Air.State.Path==-1,TEXT("no repeated takeoff"));
   if(N<=2){
    Check(Air.Landings==int(!Plain)&&F.Ammo<Run.Ammo,TEXT("firing and landing"));
    if(!Plain&&N==2)Check(Run.After>=181.&&Run.After<229.,TEXT("lift reaches intended shelf height"));
    if(Plain)Check(Run.Top<137.,TEXT("ordinary single jump unchanged"));
   }
   UE_LOG(LogTemp,Display,TEXT("Windstep case=%d rise=%.2f after=%.2f shots=%d launches=%d landings=%d"),
      N,Run.Top,Run.After,Run.Ammo-F.Ammo,Air.Launches,Air.Landings);
   ++Run.Cycles;
  }
  if(N<=2){
   Key(Start+2.71f,EKeys::Gamepad_DPad_Up);
   if(On(3.09f)){
    Check(F.Menu&&F.Tree&&F.Node<15&&P.Spec==N,TEXT("specialization sheet"));
    Snap(TEXT("Skills"));
   }
  }
 }
 if(T>=19.92f){
  Check(Run.Cycles==5&&Run.Views==(Capture&&!Plain?12:0)&&P.Wave==1,TEXT("all classes and two priority cases"));
  Stop(!F.TrialFail);
 }
}
#endif
