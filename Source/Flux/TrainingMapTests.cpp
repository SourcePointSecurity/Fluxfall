#include "TrainingMapSwitch.h"
#if (FLUX_TRAINING_MAP && WITH_DEV_AUTOMATION_TESTS) || defined(FLUX_TRAINING_MAP_PROBE)
#include "TrainingMapRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace FluxTraining::Audit
{
 struct FReport {
  int Checks=0,Boards=0,Steps=0,Subjects=0,Lists=0,Line=0;
  const char* Why="";
 };
 constexpr bool Apart(FRect A,FRect B){
  return A.X+A.W<=B.X||A.Y+A.H<=B.Y||B.X+B.W<=A.X||B.Y+B.H<=A.Y;
 }
 static bool Test(FReport& T,int Guns){
  #define MAP_REQUIRE(Q) do{++T.Checks;if(!(Q)){T.Line=__LINE__;T.Why=#Q;return false;}}while(false)
  MAP_REQUIRE(!FGoal{}.Valid(Guns));
  MAP_REQUIRE(!Known(EBoard(-1))&&!Known(EBoard::End)&&!SubjectOK(EBoard::Empty,0,Guns));
  MAP_REQUIRE(Threshold(EMeasure::SpellMK,4)==180&&Threshold(EMeasure::SpellMK,24)==5980);
  MAP_REQUIRE(Threshold(EMeasure::GunMK,8)==980&&Threshold(EMeasure::GunMK,80)==67940);
  MAP_REQUIRE(OperatorCost(1,170,3)==430&&OperatorCost(10,0,10)==0);
  MAP_REQUIRE(Next(EBoard::Calling,9)==10&&Next(EBoard::Calling,10)==12);
  MAP_REQUIRE(Next(EBoard::Doctrine,29)==30&&Next(EBoard::Doctrine,90)==0);
  MAP_REQUIRE(Next(EBoard::BladeArt,2)==3&&Next(EBoard::BladeArt,14)==15);
  MAP_REQUIRE(Next(EBoard::Gunsmith,8,8)==12&&Next(EBoard::Gunsmith,18)==0);
  MAP_REQUIRE(Next(EBoard::Fieldcraft,3)==12&&Next(EBoard::Fieldcraft,72)==0);
  MAP_REQUIRE(Next(EBoard::Verse,16)==24&&Next(EBoard::Evolution,16)==18);
  MAP_REQUIRE(Next(EBoard::Hero,8)==0&&Next(EBoard::HeroBoard,8)==10);
  MAP_REQUIRE(Next(EBoard::Legacy,45)==60&&Next(EBoard::Legacy,60)==80);
  MAP_REQUIRE(Next(EBoard::Technique,7)==8&&Next(EBoard::Technique,34)==35&&Next(EBoard::Technique,150)==0);
  MAP_REQUIRE(Next(EBoard::PowerPath,1)==2&&Next(EBoard::PowerPath,8)==18);
  for(int Index=1;Index<int(EBoard::End);++Index){
   const auto Board=EBoard(Index);
   const auto Unit=Measure(Board);
   MAP_REQUIRE(Unit!=EMeasure::Empty&&Owner(Board)!=ESubject::Empty);
   const int Start=Unit==EMeasure::Shards||Unit==EMeasure::Lessons||Unit==EMeasure::ArmorRank?0:1;
   const int First=Owner(Board)==ESubject::Pet?1:0;
   MAP_REQUIRE(SubjectOK(Board,First,Guns)&&!SubjectOK(Board,-1,Guns)&&!SubjectOK(Board,2147483647,Guns));
   const FGoal Corrupt{Board,First,2147483647};
   MAP_REQUIRE(!Corrupt.Valid(Guns));
   int Count=0;
   for(int N=First;N<=Guns+1||N<=100;++N){
    if(!SubjectOK(Board,N,Guns))break;
    MAP_REQUIRE(!FGoal({Board,N,-1}).Valid(Guns));
    MAP_REQUIRE(!FGoal({Board,N,0}).Valid(Guns));
    ++Count;++T.Subjects;
    for(int Rank=Start,Depth=0;Depth<100;++Depth){
     const int Open=Next(Board,Rank);
     const int Base=Threshold(Unit,Rank);
     FReading R{Rank,Unit==EMeasure::Level?0:Base,0,Unit==EMeasure::ArmorRank?1000:1};
     const auto Bar=Progress(Board,N,R);
     MAP_REQUIRE(Bar.Key.Target==Open&&!Bar.Tracked&&!Bar.Ready());
     if(!Open){
      MAP_REQUIRE(!Bar.Key.Valid(Guns)&&!Bar.Need&&Bar.Gap()==0);
      break;
     }
     MAP_REQUIRE(Bar.Key.Valid(Guns)&&Open>Rank&&!Bar.Complete()&&Bar.Gap()>0);
     MAP_REQUIRE(Bar.Permille()>=0&&Bar.Permille()<1000&&Bar.Need>Base);
     MAP_REQUIRE(Progress(Board,N,R,Bar.Key).Tracked&&!Progress(Board,N,R,Bar.Key).Ready());
     R.Rank=Open+1;R.XP=Unit==EMeasure::Level?0:Bar.Need+700;
     const auto Passed=Progress(Board,N,R,Bar.Key);
     MAP_REQUIRE(Passed.Ready()&&Passed.Complete()&&Passed.Key.Exact(Bar.Key)&&Passed.Permille()==1000);
     MAP_REQUIRE(!Progress(Board,N+1,R,Bar.Key).Tracked);
     R.Loan=true;MAP_REQUIRE(!Progress(Board,N,R).Key.Target);
     Rank=Open;++T.Steps;
    }
   }
   MAP_REQUIRE(Count>0);
   if(Owner(Board)==ESubject::Gun)MAP_REQUIRE(Count==Guns);
   if(Owner(Board)==ESubject::Blade)MAP_REQUIRE(Count==EdgeLaw::Families);
   if(Owner(Board)==ESubject::Spell)MAP_REQUIRE(Count==SpellEvo::Schools);
   if(Owner(Board)==ESubject::Calling)MAP_REQUIRE(Count==FluxClasses::Count);
   ++T.Boards;
  }
  const FGoal Coat{EBoard::Armor,0,4};
  MAP_REQUIRE(Coat.Valid(Guns));
  const auto Thin=Progress(EBoard::Armor,0,{3,5,0,11,100},Coat);
  MAP_REQUIRE(!Thin.Ready()&&Thin.Gap()==1&&Thin.Gate==12&&Thin.LevelGap==580);
  const auto Stock=Progress(EBoard::Armor,0,{3,8,0,11,100},Coat);
  MAP_REQUIRE(!Stock.Ready()&&Stock.Gap()==0&&Stock.Permille()==999);
  MAP_REQUIRE(Progress(EBoard::Armor,0,{4,6,0,12},Coat).Ready());
  const auto Train=Progress(EBoard::Calling,0,{1,31,1});
  MAP_REQUIRE(Train.Key.Target==3&&Train.Gap()==112);
  MAP_REQUIRE(Progress(EBoard::Calling,0,{9,0,0,225}).Key.Target==12);
  MAP_REQUIRE(Progress(EBoard::Calling,0,{9,0,0,1}).Key.Target==10);
  MAP_REQUIRE(Progress(EBoard::Calling,0,{9,0,0,225},{EBoard::Calling,0,10}).Key.Target==10);
  const auto Bond=Progress(EBoard::Pet,1,{1,17});
  MAP_REQUIRE(Bond.Key.Target==2&&Bond.Gap()==31);
  FGate G;
  G.Arm(false,true,true,.9f,.3f);MAP_REQUIRE(!G.Pad&&!G.Keys&&!G.Stick&&!G.Read(.9f,.3f,.01f));
  G.Arm(false,false,false,.9f,.3f);MAP_REQUIRE(G.Pad&&G.Keys&&!G.Stick);
  G.Arm(false,false,false,0,0);MAP_REQUIRE(G.Stick&&G.Read(.75f,0,.02f)==Visible&&!G.Read(.75f,0,.02f));
  MAP_REQUIRE(G.Read(.75f,0,.4f)==Visible&&G.Read(0,.88f,.02f)==-1&&G.Read(0,-.89f,.02f)==1);
  G.Arm(true,false,false,0,0);MAP_REQUIRE(!G.Pad&&!G.Stick&&G.Keys&&!G.Read(.8f,0,.4f));
  G.Arm(false,true,false,0,0);MAP_REQUIRE(!G.Pad&&!G.Stick);
  G.Arm(false,false,false,.94f,0);MAP_REQUIRE(G.Pad&&!G.Stick);
  G.Arm(false,false,false,.11f,.11f);MAP_REQUIRE(G.Stick&&G.Read(-.77f,0,.01f)==-Visible);
  MAP_REQUIRE(Apart(SkillButton,{613,580,300,42})&&Apart(SkillButton,{932,580,289,42}));
  MAP_REQUIRE(Apart(SkillButton,{56,511,712,62})&&Apart(SkillButton,{56,637,1166,44}));
  MAP_REQUIRE(Apart(MapButton,{46,651,190,46})&&Apart(MapButton,{444,651,190,46}));
  FRect Boxes[]={Jump,Mark,Locate,Resume,Back,Earlier,Later,Tabs(0),Tabs(1),Tabs(2),Line(0),Line(1),Line(2),Line(3),Line(4),Line(5)};
  for(const auto& A:Boxes){
   MAP_REQUIRE(A.X>=0&&A.Y>=0&&A.W>0&&A.H>0&&A.X+A.W<=1280&&A.Y+A.H<=720);
   for(const auto& B:Boxes)if(&A!=&B)MAP_REQUIRE(Apart(A,B));
  }
  FOrder List;
  FRow Rows[MaxRows]{};
  for(int N=0;N<MaxRows;++N){
   const auto B=EBoard(1+N%(int(EBoard::End)-1));
   auto& R=Rows[N];
   R.Reading={1,0,N%5,1};R.Reading.Active=N%7!=4;
   R.Bar=Progress(B,N,R.Reading);
  }
  for(int Size=0;Size<=MaxRows;++Size)for(int J=0;J<Pages;++J){
   const auto Page=EPage(J);
   List.Build(Page,Rows,Size);
   int Expected=0;
   for(int I=0;I<Size;++I)Expected+=Rows[I].Shows(Page);
   MAP_REQUIRE(Expected==List.Count&&List.Top==0);
   for(int K=0;K<List.Count;++K){
    const auto& R=Rows[List.Items[K]];
    MAP_REQUIRE(R.Shows(Page)&&List.Items[K]<Size);
    if(K)MAP_REQUIRE(R.Priority(Page)>=Rows[List.Items[K-1]].Priority(Page));
    if(Page==EPage::Spend)MAP_REQUIRE(R.Reading.Free&&R.Reading.Active);
    for(int L=0;L<K;++L)MAP_REQUIRE(List.Items[K]!=List.Items[L]);
   }
   List.Step(-1);MAP_REQUIRE(!List.Count?List.Row()==-1:List.At==List.Count-1);
   List.Step(1);MAP_REQUIRE(List.At==0);
   for(int N=0;N<200;++N){
    List.Step(N%7==1?Visible:N%9==5?-Visible:N%4==3?-1:1);
    MAP_REQUIRE(List.Top>=0&&List.At>=List.Top&&List.At<List.Top+Visible);
    MAP_REQUIRE(!List.Count?List.Row()==-1:List.At<List.Count&&List.Row()>=0&&List.Row()<Size);
   }
   ++T.Lists;
  }
  Rows[MaxRows-1].Bar.Tracked=true;
  Rows[MaxRows-1].Reading.Active=false;
  List.Build(EPage::Start,Rows,MaxRows);MAP_REQUIRE(List.Row()==MaxRows-1);
  List.Build(EPage::Milestones,Rows,MaxRows);MAP_REQUIRE(List.Row()==MaxRows-1);
  List.Build(EPage::Spend,Rows,MaxRows);
  for(int K=0;K<List.Count;++K)MAP_REQUIRE(List.Items[K]!=MaxRows-1);
  #undef MAP_REQUIRE
  return true;
 }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainingMapLogic,"Flux.Builds.TrainingMapLogic",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FTrainingMapLogic::RunTest(const FString&)
{
 FluxTraining::Audit::FReport T;
 if(!FluxTraining::Audit::Test(T,UFluxSave::GunCount())){
  AddError(FString::Printf(TEXT("Map rule at %d after %d checks %s"),T.Line,T.Checks,ANSI_TO_TCHAR(T.Why)));
  return false;
 }
 AddInfo(FString::Printf(TEXT("Training Map %d boards, %d subjects, %d promotions, %d lists, %d checks"),
  T.Boards,T.Subjects,T.Steps,T.Lists,T.Checks));
 return true;
}
#endif
#endif
