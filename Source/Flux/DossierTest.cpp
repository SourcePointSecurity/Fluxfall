#include "Dossier.h"
#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "DossierIntel.h"
#include "Tactics.h"
#include "TempestRules.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxDossierTest,"Flux.Battalion.Dossier.Profile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxDossierTest::RunTest(const FString&)
{
 using namespace BattalionBook;
 for(int Type=0;Type<33;++Type){
  const bool Regular=FluxTactics::Profiles[Type].Role!=FluxTactics::ERole::Warden;
  TestTrue(TEXT("Only regulars and specialists"),Regular==(Index(Type)>=0));
 }
 TestTrue(TEXT("Content and slot IDs agree"),Matched()&&Index(-1)<0&&Index(33)<0);
 auto* P=NewObject<UFluxSave>();
 P->Level=72;P->Wave=8;P->CampaignSeed=757;P->Normalize();
 P->Sparks=32;P->Alloy=220;P->GunXP[0]=777;
 const int Named=Index(7),Both=Bit(Named)|Bit(Index(29));
 P->DossierPin=Named+1;P->DossierSeen=Both;
 TestEqual(TEXT("First clear"),FBattleDossier::Credit(*P,Both,true).Advanced,Both);
 TestEqual(TEXT("Duplicate clear on retry"),FBattleDossier::Credit(*P,Mask,true).Advanced,0);
 P->Wave++;
 TestEqual(TEXT("No grant to a guest"),FBattleDossier::Credit(*P,Both,false).Advanced,0);
 TestEqual(TEXT("Guest does not consume a stamp"),P->DossierThrough,8);
 TestEqual(TEXT("Second distinct clear"),FBattleDossier::Credit(*P,Both,true).New,0);
 P->Wave++;
 const auto G=FBattleDossier::Credit(*P,Both,true);
 TestTrue(TEXT("Two simultaneous studies. Only one bonus."),G.Pinned&&G.New==Both&&G.Alloy==20&&G.Sparks==5&&
  P->Sparks==37&&P->Alloy==240&&P->DossierPin==0);
 P->DossierPin=1;P->DossierSeen|=1;
 TArray<uint8> Buffer;
 if(!UGameplayStatics::SaveGameToMemory(P,Buffer))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
 if(!Q)return false;
 Q->Normalize();
 TestTrue(TEXT("Retain all fields and currency across reload"),Q->DossierThrough==10&&Q->DossierStudied==Both&&
  Q->DossierSeen==(Both|1)&&Q->DossierPin==1&&Q->DossierFirst==Both&&Q->DossierSecond==Both&&
  Q->Sparks==37&&Q->Alloy==240&&Q->GunXP[0]==777);
 TestFalse(TEXT("No award after reload"),!!FBattleDossier::Credit(*Q,Mask,true).Advanced);
 Q->Wave++;
 TestFalse(TEXT("Completed species stay complete"),!!FBattleDossier::Credit(*Q,Both,true).New);
 Q->DossierPin=MAX_int32;Q->DossierFirst=-1;Q->DossierSecond=0;Q->DossierStudied=Both|(1<<28);
 Q->DossierThrough=MAX_int32;Q->Normalize();
 TestTrue(TEXT("Repaired without reopening awards"),Q->DossierPin==0&&Q->DossierFirst==Both&&
  Q->DossierSecond==Both&&Q->DossierStudied==Both&&Q->DossierThrough==Q->Wave);
 Q->DossierSecond|=1;Q->Wave++;Q->Sparks=Tempest::SparkLimit-1;Q->Alloy=MAX_int32-4;
 auto C=FBattleDossier::Credit(*Q,1,true);
 TestTrue(TEXT("Actual gains only at storage cap"),C.Alloy==4&&C.Sparks==1&&Q->Sparks==Tempest::SparkLimit&&Q->Alloy==MAX_int32);
 // A tagged SaveGame stream without any recognized dossier tags exercises missing-property defaults.
 // Replace only the unique field prefix in this synthetic in-memory buffer, preserving tag lengths.
 const ANSICHAR Prefix[]="Dossier",Other[]="Dormant";
 int Replaced=0;
 for(int I=0;I+7<=Buffer.Num();I++){
  if(FMemory::Memcmp(Buffer.GetData()+I,Prefix,7))continue;
  FMemory::Memcpy(Buffer.GetData()+I,Other,7);++Replaced;
 }
 if(!TestTrue(TEXT("All six tags were made unknown"),Replaced>=6))return false;
 auto* Old=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
 if(!Old)return false;
 Old->Normalize();
 TestTrue(TEXT("Legacy inventory and XP survive without retroactive credit"),Old->CampaignSeed==757&&Old->GunXP[0]==777&&
  Old->Alloy==240&&Old->Sparks==37&&Old->DossierPin==0&&Old->DossierSeen==0&&Old->DossierThrough==0&&
  Old->DossierStudied==0&&Old->DossierFirst==0&&Old->DossierSecond==0);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxDossierNavigationTest,"Flux.Battalion.Dossier.Navigation",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxDossierNavigationTest::RunTest(const FString&)
{
 using namespace BattalionBook;
 FPage Page;
 for(int I=0;I<Count;++I){
  Page.Open(Bit(I),Count);
  TestEqual(TEXT("Present species first"),Page.Pick(),I);
  int Read=0;
  for(int J=0;J<Count;++J){Read|=Bit(Page.Pick());Page.Move(0,1);}
  TestTrue(TEXT("Full roster and wrap"),Read==Mask&&Page.Pick()==I);
  Page.Move(1,0);Page.Move(-1,0);TestEqual(TEXT("Page roundtrip"),Page.Pick(),I);
 }
 TestTrue(TEXT("Input is mutually exclusive"),Intent(true,false,false,true)==EInput::Back&&
  Intent(false,true,true,true)==EInput::Leave&&Intent(false,false,true,true)==EInput::Browse);
 for(int N=0;N<32;++N)
  TestTrue(TEXT("Only a ready campaign earns"),Campaign(N&1,N&2,N&4,N&8,N&16)==(N==1));
 return true;
}
#endif
