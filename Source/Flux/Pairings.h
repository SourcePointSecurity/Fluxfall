#pragma once
#include "ArsenalBook.h"
#include "InlayRules.h"
#include "PatternLaw.h"
#include "AuroraBook.h"
#include "CrewRules.h"

// Project existing loot, never issue one. A plan can suggest either two pairs
// or the second tier of a single set. Only the four Atelier sockets can change.
namespace CrewPairings
{
 enum class EView { Fit, Piece, Gun };
 struct FPlan {int Main,Other,Hand;};
 using PatternLaw::Volley;using PatternLaw::Sidearm;using PatternLaw::Scatter;
 using PatternLaw::Precision;using PatternLaw::Siege;using PatternLaw::Channel;
 using Filigree::Quay;using Filigree::Kiln;using Filigree::Loom;
 using Filigree::Choir;using Filigree::Reef;using Filigree::Gale;
 inline constexpr FPlan Deck[][2]={
  {{Kiln,Gale,Volley},   {Choir,Gale,Precision}}, // Vega
  {{Reef,Reef,Scatter},  {Reef,Loom,Sidearm}},   // Moss
  {{Quay,Kiln,Siege},    {Loom,Loom,Channel}},   // Lux
  {{Kiln,Kiln,Volley},   {Kiln,Loom,Siege}},     // Flint
  {{Gale,Gale,Sidearm},  {Gale,Reef,Precision}}, // Nyx
  {{Quay,Gale,Volley},   {Choir,Choir,Sidearm}}, // Sol
  {{Quay,Quay,Precision},{Reef,Choir,Volley}},   // Rook
  {{Loom,Quay,Channel},  {Loom,Choir,Precision}},// Iris
  {{Gale,Kiln,Scatter},  {Gale,Gale,Siege}},     // Tern
  {{Reef,Quay,Sidearm},  {Loom,Reef,Channel}},   // Briar
  {{Loom,Kiln,Channel},  {Loom,Gale,Volley}},    // Lyra
  {{Choir,Quay,Precision},{Choir,Reef,Sidearm}}, // Beryl
  {{Gale,Choir,Volley},  {Kiln,Choir,Precision}},// Echo
  {{Kiln,Reef,Scatter},  {Reef,Reef,Channel}},   // Ferris
  {{Quay,Reef,Scatter},  {Gale,Kiln,Sidearm}},   // Kora
  {{Loom,Gale,Channel},  {Loom,Kiln,Volley}},    // Vale
  {{Gale,Reef,Scatter},  {Choir,Loom,Sidearm}},  // Juno
  {{Reef,Kiln,Siege},    {Kiln,Kiln,Siege}},     // Cairn
  {{Gale,Quay,Scatter},  {Choir,Gale,Sidearm}},  // Rill when present
  {{Choir,Loom,Volley},  {Loom,Reef,Precision}}, // Orris when present
  {{Quay,Loom,Volley},   {Loom,Choir,Precision}},   // Suri
  {{Gale,Kiln,Scatter},  {Reef,Gale,Sidearm}},   // Kest
  {{Gale,Quay,Precision},{Choir,Gale,Volley}},
  {{Kiln,Reef,Scatter},{Choir,Kiln,Siege}},
  {{Reef,Reef,Channel},{Loom,Reef,Sidearm}},
  {{Loom,Quay,Sidearm},{Gale,Loom,Volley}},
  {{Reef,Kiln,Scatter},{Quay,Gale,Siege}},
  {{Gale,Gale,Sidearm},{Quay,Choir,Precision}},
  {{Gale,Kiln,Scatter},{Reef,Choir,Volley}},
  {{Choir,Quay,Precision},{Kiln,Choir,Volley}},
  {{Loom,Reef,Channel},{Reef,Kiln,Siege}},
  {{Kiln,Kiln,Siege},{Gale,Reef,Scatter}},
  {{Loom,Loom,Channel},{Choir,Loom,Precision}},
  {{Gale,Choir,Precision},{Quay,Kiln,Sidearm}},
  {{Reef,Quay,Volley},{Loom,Reef,Channel}},
  {{Quay,Choir,Volley},{Gale,Quay,Sidearm}},
  {{Choir,Choir,Precision},{Quay,Gale,Volley}},
  {{Kiln,Loom,Siege},{Gale,Kiln,Channel}},
  {{Reef,Gale,Scatter},{Kiln,Choir,Siege}},
  {{Loom,Kiln,Channel},{Gale,Kiln,Scatter}},
  {{Reef,Reef,Sidearm},{Quay,Reef,Volley}},
  {{Choir,Gale,Precision},{Quay,Loom,Channel}},
  {{Gale,Loom,Sidearm},{Choir,Quay,Precision}},
  {{Kiln,Quay,Siege},{Reef,Kiln,Scatter}},
  {{Loom,Gale,Channel},{Reef,Quay,Scatter}},
  {{Gale,Quay,Volley},{Loom,Choir,Sidearm}},
  {{Choir,Kiln,Precision},{Loom,Quay,Volley}},
  {{Loom,Choir,Channel},{Reef,Gale,Sidearm}},
  {{Kiln,Choir,Precision},{Gale,Quay,Volley}}, // Aris
  {{Quay,Kiln,Siege},{Reef,Gale,Scatter}}, // Beck
  {{Reef,Loom,Channel},{Choir,Quay,Volley}}, // Ceto
  {{Quay,Choir,Precision},{Kiln,Loom,Sidearm}}, // Dian
  {{Loom,Kiln,Channel},{Quay,Reef,Siege}}, // Enzo
  {{Gale,Quay,Volley},{Choir,Reef,Sidearm}}, // Faye
  {{Quay,Reef,Siege},{Gale,Kiln,Scatter}}, // Goro
  {{Gale,Kiln,Scatter},{Reef,Quay,Volley}}, // Hali
  {{Choir,Kiln,Precision},{Quay,Loom,Channel}}, // Ivar
  {{Reef,Choir,Scatter},{Loom,Gale,Channel}}, // Lumi
  {{Gale,Kiln,Volley},{Quay,Choir,Siege}}, // Pax
  {{Loom,Quay,Channel},{Choir,Gale,Precision}}, // Yara
 };
 constexpr int Pilots=Crew::Count;
 static_assert(Pilots<=int(sizeof(Deck)/sizeof(Deck[0])));
 constexpr bool Pilot(int Id){return Id>=0&&Id<Pilots;}
 constexpr bool Canonical(int Code){return Code>=0&&Code<4096&&Filigree::Restore(Code,Filigree::Full)==Code;}
 template<class S> bool Available(const S& P,int Hero,int Code){
  return P.JourneyId==1&&Pilot(Hero)&&P.InlayFits.IsValidIndex(Hero)&&
   P.InlayBag>=0&&P.InlayBag<=Filigree::Full&&Canonical(Code)&&Filigree::Restore(Code,P.InlayBag)==Code;
 }
 constexpr int Tiers(int Code){
  int N=0;
  for(int S=0;S<Filigree::Sets;++S)N+=Filigree::Tier(Code,S)/2;
  return N;
 }
 constexpr int Match(FPlan Plan,int Code){
  if(Plan.Main==Plan.Other)return Filigree::Tier(Code,Plan.Main)/2;
  return int(Filigree::Tier(Code,Plan.Main)>0)+int(Filigree::Tier(Code,Plan.Other)>0);
 }
 struct FFit
 {
  int Worn=0,After=0,Goal=0,Have=0,Missing=-1;
  bool operator==(const FFit&)const=default;
 };
 // Check all six ways to split four sockets. Try only owned replacements.
 // Preserve unrelated fittings and reject any net loss of active tiers.
 constexpr FFit Suggest(FPlan Plan,int Bag,int Code){
  using namespace Filigree;
  if(Bag<0||Bag>Full||Plan.Main<0||Plan.Main>=Sets||Plan.Other<0||Plan.Other>=Sets)return {};
  FFit Out;
  Out.Worn=Out.After=Restore(Code,Bag);
  const int Keep=Tiers(Out.Worn);
  int Best=-1;
  for(int Split=0;Split<16;++Split){
   if(Plan.Main==Plan.Other?Split!=15:Size(Split)!=2)continue;
   int Goal=0,Have=0,Same=0;
   for(int K=0;K<Slots;++K){
    const int Id=Slots*((Split&(1<<K))?Plan.Main:Plan.Other)+K;
    Goal=Put(Goal,K,Id);
    if(Has(Bag,Id))Have|=1<<K;
    if(At(Out.Worn,K)==Id)++Same;
   }
   for(int Take=Have;;Take=(Take-1)&Have){
    int Next=Out.Worn,Changes=0;
    for(int K=0;K<Slots;++K)if(Take&(1<<K)){
     const int Id=At(Goal,K);
     Changes+=int(At(Next,K)!=Id);
     Next=Put(Next,K,Id);
    }
    const int Active=Tiers(Next);
    if(Active>=Keep){
     const int Score=10000*Match(Plan,Next)+Active+100*Size(Have)+
      10*(4-Changes)+Same+5*int(Tier(Next,Plan.Main)!=0);
     if(Score>Best){Best=Score;Out.After=Next;Out.Goal=Goal;Out.Have=Size(Have);}
    }
    if(!Take)break;
   }
  }
  // Pin the piece that finishes a pair first. The player's current pin
  // remains independent until explicitly replaced from the target preview.
  int Priority=-1;
  for(int K=0;K<Slots;++K){
   const int Id=At(Out.Goal,K),Set=Group(Id);
   if(Has(Bag,Id))continue;
   const int N=Count(Restore(Out.Goal,Bag),Set);
   const int Score=int(Set==Plan.Main)+2*(N%2);
   if(Score>Priority){Out.Missing=Id;Priority=Score;}
  }
  return Out;
 }
 struct FCollection
 {
  int Owned=0,Count=0,Eligible=0,Target=-1,NextLevel=0;
  bool operator==(const FCollection&)const=default;
 };
 template<class S> FCollection Browse(const S& P,int Grip,int Current){
  FCollection Out;
  if(P.JourneyId!=1||Grip<Volley||Grip>Channel)return Out;
  bool Models[Arsenal::ModelCount]={};
  for(int Id:P.Owned)if(Id>=0&&Id<P.GunCount()){
   const int M=P.Gun(Id).Model;
   if(M>=0&&M<Arsenal::ModelCount)Models[M]=true;
  }
  int Best=-1,Level=-1;
  for(int I=0;I<P.GunCount();++I){
   const auto& Gun=P.Gun(I);
   if(PatternLaw::Hand(Gun.Model)!=Grip||AuroraBook::Zone(I)>=0)continue;
   ++Out.Count;
   if(P.Owned.Contains(I)){++Out.Owned;continue;}
   if(!P.CanFind(I)){
    if(Gun.Unlock>P.Level&&(!Out.NextLevel||Gun.Unlock<Out.NextLevel))Out.NextLevel=Gun.Unlock;
    continue;
   }
   ++Out.Eligible;
   // Keep an already matching card. Prefer an unseen firing style, then
   // the most recent unlock. Catalog order breaks ties deterministically.
   const int Rank=I==Current?2:int(Gun.Model>=0&&Gun.Model<Arsenal::ModelCount&&!Models[Gun.Model]);
   if(Rank>Best||(Rank==Best&&Gun.Unlock>Level)){Best=Rank;Level=Gun.Unlock;Out.Target=I;}
  }
  return Out;
 }
 struct FProposal
 {
  int Hero=-1,Bag=0,Pin=-1,Find=-1,Sector=0,Level=0;
  bool Boss=false,Board=false;
  FFit Fit;
  FCollection Guns;
  bool operator==(const FProposal&)const=default;
  bool CanPin()const{return Filigree::Valid(Fit.Missing)&&Fit.Missing!=Pin;}
  bool CanOffer()const{return Board&&Guns.Target>=0&&Guns.Target!=Find;}
 };
 template<class S> FProposal Read(const S& P,bool Boss,bool Board,int Find){
  FProposal Out;
  if(!Available(P,P.Hero,0))return Out;
  Out.Hero=P.Hero;Out.Bag=P.InlayBag;Out.Pin=P.InlayPin;Out.Find=Board?Find:-1;
  Out.Sector=P.Wave;Out.Level=P.Level;Out.Boss=Boss;Out.Board=Board;
  const FPlan Plan=Deck[P.Hero][int(Boss)];
  Out.Fit=Suggest(Plan,Out.Bag,Filigree::Kit(P));
  Out.Guns=Browse(P,Plan.Hand,Out.Find);
  return Out;
 }
}
