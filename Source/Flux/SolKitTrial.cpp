#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxSolKitTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views;
 static float Before;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Done=false;Views=0;Before=0;}
 if(Done)return;
 const float T=F.Clock;
 const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("SolKit complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("SolKit complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>13||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxSolKit"))||
    (Pictures&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto* P=F.P.Get();
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.071f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("SolKit OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("SolKit FAILED %s t=%.2f hero=%d menu=%d crew=%d adv=%d path=%d node=%d active=%d mode=%d remaining=%.2f"),
     Label,T,P->Hero,int(F.Menu),int(F.HeroPage),int(F.CrewMenu.Advanced),int(F.Paths.Active),F.HeroNode,F.ActiveCrew.Hero,F.ActiveCrew.Mode,F.HeroCD);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Pictures)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("No pending shot"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right,Up=EKeys::Gamepad_DPad_Up,Left=EKeys::Gamepad_DPad_Left;
 if(At(.11f)){
  F.Ready=true;P->Hero=Crew::Ferris;P->CampaignSeed=F.Seed=757;P->Level=50;P->Shards=9;
  P->HeroRanks.Init(0,Crew::RankSlots);P->HeroChoices.Init(0,Crew::ChoiceSlots);P->HeroPaths.Init(0,Crew::Count);
  F.Sector();F.Spawn=999;F.Evade=90;F.Tune[5]=0;
  if(F.Bots.IsEmpty()){Stop(false);return;}
  auto& Target=F.Bots[0];Target.Pos=Target.Prev=F.Nav.OnFloor(FVector(680,0,0));
  Target.Actor->SetActorLocation(Target.At(85));Target.Stun=90;Target.HP=Target.Max=30000;
 }
 Key(.33f,Left);Key(.55f,Y);Key(.73f,A);Key(.92f,Down);Key(1.11f,A);
 if(At(1.28f)){
  Check(F.HeroPage&&P->Hero==Crew::Kora&&Crew::Rank(P,0)==1&&Crew::Rank(P,2)==1&&Crew::Points(P)==7,TEXT("Earn and spend on Kora"));
  Snap(TEXT("CastKoraTalents"));
 }
 Key(1.43f,EKeys::Gamepad_RightShoulder);Key(1.64f,Down);Key(1.85f,A);
 if(At(2.03f)){
  Check(F.CrewMenu.Advanced&&Crew::Build(P).Mode==1&&Crew::Build(P).Capacity==1,TEXT("First light selected"));
  Snap(TEXT("CastKoraStyle"));
 }
 Key(2.19f,EKeys::P);Key(2.39f,A);
 if(At(2.56f)){
  Check(F.Paths.Active&&P->HeroPaths[Crew::Kora]==1,TEXT("Open Kora path"));Snap(TEXT("CastKoraPath"));
 }
 Key(2.76f,B);Key(2.96f,B);Key(3.16f,B);Key(3.40f,Down);
 if(At(3.65f)){
  Check(!F.Menu&&F.Sol.Active()&&F.ActiveCrew.Hero==Crew::Kora&&F.ActiveCrew.Mode==1&&F.ActiveCrew.Capacity==1&&
    F.Paths.Window.Hero==Crew::Kora&&F.HeroCD>19,TEXT("Cast snapshot and path both active"));
 }
 Key(3.84f,Left);Key(4.04f,EKeys::K);Key(4.24f,Up);Key(4.44f,Right);Key(4.64f,A);
 if(At(4.82f)){
  Check(Crew::Build(P).Mode==2&&F.ActiveCrew.Mode==1&&F.Sol.Active(),TEXT("Build swap cannot alter a pending slash"));
  Before=F.HeroCD;
 }
 Key(5.f,Y);
 if(At(5.17f)){
  Check(P->Hero==Crew::Vale&&!F.Sol.Active()&&F.ActiveCrew.Hero<0&&F.Paths.Window.Hero<0&&
    FMath::Abs(F.HeroCD-Before*22.f/20.f)<.01f,TEXT("Swap cancels guard and preserves time fraction"));
 }
 Key(5.31f,A);
 if(At(5.46f)){
  Check(Crew::Build(P).Mode==2&&Crew::Build(P).Shots==8&&!Crew::Build(P).Shield,TEXT("Conduit selected"));
  Snap(TEXT("CastValeStyle"));
 }
 Key(5.66f,EKeys::K);Key(5.87f,Down);Key(6.08f,A);Key(6.28f,Down);Key(6.48f,A);
 if(At(6.66f)){
  Check(!F.CrewMenu.Advanced&&Crew::Rank(P,1)==1&&Crew::Build(P).Radius==175.f,TEXT("Broader lane updates radius"));
  Snap(TEXT("CastValeTalents"));
 }
 Key(6.85f,EKeys::P);Key(7.07f,Right);Key(7.27f,A);
 if(At(7.43f)){
  Check(P->HeroPaths[Crew::Vale]==2&&P->HeroPaths[Crew::Kora]==1,TEXT("Independent followups"));
  Snap(TEXT("CastValePath"));
 }
 Key(7.65f,B);Key(7.86f,B);Key(8.08f,B);
 if(At(8.28f)){
  Check(!F.Menu&&F.HeroCD>0,TEXT("No free cooldown"));
  F.HeroCD=0;PC->SetControlRotation(FRotator::ZeroRotator);
 }
 Key(8.49f,EKeys::Z);
 if(At(8.74f)){
  Check(F.Sol.Active()&&F.ActiveCrew.Hero==Crew::Vale&&F.ActiveCrew.Mana==20&&F.ActiveCrew.Shots==8&&
    F.Paths.Window.Hero==Crew::Vale&&F.HeroCD>21,TEXT("Keyboard deploys Conduit"));
 }
 Key(8.95f,EKeys::J);Key(9.16f,EKeys::C);
 if(At(9.36f))Check(P->Hero==Crew::Juno&&F.HeroPage&&F.HeroCD>20&&!F.Sol.Active()&&F.Paths.Window.Hero<0,TEXT("Next operator clears lane"));
 Key(9.57f,EKeys::V);
 if(At(9.86f)){
  Check(P->Hero==Crew::Vale&&Crew::Build(P).Mode==2&&Crew::Points(P)==7&&P->Shards==9,TEXT("Return to Vale retains build"));
  Stop(!Pictures||Views==6);
 }
}
#endif
