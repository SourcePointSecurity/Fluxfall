#include "Field.h"
#include "SalvageRules.h"
#include "VocationMastery.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING || WITH_DEV_AUTOMATION_TESTS
struct FFluxSalvageChecks
{
 static UFluxSave* Fresh(int32 Level=1,int32 Wave=1,bool Complete=false,int32 Campaign=757)
 {
  auto* P=NewObject<UFluxSave>();
  P->CampaignSeed=Campaign;P->Wave=Wave;P->Level=Level;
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
 static UFluxSave* Collection()
 {
  auto* P=Fresh(1200,17,true,763);
  // The last 16 families are absent. The three offers were already
  // dealt, so finding a gun must leave that original board intact.
  for(int32 Id=Arsenal::FirstIn(Arsenal::Models-16);Id<P->GunCount();++Id)P->Owned.Remove(Id);
  return P;
 }
 static bool Trail(UFluxSave& P,int32 Grade)
 {
  int32 Id=INDEX_NONE,Amount=0;
  return P.PayTrail(P.Wave,Grade,P.Equipped,false,Id,Amount);
 }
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
 auto* Collector=FTestData::Collection();
 const int32 Want=Collector->GunCount()-1;
 const auto Offers=Collector->Requests.Cards;
 const int32 Have=Collector->Owned.Num();
 if(!TestTrue(TEXT("Hunt fixture has an eligible gun outside the dealt cards"),
    !Offers.Contains(Want)&&!Collector->Owned.Contains(Want)&&Collector->CanFind(Want)))return false;
 TestTrue(TEXT("Silver requires both earned stamps and leaves the three offers alone"),
   !Collector->Requests.Silver(*Collector,Want)&&FTestData::Trail(*Collector,1)&&
   !Collector->Requests.Silver(*Collector,Want)&&FTestData::Trail(*Collector,2)&&
   !Collector->Requests.Silver(*Collector,-1)&&!Collector->Requests.Silver(*Collector,Collector->GunCount())&&
   Collector->Requests.Silver(*Collector,Want)&&!Collector->Requests.Silver(*Collector,Want)&&
   Collector->Requests.Cards==Offers&&Collector->Owned.Num()==Have&&FTestData::Serial(Collector)==0);
 auto* Waiting=FTestData::Resume(Collector);
 if(!TestNotNull(TEXT("Silver checkpoint loaded"),Waiting))return false;
 TestTrue(TEXT("Pending off-card discovery survives a retry and a real memory archive"),
    Waiting->Requests.Cards==Offers&&Waiting->Requests.Pending==Want&&Waiting->TrailPaid()==2&&
    !Waiting->Requests.Silver(*Waiting,Waiting->Equipped)&&FTestData::Serial(Waiting)==0);
 if(!TestTrue(TEXT("Gold uses the existing hunt payment once"),
    FTestData::Trail(*Waiting,3)&&!FTestData::Trail(*Waiting,3)&&
    Waiting->Owned.Num()==Have+1&&Waiting->Owned.Contains(Want)&&Waiting->Requests.Received==Want&&
    Waiting->Requests.Cards.Contains(Want)&&Waiting->Requests.Pending<0&&FTestData::Serial(Waiting)==1))return false;
 const auto* Entry=Waiting->Findings.At(0);
 TestTrue(TEXT("The usual request receipt reaches the loot lens"),
   Entry&&Entry->Source==VaultTrail::ESource::Hunt&&Entry->Ordered&&Entry->Fresh&&Entry->Id==Want);
 auto* Settled=FTestData::Resume(Waiting);
 TestTrue(TEXT("No second order after a saved Gold payout"),
   Settled&&Settled->Requests.Paid==Settled->Wave&&Settled->Requests.Received==Want&&
   !Settled->Requests.Silver(*Settled,Want-1)&&!Settled->Requests.Select(*Settled,0)&&
   FTestData::Serial(Settled)==1);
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
 // Own every eligible new model. Only the designated final discovery can roll.
 for(int Id=4;Id<Duplicate->GunCount();++Id)
  if(Duplicate->CanFind(Id))Duplicate->Owned.AddUnique(Id);
 const int Complete=Duplicate->Owned.Num()+1;
 TestTrue(TEXT("New pickup before delivery protects last discovery"),Duplicate->RollLoot(true)==3&&Duplicate->Requests.Pending==2);
 TestTrue(TEXT("Then the order upgrades without duplicate ownership"),Duplicate->RollLoot(true)==2&&Duplicate->Owned.Num()==Complete&&Duplicate->Alloy==8);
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
 auto* Catalog=FTestData::Fresh(1500,19);
 FSalvageFinder View;
 const auto Unchanged=FTestData::Bytes(Catalog);
 View.Start(*Catalog);
 if(!TestTrue(TEXT("All firearm families remain available including missing starter variants"),
    View.Open&&View.List.Num()==Arsenal::ModelCount&&View.Totals[FSalvageFinder::Missing]==Catalog->GunCount()-2&&
    View.Represented==2&&View.Totals[FSalvageFinder::Later]==0))return false;
 TSet<int32> Seen;
 for(int32 I=0;I<Arsenal::ModelCount;++I){
  if(!TestTrue(TEXT("Each family has its own label and a discoverable gun"),
     View.Family()==I&&View.Count()>0&&FCString::Strcmp(FluxRequestUI::Family(I),TEXT("FIREARM"))!=0))return false;
  View.Right=true;
  for(int32 J=0;J<View.Count();++J){
   const int32 Id=View.Selection;
   if(!TestTrue(TEXT("Every eligible missing gun reachable exactly once"),
      Id>=0&&Catalog->Gun(Id).Model==I&&!Seen.Contains(Id)&&!Catalog->Owned.Contains(Id)&&Catalog->CanFind(Id)))return false;
   Seen.Add(Id);View.Step(*Catalog,1);
  }
  View.Right=false;View.Step(*Catalog,1);
 }
 TestTrue(TEXT("Catalog wraps without selecting, equipping or spinning loot"),
   View.Family()==0&&Seen.Num()==Catalog->GunCount()-2&&FTestData::Bytes(Catalog)==Unchanged);
 View.Step(*Catalog,-1,true);
 const int32 LastRow=(View.List.Num()-1)/FSalvageFinder::Rows*FSalvageFinder::Rows;
 TestTrue(TEXT("Previous from the first row reaches the final page"),View.FamilyRow==LastRow&&View.Family()==View.List[LastRow]);
 View.Step(*Catalog,1,true);
 TestTrue(TEXT("Page turn returns to first family"),View.Family()==0);
 View.Start(*Catalog,FSalvageFinder::Unseen);
 TestTrue(TEXT("Unseen excludes both represented starter families"),View.List.Num()==Arsenal::ModelCount-2);
 View.Start(*Catalog,FSalvageFinder::Affinity);
 for(const int32 FamilyId:View.List)
  if(!TestTrue(TEXT("Class fit comes from active native affinities"),FluxMastery::Gun(Catalog->Calling(),FamilyId)))return false;
 if(!TestTrue(TEXT("Earn Silver before choosing a model"),FTestData::Trail(*Catalog,1)&&FTestData::Trail(*Catalog,2)))return false;
 for(const int32 Id:Seen)
  if(!TestTrue(TEXT("All eligible first copies can be requested"),Catalog->Requests.Silver(*Catalog,Id)))return false;
 const int32 TargetId=Catalog->Requests.Pending;
 Catalog->Requests.Begin(*Catalog,true);
 TestTrue(TEXT("A practice copy cannot make an order"),!Catalog->Requests.Silver(*Catalog,TargetId==2?3:2));
 Catalog->Requests.Begin(*Catalog,false);
 const int32 Want=Catalog->GunCount()-1;
 if(Catalog->Requests.Pending!=Want)Catalog->Requests.Silver(*Catalog,Want);
 TestTrue(TEXT("Mandatory introduction leads a Silver order"),Catalog->RollLoot(true)==128&&Catalog->Requests.Pending==Want);
 Catalog->RollLoot(false);
 TestTrue(TEXT("Non-elite find cannot spend the directed order"),Catalog->Requests.Pending==Want&&!Catalog->Requests.Paid);
 Catalog->Advance();Catalog->BeginTempest(false);Catalog->Requests.Begin(*Catalog,false);
 TestTrue(TEXT("A carried request survives, new choices require this sector's Silver"),
    Catalog->Requests.Pending==Want&&!Catalog->TrailPaid()&&!Catalog->Requests.Silver(*Catalog,Want-1));
 auto* Locked=FTestData::Fresh();
 TestTrue(TEXT("Silver does not bypass even the LV 1 preview exception"),
    FTestData::Trail(*Locked,1)&&FTestData::Trail(*Locked,2)&&!Locked->Requests.Silver(*Locked,4));
 auto* Expedition=FTestData::Fresh(1500,20,true);Expedition->JourneyId=1;
 for(int32 Z=0;Z<AuroraBook::Vaults;++Z)Expedition->Owned.Remove(AuroraBook::Weapon(Z));
 View.Start(*Expedition,FSalvageFinder::Later);
 TestTrue(TEXT("Only the three dungeon first clears stay locked in Expedition"),
    View.Totals[FSalvageFinder::Later]==3&&!View.Totals[FSalvageFinder::Missing]&&View.List.Num()==3&&
    FTestData::Trail(*Expedition,1)&&FTestData::Trail(*Expedition,2)&&
    !Expedition->Requests.Silver(*Expedition,AuroraBook::Lockwing));
 View.Start(*Expedition);
 TestTrue(TEXT("An exhausted eligible pool offers an upgrade, not a dungeon shortcut"),
    View.Tab==FSalvageFinder::Gear&&View.Totals[FSalvageFinder::Gear]==2&&
    !Expedition->Requests.Silver(*Expedition,1)&&Expedition->Requests.Silver(*Expedition,154));
 auto* Full=FTestData::Fresh(1500,21,true);
 Full->FocusGun=1;Full->FocusProgress=2;
 View.Start(*Full);
 TestTrue(TEXT("Complete collection keeps the favorite path and due Forge focus"),
    View.Tab==FSalvageFinder::Gear&&View.Selection==Full->Equipped&&View.Represented==Arsenal::ModelCount&&
    FTestData::Trail(*Full,1)&&FTestData::Trail(*Full,2)&&Full->Requests.Silver(*Full,154)&&
    Full->RollLoot(true)==1&&Full->Requests.Pending==154&&Full->RollLoot(true)==154&&Full->Requests.Paid==21);
 AddInfo(FString::Printf(TEXT("Silver catalog %d families, %d eligible first copies, %d dungeon gates"),
    Arsenal::ModelCount,Seen.Num(),AuroraBook::Vaults));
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
 }
 // The unmodified hunt's violet marks, XP, elite delivery and inventory
 // callbacks run on a second disposable campaign. No profile file is used.
 const int32 GoalId=Arsenal::End-1;
 auto MarkedKill=[&](bool Critical,float Range){
  const int32 Index=Bots.IndexOfByPredicate([&](const FHostile& B){return B.Actor==TrailHunt.Target.Get();});
  if(Index<0){Check(false,TEXT("hunt selected a live mark"));return;}
  auto& Marked=Bots[Index];
  Marked.Pos=Marked.Prev=GetActorLocation()+FVector(Range,0,0);
  Marked.Stun=0;Marked.HP=Marked.Max=50;Marked.Variant=0;
  Damage(Index,500.f,Critical,P->Equipped);
 };
 if(Tap(8.97f)){
  P=FTestData::Collection();Seed=P->CampaignSeed;Ready=true;Sector();
  Spawn=999;Left=24;BossPending=false;Anomaly=0;
  // Test mode normally disables the hunt outside -FluxDriftHunt.
  TrailHunt.Enabled=true;
  for(int32 I=0;I<3;++I)AddBot(0);
  for(auto& Unit:Bots){Unit.Stun=40;Unit.Attack=75;}
  TrailHunt.Track(*this);
  Check(TrailHunt.Route==0&&P->Requests.OpenFor(*P)&&!P->Requests.Cards.Contains(GoalId)&&
    !P->Owned.Contains(GoalId)&&P->Owned.Num()==Arsenal::End-128,TEXT("16 missing families and an off-card target"));
  MarkedKill(false,600);
  Check(P->TrailPaid()==1&&TrailHunt.Run.Finishes()==1,TEXT("earned Bronze with a close finish"));
 }
 Button(9.14f,EKeys::Gamepad_Special_Right);Button(9.34f,EKeys::N);
 Button(9.55f,EKeys::Gamepad_FaceButton_Top);Button(9.55f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(9.73f)){
  Check(RequestMenu.Active&&RequestMenu.Finder.Open&&!RequestMenu.Finder.Right&&!RequestMenu.Finder.Ready(*P)&&
    RequestMenu.Finder.List.Num()==16&&RequestMenu.Finder.Totals[FSalvageFinder::Missing]==128&&P->Requests.Pending<0,
    TEXT("simultaneous open and confirm only previews the missing list"));
  Shot(TEXT("SalvageFinder"));
 }
 Button(9.80f,EKeys::Gamepad_DPad_Right);Button(9.99f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(10.13f))Check(RequestMenu.Finder.Right&&RequestMenu.Finder.Proposed<0&&P->Requests.Pending<0,
    TEXT("Bronze cannot reserve a missing gun"));
 Button(10.21f,EKeys::Gamepad_FaceButton_Right);Button(10.40f,EKeys::Escape);Button(10.60f,EKeys::Tab);
 if(Tap(10.80f)){
  Check(!Menu&&!RequestMenu.Active&&!RequestMenu.Finder.Open,TEXT("return to the original hunt"));
  MarkedKill(true,1100);
  Check(P->TrailPaid()==2&&TrailHunt.Run.Finishes()==2&&FTestData::Serial(P.Get())==0,
    TEXT("critical second mark earns Silver with no loot draw"));
 }
 Button(10.96f,EKeys::Gamepad_Special_Right);Button(11.16f,EKeys::N);
 Button(11.36f,EKeys::Gamepad_FaceButton_Top);
 Button(11.57f,EKeys::Gamepad_RightShoulder);Button(11.57f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(11.72f))Check(RequestMenu.Finder.FamilyRow==8&&!RequestMenu.Finder.Right&&RequestMenu.Finder.Ready(*P),
    TEXT("page navigation wins over confirmation"));
 Button(11.79f,EKeys::Gamepad_LeftShoulder);Button(11.98f,EKeys::Gamepad_DPad_Up);
 Button(12.17f,EKeys::Gamepad_DPad_Right);Button(12.36f,EKeys::Gamepad_DPad_Up);
 if(Tap(12.51f)){
  Check(RequestMenu.Finder.Right&&RequestMenu.Finder.Selection==GoalId&&P->Requests.Pending<0,
    TEXT("wrap the family and variant columns to Highest Star"));
  Shot(TEXT("SalvageTarget"));
 }
 Button(12.58f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(12.73f)){
  Check(RequestMenu.Finder.Proposed==GoalId&&P->Requests.Pending<0&&!P->Owned.Contains(GoalId),
    TEXT("review is separate from a committed order"));
  Shot(TEXT("SalvageReview"));
 }
 Button(12.82f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(13.00f))Check(RequestMenu.Finder.Open&&RequestMenu.Finder.Proposed<0&&P->Requests.Pending<0,
   TEXT("cancel leaves the order untouched"));
 Button(13.09f,EKeys::Gamepad_FaceButton_Bottom);Button(13.32f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(13.49f)){
  Check(RequestMenu.Active&&!RequestMenu.Finder.Open&&P->Requests.Pending==GoalId&&FTestData::Serial(P.Get())==0&&
   !P->Owned.Contains(GoalId)&&P->Equipped==0&&!P->Requests.Cards.Contains(GoalId),
   TEXT("Silver sets only the pending choice and preserves the deal"));
  Shot(TEXT("SalvageSilver"));
 }
 Button(13.60f,EKeys::Gamepad_FaceButton_Right);Button(13.80f,EKeys::Gamepad_Special_Right);
 if(Tap(14.02f)){
  Check(!Menu&&!RequestMenu.Active,TEXT("resume with the hunt choice protected"));
  MarkedKill(false,1100);
  const auto* Receipt=P->Findings.At(0);
  Check(P->TrailPaid()==3&&P->Requests.Paid==P->Wave&&P->Requests.Received==GoalId&&
    P->Requests.Pending<0&&P->Owned.Contains(GoalId)&&FTestData::Serial(P.Get())==1&&
    Receipt&&Receipt->Id==GoalId&&Receipt->Ordered&&Receipt->Fresh&&Receipt->Source==VaultTrail::ESource::Hunt,
    TEXT("one actual Gold elite pays the chosen first copy through the normal loot lens"));
 }
 Button(14.24f,EKeys::Gamepad_Special_Right);Button(14.43f,EKeys::N);
 if(Tap(14.61f)){
  Check(RequestMenu.Active&&!P->Requests.OpenFor(*P)&&P->Requests.Cards.Contains(GoalId),
    TEXT("a protected receipt shows the out-of-deal gun"));
  Shot(TEXT("SalvageGold"));
 }
 Button(14.72f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(14.90f))Check(Menu&&!RequestMenu.Active&&P->Owned.IsValidIndex(Cursor)&&P->Owned[Cursor]==GoalId&&
   P->Equipped==0,TEXT("inspect the directed drop without changing the held gun"));
 if(Tap(15.09f)){
  P=FTestData::Fresh(1200,41,true);Seed=P->CampaignSeed;Sector();Spawn=999;
  Check(FTestData::Trail(*P,1)&&FTestData::Trail(*P,2),TEXT("complete collection Silver fixture"));
 }
 Button(15.30f,EKeys::Gamepad_Special_Right);Button(15.49f,EKeys::N);Button(15.68f,EKeys::F);
 if(Tap(15.85f))Check(RequestMenu.Finder.Open&&RequestMenu.Finder.Tab==FSalvageFinder::Gear&&
    RequestMenu.Finder.Totals[FSalvageFinder::Gear]==2&&RequestMenu.Finder.Ready(*P),
    TEXT("complete collection starts on held and starred items"));
 Button(15.94f,EKeys::Gamepad_DPad_Down);
 if(Tap(16.09f)){
  Check(RequestMenu.Finder.Selection==154,TEXT("controller jumps to a starred upgrade"));
  Shot(TEXT("SalvageCollection"));
 }
 Button(16.18f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(16.38f)){
  Check(Menu&&!RequestMenu.Active&&P->Owned.IsValidIndex(Cursor)&&P->Owned[Cursor]==154&&P->Equipped==0&&
     P->Roll(154).Favorite&&P->Requests.Pending<0&&FTestData::Serial(P.Get())==0,
     TEXT("inspect from the catalog without changing a star, gun or request"));
  UE_LOG(LogTemp,Display,TEXT("SilverRequest complete %s families=%d marks=3 target=%d elite=1"),
    TrialFail?TEXT("FAIL"):TEXT("PASS"),Arsenal::ModelCount,GoalId);
  UE_LOG(LogTemp,Display,TEXT("Salvage complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
