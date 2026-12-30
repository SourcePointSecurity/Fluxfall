#include "Progress.h"
#include "LootUI.h"
#include "Finish.h"
#include "KilnGrowth.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKilnLootTest,"Flux.Kiln.Catalog",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKilnLootTest::RunTest(const FString& Parameters)
{
 auto* P=NewObject<UFluxSave>();P->CampaignSeed=757;
 const TCHAR* Assets[]={TEXT("cadence"),TEXT("bellows"),TEXT("cleaver"),TEXT("trident"),TEXT("pitch")};
 const int32 Arts[]={2,0,1,0,1};
 if(!TestTrue(TEXT("Appended permanent catalog"),P->GunCount()==1120&&P->Gun(183).Unlock==410&&
  FString(P->Gun(184).Name)==TEXT("Meter .45")&&P->Gun(223).Unlock==600&&LootGroupCount()==137))return false;
 for(int32 Id=2;Id<P->GunCount();++Id)P->Owned.Add(Id);
 for(int32 Id=184;Id<224;++Id){
  const int32 Family=(Id-184)/8;
  const auto& G=P->Gun(Id);
  if(!TestTrue(TEXT("Kiln pose, art, behavior and progression gate"),P->KilnGun(Id)&&G.Model==30+Family&&
    FString(Enamel::Model(G.Model))==Assets[Family]&&P->ArtFamily(Id)==Arts[Family]&&*P->WeaponBehavior(Id)&&
    (Id%8?G.Unlock>P->Gun(Id-1).Unlock:G.Unlock==2+2*Family)))return false;
  if(!TestTrue(TEXT("Per-family shot constraints"),G.Power>0&&G.Mag>0&&G.Reload>0&&G.Spread>0&&
   (Family==2?(G.Pellets>=8&&G.Pellets<=12&&G.Pellets%2==0):G.Pellets==1)&&
   (Family!=0||G.Interval>=.36f)&&(Family!=3||G.Mag%3==0)&&(Family!=4||G.Interval>=.45f)))return false;
  P->Equip(Id);
  for(int32 Tier=1;Tier<=UFluxSave::MaxTier;++Tier){
   const int32 MK=P->TierLevel(Tier);
   P->GunXP[Id]=10*(MK-1)*(MK+6);
   const auto Shot=P->Offense();
   const bool Secondary=(Id%2)!=0;
   bool Linked=true;
   const float Normal=Shot.HitBonus(true,true,true,.9f,1,1100,3,false,&Linked);
   const float Special=Shot.HitBonus(true,true,true,.9f,1,1100,3,true);
   if(!TestTrue(TEXT("Only a verified contact adds the matching signature"),Shot.Tier==Tier&&!Linked&&
     FMath::IsNearlyEqual(Special-Normal,.01f*P->SignaturePercent(Id,Secondary),.0001f)))return false;
  }
  const auto O=P->Offense();
  bool Possible=false;
  for(int32 Spent=1;Spent<=O.Mag&&!Possible;++Spent){
   if(Family==3&&Spent%3)continue;
   for(float Aim:{0.f,1.f}){
    if(Family==2&&Aim==0)continue;
    for(float HP:{.3f,.9f})for(float Range:{400.f,1100.f,1850.f}){
     bool Link=false;
     O.HitBonus(true,true,true,HP,Aim,Range,O.Mag-Spent,true,&Link);Possible|=Link;
    }
   }
  }
  if(!TestTrue(TEXT("Second condition reachable in this firing mode"),Possible))return false;
  P->Rolls[Id].TemperHits=20;
  const auto Bound=P->Offense();
  P->Rolls[Id].TemperHits=360;
  if(!TestTrue(TEXT("Launch snapshot keeps its rank"),Bound.Temper==2&&P->TemperRank(Id)==5))return false;
 }
 TestTrue(TEXT("Old armory shortcuts retained"),MoveLootFilter(0,-1)==17&&MoveLootFilter(17,-1)==16&&
  MoveLootFilter(15,-1)==18&&MoveLootFilter(18,-1)==23);
 TSet<int32> Seen;
 int32 Group=0;
 for(int I=0;I<LootGroupCount();++I){
  Seen.Add(Group);
  const int32 Next=MoveLootFilter(Group,1);
  TestEqual(TEXT("Filter round trip"),MoveLootFilter(Next,-1),Group);Group=Next;
 }
 TestTrue(TEXT("Every filter reachable on a single lap"),Group==0&&Seen.Num()==LootGroupCount());
 for(int32 Filter=18;Filter<=23;++Filter)for(int Sort=0;Sort<5;++Sort){
  const int First=MoveLoot(P,-1,Sort,Filter,0);
  int Cursor=First;
  Seen.Reset();
  do {
   if(!P->Owned.IsValidIndex(Cursor)||Seen.Contains(Cursor))return false;
   const int32 Id=P->Owned[Cursor];
   Seen.Add(Cursor);
   if(!TestTrue(TEXT("No unrelated gun enters a Kiln group"),P->KilnGun(Id)&&(Filter==18||P->Gun(Id).Model==Filter+11)))return false;
   Cursor=MoveLoot(P,Cursor,Sort,Filter,1);
  }while(Cursor!=First);
  TestEqual(TEXT("Every owned row seen exactly once"),Seen.Num(),Filter==18?40:8);
 }
 const int32 Last=P->Owned.Num()-1;
 TestTrue(TEXT("Append-only page wrap"),Last==P->GunCount()-1&&
     MoveLoot(P,Last-3,0,0,9)==Last&&MoveLoot(P,Last,0,0,9)==0&&
     MoveLoot(P,3,0,0,-9)==0&&MoveLoot(P,0,0,0,-9)==Last);
 TestTrue(TEXT("A full page crosses the former 272-gun boundary"),MoveLoot(P,268,0,0,9)==277&&
     MoveLoot(P,277,0,0,-9)==268);
 // An old 184-item collection must not gain ownership or marks on expansion.
 P=NewObject<UFluxSave>();P->Level=600;P->Wave=305;P->CampaignSeed=89;
 for(int32 Id=2;Id<184;++Id)P->Owned.Add(Id);
 P->Equipped=183;P->Rolls[183].Favorite=true;P->Rolls[183].Quality=5;P->GunXP[183]=409940;
 P->Rolls[183].TemperHits=999;P->Skins[183]=1;P->StyleBits=3;
 P->Hero=7;P->Spec=2;P->Learn(45);
 P->Presets[2]=FLoadoutRules::Capture(*P,3);
 P->GunXP.SetNum(184);P->Rolls.SetNum(184);P->Skins.SetNum(184);P->WeaponRanks.SetNum(184*15);
 P->Normalize();
 TestTrue(TEXT("Expanded save retains every allocated legacy field"),P->Owned.Num()==184&&P->Equipped==183&&
  P->GunXP.Num()==1120&&P->Rolls.Num()==1120&&P->Skins.Num()==1120&&P->WeaponRanks.Num()==1120*15&&
  P->GunXP[183]==409940&&P->Roll(183).Favorite&&P->Roll(183).TemperHits==0&&P->Roll(183).Quality==5&&
  P->Rank(45)==1&&P->Skins[183]==1&&P->GunXP[223]==0&&!P->Roll(223).Favorite);
 FString Why;
 TestTrue(TEXT("Fathom loadout remains usable"),FLoadoutRules::Preview(*P,P->Presets[2],Why)!=nullptr);
 P->Owned.Add(184);P->Rolls[184].TemperHits=999;P->Rolls[185].TemperHits=360;
 P->Equip(184);P->Presets[3]=FLoadoutRules::Capture(*P,4);
 TArray<uint8> Image;
 if(!UGameplayStatics::SaveGameToMemory(P,Image))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Image));
 if(!TestNotNull(TEXT("Memory-only checkpoint"),Q))return false;
 Q->Normalize();
 TestTrue(TEXT("Only owned Kiln weapons can retain marks"),Q->Roll(184).TemperHits==360&&Q->TemperRank(184)==5&&
   Q->Roll(185).TemperHits==0&&Q->Roll(183).TemperHits==0&&Q->TemperRank(183)==0);
 Q->Rolls[184].TemperHits=27;
 TestTrue(TEXT("Saving or loading builds cannot grant Temper progress"),FLoadoutRules::Commit(*Q,Q->Presets[2],Why)&&
   FLoadoutRules::Commit(*Q,Q->Presets[3],Why)&&Q->Roll(184).TemperHits==27&&Q->TemperRank(184)==2);
 Q->Rolls[184].TemperHits=-3;Q->Normalize();
 TestEqual(TEXT("Malformed negative Temper repaired"),Q->TemperRank(184),0);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKilnRequestTest,"Flux.Kiln.Rewards",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKilnRequestTest::RunTest(const FString& Parameters)
{
 auto* P=NewObject<UFluxSave>();P->CampaignSeed=171;P->Wave=2;P->Level=2;
 P->Requests.Begin(*P,false);
 TestTrue(TEXT("LV2 still has Breakline priority with a Kiln reservation available"),P->Requests.Cards.Num()==3&&
    P->Requests.Cards[0]==184&&P->Requests.Select(*P,0)&&P->RollLoot(true)==128&&P->Requests.Pending==184);
 TestTrue(TEXT("Kiln order then pays once"),P->RollLoot(true)==184&&P->Requests.Paid==2&&P->Requests.Pending<0);
 P=NewObject<UFluxSave>();P->Level=600;P->Wave=60;P->CampaignSeed=480;
 for(int Id:{128,129,130,131,152,153,154,155})
  if(!TestEqual(TEXT("Existing elite bypass retained"),P->RollLoot(true),Id))return false;
 P->Owned.AddUnique(191);
 int32 Finds=0;
 for(int I=0;I<40&&Finds<4;++I){
  const int Count=P->Owned.Num(),Id=P->RollLoot(true);
  if(Count==P->Owned.Num())continue;
  if(!TestEqual(TEXT("First untouched discovery for absent family"),Id,192+8*Finds))return false;
  ++Finds;
 }
 TestEqual(TEXT("Late Cadence satisfies the entire family"),Finds,4);
 P=NewObject<UFluxSave>();P->Level=600;P->CampaignSeed=1825;P->Wave=7;
 for(int I=2;I<184;++I)P->Owned.Add(I);
 P->Requests.Begin(*P,false);
 if(!TestTrue(TEXT("Select an eligible alternative to the introduction"),P->Requests.Cards.Num()==3&&
    P->Requests.Select(*P,P->Requests.Cards[1]==223?0:1)))return false;
 const int Requested=P->Requests.Pending;
 TestTrue(TEXT("No additional wait for a chosen weapon"),P->RollLoot(true)==Requested&&P->Requests.Paid==7);
 for(int I=2;I<223;++I)P->Owned.AddUnique(I);
 for(int I=224;I<1120;++I)P->Owned.AddUnique(I);
 TestTrue(TEXT("Last missing weapon, endgame rarity floor"),P->RollLoot(true)==223&&P->Rarity(223)>=8&&P->Owned.Num()==1120);
 P->Rolls[223].TemperHits=21;P->FocusGun=223;P->FocusProgress=2;
 TestTrue(TEXT("Focused duplicate preserves technique investment"),P->RollLoot(true)==223&&P->Roll(223).TemperHits==21&&P->FocusProgress==0);
 return true;
}

