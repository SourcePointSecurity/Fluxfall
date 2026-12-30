#pragma once
#include "SpellVerseMotion.h"

namespace FluxVerses
{
 struct FView {
  FPoint Player,Aim;
  int Current=-1;
 };
 // Compare by a common cost. The engine checks visibility separately
 // before accepting an improvement. A moving target stays pinned between
 // handoffs and a directed cast cannot choose an enemy behind the player.
 constexpr double Skip=1.e20;
 inline double Priority(const FTrack& Track,FView View,int Index,FPoint Point,bool Hit,bool Wind,bool Initial){
  if(Index<0||!Point.Sane()||!View.Player.Sane()||!View.Aim.Sane()||!Track.Plan.Ready())return Skip;
  const auto& Rule=Track.Plan;
  const bool Wolf=Rule.Kind()==EKind::Wolf;
  const auto Source=Wolf&&Rule.B()&&!Initial?Track.Anchor:View.Player;
  const auto Delta=Point-Source;
  const auto Gap2=Delta.Size2();
  const double Distance=std::sqrt(Gap2);
  if(!Initial&&Wolf){
   if(Distance>Rule.Reach())return Skip;
   const auto Facing=Delta.Unit().Dot(View.Aim);
   return (Wind?0.:8100.)+Distance+(1.-Facing)*180.-(View.Current==Index?73.:0.);
  }
  if(!Initial&&Track.NextBeat>0&&((Rule.Kind()==EKind::Storm&&Rule.B())||Rule.Kind()==EKind::Seed)){
   const double D=(Point-Track.Previous).Size2();
   if(D>Rule.Jump()*Rule.Jump()||Distance>Rule.Reach()+Rule.Jump())return Skip;
   return D+(Hit?1.e8:0.)+(View.Current==Index?1.e7:0.);
  }
  if(Distance>Rule.Reach())return Skip;
  if(!Initial&&Track.Plan.Kind()==EKind::Moon)return Index==View.Current?0.:Skip;
  const double Facing=Delta.Unit().Dot(View.Aim);
  if(Facing<.936)return Skip;
  return (1.-Facing)*93000.+Distance*.14-(View.Current==Index?38.:0.);
 }

 // Small, self-contained gallery. The three foes move through the casts
 // using the same target cost, hit regions and contact caps as the field.
 struct FStage {
  static constexpr int Count=3;
  FTrack Scene;
  FEnemy Enemies[Count]{};
  FPoint Foes[Count]{};
  double Lit[Count]{-1,-1,-1};
  int Host=-1,Last=-1;
  bool Fired=false;
  static FPoint Body(int Id,double Time){
   if(Id==0)return {793.+68.*std::sin(Time*2.42),-119.+154.*std::sin(Time*2.9),21.};
   if(Id==1)return {646.+147.*std::cos(Time*2.15),284.-87.*std::sin(Time*3.15),0.};
   return {1097.+61.*std::cos(Time*1.74),-243.-83.*std::cos(Time*1.52),33.};
  }
  FSample Move(const FTrack& State,double Time){
   const auto& Rule=State.Plan;
   const bool Walking=Rule.Kind()==EKind::Ice||Rule.Kind()==EKind::Thread;
   for(int I=0;I<Count;++I)Foes[I]=Body(I,Time);
   const auto Path=Rule.Kind()==EKind::Ice?Time/.76:Time/1.36;
   const double Stride=Walking?469.*Smooth(Path):68.*std::sin(Time*3.9);
   const FPoint Player{0.,Stride,0.};
   const bool HandOff=(Rule.Kind()==EKind::Storm&&Rule.B())||Rule.Kind()==EKind::Seed;
   const bool Free=!HandOff&&(Rule.Kind()==EKind::Storm||Rule.Kind()==EKind::Wolf);
   const int AimAt=Free?int(Time/.58)%Count:0;
   const auto Aim=Rule.Kind()==EKind::Sun?Arc(.13*std::sin(Time*4.)):(Foes[AimAt]-Player).Unit();
   const bool Recheck=Rule.Selects()&&(Free||(HandOff&&Last!=State.NextBeat));
   int Best=Host;
   if(Recheck){
    double Score=Skip;Best=-1;
    for(int I=0;I<Count;++I){
     const double Cost=Priority(State,{Player,Aim,Host},I,Foes[I],Enemies[I].Count>0,
         I==1&&Time>.44&&Time<1.62,false);
     if(Cost<Score){Score=Cost;Best=I;}
    }
    Last=State.NextBeat;
   }
   const bool Changed=Host!=Best||(Recheck&&HandOff);
   Host=Best;
   return {Player,Aim,Host>=0?Foes[Host]:FPoint{},Host>=0,Changed,Host==1&&Time>.44&&Time<1.62,
     Host>=0&&!Enemies[Host].Count};
  }
  bool Cast(FPlan Rule,double Seconds){
   *this=FStage{};
   if(!Rule.Ready()||!(Seconds>=0&&Seconds<1.e6))return false;
   const auto First=Body(0,0.);
   Host=0;Last=0;
   for(int I=0;I<Count;++I)Foes[I]=Body(I,0.);
   if(!Scene.Begin(Rule,{{},First.Unit(),First,true,true,false},First))return false;
   const double Life=Clamp(Seconds,0.,Rule.Life()-.001);
   auto Input=[&](const FTrack& State,double Time){return Move(State,Time);};
   auto Pulse=[&](FTrack& State,const FMap& Map){
    int Seen=0;Fired=true;
    for(int J=0;J<Count&&Seen<Map.Limit;++J){
     const int Id=(J+Max(Host,0))%Count;
     const auto Region=Map.Region(Foes[Id]);
     if(Region<0)continue;
     const auto Cost=State.Book.Amount(Rule,Enemies[Id],Map.Index,1.e9,false)*Map.Weight(Rule,Region);
     if(State.Book.Pay(Enemies[Id],Map.Index,Cost)){
      Lit[Id]=State.Age;++Seen;
      State.Ward(Map,Id==Host&&State.Counter);
     }
    }
    return true;
   };
   // Fixed gallery samples also make a reduced-motion illustration
   // identical regardless of the local display refresh rate.
   constexpr double Period=1./24.;
   for(int I=0;I<196&&Scene.Age+.000001<Life;++I){
    if(!Step(Scene,Clamp(Life-Scene.Age,0.,Period),Input,Pulse))return false;
   }
   return Scene.Age+.00001>=Life;
  }
 };
}
