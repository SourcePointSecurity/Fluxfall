// C++17, no Unreal runtime. Cross-check training geometry and sample isolation.
#include "ClassLabRules.h"
#include "VocationMastery.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
namespace L=FluxClassLab;
namespace C=FluxClasses;
static void Check(bool Valid,const char* Reason){
 if(!Valid){std::fprintf(stderr,"Class lab failed: %s\n",Reason);std::exit(1);}
}
int main(){
 int Paths=0,Switches=0,Locations=0,Pairs=0;
 for(int Role=0;Role<C::Count;++Role)for(int Hero=0;Hero<Crew::Count;++Hero)
 for(int Pattern=0;Pattern<L::Layouts;++Pattern)for(int Route=0;Route<=L::Custom;++Route){
  L::FCard Card;
  Card.Hero=Hero;Card.Role=Role;Card.Layout=Pattern;Card.Branch=Route;
  Card.Manual[Role]=C::Plan(Role%3,C::Budget);
  Card.Pins[Role]=C::PutPin(0,Role%3,5);
  for(int Row=1;Row<L::Rows;++Row)for(int D:{-8,-1,1,8}){
   L::FCard Copy=Card;Copy.Pick(Row,D);Check(Copy.Valid(),"cycle bounds");
   Copy.Pick(Row,-D);
   Check(Copy.Hero==Hero&&Copy.Role==Role&&Copy.Layout==Pattern&&Copy.Branch==Route,"cycle reversibility");
   ++Switches;
  }
  for(int P=1;P<=C::Budget;++P){
   const C::Code V=Card.Build(P);
   Check(C::Legal(V,P),"legal draft");
   Check(Card.Focus(P)==C::CleanFocus(V,Card.Pins[Role]),"focus cleans to active budget");
   if(Route<L::Custom)Check(C::Spent(V)==P&&C::Apex(V)==(P>=12?Route:-1),"recommended apex");
   ++Paths;
  }
 }
 L::FDesk Desk;
 Check(Desk.Loan()&&!Desk.Seat&&Desk.Index()==0,"first seat defaults to loan");
 Desk.Current().Manual[1]=C::Plan(2,20);
 Desk.Switch();
 Check(!Desk.Loan()&&Desk.Index()==3&&!Desk.Current().Manual[1],"second seat exact");
 Desk.Pick(0,1);Check(Desk.Index()==2&&Desk.Loan()&&!Desk.Current().Manual[1],"second loan isolated");
 Desk.Switch();Desk.Pick(0,-1);
 Check(Desk.Index()==1&&!Desk.Loan()&&!Desk.Current().Manual[1],"first exact isolated");
 Desk.Pick(0,1);Check(Desk.Current().Manual[1]==C::Plan(2,20),"manual plan survives");
 for(int Layout=0;Layout<L::Layouts;++Layout)for(int Hz:{20,30,60,90,120,144,180,240}){
  L::FRun Window;
  for(int Frame=0;Frame<Hz*int(L::Duration);++Frame){
   const double T=double(Frame)/Hz;
   Window.Counter(Layout,T);
   for(int I=0;I<L::Count(Layout);++I){
    const auto A=L::Place(Layout,I,T);++Locations;
    Check(A.X>=200&&A.X<=2800&&std::abs(A.Y)<=350,"walkable volume");
    const auto B=L::Place(Layout,I,T+1./Hz);
    Check(std::hypot(B.X-A.X,B.Y-A.Y)*Hz<380.,"speed limit");
    for(int J=0;J<I;++J){
     const auto Q=L::Place(Layout,J,T);++Pairs;
     Check(std::hypot(A.X-Q.X,A.Y-Q.Y)>130.,"plate separation");
    }
    const bool Trigger=Window.Hit(I,123456,T);
    if(Trigger)Check(!Window.Hit(I,123456,T),"burst cap");
   }
  }
  Check(Window.Feedback.Impacts==(Layout==L::Close?5:0),"guard drill isolation");
  Check(Window.Feedback.Breaks==L::Count(Layout)*int(L::Duration),"per-plate refractory period");
 }
 L::FRun R;
 Check(!R.Hit(-1,23,0)&&!R.Hit(5,23,0)&&!R.Hit(0,INFINITY,0)&&!R.Hit(0,-99,0),"invalid hit");
 Check(!R.Hit(0,60,0)&&R.Hit(0,45,.001)&&!R.Hit(0,1000,.1)&&R.Hit(1,100,.1),"threshold and independent targets");
 R.Dispatching=true;Check(!R.Hit(2,100,1)&&!R.Counter(L::Close,2),"non recursive");
 R.Dispatching=false;Check(!R.Hit(2,1000,15)&&!R.Counter(L::Close,17),"half-open sample");
 R.Feedback.Award((1u<<4)|(1u<<9)|(1u<<17),3.);
 Check(R.Feedback.Procs==3&&R.Feedback.Links==1&&R.Feedback.Apex==1&&R.Feedback.Last==17,"proc tally");
 std::printf("PASS Class Lab   %d paths   %d reversible picks   %d target frames   %d separations\n",Paths,Switches,Locations,Pairs);
}
