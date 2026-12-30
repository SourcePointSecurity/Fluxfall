#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConfluenceLedgerTest,"Flux.Confluence.Banking",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FConfluenceLedgerTest::RunTest(const FString&)
{
 namespace CF=Confluence;
 using Change=CF::EChange;
 auto Copy=[](UFluxSave* Source,bool Legacy=false)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Source,Bytes))return nullptr;
  if(Legacy){
   const char Name[]="ConfluenceBook";
   bool Found=false;
   for(int I=0;I+int(sizeof(Name))<=Bytes.Num();++I){
    if(FMemory::Memcmp(Bytes.GetData()+I,Name,sizeof(Name))==0){
     Bytes[I]='X';Found=true;break;
    }
   }
   if(!Found)return nullptr;
  }
  UFluxSave* Loaded=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Loaded)Loaded->Normalize();
  return Loaded;
 };
 auto* P=NewObject<UFluxSave>();
 P->Wave=5;P->Level=24;P->TrekPaid=1;P->CampaignSeed=7;
 for(int Mode:{0,2}){
  P->JourneyId=Mode;CF::Repair(*P);
  TestTrue(TEXT("Other profiles untouched"),P->ConfluenceBook.IsEmpty()&&!CF::Preview(*P).Live);
 }
 P->JourneyId=1;
 P->Wave=1;CF::Repair(*P);
 TestTrue(TEXT("No incentive before sector five"),!CF::Preview(*P).Live&&P->ConfluenceBook.IsEmpty());
 P->Wave=5;P->Equipped=0;P->Owned={0,1};
 P->RedoubtMedals={12,0,0,0,0,0};P->GunXP[0]=222;P->Alloy=39;
 P->Normalize();
 P=Copy(P,true);
 if(!TestTrue(TEXT("Legacy receipt history sets a baseline without retrospective prizes"),
   P&&CF::Preview(*P).Round==0&&CF::Preview(*P).Marked==-1&&P->GunXP[0]==222&&P->Alloy==39&&
   CF::Page::Sound(*P)&&P->ConfluenceBook[CF::Page::At+CF::Battery]==12))return false;
 const auto Slate=CF::Preview(*P).Offer;
 if(!TestTrue(TEXT("Eligible receiving pair"),Slate.Has(CF::Battery)&&Slate.Has(CF::Wardrobe)&&!Slate.Has(CF::Peak)))return false;
 auto Frozen=CF::Observe(*P,CF::Battery);
 TestTrue(TEXT("No paid event, no credit"),Frozen.Finish(*P)==Change::None);
 RedoubtBank::FPass Ticket;
 if(!TestTrue(TEXT("Open long defense"),RedoubtBank::Sign(*P,0,18,0,Ticket)))return false;
 for(int N=1;N<=18;++N){
  const auto Since=CF::Observe(*P,CF::Battery);
  Ticket=RedoubtBank::Read(*P);
  RedoubtBank::FPrize Prize;
  if(!TestTrue(TEXT("Real bank succeeds"),RedoubtBank::Bank(*P,Ticket,94,false,Prize)))return false;
  TestTrue(TEXT("Only the first banked boss counts"),Since.Finish(*P)==(N==6?Change::Mark:Change::None));
  TestTrue(TEXT("Repeat attempts cannot count"),Since.Finish(*P)==Change::None&&!RedoubtBank::Bank(*P,Ticket,94,false,Prize));
  if(N==6){
   P=Copy(P);
   if(!TestTrue(TEXT("First stamp persists with unchanged target"),P&&CF::Preview(*P).Marked==CF::Battery&&CF::Preview(*P).Target==0))return false;
   P->Equipped=1;
  }
 }
 const int Initial=P->GunXP[0];
 const auto Partial=P->ConfluenceBook;
 for(int I=0;I<Partial.Num();++I){
  P->ConfluenceBook=Partial;
  P->ConfluenceBook[I]^=1;
  CF::Repair(*P);
  TestTrue(TEXT("Malformed page never creates credit or a reward"),CF::Preview(*P).Marked==-1&&P->GunXP[0]==Initial);
 }
 P->ConfluenceBook=Partial;
 P->Wave=13;P->TrekPaid=3;P->TrekRepair();
 TestTrue(TEXT("Opening Summits does not replace a pending slate"),CF::Preview(*P).Offer.Has(CF::Wardrobe)&&CF::Preview(*P).Target==0);
 if(!TestTrue(TEXT("Reserve a passage"),PassageBook::Sign(*P,1,6,1)))return false;
 auto Order=PassageBook::Read(*P);
 if(!TestTrue(TEXT("Clear both rooms"),PassageBook::Stamp(*P,Order,5200,false,false)&&PassageBook::Stamp(*P,Order,6100,false,false)))return false;
 auto& R=P->Rolls[0];
 R.Quality=6;R.Primary=1;R.Secondary=2;R.FirstValue=12;R.SecondValue=Sounding::Cap(6,P->Level);
 const int B=R.SecondValue;
 const auto Pair=CF::Observe(*P,CF::Wardrobe);
 PassageBook::FPrize Reward;
 if(!TestTrue(TEXT("Pay the regular Passage first"),FPassageTravel::Pay(*P,Order,Reward)))return false;
 const int Metal=P->Alloy;
 TestTrue(TEXT("Exact one-time bonus to original gun"),Pair.Finish(*P)==Change::Prize&&P->Equipped==1&&
  P->GunXP[0]==Initial+400&&R.FirstValue==13&&R.SecondValue==B&&P->Alloy==Metal+45&&
  CF::Preview(*P).Round==1&&CF::Preview(*P).Marked==-1);
 const auto* Receipt=P->Findings.At(0);
 TestTrue(TEXT("Honest separate vault receipt"),Receipt&&Receipt->Source==VaultTrail::ESource::Confluence&&
  Receipt->Id==0&&Receipt->XP==400&&Receipt->Alloy==45&&Receipt->NextA==13&&Receipt->NextB==B);
 P=Copy(P);
 if(!TestTrue(TEXT("Durable last award and fresh slate"),P&&CF::Preview(*P).Last.ID==0&&CF::Preview(*P).Last.XP==400&&
   CF::Preview(*P).Last.Metal==45&&CF::Preview(*P).Last.A==1&&CF::Preview(*P).Last.B==0&&
   Pair.Finish(*P)==Change::None&&Frozen.Finish(*P)==Change::None&&!FPassageTravel::Pay(*P,Order,Reward)&&
   P->GunXP[0]==Initial+400&&P->Alloy==Metal+45))return false;
 P->GunXP[0]=MAX_int32-8;P->Alloy=MAX_int32-1;
 const auto Cap=CF::Quote(*P,0);
 TestTrue(TEXT("Storage saturation is bounded"),Cap.XP==8&&Cap.Metal==1);
 P->Owned.Reset();
 TestTrue(TEXT("Unknown ID and empty inventory are safe"),CF::Quote(*P,1120).ID<0&&CF::Quote(*P,-1).ID<0&&!CF::Preview(*P).Live);
 // Prove the remaining five live settlement functions advance exactly
 // one qualifying counter on success. No stamps for entry or room progress.
 for(const int K:{int(CF::Vault),int(CF::Basin),int(CF::Peak),int(CF::Beacon),int(CF::Opera)}){
  UFluxSave* Q=NewObject<UFluxSave>();
  int Seed=1;
  while(Seed<=200&&!CF::Deal(Seed,0,true).Has(K))++Seed;
  Q->JourneyId=1;Q->Wave=13;Q->TrekPaid=3;Q->CampaignSeed=Seed;Q->Level=24;
  Q->Owned={0,1};Q->Equipped=0;Q->Normalize();
  const auto Proof=CF::Observe(*Q,K);
  bool Paid=false;
  if(K==CF::Vault){
   FDungeonTrail::FVisit Route;
   for(int I=0;I<3;++I){
    if(!FDungeonTrail::Book(*Q,0,0,Route))return false;
    auto& Room=Q->DungeonStops[0];
    for(int J=0;J<AuroraRoute::Slots(I);++J)if(!Route.Mark(Room,Route.Need(Room)))return false;
    for(int J=0;J<(I==2?1:2);++J)if(!Route.Defeat(Room,J,AuroraRoute::Target(0,I,J)))return false;
    if(I<2&&!Route.Advance(Room,0,Seed))return false;
    if(Proof.Finish(*Q)!=Change::None)return false;
   }
   Paid=FDungeonTrail::Claim(*Q,Route)==AuroraBook::Weapon(0);
  }else if(K==CF::Basin){
   auto Route=EstuaryBook::Enter(*Q,0);
   EstuaryBook::FAward Out;
   Paid=EstuaryBook::Lock(*Q,Route,false)&&Proof.Finish(*Q)==Change::None&&FEstuaryTravel::Pay(*Q,Route,Out);
  }else if(K==CF::Peak){
   SummitRules::FPrize Out;
   if(!TestTrue(TEXT("Wrong Summit weapon family earns no stamp"),
      !SummitRules::Open(*Q,0,0,0)&&Proof.Finish(*Q)==Change::None))return false;
   if(!TestTrue(TEXT("Open a precision order at the first Summit"),
      SummitRules::Open(*Q,0,0,1)&&Proof.Finish(*Q)==Change::None))return false;
   Paid=FSummit::Settle(*Q,SummitRules::Read(*Q),3,Out);
  }else if(K==CF::Beacon){
   BeaconBook::FTicket Route;BeaconBook::FReceipt Out;
   if(!BeaconBook::Reserve(*Q,0,0,Route))return false;
   for(int I=0;I<3;++I)if(!BeaconBook::Advance(*Q,Route)||Proof.Finish(*Q)!=Change::None)return false;
   Paid=FLightkeeper::Pay(*Q,Route,Out);
  }else{
   Playbill::FPass Route;Playbill::FPrize Out;
   if(!Playbill::Sign(*Q,0,0,Route))return false;
   for(int I=0;I<4;++I)if(!Playbill::Bank(*Q,Route,50.f)||Proof.Finish(*Q)!=Change::None)return false;
   Paid=FOperaTravel::Pay(*Q,Route,1,Out);
  }
  if(!TestTrue(FString::Printf(TEXT("Accepted category %d produces one stamp"),K),
   Paid&&Proof.Finish(*Q)==Change::Mark&&Proof.Finish(*Q)==Change::None&&CF::Preview(*Q).Marked==K))return false;
  Q=Copy(Q);
  if(!TestTrue(TEXT("Banked category survives tagged load"),Q&&CF::Preview(*Q).Marked==K))return false;
 }
 return true;
}
#endif
