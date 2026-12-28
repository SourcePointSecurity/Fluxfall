#include "ReserveRules.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>

namespace {
int Checks=0;
#define CHECK(x) do{++Checks;if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::exit(1);}}while(false)
template<typename T>
struct List:std::vector<T>{
 using std::vector<T>::vector;
 int Num()const{return int(this->size());}
 bool Contains(T Value)const{return std::find(this->begin(),this->end(),Value)!=this->end();}
 bool IsValidIndex(int Id)const{return Id>=0&&Id<Num();}
};
struct Item{bool Favorite=false;};
struct Spec{int Model;};
struct Profile{
 int JourneyId=1,CampaignSeed=757,Level=1000,Equipped=0,Wave=41;
 int TrekGun=-1,TrekReserve=0,TrekHall=0,TrekPaid=10,TrekLane=0,TrekSeals=0;
 int Count=480;
 List<int> Owned,GunXP;
 List<Item> Rolls;
 explicit Profile(int N=480):Count(N),GunXP(N),Rolls(N){for(int I=0;I<N;++I)Owned.push_back(I);}
 int GunCount()const{return Count;}
 int GunLevel(int Id)const{return 1+int(std::floor((std::sqrt(49.+.4*GunXP[Id])-7.)/2.));}
 Spec Gun(int Id)const{return {Id%57};}
 bool CanFind(int Id)const{return Id>=0&&Id<Count;}
};
using namespace ReserveStudy;
void Quotes(){
 Profile A(2);
 CHECK(Budget(1)==1&&Budget(3)==3&&Budget(7)==5&&Budget(20)==8);
 CHECK(Limit==45&&Needed(Limit)==22440&&Budget(Limit)==10&&Needed(1)==0);
 CHECK(XP(0)==180&&XP(3)==780&&XP(-1)==0&&XP(4)==0);
 for(int X=0;X<Needed(Limit);++X){
  A.GunXP[1]=X;
  auto Q=Quote(A,1);
  CHECK(Candidate(A,1)&&Q.Mk==A.GunLevel(1)&&Q.Next>Q.Mk&&Q.Short==Needed(Q.Next)-X);
  CHECK(Q.Current==Budget(A.GunLevel(1))&&Q.Low>=Q.Current&&Q.High>=Q.Low&&Q.High<=10);
  for(int I=0;I<4;++I){
   A.GunXP[1]=X+XP(I);
   int Actual=A.GunLevel(1),Preview=Promote(Q.Mk,X+XP(I));
   CHECK(Actual==Preview&&Budget(Actual)>=Q.Low&&Budget(Actual)<=Q.High);
   if(I==0)CHECK(Q.Low==Budget(Actual));
   if(I==3)CHECK(Q.High==Budget(Actual));
  }
 }
 A.GunXP[1]=22440;
 CHECK(!Candidate(A,1)&&!Quote(A,1).Mk);
}
void Choices(){
 Profile A;
 A.Rolls[3].Favorite=true;A.Rolls[217].Favorite=true;A.Rolls[301].Favorite=true;
 A.Rolls[302].Favorite=true;A.GunXP[302]=Needed(Limit);
 std::array<int,480> Seen{};
 for(int H=0;H<1000;++H){
  A.Wave=41+4*H;A.TrekPaid=10+H;
  FHand D;D.Deal(A,-1);
  CHECK(D.Count==3&&D.PinCount==3&&D.Pick()==-1&&!D.Changed(A,-1));
  CHECK(!D.NextPin(A)&&D.Toggle()&&A.Rolls[D.Pick()].Favorite);
  CHECK(A.Gun(D.Guns[0]).Model!=A.Gun(D.Guns[1]).Model);
  CHECK(A.Gun(D.Guns[1]).Model!=A.Gun(D.Guns[2]).Model);
  CHECK(A.Gun(D.Guns[0]).Model!=A.Gun(D.Guns[2]).Model);
  FHand B;B.Deal(A,-1);
  for(int I=0;I<3;++I){
   CHECK(B.Guns[I]==D.Guns[I]&&D.Pick()==D.Guns[I]&&Candidate(A,D.Pick()));
   ++Seen[D.Pick()];D.Step(1);
  }
  CHECK(D.Pick()==D.Guns[0]);
  D.Step(-1);CHECK(D.Pick()==D.Guns[2]);D.Step(1);
  const int First=D.Pick();
  for(int I=0;I<3;++I){
   CHECK(D.NextPin(A)&&A.Rolls[D.Pick()].Favorite&&D.Pick()!=302);
   CHECK((D.Pick()==First)==(I==2));
  }
  CHECK(D.Toggle()&&D.Pick()==-1);
  D.Deal(A,77);CHECK(!D.Count&&!D.Toggle()&&!D.Open);
 }
 CHECK(std::count_if(Seen.begin(),Seen.end(),[](int x){return x>0;})>=400);
 for(int N=1;N<=4;++N){
  Profile P(N);FHand D;D.Deal(P,-1);CHECK(D.Count==N-1);
  CHECK(D.Toggle()==(N>1));CHECK(!D.NextPin(P));
  for(int I:P.Owned)P.GunXP[I]=Needed(Limit);
  D.Deal(P,-1);CHECK(!D.Count&&!D.Open&&!D.Toggle());
  P.GunXP[0]=0;D.Deal(P,-1);CHECK(!D.Count);
 }
 // Even a nearly all-pinned collection has an unpinned option.
 for(int I=1;I<480;++I)A.Rolls[I].Favorite=true;
 for(int I=1;I<480;++I){
  A.Rolls[I].Favorite=false;A.GunXP[I]=0;
  FHand Picks;Picks.Deal(A,-1);
  CHECK(Picks.Toggle()&&A.Rolls[Picks.Pick()].Favorite);
  Picks.Step(1);CHECK(Picks.Pick()==I&&!A.Rolls[Picks.Pick()].Favorite);
  Picks.Step(1);CHECK(Picks.NextPin(A)&&A.Rolls[Picks.Pick()].Favorite);
  Picks.Step(1);CHECK(Picks.Pick()==I);
  Picks.Close();CHECK(Picks.Pick()==-1&&!A.TrekReserve);
  A.Rolls[I].Favorite=true;
 }
 FHand OnlyPins;OnlyPins.Deal(A,-1);
 CHECK(!OnlyPins.Open&&OnlyPins.Pick()==-1&&OnlyPins.Toggle()&&OnlyPins.Count==3);
 CHECK(OnlyPins.Toggle()&&!OnlyPins.Open&&!A.TrekReserve&&A.Equipped==0);
 Profile Shift(3);FHand D;D.Deal(Shift,-1);CHECK(D.Toggle());
 Shift.Equipped=D.Pick();CHECK(D.Changed(Shift,-1));
 Shift.Equipped=0;Shift.Level++;CHECK(D.Changed(Shift,-1));
 --Shift.Level;Shift.Owned.pop_back();CHECK(D.Changed(Shift,-1));
}
void Payment(){
 for(int Seals=0;Seals<=3;++Seals){
  Profile P(4);P.Equipped=2;
  CHECK(Sign(P,0)&&P.TrekReserve==1&&Read(P)==0&&P.TrekGun==2);
  CHECK(!Sign(P,3)&&P.TrekReserve==1&&P.GunXP[0]==0);
  for(int I=0;I<3;++I){
   CHECK(Driftbound::Record(P,I<Seals)==(I<Seals));
   CHECK(!Grant(P,0,Seals));
   ++P.Wave;
   Profile Copy=P;
   Driftbound::Repair(Copy);Repair(Copy);
   CHECK(Read(Copy)==0&&Copy.TrekSeals==P.TrekSeals);P=Copy;
  }
  P.Equipped=0;P.GunXP[0]=Needed(Limit);
  Repair(P);CHECK(Read(P)==0);
  CHECK(Driftbound::Claim(P)&&!Driftbound::Claim(P));
  CHECK(!Grant(P,1,Seals)&&Grant(P,0,Seals)==XP(Seals));
  CHECK(!P.TrekReserve&&!Grant(P,0,Seals)&&P.GunXP[0]==Needed(Limit)+XP(Seals));
  CHECK(P.Equipped==0&&P.TrekGun==2&&P.TrekSeals==(1<<Seals)-1);
 }
 Profile P(5);
 P.Owned.pop_back();CHECK(!Sign(P,1)&&!P.TrekLane);
 P.Owned.push_back(4);CHECK(!Sign(P,0)&&!Sign(P,-1)&&!Sign(P,5)&&!Sign(P,999999));
 P.GunXP[1]=Needed(Limit);CHECK(!Sign(P,1));
 CHECK(Sign(P,2));
 for(int Kind=0;Kind<9;++Kind){
  Profile A=P;
  if(Kind==0)A.TrekReserve=0;
  if(Kind==1)A.TrekReserve=std::numeric_limits<int>::min();
  if(Kind==2)A.TrekReserve=std::numeric_limits<int>::max();
  if(Kind==3)A.TrekReserve=A.TrekGun+1;
  if(Kind==4)A.TrekLane=Driftbound::Temper;
  if(Kind==5)A.TrekHall=0;
  if(Kind==6)A.Wave+=4;
  if(Kind==7)A.Owned.erase(A.Owned.begin()+2);
  if(Kind==8)A.TrekPaid=A.TrekHall;
  CHECK(Read(A)<0);Driftbound::Repair(A);Repair(A);
  CHECK(!A.TrekReserve&&!A.GunXP[2]);
 }
 for(int Mode:{0,2}){
  Profile A(5);A.JourneyId=Mode;
  CHECK(!Sign(A,1));
  FHand D;D.Deal(A,-1);CHECK(!D.Count);
 }
 P.Wave+=3;P.GunXP[2]=2147483640;CHECK(Driftbound::Claim(P));
 CHECK(Grant(P,2,3)==7&&!Grant(P,2,3)&&P.GunXP[2]==2147483647);
}
}
int main(){
 Quotes();Choices();Payment();
 std::printf("Reserve complete PASS checks=%d thresholds=%d hands=1000\n",Checks,ReserveStudy::Needed(ReserveStudy::Limit));
}
