#include "Progress.h"
#include "LootUI.h"
#include "Finish.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGlassLootTest,"Flux.Nightglass.Glassworks.Catalog",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGlassLootTest::RunTest(const FString& Parameters)
{
 auto* P=NewObject<UFluxSave>();P->CampaignSeed=757;P->Level=720;P->Wave=351;
 const TCHAR* Names[]={TEXT("duet"),TEXT("hailstone"),TEXT("shiver"),TEXT("diadem")};
 constexpr int32 Gates[]={2,5,8,11},Cycles[]={2,1,3,4},Arts[]={1,2,1,0};
 if(!TestTrue(TEXT("Old tail and new model blocks"),P->GunCount()==1400&&LootGroupCount()==173&&
    P->Gun(223).Model==34&&P->Gun(223).Unlock==600&&P->Gun(271).Unlock==720))return false;
 for(int32 Id=2;Id<P->GunCount();++Id)P->Owned.Add(Id);
 for(int32 Id=224;Id<Glassworks::End;++Id){
  const auto& G=P->Gun(Id);
  const int32 Family=(Id-224)/12;
  if(!TestTrue(TEXT("Style, model, asset key, gate and ammunition"),
    P->GlassGun(Id)&&!P->KilnGun(Id)&&P->CanTemper(Id)&&G.Model==35+Family&&P->ArtFamily(Id)==Arts[Family]&&
    FString(Enamel::Model(G.Model))==Names[Family]&&*P->WeaponBehavior(Id)&&G.Mag>0&&G.Mag%Cycles[Family]==0&&
    ((Id-224)%12?G.Unlock>P->Gun(Id-1).Unlock:G.Unlock==Gates[Family])))return false;
  P->Equip(Id);P->GunXP[Id]=180;
  const auto Launch=P->Offense();
  bool Found=false;
  for(int32 Spent=Cycles[Family];Spent<=Launch.Mag;Spent+=Cycles[Family]){
   for(float Range:{400.f,1100.f,1850.f})for(float Aim:{0.f,1.f})for(float HP:{.25f,.95f}){
    bool With=false,Without=true;
    Launch.HitBonus(true,true,true,HP,Aim,Range,Launch.Mag-Spent,false,&Without);
    Launch.HitBonus(true,true,true,HP,Aim,Range,Launch.Mag-Spent,true,&With);
    if(Without)return false;
    Found|=With;
   }
  }
  if(!TestTrue(FString::Printf(TEXT("MK 3 link on firing cycle id=%d mag=%d tier=%d"),Id,Launch.Mag,Launch.Tier),Found))return false;
 }
 for(int Filter=24;Filter<=28;++Filter)for(int Sort=0;Sort<5;++Sort){
  const int First=MoveLoot(P,-1,Sort,Filter,0);
  TSet<int32> Seen;
  int Cursor=First;
  do{
   if(!P->Owned.IsValidIndex(Cursor)||Seen.Contains(Cursor))return false;
   const int32 Id=P->Owned[Cursor];Seen.Add(Cursor);
   if(!P->GlassGun(Id)||(Filter>24&&P->Gun(Id).Model!=Filter+10))return false;
   Cursor=MoveLoot(P,Cursor,Sort,Filter,1);
  }while(Cursor!=First);
  TestEqual(TEXT("Each owned entry exactly once"),Seen.Num(),Filter==24?48:12);
 }
 P=NewObject<UFluxSave>();P->Level=720;P->CampaignSeed=86;P->Wave=301;
 for(int32 Id=2;Id<224;++Id)P->Owned.Add(Id);
 P->Equipped=223;P->Rolls[223].TemperHits=217;P->Rolls[223].Favorite=true;P->GunXP[223]=409940;
 P->Presets[2]=FLoadoutRules::Capture(*P,4);
 P->GunXP.SetNum(224);P->Rolls.SetNum(224);P->Skins.SetNum(224);P->WeaponRanks.SetNum(224*15);
 P->Normalize();
 FString Why;
 if(!TestTrue(TEXT("Normalize a 224-gun profile without grants"),P->Owned.Num()==224&&P->Equipped==223&&
   P->Roll(223).TemperHits==217&&P->Roll(223).Favorite&&P->GunXP[223]==409940&&P->Rolls.Num()==1400&&
   !P->Roll(224).Refract&&P->TemperRank(271)==0&&FLoadoutRules::Preview(*P,P->Presets[2],Why)!=nullptr))return false;
 P->Owned.Add(271);P->Equip(271);P->Rolls[271].TemperHits=359;
 if(!TestTrue(TEXT("Guard early, locked, legacy and invalid IDs"),!P->SwapTemper(271)&&!P->SwapTemper(224)&&
    !P->SwapTemper(223)&&!P->SwapTemper(1400)&&!P->SwapTemper(-1)))return false;
 P->Rolls[271].TemperHits=360;
 const auto Mana=P->Offense();
 const int32 Alloy=P->Alloy;
 if(!TestTrue(TEXT("Weapon setting is free and snapshotted"),P->SwapTemper(271)&&P->Offense().Refract&&
   !Mana.Refract&&Mana.Temper==5&&P->Alloy==Alloy))return false;
 P->Presets[3]=FLoadoutRules::Capture(*P,7);
 P->Rolls[224].TemperHits=360;P->Rolls[224].Refract=true;
 P->Rolls[223].Refract=true;
 P->Owned.Add(225);P->Rolls[225].TemperHits=359;P->Rolls[225].Refract=true;
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Memory-only profile"),Q))return false;
 Q->Normalize();
 TestTrue(TEXT("Only owned mastered Glassworks items keep the switch"),
   Q->Roll(271).Refract&&!Q->Roll(223).Refract&&!Q->Roll(224).Refract&&!Q->Roll(225).Refract&&
   Q->Roll(225).TemperHits==359&&Q->Roll(224).TemperHits==0);
 TestTrue(TEXT("Build recall respects current equipment settings"),
   Q->SwapTemper(271)&&FLoadoutRules::Commit(*Q,Q->Presets[2],Why)&&Q->Equipped==223&&
   FLoadoutRules::Commit(*Q,Q->Presets[3],Why)&&Q->Equipped==271&&!Q->Roll(271).Refract&&Q->TemperRank(271)==5);
 for(int32 Id=224;Id<1400;++Id)Q->Owned.AddUnique(Id);
 Q->FocusGun=271;Q->FocusProgress=2;Q->SwapTemper(271);
 TestTrue(TEXT("Focused duplicate carries max-rank choice forward"),Q->RollLoot(true)==271&&
   Q->FocusProgress==0&&Q->TemperRank(271)==5&&Q->Roll(271).Refract);
 P=NewObject<UFluxSave>();P->CampaignSeed=756;P->Wave=2;P->Level=2;P->Requests.Begin(*P,false);
 if(!TestTrue(TEXT("Kiln and Glassworks can both be reserved"),P->Requests.Cards.Num()==3&&
   P->Requests.Cards[0]==184&&P->Requests.Cards[1]==224&&P->Requests.Select(*P,1)))return false;
 TestTrue(TEXT("Introduction then reservation"),P->RollLoot(true)==128&&P->Requests.Pending==224&&
   P->RollLoot(true)==224&&P->Requests.Pending<0&&P->Requests.Paid==2);
 return true;
}

