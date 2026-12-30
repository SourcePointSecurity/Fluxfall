#include "SpellEvolutionSwitch.h"
#if (FLUX_SPELL_EVOLUTIONS && WITH_DEV_AUTOMATION_TESTS) || defined(FLUX_EVOLUTION_PROBE)
#include "SpellEvolutionMotion.h"
#include "SpellEvolutionDesk.h"
#include <limits>
#include <cstring>
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace SpellEvo::Audit
{
 struct FTrial
 {
  int Checks=0,Line=0,Builds=0,Timelines=0,Frames=0,Peak=0,Combos=0,Matrix=0;
  const char* Why="";
  bool Assert(bool Yes,int I,const char* Message){
   ++Checks;
   if(!Yes){Line=I;Why=Message;}
   return Yes;
  }
 };
 constexpr int Full(int Which,int Mode,int Fin){
  return Place(Place(Place(0,0,Which,2),1,Mode,2),2,Fin,3);
 }
 static bool Near(float V,float W){return std::abs(V-W)<.0005f;}
 static bool ValidInk(const Motion::FStroke& S){
  return S.A.Length2()<1800.*1800.&&S.B.Length2()<1800.*1800.&&
   S.Width>0&&S.Width<=33.&&S.Light>0&&S.Light<=1.&&S.Height>=0&&S.End>=0;
 }
 bool Test(FTrial& T)
 {
  #define EVO_ASSERT(expr) if(!T.Assert(bool(expr),__LINE__,#expr))return false
  const auto Inf=std::numeric_limits<float>::infinity();
  const auto Nan=std::numeric_limits<double>::quiet_NaN();
  EVO_ASSERT(!Legal(-1)&&!Legal(-7)&&!Legal(512)&&!Legal(2147483647)&&Legal(0,0));
  EVO_ASSERT(MinXP(3)==100&&MinXP(6)==400&&MinXP(10)==1080&&MinXP(14)==2080&&MinXP(18)==3400);
  EVO_ASSERT(Budget(12)==5&&Budget(18)==7&&Budget(300)==7&&Next(2)==3&&Next(17)==18&&Next(18)==0);
  const int Keys[]={1,2,3,4,6,8,10,14,18};
  const int Expected[]={1,1,3,5,19,31,119,179,227};
  for(int K=0;K<9;++K){
   const int MK=Keys[K];
   int N=0;
   for(int Code=-2;Code<515;++Code){
    const int Repair=Clean(Code,MK);
    EVO_ASSERT(Legal(Repair,MK)&&Spent(Repair)<=Budget(MK)&&Repair==Clean(Repair,MK));
    if(!Legal(Code,MK))continue;
    ++N;
    EVO_ASSERT(Required(Code)<=MK&&Required(Code)>=0);
    for(int J=0;J<Nodes;++J){
     auto Up=Train(Code,MK,J),Down=Refund(Code,J);
     EVO_ASSERT(Legal(Up,MK)&&Legal(Down,MK)&&Spent(Down)<=Spent(Code));
     EVO_ASSERT(Spent(Up)>=Spent(Code)&&Spent(Up)<=1+Spent(Code));
     if(Step(Code,MK,J)==EStep::Swap){
      EVO_ASSERT(Pick(Up,J)==Pick(Code,J^1)&&Spent(Up)==Spent(Code));
      EVO_ASSERT(Train(Up,MK,J^1)==Code);
     }
     if(Pick(Code,J)==1){
      for(int R=J/2;R<Rows;++R)EVO_ASSERT(Rank(Down,R)==0);
     }
     EVO_ASSERT(Refund(Down,99)==Down&&Train(Code,MK,-1)==Code);
     EVO_ASSERT(Legal(Illustrate(Code,J))&&Pick(Illustrate(Code,J),J)>0);
    }
   }
   EVO_ASSERT(N==Expected[K]);
  }
  FDraft Page;
  Page.Show(2,18,0,false);
  EVO_ASSERT(Page.CanEdit()&&!Page.Dirty()&&Page.Left()==7);
  EVO_ASSERT(Page.Change(Train(Page.Code,18,0))&&Page.Dirty()&&Page.Base==0);
  EVO_ASSERT(!Page.Request(1)&&Page.Confirm()&&Page.Leaving==1&&!Page.Change(0));
  Page.Cancel();
  EVO_ASSERT(!Page.Confirm()&&Page.Change(0)&&Page.Request(Back));
  Page.Show(4,10,0,true);
  EVO_ASSERT(Page.Open()&&!Page.Change(1)&&!Page.Dirty());
  Page.Show(0,3,1,false);
  EVO_ASSERT(Page.Left()==0&&Page.Preview()==1);
  Page.Show(0,4,1,false);
  EVO_ASSERT(Page.Left()==1&&Page.Preview()==2);
  Page.Show(0,4,1,true);
  EVO_ASSERT(Page.Left()==1&&Page.Preview()==1);
  Page.Show(-1,1,0,false);
  EVO_ASSERT(!Page.Open());
  FLatch L;
  EVO_ASSERT(!L.Read(0,-1,false)&&!L.Read(0,0,false)&&L.Read(0,-.86,false)==-2);
  EVO_ASSERT(!L.Read(0,-1,false)&&!L.Read(0,0,false)&&!L.Read(.9,0,true)&&!L.Read(.9,0,false));
  EVO_ASSERT(!L.Read(0,0,false)&&L.Read(0,1,false)==2);
  EVO_ASSERT(!L.Read(0,0,false)&&!L.Read(1,-1,false)&&!L.Read(0,-1,false));
  EVO_ASSERT(!L.Read(0,0,false)&&L.Read(.8,.15,false)==1);
  EVO_ASSERT(Neighbor(0,0,-1)==4&&Neighbor(5,1,0)==4&&Neighbor(2,0,1)==4&&Wrap(0,-1)==7);
  FRect UI[19]={Learn,Apply,Reset,Undo,Exit};
  for(int I=0;I<Schools;++I)UI[5+I]=Tab(I);
  for(int J=0;J<Nodes;++J)UI[13+J]=Tile(J);
  for(int I=0;I<19;++I){
   const auto A=UI[I];
   EVO_ASSERT(A.Has(A.X+A.W/2,A.Y+A.H/2)&&A.X>=30&&A.Y>=25&&A.X+A.W<1250&&A.Y+A.H<697);
   for(int J=I+1;J<19;++J){
    const auto B=UI[J];
    EVO_ASSERT(A.X+A.W<=B.X||B.X+B.W<=A.X||A.Y+A.H<=B.Y||B.Y+B.H<=A.Y);
   }
  }
  constexpr FPlan Bolt{0,Full(0,0,0)},LinkBolt{0,Full(1,1,1)},Fang{3,Full(0,0,1)};
  const FContact Healthy{900,1000,1530,false,false,false},Hurt{480,1000,530,false,true,false},
   Elite{250,1000,450,true,false,false},Sealed{800,1000,130,false,false,true};
  EVO_ASSERT(Near(Damage(Bolt,100,Healthy,false),51.84f));
  EVO_ASSERT(Near(Damage(LinkBolt,100,Healthy,true),45.12f));
  EVO_ASSERT(Near(Damage(Fang,100,Hurt,false),87.9336f));
  EVO_ASSERT(Near(Damage(Fang,1.e5f,Healthy,false),150.f));
  EVO_ASSERT(Near(Damage(Fang,1.e5f,Elite,false),3.6f)&&Near(Damage(Fang,1.e5f,Elite,true),2.3f));
  EVO_ASSERT(!Damage(Fang,Inf,Hurt,false)&&!Damage(Fang,330,Sealed,false)&&!Damage(Bolt,120,Healthy,true));
  EVO_ASSERT(Near(Status(Bolt,false).Volt,1.5f)&&Near(Status({1,Full(0,1,1)},false).Pull,-1.2f));
  EVO_ASSERT(Near(Status({6,Full(1,0,1)},true).Bind,.55f));
  constexpr FPlan PlainBolt{0,1},PlainRing{1,1};
  const FBeat Rail{PlainBolt},Ring{PlainRing};
  EVO_ASSERT(Rail.Trace(0).Contains({420.,0},0)&&!Rail.Trace(0).Contains({0,420.},0));
  EVO_ASSERT(Rail.Trace(1).Contains({0,420.},0)&&!Rail.Trace(1).Contains({0,420.},213));
  EVO_ASSERT(!Ring.Trace(2).Contains({0,0},0)&&Ring.Trace(2).Contains({330,0},0));
  EVO_ASSERT(!Ring.Trace(2).Contains({455,0},0)&&!Ring.Trace(-1).Count&&!Ring.Trace(3).Count);
  const FBeat Gap{LinkBolt,true,550.};
  EVO_ASSERT(Gap.Trace(0).Contains({-470.,30.},60)&&!Gap.Trace(0).Contains({180.,30.},0));
  // The real-world probe uses a center target and two lateral guards.
  // A link cast at the same foe has zero longitudinal span. Rings and
  // cages must still cross a guard, while leaving a hole in the center.
  for(int Kind=0;Kind<24;++Kind){
   const bool Reply=Kind>=16;
   const int Id=Reply?Kind-16:Kind/2;
   const int Path=Reply?Place(Place(1,1,0,1),2,1,1):Place(0,0,Kind%2,2);
   const FBeat Arc{{Id,Path},Reply,0.};
   const double Offset=Reply?229.:124.;
   bool Center=false,SideHit=false;
   for(int J=0;J<Arc.Steps();++J){
    Center|=Arc.Trace(J).Contains({},0);
    SideHit|=Arc.Trace(J).Contains({0,Offset},0)||Arc.Trace(J).Contains({0,-Offset},0);
   }
   EVO_ASSERT(Arc.Form()==Kind&&(Center||SideHit));
   if(Kind==18||Kind==22)EVO_ASSERT(!Center&&SideHit);
  }
  const float Solo[]={1.1f,.07f,8.f,.04f,1.1f,11.f,.04f,1.2f};
  unsigned Mask=0;
  for(int Id=0;Id<Schools;++Id){
   for(int NodeId=0;NodeId<Nodes;++NodeId){
    const auto& Card=Choice(Id,NodeId);
    EVO_ASSERT(std::strlen(Card.Name)<=18&&std::strlen(Card.Text)<=110);
    for(int Prior=0;Prior<Id*Nodes+NodeId;++Prior)
     EVO_ASSERT(std::strcmp(Card.Name,Choice(Prior/Nodes,Prior%Nodes).Name)!=0);
   }
   const FPlan Base{Id,Full(0,1,0)},Connect{Id,Full(1,1,1)};
   FTally Pay;
   EVO_ASSERT(!Pay.Confirm(Sealed,10)&&!Pay.Confirm(Hurt,0)&&!Pay.Confirm(Hurt,Inf));
   EVO_ASSERT(!Pay.Finish(Base,false).Any()&&!Pay.Paid);
   EVO_ASSERT(Pay.Confirm(Hurt,1)&&!Pay.Finish(Base,true).Any());
   if(Id!=5)EVO_ASSERT(Pay.Confirm(Healthy,1));
   const auto Gift=Pay.Finish(Base,false);
   EVO_ASSERT(Gift.Any()&&Pay.Paid&&!Pay.Finish(Base,false).Any());
   EVO_ASSERT(Near(Solo[Id],Gift.Health+Gift.Ward+Gift.Cool+Gift.Dash+Gift.Mana));
   for(int J=0;J<Schools;++J){
    FStamp Lead{Connect,5,100},NextCast{{J,0},7,100},Late{{J,1},6,100};
    FLink Link;
    EVO_ASSERT(!Link.Open(Lead,5)&&Lead.Take()&&!Lead.Take()&&Link.Open(Lead,6)&&!Link.Open(Lead,6));
    EVO_ASSERT(!Link.Answers(NextCast,1)&&Late.Take()&&!Link.Answers(Late,1)&&NextCast.Take());
    EVO_ASSERT(!Link.Answers(NextCast,-1)&&!Link.Answers(NextCast,ReplyRadius*ReplyRadius+.01));
    EVO_ASSERT(Link.Answers(NextCast,ReplyRadius*ReplyRadius)==(Id!=J));
    Link.Age(-1);Link.Age(Nan);Link.Age(Inf);
    EVO_ASSERT(Link.Left==ReplyTime);
    for(int Hz:{20,60,144}){
     FLink Copy=Link;
     for(int I=1;I<int(ReplyTime*Hz);++I)Copy.Age(1./Hz);
     EVO_ASSERT(Copy.Live());
     Copy.Age(1./Hz);
     EVO_ASSERT(!Copy.Live()&&!Copy.Answers(NextCast,1));
    }
    int Ink=0;
    auto Trace=[&](const Motion::FStroke& S){if(ValidInk(S))++Ink;};
    const int Pieces=Motion::Mark(Link,false,Trace);
    EVO_ASSERT(Ink==Pieces&&Pieces<=Motion::ForLink);
    Link.Age(ReplyTime);
    EVO_ASSERT(!Link.Live()&&!Link.Answers(NextCast,0));
    if(Id!=J)++T.Combos;
   }
   for(int Word=1;Word<=Limit;++Word){
    if(!Legal(Word))continue;
    const FPlan Plan{Id,Word};
    EVO_ASSERT(Plan.Set()&&Plan.Sound()>=1512&&Plan.Sound()<=1527);
    EVO_ASSERT(Plan.Count(false)<=MaxContacts&&Plan.Count(false)>=4);
    ++T.Builds;
    for(int Part=0;Part<=int(Plan.Relay());++Part){
     const FBeat Shape{Plan,Part>0,432.};
     EVO_ASSERT(Shape.Active()&&Shape.Life()>.35&&Shape.Life()<1.23&&Shape.Steps()<=7);
     Mask|=1u<<Shape.Form();++T.Matrix;
     for(int I=0;I<Shape.Steps();++I){
      const auto Area=Shape.Trace(I);
      EVO_ASSERT(Area.Count>0&&Area.Count<=MaxBands&&Shape.At(I)>Shape.At(I-1));
      for(int J=0;J<Area.Count;++J){
       const auto& B=Area.Areas[J];
       EVO_ASSERT(B.A.Length2()<1.e6&&B.B.Length2()<1.e6&&B.Width>B.Hole);
       const auto Point=B.Ring()?B.A+FPoint{.5*(B.Width+B.Hole),0.}:Mix(B.A,B.B,.5);
       EVO_ASSERT(Area.Contains(Point,0.)&&!Area.Contains({1999.,1999.},0.));
      }
     }
     for(int Hz:{20,30,60,90,144,240}){
      FTimer Clock{Shape};
      Clock.Step(Inf);Clock.Step(-1.);Clock.Step(Nan);
      EVO_ASSERT(Clock.Age==0&&Clock.Take()<0);
      int Count=0;
      for(int I=0;I<Hz*2&&!Clock.Done();++I){
       Clock.Step(1./Hz);
       for(int K=Clock.Take();K>=0;K=Clock.Take()){
        EVO_ASSERT(K==Count&&Clock.Age+1.e-6>=Shape.At(K));++Count;
       }
      }
      EVO_ASSERT(Clock.Done()&&Count==Shape.Steps()&&Clock.Take()==-1);
      ++T.Timelines;
     }
     if(Part&&Word!=Connect.Code)continue;
     if(!Part&&Plan.Last()>0)continue;
     for(int Tick=-1;Tick<=40;++Tick){
      bool Sound=true;
      auto Trace=[&](const Motion::FStroke& S){Sound&=ValidInk(S);};
      const int Segments=Motion::Draw({Shape,Shape.Life()*Tick/40.,Tick<0},Trace);
      EVO_ASSERT(Sound&&Segments>=0&&Segments<=Motion::PerMove);
      if(Tick>0&&Tick<36)EVO_ASSERT(Segments>0);
      if(Segments>T.Peak)T.Peak=Segments;
      ++T.Frames;
     }
    }
   }
  }
  EVO_ASSERT(T.Builds==1808&&T.Combos==56&&Mask==0xffffffu);
  #undef EVO_ASSERT
  return true;
 }
}
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEvolutionLogic,"Flux.Spells.EvolutionLogic",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxEvolutionLogic::RunTest(const FString&)
{
 SpellEvo::Audit::FTrial T;
 if(!SpellEvo::Audit::Test(T)){
  AddError(FString::Printf(TEXT("Evolution rule line %d after %d checks %s"),T.Line,T.Checks,ANSI_TO_TCHAR(T.Why)));
  return false;
 }
 AddInfo(FString::Printf(TEXT("Evolution rules %d builds, %d timelines, %d frames, %d links, %d checks"),
  T.Builds,T.Timelines,T.Frames,T.Combos,T.Checks));
 return true;
}
#endif
#endif
