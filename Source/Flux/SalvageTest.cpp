#include "Field.h"
#include "SalvageRules.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING || WITH_DEV_AUTOMATION_TESTS
struct FFluxSalvageChecks
{
 static UFluxSave* Fresh(int32 Level=1,int32 Wave=1,bool Complete=false)
 {
  auto* P=NewObject<UFluxSave>();
  P->CampaignSeed=757;P->Wave=Wave;P->Level=Level;
  if(Complete){
   for(int32 I=0;I<P->GunCount();++I)P->Owned.AddUnique(I);
   P->Rolls[154].Favorite=true;
  }
  P->BeginTempest(false);
  P->Requests.Begin(*P,false);
  return P;
 }
 static TArray<uint8> Bytes(UFluxSave* P)
 {
  TArray<uint8> Data;
  if(P)UGameplayStatics::SaveGameToMemory(P,Data);
  return Data;
 }
 static UFluxSave* Resume(UFluxSave* P)
 {
  const auto Data=Bytes(P);
  if(Data.IsEmpty())return nullptr;
  auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(Q){
   Q->Normalize();
   Q->BeginTempest(false);
   Q->Requests.Begin(*Q,false);
  }
  return Q;
 }
 static int32 Serial(const UFluxSave* P){return P->LootSerial;}
};
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSalvagePersistence,"Flux.Salvage.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSalvagePersistence::RunTest(const FString&)
{
 using FTestData=FFluxSalvageChecks;
 auto* P=FTestData::Fresh();
 const TArray<int32> Opening={2,3,4};
 TestTrue(TEXT("Two starting frames and explicit level two reserve"),P->Requests.Cards==Opening);
 TestFalse(TEXT("No arbitrary request by id"),P->Requests.Select(*P,182));
 TestTrue(TEXT("Can queue then change then clear"),P->Requests.Select(*P,0)&&P->Requests.Select(*P,1)&&P->Requests.Select(*P,-1));
 TestFalse(TEXT("Repeated clear is inert"),P->Requests.Select(*P,-1));
 TestTrue(TEXT("Can reserve Viper"),P->Requests.Select(*P,2));
 TestFalse(TEXT("Same offer is not another transaction"),P->Requests.Select(*P,2));
 TestTrue(TEXT("No draws from menu actions"),FTestData::Serial(P)==0&&P->Owned.Num()==2);
 const int32 Normal=P->RollLoot(false);
 TestTrue(TEXT("Ordinary drop cannot consume reservation"),Normal>=2&&P->Requests.Pending==4&&P->Requests.Paid==0);
 const int32 Elite=P->RollLoot(true);
 TestTrue(TEXT("Level gate defers while the last unlocked gun is guaranteed"),Elite!=4&&P->Requests.Pending==4&&P->Owned.Num()==4);
 P->Level=2;
 auto* Q=FTestData::Resume(P);
 if(!TestNotNull(TEXT("In-memory load"),Q))return false;
 TestTrue(TEXT("Unopened cards fixed through level, loot and death"),Q->Requests.Cards==Opening&&Q->Requests.Pending==4);
 TestTrue(TEXT("First opportunity goes to compulsory Breakline family"),Q->RollLoot(true)==128&&Q->Requests.Pending==4);
 auto* R=FTestData::Resume(Q);
 if(!TestNotNull(TEXT("Second checkpoint"),R))return false;
 TestTrue(TEXT("First eligible reward fulfills exactly once"),Q->RollLoot(true)==4&&R->RollLoot(true)==4&&R->Requests.Paid==1&&
   R->Requests.JustFilled&&R->Requests.Received==4&&R->Requests.Pending<0&&R->Owned.Num()==6&&FTestData::Serial(R)==4);
 TestTrue(TEXT("Reload does not reroll result"),FTestData::Bytes(Q)==FTestData::Bytes(R));
 auto* T=FTestData::Resume(R);
 if(!TestNotNull(TEXT("Completed checkpoint"),T))return false;
 TestTrue(TEXT("Reload preserves claim and blocks a second choice"),!T->Requests.JustFilled&&T->Requests.Received==4&&
   !T->Requests.Select(*T,0)&&!T->Requests.Select(*T,-1));
 T->Requests.Pending=2;T->Requests.Cards={-2,2,3};T->RelayfallWave=T->Wave+1;
 auto* Repaired=FTestData::Resume(T);
 if(!TestNotNull(TEXT("Repair checkpoint"),Repaired))return false;
 TestTrue(TEXT("Corruption cannot reopen a paid request"),Repaired->Requests.Cards.Num()==3&&Repaired->Requests.Pending<0&&
  Repaired->Requests.Paid==1&&Repaired->RelayfallWave==0);
 auto* Legacy=FTestData::Fresh(14,9);
 Legacy->Requests=FSalvageBook{};Legacy->RelayfallWave=9;
 auto* Old=FTestData::Resume(Legacy);
 TestTrue(TEXT("Absent board migrates without spinning loot"),Old&&Old->RelayfallWave==9&&Old->Requests.Sector==9&&
  Old->Requests.Pending<0&&Old->Requests.Cards.Num()==3&&FTestData::Serial(Old)==0);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSalvageRouting,"Flux.Salvage.Routing",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSalvageRouting::RunTest(const FString&)
{
 using FTestData=FFluxSalvageChecks;
 auto* P=FTestData::Fresh(300,10,true);
 if(!TestEqual(TEXT("Three endgame options"),P->Requests.Cards.Num(),3))return false;
 TestTrue(TEXT("Full collection favors current and pinned guns"),P->Requests.Cards[0]==0&&P->Requests.Cards[1]==154);
 P->Rolls[0].Primary=3;P->Rolls[0].FirstValue=12;P->Rolls[0].Quality=7;P->GunXP[0]=523;
 P->FocusGun=1;P->FocusProgress=2;
 TestTrue(TEXT("Can reserve an upgrade"),P->Requests.Select(*P,0));
 TestTrue(TEXT("Third focused duplicate has priority"),P->RollLoot(true)==1&&P->Requests.Pending==0&&P->FocusProgress==0);
 const int32 XP=P->GunXP[0],Alloy=P->Alloy,Serial=FTestData::Serial(P);
 TestTrue(TEXT("One order is exactly one roll and one permanent upgrade"),P->RollLoot(true)==0&&P->GunXP[0]==XP+80&&
   P->Alloy==Alloy+8&&P->FocusProgress==1&&P->Requests.Paid==10&&FTestData::Serial(P)==Serial+1&&
   P->Roll(0).Primary==3&&P->Roll(0).FirstValue>=12&&P->Rarity(0)>=7&&P->Owned.Num()==P->GunCount());
 // A partial collection often rolls a discovery. The requested upgrade is a
 // duplicate, so a due focus cannot strand the order behind random discoveries.
 auto* Partial=FTestData::Fresh(150,33,true);
 Partial->Owned.Remove(10);Partial->Owned.Remove(12);Partial->Owned.Remove(13);
 Partial->FocusGun=1;Partial->FocusProgress=2;
 Partial->Requests.Select(*Partial,0);
 TestTrue(TEXT("Third focused upgrade resolves ahead of pending duplicate even in a mixed pool"),
  Partial->RollLoot(true)==1&&Partial->Requests.Pending==0&&Partial->RollLoot(true)==0&&Partial->Requests.Paid==33);
 auto* Chapter=FTestData::Fresh(300,10,true);
 Chapter->Requests.Select(*Chapter,1);
 Chapter->Advance();
 TestTrue(TEXT("Normal advance cannot steal a request"),Chapter->Requests.Pending==154&&!Chapter->Requests.Select(*Chapter,0));
 TestTrue(TEXT("Chapter roll uses old allowance"),Chapter->RollLoot(true)==154&&Chapter->Requests.Paid==10);
 Chapter->CloseTempest(false);Chapter->BeginTempest(false);Chapter->Requests.Begin(*Chapter,false);
 TestTrue(TEXT("Next sector has exactly one new choice"),Chapter->Requests.Select(*Chapter,0)&&Chapter->Requests.Sector==11);
 auto* Future=FTestData::Fresh();
 Future->Requests.Select(*Future,2);Future->Advance();Future->Level=2;
 Future->BeginTempest(false);Future->Requests.Begin(*Future,false);
 TestTrue(TEXT("New sector preserves a carry-over and allows replacement"),Future->Requests.Pending==4&&Future->Requests.Select(*Future,-1));
 auto* Duplicate=FTestData::Fresh();
 Duplicate->Requests.Select(*Duplicate,0);Duplicate->Owned.Add(2);
 TestTrue(TEXT("New pickup before delivery protects last discovery"),Duplicate->RollLoot(true)==3&&Duplicate->Requests.Pending==2);
 TestTrue(TEXT("Then the order upgrades without duplicate ownership"),Duplicate->RollLoot(true)==2&&Duplicate->Owned.Num()==4&&Duplicate->Alloy==8);
 auto* Safe=FTestData::Fresh();
 Safe->Requests.Select(*Safe,1);Safe->Requests.Begin(*Safe,true);
 Safe->RollLoot(true);
 TestTrue(TEXT("Practice copies cannot accept or consume campaign orders"),Safe->Requests.Pending==3&&Safe->Requests.Paid==0&&!Safe->Requests.Select(*Safe,-1));
 // Identical original RNG stream and no extra draws with an untouched board.
 auto* A=FTestData::Fresh(300,41);
 auto* B=FTestData::Fresh(300,41);
 B->Requests.Enabled=false;
 for(int32 I=0;I<320;++I){
  const int32 Id=A->RollLoot(I%3!=0);
  if(!TestEqual(TEXT("Unsteered roll parity"),Id,B->RollLoot(I%3!=0)))return false;
 }
 TestTrue(TEXT("No changes to stash, traits, economy or serial"),FTestData::Bytes(A)==FTestData::Bytes(B));
 return true;
}
#endif

// -FluxTrial -FluxSalvage [-FluxShots]. Use synthetic profiles only. Controller
// edges pass through the live input handlers. Reload checks serialize in memory.
void AField::SalvageTest(float Previous)
{
#if !UE_BUILD_SHIPPING
 if(!Test||!TrialMode)return;
 using FTestData=FFluxSalvageChecks;
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto In=[&](float A,float B){return Clock>=A&&Clock<B;};
 auto Button=[&](float At,FKey Key){
  if(Tap(At)||Tap(At+.069f)){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));}
 };
 auto Axis=[&](FKey Key,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,V,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){UE_LOG(LogTemp,Display,TEXT("Salvage OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Salvage FAILED %s t=%.2f sector=%d row=%d pending=%d paid=%d menu=%d open=%d"),
    What,Clock,P->Wave,RequestMenu.Row,P->Requests.Pending,P->Requests.Paid,int32(Menu),int32(RequestMenu.Active));
  }
 };
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  }
 };
 if(Tap(.10f)){
  P=FTestData::Fresh();Seed=P->CampaignSeed;Sector();
  Check(!Ready&&P->Owned.Num()==2&&P->Requests.Cards.Num()==3,TEXT("new campaign has unclaimed board"));
 }
 Button(.28f,EKeys::Gamepad_FaceButton_Bottom);
 Axis(EKeys::Gamepad_RightX,In(.39f,.76f)||In(1.13f,1.32f)||In(2.12f,2.42f)?-1.f:In(5.92f,6.08f)?1.f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,In(2.09f,2.44f)?1.f:0.f);
 Button(.46f,EKeys::Gamepad_Special_Right);
 if(Tap(.69f)){Check(Menu&&!RequestMenu.Active,TEXT("held left look at armory entry is inert"));}
 if(Tap(.98f)){Shot(TEXT("SalvageGuide"));}
 Button(1.13f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(1.37f)){
  Check(RequestMenu.Active&&RequestMenu.Row==0&&P->Requests.Pending<0&&FTestData::Serial(P.Get())==0,TEXT("neutral flick opens only, no simultaneous equip or confirm"));
  Shot(TEXT("SalvageOffer"));
 }
 Button(1.53f,EKeys::Gamepad_DPad_Right);Button(1.53f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(1.67f)){Check(RequestMenu.Row==1&&P->Requests.Pending<0,TEXT("navigation wins over confirm"));}
 Button(1.77f,EKeys::Gamepad_DPad_Right);
 Button(1.94f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(2.08f)){
  Check(RequestMenu.Active&&P->Requests.Pending==4&&!P->Owned.Contains(4),TEXT("locked reserve stays unowned"));
  Shot(TEXT("SalvageReserve"));
 }
 Button(2.20f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(2.39f)){Check(Menu&&!RequestMenu.Active&&!Workshop.Active&&!P->Roll(0).Favorite,TEXT("held sticks or trigger on close cannot reopen, pin, or trigger Workshop"));}
 Button(2.58f,EKeys::N);Button(2.76f,EKeys::Left);
 Button(2.94f,EKeys::Enter);
 if(Tap(3.08f)){Check(RequestMenu.Active&&P->Requests.Pending==3,TEXT("keyboard replaces reserve"));}
 Button(3.17f,EKeys::R);
 if(Tap(3.29f)){Check(P->Requests.Pending<0,TEXT("clear without consumption"));}
 Button(3.38f,EKeys::Enter);Button(3.56f,EKeys::Tab);Button(3.77f,EKeys::Tab);
 if(Tap(4.01f)){
  Check(!Menu&&!RequestMenu.Active&&P->Requests.Pending==3&&Ammo==P->Magazine()&&P->Equipped==0,TEXT("resume without shots or equipment changes"));
  HP=0;
 }
 if(Tap(4.24f)){
  Check(Dead&&Wait>0&&P->Requests.Pending==3,TEXT("death preserves order"));
  auto* Reloaded=FTestData::Resume(P.Get());
  Check(Reloaded!=nullptr,TEXT("memory checkpoint restored"));
  if(Reloaded)P=Reloaded;
  Wait=.001f;
 }
 if(Tap(4.58f)){
  Check(!Dead&&P->Requests.Pending==3&&P->Requests.Cards.Num()==3&&P->Requests.Cards[1]==3,TEXT("same board on retry"));
  const int32 Index=Supplies.IndexOfByPredicate([](const FSupply& Item){return Item.Type==4;});
  Check(Index>=0,TEXT("real sector produced gear cache"));
  if(Index>=0){
   const int32 Mask=Supplies[Index].CacheBit;
   Trigger(Index);
   Check(P->Requests.Received==3&&P->Requests.Paid==1&&P->Requests.Pending<0&&P->Owned.Contains(3)&&
         P->Rarity(3)>=2&&FTestData::Serial(P.Get())==1&&(P->CacheMask&Mask)&&!Menu&&!RequestMenu.Active,TEXT("cache atomically delivers requested rare gun without modal"));
  }
 }
 Button(4.95f,EKeys::Gamepad_Special_Right);Button(5.19f,EKeys::N);
 if(Tap(5.46f)){
  Check(RequestMenu.Active&&!P->Requests.OpenFor(*P),TEXT("receipt is read-only"));
  Shot(TEXT("SalvageReceipt"));
 }
 Button(5.64f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(5.83f)){
  Check(Menu&&!RequestMenu.Active&&P->Owned.IsValidIndex(Cursor)&&P->Owned[Cursor]==3&&P->Equipped==0,TEXT("inspect focuses delivery without equipping"));
 }
 if(Tap(6.19f)){Check(P->Roll(3).Favorite&&!RequestMenu.Active,TEXT("right flick still pins"));}
 if(Tap(6.35f)){
  auto* Reloaded=FTestData::Resume(P.Get());
  if(Reloaded)P=Reloaded;
  Sector();
  Check(P->Requests.Paid==1&&!P->Requests.Select(*P,0)&&P->Owned.Contains(3)&&P->Roll(3).Favorite&&
   !Supplies.ContainsByPredicate([&](const FSupply& Item){return Item.Type==4&&(Item.CacheBit&P->CacheMask);}),TEXT("paid cache and request cannot repeat on reload"));
 }
 if(Tap(6.60f)){
  P=FTestData::Fresh(300,42,true);Seed=P->CampaignSeed;
  P->Rolls[154].Quality=5;P->GunXP[154]=625;
  P->Rolls[0].Quality=4;P->GunXP[0]=1200;
  Sector();Spawn=500;
 }
 Button(6.84f,EKeys::Gamepad_Special_Right);Button(7.04f,EKeys::N);
 Button(7.22f,EKeys::Gamepad_DPad_Right);Button(7.41f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(7.59f)){
  Check(P->Requests.Pending==154&&RequestMenu.Active,TEXT("complete collection offers pinned coil"));
  Shot(TEXT("SalvageVeteran"));
 }
 Button(7.76f,EKeys::Gamepad_FaceButton_Right);Button(7.95f,EKeys::Gamepad_Special_Right);
 if(Tap(8.19f)){
  Check(!Menu,TEXT("back exits via armory"));
  AddBot(BossType);Damage(Bots.Num()-1,1.e9f);
  Check(P->Requests.Paid==42&&P->Requests.Received==154&&P->GunXP[154]>=705&&P->EliteRewardWave==42&&!Menu,TEXT("boss elite pays reserved mastery once"));
 }
 if(Tap(8.51f)){
  Sector();
  const int32 Before=FTestData::Serial(P.Get());
  AddBot(BossType);Damage(Bots.Num()-1,1.e9f);
  Check(!P->Requests.OpenFor(*P)&&FTestData::Serial(P.Get())-Before<=1,TEXT("repeat boss allows ordinary kill roll only"));
 }
 if(Tap(8.82f)){
  P->Advance();Sector();
  Check(P->Requests.OpenFor(*P)&&P->Requests.Paid==42&&P->Requests.Pending<0,TEXT("fresh sector reopens board without old request"));
  UE_LOG(LogTemp,Display,TEXT("Salvage complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
