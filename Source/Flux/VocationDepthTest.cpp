#include "VocationRules.h"
#include "VocationRoute.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSecondCast,"Flux.Classes.ExtendedTraining",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSecondCast::RunTest(const FString&)
{
 namespace C=FluxClasses;
 namespace R=FluxRoutes;
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=9017;P->Normalize();P->Level=225;
 int Checks=0,Links=0,Restored=0;
 for(int Col=0;Col<C::Cols;++Col)for(int L=0;L<=C::Budget;++L){
  const auto Old=C::Plan(Col,L);
  for(int K=0;K<=C::MaxEcho;++K){
   const auto V=C::CompletePath(Col,L,K);
   if(!C::Legal(V,L,K)||(V&C::BaseMask)!=Old||C::Used(V)>K||C::Spent(V)!=L||
    (L<12&&V!=Old)||(L==20&&C::Used(V)!=K)||
    (C::Used(V)>0&&C::Legal(V,L,C::Used(V)-1))||C::Trim(V,L,0)!=Old)
    return TestTrue(TEXT("Base ranks, earned caps and shape tag"),false);
   for(int N=0;N<C::AllNodes;++N){
    const auto Next=N<C::Nodes?C::Refund(V,N,L):C::Prune(V,N);
    const auto D=R::Diff(V,0,Next);
    if(!C::Legal(Next,L,K)||C::Used(Next)>C::Used(V)||D.Gained||D.Lost!=C::Used(V)+C::Spent(V)-C::Used(Next)-C::Spent(Next)||
      (N>=15&&N<18&&C::Rank(V,N)&&C::Used(Next)>0))
      return TestTrue(TEXT("Every refund preserves only linked ranks"),false);
    ++Checks;
   }
  }
 }
 for(int Id=0;Id<C::Count;++Id){
  const auto V=C::CompletePath(Id%3,20,10);
  if(P->ChooseCalling(Id,V))return TestTrue(TEXT("Unearned mastery is rejected"),false);
  P->Vocation.Gain(Id,FluxMastery::Full);
  for(int Col=0;Col<C::Cols;++Col){
   const auto Base=C::Plan(Col,20);
   const auto Ready=C::CompletePath(Col,20,10);
   for(int I=0;I<C::Steps;++I){
    const int N=C::Nodes+3*I+Col;
    const auto Learn=C::Grow(Base,N,10,true);
    const auto Code=C::SelectEcho(Ready,Col,I);
    const int Pins=C::PutShape(C::PutPin(0,Col,I),Col,2);
    if(!C::Trained(Learn,N)||C::Depth(Learn,Col)!=I+1||C::Echo(Learn,Col)!=I||
       C::Echo(Code,Col)!=I||C::Chosen(Code,Col)!=I+1||
       C::SelectEcho(Code,Col,-1)!=Ready||!P->ChooseCalling(Id,Code,Pins))
     return TestTrue(TEXT("Each learned skill works as a pinned second press"),false);
    const auto Preset=FLoadoutRules::Capture(*P,0);
    FString Error;
    if(!P->ChooseCalling(Id,Base)||!FLoadoutRules::Commit(*P,Preset,Error)||P->CallingBuild()!=Code||P->CallingFocus()!=Pins)
     return TestTrue(TEXT("Save a preset with both the first and second press"),false);
    ++Restored;
    for(int Step=0;Step<=I;++Step){
     const auto Shorter=C::Prune(Code,C::Nodes+Step*C::Cols+Col);
     if(C::Chosen(Shorter,Col)||C::Echo(Shorter,Col)!=Step-1||C::Depth(Shorter,Col)!=Step||
        C::Depth(Shorter,(Col+1)%3)!=5||!C::Legal(Shorter,20))
       return TestTrue(TEXT("Refund cascades down one branch"),false);
     ++Links;
    }
   }
  }
 }
 TestTrue(TEXT("Reject stray legacy bits"),!C::Legal(1LL<<36,20)&&!C::Legal(-1,20)&&!C::Legal(C::EchoTag,20));
 TArray<uint8> Bytes;
 UGameplayStatics::SaveGameToMemory(P,Bytes);
 auto* RestoredSave=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!RestoredSave)return false;
 RestoredSave->Normalize();
 TestTrue(TEXT("All builds survive serialization"),RestoredSave->Vocation.Training==P->Vocation.Training&&
  RestoredSave->Vocation.Focus==P->Vocation.Focus&&RestoredSave->Vocation.Experience==P->Vocation.Experience);
 TestEqual(TEXT("All follow-up skills survive preset swap"),Restored,C::Count*C::Cols*C::Steps);
 AddInfo(FString::Printf(TEXT("%d routes, %d linked refunds, %d restored skills"),Checks,Links,Restored));
 return !HasAnyErrors();
}
#endif
