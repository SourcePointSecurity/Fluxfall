#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"
#include "Continuity.h"
#include "Finish.h"
#include "Gunplay.h"
#include "Honors.h"
#include "LootUI.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxHighwaterRules,"Flux.Arsenal.Highwater",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxHighwaterRules::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 if(!TestEqual(TEXT("Catalog size"),P->GunCount(),1400))return false;
 TSet<FString> Names,Signs;
 for(int Id=0;Id<P->GunCount();++Id){
  Names.Add(FString(P->Gun(Id).Name).ToLower());
  Signs.Add(FString(P->SignatureName(Id)).ToLower());
 }
 TestEqual(TEXT("Gun names"),Names.Num(),1400);
 TestEqual(TEXT("Unique signatures"),Signs.Num(),1400);
 for(int Id=Highwater::First;Id<Highwater::End;++Id){
  const auto& G=P->Gun(Id);
  const int M=G.Model;
  if(!TestTrue(TEXT("Socket, frame and magazines"),Highwater::ModelFor(Id)==M&&
    FAfterstormRig::Identify(FString(Enamel::Model(M))+TEXT("_frame"))==M&&
    FFluxHandRig::Supports(M)&&Gunplay::Detachable(M)&&P->CanTemper(Id)&&
    P->DamageFor(Id)>0&&P->SpreadFor(Id)>0&&!FString(P->WeaponBehavior(Id)).IsEmpty()))return false;
  for(int Journey=0;Journey<FluxJourney::Count;++Journey){
   P->JourneyId=Journey;P->Level=G.Unlock-1;
   if(G.Unlock>1&&!TestFalse(TEXT("Not awarded early"),P->CanFind(Id)))return false;
   ++P->Level;
   if(!TestTrue(TEXT("Every journey can find it"),P->CanFind(Id)))return false;
  }
  for(int Hz:{30,60,90,120,240}){
   Highwater::FCycle C;
   if(M==Highwater::Gannet){
    for(int I=0;I<Highwater::ForkCost(Id);++I)C.EndShot(Id,1,false,1.f,false);
    if(!TestTrue(TEXT("Arc charged"),C.Plan(Id,.8f).Boost))return false;
    C.EndShot(Id,0,false,1.f,false);
    if(!TestTrue(TEXT("Miss keeps discharge"),C.Primed))return false;
    C.EndShot(Id,1,false,1.f,false);
   }else if(M==Highwater::Killick){
    C.EndShot(Id,1,false,1.f,false);
    if(!TestTrue(TEXT("Anchor marked"),C.Primed&&C.Window>=2.f))return false;
    C.EndShot(Id,1,false,1.f,true);
   }else if(M==Highwater::Snowline){
    const int Charge=FMath::RoundToInt(Hz*Highwater::DrawTime(Id));
    for(int I=0;I<Charge-1;++I)C.Step(Id,1.f/Hz,1.f);
    if(!TestFalse(TEXT("No early charge"),C.Primed))return false;
    C.Step(Id,1.f/Hz,1.f);
    if(!TestTrue(TEXT("Piercing threshold"),C.Plan(Id,1.f).Passes==3))return false;
    C.EndShot(Id,0,false,1.f,false);
   }else{
    const int Enough=Highwater::SalvoCost(Id);
    C.EndShot(Id,Enough-1,false,0,false);
    if(!TestFalse(TEXT("Insufficient pellets"),C.Primed))return false;
    C.EndShot(Id,Enough,false,0,false);
    if(!TestTrue(TEXT("Drum volley"),C.Primed&&C.Plan(Id,0).Rays==9&&C.Plan(Id,0).Cone<.26f))return false;
    C.EndShot(Id,9,false,0,true);
   }
   if(!TestFalse(TEXT("One technique per cycle"),C.Primed))return false;
  }
 }
 TSet<int32> Positions;
 for(int I=0;I<VaultTrail::Cells;++I){
  const int At=VaultTrail::Position(I);
  Positions.Add(At);
  if(!TestTrue(TEXT("All vault rows reversible"),At>=0&&At<VaultTrail::Cells&&
   VaultTrail::Move(VaultTrail::Move(I,0,1),0,-1)==I&&VaultTrail::Move(VaultTrail::Move(I,1,0),-1,0)==I))return false;
 }
 TestEqual(TEXT("Unique cells"),Positions.Num(),174);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxHighwaterMigration,"Flux.Arsenal.HighwaterMigration",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxHighwaterMigration::RunTest(const FString&)
{
 struct FPair final : FFluxStorage
 {
  TArray<uint8> Files[2];
  int Mode=0;
  int32 Journey()const override{return Mode;}
  int32 ProfileIndex()const override{return 9;}
  EFluxRead Read(int32 I,TArray<uint8>& Bytes)override{
   Bytes=Files[I];return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
  }
  bool Write(int32 I,const TArray<uint8>& Bytes)override{Files[I]=Bytes;return true;}
 };
 const auto* Ranks=FindFProperty<FArrayProperty>(UFluxSave::StaticClass(),TEXT("WeaponRanks"));
 if(!TestTrue(TEXT("Saved weapon arts"),Ranks&&Ranks->Inner->IsA<FByteProperty>()))return false;
 for(int Mode=0;Mode<3;++Mode){
  FPair Pair;Pair.Mode=Mode;
  auto* P=FFluxContinuity::Load(Pair);
  P->CampaignSeed=4913;P->Level=1200;
  for(int Id=2;Id<=480;++Id)P->Owned.Add(Id); // one bogus ID beyond a 1.2 profile
  P->GunXP.SetNum(480);P->Rolls.SetNum(480);P->Skins.SetNum(480);Ranks->ContainerPtrToValuePtr<TArray<uint8>>(P)->SetNum(7200);
  P->GunXP[479]=28000;P->Rolls[479].Favorite=true;P->Equipped=479;P->WornHonor=12;
  if(!TestTrue(TEXT("Original shape"),FFluxContinuity::Store(*P,Pair)))return false;
  auto* Q=FFluxContinuity::Load(Pair);
  if(!TestTrue(TEXT("1.2 ownership, awards and equipment"),Q&&!Q->ReadOnly()&&Q->Owned.Num()==480&&
    Q->Equipped==479&&Q->WornHonor==12&&Q->Roll(479).Favorite&&Q->GunXP[479]==28000&&
    !Q->Owned.Contains(480)&&Q->GunXP.Num()==1400&&Q->GunXP[480]==0&&Q->Rolls.Num()==1400&&
    Ranks->ContainerPtrToValuePtr<TArray<uint8>>(Q)->Num()==21000&&Heirloom::Inspect(*Q).CanWear(9)))return false;
  for(int I=0;I<1300&&Q->Owned.Num()<Q->GunCount();++I)Q->RollLoot(I%2==0);
  if(!TestTrue(TEXT("Expand and commit"),Q->Owned.Num()==1400&&Q->Equip(511)&&FFluxContinuity::Store(*Q,Pair)))return false;
  const auto* R=FFluxContinuity::Load(Pair);
  if(!TestTrue(TEXT("All 1400 restored"),R&&R->JourneyId==Mode&&R->ProfileSlot==9&&R->Equipped==511&&
      R->Owned.Num()==1400&&R->WornHonor==12&&R->Roll(479).Favorite&&R->GunXP[479]>=28000))return false;
 }
 return true;
}
#endif