// Portable contact tests begin
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKilnCreditTest,"Flux.Kiln.Temper",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKilnCreditTest::RunTest(const FString& Parameters)
{
 using namespace KilnGrowth;
 int Hits=4;
 float Mana=0,NextReady=0;
 FContact C{184,184,0,true,true,true,true,true,8.f};
 FShot A;
 TestTrue(TEXT("Fifth technique grants rank for the next shot"),A.Resolve(C,Hits,Mana,100,NextReady)&&Hits==5&&Mana==0&&Rank(Hits)==1);
 C.SnapshotRank=1;
 for(int I=0;I<12;++I)A.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("No self-unlock or multi-pellet credit"),Hits==5&&Mana==0);
 FShot B;C.Linked=false;
 B.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("Technique alone earns a mark"),Hits==6&&Mana==0);
 C.Linked=true;B.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("A later linked pellet can pay"),Hits==6&&Mana==1&&NextReady==9.25f);
 C.Time=10;B.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("Same trigger cannot pay after cooldown"),Hits==6&&Mana==1);
 C.Id=C.SnapshotId=216;C.SnapshotRank=3;C.Time=9;Hits=81;
 FShot{}.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("Other gun cannot bypass actor lock"),Hits==82&&Mana==1);
 C.Active=false;C.Time=10;FShot{}.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("Delayed direct stick credits source only after swap"),Hits==83&&Mana==1);
 C.Active=true;C.Time=9.25f;Mana=99;
 FShot{}.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("Exact release boundary and mana ceiling"),Hits==84&&Mana==100&&NextReady==10.5f);
 C.Time=12;Mana=0;
 C.Campaign=false;FShot{}.Resolve(C,Hits,Mana,100,NextReady);C.Campaign=true;
 C.Live=false;FShot{}.Resolve(C,Hits,Mana,100,NextReady);C.Live=true;
 C.Technique=false;FShot{}.Resolve(C,Hits,Mana,100,NextReady);C.Technique=true;
 C.SnapshotId=184;FShot{}.Resolve(C,Hits,Mana,100,NextReady);
 C.Id=C.SnapshotId=183;FShot{}.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("Practice, dead, ordinary, mismatched and legacy shots inert"),Hits==84&&Mana==0);
 C.Id=C.SnapshotId=223;C.SnapshotRank=5;Hits=360;Mana=0;
 FShot{}.Resolve(C,Hits,Mana,100,NextReady);
 TestTrue(TEXT("Capped progress still rewards execution"),Hits==360&&Mana==5);
 for(int I=1;I<=Ranks;++I){
  TestTrue(TEXT("Exact milestone"),Rank(Steps[I]-1)==I-1&&Next(Steps[I]-1)==Steps[I]&&Rank(Steps[I])==I);
 }
 return true;
}
// Portable contact tests end
#endif
