#include "Field.h"
#include "Finish.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPassageTest,"Flux.Traverse.Tickets",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPassageTest::RunTest(const FString&)
{
 using namespace PassageBook;
 auto Recover=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(Source,Data))return nullptr;
  auto* Other=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(Other)Other->Normalize();
  return Other;
 };
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=99251;P->JourneyId=1;P->Wave=1;P->Normalize();
 const int Gun=P->Equipped;
 TestFalse(TEXT("Sector 5 gate"),Sign(*P,0,0,Gun));
 P->Wave=5;P->Normalize();
 FPrize Prize;
 int Completed=0;
 for(int Region:{2,1,2,0,0,2,1,1,0}){
  const bool Heroic=Completed>=3;
  const bool Trip=Completed==3||Completed==6;
  P->Level=Heroic?800:1;
  const int Target=Default(Bag(*P),Pin(*P),Region,P->CampaignSeed);
  const int Key=Next(*P,Region);
  if(!TestTrue(TEXT("Single booking"),Sign(*P,Region,Target,Gun)&&!Sign(*P,Region,Target,Gun)))return false;
  auto Tix=Read(*P);
  const int Previous=Wins(*P,Region),PrevGold=Gold(*P,Region);
  if(!TestTrue(TEXT("Valid target and held state"),Tix.Current(*P)&&Tix.Room==1&&Tix.Venue==Key&&Tix.Target==Target&&Tix.Gun==Gun))return false;
  const bool Dead=Completed%2!=0;
  if(Dead){const auto Old=Tix;TestTrue(TEXT("A fall cannot issue a fresh claim"),Fall(*P,Tix)&&!Old.Current(*P));}
  for(int Step=1;Step<3;++Step){
   const auto Old=Tix;
   TestFalse(TEXT("Cannot pay early"),FPassageTravel::Pay(*P,Tix,Prize));
   TestFalse(TEXT("Cannot invent a secret"),Stamp(*P,Tix,5,false,true));
   if(Step==2)TestFalse(TEXT("Difficulty locks after gate"),Stamp(*P,Tix,500,!Heroic,!Heroic));
   if(!TestTrue(TEXT("Checkpoint once"),Stamp(*P,Tix,Step*30944,Heroic,Heroic)&&!Old.Current(*P)))return false;
   P=Recover(P);
   if(!TestTrue(TEXT("Recover exact ticket"),P&&Tix.Current(*P)&&Tix.Room==Step+1&&
      Tix.Hero==int(Heroic)&&bool(Tix.Down)==Dead&&P->Wave==5))return false;
  }
  TestFalse(TEXT("No extra step"),Stamp(*P,Tix,100,false,false));
  auto Forged=Tix;++Forged.Serial;
  TestFalse(TEXT("Reject wrong claim"),FPassageTravel::Pay(*P,Forged,Prize));
  if(Completed==8){P->GunXP[Gun]=MAX_int32-2;P->Alloy=MAX_int32-3;P->Rolls[Gun].Favorite=true;}
  const int Quality=P->Rarity(Gun),XP=P->GunXP[Gun],Money=P->Alloy;
  const auto Offer=Quote(*P,Tix);
  if(!TestTrue(TEXT("Collect exactly once"),FPassageTravel::Pay(*P,Tix,Prize)&&!FPassageTravel::Pay(*P,Tix,Prize)))return false;
  TestTrue(TEXT("Pay shown values and retain weapon"),Prize.Gun==Gun&&P->GunXP[Gun]==XP+Offer.XP&&P->Alloy==Money+Offer.Alloy&&
    P->Rarity(Gun)>=Quality&&P->Owned.Contains(Gun)&&Prize.Grade==Offer.Grade&&Prize.Part==Offer.Part);
  TestTrue(TEXT("Distinct destinations for tour"),Prize.Tour==Trip&&Prize.Clean!=Dead);
  TestTrue(TEXT("Legal grade"),Heroic||Prize.Grade<=6);
  if(Completed==8)TestTrue(TEXT("Integer safe, keep pins"),Prize.XP==2&&Prize.Alloy==3&&P->Rolls[Gun].Favorite);
  P=Recover(P);
  if(!TestTrue(TEXT("Source lock and history persist"),P&&!Held(*P)&&P->Wave==5&&!Tix.Current(*P)&&
   !FPassageTravel::Pay(*P,Tix,Prize)&&Wins(*P,Region)==Previous+1&&Gold(*P,Region)==PrevGold+int(Heroic)&&
    Best(*P,Key)==92832&&P->Rarity(Gun)==Prize.Grade))return false;
  ++Completed;
 }
 TestTrue(TEXT("All cuts visited, three finishes"),P->PassageStamp[0]==7&&P->PassageStamp[1]==7&&P->PassageStamp[2]==7&&
    Triplet(*P)==7&&P->PassageTour==2);
 P->Skins[Gun]=Enamel::End-1;
 P=Recover(P);
 if(!TestTrue(TEXT("Heroic finish survives a normalized restore"),P&&Enamel::Index(P,Gun)==Enamel::End-1))return false;
 TestTrue(TEXT("Next ticket"),Sign(*P,0,Default(Bag(*P),Pin(*P),0,P->CampaignSeed),Gun));
 P->PassageFell=12;P->PassageWins[2]=-4;P->PassageGold[1]=500;P->PassageChain=7;
 P=Recover(P);
 if(!TestTrue(TEXT("Damaged ticket does not pay"),P&&!Held(*P)&&!Gold(*P,1)&&!Wins(*P,2)&&!P->PassageChain))return false;
 for(int ModeId:{0,2}){
  P->JourneyId=ModeId;
  TestTrue(TEXT("No Heroic skin outside Expedition"),Enamel::Index(P,Gun)==0);
  TestFalse(TEXT("Only in PvE"),Sign(*P,0,0,Gun)||Eligible(*P));
 }
 return true;
}
#endif
