#include "Field.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPlaybill,"Flux.Opaline.Playbill",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPlaybill::RunTest(const FString&)
{
 using namespace Playbill;
 auto Recover=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(Source,Data))return nullptr;
  auto* Other=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(Other)Other->Normalize();
  return Other;
 };
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=99251;P->JourneyId=1;P->Wave=1;P->Normalize();
 FPass Pass,Spare;
 TestFalse(TEXT("Early gate"),Sign(*P,0,0,Pass));
 P->Wave=5;P->Normalize();
 TestFalse(TEXT("Veteran locked"),Sign(*P,0,1,Pass));
 for(int ShowIndex:{1,0,2,0,1,2}){
  const int Hard=Permit(*P)?1:0;
  if(Hard)P->Level=800;
  if(!TestTrue(TEXT("Offer"),Sign(*P,ShowIndex,Hard,Pass)&&!Sign(*P,ShowIndex,Hard,Spare)&&Pass.Matches(*P)))return false;
  FPrize Out;
  const int Keep=Hard?2:0;
  const auto Picks=P->OperaPicks;
  const int Id=Picks[Keep];
  if(!TestTrue(TEXT("Offers visible and legal"),Picks.Num()==3&&Picks[2]==P->Equipped&&Eligible(*P,Picks[0])&&Eligible(*P,Picks[1])))return false;
  const int Before=Clears(*P,ShowIndex+Hard*3);
  const int Wave=P->Wave;
  for(int Act=0;Act<4;++Act){
   const auto Old=Pass;
   TestFalse(TEXT("No early reward"),FOperaTravel::Pay(*P,Old,Keep,Out));
   TestFalse(TEXT("No future pearls"),Collect(*P,Old,Act+1));
   TestTrue(TEXT("Save one pearl per act"),Collect(*P,Old,Act)&&!Collect(*P,Old,Act));
   if(!TestTrue(TEXT("Bank once"),Bank(*P,Pass,Hard?10.f:999.f)&&!Old.Matches(*P)))return false;
   P=Recover(P);
   if(!TestTrue(TEXT("Rehydrate exact act and offers"),P&&Pass.Matches(*P)&&P->OperaPicks==Picks&&FOperaTravel::Checkpoint(*P)==Act+1&&
       !FOperaTravel::Pay(*P,Old,Keep,Out)))return false;
  }
  TestFalse(TEXT("Exit is not an act"),Bank(*P,Pass,2.f));
  TestTrue(TEXT("Saved chest"),P->OperaFound==15&&P->OperaFast==(Hard?15:0));
  const auto Saved=Pass;
  Spare=Pass;++Spare.Seed;
  TestFalse(TEXT("Different profile"),FOperaTravel::Pay(*P,Spare,Keep,Out));
  const int Family=P->Gun(Id).Model;
  const int OldProof=P->OperaProof[Family],Gear=P->Rarity(Id);
  if(Hard){P->GunXP[Id]=MAX_int32-1;P->Alloy=MAX_int32-3;P->Rolls[Id].Favorite=true;}
  const int XP=P->GunXP[Id],Alloy=P->Alloy;
  const FPrize Quote=Preview(*P,Pass,Keep);
  if(!TestTrue(TEXT("Single withdrawal"),FOperaTravel::Pay(*P,Pass,Keep,Out)&&!FOperaTravel::Pay(*P,Saved,Keep,Out)))return false;
  TestTrue(TEXT("Exact paid score and insight"),Out.Score==Quote.Score&&Out.Id==Id&&Out.Grade>=Gear&&
   Out.Rank==(Hard?3:2)&&P->OperaProof[Family]==OldProof+Out.Prints&&P->OperaProof[Family]<=3);
  TestTrue(TEXT("Totals"),P->Alloy==Alloy+Out.Alloy&&P->GunXP[Id]==XP+Out.XP&&P->Wave==Wave&&P->Owned.Contains(Id));
  if(Hard)TestTrue(TEXT("Veteran at cap"),Out.Grade==11&&Out.Alloy==3&&Out.XP==1&&P->Rolls[Id].Favorite);
  else TestTrue(TEXT("Early grade cap"),Out.Grade<=6);
  P=Recover(P);
  if(!TestTrue(TEXT("History and ownership saved"),P&&P->Owned.Contains(Id)&&P->Rarity(Id)==Out.Grade&&!Held(*P)&&
   P->OperaProof[Family]==OldProof+Out.Prints&&Clears(*P,ShowIndex+Hard*3)==Before+1&&
   Best(*P,ShowIndex+Hard*3)>=Out.Score&&!FOperaTravel::Pay(*P,Saved,Keep,Out)))return false;
 }
 TestTrue(TEXT("Fresh bill"),Sign(*P,0,1,Pass));
 P->OperaFound=512;P->OperaWins[0]=-1;P->OperaBest[0]=MAX_int32;
 P->OperaProof[0]=MAX_int32;
 P=Recover(P);
 if(!TestTrue(TEXT("Invalid papers void"),P&&!Held(*P)&&P->OperaPicks.IsEmpty()&&!P->OperaProof[0]&&!P->OperaBest[0]))return false;
 for(int ModeId:{0,2}){
  P->JourneyId=ModeId;
  TestFalse(TEXT("Campaign and Swarm cannot redeem"),Sign(*P,1,0,Pass)||FOperaTravel::Unlocked(*P));
 }
 return true;
}
#endif
