#include "SpellLoom.h"
#include "Progress.h"
#include "Loadout.h"
#include "StrongholdRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSpellLoom,"Flux.Rivet.SpellLoom",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSpellLoom::RunTest(const FString&)
{
 using R=FLoadoutRules;
 using namespace SpellLoom;
 auto Reload=[](UFluxSave* P){
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return static_cast<UFluxSave*>(nullptr);
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 auto* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->Wave=1;P->CampaignSeed=757;P->Normalize();
 TestTrue(TEXT("Free first set, never auto wear"),Worn(*P)==0&&Owned(*P,1)&&!Owned(*P,2)&&!Owned(*P,28));
 FString Why;
 for(int N=0;N<=4;++N){
  int TotalOwned=0;
  for(int K=1;K<=27;++K){
   auto Item=R::Capture(*P,0);Item.LoomCode=K;
   const auto* Scratch=R::Preview(*P,Item,Why);
   if(Scratch)++TotalOwned;
   if(!TestTrue(TEXT("Only unlocked codes preview"),bool(Scratch)==(N>=Required(K))&&(!Scratch||Scratch->LoomCode==K)))return false;
  }
  constexpr int Counts[]={1,4,12,18,27};
  TestEqual(TEXT("Distinct combinations by paid keep"),TotalOwned,Counts[N]);
  if(N==4)break;
  if(!TestTrue(TEXT("Sign"),Driftbound::Book(*P,Driftbound::Temper,0)))return false;
  P->Wave+=3;int Gain=0,Metal=0;bool Fresh=false;
  TestTrue(TEXT("No grant before payment"),Keeps(*P)==N);
  if(!TestTrue(TEXT("Payment unlocks exactly once"),P->TrekPay(Gain,Metal,Fresh)>=0&&
     P->TrekPay(Gain,Metal,Fresh)==INDEX_NONE&&Keeps(*P)==N+1))return false;
  ++P->Wave;P=Reload(P);
  if(!TestTrue(TEXT("Payment persists"),P&&Keeps(*P)==N+1))return false;
 }
 P->LoomCode=27;
 for(int J=0;J<4;++J){P->Presets[J]=R::Capture(*P,J);P->Presets[J].LoomCode=J==0?-1:J==1?0:J==2?5:27;}
 P=Reload(P);
 if(!TestTrue(TEXT("Loadout collection"),P&&P->LoomCode==27&&P->Presets.Num()==4))return false;
 for(int J=0;J<4;++J){
  const int Code=J==0?27:J==1?0:J==2?5:27;
  if(!TestTrue(TEXT("Keep absent, explicit remove, hybrid, and set distinct"),R::Commit(*P,P->Presets[J],Why)&&P->LoomCode==Code))return false;
 }
 P->LoomCode=MAX_int32;P->Presets[0].LoomCode=-25;
 P=Reload(P);
 if(!TestTrue(TEXT("Bad new fields leave existing builds intact"),P&&P->LoomCode==0&&P->Presets[0].LoomCode==INDEX_NONE&&R::Valid(P->Presets[0])))return false;
 P->TrekPaid=0;P->LoomCode=1;
 const auto Before=R::Capture(*P,0);
 TestTrue(TEXT("Lost eligibility rejects entire commit"),!R::Commit(*P,P->Presets[3],Why)&&R::Same(Before,R::Capture(*P,0)));
 for(int M:{0,2}){
  P->JourneyId=M;P->LoomCode=27;P->TrekPaid=4;P=Reload(P);
  if(!TestTrue(TEXT("Other profiles remain inert"),P&&!P->LoomCode&&R::Capture(*P,0).LoomCode==INDEX_NONE&&P->Presets[3].LoomCode==INDEX_NONE))return false;
 }
 SpellLoom::FClock W;W.Bind(27,true);
 const unsigned CastTag=W.Permit();
 TestTrue(TEXT("Shared spell cannot rearm"),W.Arm(CastTag)&&!W.Arm(CastTag));
 bool Seen=false;
 const unsigned Tag=W.Shot();
 TestTrue(TEXT("Twin requires two real shots"),W.Contact(Tag,.7f,true,Seen)==EReply::First&&W.Contact(Tag,.7f,true,Seen)==EReply::Ignored);
 Seen=false;
 TestTrue(TEXT("Fresh second shot"),W.Contact(Tag,0,true,Seen)==EReply::Release&&W.Take()&&!W.Take());
 W.Bind(14);
 TestTrue(TEXT("Respec has no free cooldown"),W.Lock>0&&!W.Permit());
 W.Tick(6.f);Seen=false;
 TestTrue(TEXT("Old projectile cannot claim a new prime"),W.Arm(W.Permit())&&W.Contact(Tag,1,true,Seen)==EReply::Ignored);
 return true;
}
#endif
