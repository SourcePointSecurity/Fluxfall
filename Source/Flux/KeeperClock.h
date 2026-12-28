#pragma once
#include "SummitDuel.h"

// Palinor's three phrases share the CrownFight clock, reticle and socket mask.
// The handoff floor keeps automatic weapons and burst spells from skipping
// the first telegraph. Completed phrases never have to be paid for twice.
namespace BellKeeper
{
using SummitDuel::EPlay;
using SummitDuel::FClock;
constexpr int Type=33;
constexpr double Shore=880.,Inside=105.,Channel=132.,Offset=186.,Cross=128.;
constexpr double ReadyRange=1130.;
constexpr float FirstTell(int Stage){return Stage==0?2.12f:Stage==1?1.98f:2.22f;}
constexpr float Tell(int Stage,bool Hard){return FirstTell(Stage)-(Hard?.21f:0.f);}
constexpr float Pulse(int Stage){return Stage==0?1.05f:Stage==1?1.16f:.84f;}
constexpr float Power(int Stage,bool Hard){return (Stage==0?18.f:Stage==1?20.f:22.f)*(Hard?1.24f:1.f);}
constexpr bool OnDeck(double Distance2,double Height){
 return Distance2<=ReadyRange*ReadyRange&&Height>=-28.&&Height<460.;
}
constexpr double Gap(int Turn){return (Turn&1)?Offset:-Offset;}
constexpr double Sweep(double T){return Inside+(Shore-Inside)*T;}
constexpr double Crest(double T){return Inside+(Shore-Inside)*T;}
constexpr double Breakpoint(int Phase){return Phase==0?.68:Phase==1?.33:0.;}
inline float Limit(const FClock& C,int Verses,float HP,float Max,float Amount){
 if(Amount<=0.f||Max<=0.f||HP<=0.f)return 0;
 const float Hit=Amount*(C.Open()>0?1.46f:1.f);
 if(Verses>C.Stage)return SummitDuel::Damage(HP,Max,Hit);
 // Stay one percentage point above each normal transition until release.
 const float Hold=float(Breakpoint(C.Stage)+.01)*Max;
 return HP<=Hold?0.f:std::min(Hit,HP-Hold);
}
inline bool Cut(FClock& C,int Slot){
 if(!C.CanCut(Slot))return false;
 C.Broken|=Slot;++C.Cracks;
 if(!C.Lit()){++C.Stops;C.Left=std::min(.24f,C.Left);}
 return true;
}
enum class EBeat { Quiet, Raise, Strike, Open, Close };
inline EBeat Step(FClock& C,int& Verses,float Dt,bool Engaged){
 if(!(Dt>0)||!std::isfinite(Dt))return EBeat::Quiet;
 if(C.Play==EPlay::Roam&&!Engaged)return EBeat::Quiet;
 C.Left-=std::min(Dt,SummitDuel::MaxStep);
 if(C.Left>0)return EBeat::Quiet;
 const float Carry=-C.Left;
 const bool Hard=C.Level>0;
 switch(C.Play){
 case EPlay::Entry:case EPlay::Shift:
  C.Set(EPlay::Roam,.24f,Carry);return EBeat::Quiet;
 case EPlay::Roam:
  C.Move=4;C.Turn=(C.Turn%8)+1;C.Broken=0;C.CutOpen=false;
  C.Set(EPlay::Tell,Tell(C.Stage,Hard),Carry);return EBeat::Raise;
 case EPlay::Tell:
  ++C.Strikes;
  C.Set(EPlay::Cast,C.Broken==3?.44f:Pulse(C.Stage),Carry);
  return EBeat::Strike;
 case EPlay::Cast:
  Verses=std::max(Verses,C.Stage+1);
  C.CutOpen=C.Broken==3;
  C.Set(EPlay::Open,(C.CutOpen?3.18f:1.90f)-(Hard?.22f:0.f),Carry);
  return EBeat::Open;
 case EPlay::Open:
  C.Move=0;C.Broken=0;C.CutOpen=false;
  C.Set(EPlay::Roam,Hard?.86f:1.12f,Carry);return EBeat::Close;
 }
 return EBeat::Quiet;
}
// Units are cm in the locked strike frame. Bit 1 is the port lantern,
// bit 2 starboard. Either can be cut independently, including on the last tick.
inline bool Touch(int Stage,int Turn,int Live,double X,double Y,double Feet,double From,double To){
 if(!Live||Feet< -28.||Feet>210.||X*X+Y*Y>=Shore*Shore)return false;
 if(Stage==0){
  if(X<Sweep(From)-42.||X>Sweep(To)+42.)return false;
  return ((Live&1)&&Y<Gap(Turn)-Channel)||((Live&2)&&Y>Gap(Turn)+Channel);
 }
 if(Stage==1){
  if(Feet>=63.||!(Live&(Y<0?1:2)))return false;
  const double Distance=std::sqrt(X*X+Y*Y);
  return Distance>=Crest(From)-50.&&Distance<=Crest(To)+50.;
 }
 // The tidal cross has a single impact frame, independent of frame rate.
 if(From>=.46||To<.46)return false;
 return ((Live&1)&&std::abs(Y)<Cross)||((Live&2)&&std::abs(X)<Cross);
}
}
