#pragma once
#include "StrongholdRules.h"
#include "SummitRules.h"
#include "DungeonRoute.h"
#include "ZenithRules.h"

// Only durable achievements drive the recommendation. No new rank, choice,
// loss, objective or reward is saved by the atlas.
namespace RouteCompass
{
 enum ERoute : int { Discovery, Mastery, Dungeon, Summit, Scored, Parcels, Total };
 enum EReason : int { Start, Keep, Chapter, Resume, Claim, Visit, Ascend, Climb, Unlock, Polaris, Record };
 struct FSurvey
 {
  Rankbook::FRecord Journey;
  int Sector=1,Stage[3]{},Room[3]{},Wins[3]{},Stars[3]{};
  bool Accessible[3]{},HaveFind=false;
 };
 struct FPick
 {
  int Row=Discovery,Site=0;
  EReason Why=Start;
 };
 constexpr int FirstSector(int Site){return (Site+1)*Driftbound::Length+1;}
 inline Rankbook::FTask Next(const Rankbook::FRecord& R){
  const auto G=Rankbook::Requirements(R.Rank+1);
  for(auto Task:{G.A,G.B,G.C})if(R.Value(Task)<Task.Need)return Task;
  return {};
 }
 inline int Vault(const FSurvey& S,bool Upgrade){
  for(int I=0;I<3;++I)if(S.Accessible[I]&&S.Stage[I]==int(Upgrade))return I;
  return -1;
 }
 inline int Peak(const FSurvey& S,bool New){
  int Best=-1;
  for(int I=0;I<3;++I){
   if(!SummitRules::Unlocked(S.Sector,I)||(New&&S.Wins[I]))continue;
   if(Best<0||S.Stars[I]>S.Stars[Best]||(S.Stars[I]==S.Stars[Best]&&S.Wins[I]<S.Wins[Best]))Best=I;
  }
  return Best;
 }
 inline FPick Suggest(const FSurvey& S){
  const auto& R=S.Journey;
  if(R.Paid<R.Rank)return {Parcels,0,Claim};
  for(int I=0;I<3;++I)if(S.Accessible[I]&&S.Room[I]>0)return {Dungeon,I,Resume};
  const int Lane=S.HaveFind?Discovery:Mastery;
  if(!R.Rank)return {Lane,0,Start};
  if(R.Rank>=Rankbook::Last){
   const int Z=Peak(S,false);
   if(Z>=0&&S.Stars[Z]>0)return {Summit,Z,Polaris};
   return {Scored,0,Record};
  }
  const auto Task=Next(R);
  if(Task.Type==Rankbook::Defeats||Task.Type==Rankbook::Keeps)
   return {Lane,0,R.Rank==1?Keep:Chapter};
  if(Task.Type==Rankbook::Ascended){
   const int Upgrade=Vault(S,true);
   if(Upgrade>=0)return {Dungeon,Upgrade,Ascend};
  }
  if(Task.Type==Rankbook::Dungeons||Task.Type==Rankbook::Destinations||Task.Type==Rankbook::Ascended){
   const int Z=Vault(S,false);
   if(Z>=0)return {Dungeon,Z,Visit};
  }
  const int Z=Peak(S,Task.Type!=Rankbook::Summits);
  if(Z>=0)return {Summit,Z,Task.Type==Rankbook::Summits?Polaris:Climb};
  // Getting to a locked peak takes completed keeps, never dungeon replays.
  return {Lane,0,Unlock};
 }
 struct FCursor
 {
  int Row=Discovery,Site=0,PeakSite=0;
  bool Neutral=false,Centered=false;
  void Go(FPick Target){
   Row=Target.Row;
   if(Row==Dungeon)Site=Target.Site;
   if(Row==Summit)PeakSite=Target.Site;
  }
  int Zone()const{return Row==Dungeon?Site:Row==Summit?PeakSite:0;}
  bool At(FPick Target)const{return Row==Target.Row&&Zone()==Target.Site;}
  bool Page()const{return Row==Dungeon||Row==Summit;}
  bool Move(int DX,int DY,double X,double Y){
   const double AX=X<0?-X:X,AY=Y<0?-Y:Y;
   if(AX<.34&&AY<.34)Centered=true;
   if(!DX&&!DY&&Centered&&(AX>.71||AY>.71)){
    if(AX>AY)DX=X>0?1:-1;
    else DY=Y<0?1:-1;
   }
   if(!DX&&!DY)return false;
   Centered=false;
   if(DY)Row=(Row+Total+DY)%Total;
   else if(Row==Dungeon)Site=(Site+3+DX)%3;
   else if(Row==Summit)PeakSite=(PeakSite+3+DX)%3;
   return true;
  }
 };
}
