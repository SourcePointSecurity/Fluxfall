#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSoundingProfile,"Flux.Whitecap.Soundings.Profile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSoundingProfile::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();P->Wave=2;P->Level=95;P->Normalize();P->BeginTempest(false);
 TestFalse(TEXT("No surveys in first two sectors"),P->SurveyScan(2,0,false));
 P->Wave=12;P->BeginTempest(true);
 TestFalse(TEXT("Guest profile has no survey rewards"),P->SurveyScan(12,0,false));
 P->BeginTempest(false);
 TestTrue(TEXT("Only a live current sector can record"),!P->SurveyScan(11,2,false)&&!P->SurveyScan(12,4,false)&&!P->SurveyScan(12,1,true));
 auto& R=P->Rolls[0];R.Quality=4;R.Primary=3;R.Secondary=1;R.FirstValue=15;R.SecondValue=10;R.Favorite=true;
 P->GunXP[0]=550;P->QuickAssign(0,1);P->QuickEnabled=true;
 TestTrue(TEXT("Unordered scan, no repeats"),P->SurveyScan(12,2,false)&&!P->SurveyScan(12,2,false));
 const auto Earlier=P->SurveyOffer(Sounding::Alloy);
 TestTrue(TEXT("Award preview for one site"),Earlier.Gain()==16&&P->SurveyOffer(Sounding::Mastery).Gain()==125);
 TestTrue(TEXT("More visits invalidate prior offer"),P->SurveyScan(12,0,false)&&!P->SurveyGrant(Earlier,false));
 TArray<uint8> Buffer;
 if(!UGameplayStatics::SaveGameToMemory(P,Buffer))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
 if(!Q)return false;
 Q->Normalize();Q->BeginTempest(false);
 TestTrue(TEXT("A retry keeps two sites"),Q->SurveyWave==12&&Q->SurveyMask==5&&!Q->SurveyPaid&&Q->SurveyScan(12,1,false));
 const auto Offer=Q->SurveyOffer(Sounding::Primary);
 TestTrue(TEXT("Partial award fits exact ceiling"),Offer.Gain()==1&&Offer.Face()==3&&Offer.After()==16);
 TestTrue(TEXT("Percent reflects actual capacity scale"),Q->AffixText(0,false).Contains(TEXT("25.5%"))&&
  Q->FormatAffix(3,16).Contains(TEXT("27.2%")));
 auto Tampered=Offer;Tampered.Ceiling=20;
 TestFalse(TEXT("Cannot raise cap by submitting changed quote"),Q->SurveyGrant(Tampered,false));
 Q->Equip(1);TestFalse(TEXT("Cannot change weapon during confirmation"),Q->SurveyGrant(Offer,false));
 Q->Equip(0);
 const int Before=Q->LootSerial,Stock=Q->Alloy,Focus=Q->FocusProgress;
 TestTrue(TEXT("Single atomic payout"),!Q->SurveyGrant(Offer,true)&&Q->SurveyGrant(Offer,false)&&!Q->SurveyGrant(Offer,false));
 TestTrue(TEXT("Existing build unchanged except selected trait"),Q->Roll(0).FirstValue==16&&Q->Roll(0).SecondValue==10&&
  Q->Roll(0).Favorite&&Q->QuickId(0)==1&&Q->GunXP[0]==550&&Q->LootSerial==Before&&Q->Alloy==Stock&&Q->FocusProgress==Focus);
 Buffer.Reset();
 if(!UGameplayStatics::SaveGameToMemory(Q,Buffer))return false;
 auto* T=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
 if(!T)return false;
 T->Normalize();T->BeginTempest(false);
 TestTrue(TEXT("No duplication on reload"),T->SurveyPaid==1&&!T->SurveyScan(12,2,false)&&!T->SurveyGrant(Offer,false)&&!T->SurveyOffer(Sounding::Alloy).Gain());
 T->Wave=13;T->Normalize();T->BeginTempest(false);T->GunXP[0]=MAX_int32-4;
 TestTrue(TEXT("Subsequent sector opens a fresh survey"),T->SurveyScan(13,0,false)&&T->SurveyGrant(T->SurveyOffer(Sounding::Mastery),false)&&T->GunXP[0]==MAX_int32);
 T->Wave=14;T->BeginTempest(false);T->Alloy=MAX_int32-2;
 TestTrue(TEXT("Saturating metal award"),T->SurveyScan(14,1,false)&&T->SurveyGrant(T->SurveyOffer(Sounding::Alloy),false)&&T->Alloy==MAX_int32);
 T->SurveyMask=32;T->RepairSurvey();
 TestFalse(TEXT("Malformed claim fails closed"),T->SurveyScan(14,1,false));
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSoundingScan,"Flux.Whitecap.Soundings.Scan",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSoundingScan::RunTest(const FString&)
{
 for(int Hz:{20,24,30,60,120,144}){
  Sounding::FHold Hold;
  for(int I=0;I<Hz/2;I++)if(Hold.Sample(0,1./Hz))return false;
  if(Hold.Sample(-1,1./Hz)||Hold.Elapsed)return false;
  int Completed=0;
  for(int I=0;I<2*Hz;I++)if(Hold.Sample(1,1./Hz)){
   const double Seconds=(I+1.)/Hz;
   if(Seconds+.000001<Sounding::Duration||Seconds>Sounding::Duration+1./Hz+.000001)return false;
   ++Completed;
  }
  if(Completed!=1)return false;
 }
 for(int Quality=0;Quality<=9;Quality++)for(int Level:{1,14,15,29,30,44,45,180,300,100000000}){
  TestEqual(TEXT("No change to legacy roll ceiling"),Sounding::Cap(Quality,Level),FMath::Min(26,5+2*Quality+FMath::Min(3,Level/15)));
 }
 return true;
}
#endif
