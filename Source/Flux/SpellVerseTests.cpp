#include "SpellVerseSwitch.h"
#if (FLUX_SPELL_VERSES && WITH_DEV_AUTOMATION_TESTS) || defined(FLUX_VERSE_PROBE)
#include "SpellVerseDesk.h"
#include "SpellVerseArt.h"
#include "SpellVerseDiagram.h"
#include <cstring>
#include <limits>
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace FluxVerses::Audit
{
 struct FTrial {
  int Checks=0,Line=0,Builds=0,Clocks=0,Frames=0,Strokes=0,Peak=0,Clipped=0,Routes=0;
  const char* Why="";
  bool Assert(bool OK,int RowNumber,const char* Message){
   ++Checks;
   if(!OK){Line=RowNumber;Why=Message;}
   return OK;
  }
 };
 static bool Near(double A,double B){return std::abs(A-B)<.00001;}
 static bool Near(FPoint A,FPoint B){return (A-B).Size2()<.0000001;}
 static bool Apart(const FBox& A,const FBox& B){
  return A.X+A.W<=B.X||A.Y+A.H<=B.Y||B.X+B.W<=A.X||B.Y+B.H<=A.Y;
 }
 constexpr FNative Base[]={
  {72,760,.14,.75,0,0,4},{130,480,.12,2.5,0,0,1},{29,720,.70,4.9,0,0,7},{50,1900,.78,10,0,0,1},
  {94,290,.1,1.25,1600,180,1},{58,390,.58,6,2400,0,2},{95,310,.42,6.5,1750,0,3},{138,33,1.16,8.5,8200,0,2}
 };
 constexpr FNative Upgraded[]={
  {133,1400,.14,1.31,0,0,8},{110,775,.12,2.5,0,0,3},{41,1190,.49,5.39,0,0,11},{59,3100,.64,14,0,0,3},
  {142,531,.1,1.05,2300,315,1},{68,558,.45,7.6,3000,0,4},{117,474,.42,8.9,1750,0,5},{182,65,.72,8.5,8200,0,4}
 };
 static FPlan Build(int Id,int Mode,int MK,int Variant){
  FPlan P{Id,Mode,MK,Variant?Upgraded[Id]:Base[Id]};
  if(Id>=4)P.Cast.Mode=Variant;
  if(Id==3)P.Cast.Wolf=P.Cast.Gift=Variant;
  P.Cast.Focused=Variant==2;
  return P;
 }
 static constexpr FSample Input() {return {{0,0,0},{1,0,0},{750,0,0},true,true,false,true};}
 static constexpr FSample Moving(double Time){
  return {{0,482.*Time,0},{1,0,0},{750,305.*Time,0},true,false,false,true};
 }
 static bool Clock(const FPlan& P,int Rate,FTrack& Scene)
 {
  if(!Scene.Begin(P,Input(),Input().Target))return false;
  const auto Read=[](const FTrack&,double At){return Moving(At);};
  const auto Beat=[](FTrack& T,const FMap& M){
   return M.Index==T.NextBeat-1&&Near(T.Plan.At(M.Index),T.Age)&&M.Limit>=1&&M.Limit<=PerBeat;
  };
  for(int N=0;N<1800&&Scene.Active();++N)if(!Step(Scene,Rate?1./Rate:9.,Read,Beat))return false;
  return !Scene.Active()&&Scene.NextBeat==P.Count()&&Near(Scene.Age,P.Life());
 }
 bool Test(FTrial& T)
 {
  #define VERSE_ASSERT(expr) if(!T.Assert(bool(expr),__LINE__,#expr))return false
  const auto Nan=std::numeric_limits<double>::quiet_NaN();
  const auto Inf=std::numeric_limits<double>::infinity();
  VERSE_ASSERT(!School(-1)&&!School(8)&&!Valid(-1)&&!Valid(3)&&!Valid(65417)&&!Valid(2147483647));
  VERSE_ASSERT(Clean(-1,999)==0&&Clean(22,999)==0&&Need(0)==0&&Need(1)==4&&Need(2)==9);
  VERSE_ASSERT(XP(4)==180&&XP(9)==880&&XP(16)==2700&&XP(24)==5980);
  VERSE_ASSERT(Rank(1,true)==24&&Rank(31,true)==31&&Rank(1,false)==1);
  VERSE_ASSERT(Next(1)==4&&Next(4)==9&&Next(15)==16&&Next(19)==24&&!Next(24)&&!Next(50000));
  VERSE_ASSERT(!FPlan{}.Ready()&&Sound(7,2)==1599&&Sound(0,1)==1584&&Sound(0,0)<0&&Sound(8,2)<0);
  VERSE_ASSERT(Entry.Y+Entry.H<Apply.Y&&Apart(Apply,Close)&&Compare.X+Compare.W<=1223);
  for(int J=0;J<Kinds;++J){
   const auto Button=Row(J);
   VERSE_ASSERT(Button.X>=55&&Button.Y>=150&&Button.Y+Button.H<=559&&Button.X+Button.W<=522);
   VERSE_ASSERT(Button.Has(Button.X,Button.Y)&&!Button.Has(Button.X+Button.W,Button.Y));
   VERSE_ASSERT(Apart(Button,Apply)&&Apart(Button,Close)&&Apart(Button,Compare));
   for(int I=0;I<J;++I)VERSE_ASSERT(Apart(Row(I),Button));
  }
  for(int Level=1;Level<=36;++Level)for(int I=0;I<Schools;++I){
   const auto& Card=Page(I);
   for(int J=0;J<I;++J)VERSE_ASSERT(std::strcmp(Card.Name,Page(J).Name)!=0);
   VERSE_ASSERT(std::strlen(Card.Name)<=13&&std::strlen(Card.Tip)<=48);
   VERSE_ASSERT(std::strcmp(Card.Option[0],Card.Option[1])!=0);
   for(int Mode=0;Mode<Kinds;++Mode){
    VERSE_ASSERT(Allowed(Mode,Level)==(Level>=Need(Mode)));
    VERSE_ASSERT(Allowed(Clean(Mode,Level),Level));
    if(!Allowed(Mode,Level))continue;
    FDesk Desk;Desk.Show(I,Level,Mode,false);
    VERSE_ASSERT(Desk.Open()&&Desk.Base==Mode&&Desk.Look==(Mode?Mode:1));
    VERSE_ASSERT(!Desk.Select(8)&&!Desk.Select(-1)&&Desk.Base==Mode);
    for(int Choice=0;Choice<Kinds;++Choice){
     Desk.Select(Choice);
     VERSE_ASSERT(Desk.Base==Mode&&Desk.Look==Choice&&Desk.PreviewMK()==Max(Need(Choice),Level));
     const bool Possible=Allowed(Choice,Level)&&Choice!=Mode;
     VERSE_ASSERT(Desk.CanApply()==Possible&&Desk.Future()==!Allowed(Choice,Level));
     if(Choice&&Level<Master){
      VERSE_ASSERT(Desk.CompareRanks()&&Desk.Projected()&&Desk.PreviewMK()==Master&&!Desk.CanApply());
      VERSE_ASSERT(!Desk.Commit()&&Desk.CompareRanks()&&!Desk.Projected()&&Desk.Base==Mode);
     }
     FDesk Copy=Desk;
     VERSE_ASSERT(Copy.Commit()==Possible&&Copy.Base==(Possible?Choice:Mode)&&!Copy.Commit());
     Copy.Show(I,Level,Mode,true);
     Copy.Select(Choice);
     VERSE_ASSERT(Copy.Locked&&!Copy.Commit()&&Copy.Base==Mode);
     ++T.Routes;
    }
    Desk.Select(0);
    VERSE_ASSERT(Desk.Move(-1)&&Desk.Look==2&&Desk.Move(1)&&Desk.Look==0);
   }
  }
  FDesk Closed;Closed.Show(-1,23,1,false);
  VERSE_ASSERT(!Closed.Open()&&!Closed.CanApply()&&!Closed.Commit());
  Closed.Show(1,2,2,false);VERSE_ASSERT(!Closed.Open());
  VERSE_ASSERT(!Closed.Stick.Read(.01,-.98,false)&&!Closed.Stick.Read(0,0,false));
  VERSE_ASSERT(Closed.Stick.Read(0,-.95,false)==-2&&!Closed.Stick.Read(0,-.99,false));
  VERSE_ASSERT(!Closed.Stick.Read(0,0,true)&&!Closed.Stick.Read(.93,0,false));
  VERSE_ASSERT(!Closed.Stick.Read(0,0,false)&&Closed.Stick.Read(.89,0,false)==1);
  const FPoint Origin{},Aim{1,0,0},Placed{750,0,0};
  VERSE_ASSERT(FArea::Fan(Origin,Placed,300).Touch({650,210,0}));
  VERSE_ASSERT(!FArea::Fan(Origin,Placed,300).Touch({30,176,0}));
  VERSE_ASSERT(!FArea::Fan(Origin,Placed,300).Touch({760,0,0}));
  VERSE_ASSERT(!FArea::Ring(Placed,450,198).Touch(Placed)&&FArea::Ring(Placed,450,198).Touch({1030,0,0}));
  VERSE_ASSERT(!FArea::Disk(Origin,790).Touch({1,1,396}));
  VERSE_ASSERT(FArea::Line(Origin,Placed,45).Touch({260,40,0})&&!FArea::Line(Origin,Placed,45).Touch({260,50,0}));
  VERSE_ASSERT(!FArea::Disk(Origin,Nan).Touch(Origin)&&!FArea::Disk(Placed,300).Touch({Inf,0,0}));
  VERSE_ASSERT(!FArea::Line(Origin,Placed,0).Sane()&&!FArea::Fan(Origin,Origin,300).Sane());
  FTrack State;
  FSample None=Input();None.Found=false;
  const auto Clear=[](const FTrack&,double){return Input();};
  const auto Allow=[](FTrack&,const FMap&){return true;};
  for(int I=0;I<Schools;++I){
   auto P=Build(I,1,24,0);
   VERSE_ASSERT(State.Begin(P,None,Placed)==!(I==0||I==5||I==6));
   VERSE_ASSERT(!State.Begin(P,Input(),{0,Nan,0}));
   P.Cast.Power=Inf;VERSE_ASSERT(!State.Begin(P,Input(),Placed));
   P.Cast.Power=1;P.Cast.Interval=-1;VERSE_ASSERT(!State.Begin(P,Input(),Placed));
   P.Cast.Interval=.43;P.Cast.Count=0;VERSE_ASSERT(!State.Begin(P,Input(),Placed));
   P.Cast.Count=5;P.Form=0;VERSE_ASSERT(!State.Begin(P,Input(),Placed));
  }
  const auto Storm=Build(0,1,24,0);
  VERSE_ASSERT(State.Begin(Storm,Input(),Placed)&&State.Pending()&&!State.Beat());
  VERSE_ASSERT(!Step(State,0.,Clear,Allow)&&!Step(State,-.31,Clear,Allow)&&!Step(State,Inf,Clear,Allow));
  VERSE_ASSERT(!Step(State,Nan,Clear,Allow)&&State.Age==0&&State.NextBeat==0);
  VERSE_ASSERT(!Step(State,3.,Clear,[](FTrack&,const FMap&){return false;})&&State.NextBeat==1);
  const FView Sight{Origin,Aim,0};
  VERSE_ASSERT(Priority(State,Sight,0,Placed,false,false,true)<Skip);
  VERSE_ASSERT(Priority(State,Sight,0,{-1,0,0},false,false,true)==Skip);
  VERSE_ASSERT(Priority(State,Sight,0,{5000,0,0},false,false,true)==Skip);
  VERSE_ASSERT(Priority(State,Sight,0,{0,144,0},false,false,true)==Skip);
  VERSE_ASSERT(Priority(State,Sight,0,{Nan,1,2},false,false,true)==Skip);
  State.Plan.Form=2;
  VERSE_ASSERT(Priority(State,Sight,2,{1030,0,0},false,false,false)<Priority(State,Sight,0,Placed,true,false,false));
  VERSE_ASSERT(Priority(State,Sight,1,{3100,0,0},false,false,false)==Skip);
  State.Plan=Build(3,2,24,0);
  VERSE_ASSERT(Priority(State,Sight,2,{1680,0,0},false,true,false)<Priority(State,Sight,0,Placed,false,false,false));
  VERSE_ASSERT(Priority(State,Sight,2,{2890,0,0},false,true,false)==Skip);
  State.Plan=Build(5,1,24,0);
  VERSE_ASSERT(Priority(State,Sight,1,Placed,false,false,false)==Skip);
  const auto Read=[](const FTrack&,double At){return Moving(At);};
  const auto Moon=Build(5,2,24,0);
  VERSE_ASSERT(State.Begin(Moon,Input(),Placed));
  VERSE_ASSERT(Step(State,.610,Read,Allow)&&!State.Locked&&Step(State,.045,Read,Allow)&&State.Locked);
  VERSE_ASSERT(Near(State.Focus,{750,305.*(.625+.24),0}));
  const auto Mark=State.Focus;
  VERSE_ASSERT(Step(State,.21,Read,Allow)&&Near(Mark,State.Focus)&&State.NextBeat==1);
  VERSE_ASSERT(State.Latest.Region(Mark)==0&&State.Latest.Region(Mark+FPoint{0,900,0})<0);
  // A rim hit alone may not restore a missed crater at MK 24.
  State.NextBeat=2;FEnemy OnlyRim;
  VERSE_ASSERT(State.Book.Pay(OnlyRim,1,1)&&!State.Forecast().Final&&!State.Forecast().Used);
  FEnemy Center;
  VERSE_ASSERT(State.Book.Pay(Center,0,1)&&State.Forecast().Final&&State.Forecast().Used==1);
  VERSE_ASSERT(State.Begin(Build(2,1,24,0),Input(),Placed));
  VERSE_ASSERT(Step(State,.921,Read,Allow)&&State.Painted==5&&State.Latest.Center.Y>350.);
  VERSE_ASSERT(Step(State,3.,Read,Allow)&&Near(State.Latest.Center,Placed)&&State.Latest.Final&&State.Latest.Used==2);
  VERSE_ASSERT(State.Begin(Build(2,2,24,0),Input(),Placed));
  VERSE_ASSERT(Step(State,.921,Read,Allow)&&Near(State.Latest.Center,Placed));
  VERSE_ASSERT(Step(State,3.,Read,Allow)&&State.Latest.Center.Y>540.&&State.Latest.Final);
  VERSE_ASSERT(State.Begin(Build(2,1,15,0),Input(),Placed));
  VERSE_ASSERT(Step(State,3.,Read,Allow)&&State.Latest.Used==1&&!State.Latest.Final);
  VERSE_ASSERT(State.Begin(Build(4,1,24,1),Input(),Placed)&&State.Plan.Count()==6);
  VERSE_ASSERT(Near(State.Plan.Grade(5),.55)&&Step(State,4.,Read,Allow)&&State.Latest.Used==2&&State.Latest.Final);
  VERSE_ASSERT(State.Begin(Build(4,1,24,0),Input(),Placed)&&Step(State,4.,Clear,Allow)&&!State.Latest.Final);
  VERSE_ASSERT(State.Begin(Build(6,1,24,1),Input(),Placed));
  State.NextBeat=2;State.Previous=Placed;
  VERSE_ASSERT(State.Forecast().Used==2&&Near(State.Forecast().Weight(State.Plan,1),.5));
  State.NextBeat=State.Plan.Count()-1;State.Book.Unique=2;State.NewHost=false;
  VERSE_ASSERT(!State.Forecast().Final);
  State.NewHost=true;VERSE_ASSERT(State.Forecast().Final);
  VERSE_ASSERT(State.Begin(Build(7,1,24,2),Input(),Placed));
  VERSE_ASSERT(State.Forecast().Used==2&&Near(State.Forecast().Weight(State.Plan,1),.60));
  State.NextBeat=State.Plan.Count()-1;State.Book.Unique=2;
  VERSE_ASSERT(State.Forecast().Used==2&&State.Forecast().Final&&State.Forecast().Weight(State.Plan,1)==1.);
  for(int Id:{3,5,6}){
   VERSE_ASSERT(State.Begin(Build(Id,1,24,2),Input(),Placed));
   FMap Hit;Hit.Final=true;
   FEnemy Victim;
   VERSE_ASSERT(!State.Ward(Hit,true)&&!State.Book.Hits);
   VERSE_ASSERT(State.Book.Pay(Victim,0,10.)&&Near(State.Ward(Hit,true),Id==6?.04:.05));
   VERSE_ASSERT(!State.Ward(Hit,true)&&!State.Book.Pay(Victim,0,10.));
   VERSE_ASSERT(State.Book.Pay(Victim,1,10.)&&Near(State.Ward(Hit,true),Id==5?.05:0.));
   VERSE_ASSERT(State.Book.Pay(Victim,2,10.)&&!State.Ward(Hit,true));
  }
  VERSE_ASSERT(State.Begin(Build(3,1,24,0),Input(),Placed));
  FMap Warning;Warning.Final=true;FEnemy Calm;
  VERSE_ASSERT(State.Book.Pay(Calm,0,.5)&&!State.Ward(Warning,false)&&!State.Book.Reward);
  FLedger Tally;FEnemy Another;
  VERSE_ASSERT(Near(Tally.Amount(Storm,Another,0,100,true),1.75));
  VERSE_ASSERT(Near(Tally.Amount(Storm,Another,0,100,false),59.04));
  VERSE_ASSERT(Near(Tally.Amount(Storm,Another,0,30,false),34.5));
  VERSE_ASSERT(Tally.Amount(Storm,Another,-1,100,true)==0&&Tally.Amount(Storm,Another,0,Nan,true)==0);
  VERSE_ASSERT(!Tally.Pay(Another,0,0)&&!Tally.Pay(Another,1,Inf)&&!Tally.Pay(Another,2,Nan));
  VERSE_ASSERT(Tally.Pay(Another,0,1.75)&&!Tally.Amount(Storm,Another,1,100,true));
  for(int I=1;I<Victims;++I){FEnemy New;VERSE_ASSERT(Tally.Pay(New,I%3,1.));}
  FEnemy Spare;
  VERSE_ASSERT(!Tally.Amount(Storm,Spare,1,100,false)&&!Tally.Pay(Spare,1,1.));
  VERSE_ASSERT(Tally.Amount(Storm,Another,1,100,false)>0&&Tally.Unique==Victims);
  constexpr int Counts[]={5,6,5,4,5,3,3,7};
  constexpr double Contact[]={.23,.145,.92,.32,.17,.82,.34,.22};
  for(int Id=0;Id<Schools;++Id)for(int Form=1;Form<Kinds;++Form){
   VERSE_ASSERT(Sound(Id,Form)==1584+Id*2+Form-1);
   const auto Original=Build(Id,Form,24,0);
   VERSE_ASSERT(Original.Count()==Counts[Id]&&Near(Original.First(),Contact[Id]));
   FStage Gallery;
   VERSE_ASSERT(Gallery.Cast(Original,Original.Life())&&Gallery.Scene.Book.Unique>=2);
   for(int Level:{4,8,9,15,16,23,24,80})for(int Variant=0;Variant<3;++Variant){
    const auto Rule=Build(Id,Form,Level,Variant);
    if(!Allowed(Form,Level)){VERSE_ASSERT(!Rule.Ready());continue;}
    VERSE_ASSERT(Rule.Ready()&&Rule.Count()>0&&Rule.Count()<=Steps&&Rule.Life()>0.&&Rule.Life()<7.);
    VERSE_ASSERT(Rule.Reach()>0.&&Rule.Spread()>0.&&Rule.At(Rule.Count()-1)<Rule.Life());
    ++T.Builds;
    FTrack Slow;
    for(int Rate:{0,17,30,60,75,120,240}){
     VERSE_ASSERT(Clock(Rule,Rate,State));
     if(!Rate)Slow=State;
     VERSE_ASSERT(Near(State.Latest.Center,Slow.Latest.Center)&&State.Painted==Slow.Painted&&
        Near(State.Distance2,Slow.Distance2)&&State.Latest.Final==Slow.Latest.Final);
     for(int J=0;J<State.Painted;++J)VERSE_ASSERT(Near(State.Ice[J],Slow.Ice[J]));
     ++T.Clocks;
    }
    // Saturate one protected target and an entire ordinary pack.
    for(int Profile=0;Profile<3;++Profile){
     const int Width=Profile==2?18:1;
     FEnemy Live[18]{};FLedger Total;
     for(int Beat=0;Beat<Rule.Count();++Beat){
      int Used=0;
      for(int Slot=0;Slot<Width&&Used<PerBeat;++Slot){
       auto& One=Live[Slot];
       const auto Limit=Profile==0?100.:20000.;
       const auto Value=Total.Amount(Rule,One,Beat,Limit,Profile==0);
       if(!Value)continue;
       VERSE_ASSERT(Total.Pay(One,Beat,Value)&&!Total.Pay(One,Beat,Value));
       VERSE_ASSERT(Total.Unique<=Victims&&One.Used<=Rule.Cast.Power*Rule.PerTarget()+.001);
       VERSE_ASSERT(One.Used<=Limit*(Profile==0?.0175:1.15)+.001&&Total.Spent<=Rule.Cast.Power*Rule.Total()+.001);
       ++Used;
      }
     }
     VERSE_ASSERT(Total.Hits>0);
     if(Profile==0)VERSE_ASSERT(Near(Total.Spent,1.75)&&Total.Hits==1);
    }
    const auto Board=FDiagram::Frame(Rule);
    for(int Frame=0;Frame<33;++Frame){
     const bool Still=Frame==32;
     const auto Age=Still?Rule.At(0)+.073:Frame*Rule.Life()/32.;
     VERSE_ASSERT(Gallery.Cast(Rule,Age));
     const auto& Scene=Gallery.Scene;
     VERSE_ASSERT(Scene.Active()&&Board.Project(Scene.Player).Inside(19.));
     for(const auto Body:Gallery.Foes)VERSE_ASSERT(Board.Project(Body).Inside(19.));
     bool Good=true;
     const int Lines=Art::Draw(Scene,Still,[&](const Art::FStroke& S){
      ++T.Strokes;
      Good&=S.A.Sane()&&S.B.Sane()&&S.Width>0&&S.Width<=28&&S.Alpha>0&&S.Alpha<=1;
      auto A=Board.Project(S.A),B=Board.Project(S.B);
      if(!FDiagram::Cut(A,B,3.)){++T.Clipped;return;}
      Good&=A.Inside(2.99)&&B.Inside(2.99);
     });
     VERSE_ASSERT(Good&&Lines>=0&&Lines<=Art::MaxLines);
     if(Frame==0||Still)VERSE_ASSERT(Lines>16);
     T.Peak=Max(T.Peak,Lines);++T.Frames;
    }
   }
  }
  VERSE_ASSERT(T.Builds==336&&T.Clocks==2352&&T.Frames==11088&&T.Routes==2328);
  VERSE_ASSERT(T.Strokes>900000&&!T.Clipped&&T.Peak<=Art::MaxLines);
  #undef VERSE_ASSERT
  return true;
 }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpellVerseLogic,"Flux.Spells.VerseLogic",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSpellVerseLogic::RunTest(const FString&)
{
 FluxVerses::Audit::FTrial T;
 if(!FluxVerses::Audit::Test(T)){
  AddError(FString::Printf(TEXT("Spell Verses rule line %d after %d checks %s"),T.Line,T.Checks,ANSI_TO_TCHAR(T.Why)));
  return false;
 }
 AddInfo(FString::Printf(TEXT("Spell Verses %d builds, %d clocks, %d routes, %d frames, %d strokes, %d checks"),
  T.Builds,T.Clocks,T.Routes,T.Frames,T.Strokes,T.Checks));
 return true;
}
#endif
#endif
