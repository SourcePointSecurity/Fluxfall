#include "Field.h"
#include "RangeHouseDesk.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxClassLabTest,"Flux.Proofroom.ClassLab",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxClassLabTest::RunTest(const FString&)
{
 namespace L=FluxClassLab;
 namespace C=FluxClasses;
 FProofRoom Room;
 Room.Active=Room.Loan=true;
 Room.Lab.Active=true;
 TestTrue(TEXT("Class Lab is separate from Garden"),Room.ClassLabActive()&&!Room.GardenActive()&&Room.PowersActive());
 Room.Exercise.Enabled=true;
 TestFalse(TEXT("Rehearsal excludes lab"),Room.PowersActive());
 Room.Exercise.Enabled=false;
 Room.Lab.Active=false;Room.Garden.Active=true;
 TestTrue(TEXT("Garden powers remain available"),Room.GardenActive()&&Room.PowersActive()&&!Room.ClassLabActive());
 Room.Garden.Active=false;Room.Lab.Active=true;
 Room.Current.Started=true;Room.Current.Limit=L::Duration;
 Room.Talent((1u<<4)|(1u<<11)|(1u<<16));
 Room.Current.Step(float(L::Duration));
 Room.Talent(1u<<16);
 const auto& Record=Room.Lab.Round.Feedback;
 TestTrue(TEXT("Only active ranks inside the measurement count"),Record.Procs==3&&Record.Links==1&&Record.Apex==1);
 auto& Desk=Room.Lab.Desk;
 TestTrue(TEXT("A starts on the full loan"),Desk.Loan()&&Desk.Index()==0);
 Desk.Current().Manual[1]=C::Plan(2,20);
 Desk.Current().Role=1;Desk.Current().Branch=L::Custom;
 Desk.Current().Pins[1]=C::PutPin(0,2,5);
 Desk.Switch();
 TestTrue(TEXT("B starts on exact source"),!Desk.Loan()&&!Desk.Current().Manual[1]);
 Desk.Pick(0,1);
 TestTrue(TEXT("Independent second loan"),Desk.Loan()&&!Desk.Current().Manual[1]&&!Desk.Current().Pins[1]);
 Desk.Switch();
 TestTrue(TEXT("Edits retained on first loan"),Desk.Current().Manual[1]==C::Plan(2,20));
 TestTrue(TEXT("Drop an unavailable focus without destroying it on a different kit"),
  !Desk.Current().Focus(1)&&C::FocusNode(Desk.Current().Build(20),Desk.Current().Focus(20),2)==17);
 int Cases=0;
 for(int H=0;H<Crew::Count;++H)for(int Id=0;Id<C::Count;++Id)
 for(int Lane=0;Lane<L::Layouts;++Lane)for(int Path=0;Path<=L::Custom;++Path){
  L::FCard Card;
  Card.Hero=H;Card.Role=Id;Card.Layout=Lane;Card.Branch=Path;
  Card.Manual[Id]=C::Plan(Id%3,20);
  if(!Card.Valid()||!C::Legal(Card.Build(20),20)||!C::Legal(Card.Build(1),1))
   return TestTrue(TEXT("Valid training choice"),false);
  ++Cases;
 }
 TestEqual(TEXT("All operators, classes, layouts and routes"),Cases,Crew::Count*C::Count*L::Layouts*(L::Custom+1));
 for(int Layout=0;Layout<L::Layouts;++Layout){
  L::FRun Run;
  for(int I=0;I<60*int(L::Duration);++I){
   const double Time=I/60.;
   Run.Counter(Layout,Time);
   for(int A=0;A<L::Count(Layout);++A){
    Run.Hit(A,1000.,Time);
    auto P=L::Place(Layout,A,Time);
    if(P.X<200.||P.X>2800.||FMath::Abs(P.Y)>350.)
     return TestTrue(TEXT("Target outside verified floor"),false);
    for(int B=0;B<A;++B){
     auto Q=L::Place(Layout,B,Time);
     if(FMath::Square(P.X-Q.X)+FMath::Square(P.Y-Q.Y)<130.*130.)
      return TestTrue(TEXT("Overlapping plate rigs"),false);
    }
   }
  }
  TestTrue(TEXT("Guard events limited to counter drill"),Run.Feedback.Impacts==(Layout==L::Close?5:0));
  TestEqual(TEXT("At most one break per plate per second"),Run.Feedback.Breaks,L::Count(Layout)*int(L::Duration));
 }
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
// Add -FluxClassLab to the isolated -FluxTrial -FluxProofroom run.
// Use actual controls and gameplay. Advance only the tail of scored samples.
void FluxClassLabTrial(AField& F,float Before)
{
 namespace C=FluxClasses;
 namespace L=FluxClassLab;
 struct FTrace
 {
  bool Done=false;
  int Checks=0;
  TWeakObjectPtr<UFluxSave> Story,Parked,Kits[2];
  TArray<uint8> Original,Kit[2],Loan;
  double DPS[2]={};
 };
 static FTrace Trace;
 if(Trace.Done)return;
 auto& R=F.Proof;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 auto End=[&](bool OK){
  Trace.Done=true;
  F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("ClassLab complete %s checks=%d t=%.2f"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Trace.Checks,F.Clock);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* Label){
  ++Trace.Checks;
  if(!Good){
   UE_LOG(LogTemp,Error,TEXT("ClassLab FAIL %s t=%.2f active=%d console=%d editing=%d seat=%d kit=%d class=%d hero=%d course=%d targets=%d shots=%d elapsed=%.3f effects=%d packets=%d"),
    Label,F.Clock,R.ClassLabActive(),R.Console,R.Lab.Editing,R.Lab.Desk.Seat,R.Lab.Desk.Index(),
    F.P?F.P->Calling():-1,F.P?F.P->Hero:-1,R.Lab.Running.Layout,F.Bots.Num(),R.Current.Shots,R.Current.Elapsed,
    R.Lab.Round.Feedback.Procs,F.ProofKits.Num());
   End(false);
  }
  return Good;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Showcase&&F.P&&PC&&F.Clock<19&&
    !F.TrialFail&&!F.SaveFail&&!F.P->SaveRevision()&&F.P->GetOuter()==GetTransientPackage()&&
    FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
    FParse::Param(Args,TEXT("FluxClassLab")),TEXT("disposable trial guard")))return;
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 auto Key=[&](FKey K,float T){
  if(At(T)||At(T+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   K,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](FluxTitle::FRect Button,float T){
  if(!At(T))return;
  F.Pointer.Synthetic=true;F.Pointer.Px=Button.Center();
  F.Pointer.Py=Button.Y+Button.H*.5f;F.Pointer.Inject=true;
 };
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("ClassLab"))+Name+TEXT(".png")),false,false);
 };
 auto Bytes=[](UFluxSave* P){TArray<uint8> Data;if(P)UGameplayStatics::SaveGameToMemory(P,Data);return Data;};
 auto Untouched=[&](){
  if(F.Story.Get()!=Trace.Story.Get()||Trace.Original!=Bytes(F.Story.Get())||R.Slot!=1||F.ProofKits.Num()<2)return false;
  for(int J=0;J<2;++J)if(F.ProofKits[J].Get()!=Trace.Kits[J].Get()||Trace.Kit[J]!=Bytes(F.ProofKits[J].Get())||
     !R.Runs[J].Score.Done||R.Runs[J].Score.Rate()!=Trace.DPS[J])return false;
  return true;
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Start=EKeys::Gamepad_Special_Right,Leave=EKeys::Gamepad_Special_Left;
 if(At(.12f)){
  if(!Check(!R.Active&&!F.Practice&&!F.Ready&&!F.Story,TEXT("trial starts at title")))return;
  Trace.Story=F.P.Get();Trace.Original=Bytes(F.P.Get());
 }
 Key(X,.25f);Key(A,.70f);
 if(At(.95f)&&!Check(R.Active&&R.Loan&&R.Console&&F.P!=F.Story,TEXT("open loan desk")))return;
 Key(A,1.14f);Key(EKeys::One,1.40f);Key(EKeys::M,1.98f);
 Key(X,2.21f);Key(B,2.44f);Key(EKeys::One,2.67f);Key(EKeys::M,3.25f);
 for(int J=0;J<2;++J)if(At(1.72f+1.27f*J)){
  if(!Check(R.Current.Live()&&R.Current.Damage>0&&F.ProofPending&&R.Slot==J,TEXT("real baseline score")))return;
  R.Current.Step(10.f);
 }
 if(At(3.46f)){
  if(!Check(R.Console&&R.Runs[0].Score.Done&&R.Runs[1].Score.Done&&F.ProofKits.Num()==2,TEXT("both baselines")))return;
  for(int J=0;J<2;++J){
   Trace.Kits[J]=F.ProofKits[J].Get();Trace.Kit[J]=Bytes(F.ProofKits[J].Get());Trace.DPS[J]=R.Runs[J].Score.Rate();
  }
  Trace.Parked=F.P.Get();Trace.Loan=Bytes(F.P.Get());
  Shot(TEXT("Entrance"));
 }
 Key(Start,3.65f);
 if(At(3.91f)){
  if(!Check(R.ClassLabActive()&&R.Console&&!R.GardenActive()&&R.Lab.Desk.Loan()&&F.ProofKits.Num()==7,
    TEXT("isolated loan class cards")))return;
  if(!Check(F.P!=F.Story&&F.P!=F.ProofKits[2]&&F.ProofKits[2].Get()==Trace.Parked.Get(),
    TEXT("lab profile identity")))return;
  if(!Check(F.P->Bench.Loan&&F.P->ClassRank()==30&&F.P->ClassPoints()==20&&F.P->Calling()==C::Sorcerer,
    TEXT("rank 30 loan after A/B swap")))return;
  if(!Check(Untouched(),TEXT("baselines unchanged at lab entry")))return;
  Shot(TEXT("Desk"));
 }
 Click(RangeDesk::LabArrow(2,0),4.06f);
 Click(RangeDesk::LabArrow(1,1),4.28f);
 Click(RangeDesk::LabArrow(4,0),4.50f);
 Key(Y,4.72f);
 if(At(4.94f)&&!Check(F.Classes.Active&&R.Lab.Editing&&F.P->Calling()==C::Paladin&&F.P->Hero==1,TEXT("loan class editor")))return;
 Key(A,5.06f);Key(EKeys::Gamepad_DPad_Left,5.25f);Key(Y,5.42f);Key(A,5.60f);
 Key(EKeys::Gamepad_RightShoulder,5.76f);Key(EKeys::F,5.93f);
 if(At(6.14f)&&!Check(!F.Classes.Active&&!R.Lab.Editing&&R.Console&&F.P->CallingBuild()==C::Plan(2,20)&&
    R.Lab.Desk.Current().Branch==L::Custom&&F.P->Vocation.FocusOf(C::Paladin)==C::PutPin(0,2,0)&&
    R.Lab.Desk.Current().Focus(20)==C::PutPin(0,2,0)&&F.Bots.Num()==3&&Untouched(),TEXT("read back hand-built route and pin")))return;
 Key(A,6.31f);Key(EKeys::Three,6.58f);
 if(At(6.87f)){
  if(!Check(!F.Menu&&R.Current.Live()&&F.Calling.Active()&&F.Calling.Id()==C::Paladin&&F.Pets.Playing(F)&&
    R.Lab.Round.Feedback.Procs>0&&!F.ProofPending,TEXT("real power, pet and trigger feedback")))return;
  for(int Id=1;Id<=FieldPet::Count;++Id)
   if(!Check(FieldPet::XP(*F.P,Id)==FieldPet::MaxXP,TEXT("max bond for each loan companion")))return;
  F.Pets.Art.Meter.Points=FieldPet::Arts::Capacity-1;
  F.Pets.Strike(F);
  if(!Check(F.Pets.Art.Meter.Full(),TEXT("pet art can charge inside Class Lab")))return;
  F.Shoot();Shot(TEXT("Power"));
 }
 Key(EKeys::One,7.04f);
 if(At(8.32f)){
  if(!Check(R.Lab.Round.Feedback.Impacts==1&&R.Current.Damage>0&&R.Current.Live()&&Untouched(),TEXT("guard test and live damage")))return;
  if(!Check(F.Pets.Art.Releases>0,TEXT("pet art releases in Class Lab")))return;
  R.Current.Step(15.f);
 }
 Key(EKeys::M,8.58f);
 Key(X,8.83f);
 if(At(9.06f)){
  if(!Check(R.Lab.Results[0].Score.Done&&R.Lab.Results[0].Focus==C::PutPin(0,2,0)&&!R.Lab.Desk.Loan()&&F.P!=F.Story&&
     F.P->ClassPoints()==F.Story->ClassPoints()&&F.P->ClassRank()==F.Story->ClassRank()&&
     F.P->Calling()==F.Story->Calling()&&F.P->CallingBuild()==F.Story->CallingBuild()&&
     F.P->Vocation.FocusOf(F.P->Calling())==F.Story->Vocation.FocusOf(F.Story->Calling())&&
     F.P->Vocation.XP(F.P->Calling())==F.Story->Vocation.XP(F.Story->Calling())&&Untouched(),TEXT("exact rank and saved training")))return;
  Shot(TEXT("Slot"));
 }
 Click(RangeDesk::LabArrow(0,1),9.24f);
 Click(RangeDesk::LabArrow(4,1),9.49f);
 Click(RangeDesk::Begin,9.73f);
 Key(EKeys::Three,10.01f);
 if(At(10.25f)){
  if(!Check(R.ClassLabActive()&&!R.Console&&R.Current.Live()&&F.Calling.Active()&&R.Lab.Running.Layout==L::Flanks&&
    F.Bots.Num()==5&&F.Bots[0].Pos.Y>0&&F.P->Calling()==C::Sorcerer,TEXT("moving plate layout")))return;
  F.Shoot();Shot(TEXT("Flanks"));
 }
 Key(EKeys::One,10.46f);
 if(At(10.89f)){
  if(!Check(R.Current.Live()&&!F.ProofPending&&Untouched(),TEXT("second run isolated")))return;
  R.Current.Step(15.f);
 }
 Key(EKeys::M,11.15f);
 if(At(11.36f)){
  if(!Check(R.Console&&R.Lab.Results[0].Score.Done&&R.Lab.Results[1].Score.Done&&
    R.Lab.Results[0].Pattern!=R.Lab.Results[1].Pattern&&Untouched(),TEXT("independent comparison")))return;
  Shot(TEXT("Compare"));
 }
 Click(RangeDesk::ClassLab,11.58f);
 if(At(11.80f)&&!Check(R.Console&&!R.ClassLabActive()&&!R.GardenActive()&&F.ProofKits.Num()==2&&F.P.Get()==Trace.Parked.Get()&&
    Trace.Loan==Bytes(F.P.Get())&&Untouched(),TEXT("exact loan and both records restored")))return;
 Key(EKeys::G,12.01f);
 if(At(12.24f)&&!Check(R.GardenActive()&&!R.ClassLabActive()&&F.ProofKits.Num()==3&&
    F.Bots.Num()==SpellGarden::Targets&&Untouched(),TEXT("Garden after Lab")))return;
 Key(EKeys::G,12.49f);
 if(At(12.71f)&&!Check(!R.PowersActive()&&Trace.Loan==Bytes(F.P.Get())&&Untouched(),TEXT("Garden returns cleanly")))return;
 Key(Leave,12.94f);
 auto Home=[&](){return !F.Practice&&!F.Story&&!R.Active&&!F.ProofPending&&F.ProofKits.IsEmpty()&&
    F.P.Get()==Trace.Story.Get()&&Bytes(F.P.Get())==Trace.Original;};
 if(At(13.21f)&&!Check(Home(),TEXT("exit restores anonymous profile")))return;
 Key(X,13.43f);Key(EKeys::Gamepad_DPad_Right,13.68f);Key(A,13.91f);
 if(At(14.14f)&&!Check(R.Console&&!R.Loan,TEXT("enter with operator kit")))return;
 Key(EKeys::C,14.36f);
 if(At(14.61f)&&!Check(R.ClassLabActive()&&F.P->Bench.Loan&&F.P->ClassPoints()==20,TEXT("full class lab from operator kit")))return;
 Key(Leave,14.85f);
 if(At(15.13f)&&Check(Home(),TEXT("direct exit preserves operator bytes")))End(true);
}
#endif
