#include "Field.h"
#include "CrewRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensProfileTest,"Flux.Lens.Techniques.Profile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FLensProfileTest::RunTest(const FString&)
{
 using L=FLoadoutRules;
 auto* P=NewObject<UFluxSave>();
 P->TechniqueCodes.Reset();P->Presets.Reset();P->Normalize();
 TestTrue(TEXT("Legacy choices off"),P->TechniqueCodes.Num()==3&&!P->LensCode(0)&&!P->LensSelect(0,2));
 P->Level=7;
 TestFalse(TEXT("Low level cannot bypass lock"),P->LensSelect(0,1));
 P->Level=8;
 TestTrue(TEXT("First path only"),P->LensSelect(0,1)&&!P->LensSelect(1,1)&&!P->LensSelect(-1,1)&&!P->LensSelect(0,3));
 P->Level=35;TestTrue(TEXT("Release unlock"),P->LensSelect(1,1)&&!P->LensSelect(2,2));
 P->Level=75;TestTrue(TEXT("Sustain unlock"),P->LensSelect(2,2)&&!P->LensSelect(3,1));
 P->Level=150;TestTrue(TEXT("Exclusive swap"),P->LensSelect(3,1)&&P->LensSelect(3,2)&&Lens::Pick(P->LensCode(0),3)==2);
 const int Gunner=P->LensCode(0);
 P->Presets[0]=L::Capture(*P,0);
 P->Spec=1;
 TestTrue(TEXT("Independent builds, no missing prerequisite"),!P->LensSelect(3,1)&&P->LensSelect(0,2)&&P->LensCode(0)==Gunner);
 P->Spec=2;P->LensSelect(0,2);P->LensSelect(1,1);P->LensSelect(3,1);
 P->QuickAssign(0,1);P->QuickEnabled=true;
 P->Rolls[0].Favorite=true;P->GunXP[0]=99;
 const auto Data=P->TechniqueCodes;
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Q)return false;
 Q->Normalize();
 TestTrue(TEXT("Round trip keeps all three codes and captured build"),Q->TechniqueCodes==Data&&Q->Presets[0].LensCode==Gunner&&
  Q->Equipped==0&&Q->QuickEnabled&&Q->QuickId(0)==1&&Q->Roll(0).Favorite&&Q->GunXP[0]==99);
 FString Why;
 const auto Original=Q->Presets[0];
 auto Old=Original;Old.LensCode=INDEX_NONE;
 Q->Spec=0;Q->LensSelect(0,2);Q->Spec=2;
 TestTrue(TEXT("Absent preset field retains destination choices"),L::Commit(*Q,Old,Why)&&Lens::Pick(Q->LensCode(0),0)==2);
 Q->Level=149;
 TestTrue(TEXT("Locked capstone rejected before mutation"),!L::Commit(*Q,Original,Why)&&!Why.IsEmpty()&&Q->Spec==0&&Lens::Pick(Q->LensCode(0),0)==2);
 Q->Level=150;
 TestTrue(TEXT("Current-level recall preserves the other specs"),L::Commit(*Q,Original,Why)&&Q->TechniqueCodes==Data&&Q->QuickId(0)==1);
 auto Bad=Original;Bad.LensCode=3;
 TestFalse(TEXT("Illegal new code rejected atomically"),L::Commit(*Q,Bad,Why));
 Q->Presets[1]=Bad;Q->TechniqueCodes={3,-1,170,240};
 Q->Normalize();
 TestTrue(TEXT("Preserve rest of damaged build and every legal entry"),Q->Presets[1].LensCode==INDEX_NONE&&Q->Presets[1].Version==1&&
  Q->TechniqueCodes.Num()==3&&!Q->LensCode(0)&&!Q->LensCode(1)&&Q->LensCode(2)==170);
 Q->Level=74;Q->Normalize();
 TestEqual(TEXT("Locked rows removed during repair"),Q->LensCode(2),10);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensCombatTest,"Flux.Lens.Techniques.Combat",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FLensCombatTest::RunTest(const FString&)
{
 using namespace Lens;
 // A second identical release, extra dashes, editing or expiry cannot duplicate the trim.
 for(int Branch=1;Branch<=2;++Branch)for(bool Reset:{false,true}){
  const int Code=Set(Set(Set(0,0,Branch),1,1),2,1);
  FRun Ward;Ward.Sync(1,Code);
  for(int I=0;I<3;++I)if(!Ward.Feed(float(I),Need(1,Code,I)))return false;
  FRider Event;
  if(!Ward.Spend(4,true,Event,Reset)||Event.DashTrim!=(Reset?0.f:2.f))return false;
  FRun Late=Ward;
  if(Late.During(11,Dash,-1).DashTrim)return false;
  Late.Sync(0,Code);Late.Sync(1,Code);
  if(Late.BankedEvade||Late.Ready(6)||Late.Unlock!=20)return false;
  if(Ward.During(5,Dash,-1).DashTrim!=(Reset?2.f:0.f)||Ward.During(6,Dash,-1).DashTrim)return false;
  if(!Ward.During(7,Reload,-1).Event||!FMath::IsNearlyEqual(Ward.Guard,.19f,.0001f))return false;
 }
 float Reserve=0;
 for(int I=0;I<200;++I)Reserve=Crew::MossBarrier(Reserve,202,2);
 if(Reserve!=101||Crew::MossBarrier(148,202,2)!=148||Crew::MossBarrier(50,202,0)!=50||
    Crew::MossBarrier(50,202,1)!=60||Crew::MossBarrier(50,202,2)!=70)return false;

 for(int S=0;S<Specs;S++)for(int C=0;C<256;C++){
  if(!Legal(C)||!Pick(C,0))continue;
  FRun Run;Run.Sync(S,C);
  if(Run.Feed(.1f,None)||Run.Ready(.1f))return false;
  for(int I=0;I<3;I++){
   const EStep Wanted=Need(S,C,I);
   if(Run.Feed(5.f*I,Wanted==Spell?Hit:Spell)||!Run.Feed(5.f*I,Wanted))return false;
  }
  FRider Event;
  if(!Run.Ready(40)||Run.Spend(40,S!=1,Event)||!Run.Spend(40,S==1,Event)||Run.Spend(40,S==1,Event))return false;
  if(Run.Feed(41,Hit)||!Run.Live(41))return false;
  if(S==0){
   Run.During(41,Reload,-1);Run.During(42,Spell,1);Run.During(43,Spell,0);
   if(Run.End!=(Pick(C,2)?46.5f:45.f))return false;
   if(Run.Contact(42,1,false,Event)!=1.12f||
      Run.Contact(42,1,false,Event)!=(Pick(C,3)==1?1.22f:1.12f)||
      Run.Contact(42,2,false,Event)!=(Pick(C,3)==2?1.22f:1.12f))return false;
  }else if(S==1){
   Run.During(41,Spell,1);Run.During(42,Reload,-1);
   float Total=0;
   for(int I=0;I<20;I++)Total+=100-Run.Intercept(43,100,100,I%2==0);
   if(!FMath::IsNearlyEqual(Total,14.f+(Pick(C,2)?5.f:0.f)+(Pick(C,3)?6.f:0.f),.001f))return false;
  }else{
   if(!Run.During(41,Spell,2).Event||Run.During(42,Spell,1).Event||Run.School!=2)return false;
   for(int I=0;I<5;I++){
    FRider Out;Run.Contact(43,15,true,Out);
    if(Out.Stun||Out.Mana!=(I<3?(Pick(C,3)==2?7:3):0))return false;
   }
  }
  for(int I=0;I<3;I++)if(!Run.Feed(49,Need(S,C,I)))return false;
  if(Run.Ready(55.99f)||!Run.Ready(56))return false;
  Run.Sync((S+1)%3,1);Run.Sync(S,C);
  if(Run.Ready(56)||Run.Step||Run.Unlock!=56)return false;
 }
 return true;
}
#endif
