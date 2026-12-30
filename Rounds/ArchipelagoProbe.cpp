// Standalone validation of the actual catalog, state machines, fitted codes,
// role tables and gamepad routes. No engine, filesystem or profile access.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <string_view>
#include <vector>
using TCHAR=char;
#define TEXT(Value) Value
#include "ArchipelagoCycle.h"
#include "HighwaterBook.h"
struct FRow
{
 const char* Name;
 int Model;
 float Damage,Delay,Cone,Reload;
 int Rounds,Rays,Level;
};
constexpr FRow Catalog[]={
#include "ArchipelagoCatalog.inl"
};
#undef TEXT
#include "BenchRules.h"
#include "VaultRules.h"
#include "RivetCycle.h"
#include "Gunplay.h"
#include "GearRehearsal.h"
#include "QuickRules.h"
#include "SummitRules.h"
#include "KilnGrowth.h"
#include "VocationMastery.h"
#include "ZenithRules.h"
#include "RedoubtBank.h"

namespace A=Archipelago;
namespace B=BenchRules;
namespace G=GearRehearsal;
namespace V=VaultTrail;
static_assert(A::First==Highwater::End&&A::End==Arsenal::First&&std::size(Catalog)==A::End-A::First);
static_assert(A::ModelCount==Arsenal::FirstModel&&Arsenal::ModelCount==Highwater::ModelCount);
static_assert(G::Count==G::Models+EdgeLaw::Families&&G::Models==Arsenal::ModelCount&&Rivet::Families==G::Models);
static_assert(FluxMastery::Models==G::Models&&V::Cells==Arsenal::Groups+1&&V::Recent==Arsenal::Groups);
static_assert(B::Functional==15&&B::Sockets==18);

