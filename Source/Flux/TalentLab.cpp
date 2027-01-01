#include "ArsenalBook.h"
#include "TalentDeck.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Hero.h"
#include "Armor.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBoardProfile,"Flux.Training.CarryAndUpgrade",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxBoardProfile::RunTest(const FString&)
{
 using namespace FluxTalent;
 auto Reload=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Source,Bytes))return nullptr;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 auto* P=NewObject<UFluxSave>();
 const int OldCount=AfterstormBook::First,Total=Arsenal::End;
 if(!TestTrue(TEXT("training dimensions and first points"),OldCount==448&&Total==1400&&P->WeaponTraining.Num()==Total&&
  P->PlateRank(0)==1&&Points(*P,Plate,0)==2&&Free(*P,Specialization,0)==0&&Free(*P,Weapon,0)==1&&
  Free(*P,Operator,0)==1&&Free(*P,Spell,0)==1&&Points(*P,Weapon,559)==0&&Points(*P,Weapon,1119)==0))return false;
 // Simulate the 1.0 save shape including a malformed tail and repeated IDs.
 for(int Mode=0;Mode<3;++Mode){
  P=NewObject<UFluxSave>();P->JourneyId=Mode;P->Level=650;P->Shards=20;P->Wave=309;
  P->CampaignSeed=11757;P->Kills=19196;
  for(int J=2;J<OldCount;++J)P->Owned.Add(J);
  P->Owned.Add(OldCount);P->Owned.Add(Total-1);P->Owned.Add(1);
  P->Rolls.SetNum(OldCount);P->GunXP.SetNum(OldCount);P->WeaponRanks.SetNum(OldCount*15);
  P->Skins.SetNum(OldCount);P->HeroRanks.SetNum(20*Crew::Nodes);
  P->Rolls[447].Quality=9;P->Rolls[447].TemperHits=360;P->Rolls[447].Favorite=true;
  P->Equipped=447;P->GunXP[447]=112358;P->WeaponRanks[447*15]=1;
  P->Hero=19;P->PlateStock.Init(13,6);P->Plate=5;P->Lining=1;P->WornHonor=12;
  P->ClassTraining.Reset();P->OperatorTraining.Reset();P->WeaponTraining.Reset();
  P->SpellTraining.Reset();P->ArmorTraining.Reset();P->HuntFitted.Reset();
  for(int Pass=0;Pass<2;++Pass){
   P=Reload(P);
   if(!TestTrue(TEXT("448-gun veteran survives upgrades in each mode"),P&&P->Owned.Num()==OldCount&&
      P->Equipped==447&&P->Hero==19&&P->HeroRanks.Num()==Crew::RankSlots&&P->Plate==5&&P->Lining==1&&P->WornHonor==12&&
      P->Owned.Last()==447&&P->Roll(447).Favorite&&P->Roll(447).TemperHits==360&&P->Rarity(447)==9&&
      P->GunXP[447]==112358&&P->ArtRank(447,0)==1&&P->WeaponRanks.Num()==Total*15&&
      P->GunXP[448]==0&&P->HuntFitted.Num()==Total&&P->Kills==19196&&P->JourneyId==Mode&&
      P->WeaponTraining.Num()==Total&&Free(*P,Weapon,447)==Limit&&P->PlateStock.Num()==10&&
      P->ArmorTraining.Num()==10&&P->OperatorTraining.Num()==Crew::Count&&P->SpellTraining.Num()==8&&
      P->ClassTraining.Num()==3&&P->ClassTraining[0]==0&&P->WeaponTraining[447]==0))return false;
  }
 }
 P=NewObject<UFluxSave>();P->Level=700;P->Shards=22;P->CampaignSeed=757;
 P->PlateStock.Init(40,UndertowPlate::Count);
 for(int G=0;G<Total;++G){P->GunXP[G]=28500;P->Owned.AddUnique(G);P->Rolls[G].Quality=3;}
 for(int K=0;K<UFluxSave::SchoolCount;++K)P->AwardSpellXP(K,30000);
 const int Sizes[Pages]={3,Crew::Count,Total,UFluxSave::SchoolCount,UndertowPlate::Count};
 auto Equip=[&](int K,int Id){
  switch(K){
   case Specialization:P->Spec=Id;break;
   case Operator:P->Hero=Id;break;
   case Weapon:P->Equip(Id);break;
   case Spell:P->EquipSpell(0,Id);break;
   case Plate:P->FitPlate(Id,0);break;
  }
 };
 int Count=0,Commits=0;
 for(int K=0;K<Pages;++K)for(int Id=0;Id<Sizes[K];++Id){
  Equip(K,Id);++Count;
  if(!TestTrue(TEXT("all board owners reach ten points"),Owner(*P,K)==Id&&Points(*P,K,Id)==Limit&&
    !Name(K,Id).IsEmpty()&&!Progress(*P,K,Id).IsEmpty()))return false;
  for(int N=0;N<Nodes;++N)if(!TestTrue(TEXT("readable ability names, effects and columns"),
    !Title(K,Id,N).IsEmpty()&&Title(K,Id,N).Len()<=21&&!Description(K,Id,N).IsEmpty()&&
    Description(K,Id,N).Len()<=115&&*Lane(K,Id,N%3)))return false;
  for(int Build=0;Build<3;++Build){
   FPlan Plan;Plan.Start(K,Id,Read(*P,K,Id),Limit);
   Plan.Set(Recipe((Id+Build+1)%3,Limit));
   P->SessionLocked=true;
   if(!TestFalse(TEXT("protected profile"),Apply(*P,Plan)))return false;
   P->SessionLocked=false;
   if(!TestTrue(TEXT("commit exactly once"),Apply(*P,Plan)&&!Apply(*P,Plan)&&Free(*P,K,Id)==0))return false;
   ++Commits;
   const auto Stats=P->Skills();
   if(!TestTrue(TEXT("build stats bounded"),P->MaxHP()>0&&P->Damage()>0&&P->Cooldown()>.1f&&
     P->Magazine()>0&&P->ReloadTime()>.01f&&P->IntervalFor(P->Equipped)>0&&Stats.Incoming>0&&Stats.Incoming<=1))return false;
   if(K==Plate)for(int Style=0;Style<3;++Style){
    P->FitPlate(Id,Style);
    const auto G=FFluxArmor::Stats(*P);
    if(!TestTrue(TEXT("armor defense and delay caps"),G.Equipped()&&G.Id==Id&&G.Style==Style&&G.Delay>=3.8f&&
      G.Cut<=95&&G.Reserve<50&&G.Cut+G.Reserve>0))return false;
   }
  }
 }
 P=Reload(P);if(!TestNotNull(TEXT("full profile round trip"),P))return false;
 for(int K=0;K<Pages;++K)for(int Id=0;Id<Sizes[K];++Id){
  if(!TestEqual(TEXT("independent builds survive save and load"),Read(*P,K,Id),Recipe(Id%3,10)))return false;
 }

 // Verify every signature has a legal range, ammo state and pair of triggers.
 // The same released shot keeps its bonuses if the player changes a tree.
 int LinkedCount=0,FamilyHits=0;
 for(int G=0;G<Total;++G){
  P->Equip(G);P->WeaponTraining[G]=Recipe(0,10);
  auto Released=P->Offense();
  P->WeaponTraining[G]=0;
  const auto Default=P->Offense();
  auto Removed=Released;Removed.S.LinkBonus=0;
  if(!TestTrue(TEXT("training snapshot"),Released.S.LinkBonus==.22f&&!Default.S.LinkBonus&&
     Released.S.TrainedFamily==1+P->ArtFamily(G)&&!Default.S.TrainedFamily))return false;
  bool Found=false;
  for(float Range:{350.f,800.f,1200.f,1560.f,1999.f,3000.f})for(float Aim:{0.f,1.f})for(float Fraction:{.2f,.51f,.94f}){
   for(int Ammo=0;Ammo<Released.Mag&&!Found;Ammo++){
    bool Linked=false;
    const float Full=Released.HitBonus(true,true,true,Fraction,Aim,Range,Ammo,true,&Linked);
    const float Without=Removed.HitBonus(true,true,true,Fraction,Aim,Range,Ammo,true);
    if(!TestTrue(TEXT("link bonus fires only on a pair"),FMath::IsNearlyEqual(Full-Without,Linked?.22f:0.f,.0001f)))return false;
    if(Linked){Found=true;++LinkedCount;}
   }
  }
  if(!Found){AddError(FString::Printf(TEXT("Signature has no link for %d: %s"),G,P->SignatureName(G)));return false;}
  Removed=Released;Removed.S.TrainedFamily=0;
  for(int Case=0;Case<3;++Case){
   const float Aim=Case==1?0.f:1.f,Range=Case==0?1300.f:Case==1?300.f:2000.f;
   const int Mag=Case==0?0:Released.Mag-1;
   const float A=Released.HitBonus(true,false,false,.65f,Aim,Range,Mag);
   const float B=Removed.HitBonus(true,false,false,.65f,Aim,Range,Mag);
   if(!TestTrue(TEXT("conditional family damage"),FMath::IsNearlyEqual(A-B,P->ArtFamily(G)==Case?.09f:0.f,.0001f)))return false;
   if(A>B)++FamilyHits;
  }
 }
 // The eight spell evolutions affect the intended school only.
 P->Spec=2;P->ClassTraining[2]=0;
 for(int Id=0;Id<8;++Id){
  P->SpellTraining[Id]=0;
  const auto Base=P->Spell(Id);
  const float Adjacent=P->Spell((Id+1)%8).Damage;
  P->SpellTraining[Id]=Recipe(0,10);
  const auto Up=P->Spell(Id);
  const bool Extra=Id==0?Up.Stun>Base.Stun&&Up.Radius>Base.Radius*1.2f:
    Id==1?Up.Damage>Base.Damage*1.3f&&Up.Radius>Base.Radius*1.17f:
    Id==2?Up.Stun>Base.Stun&&Up.Interval<Base.Interval&&FMath::IsNearlyEqual(Up.Duration,Up.Interval*Up.Count):
    Id==3?Up.Duration>Base.Duration+2&&Up.Interval<Base.Interval:
    Id==4?Up.Reach>Base.Reach&&Up.Pull>Base.Pull:
    Id==5?Up.Interval<Base.Interval&&Up.Radius>Base.Radius*1.2f:
    Id==6?Up.Duration>Base.Duration&&Up.Stun>Base.Stun:
    Up.Interval<Base.Interval&&Up.Radius>Base.Radius*1.25f;
  if(!TestTrue(TEXT("evolution by school"),Extra&&Up.Damage>Base.Damage&&Up.Cost>0&&Up.Cooldown>0&&
     FMath::IsNearlyEqual(P->Spell((Id+1)%8).Damage,Adjacent)))return false;
 }
 P->Equip(0);
 FPlan Stale;Stale.Start(Weapon,0,0,10);Stale.Set(Recipe(2,10));
 P->Equip(1);TestFalse(TEXT("no remote edit"),Apply(*P,Stale));
 P->Equip(0);P->GunXP[0]=0;TestFalse(TEXT("budget changed"),Apply(*P,Stale));
 P->ClassTraining={-1,1,65535,Bit(11)};
 P->WeaponTraining.Init(All+1,Total+2);P->WeaponTraining[0]=Recipe(0,10);
 P->OperatorTraining={Bit(12)|Bit(14),All};
 P->ArmorTraining.Reset();P->PlateStock[4]=0;P->SpellTraining={-1,1};
 P=Reload(P);
 if(!TestTrue(TEXT("damaged or missing boards repaired"),P&&P->ClassTraining.Num()==3&&P->ClassTraining[0]==0&&
  P->ClassTraining[1]==1&&P->ClassTraining[2]==0&&P->WeaponTraining.Num()==Total&&Spent(P->WeaponTraining[0])==1&&
  P->WeaponTraining[1]==0&&!P->OperatorTraining[0]&&Spent(P->OperatorTraining[1])<=Limit&&P->ArmorTraining.Num()==10&&
  P->SpellTraining.Num()==8&&P->SpellTraining[1]==1&&P->SpellTraining[0]==0&&P->SpellTraining[7]==0))return false;
 UE_LOG(LogTemp,Display,TEXT("Training profile PASS owners=%d commits=%d linked=%d families=%d legacy=6 modes=3 awakenings=8"),Count,Commits,LinkedCount,FamilyHits);
 const int Expected=3+Crew::Count+Total+UFluxSave::SchoolCount+UndertowPlate::Count;
 return TestTrue(TEXT("Every owner, route, linked pair and weapon family"),Count==Expected&&Commits==3*Expected&&LinkedCount==Total&&FamilyHits==Total);
}
#endif
