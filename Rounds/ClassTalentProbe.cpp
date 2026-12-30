// C++17, no engine or profile. Run with --catalog for the offline class planner.
#include "VocationTalents.h"
#include "VocationMastery.h"
#include "VocationAspects.h"
#include "VocationPages.h"
#include "VocationCinema.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace C=FluxClasses;
namespace M=FluxMastery;
namespace T=FluxTalents;
using S=T::EStat;
using W=T::EWhen;
using G=T::EGain;
using K=T::EKind;

static void Require(bool Ok,const char* Reason,int Id=-1,int N=-1,int R=-1){
 if(!Ok){
  std::cerr<<"Class probe failed: "<<Reason<<"   class="<<Id<<"   node="<<N<<"   rank="<<R<<"\n";
  std::exit(1);
 }
}
static bool Fits(const std::string& Text,int Width=42,int MaxLines=3){
 if(Text.empty())return false;
 for(char B:Text)if(B<' '||B>'~')return false;
 std::istringstream In(Text);
 std::string Word;
 int Line=1,Size=0;
 while(In>>Word){
  if(int(Word.size())>Width)return false;
  if(Size+1+int(Word.size())>Width){++Line;Size=0;}
  Size+=int(Word.size())+(Size?1:0);
 }
 return Line<=MaxLines;
}
static std::string Path(C::Code V){
 std::string Out;
 for(int N=0;N<C::Nodes;++N)Out.push_back(char('0'+C::Rank(V,N)));
 return Out;
}
// Machine-readable export uses the same labels, numbers and formulas as the game.
static void Catalog(){
 std::cout<<"version\t4\n";
 std::cout<<"studio\t"<<C::Original<<'\t'<<CallingCinema::Hz<<'\t'<<CallingCinema::Frames<<'\t'
  <<CallingCinema::Cue+1<<'\t'<<C::PageSize;
 for(const char* Sheet:CallingPages::Names)std::cout<<'\t'<<Sheet;
 std::cout<<'\n';
 std::cout<<"manual\t"<<C::Steps<<'\t'<<C::MaxEcho<<'\t'<<C::Root(0,1)/C::Cols<<'\t'<<C::Root(0,2)/C::Cols<<'\n';
 for(int R=0;R<C::Rows;++R)std::cout<<"row\t"<<C::Caps[R]<<'\t'<<C::Threshold[R]<<'\n';
 for(int L=1;L<=C::Budget;++L){
  std::cout<<"step\t"<<C::Levels[L-1];
  for(int I=0;I<C::Cols;++I)std::cout<<'\t'<<Path(C::Plan(I,L));
  std::cout<<'\n';
 }
 for(int I=1;I<int(S::Count);++I)
  std::cout<<"stat\t"<<T::Limit(S(I))<<'\t'<<T::StatText(S(I),1)<<'\n';
 for(int I=1;I<=M::MaxRank;++I){
  std::cout<<"rank\t"<<I<<'\t'<<M::Target(I)<<'\t'<<M::Bonus(I)<<'\t'<<M::Next(I)<<'\t'<<M::Strength(I)<<'\t'<<C::EchoPoints(I);
  for(int Level:C::Levels)std::cout<<'\t'<<M::Budget(Level,I);
  std::cout<<'\n';
  std::cout<<"affinity\t"<<M::Affinity(I)<<'\t'<<M::Protection(I);
  for(int N=0;N<=4;++N)std::cout<<'\t'<<3*M::Crest(I,N);
  std::cout<<'\n';
 }
 // Native recommendation order is branch-first. Include the exact
 // allocation for every budget so the browser can cross-check its own
 // free-form training and refund rules without duplicating that route.
 for(int L=1;L<=C::Budget;++L)for(int E=0;E<=C::MaxEcho;++E){
  std::cout<<"routes\t"<<L<<'\t'<<E;
  for(int K=0;K<C::Cols;++K){
   auto V=C::CompletePath(K,L,E);
   std::cout<<'\t';
   for(int J=0;J<C::Cols;++J)std::cout<<C::Depth(V,J);
  }
  std::cout<<'\n';
 }
 for(int Id=0;Id<C::Count;++Id){
  const auto& O=C::Roster[Id];
  std::cout<<"role\t"<<O.Name<<'\t'<<O.Power<<'\t'<<O.Style<<'\t'<<O.Summary<<'\t'<<O.Base<<'\t'<<O.Color<<'\t'<<O.Cooldown<<'\t'<<O.Duration<<'\n';
  const auto& Kit=M::Kits[Id];
  std::cout<<"kit\t"<<Kit.Mark<<'\t'<<M::ArmNames[Kit.Main]<<'\t'<<M::ArmNames[Kit.Alt]
   <<'\t'<<Kit.Plate<<'\t'<<Kit.Spell<<'\t'<<Kit.Second;
  for(int J=0;J<EdgeLaw::Families;++J)if(M::Edge(Id,J))std::cout<<'\t'<<J;
  std::cout<<'\n';
  if(C::Extended(Id)){
   const auto& Chain=FluxAspects::Rule(Id);
   const auto& Shape=FluxAspects::Pattern(Chain.Shape);
   std::cout<<"chain\t"<<T::Trigger(Chain.First)<<'\t'<<T::Trigger(Chain.Then)
    <<'\t'<<T::GiftText({Chain.Gift,Chain.Amount})<<'\t'<<Chain.Prompt
    <<'\t'<<Shape.Name<<'\t'<<FluxArts::ToneName(Chain.Tone)<<'\t'<<Shape.Beats
    <<'\t'<<Shape.Gap<<'\t'<<FluxAspects::NeedsPet(Id)<<'\t'<<Chain.Drive<<'\n';
  }
  for(int I=0;I<C::Cols;++I)
   std::cout<<"lane\t"<<T::Branch(Id,I)<<'\t'<<T::Strategy(Id,I)<<'\n';
  for(int N=0;N<C::Nodes;++N){
   const auto& P=T::Node(Id,N);
   std::cout<<"node\t"<<P.Name<<'\t'<<T::Tag(Id,N)<<'\t'<<int(P.Stat)<<'\t'<<P.Bonus(1)<<'\t'<<P.Bonus(2)
    <<'\t'<<T::Description(Id,N,1)<<'\t'<<(C::Caps[N/C::Cols]==2?T::Description(Id,N,2):"")
    <<'\t'<<T::Trigger(P.First)<<'\t'<<T::Trigger(P.Then)<<'\t'<<P.Delay<<'\n';
  }
 }
}
static float Read(const T::FGrant& Q,G Gain){
 switch(Gain){
  case G::HP:return float(Q.HP);
  case G::Guard:return float(Q.Guard);
  case G::Ammo:return float(Q.Ammo);
  case G::Mana:return float(Q.Mana);
  case G::Spell:return Q.Spell*10;
  case G::Heal:return Q.Heal*10;
  case G::Nova:return Q.Nova*10;
  case G::Dash:return Q.Dash*10;
  case G::Hero:return Q.Hero*10;
  case G::Class:return Q.Class*10;
  case G::Pet:return Q.Pet*10;
  case G::Damage:return float(Q.Damage);
  case G::Stun:return Q.Stun*10;
  case G::Burn:return Q.Burn*10;
  case G::Chill:return Q.Chill*10;
  case G::Arc:return Q.Arc*10;
  case G::Impulse:return Q.Impulse*10;
  case G::Barrier:return Q.Barrier*10;
  case G::Soak:return Q.Soak*10;
  case G::Blind:return Q.Blind*10;
  case G::Draw:return Q.Draw*10;
  case G::Reload:return Q.Reload*10;
  case G::Cape:return Q.Cape*10;
  case G::Bond:return Q.Bond*10;
  case G::Reply:return Q.Reply*10;
  case G::Duet:return Q.Duet*10;
  case G::Art:return Q.Art*10;
  default:return 0;
 }
}
static void Grants(){
 T::FGrant Total;
 for(int J=1;J<int(G::Count);++J){
  const auto Gain=G(J);
  T::FGrant Q;
  Q.Award({Gain,8});
  for(int B=1;B<int(G::Count);++B)
   Require(std::abs(Read(Q,G(B))-(J==B?8.f:0.f))<.001f,"One award, one field",J,B);
  for(int B=0;B<100;++B)Total.Award({Gain,8});
 }
 Require(Total.HP==20&&Total.Guard==8&&Total.Ammo==50&&Total.Mana==36&&Total.Damage==100,"Resource ceilings");
 Require(Total.Spell==3&&Total.Heal==4&&Total.Nova==4&&Total.Dash==2&&Total.Hero==4&&Total.Class==3&&Total.Pet==3,"Timer ceilings");
 Require(Total.Burn==.8f&&Total.Arc==.8f&&Total.Impulse==.8f&&Total.Chill==.8f&&Total.Stun==.8f&&Total.Barrier==.8f,"Effect ceilings");
 Require(Total.Soak==.8f&&Total.Blind==.8f&&Total.Draw==.8f&&Total.Reload==.8f,"New grants keep their largest effect");
 Require(Total.Cape==4&&Total.Bond==3&&Total.Reply==3&&Total.Duet==3&&Total.Art==3,"New recovery ceilings");
}
static C::Code Sample(int N,int R){
 for(int P=1;P<=C::Budget;++P){
  const auto V=C::Plan(N%C::Cols,P);
  if(C::Rank(V,N)==R)return V;
 }
 return 0;
}
static void Trigger(int Id,int N,int R,C::Code V){
 const auto& Node=T::Node(Id,N);
 const unsigned Mask=1u<<N;
 const bool Chain=Node.Kind==K::Chain,Apex=Node.Kind==K::Apex;
 const auto First=Node.First;
 const auto Last=Chain?Node.Then:First;
 T::FTree M;M.Bind(Id,V);
 if(Chain){
  Require(First!=Last&&Last!=W::None,"Distinct chain inputs",Id,N,R);
  Require(!(M.Signal(Last,true).Triggered&Mask),"No backwards chain",Id,N,R);
  Require(!(M.Signal(First,true).Triggered&Mask),"No single-contact combo",Id,N,R);
  M.Tick(5.01f);
  Require(!(M.Signal(Last,true).Triggered&Mask),"Window expires",Id,N,R);
 }
 if(Apex)Require(!(M.Signal(First,false).Triggered&Mask),"Apex requires active power",Id,N,R);
 if(Chain){
  M.Signal(First,true);M.Tick(4.99f);M.Tick(-1.f);M.Tick(0.f);
  M.Bind(Id,V);
  Require(M.Window[N%C::Cols]>0,"Pause and identical rebind keep chain",Id,N,R);
 }
 const auto Q=M.Signal(Last,true);
 Require(Q.Any()&&(Q.Triggered&Mask),"Activation",Id,N,R);
 for(auto Gained:{Node.Gift(R),Node.Extra}){
  if(Gained.Gain!=G::None)Require(Gained.Value>0&&Read(Q,Gained.Gain)+.001f>=float(Gained.Value),"Advertised award",Id,N,R);
 }
 const float Cool=.1f*Node.Delay;
 Require(Cool>=2.f&&Cool<=10.f&&std::abs(M.Rest[N]-Cool)<.001f,"Clock installed",Id,N,R);
 Require(!(M.Signal(First,true).Triggered&Mask)&&!(M.Signal(Last,true).Triggered&Mask),"Cannot repeat during lockout",Id,N,R);
 M.Tick(Cool-.01f);
 Require(!(M.Signal(First,true).Triggered&Mask)&&!(M.Signal(Last,true).Triggered&Mask),"No early reset",Id,N,R);
 M.Tick(.02f);
 M.Signal(W::None,true);
 if(Chain)M.Signal(First,true);
 Require((M.Signal(Last,true).Triggered&Mask)!=0,"Recovered after wait",Id,N,R);
 M.Bind((Id+1)%C::Count,C::Plan((N+1)%C::Cols,20));
 for(int I=0;I<C::Cols;++I)Require(M.Rest[N/C::Cols*C::Cols+I]>=Cool,"No class-swap proc reset",Id,N,R);
 for(const auto Win:M.Window)Require(Win==0,"No carried chain",Id,N,R);
 if(Last==W::Shot){
  M=T::FTree{};M.Bind(Id,V);
  if(Chain)M.Signal(First,true);
  Require((M.Signal(W::Crit,true).Triggered&Mask)!=0,"A crit is a gun hit",Id,N,R);
 }
 if(Last==W::Crit){
  M=T::FTree{};M.Bind(Id,V);
  if(Chain)M.Signal(First,true);
  Require(!(M.Signal(W::Shot,true).Triggered&Mask),"A normal hit is not a crit",Id,N,R);
 }
 // Wait until just before readiness across realistic frame rates. At most
 // one extra frame may be needed for round-off on a frame-aligned timer.
 for(int Frames:{20,30,60,90,120,144,180,240}){
  M=T::FTree{};M.Bind(Id,V);
  if(Chain)M.Signal(First,true);
  M.Signal(Last,true);
  const int Lower=Node.Delay*Frames/10,Upper=(Node.Delay*Frames+9)/10;
  int Elapsed=0;
  while(M.Rest[N]>0&&Elapsed<Upper+3){M.Tick(1.f/Frames);++Elapsed;}
  Require(Elapsed>=Lower&&Elapsed<=Upper+1,"Frame-rate invariant",Id,N,R);
 }
}

