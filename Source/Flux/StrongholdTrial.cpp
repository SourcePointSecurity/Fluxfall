#include "Stronghold.h"
#include "Field.h"
#include "Campaign.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKeepProgression,"Flux.Outrider.Stronghold",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKeepProgression::RunTest(const FString&)
{
 // Each shuffled group is complete. A group boundary must not repeat
 // either of the last two draws, including across a Warden intermission.
 for(unsigned Seed=5;Seed<133;++Seed){
  int Effects=0,Jobs=0,Prior=-1,Older=-1,LastJob=-1,OlderJob=-1,N=0;
  for(int W=17;W<17+280;++W){
   const int Job=Driftbound::Bounty(Seed,W);
   if(Job<0||Job>4||Job==LastJob||Job==OlderJob||(Jobs&(1<<Job)))
    return TestTrue(TEXT("Bounty deck duplicated a draw"),false);
   Jobs|=1<<Job;OlderJob=LastJob;LastJob=Job;
   if((W-16)%5==0){if(Jobs!=31)return false;Jobs=0;}
   const int Effect=Driftbound::Anomaly(Seed,W);
   if(W%4==0){if(Effect)return TestTrue(TEXT("Unexpected Warden anomaly"),false);continue;}
   if(Effect<1||Effect>7||Effect==Prior||Effect==Older||(Effects&(1<<Effect)))
    return TestTrue(TEXT("Forecast repeated a district effect"),false);
   Effects|=1<<Effect;Older=Prior;Prior=Effect;
   if(++N%7==0){if(Effects!=254)return false;Effects=0;}
  }
 }
 for(int Seed=5;Seed<69;Seed++)for(int Chapter=0;Chapter<8;Chapter++){
  int Mask=0;
  for(int Keep=0;Keep<3;Keep++){
   const int Wave=Chapter*12+Keep*4+1;
   Driftbound::FPlan First;First.Deal(Seed,Wave);
   if(Chapter&&!Keep){
    Driftbound::FPlan Previous,Legacy;
    Previous.Deal(Seed,Wave-1);
    Legacy.Deal(Seed,Wave,false);
    for(int Route:{Driftbound::Collection,Driftbound::Temper}){
     if(First.Foe(Route)==Previous.Warden(Route))return TestTrue(TEXT("New chapter repeats previous Warden"),false);
    }
    for(int I=3;I<Driftbound::Cards;++I)
     if(First.Order[I]!=Legacy.Order[I])return TestTrue(TEXT("Non-opening boss changed"),false);
    for(int I=0;I<4;++I)
     if(First.Goals[I]!=Legacy.Goals[I])return TestTrue(TEXT("Legacy goal changed"),false);
   }
   for(int I=0;I<5;I++)Mask|=1<<First.Order[First.Start+I];
   for(int R=0;R<4;R++){
    Driftbound::FPlan Again;Again.Deal(Seed,Wave+R);
    if(Again.Warden(1)!=First.Warden(1)||Again.Warden(2)!=First.Warden(2)||
       Again.Rule(1)==Again.Rule(2)||(R<3&&Again.Foe(1)!=Again.Foe(2)))
     return TestTrue(TEXT("Routes survive a room transition"),false);
   }
  }
  if(Mask!=32767)return TestTrue(TEXT("Distinct chapter encounters"),false);
 }
 auto* PreviousRun=NewObject<UFluxSave>();
 PreviousRun->JourneyId=1;PreviousRun->Wave=13;PreviousRun->TrekHall=4;
 PreviousRun->TrekGun=0;PreviousRun->TrekLane=Driftbound::Temper;PreviousRun->TrekPaid=3;
 PreviousRun->TrekRepair();
 if(!TestTrue(TEXT("A signed 1.0 keep retains its district guardians"),
   Driftbound::Signed(*PreviousRun)&&!Driftbound::FreshDeck(*PreviousRun)&&!Driftbound::FreshAssignments(*PreviousRun)))return false;
 PreviousRun->TrekFreshOpening=true;
 if(!TestFalse(TEXT("A signed boss deck predating forecasts keeps its original conditions"),
   Driftbound::FreshAssignments(*PreviousRun)))return false;
 PreviousRun->Wave=17;PreviousRun->TrekRepair();
 if(!TestTrue(TEXT("Next unsigned fork upgrades the deal"),
   !Driftbound::Signed(*PreviousRun)&&Driftbound::FreshDeck(*PreviousRun)&&Driftbound::FreshAssignments(*PreviousRun)))return false;
 auto* P=NewObject<UFluxSave>();P->CampaignSeed=757;
 int Gain=42,Metal=42;bool Fresh=true;
 TestTrue(TEXT("Old profiles have no contract"),!Driftbound::Signed(*P)&&P->TrekGun==-1);
 P->JourneyId=1;P->Level=40;
 const int Find=Driftbound::Scout(*P);
 if(!TestTrue(TEXT("A missing eligible weapon is announced"),Find>=0&&Find<P->GunCount()&&!P->Owned.Contains(Find)&&P->Gun(Find).Unlock<=P->Level))return false;
 TestTrue(TEXT("Registered once"),Driftbound::Book(*P,1,Find)&&!Driftbound::Book(*P,2,0));
 TestTrue(TEXT("No early settlement"),P->TrekPay(Gain,Metal,Fresh)==INDEX_NONE&&!Gain&&!Metal&&!Fresh);
 for(int W=1;W<4;W++){
  P->Wave=W;
  TestTrue(TEXT("A single seal per approach"),Driftbound::Record(*P,true)&&!Driftbound::Record(*P,true));
 }
 P->Wave=4;P->Owned.Add(Find);
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("Serialize contract in memory"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
 auto* Loaded=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestTrue(TEXT("Roundtrip"),Loaded&&Loaded->JourneyId==1&&Loaded->TrekGun==Find&&Loaded->TrekSeals==7&&Loaded->TrekHall==1&&Loaded->TrekFreshOpening&&Loaded->TrekForecast))return false;
 const int Next=Loaded->TrekPay(Gain,Metal,Fresh);
 if(!TestTrue(TEXT("An en route find advances discovery"),Next>=0&&Next!=Find&&Fresh&&Loaded->Owned.Contains(Next)))return false;
 TestTrue(TEXT("Announced quality also honored on the early find"),Loaded->Rarity(Find)>=4&&!Loaded->GunXP[Find]);
 TestTrue(TEXT("Three-seal payout"),Gain==340&&Metal==70&&Loaded->Rarity(Next)>=4);
 TestTrue(TEXT("No second settlement"),Loaded->TrekPay(Gain,Metal,Fresh)==INDEX_NONE);
 Bytes.Reset();
 if(!UGameplayStatics::SaveGameToMemory(Loaded,Bytes))return false;
 auto* Paid=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestTrue(TEXT("Already claimed after restart"),Paid&&Paid->TrekPay(Gain,Metal,Fresh)==INDEX_NONE&&Paid->Owned.Contains(Next)))return false;
 Paid->Wave=5;Paid->TrekRepair();
 TestTrue(TEXT("New fork keeps prior reward"),!Driftbound::Signed(*Paid)&&!Paid->TrekFreshOpening&&!Paid->TrekForecast&&Paid->TrekPaid==1&&Paid->Owned.Contains(Next));
 Paid->TrekLane=42;Paid->TrekSeals=7;Paid->TrekGun=MAX_int32;Paid->TrekHall=2;
 Paid->TrekRepair();
 TestTrue(TEXT("Bad checkpoint cannot spend or freeze the fork"),Paid->TrekGun==-1&&!Paid->TrekSeals&&!Paid->TrekLane);
 TestFalse(TEXT("Reject missing mastery target"),Driftbound::Book(*Paid,2,Paid->GunCount()-1));
 TestTrue(TEXT("An owned gun can be trained"),Driftbound::Book(*Paid,2,0));
 Paid->Wave=8;Paid->GunXP[0]=MAX_int32-3;Paid->Alloy=MAX_int32-9;
 auto& Rig=Paid->Rolls[0];Rig.Primary=4;Rig.Secondary=7;Rig.FirstValue=15;Rig.SecondValue=10;Rig.Favorite=true;Rig.TemperHits=8;
 Paid->JourneyId=2;
 TestTrue(TEXT("Other modes have no payout"),Paid->TrekPay(Gain,Metal,Fresh)==INDEX_NONE&&Paid->TrekPaid==1);
 Paid->JourneyId=1;
 TestTrue(TEXT("Saturation never wraps"),Paid->TrekPay(Gain,Metal,Fresh)==0&&Gain==3&&Metal==9&&!Fresh);
 return TestTrue(TEXT("Identity and marks preserved"),Rig.Primary==4&&Rig.Secondary==7&&Rig.FirstValue>=15&&Rig.SecondValue>=10&&Rig.Favorite&&Rig.TemperHits==8);
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxStronghold -NoGamepad -RenderOffscreen [-FluxShots]
// All test state belongs to the current disposable trial profile. No slots.
void FluxStrongholdTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Views=0,Target=-1,Warden=-1,After=0;
  bool Done=false;
 };
 static FRun R;
 if(Previous<=0||R.Owner.Get()!=&F){R=FRun{};R.Owner=&F;R.Profile=F.P.Get();}
 if(R.Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  R.Done=true;
  if(!OK||F.TrialFail){F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Stronghold complete FAIL time=%.2f checks=%d views=%d"),T,R.Checks,R.Views);}
  else{UE_LOG(LogTemp,Display,TEXT("Stronghold complete PASS checks=%d views=%d"),R.Checks,R.Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||!F.P||F.Practice||F.Proof.Active||F.Story||F.TrialFail||R.Profile.Get()!=F.P.Get()||
    !PC||T>18||!FParse::Param(FCommandLine::Get(),TEXT("FluxStronghold"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto& P=*F.P;
 auto& K=F.Trek;
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Action){
  if(At(Time)||At(Time+.085f)){
   PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Action,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
 };
 auto Check=[&](bool OK,const TCHAR* Name){
  ++R.Checks;
  if(OK){UE_LOG(LogTemp,Display,TEXT("Stronghold OK %s"),Name);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Stronghold FAIL %s time=%.2f wave=%d lane=%d seal=%d paid=%d"),Name,T,P.Wave,P.TrekLane,P.TrekSeals,P.TrekPaid);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("one capture at a time"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++R.Views;
 };
 auto Resolve=[&](){
  F.Left=0;
  for(int N=0;N<50&&F.Bots.Num();++N)F.Damage(0,100000.f,true);
 };
 if(At(.09f)){
  // A deterministic precision offer makes the half-health safety and damage
  // assertions independent of the active language, spell slots or loan deck.
  for(int Seed=757;Seed<5000;Seed++){
   Driftbound::FPlan Roll;Roll.Deal(Seed,1);
   if(Roll.Rule(2)==Driftbound::Precision&&FluxRun::BossOrder[Roll.Warden(2)]==6){
    P.CampaignSeed=Seed;F.Seed=Seed;break;
   }
  }
  P.JourneyId=1;P.Wave=1;P.CacheWave=0;P.Owned={0,1};P.Equipped=0;
  F.Ready=true;F.Sector();
 }
 F.Evade=20;F.Spawn=90;
 if(At(.39f)){
  Check(K.Choosing(F)&&P.Wave==1&&F.Age==0&&K.Find>=2&&!P.TrekHall,TEXT("fork before the first spawn update"));
  Snap(TEXT("TrekDiscovery"));
 }
 Key(.63f,EKeys::Gamepad_DPad_Right);Key(.63f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(.86f))Check(K.Choosing(F)&&K.Lane==2&&!P.TrekLane,TEXT("D-pad plus A cannot lock"));
 Key(1.f,EKeys::Gamepad_RightShoulder);
 if(At(1.26f)){
  Check(K.Choosing(F)&&K.Target(P,2)==1,TEXT("owned weapon cycling"));
  Snap(TEXT("TrekMastery"));
 }
 Key(1.48f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(1.76f)){
  Check(P.TrekLane==2&&P.TrekGun==1&&K.Objective(P)==Driftbound::Precision&&F.NextBoss==4,TEXT("mastery contract checkpoint"));
  R.Warden=K.Boss(2);
  F.Sector();
 }
 if(At(2.f)||At(2.32f)){
  if(!F.Bots.Num()){Stop(false);return;}
  F.Damage(0,1.f,true);
 }
 if(At(2.55f))Check(!K.Pending&&K.Progress.Score==2&&!P.TrekSeals&&F.BossPending,TEXT("seal awaits an actual clear"));
 Key(2.74f,EKeys::Gamepad_DPad_Right);
 if(At(3.06f)){
  Check(F.Chart&&F.Menu&&K.Progress.Score==2,TEXT("chart with expedition progress"));
  Snap(TEXT("TrekChart"));
 }
 Key(3.23f,EKeys::Gamepad_FaceButton_Right);
 if(At(3.48f)){Check(!F.Menu,TEXT("chart closed"));F.HP=0;}
 if(At(3.72f)){
  Check(F.Dead&&P.Wave==1&&!P.TrekSeals&&P.TrekGun==1,TEXT("death preserves choice without earning the seal"));
  F.Wait=.05f;
 }
 if(At(4.02f))Check(!F.Dead&&!K.Pending&&!K.Progress.Score&&P.TrekLane==2,TEXT("same route on retry"));
 if(At(4.12f)||At(4.37f)){
  if(!F.Bots.Num()){Stop(false);return;}
  F.Damage(0,1.f,true);
 }
 if(At(4.60f))Resolve();
 if(At(4.94f)){
  Check(!F.BossPending&&F.Bots.ContainsByPredicate([](const FHostile& Enemy){return Enemy.Boss();}),TEXT("district champion deployed"));
  Resolve();
 }
 if(At(5.26f)){
  Check(F.Clear&&P.Wave==2&&P.TrekSeals==1&&!P.TrekPaid,TEXT("single clear banked the seal"));
  P.Wave=4;P.CacheWave=0;P.TrekSeals=7;
  F.Sector();
 }
 if(At(5.68f)){
  if(!F.Bots.Num()||!F.HasBoss||!F.Bots[0].Boss()){Stop(false);return;}
  Check(F.BossType==R.Warden&&K.Boss(2)==R.Warden,TEXT("warden locked at the fork"));
  const float Start=F.Bots[0].HP;
  F.Damage(0,10.f,false);
  Check(FMath::Abs(Start-F.Bots[0].HP-8.5f)<.01f,TEXT("guard resistance"));
  F.Damage(0,10.f,true);
  Check(FMath::Abs(Start-F.Bots[0].HP-19.5f)<.01f&&K.Progress.OpenUntil-F.Age>6.95f,TEXT("critical hit opens seven seconds"));
 }
 if(At(6.99f)){Snap(TEXT("TrekBreach"));}
 if(At(7.28f))Resolve();
 if(At(7.59f)){
  Check(F.Clear&&P.Wave==5&&P.TrekPaid==1&&P.GunXP.IsValidIndex(1)&&P.GunXP[1]>=500,TEXT("focused 500 XP persisted"));
  int X,M;bool Fresh;
  Check(P.TrekPay(X,M,Fresh)==INDEX_NONE,TEXT("no repeat payment"));
  Snap(TEXT("TrekPaid"));
 }
 if(At(7.96f))F.Wait=.05f;
 if(At(8.28f))Check(K.Choosing(F)&&K.Lane==1&&P.TrekPaid==1&&!P.TrekHall,TEXT("new contract after first keep"));
 Key(8.48f,EKeys::Enter);
 if(At(8.78f)){
  Check(!K.Pending&&P.TrekLane==1&&P.TrekHall==2,TEXT("keyboard accepts the next discovery"));
  // Accelerate the last keep and inspect a full chapter rollover.
  P.Wave=12;P.Level=80;P.CacheWave=0;P.TrekRepair();
  R.Target=Driftbound::Scout(P);
  if(R.Target<0||!Driftbound::Book(P,1,R.Target)){Stop(false);return;}
  F.Sector();
 }
 if(At(9.28f)){
  Check(F.HasBoss&&K.Health()>1.15f&&!P.Owned.Contains(R.Target),TEXT("harder third warden and missing target"));
  Resolve();
 }
 if(At(9.64f)){
  Check(P.Wave==13&&P.TrekPaid==3&&P.Owned.Contains(R.Target),TEXT("discovered gun remains after chapter"));
  F.Wait=.05f;
 }
 if(At(10.25f)){
  Check(K.Choosing(F)&&Driftbound::Trip(P.Wave)==2&&F.NextBoss==16&&P.TrekPaid==3,TEXT("endless chapter with a fresh offer"));
  Snap(TEXT("TrekRestart"));
 }
 // A two-item list masks the direction of a reverse repeat. Give the
 // contract enough owned entries to test wrapping and several held steps.
 if(At(10.58f))for(int Item=0;Item<31;++Item)P.Owned.AddUnique(Item);
 for(int J=0;J<4;++J)
 {
  const float Base=10.65f+J*1.11f;
  const int N=P.Owned.Num();
  const bool Backward=!(J&1);
  const FKey Shoulder=J==0?EKeys::Gamepad_LeftShoulder:J==1?EKeys::Gamepad_RightShoulder:J==2?EKeys::Q:EKeys::E;
  if(At(Base))K.Chosen=Backward?0:N-1;
  if(At(Base+.09f)||At(Base+.82f))
   PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Shoulder,
    At(Base+.09f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  if(At(Base+.24f))Check(K.Chosen==(Backward?N-1:0),TEXT("one shoulder edge wraps"));
  if(At(Base+.77f)){
   const int Moved=Backward?N-K.Chosen:K.Chosen+1;
   Check(Moved>=3&&Moved<9&&K.Repeat==(Backward?-1:1),TEXT("hold repeats in the same direction"));
  }
  if(At(Base+.93f))R.After=K.Chosen;
  if(At(Base+1.04f))Check(!K.Repeat&&K.Chosen==R.After&&K.Choosing(F)&&!P.TrekLane,TEXT("release cancels the repeat"));
 }
 Key(15.32f,EKeys::Gamepad_LeftShoulder);
 Key(15.32f,EKeys::Gamepad_RightShoulder);
 if(At(15.56f))Check(K.Chosen==R.After&&!K.Repeat&&K.Choosing(F),TEXT("opposing shoulders cancel"));
 if(At(15.71f)){
  // Advance past the last four-effect chapter and inspect a real offer.
  P.Wave=17;P.TrekPaid=4;P.CacheWave=0;P.TrekRepair();F.Sector();
 }
 auto Matches=[&](){return F.Anomaly==Driftbound::Anomaly(uint32(P.CampaignSeed),17)&&
  F.Contract==Driftbound::Bounty(uint32(P.CampaignSeed),17)&&F.Anomaly>0;};
 if(At(15.98f)){
  Check(K.Choosing(F)&&Matches()&&!P.TrekForecast,TEXT("forecast appears before signing"));
  Snap(TEXT("TrekForecast"));
 }
 Key(16.12f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(16.36f)){
  Check(!K.Pending&&P.TrekForecast&&Matches(),TEXT("signed conditions match preview"));
  F.Sector();
 }
 if(At(16.54f))Check(!K.Pending&&Matches(),TEXT("redeploy keeps the same draw"));
 Key(16.65f,EKeys::Gamepad_DPad_Right);
 if(At(16.87f)){
  Check(F.Chart&&F.Menu&&Matches(),TEXT("map reports the live district effect"));
  Snap(TEXT("TrekConditions"));
 }
 Key(17.01f,EKeys::Gamepad_FaceButton_Right);
 if(At(17.24f)){
  Check(!F.Chart&&!F.Menu&&Matches(),TEXT("closing the chart preserves the deal"));
  P.TrekForecast=false;F.Sector();
 }
 if(At(17.5f)){
  Check(!K.Pending&&F.Anomaly==FRandomStream(F.Seed^17^54321).RandRange(1,7)&&
   F.Contract==FRandomStream(F.Seed^17^14853).RandRange(0,4),TEXT("legacy signed conditions survive redeploy"));
  Stop(!Gallery||R.Views==8);
 }
}
#endif
