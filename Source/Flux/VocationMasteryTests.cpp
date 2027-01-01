#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "VocationTalents.h"
#include "VocationDesk.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCallingMasteryChecks,"Flux.Classes.Mastery",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCallingMasteryChecks::RunTest(const FString&)
{
 namespace M=FluxMastery;
 namespace C=FluxClasses;
 for(int Step=1;Step<M::MaxRank;++Step){
  if(M::Target(Step)+M::Cost(Step)!=M::Target(Step+1)||M::Rank(M::Target(Step))!=Step||
    M::Rank(M::Target(Step+1)-1)!=Step)return TestTrue(TEXT("Rank boundaries"),false);
 }
 TestTrue(TEXT("Clamped experience"),M::Advance(-1,0)==0&&M::Advance(345,MAX_int32)==M::Full&&
  M::Advance(M::Full,91)==M::Full&&M::Advance(90,-400)==90&&M::Rank(-5)==1);
 auto* P=NewObject<UFluxSave>();
 TSet<FString> Emblems;
 TSet<int> Models,Edges,Plates,Spells;
 int Bindings[EdgeLaw::Families-EdgeLaw::Classic]{};
 for(int Id=0;Id<C::Count;++Id){
  const auto& K=M::Kits[Id];
  if(!P->ChooseCalling(Id,0)||P->ClassRank()!=1||P->ClassPoints()!=1||
   K.Main==K.Alt||K.Spell==K.Second||!UndertowPlate::Valid(K.Plate)||K.Edge<0||K.Edge>=8||K.Spell<0||K.Spell>=8||K.Second<0||K.Second>=8)
   return TestTrue(TEXT("Valid independent class"),false);
  const int SecondBlade=M::Companion(Id);
  if(SecondBlade<EdgeLaw::Dawnwheel||SecondBlade>=EdgeLaw::Families||SecondBlade==K.Edge)
    return TestTrue(TEXT("Distinct second technique match"),false);
  const int ThirdBlade=M::Armature(Id);
  if(ThirdBlade<EdgeLaw::Classic||ThirdBlade>=EdgeLaw::Families||ThirdBlade==SecondBlade||ThirdBlade==K.Edge)
    return TestTrue(TEXT("Independent Armature technique match"),false);
  const int FourthBlade=M::TideBlade(Id);
  if(ThirdBlade>=EdgeLaw::Shunt||FourthBlade<EdgeLaw::Shunt||FourthBlade>=EdgeLaw::Families)
    return TestTrue(TEXT("A distinct fourth weapon match"),false);
  Edges.Add(FourthBlade);
  ++Bindings[FourthBlade-EdgeLaw::Classic];
  ++Bindings[ThirdBlade-EdgeLaw::Classic];
  Edges.Add(SecondBlade);Edges.Add(ThirdBlade);
  Emblems.Add(ANSI_TO_TCHAR(K.Mark));Edges.Add(K.Edge);Plates.Add(K.Plate);Spells.Add(K.Spell);Spells.Add(K.Second);
  P->Plate=K.Plate;
  const auto Before=P->Skills();
  const float SpellBase=P->Spell(K.Spell).Damage;
  if(!P->Vocation.Gain(Id,M::Full)||P->Vocation.Gain(Id,1)||P->ClassRank()!=M::MaxRank||P->ClassPoints()!=6||
    P->ClassEdgePower(K.Edge*EdgeLaw::Variants)<1.089f||!FMath::IsNearlyEqual(P->Skills().Incoming,Before.Incoming*.95f,.0001f)||
    !FMath::IsNearlyEqual(P->Spell(K.Spell).Damage,SpellBase*1.09f,.001f))
    return TestTrue(TEXT("Rank cap, armor, melee and school bonus"),false);
  for(int Kind=0;Kind<EdgeLaw::Families;++Kind){
   const bool Fits=K.Edge==Kind||Kind==SecondBlade||Kind==ThirdBlade||Kind==FourthBlade;
   if(M::Edge(Id,Kind)!=Fits||!FMath::IsNearlyEqual(P->ClassEdgePower(Kind*EdgeLaw::Variants+11),Fits?1.09f:1.f,.0001f))
    return TestTrue(TEXT("All four class melee families use a single affinity bonus"),false);
  }
  for(int G=0;G<P->GunCount();++G){
   const int Model=P->Gun(G).Model;
   const bool Match=M::Gun(Id,Model);
   FFluxSkills Out;P->ApplyClass(G,Out);
   if(!FMath::IsNearlyEqual(Out.Power,Match?1.09f:1.f,.0001f))
    return TestTrue(TEXT("Equipped or stowed gun must use its own family"),false);
   if(Match)Models.Add(Model);
  }
  if(!P->ChooseCalling(Id,C::Plan(Id%3,6))||P->ChooseCalling(Id,C::Plan(0,7)))
   return TestTrue(TEXT("Rank bonus points limited"),false);
 }
 TestEqual(TEXT("Different class crests"),Emblems.Num(),int(C::Count));
 TestEqual(TEXT("All models have a match"),Models.Num(),M::Models);
 TestEqual(TEXT("All melee families"),Edges.Num(),EdgeLaw::Families);
 for(int I=EdgeLaw::Classic;I<EdgeLaw::Families;++I)
  TestEqual(TEXT("Even class matches per mechanical family"),Bindings[I-EdgeLaw::Classic],int(C::Count)/(I<EdgeLaw::Shunt?12:6));
 TestEqual(TEXT("All schools"),Spells.Num(),8);
 TestEqual(TEXT("All plates"),Plates.Num(),int(UndertowPlate::Count));
 P->Vocation.PoweredId=P->Calling();
 TArray<uint8> Stream;UGameplayStatics::SaveGameToMemory(P,Stream);
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Stream));
 if(!Q)return TestTrue(TEXT("Deserialize"),false);
 TestTrue(TEXT("Active power is never part of a save"),Q->Vocation.PoweredId==-1);
 Q->Vocation.Repair(Q->Spec,Q->Level);
 TestTrue(TEXT("Rank points survive a reload"),Q->Vocation.Experience==P->Vocation.Experience&&Q->Vocation.Training==P->Vocation.Training);
 Q->Vocation.Experience[0]=-1;
 Q->Vocation.Experience[1]=MAX_int32;
 Q->Vocation.Repair(Q->Spec,Q->Level);
 TestTrue(TEXT("Repair damaged entries separately"),Q->ClassRank(0)==1&&Q->ClassRank(1)==30&&C::Spent(Q->Vocation.Code(0))==1&&C::Spent(Q->Vocation.Code(1))==6);
 for(int I=0;I<C::Count;++I)for(int DX:{-1,1}){
  const int Across=FClassDesk::Move(I,4,C::Count,DX,0),Along=FClassDesk::Move(I,4,C::Count,0,DX);
  if(!C::Valid(Across)||!C::Valid(Along)||FClassDesk::Move(Across,4,C::Count,-DX,0)!=I||FClassDesk::Move(Along,4,C::Count,0,-DX)!=I)
   return TestTrue(TEXT("Gallery skips empty cells and wraps reversibly"),false);
 }
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOldClassArchive,"Flux.Classes.LegacyTwentyThree",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOldClassArchive::RunTest(const FString&)
{
 namespace M=FluxMastery;
 namespace C=FluxClasses;
 auto* Legacy=NewObject<UFluxSave>();
 Legacy->CampaignSeed=1923;
 Legacy->Vocation.Repair(Legacy->Spec,Legacy->Level);
 Legacy->Level=225;
 auto& V=Legacy->Vocation;
 // Preserve independent class XP and pinned ranks. This intentionally
 // serializes the old array lengths instead of forging a version field.
 for(int I=0;I<C::Original;++I){
  const int Col=I%C::Cols;
  V.Gain(I,M::Full-I*47);
  const int Pins=C::PutShape(C::PutPin(0,Col,2),Col,1+I%2);
  if(!Legacy->ChooseCalling(I,C::Plan(Col,C::Budget),Pins))return TestTrue(TEXT("Prepared original training"),false);
 }
 V.Experience.SetNum(C::Original);V.Training.SetNum(C::Original);V.Focus.SetNum(C::Original);
 V.PoweredId=C::Demolitionist;
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(Legacy,Bytes))return TestTrue(TEXT("In-memory legacy save"),false);
 auto* Upgraded=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Upgraded)return TestTrue(TEXT("In-memory legacy reload"),false);
 Upgraded->Vocation.Repair(Upgraded->Spec,Upgraded->Level);
 auto& After=Upgraded->Vocation;
 if(After.Selected!=C::Demolitionist||After.PoweredId!=INDEX_NONE||
    After.Experience.Num()!=C::Count||After.Focus.Num()!=C::Count||After.Training.Num()!=C::Count)
  return TestTrue(TEXT("Appended new classes without changing original selection"),false);
 for(int I=0;I<C::Count;++I){
  if(After.XP(I)!=V.XP(I)||After.Code(I)!=V.Code(I)||After.FocusOf(I)!=V.FocusOf(I))
   return TestTrue(TEXT("Preserved every rank, training plan and pin"),false);
 }
 // A damaged old identifier in the newly allocated range has no claim
 // on the new slot. Real selections write the expanded arrays on Set().
 for(int I=C::Original;I<C::Count;++I){
  auto Damaged=V;
  Damaged.Selected=I;
  Damaged.Repair(C::Base(I),225);
  if(Damaged.Selected!=C::Base(I))return TestTrue(TEXT("Legacy selection repaired to foundation"),false);
  if(!Upgraded->ChooseCalling(I,0))return TestTrue(TEXT("Starter access for expanded class"),false);
  After.Repair(Upgraded->Spec,225);
  if(After.Selected!=I||After.XP(I)||After.Code(I)||After.FocusOf(I))
   return TestTrue(TEXT("Valid new selection survives repair"),false);
 }
 After.Training[C::Original]=-1;
 After.Focus[C::Original]=MAX_int32;
 After.Experience[C::Original]=MAX_int32;
 After.Repair(Upgraded->Spec,225);
 TestTrue(TEXT("Repair damaged tail independently"),After.Selected==C::Stormpilot&&
  !After.Code(C::Original)&&!After.FocusOf(C::Original)&&After.XP(C::Original)==M::Full&&
  After.XP(0)==V.XP(0)&&After.Code(C::Demolitionist)==V.Code(C::Demolitionist));
 return !HasAnyErrors();
}
#endif
