#include "Progress.h"
#include "Loadout.h"
#include "WakeRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWakecraft,"Flux.Aether.Wakecraft",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWakecraft::RunTest(const FString&)
{
 auto RoundTrip=[](UFluxSave* P){
  TArray<uint8> Snapshot;
  if(!UGameplayStatics::SaveGameToMemory(P,Snapshot))return static_cast<UFluxSave*>(nullptr);
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Snapshot));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 for(int Mode:{0,2}){
  auto* P=NewObject<UFluxSave>();
  P->JourneyId=Mode;P->Normalize();
  TestTrue(TEXT("Campaign and Swarm retain empty data"),P->WakeStudy.IsEmpty()&&
   !Wakecraft::Learned(*P,1)&&FLoadoutRules::Capture(*P,0).WakeCode==INDEX_NONE);
 }
 for(int Code=1;Code<=6;Code++){
  auto* P=NewObject<UFluxSave>();P->CampaignSeed=757;P->JourneyId=1;
  P->Wave=409;P->Level=120;P->WakeTrack=Code;
  P->TrekPaid=Driftbound::Hall(P->Wave)-1;P->Normalize();
  const int I=Wakecraft::Family(Code);
  int Gain=0,Metal=0;bool Fresh=false;
  for(int N=0;N<2;++N){
   if(!TestTrue(TEXT("Commit a fresh keep"),Driftbound::Book(*P,Driftbound::Temper,0)))return false;
   const int Before=Wakecraft::Study(*P,I);
   TestEqual(TEXT("No payment when signing"),P->TrekPay(Gain,Metal,Fresh),-1);
   for(int Room=0;Room<3;++Room){
    Driftbound::Record(*P,N>0);
    ++P->Wave;
   }
   const auto Reward=Wakecraft::Offer(*P,P->WakeTrack,N>0?3:0);
   P=RoundTrip(P);
   if(!TestTrue(TEXT("Signed retry preserves exact target"),P&&P->WakeTrack==(N?I+1:Code)&&
     Wakecraft::Study(*P,I)==Before&&Driftbound::Signed(*P)))return false;
   TestEqual(TEXT("One normal payment"),P->TrekPay(Gain,Metal,Fresh),0);
   TestTrue(TEXT("First clear teaches base, perfect follow-up teaches alternate"),
    Reward.Id==I&&Reward.After==(N?7:3)&&Wakecraft::Study(*P,I)==Reward.After&&
    Wakecraft::Learned(*P,N?I+4:I+1)&&P->WakeWorn==0);
   TestEqual(TEXT("No second claim"),P->TrekPay(Gain,Metal,Fresh),-1);
   P=RoundTrip(P);
   if(!TestTrue(TEXT("No replay after reload"),P&&P->TrekPay(Gain,Metal,Fresh)==-1&&
     Wakecraft::Study(*P,I)==Reward.After))return false;
   ++P->Wave;
   P->TrekRepair();
  }
  P->WakeWorn=Code;
  P->Presets[0]=FLoadoutRules::Capture(*P,0);
  P->Presets[1]=P->Presets[0];P->Presets[1].WakeCode=INDEX_NONE;
  P->Presets[2]=P->Presets[0];P->Presets[2].WakeCode=(I+1)%3+1;
  P=RoundTrip(P);
  if(!TestTrue(TEXT("Worn choice and saved build survive"),P&&P->Presets[0].WakeCode==Code&&
    Wakecraft::Worn(*P)==Code&&P->Presets[1].WakeCode==INDEX_NONE))return false;
  const auto Study=P->WakeStudy;
  P->WakeWorn=0;FString Why;
  TestTrue(TEXT("Read only preview"),FLoadoutRules::Preview(*P,P->Presets[0],Why)!=nullptr&&P->WakeWorn==0);
  TestTrue(TEXT("Locked recap cannot grant gear"),!FLoadoutRules::Commit(*P,P->Presets[2],Why)&&
    !Why.IsEmpty()&&P->WakeWorn==0&&P->WakeStudy==Study);
  TestTrue(TEXT("Equip without restoring progress"),FLoadoutRules::Commit(*P,P->Presets[0],Why)&&
    P->WakeWorn==Code&&P->WakeStudy==Study);
  TestTrue(TEXT("Legacy slots retain current wake"),FLoadoutRules::Commit(*P,P->Presets[1],Why)&&P->WakeWorn==Code);
  TestTrue(TEXT("Full branches redirect rewards"),Wakecraft::Offer(*P,Code,0).Id==(I+1)%3);
  P->WakeStudy={-1,8,MAX_int32,4};P->WakeTrack=99;P->WakeWorn=4;
  P->Normalize();
  TestTrue(TEXT("Bad values never award power"),P->WakeStudy.Num()==3&&P->WakeWorn==0&&
    P->WakeTrack==1&&!Wakecraft::Study(*P,0)&&!Wakecraft::Study(*P,1)&&!Wakecraft::Study(*P,2));
 }
 Wakecraft::FWindow Gate;
 Gate.Cast(3);Gate.Step(6,3);
 TestFalse(TEXT("Expired cast"),Gate.Dash(3));
 Gate.Cast(4);TestTrue(TEXT("First real dash"),Gate.Dash(4));
 Gate.Step(0,4);
 TestTrue(TEXT("No time on pause"),Gate.Live==5.f&&Gate.Lock==12.f);
 Gate.Step(.25f,2);Gate.Cast(2);
 TestTrue(TEXT("Switch invalidates trail without skipping lockout"),!Gate.Active&&!Gate.Primed&&Gate.Lock==11.75f);
 return true;
}
#endif