// Portable contact tests begin
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGlassContactTest,"Flux.Nightglass.Glassworks.Contact",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGlassContactTest::RunTest(const FString& Parameters)
{
 using namespace KilnGrowth;
 {
  constexpr int Schools=UFluxSave::SchoolCount;
  for(int Id=224;Id<272;++Id)for(int Index=0;Index<Schools;++Index){
   int Progress=360;
   float Energy=36,LockAt=0,T[Schools+1]={};
   T[Index]=9;T[Schools]=18;
   FContact Hit{Id,Id,5,true,true,true,true,true,4.f,true};
   FShot Trigger;
   Trigger.Resolve(Hit,Progress,Energy,100,LockAt,T,nullptr,0,Schools);
   Trigger.Resolve(Hit,Progress,Energy,100,LockAt,T,nullptr,0,Schools);
   TestTrue(TEXT("Every school pays once inside array limits"),Trigger.Paid&&T[Index]==8.5f&&T[Schools]==18&&Energy==36&&LockAt==5.25f);
  }
  float Pair[Schools]={0,0,0,0,.25f,.25f};
  TestTrue(TEXT("Stable tie then zero clamp"),Glassworks::Recharge(Pair,Schools)&&Pair[4]==0&&Pair[5]==.25f);
  TestTrue(TEXT("Moon Gate then no target"),Glassworks::Recharge(Pair,Schools)&&!Glassworks::Recharge(Pair,Schools));
  float OldTimers[5]={0,0,0,0,15};
  TestTrue(TEXT("Legacy timer boundary"),!Glassworks::Recharge(OldTimers,4)&&OldTimers[4]==15);
 }
 // UI
 {
  auto* Book=NewObject<UFluxSave>();
  Book->Spec=2;
  TestTrue(TEXT("Arcanist summary names support powers"),FString(Book->SpecBonus())==TEXT("Heal/Nova -30% CD"));
  for(int I=0;I<UFluxSave::SchoolCount;++I){
   Book->Spec=0;const auto Base=Book->Spell(I);
   Book->Spec=2;const auto Arc=Book->Spell(I);
   TestTrue(TEXT("Arcanist book rates"),FMath::IsNearlyEqual(Arc.Cooldown,Base.Cooldown*.8f)&&FMath::IsNearlyEqual(Arc.Cost,Base.Cost*.85f));
  }
 }

 int Hits=359;
 float Mana=95,Ready=0,Timers[4]={2,8,8,1};
 FContact C{248,248,4,true,true,true,true,true,9.f,false};
 FShot Fan;
 TestTrue(TEXT("Threshold pays the launch rank"),Fan.Resolve(C,Hits,Mana,100,Ready,Timers)&&Hits==360&&Mana==99&&Ready==10.25f);
 C.Refract=true;C.SnapshotRank=5;C.Time=11;
 Fan.Resolve(C,Hits,Mana,100,Ready,Timers);
 TestTrue(TEXT("Shared fan never pays a second time"),Mana==99&&Timers[1]==8&&Ready==10.25f);
 C.Time=10.24f;
 FShot{}.Resolve(C,Hits,Mana,100,Ready,Timers);
 TestTrue(TEXT("Mana and timer share the same lock"),Timers[1]==8);
 C.Time=10.25f;C.Linked=false;
 FShot Late;
 Late.Resolve(C,Hits,Mana,100,Ready,Timers);
 C.Linked=true;C.Refract=false;
 Late.Resolve(C,Hits,Mana,100,Ready,Timers);
 TestTrue(TEXT("Follow-up blade honors launch mode and stable ties"),Timers[1]==7.5f&&Timers[2]==8&&Mana==99&&Ready==11.5f);
 C.Refract=true;C.Time=12;C.Active=false;
 FShot{}.Resolve(C,Hits,Mana,100,Ready,Timers);
 C.Active=true;C.Campaign=false;
 FShot{}.Resolve(C,Hits,Mana,100,Ready,Timers);
 C.Campaign=true;C.Technique=false;
 FShot{}.Resolve(C,Hits,Mana,100,Ready,Timers);
 C.Technique=true;C.SnapshotId=236;
 FShot{}.Resolve(C,Hits,Mana,100,Ready,Timers);
 TestTrue(TEXT("No post-swap, practice, non-technique or crossed owner payout"),Timers[2]==8&&Ready==11.5f);
 C.SnapshotId=248;Mana=100;
 FShot{}.Resolve(C,Hits,Mana,100,Ready,Timers);
 TestTrue(TEXT("Time mode independent of mana"),Timers[2]==7.5f&&Ready==13.25f);
 float Clear[4]={};C.Time=14;
 FShot{}.Resolve(C,Hits,Mana,100,Ready,Clear);
 FShot{}.Resolve(C,Hits,Mana,100,Ready);
 TestTrue(TEXT("No phantom lock when timers are clear or absent"),Ready==13.25f);
 Clear[3]=.25f;
 FShot{}.Resolve(C,Hits,Mana,100,Ready,Clear);
 TestTrue(TEXT("Clamped at zero with no spill"),Clear[3]==0&&Ready==15.25f);
 return true;
}
// Portable contact tests end
#endif
