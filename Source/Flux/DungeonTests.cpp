#include "DungeonTrail.h"
#include "Progress.h"
#include "AuroraBook.h"
#include "SummitRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAuroraPassageTest,"Flux.Aurora.Checkpoints",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAuroraPassageTest::RunTest(const FString&)
{
 using D=FDungeonTrail;
 using V=AuroraRoute::FVisit;
 auto Restore=[](UFluxSave* P)->UFluxSave*{
  TArray<uint8> Buffer;
  if(!UGameplayStatics::SaveGameToMemory(P,Buffer))return nullptr;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
  if(Copy){Copy->Normalize();FDungeonTrail::Repair(*Copy);}
  return Copy;
 };
 auto* Save=NewObject<UFluxSave>();
 Save->CampaignSeed=9947;Save->Wave=1;
 V Ticket;
 for(int Other:{0,2}){
  Save->JourneyId=Other;
  TestFalse(TEXT("other profiles may not opt in"),D::Book(*Save,0,0,Ticket));
  TestEqual(TEXT("other profiles get no chamber record"),Save->DungeonStops.Num(),0);
 }
 Save->JourneyId=1;
 for(int Id=0;Id<Save->GunCount();++Id){
  float Old=0.f;
  for(int Level=1;Level<=121;++Level){
   const float Power=AuroraBook::Attunement(1,Id,Level);
   if(Power<Old||Power>1.f||(Level>=120&&Power!=1.f)||(AuroraBook::Zone(Id)<0&&Power!=1.f)||
      AuroraBook::Attunement(0,Id,Level)!=1.f||AuroraBook::Attunement(2,Id,Level)!=1.f)
    return TestTrue(TEXT("signature scaling must be monotone and limited to Expedition"),false);
   Old=Power;
  }
 }
 TestFalse(TEXT("third locked at start"),D::Book(*Save,2,0,Ticket));
 TestFalse(TEXT("veteran locked at start"),D::Book(*Save,0,1,Ticket));
 TestFalse(TEXT("invalid station"),D::Book(*Save,3,0,Ticket));
 TestFalse(TEXT("invalid grade"),D::Book(*Save,0,-1,Ticket));
 if(!TestTrue(TEXT("first dungeon opens immediately"),D::Book(*Save,0,0,Ticket)))return false;
 TestEqual(TEXT("no early claim"),D::Claim(*Save,Ticket),INDEX_NONE);
 Save->Wave=9;
 for(int Zone=0;Zone<3;Zone++){
  if(!D::Book(*Save,Zone,0,Ticket))return false;
  auto& R=Save->DungeonStops[Zone];
  TestTrue(TEXT("single cache"),Ticket.Secret(R));
  TestFalse(TEXT("same chamber second cache"),Ticket.Secret(R));
  TestTrue(TEXT("station"),Ticket.Mark(R,Ticket.Need(R)));
  TestFalse(TEXT("missing guard keys"),Ticket.Advance(R,0,Save->CampaignSeed));
  TestTrue(TEXT("first key"),Ticket.Defeat(R,0,AuroraRoute::Target(Zone,0,0)));
  TestTrue(TEXT("both keys"),Ticket.Defeat(R,1,AuroraRoute::Target(Zone,0,1)));
  TestTrue(TEXT("second room"),Ticket.Advance(R,0,Save->CampaignSeed));
  TestFalse(TEXT("duplicate crossing"),Ticket.Advance(R,0,Save->CampaignSeed));
  R.Falls=Zone+1;
 }
 auto* P=Restore(Save);
 if(!TestNotNull(TEXT("GVAS round trip"),P))return false;
 for(int Zone=0;Zone<3;Zone++){
  const auto* Current=D::Checkpoint(*P,Zone);
  if(!TestNotNull(TEXT("independent resume"),Current))return false;
  TestTrue(TEXT("durable room, cabinet and death count"),Current->Chamber==1&&Current->Cabinets==1&&Current->Falls==Zone+1);
 }
 const int Wave=P->Wave,Elite=P->EliteRewardWave,Mask=P->CacheMask,Kills=P->BossKills;
 for(int Round=0;Round<3;++Round)for(int Zone=0;Zone<3;++Zone){
  const int Grade=Round==1&&Zone!=1?1:0;
  if(!D::Book(*P,Zone,Grade,Ticket))return false;
  if(Round==1&&Zone==2){
   TestTrue(TEXT("step down and keep room"),D::Reroute(*P,Zone));
   TestFalse(TEXT("grade change voids old ticket"),Ticket.Match(P->DungeonStops[Zone],D::Wins(*P,Zone),P->CampaignSeed));
   TestFalse(TEXT("no step back up"),D::Book(*P,Zone,1,Ticket));
   if(!D::Book(*P,Zone,0,Ticket))return false;
  }
  for(int I=Ticket.Room;I<=2;++I){
   if(!TestEqual(TEXT("room id"),Ticket.Room,I))return false;
   auto& Room=P->DungeonStops[Zone];
   if((Zone==1&&Round==1)||Round==2)Ticket.Secret(Room);
   for(int J=0;J<AuroraRoute::Slots(I);++J)if(!Ticket.Mark(Room,Ticket.Need(Room)))return false;
   TestEqual(TEXT("last guardian required"),D::Claim(*P,Ticket),INDEX_NONE);
   for(int Tag=0;Tag<(I==2?1:2);++Tag)if(!Ticket.Defeat(Room,Tag,AuroraRoute::Target(Zone,I,Tag)))return false;
   if(I<2){
    if(!Ticket.Advance(Room,Round,P->CampaignSeed))return false;
    P=Restore(P);
    if(!P||!D::Book(*P,Zone,Ticket.Risk,Ticket))return false;
   }
  }
  const int Prize=D::Claim(*P,Ticket),Alloy=P->Alloy;
  TestEqual(TEXT("exact weapon"),Prize,AuroraBook::Weapon(Zone));
  TestTrue(TEXT("permanently owned"),P->Owned.Contains(Prize));
  TestEqual(TEXT("no duplicate receipt"),D::Claim(*P,Ticket),INDEX_NONE);
  TestEqual(TEXT("no extra metal"),P->Alloy,Alloy);
  TestEqual(TEXT("zone counter"),D::Wins(*P,Zone),Round+1);
  const int Expect=Round==0||(Round==1&&Zone==2)?1:2;
  TestEqual(TEXT("second trait from challenge or collection"),P->DungeonStage(Zone),Expect);
  P=Restore(P);
  if(!P)return false;
  TestEqual(TEXT("trait remembered"),P->DungeonStage(Zone),Expect);
  TestEqual(TEXT("stale exit rejected after reload"),D::Claim(*P,Ticket),INDEX_NONE);
  TestTrue(TEXT("honours preserved"),(P->DungeonStops[Zone].Stamps&AuroraRoute::Solo)!=0);
 }
 TestTrue(TEXT("regular keep and credits untouched"),P->Wave==Wave&&P->EliteRewardWave==Elite&&P->CacheMask==Mask&&P->BossKills==Kills&&!P->TrekPaid);
 if(!D::Book(*P,1,0,Ticket))return false;
 P->DungeonStops[1].Cabinets=7;P->DungeonStops[1].Foes=127;
 D::Repair(*P);TestNull(TEXT("reject malformed progress"),D::Checkpoint(*P,1));
 P->DungeonReceipts[1]=MAX_int32;
 TestFalse(TEXT("saturated counter"),D::Book(*P,1,0,Ticket));
 P->PeakAt=P->Wave;
 TestFalse(TEXT("Summit cannot overlap"),D::Book(*P,0,0,Ticket));
 P->PeakAt=0;P->Wave=2;
 TestFalse(TEXT("junctions only"),D::Book(*P,0,0,Ticket));
 return true;
}
#endif
