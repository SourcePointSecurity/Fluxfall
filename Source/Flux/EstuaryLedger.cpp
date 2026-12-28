#include "Field.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEstuaryLedger,"Flux.Estuary.Ledger",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxEstuaryLedger::RunTest(const FString&)
{
 using namespace EstuaryBook;
 auto Recover=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(Source,Data))return nullptr;
  auto* Other=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(Other)Other->Normalize();
  return Other;
 };
 // Cover every paid mask at the first level and later unlock bands.
 // A saved chest may predate a change of level, weapon or collection.
 auto* Probe=NewObject<UFluxSave>();
 Probe->CampaignSeed=757;Probe->JourneyId=1;Probe->Wave=1;Probe->Normalize();
 Probe->Owned={0,1};Probe->Equipped=0;
 for(int Level:{1,5,60,500,900}){
  Probe->Level=Level;
  if(Level==900)for(int K=0;K<Probe->GunCount();++K)Probe->Owned.AddUnique(K);
  for(int K=0;K<4;++K)for(int Mask=0;Mask<8;++Mask){
   Probe->CampaignSeed=757+K;Probe->EstuaryCycle=1+K;Probe->EstuaryPaid=Mask;
   const auto Set=Choose(*Probe);
   for(int I=0;I<3;++I){
    if(Mask&Bit(I)){
     if(!TestEqual(TEXT("Claimed ward excluded"),Set.Id[I],-1))return false;
     continue;
    }
    const int Id=Set.Id[I];
    if(!TestTrue(TEXT("Legal distinct choices"),Id>=0&&Probe->CanFind(Id)&&Id!=Set.Id[(I+1)%3]&&Id!=Set.Id[(I+2)%3]))return false;
    const auto Order=Enter(*Probe,I);
    if(!TestTrue(TEXT("Preview and contract agree"),Order.Id==Id&&Order.Match(*Probe)))return false;
    if(!TestTrue(TEXT("Reserve a pending prize"),Lock(*Probe,Order,true)))return false;
    const int Former=Probe->Equipped;Probe->Equipped=1;
    const auto Locked=Choose(*Probe);
    Probe->Equipped=Former;
    if(!TestTrue(TEXT("Saved prize stays fixed and unique"),Locked.Id[I]==Id&&Id!=Locked.Id[(I+1)%3]&&Id!=Locked.Id[(I+2)%3]))return false;
    Close(*Probe);
   }
  }
 }
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=12735;P->JourneyId=1;P->Wave=1;P->Normalize();
 const int First=P->Owned.Num();
 for(int I:{1,2,0}){
  FAward Out;
  const auto Ticket=Enter(*P,I);
  if(!TestTrue(TEXT("Area offer from eligible collection"),Ticket.Match(*P)&&P->CanFind(Ticket.Id)))return false;
  const int Id=Ticket.Id;
  TestFalse(TEXT("No advance payment"),FEstuaryTravel::Pay(*P,Ticket,Out));
  TestTrue(TEXT("Overlook"),Find(*P,I,true)&&!Find(*P,I,true));
  TestTrue(TEXT("Specimens"),Find(*P,2*I,false)&&Find(*P,2*I+1,false)&&Album(*P,I));
  if(!TestTrue(TEXT("Heroic chest earned"),Lock(*P,Ticket,true)))return false;
  TestFalse(TEXT("No second reservation"),Lock(*P,Ticket,false));
  const int Held=P->GunXP[Id],Metal=P->Alloy;
  P=Recover(P);
  if(!TestTrue(TEXT("Current save restores exact case"),P&&Ticket.Cash(*P)&&P->EstuaryPlus==1&&Album(*P,I)))return false;
  if(!TestTrue(TEXT("One payment"),FEstuaryTravel::Pay(*P,Ticket,Out)))return false;
  TestTrue(TEXT("Early ceiling"),Out.Gun==Id&&P->Owned.Contains(Id)&&P->Rarity(Id)<=5&&Out.Hard&&Out.Special);
  TestEqual(TEXT("Weapon gain"),P->GunXP[Id],Held+Out.WeaponXP);
  TestEqual(TEXT("Metal gain"),P->Alloy,Metal+Out.Alloy);
  TestFalse(TEXT("Duplicate receipt"),FEstuaryTravel::Pay(*P,Ticket,Out));
  P=Recover(P);
  if(!TestTrue(TEXT("Owned through reload"),P&&P->Owned.Contains(Id)&&P->Rarity(Id)==Out.Grade&&Victories(*P,I)==1&&
     Heroic(*P,I)==1&&!Ready(*P)&&!Enter(*P,I).Match(*P)))return false;
  TestEqual(TEXT("Junction still available"),P->Wave,1);
 }
 TestTrue(TEXT("Complete circuit"),P->EstuaryGold==7&&P->EstuaryPaid==7&&P->Owned.Num()>=First);
 TestTrue(TEXT("Reopen"),Fresh(*P)&&!Fresh(*P)&&P->EstuaryCycle==2&&P->EstuaryFinds==63&&P->EstuaryViews==7);
 P->Level=900;
 // Finish with an existing specialist weapon and preserve its tuning.
 for(int I=0;I<3;++I){
  FAward Out;
  const auto T=Enter(*P,I);
  if(!TestTrue(TEXT("New offers"),T.Match(*P)))return false;
  P->Owned.AddUnique(T.Id);P->Rolls[T.Id].Favorite=true;P->Rolls[T.Id].TemperHits=381;
  P->GunXP[T.Id]=MAX_int32-1;
  if(!TestTrue(TEXT("Capped XP"),Lock(*P,T,true)&&FEstuaryTravel::Pay(*P,T,Out)))return false;
  TestTrue(TEXT("Tuning retained"),P->GunXP[T.Id]==MAX_int32&&Out.WeaponXP==1&&Out.Owned&&
   P->Rolls[T.Id].Favorite&&P->Rolls[T.Id].TemperHits==381);
  if(I==2)TestTrue(TEXT("Triple Heroic with surveys"),Out.Complete&&Out.Grade==11);
 }
 Fresh(*P);
 P->EstuaryPaid=0;P->EstuaryGold=6;P->EstuaryFinds=64;P->EstuaryViews=-1;
 P->EstuaryParcel=MIN_int32;P->EstuaryGun=2;P->EstuaryPlus=1;
 P=Recover(P);
 if(!TestTrue(TEXT("Corrupt fields cannot grant loot"),P&&!P->EstuaryParcel&&P->EstuaryGun==-1&&
     !P->EstuaryGold&&!P->EstuaryFinds&&!P->EstuaryViews))return false;
 FTicket Bad=Enter(*P,2);Bad.Seed++;
 TestFalse(TEXT("Different save"),Lock(*P,Bad,true));
 for(int I:{0,2}){
  P->JourneyId=I;
  TestFalse(TEXT("No alternate mode access"),Enter(*P,0).Match(*P)||Fresh(*P)||Find(*P,2,false));
 }
 return true;
}
#endif
