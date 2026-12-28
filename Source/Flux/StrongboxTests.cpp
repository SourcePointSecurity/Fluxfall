#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGallerySaveTest,"Flux.Galleria.Strongbox.Profile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGallerySaveTest::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->BeginTempest(false);
 TestFalse(TEXT("No starter obligation"),P->PrepareCase(false));
 P->Wave=3;P->Level=60;P->Normalize();P->BeginTempest(false);
 TestTrue(TEXT("Old saves begin empty"),!P->CaseSector&&P->CaseFind==INDEX_NONE);
 TestFalse(TEXT("No practice"),P->PrepareCase(true));
 TestTrue(TEXT("First reveal"),P->PrepareCase(false));
 const auto Find=P->CaseOffer(0);
 const auto Tune=P->CaseOffer(1);
 if(!TestTrue(TEXT("Two offers"),Find.Valid()&&!Find.Owned&&Tune.Valid()&&Tune.Owned))return false;
 auto Copy=[&](UFluxSave* A)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(A,Bytes))return nullptr;
  auto* B=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(B){B->Normalize();B->BeginTempest(false);}
  return B;
 };
 auto* Q=Copy(P);
 if(!TestNotNull(TEXT("Preview restored"),Q))return false;
 TestTrue(TEXT("Same offers"),Q->CaseOffer(0).Same(Find)&&Q->CaseOffer(1).Same(Tune));
 Q->Equip(1);
 TestFalse(TEXT("Reject a stale preview"),Q->CollectCase(Tune,false));
 Q->Equip(0);
 Q->Requests.Pending=Find.Id;
 const int Serial=Q->LootSerial;
 TestFalse(TEXT("Practice cannot redeem"),Q->CollectCase(Find,true));
 TestTrue(TEXT("Permanent find"),Q->CollectCase(Find,false)&&Q->Owned.Contains(Find.Id)&&Q->LootSerial==Serial&&Q->Requests.Pending==Find.Id);
 TestFalse(TEXT("Mutually exclusive"),Q->CollectCase(Tune,false));
 auto* R=Copy(Q);
 if(!TestNotNull(TEXT("Claim restored"),R))return false;
 TestTrue(TEXT("No rerolls on reload"),R->Owned.Contains(Find.Id)&&!R->PrepareCase(false)&&!R->CollectCase(Find,false));
 R->Wave++;R->BeginTempest(false);R->RepairCase();
 TestTrue(TEXT("Next sector renews"),R->PrepareCase(false));
 R->CaseFind=R->GunCount();R->RepairCase();
 TestFalse(TEXT("Broken stock fails closed"),R->PrepareCase(false));
 P->Level=600;
 auto& Held=P->Rolls[P->Equipped];Held.Quality=9;Held.FirstValue=Held.SecondValue=26;Held.Primary=2;Held.Secondary=3;
 Held.Favorite=true;Held.Refinement=8;
 const auto Cap=P->CaseOffer(1);
 TestTrue(TEXT("Max traits pay XP and forge alloy"),P->CollectCase(Cap,false)&&P->GunXP[P->Equipped]==240&&P->Alloy==12&&
  Held.Refinement==8&&Held.Favorite&&Held.Primary==2&&Held.Secondary==3&&Held.FirstValue==26);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGalleryAimTest,"Flux.Galleria.Strongbox.Alignment",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGalleryAimTest::RunTest(const FString&)
{
 for(int Rate:{20,30,60,90,120,240}){
  GalleryCase::FHold H;
  float Dt=1.f/Rate;
  int Count=0;
  auto Hold=[&](int Frames,int I,bool Aim,bool Safe=true){
   for(int N=0;N<Frames;++N)Count+=int(H.Step(I,Aim,Safe,Dt));
  };
  Hold(Rate*2,0,true);Hold(Rate/4,0,false);Hold(Rate/2,0,true);Hold(Rate,1,true);
  Hold(Rate/4,1,false);Hold(Rate/2,1,true);Hold(1,1,true,false);Hold(Rate,1,true);
  TestEqual(TEXT("A pre-held trigger, sliding across or interrupted channel grants nothing"),Count,0);
  Hold(Rate/4,1,false);Hold(Rate*2,1,true);
  TestEqual(TEXT("Fresh hold grants once"),Count,1);
 }
 return true;
}
#endif
