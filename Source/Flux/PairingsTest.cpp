#include "Loadout.h"
#include "Progress.h"
#include "InlayHeart.h"
#include "StrongholdRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPairingsRecall,"Flux.Expedition.Pairings.PresetRecall",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPairingsRecall::RunTest(const FString&)
{
 using Rules=FLoadoutRules;
 auto* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->CampaignSeed=758;P->Wave=33;P->TrekPaid=8;
 P->TrekRepair();Filigree::Repair(*P,CrewPairings::Pilots);Rules::Repair(*P);
 if(!TestTrue(TEXT("Eight paid keeps complete the Atelier"),P->InlayBag==Filigree::Full&&
    P->Presets.Num()==4&&P->InlayFits.Num()==CrewPairings::Pilots))return false;
 FString Why;
 const int Gun=P->Equipped,Alloy=P->Alloy;
 for(int H=0;H<CrewPairings::Pilots;++H){
  P->Hero=H;
  const auto Packs=CrewPairings::Read(*P,false,false,-1);
  const auto Boss=CrewPairings::Read(*P,true,false,-1);
  const int First=Packs.Fit.After,Second=Boss.Fit.After;
  if(!TestTrue(TEXT("Both roles are distinct full fits"),First!=Second&&CrewPairings::Tiers(First)==2&&
   CrewPairings::Tiers(Second)==2))return false;
  P->InlayFits[H]=First;
  FFluxPreset A=Rules::Capture(*P,0);
  P->InlayFits[H]=Second;
  FFluxPreset B=Rules::Capture(*P,1);
  FFluxPreset Empty=B,Legacy=B;
  Empty.InlayCode=0;Legacy.InlayCode=INDEX_NONE;
  TestTrue(TEXT("Empty, worn and legacy values remain distinct"),A.InlayCode==First&&B.InlayCode==Second&&
   !Rules::Same(A,B)&&!Rules::Same(A,Empty)&&Rules::Same(A,Legacy));
  const int Other=(H+1)%CrewPairings::Pilots;
  P->Hero=Other;P->InlayFits[Other]=Second;
  const auto* Draft=Rules::Preview(*P,A,Why);
  if(!TestTrue(TEXT("Preview changes only the destination on its copy"),Draft&&Draft->Hero==H&&
     Filigree::Kit(*Draft)==First&&P->Hero==Other&&P->InlayFits[H]==Second))return false;
  if(!TestTrue(TEXT("Recall restores only the saved operator"),Rules::Commit(*P,A,Why)&&
     P->Hero==H&&P->InlayFits[Other]==Second&&Filigree::Kit(*P)==First))return false;
  TestTrue(TEXT("Alternate preset for same operator"),Rules::Commit(*P,B,Why)&&Filigree::Kit(*P)==Second);
  TestTrue(TEXT("Legacy keeps current destination kit"),Rules::Commit(*P,Legacy,Why)&&Filigree::Kit(*P)==Second);
  TestTrue(TEXT("Explicitly empty sockets can be recalled"),Rules::Commit(*P,Empty,Why)&&!Filigree::Kit(*P));
  P->Presets[0]=A;P->Presets[1]=B;P->Presets[2]=Empty;P->Presets[3]=Legacy;
 }
 TestTrue(TEXT("Collection and equipment do not move"),P->InlayBag==Filigree::Full&&P->Alloy==Alloy&&P->Equipped==Gun);
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("Serialize synthetic profile to memory"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Restore synthetic profile"),Q))return false;
 Q->TrekRepair();Filigree::Repair(*Q,CrewPairings::Pilots);Rules::Repair(*Q);
 if(!TestEqual(TEXT("Existing slot count"),Q->Presets.Num(),4))return false;
 for(int I=0;I<4;++I)TestEqual(TEXT("Code retained across in-memory archive"),Q->Presets[I].InlayCode,P->Presets[I].InlayCode);
 const auto Slot=Q->Presets[0];
 if(!TestTrue(TEXT("Restored slot remains applicable"),Rules::Commit(*Q,Slot,Why)))return false;
 const int Missing=Filigree::At(Slot.InlayCode,0);
 Q->InlayBag&=~Filigree::Bit(Missing);
 Q->InlayFits[Slot.Hero]=0;Q->InlayPin=Missing;
 const auto Old=Q->InlayFits;
 TestTrue(TEXT("Missing item rejects the entire proposal"),!Rules::Commit(*Q,Slot,Why)&&Q->InlayFits==Old&&
  Q->InlayPin==Missing&&!Filigree::Has(Q->InlayBag,Missing)&&!Why.IsEmpty());
 auto Bad=Slot;
 for(int Broken:{-2,7,4096,MAX_int32}){
  Bad.InlayCode=Broken;
  TestTrue(TEXT("Malformed fit cannot be applied"),!Rules::Valid(Bad)&&!Rules::Commit(*Q,Bad,Why)&&Q->InlayFits==Old);
 }
 Q->Presets[0]=Bad;Rules::Repair(*Q);
 TestTrue(TEXT("Malformed extra field preserves the occupied slot"),Q->Presets[0].Version==1&&Q->Presets[0].InlayCode==INDEX_NONE);
 for(int Id:{0,2}){
  Q->JourneyId=Id;
  TestTrue(TEXT("No Inlays cross journeys"),Rules::Capture(*Q,0).InlayCode==INDEX_NONE&&!Rules::Commit(*Q,Slot,Why));
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPairingsChoice,"Flux.Expedition.Pairings.Discovery",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPairingsChoice::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->CampaignSeed=758;P->Wave=5;P->TrekPaid=1;P->Level=1000;
 P->TrekRepair();Filigree::Repair(*P,CrewPairings::Pilots);FLoadoutRules::Repair(*P);
 const auto Before=P->Owned;
 const int Pin=P->InlayPin;
 for(int H=0;H<CrewPairings::Pilots;++H)for(int Role=0;Role<2;++Role){
  P->Hero=H;
  const auto Proposal=CrewPairings::Read(*P,Role!=0,true,-1);
  const auto& Fit=Proposal.Fit;
  const int Id=Proposal.Guns.Target;
  if(!TestTrue(TEXT("Every class has a legal suggestion"),Id>=0&&P->CanFind(Id)&&!P->Owned.Contains(Id)&&
   AuroraBook::Zone(Id)<0&&PatternLaw::Hand(P->Gun(Id).Model)==CrewPairings::Deck[H][Role].Hand))return false;
  TestTrue(TEXT("Partial kit uses only earned pieces"),CrewPairings::Available(*P,H,Fit.After)&&Fit.Missing>=0&&
   Filigree::Pin(P->InlayBag,Fit.Missing)==Fit.Missing);
  TestTrue(TEXT("Changing the board preview leaves a matching card alone"),!CrewPairings::Read(*P,Role!=0,true,Id).CanOffer());
  TestTrue(TEXT("Signed view never permits a new offer"),!CrewPairings::Read(*P,Role!=0,false,Id).CanOffer());
 }
 TestTrue(TEXT("Browsing never pays or signs"),P->Owned==Before&&P->InlayPin==Pin&&!Driftbound::Signed(*P));
 const auto Suggestion=CrewPairings::Read(*P,false,true,-1);
 const int Id=Suggestion.Guns.Target;
 if(!TestTrue(TEXT("Original contract accepts the suggested gun"),Driftbound::Book(*P,Driftbound::Collection,Id)))return false;
 TestTrue(TEXT("Signed choice stays locked"),!Driftbound::Book(*P,Driftbound::Temper,P->Equipped)&&P->TrekGun==Id);
 P->Owned.AddUnique(Id);P->Wave=8;
 const int Replacement=Driftbound::Scout(*P);
 int Gain=0,Metal=0;bool New=false;
 TestTrue(TEXT("Early drop uses normal alternate Discovery prize"),Replacement>=0&&P->TrekPay(Gain,Metal,New)==Replacement&&New);
 TestTrue(TEXT("No repeated payout"),P->TrekPay(Gain,Metal,New)==INDEX_NONE);
 return true;
}
#endif
