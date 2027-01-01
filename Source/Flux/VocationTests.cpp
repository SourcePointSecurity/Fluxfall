#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Hero.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxVocationRules,"Flux.Classes.Training",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxVocationRules::RunTest(const FString&)
{
 namespace C=FluxClasses;
 TestTrue(TEXT("All recommended branches spend the correct amount at all 21 budgets"),C::Routes());
 TestTrue(TEXT("Invalid codes are never accepted"),!C::Legal(-1,1)&&!C::Legal(3,20)&&
    !C::Legal(1LL<<36,20)&&!C::Legal(1,0)&&!C::Legal(0,21));
 TestTrue(TEXT("No dangling leaf"),C::Trim(C::Set(0,14,1),20)==0);
 TestTrue(TEXT("Class and legacy boundaries"),C::Original==23&&C::Helmsman==96&&C::Count==120&&C::Effective(-1,1)==1&&
    C::Effective(C::Count+19,2)==2&&C::Effective(17,4)==0&&C::Effective(C::Rogue,C::Medic)==C::Medic);
 TSet<FString> Names,Powers;
 for(const auto& R:C::Roster){
  Names.Add(ANSI_TO_TCHAR(R.Name));Powers.Add(ANSI_TO_TCHAR(R.Power));
  if(R.Base<0||R.Base>=C::Bases||R.Cooldown<=R.Duration)return TestTrue(TEXT("Class metadata"),false);
 }
 TestEqual(TEXT("Unique classes"),Names.Num(),C::Count);
 TestEqual(TEXT("Unique signature powers"),Powers.Num(),C::Count);
 for(int K=0;K<C::Budget;++K){
  if(C::Points(C::Levels[K]-1)!=K||C::Points(C::Levels[K])!=K+1)
   return TestTrue(TEXT("Training level steps"),false);
  for(int A=0;A<3;++A){
   const auto Value=C::Plan(A,K+1);
   for(int N=0;N<C::Nodes;++N){
    const auto After=C::Refund(Value,N,K+1);
    if(!C::Legal(After,K+1)||C::Spent(After)>C::Spent(Value)-int(C::Rank(Value,N)>0))
     return TestTrue(TEXT("Removal cannot increase branch totals"),false);
    for(int I=0;I<C::Nodes;++I)if(C::Rank(After,I)>C::Rank(Value,I))
     return TestTrue(TEXT("Removal cannot learn other skills"),false);
   }
  }
 }
 for(int C0=0;C0<3;++C0){
  C::Code Straight=0;
  for(int J=0;J<4;++J)Straight=C::Set(Straight,J*3+C0,2);
  TestTrue(TEXT("Need to branch before learning a bridge"),C::Check(Straight,C0+12,20)==C::EBlock::Bridge);
  const C::Code Full=C::Plan(C0,20);
  const int Other=15+(C0+1)%3;
  const auto Almost=C::Refund(Full,(C0+2)%3,20);
  TestTrue(TEXT("Exclusive mastery"),C::Apex(Almost)==C0&&C::Check(Almost,Other,20)==C::EBlock::Apex);
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxVocationPersistence,"Flux.Classes.Presets",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxVocationPersistence::RunTest(const FString&)
{
 namespace C=FluxClasses;
 using Rules=FLoadoutRules;
 UFluxSave* P=NewObject<UFluxSave>();
 P->CampaignSeed=6523;
 FString Why;
 auto Bytes=[](UFluxSave* Q){TArray<uint8> Buffer;UGameplayStatics::SaveGameToMemory(Q,Buffer);return Buffer;};
 for(int S=0;S<C::Bases;++S){
  P->Spec=S;P->Vocation.Selected=INDEX_NONE;P->Vocation.Training.Reset();P->Normalize();
  if(P->Calling()!=S||P->CallingBuild()||P->Vocation.Training.Num()!=C::Count)
   return TestTrue(TEXT("Missing class data selects original role"),false);
 }
 P->Level=225;
 int Combos=0;
 for(int I=0;I<C::Count;++I){
  const int64 Path=C::Plan(I%3,20);
  const int Pins=C::PutPin(C::PutPin(0,I%3,1),(I+1)%3,0);
  if(!P->ChooseCalling(I,Path,Pins)||P->Spec!=C::Base(I)||P->CallingBuild()!=Path||P->CallingFocus()!=Pins)
   return TestTrue(TEXT("Select class"),false);
  for(int H=0;H<Crew::Count;++H){
   P->Hero=H;
   const auto Copy=Rules::Capture(*P,0);
   P->ChooseCalling(I,Path,0);
   if(Rules::Same(Rules::Capture(*P,0),Copy))return TestTrue(TEXT("Saved focus differentiates presets"),false);
   P->CycleSpec();P->Hero=(H+1)%Crew::Count;
   if(!Rules::Commit(*P,Copy,Why)||P->Calling()!=I||P->CallingBuild()!=Path||P->CallingFocus()!=Pins||P->Hero!=H){
    AddError(FString::Printf(TEXT("Invalid class %d with operator %d  %s"),I,H,*Why));return false;
   }
   ++Combos;
  }
 }
 TestEqual(TEXT("Every operator and class pair"),Combos,C::Count*Crew::Count);
 P->Presets[1]=Rules::Capture(*P,1);
 UFluxSave* Restored=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes(P)));
 if(!Restored)return TestTrue(TEXT("Deserialize class training"),false);
 Restored->Normalize();
 TestTrue(TEXT("Trained classes and preset round trip"),P->Vocation.Training==Restored->Vocation.Training&&
  P->Calling()==Restored->Calling()&&P->Vocation.Focus==Restored->Vocation.Focus&&
  P->CallingFocus()==Restored->Presets[1].CallingFocus&&Rules::Same(Restored->Presets[1],P->Presets[1]));
 const TArray<uint8> Before=Bytes(P);
 auto Damaged=P->Presets[1];Damaged.CallingId=24000;
 TestTrue(TEXT("Reject class outside catalog"),!Rules::Commit(*P,Damaged,Why));
 Damaged=P->Presets[1];Damaged.CallingFocus=511;
 TestTrue(TEXT("Reject focus reserved bits"),!Rules::Commit(*P,Damaged,Why));
 Damaged=P->Presets[1];Damaged.CallingFocus=C::PutPin(0,(Damaged.CallingId+1)%3,5);
 TestTrue(TEXT("Reject unearned focus"),!Rules::Commit(*P,Damaged,Why));
 Damaged=P->Presets[1];Damaged.CallingCode=1LL<<57;
 TestTrue(TEXT("Reject corrupt training"),!Rules::Commit(*P,Damaged,Why));
 Damaged=P->Presets[1];Damaged.Spec=(Damaged.Spec+1)%3;
 TestTrue(TEXT("Reject changed foundation"),!Rules::Commit(*P,Damaged,Why));
 TestTrue(TEXT("No mutation on reject"),Bytes(P)==Before);
 auto Legacy=P->Presets[1];Legacy.CallingId=Legacy.CallingCode=Legacy.CallingFocus=INDEX_NONE;
 TestTrue(TEXT("Legacy selects its matching role and respects saved training"),Rules::Commit(*P,Legacy,Why)&&
   P->Calling()==Legacy.Spec&&P->CallingBuild()==C::Plan(Legacy.Spec,20));
 TestTrue(TEXT("Automatic focus uses highest trained node"),C::FocusNode(C::Plan(1,20),0,1)==16);
 TestTrue(TEXT("Pin wins until its rank is refunded"),C::FocusNode(C::Plan(1,20),C::PutPin(0,1,1),1)==4&&
   C::FocusNode(C::Plan(1,1),C::PutPin(0,1,1),1)==1&&C::CleanFocus(C::Plan(1,1),C::PutPin(0,1,1))==0);
 P->Vocation.Training[4]=-6;P->Vocation.Selected=-42;P->Normalize();
 TestTrue(TEXT("Repair only corrupt class"),P->Calling()==Legacy.Spec&&!P->Vocation.Code(4)&&P->Vocation.Code(3)==C::Plan(0,20));
 P->Level=1;
 TestTrue(TEXT("No talent gift on importing over budget"),!Rules::Commit(*P,Restored->Presets[1],Why)&&
  !P->ChooseCalling(C::Paladin,C::Plan(1,5)));
 return true;
}
#endif