namespace Probe {
int Checks=0,Id=-1,Hz=-1;
void Check(bool Value,const char* Expr,int Line)
{
 ++Checks;
 if(!Value)
 {
  std::fprintf(stderr,"FAIL Archipelago id=%d Hz=%d line=%d %s\n",Id,Hz,Line,Expr);
  std::exit(EXIT_FAILURE);
 }
}
#define Verify(Expression) Check((Expression),#Expression,__LINE__)

void CheckRate(int M)
{
 A::FCycle Reel;
 const float Step=1.f/float(Hz);
 auto Tick=[&](float Time,float Aim,bool Held)
 {
  const int N=int(std::ceil(Time*float(Hz)));
  int Edges=0;
  for(int I=0;I<N;++I)
  {
   if(Reel.Step(Id,Step,Aim,Held))++Edges;
   Verify(Reel.Focus>=0&&Reel.Focus<=1);
  }
  return Edges;
 };
 const auto Hip=Reel.Plan(Id,0);
 const auto Sight=Reel.Plan(Id,1);
 Verify(Hip.Rays==Catalog[Id-A::First].Rays&&Sight.Rays==1);
 Verify(Hip.Cone>Sight.Cone&&Sight.Cone>=0&&Sight.Damage>0);
 Verify(*Reel.Label(Id,0)!=0&&*Reel.Label(Id,1)!=0);
 for(int J=1;J<Hip.Rays;J+=2)
 {
  const auto L=A::Pattern(Id,Hip,J),R=A::Pattern(Id,Hip,J+1);
  Verify(L.Right<0&&R.Right==-L.Right&&R.Up==L.Up&&R.Noise==L.Noise);
 }
 switch(M)
 {
 case A::Fulmar:
  for(int J=0;J<12;++J)
  {
   const auto V=Reel.Plan(Id,.8f);
   Verify(V.Boost==(J%3==2));
   Verify(!V.Boost||(V.Passes==2+int(A::Tune(Id)==0)&&V.Damage>1.25f&&V.Delay>1));
   Reel.EndShot(Id,false,.8f);
   Tick(.13f,.8f,true);
  }
  Reel.EndShot(Id,true,1);Reel.EndShot(Id,true,1);
  Verify(Reel.Primed);
  Tick(.58f,1,false);Verify(!Reel.Primed&&!Reel.Units);
  break;
 case A::Catspaw:
  Reel.EndShot(Id,false,0);Verify(!Reel.Primed);
  Reel.EndShot(Id,true,0);Verify(Reel.Primed);
  Verify(!A::Technique(Id,Hip,0,0,false,false)&&A::Technique(Id,Hip,0,0,false,true));
  Verify(A::Scale(Id,0,0,false,true)>1.4f&&A::Scale(Id,0,0,true,false)==1.f);
  Tick(A::Window(Id)-.21f,.5f,true);
  Verify(Reel.Primed);Reel.EndShot(Id,false,0);Tick(.25f,0,true);Verify(!Reel.Primed);
  break;
 case A::Polestar:
  Tick(1.f,1,true);Verify(!Reel.Primed);
  Tick(.26f,1,false);Verify(!Reel.Primed&&Reel.Focus>0);
  Tick(.04f,0,true);Verify(!Reel.Primed&&Reel.Focus==0);
  Verify(Tick(A::Rest(Id),.1f,false)==1);
  Tick(.17f,.2f,true);
  Verify(Reel.Plan(Id,0).Boost&&Reel.Plan(Id,0).Cone==0);
  Verify(Reel.Plan(Id,1).Passes==2+int(A::Tune(Id)==0));
  Reel.EndShot(Id,false,0);Verify(!Reel.Primed&&!Reel.Rested);
  break;
 case A::Cutwater:
  Verify(Hip.Rays==7&&Sight.Damage>6.f);
  Reel.EndShot(Id,false,1);Verify(!Reel.Plan(Id,0).Boost);
  Reel.EndShot(Id,true,1);Verify(Reel.Plan(Id,0).Boost&&!Reel.Plan(Id,1).Boost);
  Verify(Tick(.15f,.73f,false)==1&&Reel.Primed);
  Reel.EndShot(Id,false,0);Verify(Reel.Primed&&!Reel.Plan(Id,1).Boost);
  Reel.EndShot(Id,true,0);Verify(!Reel.Primed&&Reel.Plan(Id,.74f).Boost);
  Tick(A::Window(Id)+.16f,1,true);Verify(!Reel.Primed&&!Reel.Plan(Id,1).Boost);
  break;
 case A::Helmsman:
  for(int I=0;I<A::Heat(Id);++I)
  {
   Reel.EndShot(Id,I%2==0,0);Tick(.11f,.4f,true);
   Verify(!Reel.Primed&&!Reel.SteamLeft);
  }
  Tick(.04f,.9f,false);Verify(!Reel.SteamLeft);
  Tick(.16f,.9f,true);Verify(!Reel.SteamLeft);
  Verify(Tick(A::Vent,.4f,false)==1);
  Verify(Reel.SteamLeft==A::Steam(Id)&&!Reel.Units);
  for(int I=0;I<A::Steam(Id);++I)
  {
   const auto V=Reel.Plan(Id,.7f);
   Verify(V.Boost&&V.Damage>1.35f&&V.Passes==1+int(A::Deep(Id))&&V.Delay<1);
   Reel.EndShot(Id,true,.7f);Tick(.12f,.7f,true);
  }
  Verify(!Reel.Primed&&!Reel.Units&&!Reel.SteamLeft);
  for(int I=0;I<A::Heat(Id);++I)Reel.EndShot(Id,true,1);
  Tick(4.4f,1,false);Verify(!Reel.Primed&&!Reel.Units&&!Reel.SteamLeft);
  break;
 case A::Shearwater:
  Verify(!A::Technique(Id,Hip,0,0,true,false)&&A::Technique(Id,Hip,1,0,false,false));
  Verify(A::Technique(Id,Sight,0,0,true,false)&&A::Technique(Id,Sight,0,1,false,false));
  Verify(!A::Technique(Id,Sight,0,0,false,false));
  Verify(Sight.Passes==2+int(A::Tune(Id)==0));
  Verify(Tick(.08f,.74f,true)==1&&Reel.Primed);
  Tick(.08f,.73f,true);Verify(!Reel.Primed);
  break;
 default:Verify(false);
 }
 for(int J=0;J<3;++J)Reel.EndShot(Id,true,0);
 Tick(.08f,.99f,true);
 Reel.Reset();
 Verify(Reel.Units==0&&!Reel.Primed&&!Reel.SteamLeft&&!Reel.LastMode&&Reel.Focus==0&&Reel.Life==0&&Reel.Rested==0);
}

void CheckGear()
{
 B::FitCode Fit=0;
 for(int J=0;J<B::OldSlots;++J)Fit|=B::FitCode(1+(Id+J)%B::Items)<<(4*J);
 const B::FitCode Old=Fit;
 Verify(B::Shape(Old));
 for(int S=B::Legacy;S<B::Functional;++S)
 {
  Fit=B::Set(Fit,S,1+(Id+S)%B::Items);
  Verify(B::Shape(Fit)&&Fit>=B::Extension);
 }
 for(int S=0;S<B::Sockets;++S)
 {
  for(int I=0;I<=B::Items;++I)
  {
   auto Alt=B::Set(Fit,S,I);
   Verify(B::Shape(Alt)&&B::Read(Alt,S)==I);
   for(int T=0;T<B::Sockets;++T)
    if(T!=S)Verify(B::Read(Alt,T)==B::Read(Fit,T));
   Verify(B::Set(Alt,S,B::Read(Fit,S))==Fit);
   if(B::Collectible(S,I))Verify(B::TargetSlot(B::Key(S,I))==S);
  }
 }
 for(int S=B::Legacy;S<B::Functional;++S)Fit=B::Set(Fit,S,0);
 Verify(Fit==Old);
}

// This in-memory fixture models only the new families. It retains the real
// row numbers so model IDs 64–66 and catalogue IDs 512–559 cross old limits.
struct FInventory:std::vector<int>
{
 bool Contains(int Item)const{return std::find(begin(),end(),Item)!=end();}
};
template<class T> struct FList
{
 T Rows[A::End]{};
 bool IsValidIndex(int K)const{return K>=0&&K<A::End;}
 const T& operator[](int K)const{return Rows[K];}
};
struct FDrop {int Quality=0,FirstValue=0,SecondValue=0;};
struct FItem {int Model,Unlock,Pellets;float Interval;};
struct FBook
{
 FInventory Owned;
 FList<FDrop> Rolls;
 FList<int> GunXP;
 int JourneyId=1,CampaignSeed=45,Level=1200,Wave=17,Alloy=3,Sparks=0,Equipped=-1;
 int GunCount()const{return A::End;}
 FItem Gun(int Item)const
 {
  if(!A::Gun(Item))return {-1,1000000,0,0};
  const auto& X=Catalog[Item-A::First];
  return {X.Model,X.Level,X.Rays,X.Delay};
 }
 bool CanFind(int Item)const{return A::Gun(Item)&&Gun(Item).Unlock<=Level;}
};
void CheckOffers()
{
 for(int Gap=0;Gap<6;++Gap)
 {
  FBook P;
  P.Owned.push_back(-1);
  P.Owned.push_back(A::End);
  for(int M=0;M<6;++M)
   if(M!=Gap)P.Owned.push_back(A::First+M*8);
  P.Equipped=P.Owned.back();
  for(int Seed=1;Seed<=36;++Seed)
  {
   P.CampaignSeed=99*Seed;P.Wave=1+Seed*4;
   const auto Scout=Driftbound::Scout(P);
   const auto Rank=Rankbook::Offer(P,1);
   Verify(A::Family(Scout)==Gap);
   Verify(Rank.Fresh&&Rank.NewFamily&&Rank.Id==A::First+Gap*8+7);
   for(int Site=0;Site<3;++Site)
   {
    const auto Picks=RedoubtBank::Detail::Offers(P,Site,Seed);
    std::set<int> Distinct;
    bool Found=false;
    for(int K:Picks.Id)
    {
     Verify(P.CanFind(K)&&Distinct.insert(K).second);
     Found|=A::Family(K)==Gap;
    }
    Verify(Found&&Distinct.size()==4&&Picks.Id[3]==P.Equipped);
   }
  }
  P.Owned.push_back(A::First+Gap*8+7);
  const auto Have=Rankbook::Offer(P,1);
  Verify(Have.Fresh&&!Have.NewFamily);
  for(int K=A::First;K<A::End;++K)if(!P.Owned.Contains(K))P.Owned.push_back(K);
  const auto Master=Rankbook::Offer(P,1);
  Verify(!Master.Fresh&&!Master.NewFamily&&Master.Id==P.Equipped&&Driftbound::Scout(P)==-1);
 }
}

void CheckTemper()
{
 int Hits=0;
 float Mana=0,Ready=0,Timers[]={1.f,3.f,3.f,0.f};
 KilnGrowth::FContact C{Id,Id,0,true,true,true,false,true,0};
 for(int J=0;J<4;++J)
 {
  C.Campaign=J!=0;C.Technique=J!=1;C.Live=J!=2;C.SnapshotId=J==3?Id-1:Id;
  KilnGrowth::FShot Test;
  Verify(!Test.Resolve(C,Hits,Mana,100,Ready,Timers)&&Hits==0&&Mana==0);
 }
 C.Campaign=C.Technique=C.Live=true;C.SnapshotId=Id;
 for(int J=1;J<=360;++J)
 {
  C.Time+=2.f;
  C.SnapshotRank=KilnGrowth::Rank(Hits);
  Mana=0;
  KilnGrowth::FShot One;
  const bool Rank=One.Resolve(C,Hits,Mana,100,Ready,Timers);
  Verify(Hits==J&&Rank==(J==5||J==20||J==60||J==150||J==360));
  Verify(Mana==C.SnapshotRank);
  for(int K=1;K<7;++K)
   Verify(!One.Resolve(C,Hits,Mana,100,Ready,Timers)&&Hits==J&&Mana==C.SnapshotRank);
 }
 C.SnapshotRank=5;C.Refract=true;C.Time+=.5f;
 KilnGrowth::FShot Locked,Free;
 Verify(!Locked.Resolve(C,Hits,Mana,100,Ready,Timers)&&Timers[1]==3&&Hits==360);
 C.Time+=1.f;
 Verify(!Free.Resolve(C,Hits,Mana,100,Ready,Timers)&&Timers[1]==2.5f&&Timers[2]==3&&Hits==360);
 int Matches=0;
 for(int Class=0;Class<FluxClasses::Count;++Class)Matches+=int(FluxMastery::Gun(Class,A::ModelFor(Id)));
 Verify(Matches>0);
}

void CheckReels()
{
 for(int M=A::Fulmar;M<=A::Shearwater;++M)
 {
  Id=G::Gun(M,A::End,[](int X){return Highwater::Model(X);});
  Verify(Id==A::First+(M-A::Fulmar)*8);
  Verify(G::Family(M)==M&&!G::Edge(M));
  for(int Rate:{18,24,30,60,120})
  {
   Hz=Rate;
   int Rounds=0,Traits=0,Foe=-1;
   const float Dt=1.f/float(Rate);
   float Clock=0;
   A::FCycle Reel;
   for(int I=0;I<4*Rate;++I)
   {
    const float T=I*Dt;
    const float Aim=G::Sight(M,T)?1.f:0.f;
    const bool Held=G::Pull(M,T,Dt);
    Reel.Step(Id,Dt,Aim,Held);
    Clock-=Dt;
    if(!Held||Clock>0)continue;
    const auto V=Reel.Plan(Id,Aim);
    const int Target=G::Target(M,T);
    Verify(Target>=0&&Target<3&&G::Mark(M,Target).X>0);
    const bool Change=Reel.Primed&&Foe!=Target;
    if(A::Technique(Id,V,V.Rays-1,V.Passes-1,false,Change))++Traits;
    ++Rounds;
    Foe=Target;
    Reel.EndShot(Id,true,Aim);
    Clock=V.Delay*Catalog[Id-A::First].Delay;
   }
   Verify(Rounds>1&&Traits>0);
  }
 }
 for(int M=Arsenal::FirstModel;M<Arsenal::ModelCount;++M)
 {
  Id=G::Gun(M,Arsenal::End,[](int X){return Highwater::Model(X);});
  Verify(Id==Arsenal::FirstIn(M-Arsenal::FirstModel)&&Arsenal::ModelFor(Id)==M);
  Verify(G::Family(M)==M&&!G::Edge(M)&&Rivet::Valid(M));
  int Matches=0;
  for(int Class=0;Class<FluxClasses::Count;++Class)Matches+=int(FluxMastery::Gun(Class,M));
  Verify(Matches>0&&Matches<FluxClasses::Count);
 }
 for(int K=0;K<EdgeLaw::Families;++K)Verify(G::Family(G::Models+K)==K&&G::Edge(G::Models+K)&&G::Example(G::Models+K)>=0);
}

int Run()
{
 std::set<int> Cells,Audio;
 std::set<std::string> Names,Effects;
 for(int I=0;I<V::Cells;++I)
 {
  const int P=V::Position(I);
  Verify(P>=0&&P<V::Cells&&Cells.insert(P).second);
  for(int D:{-1,1})
  {
   Verify(V::Move(V::Move(I,0,D),0,-D)==I);
   Verify(V::Move(V::Move(I,D,0),-D,0)==I);
   Verify(V::Move(I,D*6,0)==I&&V::Move(I,0,D*V::Rows(V::Page(I)))==I);
   Verify(V::Page(V::Turn(I,D))==V::Wrap(V::Page(I)+D,V::Pages));
  }
 }
 Verify(!A::Gun(A::First-1)&&!A::Gun(A::End)&&!A::Handles(A::Fulmar-1)&&!A::Handles(A::ModelCount));
 Verify(A::ModelFor(-1)==-1&&A::ModelFor(A::End)==-1&&A::Audio(60,0)==-1&&A::Audio(65,4)==-1);
 for(int I=0;I<=1500;++I)
  Verify(A::Reserve(I)==(I%15==8)&&(!A::Reserve(I)||(!Highwater::Reserve(I)&&!BrassBook::Reserve(I)&&I%3!=0)));
 for(int I=448;I<512;++I)
 {
  Verify(Highwater::Model(I)==53+(I-448)/8);
  Verify(Highwater::Socket(Highwater::Model(I))==53+(I-448)%32/8);
 }
 constexpr int Roles[]={0,1,5,2,3,7},Summits[]={2,0,0,1,1,0},Sockets[]={53,54,55,56,53,55};
 for(Id=A::First;Id<A::End;++Id)
 {
  Hz=0;
  const int K=Id-A::First,M=A::ModelFor(Id),Index=K/8;
  const auto& Row=Catalog[K];
  Verify(Row.Model==M&&Highwater::Model(Id)==M&&Highwater::SharedRig(M)&&Highwater::Socket(M)==Sockets[Index]);
  Verify(QuickRules::Role(M)==Roles[Index]&&SummitRules::Family(M)==Summits[Index]);
  Verify(ReceiverMotion::Valid(M)&&Rivet::Valid(M)&&Gunplay::Detachable(M));
  Verify(Row.Damage>0&&Row.Delay>.04f&&Row.Cone>0&&Row.Reload>0&&Row.Rounds>=2);
  Verify(Row.Level>0&&Row.Level<=1200&&(K%8==0||Row.Level>Catalog[K-1].Level));
  Verify(Names.insert(Row.Name).second&&Effects.insert(A::Effect(Id)).second);
  Verify(A::Deep(Id)==(K%8>=4)&&A::Family(Id)==Index&&A::Tune(Id)==K%4);
  Verify((A::Stagger(Id)>0)==(A::Deep(Id)&&M!=A::Helmsman));
  Verify(A::Scale(Id,0,0,true,true)==(A::Tune(Id)==3?1.24f:1.f)*A::Scale(Id,0,0,false,true));
  if(K%8==0)for(int J=0;J<4;++J)Verify(Audio.insert(A::Audio(M,J)).second);
  CheckGear();CheckTemper();
  for(int Rate:{15,18,24,30,60,90,120,144,240})
  {
   Hz=Rate;CheckRate(M);
  }
 }
 Verify(Audio.size()==24&&*Audio.begin()==1472&&*Audio.rbegin()==1495);
 CheckReels();CheckOffers();
 std::printf("PASS Archipelago checks=%d firearms=48 rates=9 livePatterns=30 vaultCells=%d gearSwaps=7776 temperShots=17280 expOffers=1080 legacy=%d models=%d classes=%d\n",Checks,V::Cells,A::First,G::Models,int(FluxClasses::Count));
 return 0;
}
}
int main(){return Probe::Run();}
