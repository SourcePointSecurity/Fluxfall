#include "PrismRules.h"
#include "Progress.h"
#include "Kismet/GameplayStatics.h"
#include <cmath>

// Kept free of world or reflection dependencies for the portable runner.
namespace PrismAudit
{
int Check()
{
 using namespace Prism;
 for(int Mask=0;Mask<256;++Mask)for(int Id=1;Id<=8;++Id){
  const int Pick=Draw(Mask,Id,91,8);
  if(!(Mask&Bit(Id))&&Pick!=Id)return 1;
  if((Mask&Bit(Pick))||((Mask==255)!=(Pick==0)))return 2;
 }
 for(unsigned Seed=0;Seed<1024;++Seed){
  int Mask=0;
  for(int W=8;W<16;++W){
   const int Id=Draw(Mask,0,Seed,W);
   if(!Valid(Id)||(Mask&Bit(Id))||Draw(Mask,0,Seed,W)!=Id)return 3;
   Mask|=Bit(Id);
   if(W==9&&(!(Mask&15)||!(Mask&240)))return 4;
  }
  if(Mask!=255)return 5;
 }
 for(int Code=0;Code<25;++Code){
  const int A=Part(Code,0),B=Part(Code,1);
  if(Pair(A,B)!=Code||!Available(Bit(A)|Bit(B),Code))return 6;
  for(int Slot=0;Slot<=1;++Slot){
   const int Id=Part(Code,Slot);
   if(Id&&Available(255^Bit(Id),Code))return 7;
   if(Id&&Swap(Swap(Code,Id),Id)!=Code)return 8;
  }
 }
 if(Available(255,-1)||Available(255,25)||Draw(0,5,757,7)||Bit(-1)||Bit(9))return 9;
 for(int Rate:{15,24,30,60,90,120,144,240}){
  FMotion M;
  const float Dt=1.f/Rate;
  int Snaps=0;
  for(int Frame=0;Frame<Rate;++Frame){
   const float Now=Frame*Dt;
   M.Tick(Now,Dt,true,true);
   if(M.Ready(Blink,Now,1,0))++Snaps;
   if(Now<.30f&&M.Ready(Anchor,Now,1,0))return 10;
   if(Now>=.46f&&!M.Ready(Anchor,Now,1,0))return 11;
  }
  if(std::abs(float(Snaps)*Dt-.46f)>Dt+.0001f)return 12;
  M.Tick(1,Dt,false,false);M.Tick(1.1f,Dt,true,true);
  if(M.Ready(Blink,1.1f,1,0)||M.Ready(Anchor,1.1f,1,0))return 13;
  if(!M.Ready(Drift,2,.3f,165)||M.Ready(Drift,2,.45f,320)||M.Ready(Drift,2,0,100))return 14;
  const auto Pairing=Pair(Still,Pendulum);
  FRelease A=M.Release(Pairing,1,2.f,0,0,.25f),B=M.Release(Pairing,1,2.36f,0,0,.25f);
  if(!A.RailReady||!A.Charged||B.RailReady||B.Charged||M.Hit(A,3,true,false)!=10)return 15;
  M.Cast(3);
  for(int I=0;I<5;++I){
   const auto R=M.Release(Pair(Anchor,Loom),1,3.1f+I*.4f,1,0,.2f);
   if(M.Hit(R,7,false,false)!=(I<3?14:0))return 16;
  }
  M.Cast(5);
  if(M.Release(Pair(0,Loom),1,9.1f,0,0,.1f).Charged)return 17;
  FMotion L;
  auto K=L.Release(Pair(Drift,Lockstep),8,0,0,0,.1f);
  if(L.Hit(K,0,false,true)||L.Hit(K,.25f,true,true)||L.Hit(K,.35f,true,false)||L.Hit(K,.45f,true,true)!=18)return 18;
  if(L.Hit(K,1,true,true)||L.Hit(K,3,true,true)||L.Hit(K,3.2f,true,true))return 19;
  FMotion T;
  auto D=T.Release(Pair(Blink,Prism::Tandem),7,0,0,0,.1f);
  if(T.Hit(D,0,false,true)||T.Hit(D,.1f,true,true)||T.Hit(D,.2f,false,true)!=11||T.Hit(D,3,false,true))return 20;
 }
 for(int P=0;P<=18;++P)for(float Base:{0.f,.05f,.32f,.8f,1.f,2.f,10.f,40.f,180.f}){
  const float Value=Extra(Base,P);
  if(Value<Base||Value>Base+.3601f||Value>Base*(1.f+.01f*P)+.0001f)return 21;
 }
 return 0;
}
}
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPrismRulesTest,"Flux.Prismforge.Policy",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPrismRulesTest::RunTest(const FString& Parameters)
{
 return TestEqual(TEXT("All combinations, targeted discovery, firing and resistance bounds"),PrismAudit::Check(),0);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPrismSaveTest,"Flux.Prismforge.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPrismSaveTest::RunTest(const FString& Parameters)
{
 UFluxSave* P=NewObject<UFluxSave>();P->Wave=101;P->PrismKits.Reset();P->PrismMastery.Reset();
 P->CampaignSeed=91;P->GunXP[0]=700;P->Rolls[0].Favorite=true;P->PrismRepair();
 if(!TestTrue(TEXT("Veteran introduction leaves fittings bare"),P->PrismMask==17&&P->PrismKit(0)==0&&P->PrismFit(0,6)))return false;
 const auto Original=FLoadoutRules::Capture(*P,1);
 P->PrismTarget=7;
 if(!TestTrue(TEXT("Permanent unique reward"),P->PrismReward()==7&&!P->PrismReward()&&!P->PrismTarget))return false;
 P->EliteRewardWave=P->Wave;
 P->PrismKits[0].A=6;P->PrismKits[0].B=0;P->PrismTarget=2;
 P->PrismCredit(1);P->PrismCredit(1);P->PrismCredit(1);
 P->Presets[1]=Original;
 TArray<uint8> Data;
 if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!Q)return false;
 Q->PrismRepair();
 if(!TestTrue(TEXT("Reload retains fittings, favorites, target and sector cap"),
  Q->PrismKits[0].A==6&&Q->PrismKits[0].B==0&&Q->PrismTarget==2&&Q->PrismKit(0)==6&&
  !Q->PrismReward()&&!Q->PrismCredit(1)&&Q->Presets[1].PrismCode==6))return false;
 FString Reason;
 auto Legacy=Original;Legacy.PrismCode=-1;
 if(!Q->PrismFit(0,0)||!FLoadoutRules::Commit(*Q,Legacy,Reason)||Q->PrismKit(0)!=0||
    !FLoadoutRules::Commit(*Q,Original,Reason)||Q->PrismKit(0)!=6)return false;
 auto Locked=Original;Locked.PrismCode=24;
 if(!TestTrue(TEXT("Unavailable fitting aborts entire build"),
    !FLoadoutRules::Commit(*Q,Locked,Reason)&&!Reason.IsEmpty()&&Q->PrismKit(0)==6&&Q->GunXP[0]==700&&Q->Rolls[0].Favorite))return false;
 Q->PrismTarget=-99;Q->PrismKits[0].A=567;Q->PrismKits[0].Kit=24;Q->PrismMastery[0].Total=918;
 Q->PrismRepair();
 if(Q->PrismTarget||Q->PrismKits[0].A!=-1||Q->PrismKit(0)||Q->PrismMastery[0].Total!=24)return false;
 Q->PrismMask=255;
 for(int I=0;I<Q->GunCount();++I){
  Q->Owned.AddUnique(I);
  const float DMG=Q->DamageFor(I),DPS=Q->DPSFor(I);
  const int Mag=Q->MagazineFor(I);
  for(int Code=0;Code<=24;++Code){
   if(!Q->PrismFit(I,Code)||Q->PrismKit(I)!=Code||Q->DamageFor(I)!=DMG||Q->DPSFor(I)!=DPS||Q->MagazineFor(I)!=Mag)return false;
  }
 }
 return true;
}
#endif
