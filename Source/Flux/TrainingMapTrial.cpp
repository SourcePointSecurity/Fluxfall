#include "TrainingMap.h"
#if FLUX_TRAINING_MAP && !UE_BUILD_SHIPPING
#include "Field.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

namespace FluxTraining
{
 // Test actual destinations rather than the highlighted name or button.
 static bool Arrived(const AField& F,const FGoal& R)
 {
  const auto& Hub=F.TalentDesk;
  if(!F.Menu||Hub.Training)return false;
  const int Page=Talent(R.Board);
  if(Page>=0)return Hub.Editing&&Hub.Plan.PageId==Page&&Hub.Plan.Subject==R.Id&&!Hub.Plan.Dirty();
  if(Hub.Active)return false;
  switch(R.Board){
   case EBoard::Calling:return F.Classes.Active&&F.Classes.Editing&&F.Classes.Id==R.Id&&!F.Classes.Dirty();
   case EBoard::Core:return F.Tree&&F.Node==0;
   case EBoard::Ascension:return F.Tree&&F.Node==15;
   case EBoard::Doctrine:return F.Tree&&F.Node==30;
   case EBoard::Gun:return F.Tree&&F.Node==45;
   case EBoard::School:return F.Tree&&F.Node==60&&F.School==R.Id;
   case EBoard::Technique:return F.Technique.Board;
   case EBoard::Pet:return F.PetDesk.Active&&F.PetDesk.Pet==R.Id;
   case EBoard::Hero:return F.HeroPage&&!F.CrewMenu.Advanced;
   case EBoard::HeroFork:return F.HeroPage&&F.CrewMenu.Advanced;
   case EBoard::PowerPath:return F.Paths.Active;
   case EBoard::Blade:return F.Blades.Open&&F.Blades.SkillPage&&F.Blades.Family==R.Id;
   case EBoard::BladeArt:return F.Blades.Open&&F.Blades.Arts.Page&&F.Blades.Family==R.Id;
   case EBoard::Gunsmith:return F.BenchDesk.Active&&F.BenchDesk.Gun==R.Id;
   case EBoard::Fieldcraft:return F.Craft.Desk.Open&&F.Craft.Desk.Page==R.Id;
   case EBoard::Legacy:return F.GunTrack.Desk.Id==R.Id;
   case EBoard::Evolution:return F.Magic.Evolution.Desk.Id==R.Id&&!F.Magic.Verses.Desk.Open();
   case EBoard::Verse:return F.Magic.Evolution.Desk.Id==R.Id&&F.Magic.Verses.Desk.Id==R.Id;
   default:return false;
  }
 }
}

