#include "VocationShapes.h"
#include "VocationRoute.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Hero.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSkillForks,"Flux.Classes.Evolutions",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSkillForks::RunTest(const FString&)
{
 namespace C=FluxClasses;
 namespace E=FluxEvolution;
 namespace R=FluxRoutes;
 UFluxSave* P=NewObject<UFluxSave>();
 P->CampaignSeed=5621;P->Normalize();P->Level=225;
 TSet<FString> Names;
 uint32 Forms=0;
 int Builds=0,Routes=0;
 for(int N=0;N<C::Nodes;++N){
  auto Path=R::Extend(0,N);
  if(!C::Legal(Path,C::Budget)||C::Rank(Path,N)!=1||
     C::Spent(Path)!=C::Threshold[N/3]+1)
    return TestTrue(*FString::Printf(TEXT("Add just the missing links for skill %d"),N),false);
  for(int Col=0;Col<C::Cols;++Col)for(int L=0;L<=C::Budget;++L){
   const auto V=C::Plan(Col,L);
   const auto After=R::Extend(V,N);
   const auto D=R::Diff(V,0,After);
   if(!C::Legal(After,C::Budget)||D.Lost||D.Closed||
      (After!=V&&C::Rank(After,N)!=C::Rank(V,N)+1)||
      (C::Check(V,N,C::Budget)==C::EBlock::None&&D.Gained!=1))
     return TestTrue(TEXT("Extend a route without reallocating other ranks"),false);
   ++Routes;
  }
 }
 TestFalse(TEXT("Untagged extended fields"),C::FocusWord(512));
 TestFalse(TEXT("Invalid form digit"),C::FocusWord(C::FormMark|(3<<9)));
 TestFalse(TEXT("Unrecognized version"),C::FocusWord(0x40000200));
 for(int Id=0;Id<C::Count;++Id)for(int Col=0;Col<3;++Col){
  const auto Path=C::Plan(Col,20);
  const int Other=(Col+1)%3;
  for(int Mode=1;Mode<=2;++Mode){
   const auto& Art=E::Read(Id,Col,Mode);
   Names.Add(ANSI_TO_TCHAR(Art.Name));Forms|=1u<<int(Art.Form);
   for(int Row=0;Row<C::Rows;++Row){
    const int Pin=C::PutPin(0,Col,Row);
    const int Packed=C::PutShape(C::PutShape(Pin,Col,Mode),Other,2);
    const auto Plan=E::Resolve(Id,Col,Path,Packed);
    const auto Legacy=E::Resolve(Id,Col,Path,Pin);
    if(Plan.Cast!=&Art||!Plan.CanCast()||!Plan.Focus.Any()||!Plan.Main.Any()||
       Plan.Cast->Form==Legacy.Cast->Form||Plan.FocusN!=Legacy.FocusN||Plan.Main.Action!=Legacy.Main.Action||
       C::PutShape(C::PutShape(Packed,Other,0),Col,0)!=Pin||C::CleanFocus(Path,Packed)!=Packed||
       C::Shape(C::CleanFocus(C::Set(0,Col,1),Packed),Col)!=0)
     return TestTrue(TEXT("Cast style does not displace focus or change the base event"),false);
    const auto Trimmed=C::Refund(Path,Col,20);
    if(C::Rank(Trimmed,Col)!=1||C::Shape(C::CleanFocus(Trimmed,Packed),Col)!=Mode)
     return TestTrue(TEXT("A remaining root rank keeps supported forms"),false);
    const auto Before=R::Diff(Path,Packed,C::Refund(Trimmed,Col,20));
    if(!Before.Lost||C::Shape(Before.Forms,Col)||C::Pin(Before.Forms,Col)||!Before.Closed)
     return TestTrue(TEXT("Refund clears the linked aspect and pin"),false);
    ++Builds;
   }
   const int Packed=C::PutShape(C::PutPin(0,Col,2),Col,Mode);
   if(!P->ChooseCalling(Id,Path,Packed))return TestTrue(TEXT("Legal branch selection"),false);
   const auto Copy=FLoadoutRules::Capture(*P,0);
   FString Error;
   if(!P->ChooseCalling(Id,Path,C::PutPin(0,Col,2))||FLoadoutRules::Same(Copy,FLoadoutRules::Capture(*P,0))||
      !FLoadoutRules::Commit(*P,Copy,Error)||P->CallingFocus()!=Packed)
    return TestTrue(TEXT("Restoring a preset restores the chosen form"),false);
  }
 }
 TArray<uint8> Bytes;
 UGameplayStatics::SaveGameToMemory(P,Bytes);
 auto* Saved=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Saved)return false;
 Saved->Normalize();
 TestTrue(TEXT("Saved choices for all classes"),Saved->Vocation.Focus==P->Vocation.Focus&&Saved->Vocation.Training==P->Vocation.Training);
 TestEqual(TEXT("Named alternate forms"),Names.Num(),C::Count*C::Cols*2);
 TestEqual(TEXT("18 delivery mechanisms"),Forms,(1u<<int(FluxArts::EForm::Count))-1);
 AddInfo(FString::Printf(TEXT("Verified %d routes, %d focus combinations and %d presets"),Routes,Builds,Names.Num()));
 return !HasAnyErrors();
}
#endif
