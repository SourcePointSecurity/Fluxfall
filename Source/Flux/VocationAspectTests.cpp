#include "VocationAspects.h"
#if WITH_DEV_AUTOMATION_TESTS || defined(FLUX_ASPECT_PROBE)
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <limits>
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace FluxAspects::Audit
{
 struct FResult
 {
  int Roles=0,Pairs=0,Timelines=0,Pulses=0,Points=0,Seals=0,Checks=0,Line=0;
  const char* Message="";
  bool Require(bool Success,const char* Label,int Here)
  {
   ++Checks;
   if(!Success){Line=Here;Message=Label;}
   return Success;
  }
 };
 static bool Eligible(const FluxTalents::FPrize Award)
 {
  FluxTalents::FGrant Grant;
  Grant.Award(Award);
  return Grant.HP||Grant.Guard||Grant.Ammo||Grant.Mana||Grant.Spell||Grant.Heal||
         Grant.Nova||Grant.Dash||Grant.Hero||Grant.Class||Grant.Pet||Grant.Barrier||
         Grant.Reload||Grant.Cape||Grant.Bond||Grant.Reply||Grant.Duet||Grant.Art;
 }
 bool Test(FResult& R)
 {
  #define ASPECT_REQUIRE(Cond) if(!R.Require(bool(Cond),#Cond,__LINE__))return false
  using Answer=EAnswer;
  constexpr double Bad=std::numeric_limits<double>::quiet_NaN();
  constexpr double Inf=std::numeric_limits<double>::infinity();
  ASPECT_REQUIRE(Catalogue()&&C::Original==23&&C::Count==120);
  ASPECT_REQUIRE(!Band(P::Count,0,0,0,0)&&!Band(P(-1),0,0,0,0));
  int MaxCue=1803;
  unsigned Patterns=0,Tones=0,Seals=0;
  bool Unique[C::Original][int(T::Count)][int(P::Count)]={};
  for(int I=-1;I<=C::Count;++I){
   const auto& D=Rule(I);
   FSequence Trial;
   Trial.Start(I);
   ASPECT_REQUIRE(Trial.Attached()==C::Extended(I));
   ASPECT_REQUIRE(!Trial.Released()&&!Trial.Finished()&&Trial.Take()==-1);
   ASPECT_REQUIRE(Cue(I,-1)<0&&Cue(I,4)<0);
   if(!C::Extended(I)){
    ASPECT_REQUIRE(Trial.Offer(W::Shot)==Answer::None&&Trial.Stage==0);
    ASPECT_REQUIRE(Drive(I)==I&&D.Tone==T::Count);
    if(C::Valid(I)){
     ASPECT_REQUIRE(Cue(I,0)==1223+I&&Cue(I,3)==1246+I);
     for(int K=0;K<C::Cols;++K)ASPECT_REQUIRE(FluxArts::Seal(FluxArts::Icon(I,K))==FluxArts::ESeal::None);
    }else ASPECT_REQUIRE(Cue(I,0)<0&&Cue(I,3)<0);
    continue;
   }
   ++R.Roles;
   ASPECT_REQUIRE(Drive(I)==D.Drive&&D.Drive>=0&&D.Drive<C::Original);
   auto& Used=Unique[D.Drive][int(D.Tone)][int(D.Shape)];
   ASPECT_REQUIRE(!Used);
   Used=true;
   if(I==C::Helmsman){ASPECT_REQUIRE(MaxCue==2095);MaxCue=2999;}
   for(int Event=0;Event<4;++Event)ASPECT_REQUIRE(Cue(I,Event)==++MaxCue);
   ASPECT_REQUIRE(std::strstr(D.Prompt," > ")!=nullptr);
   ASPECT_REQUIRE(Eligible({D.Gift,D.Amount})&&!FluxTalents::GiftText({D.Gift,D.Amount}).empty());
   Patterns|=1u<<int(D.Shape);
   Tones|=1u<<int(D.Tone);
   for(bool Full:{false,true}){
    const auto Elemental=Element(D.Tone,Full);
    ASPECT_REQUIRE((Elemental.Soak>0)==(D.Tone==T::Water));
    ASPECT_REQUIRE((Elemental.Burn>0)==(D.Tone==T::Fire));
    ASPECT_REQUIRE((Elemental.Arc>0)==(D.Tone==T::Volt));
    ASPECT_REQUIRE((Elemental.Chill>0)==(D.Tone==T::Frost));
    ASPECT_REQUIRE((Elemental.Impulse<0)==(D.Tone==T::Gravity));
    ASPECT_REQUIRE((Elemental.Blind>0)==(D.Tone==T::Shadow||D.Tone==T::Light));
    ASPECT_REQUIRE((Elemental.Stun>0)==(D.Tone==T::Growth||D.Tone==T::Steel));
   }
   for(int K=0;K<C::Cols;++K){
    const auto Idx=FluxArts::Icon(I,K);
    const auto Key=FluxArts::Seal(Idx);
    ASPECT_REQUIRE(Key>FluxArts::ESeal::None&&Key<FluxArts::ESeal::Count);
    ASPECT_REQUIRE(Eligible(FluxArts::Contact(Idx)));
    Seals|=1u<<int(Key);
    ++R.Seals;
   }
   for(int A=0;A<=int(W::Count);++A)for(int B=0;B<=int(W::Count);++B){
    Trial.Start(I);
    const bool First=FluxTalents::Detail::Match(D.First,W(A));
    ASPECT_REQUIRE(Trial.Offer(W(A))==(First?Answer::Prime:Answer::None));
    ASPECT_REQUIRE(Trial.Stage==int(First)&&!Trial.Released()&&Trial.Take()<0);
    const bool Second=FluxTalents::Detail::Match(First?D.Then:D.First,W(B));
    const Answer Verdict=!Second?Answer::None:First?Answer::Release:Answer::Prime;
    ASPECT_REQUIRE(Trial.Offer(W(B))==Verdict&&Trial.Released()==(First&&Second));
    ASPECT_REQUIRE(Trial.Stage==int(First)+int(Second));
    ++R.Pairs;
   }
   for(double Delta:{1./15.,1./30.,1./60.,1./144.,.417,2.}){
    Trial.Start(I);
    Trial.Advance(90.);
    ASPECT_REQUIRE(!Trial.Age&&Trial.Offer(D.First)==Answer::Prime);
    Trial.Advance(4.);
    ASPECT_REQUIRE(!Trial.Age&&Trial.Offer(D.Then)==Answer::Release);
    for(double Dt:{0.,-1.,Bad,Inf})Trial.Advance(Dt);
    ASPECT_REQUIRE(!Trial.Age&&Trial.Offer(D.Then)==Answer::None);
    int Spent=0;
    for(int Frame=0;Frame<500&&!Trial.Finished();++Frame){
     for(int Beat=Trial.Take();Beat>=0;Beat=Trial.Take()){
      ASPECT_REQUIRE(Beat==Spent&&Trial.Age+.000001>=Beat*Pattern(D.Shape).Gap);
      ++Spent;++R.Pulses;
     }
     Trial.Advance(Delta);
    }
    ASPECT_REQUIRE(Trial.Finished()&&Spent==Pattern(D.Shape).Beats&&Trial.Take()<0);
    ASPECT_REQUIRE(Trial.Offer(D.First)==Answer::None);
    Trial.Start(-1);
    ASPECT_REQUIRE(!Trial.Attached()&&!Trial.Age&&!Trial.Next&&!Trial.Stage);
    ++R.Timelines;
   }
  }
  ASPECT_REQUIRE(MaxCue==3095&&R.Roles==C::Count-C::Original);
  ASPECT_REQUIRE(Patterns==((1u<<int(P::Count))-1u)&&Tones==((1u<<int(T::Count))-1u));
  ASPECT_REQUIRE(Seals==((1u<<int(FluxArts::ESeal::Count))-2u));
  for(int Kind=0;Kind<int(P::Count);++Kind){
   const P Shape=P(Kind);
   const auto& S=Pattern(Shape);
   ASPECT_REQUIRE(!Band(Shape,-1,0,0,0)&&!Band(Shape,S.Beats,0,0,0));
   for(int Beat=0;Beat<S.Beats;++Beat){
    int Inside=0;
    ASPECT_REQUIRE(!Band(Shape,Beat,0,0,395.)&&!Band(Shape,Beat,0,0,-395.));
    for(double X:{Bad,Inf,-Inf}){
     ASPECT_REQUIRE(!Band(Shape,Beat,X,0,0)&&!Band(Shape,Beat,0,X,0)&&!Band(Shape,Beat,0,0,X));
    }
    for(int X=-3400;X<=3400;X+=50)for(int Y=-3400;Y<=3400;Y+=50){
     ++R.Points;
     if(!Band(Shape,Beat,X,Y,0))continue;
     ++Inside;
     ASPECT_REQUIRE(std::abs(X)<=S.Radius+64.&&std::abs(Y)<3400);
    }
    ASPECT_REQUIRE(Inside>0&&Inside<18000);
   }
  }
  ASPECT_REQUIRE(Band(P::Fan,0,1800,-756,0)&&!Band(P::Fan,0,1800,756,0));
  ASPECT_REQUIRE(!Band(P::Wave,0,1800,0,0)&&Band(P::Wave,3,1710,0,0));
  ASPECT_REQUIRE(Band(P::Claw,0,322,215,0)&&!Band(P::Claw,1,322,215,0));
  ASPECT_REQUIRE(Band(P::Beam,0,3000,10,0)&&!Band(P::Beam,0,-1,0,0));
  ASPECT_REQUIRE(Band(P::Torus,2,0,611,0)&&!Band(P::Torus,2,0,95,0));
  ASPECT_REQUIRE(Band(P::Javelin,2,2673,0,0)&&!Band(P::Javelin,0,2673,0,0));
  #undef ASPECT_REQUIRE
  return true;
 }
}
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAspectSequence,"Flux.Classes.Transformations",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAspectSequence::RunTest(const FString&)
{
 FluxAspects::Audit::FResult R;
 if(!FluxAspects::Audit::Test(R)){
  AddError(FString::Printf(TEXT("Transformation line %d after %d checks   %s"),R.Line,R.Checks,ANSI_TO_TCHAR(R.Message)));
  return false;
 }
 AddInfo(FString::Printf(TEXT("%d roles, %d command pairs, %d clocks, %d pulses, %d contact points, %d seals, %d checks"),
  R.Roles,R.Pairs,R.Timelines,R.Pulses,R.Points,R.Seals,R.Checks));
 return true;
}
#endif
#endif