void FluxTrainingMapTrial(AField& F,APlayerController& PC,float Previous)
{
 using namespace FluxTraining;
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  int Checks=0,Views=0,Visits=0,Ammo=0;
  FGoal Pin,Destination;
  TArray<uint8> Before;
  bool Finished=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 auto& M=F.TalentDesk;
 const float T=F.Clock;
 auto End=[&](bool OK){
  S.Finished=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("TrainingMap complete FAIL checks=%d visits=%d t=%.2f"),S.Checks,S.Visits,T);}
  else{UE_LOG(LogTemp,Display,TEXT("TrainingMap complete PASS checks=%d views=%d visits=%d writes=0"),S.Checks,S.Views,S.Visits);}
  FPlatformMisc::RequestExit(false);
 };
 const auto* Flags=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!F.P||F.Dead||T>55||
    F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxTrainingMap"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool OK,const TCHAR* What){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("TrainingMap FAIL %s t=%.2f open=%d map=%d node=%d board=%d subject=%d"),
    What,T,int(M.Active),int(M.Training.IsValid()),F.Node,int(S.Destination.Board),S.Destination.Id);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  ++S.Views;
  if(FApp::CanEverRender()&&FParse::Param(Flags,TEXT("FluxShots"))&&!FParse::Param(Flags,TEXT("NullRHI")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
     (FString(TEXT("TrainingMap"))+Name+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Stamp,FKey K,float Hold=.075f){
  if(At(Stamp)||At(Stamp+Hold))PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Stamp)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float Value){
  PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Value,T-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float Stamp,FluxTraining::FRect Box){
  if(!At(Stamp))return;
  auto& Mouse=F.Pointer;
  Mouse.Synthetic=Mouse.Inject=true;
  Mouse.Width=1920;Mouse.Height=720;Mouse.Px=Box.X+Box.W*.5f+320;Mouse.Py=Box.Y+Box.H*.5f;
 };
 auto Map=[&](EPage Page){return M.Active&&M.Training&&M.Training->Order.Page==Page;};
 auto Pinned=[&]()->const FRow*{
  if(!M.Training||M.Training->PinRow<0)return nullptr;
  return &M.Training->Rows[M.Training->PinRow];
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 if(At(.19f)){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=1;P.Equipped=0;P.PetSlot=FieldPet::Alone;
  P.EquipSpell(0,0);P.EquipSpell(1,1);
  FieldPet::Repair(P);FluxTalent::Repair(P);P.Bench.Repair(P);P.Edges.Repair();
  F.Sector();F.Spawn=999;F.Anomaly=0;
  for(auto& V:F.Bots)V.Stun=80;
  Check(CanPin(F)&&P.Owned.Contains(1)&&P.TrainingGoal==FIntVector::ZeroValue,TEXT("fresh transient profile"));
 }
 Key(.4f,EKeys::Gamepad_DPad_Up);
 if(At(.67f)){
  Check(F.Menu&&F.Tree&&!M.Active&&F.Node==0,TEXT("Skills"));
  S.Ammo=F.Ammo;Snap(TEXT("Skills"));
 }
 Key(.85f,EKeys::Gamepad_LeftTrigger,.21f);
 if(At(1.19f)){Check(M.Active&&!M.Editing&&!M.Training,TEXT("Build Room"));Snap(TEXT("Room"));}
 Key(1.34f,Y);
 if(At(1.56f)){
  Check(Map(EPage::Start)&&!M.Training->Direct&&M.Training->Count==KitRows,TEXT("First Steps"));
  if(M.Training){
   const auto& D=*M.Training;
   for(int I=0;I<Visible;++I)Check(D.Order.Count>I&&D.Rows[D.Order.Items[I]].Spendable(),TEXT("immediate investment"));
   S.Pin=D.Rows[D.Order.Items[2]].Bar.Key;
   Check(S.Pin.Exact({EBoard::GunBoard,0,2}),TEXT("first weapon milestone"));
  }
  Snap(TEXT("First"));
 }
 Key(1.71f,EKeys::Gamepad_DPad_Down);
 if(At(1.90f))Check(Map(EPage::Start)&&M.Training->Order.At==1,TEXT("d-pad moves one row"));
 Key(2.02f,EKeys::Gamepad_RightShoulder);
 if(At(2.22f)){Check(Map(EPage::Spend)&&M.Training->Order.Count==M.Training->Ready,TEXT("Spend Now"));Snap(TEXT("Spend"));}
 Key(2.35f,EKeys::E);
 if(At(2.56f)){Check(Map(EPage::Milestones)&&M.Training->Order.Count==KitRows,TEXT("Milestones"));Snap(TEXT("Goals"));}
 if(T>2.6f&&T<3.12f)Axis(EKeys::Gamepad_LeftX,T>2.7f&&T<2.86f?.99f:0.f);
 if(At(3.f))Check(Map(EPage::Milestones)&&M.Training->Order.At==Visible,TEXT("left stick pages"));
 Click(3.15f,Tabs(0));Click(3.35f,Line(2));Key(3.58f,X);
 if(At(3.82f)){
  Check(Map(EPage::Start)&&Pinned()&&Goal(P).Exact(S.Pin)&&!Pinned()->Bar.Ready(),TEXT("pin from gamepad"));
  Snap(TEXT("Pinned"));
 }
 Key(3.95f,B);
 if(At(4.14f))Check(M.Active&&!M.Training&&!M.Editing,TEXT("back to index"));
 Key(4.28f,EKeys::C);Key(4.57f,Y);
 if(At(4.77f))Check(Map(EPage::Milestones)&&M.Training->Order.Row()==M.Training->PinRow,TEXT("find pin"));
 Key(4.91f,A);
 if(At(5.12f))Check(Arrived(F,S.Pin),TEXT("weapon tree without spending"));
 Key(5.24f,B);Key(5.53f,B);
 if(At(5.75f))Check(F.Menu&&F.Tree&&!M.Active,TEXT("back to Skills"));
 Key(5.9f,EKeys::M);
 if(At(6.12f))Check(Map(EPage::Start)&&M.Training->Direct,TEXT("direct keyboard shortcut"));
 Key(6.25f,EKeys::Escape);
 if(At(6.47f))Check(F.Menu&&F.Tree&&!M.Active,TEXT("Escape returns directly"));
 if(T>6.5f&&T<7.23f)Axis(EKeys::Gamepad_RightY,T>6.68f&&T<6.89f?.99f:0.f);
 if(At(7.05f)){
  Check(Map(EPage::Start)&&M.Training->Direct,TEXT("right-stick shortcut"));
  P.Equipped=1;P.GunXP[1]=GunLegacy::FloorXP(5);
 }
 if(At(7.31f)){
  Check(Pinned()&&!Pinned()->Reading.Active&&!Pinned()->Bar.Complete()&&M.Training->Count==MaxRows,TEXT("pin follows original subject"));
  Snap(TEXT("OffKit"));
 }
 Click(7.50f,Jump);
 if(At(7.68f)){
  Check(!M.Active&&F.Menu&&!F.Tree&&P.Owned.IsValidIndex(F.Cursor)&&P.Owned[F.Cursor]==0&&P.Equipped==1,TEXT("review without equipping"));
  F.ArmoryDesk.Active=false;F.Tree=true;F.Node=0;P.Equipped=0;P.GunXP[0]=GunLegacy::FloorXP(2);
 }
 Click(7.91f,SkillButton);
 if(At(8.12f)){
  Check(Map(EPage::Start)&&Pinned()&&Pinned()->Bar.Ready(),TEXT("goal reached stays pinned"));
  Snap(TEXT("Met"));
 }
 Key(8.28f,EKeys::R);
 if(At(8.51f))Check(!Pinned()&&P.TrainingGoal==FIntVector::ZeroValue&&F.Ammo==S.Ammo&&!F.Firing,TEXT("clear without changing ammo"));
 Click(8.66f,Back);
 if(At(8.85f)){
  Check(!M.Active&&F.Tree&&F.Menu,TEXT("back by pointer"));
  P.Level=80;P.Shards=9;P.PetSlot=FieldPet::Faro;
  P.PlateStock.Init(UndertowPlate::Need[10],UndertowPlate::Count);P.FitPlate(7,0);
  P.GunXP[0]=GunLegacy::FloorXP(40);
  for(int Id=0;Id<UFluxSave::SchoolCount;++Id)P.AwardSpellXP(Id,52000);
  FluxTalent::Repair(P);P.Bench.Repair(P);P.Edges.Repair();
  Check(P.Plate==7&&UGameplayStatics::SaveGameToMemory(&P,S.Before),TEXT("career profile snapshot"));
 }
 // Only the selection is injected in this sweep. Each jump uses the normal
 // pointer, neutral frame, menu dispatch and destination initialization.
 constexpr float First=9.10f,Step=.72f;
 for(int I=0;I<KitRows;++I){
  const float Start=First+I*Step;
  if(At(Start)){
   if(F.BenchDesk.Active)F.BenchDesk.End(F,PC);
   if(F.Blades.Open)F.Blades.End(F,PC);
   if(F.Classes.Active)F.Classes.Close(F,PC);
   F.Craft.Desk={};F.GunTrack.Desk={};F.Magic.Evolution.Desk={};F.Magic.Verses.Desk={};
   F.Paths.Active=F.Technique.Board=F.PetDesk.Active=F.Ward.Active=F.HeroPage=F.ArmoryDesk.Active=false;
   F.Menu=F.Tree=true;F.Node=0;M={};M.Enter(F,PC);
  }
  Click(Start+.16f,MapButton);
  if(At(Start+.35f)){
   Check(Map(EPage::Start)&&M.Training->Count==KitRows,TEXT("pointer entry"));
   if(M.Training&&M.Training->Count>I){
    auto& D=*M.Training;
    D.Order.Build(EPage::Milestones,D.Rows,D.Count,I);
    S.Destination=D.Rows[I].Bar.Key;
    Check(D.Order.Row()==I,TEXT("target visible"));
   }
  }
  Click(Start+.45f,Jump);
  if(At(Start+.63f)){
   Check(Arrived(F,S.Destination),TEXT("destination"));
   ++S.Visits;
  }
 }
 if(At(First+Step*KitRows)){
  TArray<uint8> After;
  Check(UGameplayStatics::SaveGameToMemory(&P,After)&&S.Before==After,TEXT("every board is a read-only visit"));
  End(!F.TrialFail&&S.Visits==KitRows&&!F.SaveFail&&!P.SaveRevision());
 }
}
#endif
