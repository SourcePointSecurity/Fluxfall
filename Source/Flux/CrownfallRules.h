#pragma once
#include "StrongholdRules.h"
#include "AttireRules.h"
#include "BossPactRules.h"

namespace Crownfall
{
 constexpr int FirstHall=5,Zones=6,Colossi=3,Stations=3,Charges=2;
 constexpr unsigned Salt=0x7613c0b7u;
 constexpr int Bound(int V,int End){return V<0?0:V>End?End:V;}
 constexpr bool Valid(int Id){return Id>=0&&Id<Zones;}
 constexpr int Kind(int Id){return Valid(Id)?Id/2:-1;}
 constexpr bool Gate(int G){return G>=0&&G<Stations;}
 constexpr int Salvo=0,Arc=1,Lance=2;
 constexpr const char* Names[]={"Prism Reach","Mirror Shoal","Coal Lift","Ember Mile","Bellgarden","Lantern Trench"};
 constexpr const char* Lords[]={"Ray Regent","Ash Locomotive","Tide Bell"};
 constexpr const char* StationsByName[]={"Salvo","Arc","Lance"};
 constexpr const char* Attacks[][2]={
  {"Vane split","Sun fork"},{"Skate turn","Double reef"},{"Rail fan","Switchback"},
  {"Cinder hook","Iron viaduct"},{"Peal","Petal crown"},{"Pearl dive","Spiral wake"}};
 constexpr unsigned Color[]={0x42f5fe,0x9c90ff,0xff9144,0xff5347,0x57ffc8,0xff7fb6};
 constexpr unsigned Beacon[]={0xffc149,0x47e9ff,0xff7698};
 // Every regular signing gets two different Wardens' companions. Each
 // lane visits every court once per six Keeps. No consecutive offer ever
 // repeats a court, even if the player changes contracts every time.
 constexpr int Deal(int Seed,int Hall,int Lane){
  if(Hall<FirstHall||!Driftbound::Route(Lane))return -1;
  const unsigned Draw=Driftbound::Mix(unsigned(Seed)^Salt);
  const unsigned Turn=unsigned(Hall-FirstHall);
  const unsigned Beat=Turn%3u+unsigned(Lane-1);
  const int Lord=int((Draw%3u+Beat*(1+((Draw>>6)&1u)))%3u);
  return Lord*2+int((Turn^(Draw>>(8+Lord)))&1u);
 }
 template<class S> constexpr int Offer(const S& P,int Lane){
  if(P.JourneyId!=1||P.Wave<17||Driftbound::Step(P.Wave)!=0||
     P.TrekPaid>=Driftbound::Hall(P.Wave)||P.Astral.Paid>=Driftbound::Hall(P.Wave))return -1;
  return Deal(P.CampaignSeed,Driftbound::Hall(P.Wave),Lane);
 }
 template<class S> void Sign(S& P,bool Scored){
  auto& A=P.Astral;
  A.Hall=A.Seed=A.Lane=0;
  if(Scored||Offer(P,P.TrekLane)<0||!Driftbound::Signed(P)||
    !Driftbound::FreshDeck(P)||!Driftbound::FreshAssignments(P))return;
  A.Hall=P.TrekHall;A.Seed=P.CampaignSeed;A.Lane=P.TrekLane;
 }
 template<class S> int SignedCourt(const S& P){
  const auto& A=P.Astral;
  if(P.JourneyId!=1||A.Hall<FirstHall||A.Seed!=P.CampaignSeed||A.Lane!=P.TrekLane||
   A.Hall!=P.TrekHall||A.Paid>=A.Hall||!Driftbound::Signed(P)||
   !Driftbound::FreshDeck(P)||!Driftbound::FreshAssignments(P))return -1;
  return Deal(A.Seed,A.Hall,A.Lane);
 }
 template<class S> int Here(const S& P){
  return P.TrekPaid>=P.TrekHall||Driftbound::Step(P.Wave)!=3?-1:SignedCourt(P);
 }
 template<class S> void Repair(S& P){
  auto& A=P.Astral;
  if(A.Stars<0||A.Stars>0xffffff)A.Stars=0;
  if(A.Paid<FirstHall||A.Paid>Driftbound::Hall(P.Wave))A.Paid=0;
  if(!Valid(SignedCourt(P))||P.TrekPaid>=P.TrekHall)A.Hall=A.Seed=A.Lane=0;
 }
 constexpr int Count(int Book,int Z){
  return Valid(Z)&&Book>=0&&Book<=0xffffff?(Book>>(Z*4))&15:0;
 }
 constexpr int Rank(int Book,int Z){
  const int N=Count(Book,Z);
  return N>=15?5:N>=10?4:N>=6?3:N>=3?2:N>=1?1:0;
 }
 constexpr int Rise(int Book,int Z,int Add){
  if(!Valid(Z)||Book<0||Book>0xffffff||Add<1)return Book;
  const int By=Bound(Add,15-Count(Book,Z));
  return Book+(By<<(4*Z));
 }
 // A station chooses a ring and provides one immediate refill. The first
 // call reopens the choice. No held input, cooldown, fee or loadout change.
 constexpr int Rings[][Stations]={{3,6,15},{11,10,7},{4,2,1},{12,13,0},{14,5,9},{15,9,8}};
 constexpr int Ring(int Zone,int G){
  return Valid(Zone)&&Gate(G)?FluxAttire::FirstRing+Rings[Zone][G]:-1;
 }
 constexpr int Default(int Z){return Valid(Z)?(Z+1)%Stations:-1;}
 constexpr int Rounds(int RankValue){return 32+Bound(RankValue,5)*4;}
 constexpr int Energy(int RankValue){return 22+Bound(RankValue,5)*4;}
 constexpr float Lift(int RankValue){return .08f+.01f*Bound(RankValue,5);}
 constexpr float Refresh(int RankValue){return 1.25f+.15f*Bound(RankValue,5);}
 constexpr int Audio(int Zone,int Event){
  return Valid(Zone)&&Event>=0&&Event<8?1612+8*Kind(Zone)+Event:-1;
 }
 // Local X points opposite the escape lane. All added circles stay in
 // that half-plane. Even the largest warnings leave a 2 m route out.
 struct FCell { int Back,Side; };
 constexpr FCell Pattern[Zones][6]={
  {{205,293},{205,-293},{312,194},{312,-194},{139,506},{139,-506}},
  {{45,346},{300,-183},{20,353},{339,196},{20,-353},{339,-196}},
  {{344,84},{0,-350},{342,32},{683,77},{12,-351},{361,-323}},
  {{10,350},{350,0},{2,350},{348,346},{354,0},{676,-170}},
  {{325,164},{32,-360},{358,0},{582,291},{582,-291},{930,0}},
  {{88,343},{329,-144},{116,332},{322,-105},{116,-530},{484,498}}
 };
 constexpr FCell Cell(int Z,int Act,int Lane){
  return Valid(Z)&&Act>=0&&Act<2&&Lane>=1&&Lane<=(Act?4:2)?
   Pattern[Z][Act*2+Lane-1]:FCell{0,0};
 }
 struct FScore
 {
  int Act=0,Won=0,Cuts=0,Choice[Charges]={-1,-1};
  bool Live=false;
  constexpr bool Open()const{return !Live&&Act>=0&&Act<Charges&&!Gate(Choice[Act]);}
  constexpr bool Touch(int G){
   if(!Open()||!Gate(G))return false;
   Choice[Act]=G;
   return true;
  }
  constexpr int Selected()const{return Gate(Choice[1])?Choice[1]:Choice[0];}
  constexpr int Focus(int Z)const{return Gate(Selected())?Selected():Default(Z);}
  constexpr bool Begin(){
   if(Act>=Charges||Live)return false;
   Live=true;return true;
  }
  constexpr bool Resolve(bool Good,bool Stopped){
   if(!Live||Act>=Charges)return false;
   Live=false;++Act;Won+=int(Good);Cuts+=int(Good&&Stopped);return true;
  }
  constexpr bool Travel()const{return Gate(Choice[0])&&Gate(Choice[1])&&Choice[0]!=Choice[1];}
  constexpr int Stars()const{return 1+int(Won==2)+int(Travel());}
 };
 struct FPrize
 {
  int Id=-1,XP=0,Alloy=0,Tier=0,Before=0,After=0,Book=0;
 };
 constexpr FPrize Reward(int Level,int Book,int Z,const FScore& Score){
  if(!Valid(Z)||Level<1)return {};
  const int New=Rise(Book,Z,Score.Stars()),R=Rank(New,Z),Old=Rank(Book,Z);
  const int Raw=2+int(R>=2)+int(R>=4)+int(Score.Won==2);
  return {Ring(Z,Score.Focus(Z)),120+36*R+30*Score.Won+30*int(Score.Travel()),
   12+4*R+6*Score.Cuts+12*int(R>Old),Bound(Raw,FluxAttire::LevelCap(Level)),Old,R,New};
 }
 // TrekPay must already have accepted this exact hall in the current
 // full-clear transaction. A failed advancement cannot mint extra gear.
 template<class S> bool Redeem(const S& P,int Z){
  return Valid(Z)&&Driftbound::Step(P.Wave)==3&&P.TrekPaid==P.TrekHall&&SignedCourt(P)==Z;
 }
 static_assert(Ring(2,1)==114&&Audio(5,7)==1635&&Count(Rise(0,5,18),5)==15);
}
