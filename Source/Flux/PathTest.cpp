#include "Field.h"
#include "Hero.h"
#include "ShotCredit.h"
#include "PathTree.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPathBranchTest,"Flux.Slipstream.Paths.Branches",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FPathBranchTest::RunTest(const FString& Parameters)
{
 // Portable tree checks begin
 using namespace SlipPaths;
 int Valid=0,Stories=0,Choices=0;
 for(int Raw=-2048;Raw<=Alternate+2048;++Raw){
  const bool Standard=Raw>=0&&Raw<27;
  const bool Tagged=Raw>=Alternate&&Raw<Alternate+27;
  const int Base=Tagged?Raw-Alternate:Raw;
  const bool Active=(Standard||Tagged)&&Base%3!=0;
  TestTrue(TEXT("No damaged or reserved codes can activate"),Legal(Raw)==(Raw==0||Active));
  if(!Active){
   TestTrue(TEXT("Malformed codes clear at every level"),Clean(Raw,2)==0&&Clean(Raw,8)==0&&Clean(Raw,950)==0&&!Other(Raw));
   continue;
  }
  ++Valid;
  TestTrue(TEXT("Tag survives only for an open alternative"),
     Clean(Raw,1)==0&&Clean(Raw,2)==(Base%3)+(Tagged?Alternate:0)&&
     Clean(Raw,8)==(Base%9)+(Tagged?Alternate:0)&&Clean(Raw,18)==Raw&&
     Pick(Raw,3)==(Tagged?2:1)&&Other(Raw)==Tagged);
  for(int Level:{1,2,7,8,17,18,950})for(int N=0;N<Nodes;++N)for(bool Clear:{false,true}){
   const int Next=Write(Raw,N,Level,Clear);
   TestTrue(TEXT("No choice grants an extra locked row"),Legal(Next)&&Next==Clean(Next,Level)&&
    (!Clear||N>=2||Next==0)&&(!Clear||N/2!=ActionRow||!Other(Next)));
   ++Choices;
  }
 }
 TestTrue(TEXT("All 36 legal combinations"),Valid==36&&Choices==4032);
 for(int N=0;N<Nodes;++N){
  const auto Z=Tree::PickBox(N);
  TestTrue(TEXT("Mouse targets and controller order agree"),Tree::Hit(Z.Center(),Z.Middle())==N&&
   Move(Move(N,0,1),0,-1)==N&&Move(Move(N,1,0),-1,0)==N&&Move(N,0,1)/2==StageRow((Visual(N/2)+1)%Rows));
 }
 OperatorCards::FSelector Axis;
 TestTrue(TEXT("No carried input, bounded repeat and fresh stick on rejoin"),
  !Axis.Move(.85f,0,false)&&!Axis.Move(0,.02f,false)&&Axis.Move(-1,.03f,false)==1&&
  !Axis.Move(-1,.30f,false)&&Axis.Move(-1,.53f,false)==1&&!Axis.Move(-1,.59f,true)&&!Axis.Move(-1,.9f,false));
 for(int H=0;H<Heroes;++H)for(int Side=0;Side<2;++Side)for(int Level:{1,2,7,8,17,18,950}){
  const int Code=Suggest(H,Side,Level);
  TestTrue(TEXT("Preview cannot bypass a lock"),Legal(Code)&&bool(Pick(Code,0))==(Level>=2)&&
   Pick(Code,3)==(Level>=2?Side+1:0)&&bool(Pick(Code,1))==(Level>=8)&&bool(Pick(Code,2))==(Level>=18));
  if(!Code)continue;
  FWindow W;
  W.Begin(H,Code,Level,0,100);
  const int Stamp=W.Serial;
  for(int I=0;I<NeedCount(H,Code);++I)W.Signal(H,103,W.GoalNow(),Stamp);
  TestTrue(TEXT("Both routes arm and spend once"),W.Spend(H,106)&&!W.Spend(H,106)&&W.Serial!=Stamp&&W.Code==Code);
  if(Pick(Code,2))TestTrue(TEXT("Finish once after action"),W.Signal(H,108,W.GoalNow(),W.Serial)==ESignal::Reward);
  TestTrue(TEXT("No lingering window"),W.Phase==EPhase::Off);
  ++Stories;
 }
 TestTrue(TEXT("Every preview and unlock threshold"),Stories==Heroes*12);
 // Portable tree checks end
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPathProfileTest,"Flux.Slipstream.Paths.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FPathProfileTest::RunTest(const FString& Parameters)
{
 auto AlternateSave=[&](){
  using namespace SlipPaths;
  auto* P=NewObject<UFluxSave>();
  P->Level=28;P->Hero=11;P->Shards=9;P->Normalize();
  for(int H=0;H<Heroes;++H)P->HeroPaths[H]=Suggest(H,1,P->Level);
  const auto Draft=FLoadoutRules::Capture(*P,0);
  P->Presets={Draft};
  TArray<uint8> Data;
  if(!TestTrue(TEXT("In-memory save"),UGameplayStatics::SaveGameToMemory(P,Data)))return false;
  auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(!TestNotNull(TEXT("In-memory restore"),Q))return false;
  Q->Normalize();
  const int Code=P->HeroPaths[11];
  TestTrue(TEXT("All operator choices and preset survive a reload"),Q->HeroPaths==P->HeroPaths&&Q->Presets.Num()&&Q->Presets[0].PathCode==Code);
  Q->HeroPaths[11]=1;
  FString Why;
  TestTrue(TEXT("Restores the alternative"),FLoadoutRules::Commit(*Q,Draft,Why)&&Q->HeroPaths[11]==Code);
  auto Corrupt=Draft;
  Corrupt.PathCode=Code|0x4000;
  TestTrue(TEXT("Invalid high bits cannot change the build"),!FLoadoutRules::Commit(*Q,Corrupt,Why)&&Q->HeroPaths[11]==Code);
  return true;
 };
 if(!AlternateSave())return false;
 auto* Profile=NewObject<UFluxSave>();
 Profile->Level=30;Profile->Hero=10;Profile->Shards=9;Profile->HeroPaths.Reset();
 Profile->Normalize();
 TestTrue(TEXT("Defaults are inert"),Profile->HeroPaths.Num()==SlipPaths::Heroes&&!FOperatorPaths::Read(*Profile,10));
 Profile->HeroChoices[30]=1;Profile->HeroRanks[60]=2;Profile->HeroPaths[10]=26;Profile->HeroPaths[11]=13;
 Profile->Owned.AddUnique(216);Profile->Rolls[216].TemperHits=65;Profile->Rolls[216].Favorite=true;
 Profile->RelicStock[14]=7;Profile->Relic=14;Profile->RelicFocus=8;Profile->RelicMeter=2;
 auto Saved=FLoadoutRules::Capture(*Profile,0);
 auto Old=Saved;Old.PathCode=INDEX_NONE;
 auto Blank=Saved;Blank.PathCode=0;
 auto Damaged=Saved;Damaged.PathCode=27;
 Profile->Presets={Saved,Old,Blank,Damaged};
 TArray<uint8> Data;
 if(!TestTrue(TEXT("Save in memory"),UGameplayStatics::SaveGameToMemory(Profile,Data)))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!TestNotNull(TEXT("Restore in memory"),Q))return false;
 Q->Normalize();
 TestTrue(TEXT("Worn path round trip and no changes to old rank array"),Q->HeroPaths==Profile->HeroPaths&&
  Q->Presets[0].PathCode==26&&Q->Presets[0].Ranks.Num()==77&&Q->Presets[1].PathCode==INDEX_NONE&&
  !Q->Presets[2].PathCode&&Q->Presets[3].PathCode==INDEX_NONE&&Q->Presets[3].Ranks==Saved.Ranks);
 FString Why;
 Q->HeroPaths[10]=1;
 TestTrue(TEXT("Legacy v1 keeps destination choice"),FLoadoutRules::Commit(*Q,Old,Why)&&Q->HeroPaths[10]==1);
 TestTrue(TEXT("Intentional blank removes path"),FLoadoutRules::Commit(*Q,Blank,Why)&&Q->HeroPaths[10]==0);
 TestTrue(TEXT("New preset restores one path only"),FLoadoutRules::Commit(*Q,Saved,Why)&&Q->HeroPaths[10]==26&&Q->HeroPaths[11]==13&&
  Q->Rolls[216].TemperHits==65&&Q->Rolls[216].Favorite&&Q->Shards==9&&Q->HeroRanks[60]==2&&Q->HeroChoices[30]==1&&
  Q->Relic==14&&Q->RelicStock[14]==7&&Q->RelicFocus==8&&Q->RelicMeter==2);
 Q->Level=17;Q->Hero=9;
 TestTrue(TEXT("Locked recall rejected atomically"),!FLoadoutRules::Commit(*Q,Saved,Why)&&!Why.IsEmpty()&&Q->Hero==9);
 TestTrue(TEXT("Malformed direct recall rejected"),!FLoadoutRules::Commit(*Q,Damaged,Why)&&Q->Hero==9);
 Q->HeroPaths={1,2,3,-1,MAX_int32,26,13,0,0,0,0,0,0,0};Q->Normalize();
 TestTrue(TEXT("Keep legal opening and style, drop locked finish and damaged data"),Q->HeroPaths.Num()==SlipPaths::Heroes&&
  Q->HeroPaths[0]==1&&Q->HeroPaths[1]==2&&Q->HeroPaths[2]==0&&Q->HeroPaths[3]==0&&Q->HeroPaths[4]==0&&
  Q->HeroPaths[5]==8&&Q->HeroPaths[6]==4);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPathWindowTest,"Flux.Slipstream.Paths.Windows",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FPathWindowTest::RunTest(const FString& Parameters)
{
 // Portable cases begin
 using namespace SlipPaths;
 int Total=0;
 for(int H=0;H<Heroes;++H)for(int Code=1;Code<27;++Code){
  if(!Legal(Code))continue;
  ++Total;
  FWindow S;S.Begin(H,Code,18,47,1);
  const auto GoalId=S.GoalNow();
  const int Stamp=S.Serial;
  TestTrue(TEXT("Opening and arbitrary second input cannot grant free release"),
   GoalId!=EGoal::None&&!S.Spend(H,1.1f)&&S.Signal(H,2,GoalId,Stamp-1)==ESignal::Idle&&
   S.Signal((H+1)%Heroes,2,GoalId,Stamp)==ESignal::Idle&&!S.Count);
  for(int I=1;I<=NeedCount(H,Code);++I){
   const auto Value=S.Signal(H,2,GoalId,Stamp);
   TestTrue(TEXT("Arm on exact count"),Value==(I==NeedCount(H,Code)?ESignal::Ready:ESignal::Idle));
  }
  TestTrue(TEXT("One release per activation"),S.Spend(H,5.99f)&&!S.Spend(H,5.995f)&&Stamp!=S.Serial);
  if(Pick(Code,2)){
   const auto LastGoal=S.GoalNow();
   TestTrue(TEXT("Finish rejects stale shots and has no repeat"),LastGoal!=EGoal::None&&
    S.Signal(H,6,LastGoal,Stamp)==ESignal::Idle&&S.Signal(H,6,LastGoal,S.Serial)==ESignal::Reward&&
    S.Signal(H,6,LastGoal,S.Serial)==ESignal::Idle);
  }
  S.Begin(H,Code,18,19,2);
  TestTrue(TEXT("Opening expiration"),!S.Alive(H,10)&&S.Signal(H,10,GoalId,S.Serial)==ESignal::Idle&&!S.Spend(H,10));
  S.Clear();TestTrue(TEXT("Cleared windows cannot pay"),!S.Alive(H,1)&&!S.Spend(H,1));
 }
 TestTrue(TEXT("All operators have eighteen active paths each"),Total==Heroes*18);
 TestTrue(TEXT("Free choice gating"),Write(0,0,1)==0&&Write(0,1,2)==2&&Write(2,3,7)==2&&
  Write(2,3,8)==8&&Write(8,5,17)==8&&Write(8,5,18)==26&&Write(26,1,18,true)==0&&Write(26,2,18,true)==20);
 // Portable cases end
 return true;
}
#endif

// -FluxTrial -FluxPaths [-FluxShots]. No profile I/O or settings writes.
void AField::PathTest(float Previous)
{
#if !UE_BUILD_SHIPPING
 if(!Test||!TrialMode)return;
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPathActions"))){
  extern void FluxPathActionTrial(AField&,float);
  FluxPathActionTrial(*this,Previous);return;
 }
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto Button=[&](float At,FKey K){
  if(Tap(At)||Tap(At+.072f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto TriggerAxis=[&](float Depth){PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTriggerAxis,Depth,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){UE_LOG(LogTemp,Display,TEXT("Paths OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Paths FAILED %s t=%.2f menu=%d crew=%d active=%d hero=%d node=%d result=%d count=%d phase=%d"),
    What,Clock,int(Menu),int(HeroPage),int(Paths.Active),P->Hero,Paths.Node,Paths.Window.Code,Paths.Window.Count,int(Paths.Window.Phase));
  }
 };
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  }
 };
 const auto Press=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right,Down=EKeys::Gamepad_DPad_Down;
 if(Tap(.09f)){
  Ready=true;P=NewObject<UFluxSave>();P->CampaignSeed=Seed=757;P->Shards=9;Sector();Spawn=999;
  if(Bots.Num()){
   auto& Enemy=Bots[0];Enemy.Pos=Enemy.Prev=Nav.OnFloor(FVector(390,0,0));
   Enemy.Actor->SetActorLocation(Enemy.At(85));Enemy.Variant=0;Enemy.Stun=90;Enemy.HP=Enemy.Max=30000;
  }
 }
 const bool Holding=Clock>=3.05f&&Clock<3.84f;
 const bool FiringTest=Clock>=4.35f&&Clock<5.10f;
 TriggerAxis(Holding||FiringTest?.87f:0.f);
 Button(.27f,EKeys::Gamepad_DPad_Left);Button(.47f,EKeys::P);Button(.65f,Press);
 if(Tap(.8f)){
  Check(Paths.Active&&HeroPage&&!FOperatorPaths::Read(*P,0)&&!Paths.Notice.IsEmpty(),TEXT("locked opening cannot be learned"));
  Shot(TEXT("PathsLocked"));
 }
 if(Tap(.91f)){P->Level=18;HP=P->MaxHP();}
 Button(1.03f,Press);
 Button(1.20f,Down);Button(1.20f,Press);
 if(Tap(1.34f))Check(P->HeroPaths[0]==1&&Paths.Node==6,TEXT("navigation to the new action row wins over accept"));
 Button(1.34f,Down);
 Button(1.43f,EKeys::Gamepad_DPad_Right);Button(1.60f,Press);
 Button(1.77f,Down);Button(1.95f,Press);
 if(Tap(2.09f)){
  Check(P->HeroPaths[0]==25&&P->Shards==9&&P->Hero==0,TEXT("mixed path equipped without spending talents"));
  Shot(TEXT("PathsCrossfire"));
 }
 Button(2.22f,Down);Button(2.40f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(2.54f))Check(Paths.Confirm&&P->HeroPaths[0]==25,TEXT("full respec requires confirmation"));
 Button(2.65f,Back);Button(2.84f,Back);
 if(Tap(2.97f))Check(!Paths.Active&&HeroPage&&P->HeroPaths[0]==25,TEXT("cancel then back to crew"));
 if(Tap(3.21f))Check(Paths.Active&&Paths.Node==0&&!Workshop.Active,TEXT("RT opens operator paths only"));
 Button(3.28f,Back);Button(3.46f,Back);Button(3.64f,Back);
 if(Tap(3.79f))Check(!Menu&&!Firing&&Ammo==P->Magazine()&&!Workshop.Active,TEXT("held trigger cannot fire through menu exit"));
 Button(4.00f,Down);
 if(Tap(4.17f)){
  Check(Paths.Window.Code==25&&HeroCD>0&&PowerTime>0,TEXT("successful power opens eight-second challenge"));
  P->HeroPaths[0]=2;
  Shot(TEXT("PathsOpening"));
 }
 if(Clock>4.18f&&Clock<5.72f&&Bots.Num())PC->SetControlRotation((Bots[0].At(108)-Eye->GetComponentLocation()).Rotation());
 if(Tap(5.27f)){
  Check(Paths.Window.Code==25&&Paths.Window.Phase==SlipPaths::EPhase::Armed&&Ammo<P->Magazine(),TEXT("real RT hits arm original snapshot"));
  Shot(TEXT("PathsReady"));
  if(Bots.Num())Bots[0].HP=Bots[0].Max=30000;
 }
 Button(5.44f,Down);
 if(Tap(5.59f)){
  Check(Paths.Window.Phase==SlipPaths::EPhase::Finish&&HeroCD>0&&Bots.Num()&&Bots[0].HP<30000,TEXT("second press fires bounded fan, keeps original cooldown"));
  Shot(TEXT("PathsRelease"));
 }
 Button(5.78f,Back);
 if(Clock>5.77f&&Clock<6.22f&&Bots.Num()){
  const auto& Body=Bots[0];
  const double Range=FVector::Dist2D(Body.Pos,Eye->GetComponentLocation());
  if(EyeShells.Contains(Body.Actor))TrialGate=1701;
  if(Tap(5.96f)||Tap(6.18f)){
   UE_LOG(LogTemp,Display,TEXT("Paths eye clearance t=%.2f range=%.1f hidden=%d"),Clock,Range,EyeShells.Num());
  }
 }
 if(Tap(5.96f)){
  Check(Shield>0&&Paths.Window.Phase==SlipPaths::EPhase::Off&&DashCD>0,TEXT("real dash consumes selected finish"));
  Shot(TEXT("PathsFinish"));
 }
 Button(6.10f,Down);
 if(Tap(6.25f)){
  Check(TrialGate==1701&&EyeShells.IsEmpty()&&Bots.Num()&&!PC->HiddenActors.Contains(Bots[0].Actor),TEXT("dash crosses a helmet and restores the target"));
  Check(Paths.Window.Phase==SlipPaths::EPhase::Off&&HeroCD>0,TEXT("repeat input cannot restart cooldown"));
  P->Hero=Crew::Beryl;P->HeroPaths[Crew::Beryl]=26;Sector();Spawn=999;
 }
 Button(6.44f,EKeys::J);Button(6.63f,EKeys::P);
 if(Tap(6.79f)){
  Check(Paths.Active&&Paths.Node==1&&P->Hero==Crew::Beryl,TEXT("keyboard finds another operator's saved path"));
  Shot(TEXT("PathsBeryl"));
 }
 Button(6.91f,EKeys::R);Button(7.10f,EKeys::SpaceBar);
 if(Tap(7.26f)){
  Check(Paths.Active&&!P->HeroPaths[11]&&P->HeroPaths[0]==2&&P->Shards==9,TEXT("respec only resets selected operator"));
 }
 Button(7.38f,EKeys::Escape);Button(7.57f,EKeys::C);
 if(Tap(7.73f)){
  Check(HeroPage&&P->Hero==Crew::Echo&&!Paths.Active&&Paths.Window.Hero<0,TEXT("new operator inherits no window"));
  // Seed 757 schedules a Summit at 24 and an ordinary warden at 32.
  // One overpowered follow-up must land exactly on each first boundary.
  for(int SectorId:{24,32}){
   P->Hero=0;P->Wave=SectorId;P->Level=950;P->HeroPaths[0]=1;Sector();Spawn=999;
   if(!Bots.Num()){Check(false,TEXT("warden available"));continue;}
   auto& B=Bots[0];
   const bool Crown=SectorId==24;
   Check(HasBoss&&B.Boss()&&B.CrownFight.IsValid()==Crown,TEXT("wardens match the two real encounter types"));
   B.Pos=B.Prev=Nav.OnFloor(FVector(330,0,0));B.Max=B.HP=500;B.Enraged=false;
   PC->SetControlRotation((B.At(108)-GetActorLocation()).Rotation());
   Paths.Begin(*this);for(int J=0;J<4;++J)Paths.Signal(*this,SlipPaths::EGoal::Hit);
   Check(Paths.Release(*this),TEXT("armed power released on a live warden"));
   if(!Bots.Num()){Check(false,TEXT("warden survives forced lethal follow-up"));continue;}
   const auto& Guard=Bots[0];
   UE_LOG(LogTemp,Display,TEXT("Paths guard wave=%d type=%d hp=%.1f stage=%d rage=%d"),SectorId,Guard.Type,Guard.HP,Guard.CrownPhase,int(Guard.Enraged));
   if(Crown)Check(Guard.CrownPhase==1&&Guard.HP==340,TEXT("Summit keeps its first protected stage"));
   else Check(Guard.Enraged&&Guard.HP==250,TEXT("warden phase survives forced lethal follow-up"));
  }
 }
 if(Tap(8.00f)){
  UE_LOG(LogTemp,Display,TEXT("Paths complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
