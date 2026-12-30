#include "Resonance.h"
#include "Counterpoint.h"
#include "Field.h"

namespace ArcPair {
const FRule* Rule(int32 A,int32 B){
 if(A<0||B<0||A>=UFluxSave::SchoolCount||B>=UFluxSave::SchoolCount||A==B)return nullptr;
 static constexpr FRule Effects[]={
  {TEXT("Plasma"),TEXT("+40% damage"),1.40f,0,0,0,0},
  {TEXT("Conduction"),TEXT("1.2s stun and +4 mana"),1,1.2f,4,0,0},
  {TEXT("Stormfang"),TEXT("+20% damage and 3% shield"),1.20f,0,0,.03f,0},
  {TEXT("Steam burst"),TEXT("+25% damage and 1s stun"),1.25f,1.f,0,0,0},
  {TEXT("Cinder hunt"),TEXT("+15% damage and 2% heal"),1.15f,0,0,0,.02f},
  {TEXT("Icefang"),TEXT("+30% damage and 0.8s stun"),1.30f,.8f,0,0,0},
  {TEXT("Riptide"),TEXT("1s stun and +3 mana"),1,1.f,3,0,0},
  {TEXT("Geyser"),TEXT("+30% damage"),1.30f,0,0,0,0},
  {TEXT("Frazil"),TEXT("1s stun and 2% shield"),1,1.f,0,.02f,0},
  {TEXT("Undertow"),TEXT("+20% damage and 2% heal"),1.2f,0,0,0,.02f},
  {TEXT("Corona"),TEXT("+20% damage and +2 mana"),1.2f,0,2,0,0},
  {TEXT("Solar flare"),TEXT("+25% damage and 0.6s stun"),1.25f,.6f,0,0,0},
  {TEXT("Moon frost"),TEXT("+15% damage and 3% shield"),1.15f,0,0,.03f,0},
  {TEXT("Night hunt"),TEXT("2% heal and +3 mana"),1,0,3,0,.02f},
  {TEXT("Spring tide"),TEXT("+25% damage and 2% shield"),1.25f,0,0,.02f,0},
  {TEXT("Storm hedge"),TEXT("+28% damage and 0.5s stun"),1.28f,.5f,0,0,0},
  {TEXT("Wildfire"),TEXT("+36% damage"),1.36f,0,0,0,0},
  {TEXT("Permafrost"),TEXT("1.1s stun and 2% shield"),1,1.1f,0,.02f,0},
  {TEXT("Briar den"),TEXT("3% heal and +2 mana"),1,0,2,0,.03f},
  {TEXT("Monsoon"),TEXT("+18% damage and +4 mana"),1.18f,0,4,0,0},
  {TEXT("Night bloom"),TEXT("+20% damage and 3% shield"),1.20f,0,0,.03f,0},
  {TEXT("Ball lightning"),TEXT("+30% damage and +2 mana"),1.30f,0,2,0,0},
  {TEXT("Flare glass"),TEXT("+32% damage and 0.4s stun"),1.32f,.4f,0,0,0},
  {TEXT("Sundog"),TEXT("+24% damage and 2% shield"),1.24f,0,0,.02f,0},
  {TEXT("Morning hunt"),TEXT("+16% damage and 3% heal"),1.16f,0,0,0,.03f},
  {TEXT("Lightwell"),TEXT("3% shield and +3 mana"),1,0,3,.03f,0},
  {TEXT("Eclipse"),TEXT("+38% damage"),1.38f,0,0,0,0},
  {TEXT("Photosynthesis"),TEXT("3% heal and +4 mana"),1,0,4,0,.03f}
 };
 const int32 Low=FMath::Min(A,B),High=FMath::Max(A,B);
 static_assert(UE_ARRAY_COUNT(Effects)==UFluxSave::SchoolCount*(UFluxSave::SchoolCount-1)/2);
 if(High>=4)return &Effects[High*(High-1)/2+Low];
 return &Effects[Low==0?High-1:Low==1?High+1:5];
}

const FRule* FMark::Apply(int32 Incoming,float Time){
 if(Incoming<0||Incoming>=UFluxSave::SchoolCount||Time<Ready)return nullptr;
 if(Time<Until){
  if(const auto* Result=Rule(School,Incoming)){
   School=INDEX_NONE;Until=0;Ready=Time+2.f;
   return Result;
  }
 }
 School=Incoming;Until=Time+3.f;return nullptr;
}

void Trigger(AField& Field,FHostile& Enemy,int32 Incoming,float& Damage){
 const int32 Opening=Enemy.Reaction.School;
 const auto* Result=Enemy.Reaction.Apply(Incoming,Field.Age);
 if(!Result){
  if(Enemy.Reaction.Until>Field.Age)Counterpoint::Mark(Field);
  return;
 }
 Damage*=Result->Multiplier;
 Enemy.Stun=FMath::Max(Enemy.Stun,Result->Stun*(Enemy.Boss()?.18f:1.f));
 const float Max=Field.P->MaxHP();
 Field.HP=FMath::Min(Max,Field.HP+Max*Result->Heal);
 Field.Shield=FMath::Max(Field.Shield,FMath::Min(Max*.5f,Field.Shield+Max*Result->Shield));
 Field.Magic.Mana=FMath::Min(Field.Magic.MaxMana,Field.Magic.Mana+Result->Mana);
 if(!Counterpoint::React(Field,Enemy.At(117),Opening,Incoming))
  Field.Flare(Enemy.At(117),FLinearColor(2.4f,.53f,1.6f),113,.27f,1,3.2f);
 Field.SpellNote=FString(Result->Name).ToUpper()+TEXT("   /   ")+Result->Effect;
 Field.SpellNoteTime=1.55f;
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPairs,"Flux.Arcanum.Reactions",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPairs::RunTest(const FString&){
 TSet<FString> Names;
 for(int32 A=0;A<UFluxSave::SchoolCount;A++)for(int32 B=0;B<UFluxSave::SchoolCount;B++){
  ArcPair::FMark Mark;
  TestTrue(TEXT("First hit primes"),Mark.Apply(A,0)==nullptr);
  TestTrue(TEXT("Same school refreshes"),Mark.Apply(A,2)==nullptr);
  const auto* Hit=Mark.Apply(B,4);
  if(A==B){TestTrue(TEXT("No self reactions"),!Hit);continue;}
  TestTrue(TEXT("Order independent"),Hit&&Hit==ArcPair::Rule(B,A));
  if(Hit)Names.Add(Hit->Name);
  TestTrue(TEXT("Rapid hits suppressed"),!Mark.Apply(A,4.2f)&&!Mark.Apply(B,4.6f));
  TestTrue(TEXT("Rearm and expire"),!Mark.Apply(A,6.1f)&&!Mark.Apply(B,9.2f));
 }
 TestEqual(TEXT("Unique pairs"),Names.Num(),28);
 return true;
}
#endif

