#include "Progress.h"
#include "WeaponPatterns.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPatternLedger,"Flux.Palimpsest.Patterns",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxPatternLedger::RunTest(const FString&)
{
 using namespace PatternLaw;
 auto Load=[](UFluxSave* Src){
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Src,Bytes))return static_cast<UFluxSave*>(nullptr);
  auto* Dst=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Dst)Dst->Normalize();
  return Dst;
 };
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->JourneyId=1;P->Normalize();
 TestTrue(TEXT("Old profile has no active modifications"),P->PatternCuts.IsEmpty()&&Worn(*P,0)==0);
 TestTrue(TEXT("Each starter family can immediately choose its first recipe"),Study(*P,0).Total()==1&&Study(*P,1).Total()==1);
 TestTrue(TEXT("No discovery from the bench"),!Print(*P,2,1)&&!Print(*P,407,1)&&!Print(*P,-1,1)&&!Print(*P,P->GunCount(),1));
 TestTrue(TEXT("Locks and invalid choices are inert"),!Print(*P,0,2)&&!Print(*P,0,-1)&&!Print(*P,0,4)&&P->PatternCuts.IsEmpty());
 P->SessionLocked=true;
 TestFalse(TEXT("Protected legacy profile"),Print(*P,0,1));
 P->SessionLocked=false;
 P->Owned.Add(7);
 P->Equipped=7;
 P->AwardMastery(79);TestEqual(TEXT("One below first MK"),Study(*P,0).Total(),2);
 P->AwardMastery(1);TestEqual(TEXT("Shared rifle MK"),Study(*P,0).Total(),3);
 P->TrekPaid=999;
 TestFalse(TEXT("Invalid future keeps ignored"),Print(*P,0,2));
 P->Wave=4;
 TestTrue(TEXT("Actual fourth-room payout can unlock Catch"),Print(*P,0,2)&&!Print(*P,0,2));
 P->Wave=9;P->TrekPaid=2;
 P->DungeonReceipts[0]=99;
 TestEqual(TEXT("Bad receipt with no gun"),Study(*P,0).Total(),5);
 P->DungeonReceipts[0]=0;
 TestEqual(TEXT("Actual dungeon payment"),P->DungeonPay(0,1,false),407);
 TestTrue(TEXT("First payment helps every family"),Study(*P,0).Total()==6&&Print(*P,407,1));
 TestTrue(TEXT("Repeat pays no extra research or reroll"),P->DungeonPay(0,2,true)==407&&Worn(*P,407)==1&&Study(*P,0).Total()==6);
 TestTrue(TEXT("Still locked on one missing MK"),!Print(*P,0,3));
 P->AwardMastery(220);
 TestTrue(TEXT("Earn eighth point on sibling rifle"),Study(*P,0).Total()==8&&Print(*P,0,3)&&Print(*P,7,1));
 P->Rolls[7].Favorite=true;
 const auto XP=P->GunXP;
 const auto List=P->Owned;
 const auto Receipts=P->DungeonReceipts;
 const auto Roll=P->Roll(407);
 const int Coins=P->Alloy;
 for(int I=0;I<64;++I){
  if(!Print(*P,0,I%4))return false;
 }
 TestTrue(TEXT("No value, XP, loot or receipt minted"),Coins==P->Alloy&&XP==P->GunXP&&List==P->Owned&&Receipts==P->DungeonReceipts);
 TestTrue(TEXT("Armory preserved"),P->Equipped==7&&P->Roll(7).Favorite&&Worn(*P,7)==1&&P->Roll(407).Primary==Roll.Primary&&
  P->Roll(407).FirstValue==Roll.FirstValue&&P->Roll(407).Secondary==Roll.Secondary&&P->Roll(407).SecondValue==Roll.SecondValue);
 auto* Copy=Load(P);
 if(!TestNotNull(TEXT("In-memory save"),Copy))return false;
 TestTrue(TEXT("Independent patterns survive a real GVAS roundtrip"),Worn(*Copy,0)==3&&Worn(*Copy,7)==1&&Worn(*Copy,407)==1);
 Copy->PatternCuts.Add(255);
 Copy->PatternCuts[1]=3;Copy->PatternCuts[2]=1;Copy->PatternCuts[7]=255;
 Copy->Normalize();
 TestTrue(TEXT("Repair preserves valid items and clears unowned, unearned, invalid and excess data"),
  Copy->PatternCuts.Num()==P->GunCount()&&Copy->PatternCuts[1]==0&&Copy->PatternCuts[2]==0&&Copy->PatternCuts[7]==0&&Worn(*Copy,0)==3);
 Copy->PatternCuts.SetNum(1);Copy->Normalize();
 const auto Clean=Copy->PatternCuts;Copy->Normalize();
 TestTrue(TEXT("Missing tail and repeat migration"),Copy->PatternCuts==Clean&&Worn(*Copy,0)==3&&Worn(*Copy,407)==0);
 for(int Mode:{0,2}){
  Copy->JourneyId=Mode;Copy->Normalize();
  TestTrue(TEXT("Other modes do not use or mutate these bytes"),Worn(*Copy,0)==0&&!Print(*Copy,0,1)&&Copy->PatternCuts==Clean);
 }
 bool Supported=true;
 for(int Id=0;Id<P->GunCount();++Id){
  P->Owned.AddUnique(Id);P->GunXP[Id]=MAX_int32;
  const int Kind=Hand(P->Gun(Id).Model);
  Supported&=Study(*P,Id).Available()==3&&Capacity(Kind)>=3;
  for(int Die=1;Die<=3;++Die){
   FPress Charge;Charge.Bind(Id,Die,P->Gun(Id).Model);
   const auto Ticket=Charge.Ticket();
   bool Loaded=false;
   for(int S=0;S<Capacity(Kind)&&!Loaded;++S){
    bool Used=false;
    Loaded=Charge.Hit(Ticket,Id,Used,S>0,1,1300,true,true,true);
    const int Before=Charge.Charge;
    Supported&=Used&&!Charge.Hit(Ticket,Id,Used,true,1,0,true,true,true)&&Charge.Charge==Before;
   }
   Charge.Step(.5f);Charge.Bind(Id,Die,P->Gun(Id).Model);
   Supported&=Loaded&&Charge.Lock==7.5f&&!Charge.Ticket()&&!Charge.Pending&&Charge.Active==0;
   Charge.Step(8.f);
   bool Used=false;
   Supported&=!Charge.Hit(Ticket,Id,Used,true,1,60,true,true,true)&&!Used&&Charge.Ticket()!=0;
  }
 }
 TestTrue(TEXT("Full catalog, pellet fanout, shared timer, stale shots and at-cap profiles"),Supported);
 return true;
}
#endif
