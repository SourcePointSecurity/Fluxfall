#include "RuneRules.h"
#include "EdgeArtsBook.h"
#include "AcousticBank.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRunes,"Flux.Melee.SecondContact",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRunes::RunTest(const FString&)
{
 namespace R=RuneArms;
 namespace E=EdgeArts;
 int Shapes=0;
 for(int Item=0;Item<EdgeLaw::Count;Item++)for(int Route=0;Route<=E::Mask;++Route)
  for(int Rank:{0,E::Root(E::Signature)-1,E::Root(E::Signature),EdgeLaw::MaxXP})
   for(const auto Use:{E::EUse::Ordinary,E::EUse::Technique,E::EUse::Counter}){
    const E::FStroke S{Use,Item,E::Repair(Route,Rank),Rank,true};
    const auto Rule=R::Rule(S);
    const bool Valid=S.Live()&&S.Family()>=8&&S.Family()<EdgeLaw::Classic;
    if(!Valid){
     if(Rule.Seconds||Rule.Block||Rule.Limit||Rule.Power)return TestTrue(TEXT("No stray effects"),false);
     continue;
    }
    ++Shapes;
    const auto Base=R::Table[S.Mode()-R::Skip];
    const bool Block=S.Family()==EdgeLaw::Rook;
    const bool Lamp=S.Mode()==R::Lamp;
    const bool Bloom=S.Family()==EdgeLaw::Censer&&S.Path(0);
    if((Rule.Block>0)!=Block||Rule.Radius!=Base.Radius+(Bloom?90.f:0.f)||
       (Rule.Seconds>2.f)!=(Block&&S.Path(0))||Rule.Limit>5||Rule.Seconds<=0||
       !FMath::IsNearlyEqual(Rule.Power,Base.Power*(S.Counter()?.91f:1.f))||
       (Rule.Limit>0)!=(Rule.Power>0.f)||Lamp!=bool(S.Family()==EdgeLaw::Censer&&S.Mode()%2))
     return TestTrue(TEXT("Rank gate, maximum reach, counter and follow-up budgets"),false);
    E::FResult Contact;
    Contact.Record(false,false,310.,0.);
    const auto P=E::Benefits(S,Contact);
    if((S.Family()==EdgeLaw::Dawnwheel&&S.Path(1)&&P.Haste<2.f)||
       (S.Family()==EdgeLaw::Censer&&S.Path(1)&&P.Mana<11.f)||
       (S.Family()==EdgeLaw::Lash&&S.Path(1)&&!P.ReadyDash)||
       (S.Family()==EdgeLaw::Lash&&S.Path(0)&&S.Cap()<5))
     return TestTrue(TEXT("Each signature changes play"),false);
   }
 TestEqual(TEXT("All paid routes for 48 new items at four ranks"),Shapes,49152);
 TSet<int> Keys;
 for(int Family=0;Family<EdgeLaw::Families;++Family){
  if(Family==EdgeLaw::Shunt&&!TestEqual(TEXT("Legacy attack cues preserved"),Keys.Num(),120))return false;
  for(int I=0;I<4;++I)Keys.Add(EdgeLaw::Sound(Family,false)+I);
  if(EdgeLaw::Mechanical(Family)){
   if(!TestTrue(TEXT("Heavy technique reuses the matching attack and contact pair"),
     EdgeLaw::Sound(Family,true)==EdgeLaw::Sound(Family,false)+1))return false;
  }else for(int I=0;I<2;++I)Keys.Add(EdgeLaw::Sound(Family,true)+I);
 }
 // Four physical sounds per family and two additional technique sounds
 // on each classic family. Mechanical arts share the heavy contact pair.
 TestEqual(TEXT("Attack cue isolation"),Keys.Num(),EdgeLaw::Families*4+EdgeLaw::Classic*2);
 for(int I=2814;I<=2837;++I)
  if(!TestTrue(TEXT("Dedicated coastal cue"),Keys.Contains(I)))return false;
 for(int I:Keys)if(I<0||I>=FluxAcoustic::Total)return TestTrue(TEXT("Every cue is admitted"),false);
 TestTrue(TEXT("No extra armor bypass"),R::After(-1.f,.6f,true)==-1.f&&
  FMath::IsNearlyEqual(R::After(100.f,.60f,true),76.f)&&FMath::IsNearlyEqual(R::After(100.f,.35f,false),65.f)&&
  FMath::IsNearlyEqual(R::Force(900,1000,true),12.f)&&R::Force(900,1000,false)==900.f);
 for(int Range=10;Range<600;Range+=2)for(int FPS:{15,24,30,60,90,120,144,240}){
  float Left=Range;
  for(float Time=0.f;Time<.29f;Time+=1.f/FPS){
   const float K=R::Ease((Time+1.f/FPS)/.29f);
   const float Take=R::Draw(float(Range))*K-(Range-Left);
   const float After=Left-FMath::Min(R::Draw(Left),FMath::Max(0.f,Take));
   if(After>Left||Range-After>180.001f||After<FMath::Min(float(Range),139.999f))
    return TestTrue(TEXT("No overpull or bounce"),false);
   Left=After;
  }
  if(FMath::Abs(Left-Range+R::Draw(float(Range)))>.001f)return TestTrue(TEXT("Frame rate independent drag"),false);
 }
 return true;
}
#endif