static void Training(){
 std::set<std::string> Names,Branches,Strategies;
 std::set<std::tuple<K,W,W,G,G,S>> Synergies;
 std::set<W> Inputs;std::set<S> Stats;std::set<G> Outputs;
 int Descriptions=0,Activations=0,Plans=0;
 for(int Id=0;Id<C::Count;++Id){
  int Max[int(S::Count)]{};
  for(int Lane=0;Lane<C::Cols;++Lane){
   Require(Branches.insert(T::Branch(Id,Lane)).second&&Fits(T::Branch(Id,Lane),17,1),"Distinct compact branch",Id,Lane);
   Require(Strategies.insert(T::Strategy(Id,Lane)).second&&Fits(T::Strategy(Id,Lane),42,2),"Branch summary",Id,Lane);
   for(int L=0;L<=C::Budget;++L){
    const auto V=C::Plan(Lane,L);
    ++Plans;T::FTree F;F.Bind(Id,V);
    for(int A=1;A<int(S::Count);++A){
     for(bool Live:{false,true}){
      int Sum=0;
      for(int Z=0;Z<C::Nodes;++Z){
       const auto& P=T::Node(Id,Z);
       const int R=C::Rank(V,Z);
       if(R&&P.Stat==S(A)&&(P.Kind!=K::Bridge||Live))Sum+=R==2?P.Trained:P.Points;
      }
      Require(Sum==F.Value(S(A),Live)&&Sum==T::Stat(Id,V,S(A),Live),"Character sheet and live stats agree",Id,Lane,L);
     }
    }
   }
  }
  for(int N=0;N<C::Nodes;++N){
   const auto& P=T::Node(Id,N);
   Require(P.Kind==K(N/C::Cols),"Row and authored kind agree",Id,N);
   Require(Fits(P.Name,17,1)&&Names.insert(P.Name).second&&Fits(T::Tag(Id,N),13,1),"Unique compact name and trigger",Id,N);
   Require(P.Bonus(0)==0&&P.Gift(0).Gain==G::None&&P.Gift(0).Value==0,"Rank zero",Id,N);
   if(P.Stat!=S::None){
    Stats.insert(P.Stat);Max[int(P.Stat)]+=P.Bonus(2);
    Require(P.Points>0&&P.Bonus(2)<=T::Limit(P.Stat),"Passive cap",Id,N);
    Require((P.Kind==K::Signature)==(P.Stat>=S::Power),"Correct stat family",Id,N);
   }
   if(P.First!=W::None){
    Require(Synergies.emplace(P.Kind,P.First,P.Then,P.Prize.Gain,P.Extra.Gain,P.Stat).second,"Unique action and reward tuple",Id,N);
    Require(P.Prize.Gain!=G::None&&(P.Kind==K::Apex)==(P.Extra.Gain!=G::None),"Gift count",Id,N);
    Inputs.insert(P.First);Outputs.insert(P.Prize.Gain);
    if(P.Then!=W::None)Inputs.insert(P.Then);
    if(P.Extra.Gain!=G::None)Outputs.insert(P.Extra.Gain);
   }
   for(int R=1;R<=C::Caps[N/C::Cols];++R){
    const auto V=Sample(N,R);
    const auto D=T::Description(Id,N,R);
    Require(V!=0&&Fits(D)&&D.find("  ")==std::string::npos,"Reachable and legible rank",Id,N,R);
    ++Descriptions;
    if(R==2)Require(D!=T::Description(Id,N,1)&&P.Trained>(P.Stat!=S::None?P.Points:P.Prize.Value),"Upgrade increases real value",Id,N,R);
    if(P.Kind!=K::Signature&&P.Kind!=K::Body){Trigger(Id,N,R,V);++Activations;}
   }
  }
  for(int I=1;I<int(S::Count);++I){
   Require(Max[I]<=T::Limit(S(I)),"No dead passive percentages on legal builds",Id,I);
   if(I>=int(S::Power))Require(Max[I]>0,"Class duration, power and haste available",Id,I);
  }
 }
 Require(int(Inputs.size())==int(W::Count)-1&&int(Outputs.size())==int(G::Count)-1&&int(Stats.size())==int(S::Count)-1,"No unused inputs or outputs");
 std::cout<<"Catalog: "<<Names.size()<<" unique names, "<<Branches.size()<<" branches, "<<Synergies.size()
 <<" distinct trigger/reward pairs, "<<Descriptions<<" rank descriptions, "<<Activations<<" proc ranks and "<<Plans<<" plans.\n";
}
// Generate the set of all possible unbroken lanes independently of Plan.
static void Lanes(int Level,C::Code V,std::vector<C::Code>& List){
 List.push_back(V);
 if(Level<C::Rows)for(int I=1;I<=C::Caps[Level];++I)
  Lanes(Level+1,C::Set(V,Level*C::Cols,I),List);
}
static bool Independent(C::Code V){
 int Total=0,Apices=0,Links=0;
 for(int Lane=0;Lane<C::Cols;++Lane)Links+=int(C::Rank(V,C::Cols+Lane)>0);
 for(int Row=0;Row<C::Rows;++Row){
  int Amount=0;
  for(int Lane=0;Lane<C::Cols;++Lane){
   const int N=Row*C::Cols+Lane;
   const int R=C::Rank(V,N);
   if(!R)continue;
   if(Row&&(!C::Rank(V,N-C::Cols)||Total<C::Threshold[Row]))return false;
   if(Row==4&&Links<2)return false;
   if(Row==5&&++Apices>1)return false;
   Amount+=R;
  }
  Total+=Amount;
 }
 return Total<=C::Budget;
}
static void Exhaustive(){
 std::vector<C::Code> Lane;
 Lanes(0,0,Lane);
 int Accepted=0,Full=0,States=0,Cases=0,Refunds=0,Rows[21]{};
 for(const auto A:Lane)for(const auto B:Lane)for(const auto D:Lane){
  const C::Code V=A|(B<<2)|(D<<4);
  const bool Ok=Independent(V);
  ++States;
  Require(Ok==C::Legal(V,C::Budget),"Independent solver");
  if(!Ok)continue;
  ++Accepted;
  const int P=C::Spent(V);
  ++Rows[P];
  if(P==C::Budget)++Full;
  for(int N=0;N<C::Nodes;++N){
   const int R=C::Rank(V,N);
   if(R){
    const C::Code U=C::Refund(V,N,C::Budget);
    ++Refunds;Require(Independent(U)&&C::Spent(U)<P&&C::Rank(U,N)<R,"Refund frees requested rank");
    for(int I=0;I<C::Nodes;++I)Require(C::Rank(U,I)<=C::Rank(V,I),"Refund cannot buy another rank");
   }
   if(R<C::Caps[N/C::Cols]){
    const auto U=C::Set(V,N,R+1);++Cases;
    Require(C::Learn(V,N,C::Budget)==(Independent(U)?U:V),"Purchase matches independent constraints");
   }
  }
 }
 for(int I=0;I<=C::Budget;++I)Require(Rows[I]>0,"Reachable budget",I);
 std::cout<<"Training: "<<States<<" candidate trees, "<<Accepted<<" legal, "<<Full<<" full. Checked "<<Cases<<" purchases and "<<Refunds<<" refunds.\n";
}
static void Invalid(){
 for(int Id:{-1,0,int(C::Count),200}){
  for(auto Bad:{-2LL,3LL,1LL<<44,C::Set(0,17,1)}){
   T::FTree X;X.Bind(Id,Bad);
   for(int J=0;J<=int(S::Count);++J)Require(X.Value(S(J))==0&&T::Stat(Id,Bad,S(J),true)==0,"Invalid stats");
   for(int J=0;J<=int(W::Count);++J)Require(!X.Signal(W(J),true).Any(),"Invalid procs");
  }
 }
 for(int N:{-30,-1,C::Nodes,34})Require(T::Description(1,N).empty()&&!std::strlen(T::Tag(1,N)),"Node bounds");
 Require(!std::strlen(T::Strategy(-1,0))&&!std::strlen(T::Strategy(0,C::Cols)),"Lane bounds");
}
static void Mastery(){
 int Paths=0;
 for(int R=1;R<=M::MaxRank;++R){
  Require(M::Rank(M::Target(R))==R&&M::Target(R)+M::Cost(R)==M::Target(R+1),"Class XP threshold",R);
  for(int Level:C::Levels){
   const int Budget=M::Budget(Level,R);
   const int Want=C::Points(Level)+M::Bonus(R);
   Require(Budget==(Want<C::Budget?Want:C::Budget),"Class point cap",R,Level);
   for(int A=0;A<C::Cols;++A){
    const C::Code V=C::Plan(A,Budget);
    Require(C::Spent(V)==Budget&&C::Legal(V,Budget),"Class rank recommendation",R,Level,A);
    const int Extra=C::EchoPoints(R);
    const auto W=C::CompletePath(A,Budget,Extra);
    Require(C::Legal(W,Budget,Extra)&&C::Trim(W,Budget,0)==V,"Mastery path and base ranks",R,Level,A);
    for(int K=0;K<C::Cols;++K){
     const int D=C::Depth(W,K);
     Require(!D||C::Gate(W,K),"Apex and same-path bridge",R,Level,K);
     Require(C::Echo(W,K)==D-1,"Automatic follow-up",R,Level,K);
     for(int Mode=0;Mode<=2;++Mode){
      const int Word=C::PutShape(C::PutPin(0,K,2),K,Mode);
      Require(C::Shape(C::CleanFocus(V,Word),K)==(C::CanShape(V,K,Mode)?Mode:0),"Form gate",R,Level,K);
     }
     for(int I=0;I<D;++I){
      auto P=C::SelectEcho(W,K,I);
      auto Q=C::Prune(P,C::Nodes+C::Cols*I+K);
      Require(C::Echo(P,K)==I&&C::Depth(Q,K)==I&&!C::Chosen(Q,K)&&C::Legal(Q,Budget,Extra),"Pruned follow-up",R,Level,I);
     }
    }
    ++Paths;
   }
  }
 }
 std::cout<<"Mastery: "<<Paths<<" milestone/rank paths, "<<M::MaxRank<<" independent rank thresholds.\n";
}
int main(int argc,char** argv){
 if(argc==2&&std::strcmp(argv[1],"--catalog")==0){Catalog();return 0;}
 Grants();Training();Exhaustive();Invalid();Mastery();
 std::cout<<"PASS active, idle, cooldown, 5s chain, respec, cap and invalid-data tests.\n";
}
