#include "PetTraits.h"
#include "PetLaurel.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Continuity.h"
#include "Misc/AutomationTest.h"
namespace FieldPet
{
struct FBanks final : FFluxStorage
{
 int Mode=0;
 TArray<uint8> Slots[2];
 int32 Journey()const override{return Mode;}
 EFluxRead Read(int32 Id,TArray<uint8>& Bytes) override
 {
  if(Id<0||Id>1)return EFluxRead::Unreadable;
  Bytes=Slots[Id];
  return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
 }
 bool Write(int32 Id,const TArray<uint8>& Bytes) override
 {
  if(Id<0||Id>1)return false;
  Slots[Id]=Bytes;return true;
 }
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetStore,"Flux.Pets.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetStore::RunTest(const FString&)
{
 using namespace FieldPet;
 for(int Mode=0;Mode<3;Mode++){
  FBanks Bank;Bank.Mode=Mode;
  auto* P=FFluxContinuity::Load(Bank);
  if(!P||P->ReadOnly())return false;
  P->CampaignSeed=757+Mode;
  TestEqual(TEXT("Solo by default"),P->PetSlot,0);
  TestEqual(TEXT("No pet selected"),Credit(*P,true).Gain,0);
  P->PetSlot=959;P->PetXP={-1,MAX_int32,192};P->PetTrees={-1,0,7};
  FieldPet::Repair(*P);
  TestEqual(TEXT("Invalid profiles repaired"),P->PetSlot,0);
  TestEqual(TEXT("Missing rows restored"),P->PetXP.Num(),Count);
  TestEqual(TEXT("XP ceiling"),XP(*P,2),MaxXP);
  TestEqual(TEXT("Missing build zeroed"),Code(*P,4),0);
  P->PetTrees.Reset();P->PetXP.Reset();FieldPet::Repair(*P);
  for(int Id=1;Id<=Count;Id++){
   P->PetSlot=Id;
   for(int I=0;I<152;I++)Credit(*P,I%9==0);
   TestEqual(TEXT("Pet reaches bond cap"),Level(XP(*P,Id)),MaxBond);
   const int B=(Id%3)*Rows;
   const int Fork=B+1+(Id%2);
   int R=0;
   for(int Index:{B,B,Fork,Fork,B+3,B+4})R=Upgrade(R,MaxBond,Index);
   TestEqual(TEXT("Six points in a branch"),Spent(R),6);
   TestEqual(TEXT("Other path is closed"),Upgrade(R,MaxBond,B+3-(Fork-B)),R);
   TestEqual(TEXT("Refund also releases capstone"),Spent(Refund(R,MaxBond,Fork)),4);
   TestEqual(TEXT("Free whole-branch reset"),Refund(R,MaxBond,B,true),0);
   P->PetTrees[Id-1]=R;
   TestTrue(TEXT("Pet checkpoint"),FFluxContinuity::Store(*P,Bank));
   auto* Loaded=FFluxContinuity::Load(Bank);
   if(!Loaded||Loaded->ReadOnly())return false;
   TestEqual(TEXT("Active pet restored"),Loaded->PetSlot,Id);
   TestTrue(TEXT("All trees round trip"),Loaded->PetTrees==P->PetTrees);
   TestTrue(TEXT("All bonds round trip"),Loaded->PetXP==P->PetXP);
   P=Loaded;
  }
  P->PetSlot=0;
  TestTrue(TEXT("Dismiss"),FFluxContinuity::Store(*P,Bank));
  auto* Q=FFluxContinuity::Load(Bank);
  if(!Q)return false;
  TestTrue(TEXT("Release keeps earned skills"),!Q->PetSlot&&Q->PetTrees==P->PetTrees&&Q->PetXP==P->PetXP);
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetChoices,"Flux.Pets.Progression",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetChoices::RunTest(const FString&)
{
 using namespace FieldPet;
 for(int Id=1;Id<=Count;Id++)for(int Tier=1;Tier<=MaxBond;Tier++)for(int Root=0;Root<Nodes;Root+=Rows){
  int Track=Upgrade(0,Tier,Root);
  for(int I:{Root+1,Root,Root+1,Root+3,Root+4,Root+2})Track=Upgrade(Track,Tier,I);
  TestEqual(TEXT("Independent point budget"),Spent(Track),FMath::Min(Tier,6));
  TestEqual(TEXT("Budget replay stable"),Canon(Track,Tier),Track);
  TestEqual(TEXT("Reset by child"),Refund(Track,Tier,Root+3,true),0);
  const FAction Action=Prepare(Id,Track,{});
  TestTrue(TEXT("Bounded release"),Action.Hits()>=1&&Action.Hits()<=4&&Action.Period(Id)>=3.2f);
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetMedals,"Flux.Pets.Medals",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetMedals::RunTest(const FString&)
{
 using namespace PetLaurel;
 int Plans=0,Steps=0,Stored=0,CountedPairs=0;
 for(int Id=1;Id<=FieldPet::Count;++Id){
  for(int Pair=0;Pair<3;++Pair){
   int Last=0;
   for(int Bond=1;Bond<=12;++Bond){
    const int Code=Plan(Id,Pair,Bond);
    if(FieldPet::Spent(Code)!=Bond||(Bond<=6&&FieldPet::Canon(Code,Bond-1)!=Last))return false;
    if(Code!=FieldPet::Canon(Code,Bond)||Route(Code)!=(Bond==12?Pair:-1))return false;
    if(Bond==12&&Route(FieldPet::Refund(Code,12,5*Pair+4))!=-1)return false;
    Last=Code;++Plans;
    for(int Badges:{-1,0,1,7,8,19,20,47,48,99,100,MAX_int32}){
     auto Action=FieldPet::Prepare(Id,Code,{});
     const auto Old=Action;
     const int Used=Apply(Action,Id,Code,Badges);
     const auto& Perk=Gift(Id,Pair);
     const float Bonus=Bond==12?Perk.Step*Tier(Badges):0;
     if(Used!=(Bonus>0?Pair:-1)||!FMath::IsNearlyEqual(Action.Read(Perk.Effect),Old.Read(Perk.Effect)+Bonus))return false;
     if(Bonus>0&&(Description(Id,Pair,Tier(Badges)).IsEmpty()||Action.Period(Id)<3.2f))return false;
     if(Bonus>0&&Perk.Effect==FieldPet::EStat::Duration&&Action.Read(FieldPet::EStat::Mark)<=0)return false;
     ++Steps;
    }
   }
   ++CountedPairs;
  }
 }
 for(int Mode=0;Mode<3;++Mode){
  FieldPet::FBanks Bank;Bank.Mode=Mode;
  auto* P=FFluxContinuity::Load(Bank);
  if(!P||P->ReadOnly())return false;
  P->PetMedals={-5,200};Repair(*P);
  if(P->PetMedals.Num()!=5||Medals(*P,1)!=0||Medals(*P,2)!=100||Medals(*P,3)!=0)return false;
  P->PetMedals.Reset();
  for(int Id=1;Id<=5;Id++){
   P->PetSlot=Id;P->Wave=10+Id;
   if(Award(*P,Id,0)||Award(*P,FieldPet::Pick(Id,1),2))return false;
   if(!Award(*P,Id,1)||Medals(*P,Id)!=1)return false;
   P->EliteRewardWave=P->Wave;
   if(Award(*P,Id,1))return false;
   P->PetMedals[Id-1]=Goals[Id-1];
   P->PetXP[Id-1]=FieldPet::MaxXP;P->PetTrees[Id-1]=Plan(Id,Id%3,12);
   if(!FFluxContinuity::Store(*P,Bank))return false;
   auto* Q=FFluxContinuity::Load(Bank);
   if(!Q||Q->ReadOnly()||Q->PetMedals!=P->PetMedals||Q->PetTrees!=P->PetTrees||Award(*Q,Id,3))return false;
   ++Stored;P=Q;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Pet medals PASS pairs=%d plans=%d steps=%d reloads=%d"),CountedPairs,Plans,Steps,Stored);
 return true;
}
#endif
