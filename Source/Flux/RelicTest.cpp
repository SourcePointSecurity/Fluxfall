#include "Field.h"
#include "Relics.h"
#include "ShotCredit.h"
#include "Campaign.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRelicProfileTest,"Flux.Carillon.Relics.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRelicProfileTest::RunTest(const FString& Parameters)
{
 for(int Count=0;Count<=18;++Count){
  for(int Worn=0;Worn<=FMath::Min(Count,6);++Worn){
   auto* Old=NewObject<UFluxSave>();
   Old->CampaignSeed=757;Old->Wave=114;Old->BossKills=Count;Old->Relic=Worn;
   Old->Normalize();
   TestTrue(TEXT("Legacy socket and wardens retained"),Old->Relic==Worn&&Old->BossKills==Count&&
    (!Worn||Old->RelicChosen)&&Old->RelicStock.Num()==FluxRelic::Slots);
   for(int K=1;K<=FluxRelic::Count;++K)TestTrue(TEXT("Original unlocks and stable catch-up, no free Carillon"),
    Old->RelicRank(K)==int(K<=Count&&K<14));
   const auto Stock=Old->RelicStock;
   Old->Normalize();
   TestTrue(TEXT("Migrates once"),Old->RelicStock==Stock);
  }
 }
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->Wave=39;P->EliteRewardWave=39;P->BossKills=3;P->Relic=2;
 P->Normalize();
 TestTrue(TEXT("Legacy current district cannot duplicate"),P->RelicWave==39&&!P->ClaimRelic(31,false,false).Accepted());
 P->Wave=40;P->RelicFocus=14;P->RelicMeter=3;
 TestTrue(TEXT("Blocked transactions do not consume a guarantee"),!P->ClaimRelic(0,false,false).Accepted()&&
  !P->ClaimRelic(30,true,true).Accepted()&&P->RelicMeter==3&&P->RelicFocus==14&&!P->FitRelic(14));
 const auto Win=P->ClaimRelic(30,true,false);
 TestTrue(TEXT("Warden awards two plus the directed copy"),Win.Accepted()&&Win.Directed&&Win.SourceCount==2&&
  Win.BonusId==14&&P->RelicRank(13)==2&&P->RelicRank(14)==1&&P->RelicMeter==0&&P->FitRelic(14));
 P->Presets[0]=FLoadoutRules::Capture(*P,0);
 P->RelicStock[14]=12;P->RelicMeter=2;P->FitRelic(2);
 P->Owned.AddUnique(216);P->GunXP[216]=700;P->Rolls[216].Favorite=true;P->Rolls[216].TemperHits=65;
 P->PlateStock[1]=4;
 TArray<uint8> Data;
 if(!TestTrue(TEXT("Serialize in memory"),UGameplayStatics::SaveGameToMemory(P,Data)))return false;
 auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!TestNotNull(TEXT("Restore in memory"),Copy))return false;
 Copy->Normalize();
 TestTrue(TEXT("Retry after restore preserves stock, target, choice and paid wave"),Copy->RelicStock==P->RelicStock&&
  Copy->RelicFocus==14&&Copy->RelicMeter==2&&Copy->RelicChosen&&Copy->Relic==2&&Copy->RelicWave==40&&
  !Copy->ClaimRelic(31,true,false).Accepted());
 FString Why;
 TestTrue(TEXT("Equipment-only loadout recalls current rank"),FLoadoutRules::Commit(*Copy,Copy->Presets[0],Why)&&
  Copy->Relic==14&&Copy->RelicRank(14)==5&&Copy->RelicStock==P->RelicStock&&Copy->RelicMeter==2&&
  Copy->PlateStock[1]==4&&Copy->GunXP[216]==700&&Copy->Rolls[216].Favorite&&Copy->Rolls[216].TemperHits==65);
 auto Locked=Copy->Presets[0];Locked.Relic=12;Locked.Spec=2;
 TestTrue(TEXT("Unavailable relic blocks whole build"),!FLoadoutRules::Commit(*Copy,Locked,Why)&&
  !Why.IsEmpty()&&Copy->Relic==14&&Copy->Spec==P->Spec);
 Copy->RelicStock={0,MAX_int32,-44};Copy->RelicMeter=7;Copy->RelicFocus=17;Copy->RelicWave=413;Copy->Relic=-4;
 Copy->Normalize();
 TestTrue(TEXT("Malformed profile clipped without erasing warden floor"),Copy->RelicRank(1)==6&&Copy->RelicRank(2)==1&&
  !Copy->Relic&&!Copy->RelicFocus&&!Copy->RelicMeter&&Copy->RelicStock.Num()==FluxRelic::Slots&&Copy->RelicWave<=Copy->Wave);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRelicClockTest,"Flux.Carillon.Relics.Effects",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRelicClockTest::RunTest(const FString& Parameters)
{
 // Portable cases begin
 using namespace FluxRelic;
 FClock C;
 const auto S=Rule(Chime,3);
 bool Used=false;
 TestTrue(TEXT("Timing anchored to first successful spell"),C.Cast(S,1,2)&&!C.Cast(S,1.5f,3)&&C.School==2);
 TestTrue(TEXT("No early or pre-cast hit"),!C.Strike(S,2.49f,2,C.Seal,false,Used)&&
  !C.Strike(S,2.50f,.95f,C.Seal,true,Used)&&!Used);
 TestTrue(TEXT("One hit can pay at lower edge"),C.Strike(S,2.5f,2.4f,C.Seal,false,Used)&&Used&&!C.Primed&&C.Ready==8.5f);
 const int OldSeal=C.Seal;
 C.Switch();Used=false;
 TestTrue(TEXT("Swap consumes window and preserves recovery"),!C.Cast(S,8,2)&&C.Cast(S,8.5f,1)&&
  !C.Strike(S,10,10,OldSeal,true,Used)&&C.Strike(S,11.5f,11,C.Seal,true,Used));
 C={};
 TestTrue(TEXT("Deep reload requires at least half, rounded up"),!C.Reload(Rule(Hammer,6),0,2,5,11)&&C.Reload(Rule(Hammer,6),1,2,6,11));
 TestTrue(TEXT("Bonus applies only to reloaded gun, no stacking"),C.Scale(Hammer,2,2)>1.38f&&C.Scale(Hammer,1,2)==1&&
  !C.Reload(Rule(Hammer,6),2,2,11,11)&&C.Scale(Hammer,2,3.5f)==1);
 C.Switch();
 TestTrue(TEXT("Shared proc cooldown"),!C.Orbit(Rule(Wheel,1),3)&&C.Orbit(Rule(Wheel,1),6));
 TestTrue(TEXT("Three even pulses only"),!C.Pulse(6.49f)&&C.Pulse(6.5f)&&!C.Pulse(6.51f)&&C.Pulse(7.5f)&&C.Pulse(8.5f)&&!C.Pulse(9));
 C={};
 TestTrue(TEXT("Alternating spell window"),!C.Cast(Rule(Corona,1),1,0)&&!C.Cast(Rule(Corona,1),2,0)&&
  !C.Cast(Rule(Corona,1),8.1f,1)&&C.Cast(Rule(Corona,1),8.5f,3)&&C.Scale(Corona,4,11)>1.14f&&C.Scale(Corona,4,12.5f)==1);
 for(int Id:{int(Glass),int(Furnace)}){
  C={};const auto Law=Rule(Id,1);
  for(int Shot=0;Shot<Law.Extra;++Shot){
   Used=false;
   if(Id==Glass)TestTrue(TEXT("Body shot cannot consume a glass critical"),!C.Strike(Law,float(Shot),float(Shot),C.Seal,false,Used)&&!Used);
   const bool Paid=C.Strike(Law,float(Shot),float(Shot),C.Seal,true,Used);
   TestTrue(TEXT("Exactly one credit for pellet or piercing round"),Used&&Paid==(Shot==Law.Extra-1)&&
    !C.Strike(Law,float(Shot),float(Shot),C.Seal,true,Used));
  }
 }
 for(int Id=1;Id<=Count;++Id){
  TestTrue(TEXT("Boss, navigation and rank round trip"),Core(Source(Id))==Id&&Page(Page(Id),-1)==Id&&Page(Page(Page(Id)))==Id&&Advance(Advance(Id,-1),1)==Id);
  for(int R=1;R<=6;++R)TestTrue(TEXT("Exact rank boundary"),Rank(Goal[R])==R&&Rank(Goal[R]-1)==R-1&&Rule(Id,R).Grade==R);
 }
 // Portable cases end
 return true;
}
#endif

