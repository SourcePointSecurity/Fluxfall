#include "Waymarks.h"
#include "Field.h"
#include "AudioFX.h"

void FFluxWaymarks::Earn(AField& F,int OldLevel,bool Boss)
{
 if(!F.Ready||F.Practice||F.Proof.Active||F.Dead||F.Clear||F.HP<=0)return;
 if(!Meter.Gain(OldLevel,F.P->Level,Boss))return;
 Used=0;
 FluxSoundAtGain(F.GetWorld(),956,.42f);
}

bool FFluxWaymarks::Invoke(AField& F,bool Mend)
{
 if(!F.Ready||F.Practice||F.Proof.Active||F.Dead||F.Clear||F.HP<=0||!Meter.Spend(F.P->Level))return false;
 const auto Gift=FluxWaymark::Bonus(F.P->Level,F.P->Spec,Mend);
 if(Gift.ShieldPercent>0)F.Shield=FMath::Max(F.Shield,.01f*Gift.ShieldPercent*F.P->MaxHP());
 if(Gift.Dash)F.DashCD=0;
 if(Gift.Mana>0)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Gift.Mana);
 if(Gift.Recovery>0)
  for(float& Timer:F.Magic.Cooldown)Timer=FMath::Max(0.f,Timer-Gift.Recovery);
 if(Gift.AmmoPercent>0){
  const int Capacity=F.P->Magazine();
  const int Grant=(Capacity*Gift.AmmoPercent+99)/100;
  if(F.Ammo<Capacity){
   F.Ammo=FMath::Min(Capacity,F.Ammo+Grant);
   F.Mags.Add(F.P->Equipped,F.Ammo);
   if(F.Ammo==Capacity)F.Reload=0;
  }
 }
 // Sweeping ground rings stay under the reticle. Respect the reduced flash
 // setting through AField::Flare's shared material/visibility policy.
 const auto Floor=F.GetActorLocation()-FVector(0,0,80);
 const FLinearColor Ink=Mend?FLinearColor(.18f,1.5f,1.1f):FLinearColor(1.6f,.57f,.13f);
 F.Flare(Floor,Ink,235.f,.60f,Mend?1:2,3.1f,true);
 F.Flare(Floor+FVector(0,0,4),Ink*.63f,116.f,.90f,Mend?2:1,4.5f,true);
 Used=Mend?1:2;
 ReceiptUntil=F.Age+2.3f;
 FluxSoundAtGain(F.GetWorld(),Mend?957:958,.5f);
 return true;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWaymarkChecks,"Flux.Highwater.Waymarks",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWaymarkChecks::RunTest(const FString&)
{
 using namespace FluxWaymark;
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=7321;
 FCharge C;
 for(int K=1;K<=200;++K){
  const int Old=P->Level;
  P->Kill();
  const bool Earned=C.Gain(Old,P->Level,false);
  if(Earned!=(Old==4&&P->Level==5))return TestTrue(TEXT("First charge and no overflow"),false);
  if(K==13&&P->Level!=1)return TestTrue(TEXT("First rank pacing"),false);
  if(K==14&&P->Level!=2)return TestTrue(TEXT("First promotion"),false);
 }
 TestTrue(TEXT("After 200 kills, level 9 or 10"),P->Level>=9&&P->Level<=10);
 TestTrue(TEXT("One choice per full meter"),C.Spend(P->Level)&&!C.Spend(P->Level));
 for(int Level=5;Level<=1200;++Level){
  if(Level>5&&(Cost(Level)<Cost(Level-1)||Rank(Level)<Rank(Level-1)||Target(Level)>Target(Level-1)))
   return TestTrue(TEXT("Monotonic rewards"),false);
  FCharge D;
  for(int I=1;I<=Target(Level);++I)
   if(D.Gain(Level,Level,false)!=(I==Target(Level)))return TestTrue(TEXT("Exact recharge interval"),false);
  if(!D.Spend(Level)||D.Spend(Level))return false;
  D.Gain(Level,Level,true);
  if(D.Progress!=6)return false;
  for(int Spec=0;Spec<3;++Spec){
   const auto A=Bonus(Level,Spec,true),B=Bonus(Level,Spec,false);
   if(!A.Dash||B.Dash||A.ShieldPercent<10||B.Recovery<1||B.Mana<16)return false;
  }
 }
 P->Level=100000000;P->XP=1079;P->Kill();
 TestTrue(TEXT("Top level is safe"),P->Level==100000000&&P->XP==19&&Next(P->Level)==0);
 return TestTrue(TEXT("All ranks"),Rank(1200)==49&&Target(1200)==12&&Rank(4)==0);
}
#endif
