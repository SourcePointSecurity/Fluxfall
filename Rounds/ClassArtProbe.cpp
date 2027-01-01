// Portable branch casts and focus effect audit. Use --catalog for the planner.
#include "VocationArts.h"
#include "VocationShapes.h"
#include "VocationEchoes.h"
#include "VocationSeas.h"
#include "VocationCinema.h"
#include "VocationKeys.h"
#include <cctype>
#include <array>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <set>
#include <sstream>
#include <tuple>
#include <string>
namespace C=FluxClasses;
namespace A=FluxArts;
namespace T=FluxTalents;
using K=A::EAction;
using B=A::EBeat;
using S=A::ESite;
static void Check(bool Ok,const char* What,int I=-1,int N=-1){
 if(!Ok){std::cerr<<"Failed: "<<What<<" art="<<I<<" node="<<N<<"\n";std::exit(1);}
}
static bool Text(const std::string& Label,int Width,int Height){
 if(Label.empty())return false;
 for(char Ch:Label)if(Ch<' '||Ch>'~')return false;
 std::istringstream In(Label);
 std::string Word;
 int Size=0,Line=1;
 while(In>>Word){
  if(int(Word.size())>Width)return false;
  if(Size&&Size+1+int(Word.size())>Width){Size=0;++Line;}
  Size+=(Size?1:0)+int(Word.size());
 }
 return Line<=Height;
}
static std::string Manual(A::FEvent Event){
 const auto Full=A::EventText(Event);
 const auto Comma=Full.find(", ");
 Check(Comma!=std::string::npos&&Comma+2<Full.size(),"manual event phrasing");
 auto Label=Full.substr(Comma+2);
 Label[0]=char(std::toupper(static_cast<unsigned char>(Label[0])));
 return Label;
}
static void Catalog(){
 for(int Id=0;Id<C::Count;++Id)for(int Col=0;Col<C::Cols;++Col){
  const auto& Art=A::Art(Id,Col);
  std::cout<<"art\t"<<A::Icon(Id,Col)<<'\t'<<C::Roster[Id].Name<<'\t'<<T::Branch(Id,Col)<<'\t'<<Art.Name
   <<'\t'<<A::FormName(Art.Form)<<'\t'<<A::ToneName(Art.Tone)<<'\t'<<Art.Motif<<'\t'<<Art.Guide
   <<'\t'<<Art.Count<<'\t'<<Art.Reach<<'\t'<<Art.Radius<<'\t'<<Art.Span<<'\t'<<Art.CD<<'\t'<<Art.Scale
   <<'\t'<<A::EventText(Art.After)<<'\n';
  if(FluxSeas::Active(Id)){
   const auto& Chain=FluxSeas::Read(A::Icon(Id,Col));
   std::cout<<"sequence\t"<<Chain.Second<<'\t'<<FluxSeas::Effect(Chain.Action)<<'\t'
      <<Chain.Third<<'\t'<<FluxSeas::Effect(Chain.End)<<'\n';
  }
  for(int Row=0;Row<C::Rows;++Row){
   int N=Row*C::Cols+Col;
   std::cout<<"focus\t"<<N<<'\t'<<A::FocusName(Id,N)<<'\t'<<A::FocusText(Id,N,1)
    <<'\t'<<(C::Caps[Row]>1?A::FocusText(Id,N,2):"")<<'\t'<<int(A::Focus(Id,N).Action)<<'\n';
  }
  for(int Mode=1;Mode<=2;++Mode){
   const auto& Form=FluxEvolution::Read(Id,Col,Mode);
   std::cout<<"form\t"<<Mode<<'\t'<<Form.Name<<'\t'<<A::FormName(Form.Form)<<'\t'<<A::ToneName(Form.Tone)<<'\t'<<Form.Guide
    <<'\t'<<Form.Count<<'\t'<<Form.Reach<<'\t'<<Form.Radius<<'\t'<<Form.Span<<'\t'<<Form.CD<<'\t'<<Form.Scale<<'\n';
  }
  for(int Step=0;Step<C::Steps;++Step){
   const auto& Extra=FluxEncore::Skill(Id,Col,Step);
   std::cout<<"manual\t"<<Step<<'\t'<<Extra.Name<<'\t'<<Extra.Guide<<'\t'
    <<int(Extra.First.Action)<<'\t'<<Manual(Extra.First)<<'\t'<<int(Extra.Second.Action)<<'\t'<<Manual(Extra.Second);
   // Motion study in the camera plane. Positions are in thousandths of a
   // crest radius, duration in milliseconds and angular rate in degrees/s.
   for(int Side:{-1,1})for(int J=0;J<FluxEncore::Ink::Segments;++J){
    const auto L=FluxEncore::Ink::Segment(Extra,Side,J);
    std::cout<<'\t';
    for(double Value:{L.Begin.X,L.Begin.Y,L.End.X,L.End.Y,L.Travel.X,L.Travel.Y,double(L.Life),double(L.Width)})
     std::cout<<std::lround(1000*Value)<<',';
    std::cout<<int(L.Spin);
   }
   std::cout<<'\n';
  }
 }
}
static void Validate(){
 namespace Sea=FluxSeas;
 std::set<std::string> Additional;
 std::set<int> Effects,Sequences;
 int Runs=0,Labels=0,Ticks=0;
 for(int I=0;I<FluxArts::Count;++I){
  for(int Frame=CallingCinema::Frames-1;Frame>=0;--Frame){
   const int Step=Sea::PreviewStep(I,Frame,CallingCinema::Frames);
   Check(Step==(I<288?-1:Frame<39?0:Frame<59?1:2),"rehearsal in reverse",I,Frame);
   if(Step>0)Check(*Sea::Read(I).Title(Step-1)&&*Sea::Effect(Sea::Read(I).Move(Step-1)),"move overlay",I,Frame);
   ++Labels;
  }
 }
 Check(Sea::PreviewStep(359,CallingCinema::Cue+1,CallingCinema::Frames)==1&&
  Sea::PreviewStep(360,0,84)<0&&Sea::PreviewStep(288,84,84)<0&&Sea::PreviewStep(288,0,1)<0,"seek and invalid frames");
 for(int I=Sea::FirstPath;I<FluxArts::Count;++I){
  const auto& Pair=Sea::Read(I);
  Additional.insert(Pair.Second);Additional.insert(Pair.Third);
  Effects.insert(Sea::Sound(I,0));Effects.insert(Sea::Sound(I,1));
  const int Col=I%3;
  Sequences.insert(int(A::Art(I/3,Col).Form)*10000+int(Pair.Action)*100+int(Pair.End));
  for(int J=0;J<3;++J){
   const auto& Form=FluxEvolution::Read(I/3,Col,J);
   Check(Form.Form!=A::EForm::Recall,"travel input must not consume a reply",I,J);
   for(int Ms=0;Ms<=int(Form.Span*1000)+1;++Ms){
    Sea::FWindow Timing;
    const float Elapsed=Ms/1000.f;
    const auto Press=Timing.Offer(I,Elapsed,Form.Span);
    Check(Press.Ready()==Timing.Open(I,Elapsed,Form.Span),"prompt and playable time",I,Ms);
    if(Press.Pending()){
     const float Error=.1f*Press.Left-(Form.Span-Elapsed);
     Check(Press.Left>0&&Error>-.0001f&&Error<.1001f,"positive active time",I,Ms);
    }
    if(Timing.Spend(I,Elapsed,Form.Span)!=0)continue;
    ++Ticks;
    Timing.Contact(0,1);
    const auto Cool=Timing.Offer(I,Elapsed,Form.Span);
    const auto Next=Timing.Offer(I,Timing.Next,Form.Span);
    const bool Reachable=Timing.Spend(I,Timing.Next,Form.Span)==1;
    Check(Cool.Pending()==Reachable&&!Cool.Ready()&&(!Reachable||Cool.Wait==3),"follow-up wait",I,Ms);
    Check(Next.Ready()==Reachable&&Next.Charged==Reachable&&Press.Finisher==Reachable&&
     Press.ReplyOnly()!=Reachable&&!Timing.Offer(I,Form.Span,Form.Span).Pending(),"third press legality",I,Ms);
   }
  }
  for(int J=0;J<3;++J)for(int Hz:{20,30,60,90,120,240})for(bool Hit:{false,true}){
   const auto& Form=FluxEvolution::Read(I/3,Col,J);
   Sea::FWindow Timing;
   FluxPathKeys::FGrip Grip;
   int Accepted=0;
   for(int Frame=0;Frame<=Hz;++Frame){
    FluxPathKeys::FFrame Input;
    Input.Available=true;Input.Delta=1.f/Hz;
    const bool Press=Frame==0||Frame==Hz/4||Frame==Hz*2/3||Frame==Hz-1;
    Input.TopHeld=Frame<Hz;Input.TopPressed=Frame==0;Input.TopReleased=Frame==Hz;
    Input.Left=Press&&Col==0;Input.Middle=Press&&Col==1;Input.Right=Press&&Col==2;
    const auto Command=Grip.Step(Input);
    Check(!Command.Swap&&!Command.Signature&&Command.Branch==(Press?Col:-1),"held Y controller input",I);
    if(!Press)continue;
    const int Paid=Timing.Spend(I,Input.Delta*Frame,Form.Span);
    if(Paid<0)continue;
    Check(Paid==Accepted++,"stage order",I);
    Timing.Contact(Paid,Hit);
   }
   Check(Accepted==2&&Timing.Done==2&&Timing.Charged==Hit&&!Grip.Armed&&
    (Timing.Force(1)>.4f)==Hit,"two manual stages under one timer",I);
   ++Runs;
  }
 }
 Check(Additional.size()==144&&Effects.size()==144&&Sequences.size()==72&&Runs==2592,"manual chain library");
 std::cout<<"PASS path indicators: "<<Labels<<" frame labels and "<<Ticks<<" reply timings.\n";
 std::cout<<"High Seas: "<<Sequences.size()<<" combos and "<<Runs<<" timed Xbox chains.\n";
 std::set<std::string> Powers,First,Names,Guides,Motifs;
 std::set<std::tuple<A::EForm,A::ETone,A::ESeal>> Profiles;
 std::set<std::tuple<B,S,K>> Mains;
 std::set<std::tuple<A::EForm,B,S,K>> ByForm;
 std::set<K> Actions;
 std::set<S> Sites;
 std::set<A::EForm> Forms;
 std::set<A::ETone> Tones;
 std::set<std::string> ExtraForms,Followups;
 int Trained=0,Inspected=0;
 for(int Id=0;Id<C::Count;++Id){
  std::set<std::tuple<B,S,K>> ByClass;
  for(int Col=0;Col<C::Cols;++Col){
   const int I=A::Icon(Id,Col);
   const auto& H=A::Art(Id,Col);
   const auto Preview=A::Resolve(Id,Col,0);
   Check(Preview.Valid()&&!Preview.Unlocked&&Preview.CanCast(true)&&!Preview.CanCast()&&
      Preview.Cast==&H&&Preview.Icon==I&&!Preview.Rank&&Preview.Main.Any()&&!Preview.Focus.Any(),"rank zero",I);
   const std::string Name=H.Name;
   Check(Name.size()>=12&&Name.size()<=19&&Text(Name,19,1)&&Powers.insert(Name).second&&
      First.insert(Name.substr(0,Name.find(' '))).second,"unique compact power",I);
   Check(Text(H.Guide,42,3)&&std::strlen(H.Guide)<=110&&Guides.insert(H.Guide).second,"unique guide",I);
   Check(Motifs.insert(H.Motif).second&&Profiles.emplace(H.Form,H.Tone,A::Seal(I)).second,"art identity",I);
   const auto Seal=A::Contact(I);
   Check(C::Extended(Id)==(Seal.Gain!=T::EGain::None&&Seal.Value>0),"first-contact grant",I);
   Check(H.Count>=1&&H.Count<=9&&H.Radius>=200&&H.Radius<=800&&H.Reach>=490&&H.Reach<=4500&&
     H.Span>=1&&H.Span<H.CD&&H.CD>=10&&H.CD<=20&&H.Scale>0&&H.Count*H.Scale<=3.1f,"bounded cast",I);
   Forms.insert(H.Form);Tones.insert(H.Tone);
   for(int Mode=1;Mode<=2;++Mode){
    const auto& Form=FluxEvolution::Read(Id,Col,Mode);
    Check(Form.Form!=H.Form&&Form.CD>=H.CD&&Form.Span<Form.CD&&ExtraForms.insert(Form.Name).second,"alternate form",I,Mode);
    const auto V=C::Plan(Col,C::Budget);
    const auto Pin=C::PutShape(C::PutPin(0,Col,2),Col,Mode);
    const auto Plan=FluxEvolution::Resolve(Id,Col,V,Pin);
    Check(Plan.Cast==&Form&&Plan.FocusN==6+Col&&Plan.Focus.Any()&&A::EventText(Plan.Main)==A::EventText(H.After),"alternate keeps focus",I,Mode);
   }
   for(int Step=0;Step<C::Steps;++Step){
    const auto& Extra=FluxEncore::Skill(Id,Col,Step);
    Check(Extra.Valid()&&Text(Extra.Name,22,1)&&Text(Extra.Guide,43,2)&&Followups.insert(Extra.Name).second,"manual skill",I,Step);
    Check(Text(Manual(Extra.First),39,2)&&Text(Manual(Extra.Second),39,2),"manual contact",I,Step);
   }
   for(int R=-1;R<C::Rows;++R){
    const int N=R<0?-1:R*C::Cols+Col;
    const auto Event=R<0?H.After:H.Options[R];
    Check(Event.Any()&&Event.At<B::Count&&Event.Site<S::Count&&Event.Amount>0&&Event.Amount<=30&&
      Text(A::EventText(Event),42,2),"valid event",I,N);
    Check(!(Event.Site==S::Last&&Event.At==B::Open),"hit point available",I,N);
    Check(Event.Action<K::Heal||Event.Site==S::Caster,"resources are personal",I,N);
    Check(ByForm.emplace(H.Form,Event.At,Event.Site,Event.Action).second,"distinct within shape",I,N);
    Check(ByClass.emplace(Event.At,Event.Site,Event.Action).second,"distinct within class",I,N);
    Actions.insert(Event.Action);Sites.insert(Event.Site);
    if(R<0){
     Check(Mains.emplace(Event.At,Event.Site,Event.Action).second,"distinct secondary event",I,N);
     continue;
    }
    Check(Names.insert(A::FocusName(Id,N)).second&&std::string(A::FocusName(Id,N))==T::Node(Id,N).Name,"focus identity",I,N);
    Check(!A::Focus(Id,N,0).Any()&&A::FocusText(Id,N)==A::EventText(Event),"focus preview",I,N);
    const auto Improved=A::Focus(Id,N,2);
    Check((C::Caps[R]>1)==(Improved.Amount>Event.Amount)&&(C::Caps[R]>1)==(A::EventText(Improved)!=A::EventText(Event)),
      "real rank upgrade",I,N);
   }
   for(int P=0;P<=C::Budget;++P)for(int Route=0;Route<3;++Route){
    const auto V=C::Plan(Route,P);
    const int Highest=C::FocusNode(V,0,Col);
    for(int N=-1;N<=C::Nodes;++N){
     const auto Q=A::Resolve(Id,Col,V,N);
     Check(Q.Valid()&&Q.Unlocked==(C::Rank(V,Col)>0)&&Q.CanCast(true)&&Q.CanCast()==Q.Unlocked,"training gate",I,N);
     const int R=N>=0&&N%3==Col?C::Rank(V,N):0;
     Check(Q.Rank==R&&Q.FocusN==(R?N:-1)&&Q.Focus.Any()==bool(R),"focus gate",I,N);
     if(R){
      ++Trained;
      const int Pin=C::PutPin(0,Col,N/C::Cols);
      Check(C::FocusNode(V,Pin,Col)==N&&C::CleanFocus(V,Pin)==Pin&&Highest>=N,"pin round trip",I,N);
      Check(A::EventText(Q.Focus)==A::FocusText(Id,N,R),"focus gameplay text",I,N);
     }
     ++Inspected;
    }
   }
  }
 }
 Check(int(Forms.size())==int(A::EForm::Count)&&int(Tones.size())==int(A::ETone::Count)&&
   int(Actions.size())==int(K::Count)-1&&int(Sites.size())==int(S::Count),"no dormant effect types");
 Check(A::Icon(-1,0)<0&&A::Icon(C::Count,0)<0&&A::Icon(0,3)<0&&A::Icon(0,-1)<0,"bounds");
 for(auto Invalid:{A::Resolve(-1,0,0),A::Resolve(2,-1,0),A::Resolve(0,3,0),A::Resolve(2,2,3),A::Resolve(0,2,-1)})
  Check(!Invalid.Valid()&&!Invalid.CanCast(true)&&!Invalid.Focus.Any(),"reject invalid cast");
 Check(ExtraForms.size()==2*A::Count&&Followups.size()==C::Steps*A::Count,"catalog expansion");
 for(const auto& Name:Followups)Check(!Names.count(Name)&&!Powers.count(Name),"manual skill title collision");
 std::cout<<"Planner: "<<Powers.size()+ExtraForms.size()<<" forms and "<<Names.size()+Followups.size()<<" unique skills.\n";
 std::cout<<"PASS Arts: "<<Powers.size()<<" unique powers, "<<Forms.size()<<" forms, "<<Tones.size()<<" tones, "
  <<Mains.size()<<" distinct base follow-ups, "<<Names.size()<<" foci, "<<Actions.size()<<" actions. "
  <<Inspected<<" gate checks, "<<Trained<<" valid pinned nodes.\n";
}
int main(int argc,char** argv){
 if(argc==2&&std::strcmp(argv[1],"--catalog")==0)Catalog();else Validate();
}
