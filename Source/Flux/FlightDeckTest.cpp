#include "Field.h"
#include "Hero.h"
#include "OperatorReels.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Texture2D.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOperatorStudyTest,"Flux.Studio.OperatorCards",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FOperatorStudyTest::RunTest(const FString&)
{
 namespace OC=OperatorCards;
 auto* Save=NewObject<UFluxSave>(GetTransientPackage());
 Save->Shards=9;
 Save->HeroRanks.SetNumZeroed(Crew::RankSlots);
 Save->HeroChoices.SetNumZeroed(Crew::ChoiceSlots);
 TSet<FName> Keys;
 TSet<FString> Tips;
 OC::FStudy Study;
 int Seen=0;
 for(int H=0;H<Crew::Count;++H){
  Keys.Add(FReel::Hero(H));Tips.Add(OC::Tip(H));
  Study.SetPilot(H);
  if(!Crew::NodeValid(Study.Node)||OC::Role(H).IsEmpty())return TestTrue(TEXT("Empty selection"),false);
  const int Slot=Study.Node;
  for(int M=0;M<3;++M){
   Save->HeroChoices[H*Crew::Rows+2]=M;
   for(int N=0;N<Crew::Nodes;++N)Save->HeroRanks[H*Crew::Nodes+N]=(H+N+M)%3;
   const Crew::FCast Cast=Crew::Preview(*Save,H);
   if(Cast.Hero!=H||Cast.Mode!=M||Save->Hero!=0||Crew::Description(Cast).IsEmpty())
    return TestTrue(TEXT("Inspection changed live operator or lost choices"),false);
   for(int N=0;N<Crew::Nodes;++N){
    if(!Crew::NodeValid(Study.Node)||Cast.Rank(N)!=(H+N+M)%3||Crew::Training(Cast,Study.Node,false).IsEmpty()||
       Crew::Training(Cast,Study.Node,true).IsEmpty())return TestTrue(TEXT("Skill detail mismatch"),false);
    Study.StepBy(1);++Seen;
   }
   if(Study.Node!=Slot)return TestTrue(TEXT("Six-skill wrap"),false);
  }
 }
 TestEqual(TEXT("All hero training variations"),Seen,Crew::Count*Crew::Nodes*3);
 TestEqual(TEXT("One reel per operator"),Keys.Num(),Crew::Count);
 TestEqual(TEXT("One hint per operator"),Tips.Num(),Crew::Count);
 const FluxTitle::EAction Taken[]={FluxTitle::EAction::Deploy,FluxTitle::EAction::Practice,FluxTitle::EAction::Range,
  FluxTitle::EAction::Modes,FluxTitle::EAction::Guide,FluxTitle::EAction::Previous,FluxTitle::EAction::Next,
  FluxTitle::EAction::Settings,FluxTitle::EAction::Invert,FluxTitle::EAction::Exit};
 auto Free=[&](OC::FZone Zone){
  for(auto Which:Taken){
   const auto R=FluxTitle::Bounds(Which);
   if(R.X<Zone.X+Zone.W&&Zone.X<R.X+R.W&&R.Y<Zone.Y+Zone.H&&Zone.Y<R.Y+R.H)return false;
  }
  return true;
 };
 for(int H=0;H<Crew::Count;++H)
  if(!Free(OC::Index(H)))return TestTrue(TEXT("Direct selection hit area"),false);
 TestTrue(TEXT("Title inspection hit zones leave title navigation intact"),Free(OC::DeckClip)&&
   Free(OC::Model)&&Free(OC::PrevSkill)&&Free(OC::NextSkill)&&Free(OC::Pet)&&Free(OC::ClassButton));
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxFlightTest(AField& F,float Prev)
{
 static int32 Seen=0,Views=0;
 const float Now=F.Clock;
 auto End=[&](const TCHAR* Failure){
  if(Failure){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("FlightDeck FAIL %s t=%.3f selected=%d shown=%d live=%d"),Failure,Now,F.Deck.Selected,F.Deck.Shown,F.P?F.P->Hero:-1);
  }else{
   UE_LOG(LogTemp,Display,TEXT("FlightDeck complete PASS operators=%d views=%d"),Seen,Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
  End(TEXT("offscreen test profile required"));return;
 }
 auto* PC=CastChecked<APlayerController>(F.GetController());
 const bool Review=FParse::Param(FCommandLine::Get(),TEXT("FluxDeckReview"));
 const bool Media=FParse::Param(FCommandLine::Get(),TEXT("FluxVerifyCrewMedia"));
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Due=[&](float T){return Prev<T&&T<=Now;};
 auto Press=[&](FKey K,float T){
  if(Due(T)||Due(T+.078f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Due(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Shot=[&](const FString& Name){
  ++Views;
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
 };
 auto Check=[&](bool Ok,const TCHAR* Message){
  if(!Ok)End(Message);
  return Ok;
 };
 if(Prev<=0){Seen=Views=0;F.P->Hero=0;}
 for(int32 I=0;I<Crew::Count;I++){
  const float Start=I*.43f;
  if(I>=16&&!Check(Afterimage::Available(I),TEXT("Furnace rig available")))return;
  if(I>0)Press(I%2?EKeys::Gamepad_RightShoulder:EKeys::Gamepad_DPad_Right,Start+.01f);
  if(Due(Start+.355f)){
   if(!Check(!F.Ready&&F.Deck.Visible&&F.Deck.Selected==I&&F.Deck.Shown==I&&F.P->Hero==0&&
    F.DisplayGun->IsVisible()&&F.DisplayGun->GetNumSections()>=6&&F.Weapon->bHiddenInGame&&
    FMath::IsNearlyEqual(F.Eye->FieldOfView,56.f),TEXT("operator preview or campaign isolation")))return;
   if(!Check(F.Deck.Study.Hero==I&&F.Deck.Study.Node==OperatorCards::Note(I).Talent&&
     !Crew::Description(Crew::Preview(*F.P,I)).IsEmpty(),TEXT("operator skill inspection")))return;
   if(Media&&!Check(F.Reel.Playing==FReel::Hero(I)&&F.Reel.Count()>=2&&F.Reel.Frame>=0&&F.Reel.Surface.IsValid(),
     TEXT("operator gameplay reel did not decode")))return;
   if(I>=Crew::Lyra&&!Check(F.Deck.Drive.IsValid()&&F.Deck.Drive->IsVisible()&&F.Deck.Mechanism==I&&F.Deck.Drive->GetNumSections()>0,TEXT("spinning ornament")))return;
   if(Afterimage::Available(I)){
    if(I>=14){
     using namespace Afterimage;
     static const TCHAR* const DeckIds[]={TEXT("deck_kora"),TEXT("deck_vale"),TEXT("deck_juno"),TEXT("deck_cairn"),TEXT("deck_rill"),TEXT("deck_orris"),TEXT("deck_suri"),TEXT("deck_kest"),TEXT("deck_ziva"),TEXT("deck_garr"),TEXT("deck_ione"),TEXT("deck_hexa"),TEXT("deck_omar"),TEXT("deck_seya"),TEXT("deck_nox"),TEXT("deck_tycho"),TEXT("deck_oona"),TEXT("deck_brax"),TEXT("deck_tala"),TEXT("deck_orin"),TEXT("deck_vexa"),TEXT("deck_ulix"),TEXT("deck_zeno"),TEXT("deck_amra"),TEXT("deck_ivo"),TEXT("deck_reko"),TEXT("deck_opia"),TEXT("deck_wren"),TEXT("deck_neve"),TEXT("deck_doro"),TEXT("deck_suko"),TEXT("deck_jada"),TEXT("deck_voss"),TEXT("deck_myra")};
     static_assert(UE_ARRAY_COUNT(DeckIds)==Crew::Count-14);
     if(!Check(I-14<int32(UE_ARRAY_COUNT(DeckIds)),TEXT("operator coverage")))return;
     const TCHAR* Expected=DeckIds[I-14];
     if(!Check(FCString::Strcmp(Mesh(I,Body),Expected)==0,TEXT("operator torso")))return;
     for(int32 M=0;M<3;++M){
      FTransform A[JointCount],B[JointCount];
      Pose(I,EMove(M),0.f,A);Pose(I,EMove(M),.295f,B);
      if(!Check(!A[Afterimage::Device].Equals(B[Afterimage::Device],.01),TEXT("operator gesture movement")))return;
      for(int32 J=0;J<JointCount;++J)
       if(!Check(*Mesh(I,J)&&!B[J].ContainsNaN()&&B[J].GetRotation().IsNormalized(),TEXT("operator socket")))return;
     }
    }
    if(!Check(F.Deck.CastRig.Last==I,TEXT("operator rig binding")))return;
    for(int32 J=Afterimage::UpperL;J<=(F.Deck.CastRig.Whole?Afterimage::JointCount:Afterimage::Waist);++J){
     auto* C=F.Deck.CastRig.Part[J].Get();
     if(!Check(C&&C->IsRegistered()&&C->IsVisible()&&C->GetNumSections()>0&&
       C->GetAttachParent()==F.DisplayGun.Get()&&!C->IsCollisionEnabled()&&!C->GetRelativeTransform().ContainsNaN(),TEXT("operator part")))return;
    }
   }
   ++Seen;Shot(TEXT("Deck")+FString(Crew::Name(I)));
  }
 }
 constexpr float Browse=.43f*Crew::Count;
 const float After=Review?Browse+1.95f:Browse;
 if(Review&&Now>=Browse&&Now<After){
  for(int Input=0;Input<3;++Input){
   const float T=Browse+Input*.63f;
   if(Input<2)Press(Input?EKeys::C:EKeys::Gamepad_Special_Right,T+.09f);
   else if(Due(T+.09f)){
    F.Pointer.Synthetic=true;F.Pointer.Px=OperatorCards::ClassButton.Center();
    F.Pointer.Py=OperatorCards::ClassButton.Middle();F.Pointer.Inject=true;
   }
   if(Due(T+.25f)){
    if(!Check(F.Classes.Active&&F.Menu&&!F.Ready&&!F.P->Hero&&!F.Reel.Active,TEXT("classes via Start, C and pointer")))return;
    if(Input==0)Shot(TEXT("ReviewClasses"));
   }
   Press(EKeys::Gamepad_FaceButton_Right,T+.36f);
   if(Due(T+.55f)&&!Check(!F.Classes.Active&&!F.Ready&&!F.Menu&&F.Deck.Selected==Crew::Count-1&&
     !F.ConfirmQuit&&!F.P->Hero,TEXT("classes return to preview without equipping")))return;
  }
  return;
 }
 // Opt-in pass uses the same -FluxDeck title traversal but then focuses
 // on real pointer, key and trigger routing. Add -FluxVerifyCrewMedia
 // once the clips have been staged to require a visible frame for every pilot.
 if(Review&&Now>=After){
  namespace OC=OperatorCards;
  constexpr int Pilot=Crew::Beryl;
  constexpr int Talent=OC::Note(Pilot).Talent;
  static TArray<uint8> Draft;
  auto Snapshot=[&](){
   TArray<uint8> Bytes;
   UGameplayStatics::SaveGameToMemory(F.P.Get(),Bytes);
   return Bytes;
  };
  if(Due(After))Draft=Snapshot();
  auto Click=[&](OC::FZone R,float T){
   if(!Due(After+T))return;
   F.Pointer.Synthetic=true;F.Pointer.Px=R.Center();F.Pointer.Py=R.Middle();F.Pointer.Inject=true;
  };
  auto Axis=[&](FKey K,float Low,float High,float Value){
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Now>=After+Low&&Now<After+High?Value:0.f,
      Now-Prev,1,FPlatformTime::Cycles64()));
  };
  auto Live=[&](){return F.Reel.Active&&F.Reel.Chosen==FReel::Hero(Pilot)&&F.Reel.Heading.Contains(Crew::Power(Pilot));};
  auto InCrew=[&](){return F.Ready&&F.Menu&&F.HeroPage&&F.P->Hero==Pilot&&!F.Reel.Active;};
  const auto Accept=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
  Click(OC::Index(Pilot),.11f);
  Axis(EKeys::Gamepad_RightY,.25f,.65f,.95f);
  Click(OC::NextSkill,.33f);
  if(Due(After+.67f)){
   if(!Check(F.Deck.Selected==Pilot&&F.Deck.Study.Hero==Pilot&&F.Deck.Study.Node==OC::Step(Talent,1)&&
     F.Deck.Study.Zoom>.3f&&Draft==Snapshot(),TEXT("click to inspect and zoom without equipping")))return;
   Shot(TEXT("ReviewInspect"));
  }
  Press(EKeys::J,After+.78f);Press(Accept,After+.78f);
  if(Due(After+.96f)){
   if(!Check(Live()&&!F.Ready&&F.Reel.Hint.Contains(Crew::Talent(Pilot,OC::Step(Talent,1)))&&Draft==Snapshot(),
     TEXT("expanded preview wins over simultaneous deployment")))return;
   Shot(TEXT("ReviewFocus"));
  }
  Press(Back,After+1.09f);
  if(Due(After+1.26f)&&!Check(!F.Reel.Active&&!F.ConfirmQuit&&!F.Ready,TEXT("return to operator")))return;
  Axis(EKeys::Gamepad_LeftTriggerAxis,1.36f,2.03f,.81f);
  if(Due(After+1.57f)&&!Check(Live(),TEXT("trigger opens preview")))return;
  Press(Back,After+1.71f);
  if(Due(After+1.94f)&&!Check(!F.Reel.Active&&!F.Ready,TEXT("trigger cannot reopen while held")))return;
  Click(OC::DeckClip,2.14f);
  if(Due(After+2.31f)&&!Check(Live()&&Draft==Snapshot(),TEXT("click title clip")))return;
  Press(EKeys::Escape,After+2.42f);
  if(Due(After+2.61f)&&!Check(!F.Reel.Active&&!F.Ready&&Draft==Snapshot(),TEXT("no edits browsing title")))return;
  Press(Accept,After+2.73f);
  Press(EKeys::H,After+3.15f);
  if(Due(After+3.34f)){
   if(!Check(InCrew()&&Crew::Points(F.P.Get())>0,TEXT("crew after deploying reviewed operator")))return;
   Shot(TEXT("ReviewCrew"));
  }
  Click(OC::After,3.48f);
  if(Due(After+3.64f)&&!Check(F.P->Hero==Pilot+1,TEXT("next hero by pointer")))return;
  Click(OC::Before,3.77f);
  Click(OC::Node(1),4.00f);
  if(Due(After+4.16f)&&!Check(InCrew()&&F.HeroNode==1&&!Crew::Rank(F.P.Get(),1),TEXT("select before learning")))return;
  Click(OC::Apply,4.25f);
  if(Due(After+4.44f)&&!Check(InCrew()&&Crew::Rank(F.P.Get(),1)==1,TEXT("learn by pointer")))return;
  Click(OC::Advanced,4.56f);
  Click(OC::Node(5),4.76f);
  if(Due(After+4.91f)){
   if(!Check(F.CrewMenu.Advanced&&F.HeroNode==5,TEXT("inspect advanced style")))return;
   Draft=Snapshot();
   Shot(TEXT("ReviewAdvanced"));
  }
  Click(OC::CrewClip,5.04f);
  if(Due(After+5.24f)&&!Check(Live()&&F.Reel.Hint.Contains(TEXT("Thunderclap")),TEXT("expanded crew style")))return;
  Press(EKeys::Gamepad_DPad_Right,After+5.36f);
  if(Due(After+5.52f)&&!Check(Live()&&F.HeroNode==5&&(!Media||F.Reel.Paused),TEXT("seek stays inside clip")))return;
  Press(Back,After+5.64f);
  if(Due(After+5.81f)&&!Check(InCrew()&&Draft==Snapshot(),TEXT("restore exact operator profile")))return;
  Click(OC::TurnPage,5.93f);
  if(Due(After+6.09f)&&!Check(InCrew()&&!F.CrewMenu.Advanced,TEXT("page button")))return;
  Click(OC::Close,6.2f);
  if(Due(After+6.46f)){
   if(!Check(!F.HeroPage&&F.Menu&&!F.Reel.Active&&Seen==Crew::Count&&Draft==Snapshot(),TEXT("crew to armory")))return;
   UE_LOG(LogTemp,Display,TEXT("OperatorReview PASS clips=%d media=%d decoded=%d"),Seen,Media,F.Reel.Decoded);
   End(nullptr);
  }
  return;
 }
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightX,(Now>After+0.13f&&Now<After+1.33f)?.98f:0.f,Now-Prev,1,FPlatformTime::Cycles64()));
 if(Due(After+1.25f)){
  if(!Check(F.Deck.Yaw>91.f&&F.P->Hero==0,TEXT("inspect rotation")))return;
  Shot(TEXT("DeckDetail"));
 }
 Press(EKeys::Gamepad_RightShoulder,After+1.45f);
 Press(EKeys::Gamepad_LeftShoulder,After+1.77f);
 if(Due(After+1.66f)&&!Check(F.Deck.Selected==0,TEXT("wrap forward")))return;
 if(Due(After+1.99f)&&!Check(F.Deck.Selected==Crew::Count-1,TEXT("wrap backward")))return;
 Press(EKeys::Gamepad_Special_Left,After+2.15f);
 if(Due(After+2.38f)&&!Check(F.Settings&&!F.Deck.Visible&&F.P->Hero==0,TEXT("settings")))return;
 Press(EKeys::Gamepad_FaceButton_Right,After+2.49f);
 Press(EKeys::Gamepad_FaceButton_Left,After+2.83f);
 if(Due(After+3.05f)&&!Check(F.Proof.Picker&&!F.Deck.Visible,TEXT("range picker")))return;
 Press(EKeys::Gamepad_FaceButton_Right,After+3.19f);
 Press(EKeys::Gamepad_FaceButton_Right,After+3.55f);
 if(Due(After+3.79f)&&!Check(F.ConfirmQuit&&F.P->Hero==0,TEXT("save and quit prompt")))return;
 Press(EKeys::Gamepad_FaceButton_Right,After+3.92f);
 if(Due(After+4.25f)&&!Check(F.Deck.Selected==Crew::Count-1&&F.Deck.Visible&&F.P->Hero==0,TEXT("return to preview")))return;
 Press(EKeys::Gamepad_FaceButton_Top,After+4.31f);
 if(Due(After+4.57f)){
  if(!Check(F.Practice&&F.Story&&F.Story->Hero==0&&F.P->Hero==Crew::Count-1&&!F.Deck.Visible,TEXT("Gauntlet preview copy")))return;
  F.ReturnHome();return;
 }
 if(Due(After+4.98f)&&!Check(!F.Practice&&!F.Ready&&F.Deck.Visible&&F.Deck.Selected==0&&F.P->Hero==0,TEXT("campaign restored")))return;
 Press(EKeys::Gamepad_LeftShoulder,After+5.08f);
 Press(EKeys::Gamepad_FaceButton_Bottom,After+5.56f);
 if(Due(After+6.02f)){
  const auto* Wall=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall")));
  if(!Check(F.Ready&&!F.Menu&&!F.Practice&&!F.Deck.Visible&&F.P->Hero==Crew::Count-1&&!F.DisplayGun->IsVisible()&&
   !F.Weapon->bHiddenInGame&&F.Weapon->IsVisible()&&Wall&&!Wall->IsVisible()&&
   F.Deck.Rim.IsValid()&&F.Deck.Rim->Intensity==0&&F.Bench->Intensity==0&&F.Eye->FieldOfView>90.f,
   TEXT("deploy and restore camera")))return;
  if(!Check(F.Deck.CastRig.Last==INDEX_NONE,TEXT("operator rig restored")))return;
  Shot(TEXT("DeckDeployed"));
 }
 if(Now>After+6.40f&&!FScreenshotRequest::IsScreenshotRequested()){
  if(!Check(Seen==Crew::Count&&Views==Crew::Count+2,TEXT("view count")))return;
  End(nullptr);
 }
}
#endif
