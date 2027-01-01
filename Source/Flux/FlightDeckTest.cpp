#include "Field.h"
#include "Hero.h"
#include "OperatorReels.h"
#include "OperatorModels.h"
#include "Materials/MaterialInstanceDynamic.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRosterNavigationTest,"Flux.Studio.RosterNavigation",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FRosterNavigationTest::RunTest(const FString&)
{
 using Wall=FOperatorWall;
 int Picks=0;
 // Pointer conversion must agree with the HUD including letterboxed bars.
 for(FIntPoint Screen:{FIntPoint(1024,768),FIntPoint(1280,720),FIntPoint(1280,800),
     FIntPoint(1366,768),FIntPoint(1600,900),FIntPoint(1920,1080),FIntPoint(1920,1200),
     FIntPoint(2560,1080),FIntPoint(2560,1440),FIntPoint(3440,1440),FIntPoint(3840,2160),FIntPoint(5120,1440)}){
  const float U=FMath::Min(Screen.X/1280.f,Screen.Y/720.f);
  for(int H=0;H<Crew::Count;++H){
   const auto Z=Wall::Cell(H);
   if(Z.X<330||Z.Y<70||Z.X+Z.W>1250||Z.Y+Z.H>638)return TestTrue(TEXT("Cell in bounds"),false);
   for(float DX:{2.f,Z.W*.5f,Z.W-2.f})for(float DY:{2.f,Z.H*.5f,Z.H-2.f}){
    FluxTitle::FPointer P;
    P.Locate(FMath::RoundToInt(Screen.X*.5f+(Z.X+DX-640)*U),FMath::RoundToInt(Screen.Y*.5f+(Z.Y+DY-360)*U),
      Screen.X,Screen.Y,true,false,false,false);
    for(int J=0;J<Crew::Count;++J){
     const auto T=Wall::Cell(J);
     if(P.Hit(T.X,T.Y,T.W,T.H)!=(H==J))return TestTrue(TEXT("ambiguous portrait hit"),false);
    }
    ++Picks;
   }
  }
 }
 TestEqual(TEXT("12 resolutions, 60 operators, 9 picks"),Picks,6480);
 for(int H=0;H<Crew::Count;++H){
  for(int X=-1;X<=1;++X)for(int Y=-2;Y<=2;++Y){
   const int Next=Wall::Step(H,X,Y);
   if(!Crew::Valid(Next)||H!=Wall::Step(Next,-X,-Y))return TestTrue(TEXT("reversible bumper and stick wrapping"),false);
  }
  bool Reached[Crew::Count]={};
  for(int Y=0;Y<Wall::Rows;++Y)for(int X=0;X<Wall::Columns;++X)Reached[Wall::Step(H,X,Y)]=true;
  for(bool B:Reached)if(!B)return TestTrue(TEXT("all operators reachable from any starting point"),false);
 }
 return true;
}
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
  if(!Free(OC::Index(H))||OC::Index(H).Y+OC::Index(H).H>OC::Model.Y)
   return TestTrue(TEXT("Direct selection clear of the turntable and preview reel"),false);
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
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDeckHands"))){extern void FluxDeckhandsFlightTest(AField&,APlayerController&,float);FluxDeckhandsFlightTest(F,*PC,Prev);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDeckKeels"))){
  using namespace Afterimage;
  constexpr float Stride=9.24f,Final=12*Stride;
  static int32 Verified=0,Shaded=0;
  static TWeakObjectPtr<UProceduralMeshComponent> Pool[JointCount+1];
  static FTransform Rest[4];
  static double Reach=0.,StrideDistance=0.;
  constexpr int Limbs[]={HandL,HandR,BootL,BootR};
  static TArray<uint8> Original;
  auto Snapshot=[&](){
   TArray<uint8> Bytes;UGameplayStatics::SaveGameToMemory(F.P.Get(),Bytes);return Bytes;
  };
  if(Prev<=0){F.Tune[6]=1;Verified=Shaded=0;Original=Snapshot();for(auto& T:Pool)T.Reset();}
  const auto& Suit=F.Deck.CastRig;
  auto Part=[&](int J){
   return J==Body?F.DisplayGun.Get():J==Head?F.Deck.Drive.Get():Suit.Part[J].Get();
  };
  for(int I=0;I<12;++I){
   const float Start=Stride*I;
   if(I)Press(I&1?EKeys::Gamepad_DPad_Right:EKeys::Gamepad_RightShoulder,Start+.16f);
   // Check the real transforms through the whole gesture. A cast can
   // pivot around one wrist (Lux) or lead on the opposite side. Measure
   // fingertips and boots in chest space so a moving stand cannot pass.
   if(Now>Start+1.f&&Now<=Start+9.f&&Suit.Last==I&&Suit.Performance>.98){
    const bool Sprint=Now>=Start+7.8f;
    double& Peak=Sprint?StrideDistance:Reach;
    for(int K=Sprint?2:0;K<(Sprint?4:2);++K){
     const auto* Piece=Part(Limbs[K]);
     if(!Check(Piece&&Piece->IsVisible(),TEXT("limb visible during motion")))return;
     const auto& Pose=Piece->GetRelativeTransform();
     for(const FVector& Tip:{FVector::ZeroVector,FVector(0.,0.,-9.),FVector(8.,0.,0.)})
      Peak=FMath::Max(Peak,FVector::Dist(Rest[K].TransformPosition(Tip),Pose.TransformPosition(Tip)));
    }
   }
   for(int M=0;M<3;++M){
    if(!Due(Start+(M==0?.76f:M==1?3.76f:8.64f)))continue;
    if(!Check(Keel(I)&&F.Deck.Selected==I&&F.Deck.Shown==I&&Suit.Last==I&&Suit.Whole&&
      F.Deck.Visible&&!F.Ready&&!F.Deck.Fitting&&F.Deck.Portrait.Active==INDEX_NONE&&
      F.Deck.Mechanism==I&&Original==Snapshot(),TEXT("first watch isolation or binding")))return;
    if(!Check((M?Suit.Performance>.98:Suit.Performance==0)&&!Suit.StageRoot.ContainsNaN()&&
      FMath::Abs(Suit.StandOffset+89.)<1.4,TEXT("cast or sprint blend")))return;
    int32 Triangles=0,Coated=0;
    for(int J=0;J<=JointCount;++J){
     auto* C=Part(J);
     if(I==0&&M==0)Pool[J]=C;
     if(!Check(C&&C==Pool[J].Get()&&C->IsVisible()&&C->IsRegistered()&&!C->IsCollisionEnabled()&&
       !C->GetComponentTransform().ContainsNaN()&&C->GetComponentTransform().GetRotation().IsNormalized()&&
       (J==Body||C->GetAttachParent()==F.DisplayGun.Get())&&C->GetNumSections()>0,TEXT("articulated node or material")))return;
     if(!Check(OperatorModels::ModelId(OperatorModels::Key(I,J))==I,TEXT("chassis key")))return;
     for(int N=0;N<C->GetNumSections();++N){
      const auto* S=C->GetProcMeshSection(N);
      if(!Check(S&&S->ProcIndexBuffer.Num()>0,TEXT("empty surface")))return;
      Triangles+=S->ProcIndexBuffer.Num()/3;
      auto* Mat=Cast<UMaterialInstanceDynamic>(C->GetMaterial(N));
      if(!Check(Mat!=nullptr,TEXT("missing instance")))return;
      if(auto* Tile=Cast<UTexture2D>(Mat->K2_GetTextureParameterValue(TEXT("LacquerTile")))){
       if(!Check(!Tile->SRGB&&Tile->GetSizeX()==4096&&Tile->GetSizeY()==4096&&
          Tile==OperatorModels::Cloth(),TEXT("weave dimensions or binding")))return;
       ++Coated;
      }
     }
     ++Verified;
    }
    if(!Check(Triangles>17500&&Coated>35&&F.Reel.Playing==FReel::Hero(I)&&
       F.Reel.Frame>=0&&F.Reel.Surface.IsValid(),TEXT("wearable coverage or replay")))return;
    Shaded+=Coated;
    if(M==0){
     for(int K=0;K<4;++K)Rest[K]=Part(Limbs[K])->GetRelativeTransform();
     Reach=StrideDistance=0.;
    }
    if(M==2){
     UE_LOG(LogTemp,Display,TEXT("Keelworks movement id=%d reach=%.3f stride=%.3f"),I,Reach,StrideDistance);
     if(!Check(Reach>8.&&StrideDistance>20.,TEXT("gesture and stride displacement")))return;
    }
    FVector2D Brow=FVector2D::ZeroVector,Toe=FVector2D::ZeroVector;
    if(!Check(PC->ProjectWorldLocationToScreen(Part(Head)->GetComponentLocation(),Brow)&&
       PC->ProjectWorldLocationToScreen(Part(BootL)->GetComponentLocation(),Toe)&&
       Toe.Y>Brow.Y,TEXT("camera sees the whole rig")))return;
    UE_LOG(LogTemp,Display,TEXT("Keelworks hero=%d clip=%d triangles=%d coated=%d brow=%.2f,%.2f toe=%.2f,%.2f"),
     I,M,Triangles,Coated,Brow.X,Brow.Y,Toe.X,Toe.Y);
    ++Seen;
    Shot(FString::Printf(TEXT("Keel%02d%s"),I,M==0?TEXT("Stand"):M==1?TEXT("Cast"):TEXT("Step")));
   }
  }
  // Keep zoom separate from full-height animation and verify the close-up.
  if(Now>Final-.15f&&Now<Final+1.1f){
   const float Axis=Now>Final&&Now<Final+.87f?.96f:0.f;
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightY,Axis,Now-Prev,1,FPlatformTime::Cycles64()));
  }
  if(Due(Final+1.16f)){
   if(!Check(F.Deck.Study.Zoom>.94&&Suit.Performance==0&&Original==Snapshot(),TEXT("zoom suppresses gesture")))return;
   Shot(TEXT("KeelLook"));
  }
  Press(EKeys::Gamepad_FaceButton_Bottom,Final+1.39f);
  if(Due(Final+1.83f)){
   if(!Check(F.Ready&&F.P->Hero==11&&!F.Deck.Visible&&!Suit.Whole&&Suit.Last==INDEX_NONE&&
     !F.DisplayGun->IsVisible()&&Seen==36&&Views==37&&Verified==684,TEXT("operator deploy cleanup")))return;
   UE_LOG(LogTemp,Display,TEXT("Keelworks complete PASS founders=12 clips=36 meshes=%d shaded=%d shots=%d zoom=1 equipped=11"),
     Verified,Shaded,Views);
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDeckWall"))){
  using Wall=FOperatorWall;
  const auto& Panel=F.Deck.Roster;
  const auto Back=EKeys::Gamepad_FaceButton_Right,Select=EKeys::Gamepad_FaceButton_Bottom;
  static TArray<uint8> Draft;
  auto Snapshot=[&](){
   TArray<uint8> Bytes;
   UGameplayStatics::SaveGameToMemory(F.P.Get(),Bytes);
   return Bytes;
  };
  auto Click=[&](OperatorCards::FZone R,float T){
   if(!Due(T))return;
   F.Pointer.Synthetic=true;F.Pointer.Px=R.Center();F.Pointer.Py=R.Middle();F.Pointer.Inject=true;
  };
  auto Axis=[&](FKey K,float Low,float High,float Value){
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Now>=Low&&Now<High?Value:0.f,Now-Prev,1,FPlatformTime::Cycles64()));
  };
  auto At=[&](int I){return Panel.Open&&Panel.Focus==I&&!F.Menu&&!F.Ready&&!F.ConfirmQuit&&
   !F.Reel.Active&&F.Deck.Selected==0&&F.P->Hero==0&&F.P->SaveRevision()==0;};
  auto Picture=[&](int I){return F.Reel.Playing==FReel::Hero(I)&&F.Reel.Count()>=2&&
   F.Reel.Frame>=0&&F.Reel.Surface.IsValid();};
  if(Due(.25f)){
   Draft=Snapshot();
   if(!Check(Draft.Num()>0&&F.Deck.Visible&&!Panel.Open&&F.Deck.Selected==0,TEXT("pristine deck")))return;
   Shot(TEXT("RosterEntry"));
  }
  Press(EKeys::Gamepad_LeftShoulder,.35f);
  Press(EKeys::Gamepad_RightShoulder,.39f);
  if(Due(.65f)){
   if(!Check(At(0)&&Wall::ArtReady()&&Picture(0),TEXT("split bumper chord or wall sheet")))return;
   Shot(TEXT("RosterHome"));
  }
  Press(EKeys::Gamepad_DPad_Up,.7f);Press(EKeys::Gamepad_DPad_Left,.88f);
  if(Due(1.07f)){
   if(!Check(At(59)&&Picture(59),TEXT("wrap both directions")))return;
   Shot(TEXT("RosterYara"));
  }
  Axis(EKeys::Gamepad_LeftTriggerAxis,1.18f,1.91f,.83f);
  if(Due(1.48f)){
   if(!Check(Panel.Open&&F.Reel.Active&&F.Reel.Chosen==FReel::Hero(59)&&F.Deck.Selected==0,TEXT("watch focused power")))return;
   Shot(TEXT("RosterReel"));
  }
  Press(Back,1.62f);
  if(Due(1.84f)&&!Check(At(59),TEXT("held LT after movie")))return;
  Press(EKeys::Gamepad_RightShoulder,2.f);
  if(Due(2.17f)&&!Check(At(19),TEXT("two rows down")))return;
  Press(EKeys::Gamepad_FaceButton_Top,2.22f);
  if(Due(2.35f)&&!Check(At(0),TEXT("back to current")))return;
  Axis(EKeys::Gamepad_LeftX,2.41f,2.57f,.88f);
  if(Due(2.64f)&&!Check(At(1),TEXT("stick across")))return;
  Axis(EKeys::Gamepad_LeftY,2.69f,2.82f,-.86f);
  if(Due(2.9f)&&!Check(At(11),TEXT("stick down")))return;
  Press(Back,2.96f);
  if(Due(3.09f)&&!Check(!Panel.Open&&F.Deck.Selected==0&&!F.Ready&&!F.ConfirmQuit&&Snapshot()==Draft,TEXT("restore selection on cancel")))return;
  Click(Wall::Tab,3.17f);
  constexpr float Base=3.36f,Stride=.19f;
  for(int I=0;I<Crew::Count;++I){
   const float T=Base+Stride*I;
   Click(Wall::Cell(I),T);
   if(Due(T+.145f)){
    if(!Check(At(I)&&Picture(I)&&Snapshot()==Draft,TEXT("wall click, media or profile changed")))return;
    if(I==24||I==48||I==57)Shot(FString::Printf(TEXT("Roster%02d"),I+1));
    ++Seen;
   }
  }
  constexpr float Finish=Base+Stride*Crew::Count;
  Press(Select,Finish+.04f);
  if(Due(Finish+.27f)){
   if(!Check(!Panel.Open&&F.Deck.Selected==59&&F.Deck.Shown==59&&F.Deck.Study.Hero==59&&
     F.P->Hero==0&&!F.Ready&&Snapshot()==Draft,TEXT("inspect without deploying")))return;
   Shot(TEXT("RosterChoice"));
  }
  Press(EKeys::V,Finish+.36f);
  Press(EKeys::Left,Finish+.54f);
  if(Due(Finish+.70f)&&!Check(Panel.Open&&Panel.Focus==58&&F.Deck.Selected==59&&Picture(58),TEXT("keyboard draft")))return;
  Click(Wall::Apply,Finish+.81f);
  if(Due(Finish+1.06f)){
   if(!Check(!Panel.Open&&!F.Ready&&F.Deck.Selected==58&&F.Deck.Shown==58&&
     F.P->Hero==0&&Snapshot()==Draft,TEXT("pointer inspect, save isolation")))return;
  }
  Press(Select,Finish+1.19f);
  if(Due(Finish+1.51f)){
   if(!Check(F.Ready&&F.P->Hero==58&&!F.Deck.Visible&&!Panel.Open&&!F.Firing&&Seen==60&&Views==8,TEXT("deploy confirmed operator")))return;
   UE_LOG(LogTemp,Display,TEXT("OperatorWall complete PASS portraits=%d clips=%d views=%d xbox=1 stick=1 mouse=1 keyboard=1 isolated=1 deployed=58"),Seen,Seen,Views);
   FPlatformMisc::RequestExit(false);
  }
  return;
 }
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
     static const TCHAR* const DeckIds[]={TEXT("deck_kora"),TEXT("deck_vale"),TEXT("deck_juno"),TEXT("deck_cairn"),TEXT("deck_rill"),TEXT("deck_orris"),TEXT("deck_suri"),TEXT("deck_kest"),TEXT("deck_ziva"),TEXT("deck_garr"),TEXT("deck_ione"),TEXT("deck_hexa"),TEXT("deck_omar"),TEXT("deck_seya"),TEXT("deck_nox"),TEXT("deck_tycho"),TEXT("deck_oona"),TEXT("deck_brax"),TEXT("deck_tala"),TEXT("deck_orin"),TEXT("deck_vexa"),TEXT("deck_ulix"),TEXT("deck_zeno"),TEXT("deck_amra"),TEXT("deck_ivo"),TEXT("deck_reko"),TEXT("deck_opia"),TEXT("deck_wren"),TEXT("deck_neve"),TEXT("deck_doro"),TEXT("deck_suko"),TEXT("deck_jada"),TEXT("deck_voss"),TEXT("deck_myra"),
        TEXT("deck_aris"),TEXT("deck_beck"),TEXT("deck_ceto"),TEXT("deck_dian"),TEXT("deck_enzo"),TEXT("deck_faye"),TEXT("deck_goro"),TEXT("deck_hali"),TEXT("deck_ivar"),TEXT("deck_lumi"),TEXT("deck_pax"),TEXT("deck_yara")};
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
