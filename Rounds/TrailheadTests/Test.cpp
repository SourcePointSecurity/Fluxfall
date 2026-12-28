#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>
#include "TrailheadRules.h"
#include "PassageBook.h"
#include "RedoubtBank.h"
#include "BeaconBook.h"
#include "Playbill.h"

namespace
{
using namespace Trailhead;
int Checks;
void Check(bool Good,int At){
 ++Checks;
 if(!Good){std::printf("FAIL Test.cpp line %d\n",At);std::exit(1);}
}
#define EXPECT(v) Check(bool(v),__LINE__)

void Controls(){
 for(int N=1;N<=Capacity;++N){
  for(int Row=0;Row<N;++Row){
   FCursor C;C.Row=Row;
   EXPECT(C.Top(N)<=Row&&C.Top(N)+Window>Row);
   FKeys A;A.Accept=true;
   EXPECT(C.Read(A,N)==EMove::Wait);
   EXPECT(C.Read({},N)==EMove::Wait);
   auto Mix=A;Mix.Up=true;
   EXPECT(C.Read(Mix,N)==EMove::Wait&&C.Row==Row);
   EXPECT(C.Read(A,N)==EMove::Wait&&C.Row==Row);
   C.Read({},N);Mix.Up=false;Mix.Down=true;
   EXPECT(C.Read(Mix,N)==EMove::Wait&&C.Row==Row);
   C.Read({},N);Mix.Down=false;Mix.Y=1;
   EXPECT(C.Read(Mix,N)==EMove::Wait&&C.Row==Row);
   C.Read({},N);Mix.Y=0;Mix.X=1;
   EXPECT(C.Read(Mix,N)==EMove::Wait&&C.Row==Row);
   C.Read({},N);Mix.X=std::numeric_limits<float>::quiet_NaN();
   EXPECT(C.Read(Mix,N)==EMove::Wait&&C.Row==Row);
   C.Read({},N);Mix.X=0;Mix.Other=true;
   EXPECT(C.Read(Mix,N)==EMove::Wait&&C.Row==Row);
   C.Read({},N);EXPECT(C.Read(A,N)==EMove::Visit);A.Back=true;
   EXPECT(C.Read(A,N)==EMove::Return);
  }
  FCursor C;FKeys Down;Down.Y=1;C.Read({},N);
  for(int I=0;I<N;++I){
   EXPECT(C.Read(Down,N)==EMove::Browse&&C.Row==(I+1)%N);
   EXPECT(C.Read(Down,N)==EMove::Wait&&C.Row==(I+1)%N);
   C.Read({},N);
  }
  FKeys Up;Up.Up=true;
  EXPECT(C.Read(Up,N)==EMove::Browse&&C.Row==N-1);
 }
 Departure::FGate G;
 EXPECT(!G.Rising(1,true,false,true));
 EXPECT(!G.Rising(.21f,false,false,true));
 EXPECT(!G.Rising(1,true,false,true));
 EXPECT(!G.Rising(.1f,false,false,true));
 EXPECT(G.Rising(.7f,false,false,true));
 for(int I=0;I<180;++I)EXPECT(!G.Rising(1,true,false,true));
 EXPECT(!G.Rising(.05f,false,false,true));
 EXPECT(!G.Rising(.99f,true,false,false));
 EXPECT(!G.Rising(1,true,false,true));
 EXPECT(!G.Rising(0,false,false,true));
 EXPECT(G.Rising(0,true,false,true));
}
void Targets(){
 struct FRun{int Threat,Cleared,Counters,Seals,Lost;};
 for(int I=1;I<=2;++I){
  bool Possible[1001]{};
  int Top=0;
  for(int C=0;C<=15;++C)for(int S=0;S<=15;++S)for(int L=0;L<=15;++L){
   const int ScoreNow=ZenithRun::Score(FRun{I,15,C,S,L});
   EXPECT(ScoreNow>=0&&ScoreNow<=1000);
   Possible[ScoreNow]=true;
   if(ScoreNow>Top)Top=ScoreNow;
  }
  for(int Best=0;Best<=Top;++Best){
   const int Aim=Target(Best,I==2);
   EXPECT(Aim<=Top&&Possible[Aim]);
   EXPECT(Aim==Top||ZenithRun::Tier(Aim)>ZenithRun::Tier(Best));
   for(int V=0;V<Aim;++V)if(Possible[V])EXPECT(ZenithRun::Tier(V)<=ZenithRun::Tier(Best));
  }
 }
}
void Coverage(){
 struct FProfile {int JourneyId=1,CampaignSeed=757,Wave=1;} P;
 int Cases=0;
 for(P.Wave=1;P.Wave<=97;P.Wave+=4){
  for(int B=0;B<4096;++B){
   RouteCompass::FSurvey S;
   S.Sector=P.Wave;
   FStops T;
   S.Journey.Rank=B%10;S.Journey.Paid=B&1?0:S.Journey.Rank;
   T.Chest=(B&2)!=0;
   T.Theatre=Playbill::Allowed(P);T.Act=T.Theatre?((B/4)%6)-1:-1;
   T.Passage=PassageBook::Eligible(P);T.Room=T.Passage?(B/8)%4:0;
   T.Defense=RedoubtBank::Allowed(P);T.Wave=T.Defense?(B/32)%19:0;
   T.Beacon=BeaconBook::Available(1,P.Wave);T.Voyage=T.Beacon&&bool(B&64);
   T.Bonus.Live=P.Wave>=5;
   T.Bonus.Offer=Confluence::Deal(757,B,P.Wave>=13);
   T.Bonus.Marked=B%4?T.Bonus.Offer.Card[B%4-1]:-1;
   int Expected=2+int(T.Theatre)+int(T.Passage)+int(T.Defense)+int(T.Beacon)+int(S.Journey.Paid<S.Journey.Rank);
   for(int Z=0;Z<3;++Z){
    S.Accessible[Z]=AuroraRoute::Available(P.Wave,Z,Z>0?T.Clears[Z-1]:0);
    S.Room[Z]=S.Accessible[Z]?(B>>(2*Z+4))%4:0;
    S.Stars[Z]=(B+Z)%6;
    T.Clears[Z]=S.Accessible[Z]?(B/3+Z)%7:0;
    T.Offers[Z]=(B&(512<<Z))?Z:-1;
    Expected+=int(S.Accessible[Z])+int(SummitRules::Unlocked(P.Wave,Z)&&T.Offers[Z]>=0);
   }
   const auto List=Plan(S,T);
   EXPECT(List.Count==Expected&&List.Count<=Capacity);
   for(int I=0;I<List.Count;++I){
    const auto& V=List.Row[I];
    EXPECT(List.Find(V)==I);
    EXPECT(!I||V.Priority()>=List.Row[I-1].Priority());
    EXPECT(V.Route>=0&&V.Route<Types);
    if(V.Route==Confluence::Vault)EXPECT(S.Accessible[V.Site]&&V.Resume==(S.Room[V.Site]>0));
    if(V.Route==Confluence::Peak)EXPECT(SummitRules::Unlocked(P.Wave,V.Site)&&T.Offers[V.Site]>=0);
    if(V.Route==Confluence::Basin)EXPECT(V.Claim==T.Chest);
    if(V.Route==Confluence::Wardrobe)EXPECT(T.Passage&&V.Claim==(T.Room==3));
    if(V.Route==Confluence::Battery)EXPECT(T.Defense&&V.Resume==(T.Wave>0));
    if(V.Route==Confluence::Opera)EXPECT(T.Theatre&&V.Claim==(T.Act==4));
    if(V.Route==Confluence::Beacon)EXPECT(T.Beacon&&V.Resume==T.Voyage);
    if(V.Route==Parcel)EXPECT(S.Journey.Paid<S.Journey.Rank&&V.Claim);
    if(!T.Bonus.Live||!T.Bonus.Offer.Has(V.Route))EXPECT(V.Stamp==EStamp::Off);
    else if(T.Bonus.Marked==V.Route)EXPECT(V.Stamp==EStamp::Used);
    else EXPECT(V.Stamp==(T.Bonus.Marked<0?EStamp::Start:EStamp::Finish));
   }
   ++Cases;
  }
 }
 std::printf("%d junction fixtures. All and only unlocked destinations, no duplicates.\n",Cases);
}
void Ranked(){
 int Total=0,Old=0,First=0,Both=0;
 for(int A=0;A<6;++A)for(int B=0;B<6;++B)for(int C=0;C<6;++C){
  RouteCompass::FSurvey S;
  S.Journey.Rank=S.Journey.Paid=Rankbook::Last;S.Sector=37;
  S.Stars[0]=A;S.Stars[1]=B;S.Stars[2]=C;
  FStops T;
  for(int Z=0;Z<3;++Z){S.Wins[Z]=6;S.Accessible[Z]=true;T.Clears[Z]=6;T.Offers[Z]=Z;}
  T.Theatre=T.Beacon=T.Passage=T.Defense=T.Bonus.Live=true;
  const auto Tip=RouteCompass::Suggest(S);
  for(int Round=0;Round<24;++Round){
   T.Bonus.Offer=Confluence::Deal(757,Round,true);
   for(int Mark:T.Bonus.Offer.Card){
    T.Bonus.Marked=Mark;
    const auto List=Plan(S,T);
    ++Total;
    if(Tip.Row==RouteCompass::Summit&&Mark!=Confluence::Peak&&T.Bonus.Offer.Has(Confluence::Peak))++Old;
    int Found=0;
    if(List.Row[0].Stamp==EStamp::Finish)++First;
    for(int I=0;I<Window;++I)if(List.Row[I].Stamp==EStamp::Finish)Found|=1<<List.Row[I].Route;
    int Need=0;
    for(int K:T.Bonus.Offer.Card)if(K!=Mark)Need|=1<<K;
    if(Need==Found)++Both;
   }
  }
 }
 std::printf("%d rank-nine scenarios. Old suggestion matches a finishing stamp %d. First finder entry %d. Both finishing activities visible %d.\n",Total,Old,First,Both);
 EXPECT(Total==15552&&Old==3440&&First==Total&&Both==Total);
}
}
int main(){
 Controls();Targets();Coverage();Ranked();
 std::printf("Trip finder PASS %d checks.\n",Checks);
}