// -FluxTrial -FluxRelics [-FluxShots]. All data is transient and synthetic.
void AField::RelicTest(float Previous)
{
#if !UE_BUILD_SHIPPING
 if(!Test||!TrialMode)return;
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto Button=[&](float At,FKey Key){
  if(Tap(At)||Tap(At+.072f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){UE_LOG(LogTemp,Display,TEXT("Relics OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Relics FAILED %s t=%.2f row=%d item=%d wave=%d focus=%d meter=%d menu=%d"),
    What,Clock,Vault.Row,P->Relic,P->Wave,P->RelicFocus,P->RelicMeter,int32(Menu));
  }
 };
 auto Capture=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  }
 };
 auto Quiet=[&](){
  Spawn=999;for(auto& B:Bots){B.Stun=99;B.Attack=99;}
 };
 if(Tap(.09f)){
  Ready=true;P=NewObject<UFluxSave>();P->CampaignSeed=Seed=757;P->Wave=FluxRun::NextBoss(Seed,1);
  P->RelicMeter=3;Sector();Quiet();
 }
 Button(.27f,EKeys::Gamepad_Special_Right);
 Button(.46f,EKeys::Gamepad_FaceButton_Left);
 Button(.65f,EKeys::Gamepad_DPad_Up);Button(.65f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(.8f)){
  Check(Menu&&Vault.Active&&Vault.Row==15&&!P->Relic&&!P->RelicFocus&&Vault.Notice.IsEmpty(),TEXT("wrap and suppress same-frame equip"));
 }
 Button(.82f,EKeys::Gamepad_DPad_Up);Button(.96f,EKeys::Gamepad_FaceButton_Top);
 if(Tap(1.08f)){
  Check(P->RelicFocus==14&&P->RelicMeter==3&&P->Spec==0,TEXT("reserve a locked boss drop without changing spec"));
  Capture(TEXT("RelicTarget"));
 }
 Button(1.20f,EKeys::Gamepad_Special_Left);
 Button(1.38f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(1.56f)){
  Check(!Menu&&Ready&&HasBoss&&Bots.Num()==1&&Bots[0].Boss(),TEXT("Back never leaves campaign from rack"));
  if(Bots.Num())Damage(0,1.e9f);
  Check(P->BossKills==1&&P->Relic==1&&P->RelicRank(14)>0&&!P->RelicMeter&&P->RelicWave==P->Wave&&!Vault.Receipt.IsEmpty(),
   TEXT("first legacy core, native drop and target in one transaction"));
  Capture(TEXT("RelicClaim"));
 }
 if(Tap(1.84f)){
  const auto Before=P->RelicStock;
  Sector();Quiet();
  if(Bots.Num())Damage(0,1.e9f);
  Check(P->RelicStock==Before&&P->BossKills==1&&!P->RelicMeter,TEXT("sector retry has no relic or meter"));
 }
 Button(2.03f,EKeys::Tab);Button(2.21f,EKeys::R);Button(2.35f,EKeys::Up);Button(2.48f,EKeys::Up);Button(2.61f,EKeys::SpaceBar);
 if(Tap(2.72f))Check(P->Relic==14&&P->RelicChosen&&Vault.Active,TEXT("keyboard equips a nonsequential relic"));
 Button(2.84f,EKeys::Escape);Button(3.02f,EKeys::Escape);
 if(Tap(3.17f)){
  Check(!Menu&&!Vault.Active&&!Settings,TEXT("two exits resume play"));
  AddBot(0);Quiet();
  if(Bots.Num()){Bots[0].HP=Bots[0].Max=100000;Bots[0].Pos=FVector(550,0,0);}
  PC->SetControlRotation(FRotator(1,0,0));Magic.Mana=Magic.MaxMana;
  Vault.ReceiptUntil=0;ToastTime=BossReportTime=0;
 }
 Button(3.32f,EKeys::Two);
 if(Tap(3.50f))Check(Vault.Primed&&Vault.School==1&&Magic.Cooldown[1]>0,TEXT("successful fireball primes final chime"));
 if(Tap(5.04f)){
  Check(Vault.Primed&&Age>=Vault.Last+FluxRelic::Beat&&Age<Vault.Until,TEXT("timed window uses live unpaused age"));
  Capture(TEXT("RelicChime"));
 }
 if(Tap(5.26f)&&Bots.Num()){
  const float PreviousTime=Magic.Cooldown[1];Magic.Mana=30;
  FFluxShotCredit Credit;auto& B=Bots[0];
  const auto Shot=FFluxShotCredit::Capture(*this);
  Credit.Multiplier(*this,B,P->Equipped,false,0,500,Ammo,Shot.S,&Shot);
  const float AfterCooldown=Magic.Cooldown[1],Mana=Magic.Mana;
  Credit.Multiplier(*this,B,P->Equipped,true,0,500,Ammo,Shot.S,&Shot);
  Check(!Vault.Primed&&Credit.RelicUsed&&PreviousTime>AfterCooldown&&Mana>30&&Magic.Mana==Mana&&Magic.Cooldown[1]==AfterCooldown,
   TEXT("one refund per shot and per cast"));
  Vault.Switch();Vault.Contact(*this,B,Shot,true,Credit.RelicUsed);
  Check(Magic.Mana==Mana&&Vault.Ready>Age,TEXT("swap clears reprise and retains cooldown"));
 }
 if(Tap(5.48f)){
  Check(Bots.Num()>0&&Vault.Ready>Age,TEXT("shot exercised on live enemy"));
  const int Prior=P->RelicCopies(14);
  EnterGauntlet();Quiet();
  Check(Practice&&Story&&Story->RelicCopies(14)==Prior&&P->RelicRank(14)==3&&Menu&&Tree,TEXT("loan does not modify campaign"));
 }
 Button(5.66f,EKeys::Gamepad_FaceButton_Right);Button(5.84f,EKeys::Gamepad_FaceButton_Left);
 Button(6.02f,EKeys::Gamepad_RightShoulder);
 if(Tap(6.15f))Check(!Tree&&Vault.Active&&Vault.Row==6,TEXT("bumper pages without opening skill tree"));
 Button(6.25f,EKeys::Gamepad_DPad_Up);Button(6.42f,EKeys::Gamepad_DPad_Up);
 Button(6.59f,EKeys::Gamepad_DPad_Up);Button(6.76f,EKeys::Gamepad_DPad_Up);
 Button(6.93f,EKeys::Gamepad_DPad_Up);Button(7.10f,EKeys::Gamepad_DPad_Up);
 Button(7.27f,EKeys::Gamepad_DPad_Up);
 Button(7.62f,EKeys::Gamepad_FaceButton_Top);Button(7.62f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(7.76f)){
  Check(Vault.Confirm&&Vault.Row==14&&Vault.TrialType<0&&P->Relic==1,TEXT("Gauntlet requires a separate confirm"));
  Capture(TEXT("RelicChallenge"));
 }
 Button(7.87f,EKeys::Gamepad_FaceButton_Right);
 Button(8.05f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(8.20f)){
  Check(Vault.Active&&!Vault.Confirm&&P->Relic==14,TEXT("cancel and try a loan relic"));
  Capture(TEXT("RelicLoan"));
 }
 Button(8.33f,EKeys::C);Button(8.51f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(8.69f)){
  Quiet();Check(Practice&&HasBoss&&!Menu&&!Vault.Active&&BossType==31&&Bots.Num()&&Bots[0].Type==31,TEXT("selected timekeeper launches"));
  Sector();Quiet();
  Check(BossType==31&&Bots.Num()&&Bots[0].Type==31,TEXT("same-wave Gauntlet retry preserves selection"));
  const auto Before=Story?Story->RelicStock:TArray<int32>();
  const auto Loan=P->RelicStock;
  if(Bots.Num())Damage(0,1.e9f);
  Check(Story&&Story->RelicStock==Before&&P->RelicStock==Loan&&!P->RelicWave,TEXT("practice drop cannot transfer"));
  P->Wave=FluxRun::NextBoss(Seed,P->Wave+1);Sector();Quiet();
  Check(Vault.TrialType==-1,TEXT("next wave returns to normal schedule"));
  ReturnHome();
  Check(!Practice&&!Story&&P->Relic==14&&P->BossKills==1&&P->RelicStock==Before,TEXT("campaign restored exactly"));
 }
 if(Tap(8.94f)){
  UE_LOG(LogTemp,Display,TEXT("Relics complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
