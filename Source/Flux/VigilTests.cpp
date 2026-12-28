#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxZenithVigil,"Flux.Zenith.ScoredKeeps",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxZenithVigil::RunTest(const FString&)
{
 for(int Seed:{1,757,991,1000371})for(int Hall=1;Hall<=200;++Hall){
  int Bits=0;
  for(int Step=0;Step<3;++Step){
   const int K=ZenithRun::Role(Seed,Hall,Step);
   if(!ZenithRun::Valid(K)||ZenithRun::Type(K)<0)return false;
   Bits|=1<<K;
  }
  if(Bits!=7||ZenithRun::Role(Seed,Hall,2)==ZenithRun::Role(Seed,Hall+1,0))return false;
 }
 auto* P=NewObject<UFluxSave>();
 P->Wave=13;P->CampaignSeed=891;P->JourneyId=1;P->Level=60;P->Equipped=0;P->Owned={0,1};
 if(!Driftbound::Book(*P,Driftbound::Temper,1))return false;
 auto& V=P->VigilRecord;
 if(!TestTrue(TEXT("advanced combat variant"),ZenithRun::Begin(V,P->Wave,true,2,2)))return false;
 for(int K=0;K<2;K++){
  if(K>0){ZenithRun::Fall(V,P->Wave);ZenithRun::Fall(V,P->Wave);}
  TestTrue(TEXT("commit seal"),Driftbound::Record(*P,true));
  TestEqual(TEXT("one counter plus seal"),ZenithRun::Bank(V,P->Wave,true,true,true,false),K==0?250:475);
  TestEqual(TEXT("never double bank"),ZenithRun::Bank(V,P->Wave,true,true,true,false),-1);
  ++P->Wave;
 }
 TArray<uint8> Data;
 if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
 auto* Restored=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!Restored)return false;
 Restored->Normalize();
 auto& Copy=Restored->VigilRecord;
 ZenithRun::Repair(Copy,Restored->Wave,Driftbound::Signed(*Restored));
 if(!TestTrue(TEXT("third room restores points and one death penalty"),ZenithRun::Live(Copy,15)&&
   ZenithRun::Score(Copy)==475&&Copy.Lost==2&&Copy.Aid==2))return false;
 if(!TestTrue(TEXT("third seal"),Driftbound::Record(*Restored,true)))return false;
 TestEqual(TEXT("third room"),ZenithRun::Bank(Copy,15,true,true,true,false),725);
 Restored->Wave=16;
 int Gain=0,Metal=0,Spell=0;bool Fresh=false;
 TestEqual(TEXT("preserve signed prize"),Restored->TrekPay(Gain,Metal,Fresh),1);
 TestEqual(TEXT("no premature settlement"),ZenithRun::Bank(Copy,16,true,true,true,false),-1);
 const int Old=Restored->GunXP[1],Stock=Restored->Alloy,Quality=Restored->Rarity(1);
 TestEqual(TEXT("target cannot change"),FVigil::Award(*Restored,0,true,Gain,Metal,Spell),-1);
 const int Score=FVigil::Award(*Restored,1,true,Gain,Metal,Spell);
 TestEqual(TEXT("clear"),Score,975);
 TestTrue(TEXT("extra XP and alloy match"),Restored->GunXP[1]==Old+Gain&&Gain==ZenithRun::XP(Score)&&
  Restored->Alloy==Stock+Metal&&Metal==ZenithRun::Alloy(Score)&&Spell==ZenithRun::Study(Score));
 TestTrue(TEXT("credit remains on target"),Restored->Rarity(1)>=Quality&&!Restored->GunXP[0]&&Restored->GunLevel(1)>1);
 TestTrue(TEXT("single high score"),Copy.Peak==975&&Copy.Wins==1&&Copy.Crowns==0);
 TestEqual(TEXT("no second bonus"),FVigil::Award(*Restored,1,true,Gain,Metal,Spell),-1);
 ZenithRun::Repair(Copy,16,true);
 TestFalse(TEXT("paid hall cannot be reissued"),ZenithRun::Begin(Copy,13,true,2,2));
 for(int Other:{0,2}){
  Restored->JourneyId=Other;
  TestEqual(TEXT("no side-mode awards"),FVigil::Award(*Restored,1,true,Gain,Metal,Spell),-1);
 }
 return true;
}
#endif
