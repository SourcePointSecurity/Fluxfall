#pragma once
#include "RehearsalJudge.h"

// Pure simulation rules. No UObjects, global random stream or profile data.
// Marks are indexed by the articulated range targets, left to right.
namespace Rehearsal
{
 // The three original studies also index the physical brass models.
 // Keep Valid() restricted to those indices, including for RangeSign::Bind.
 constexpr int Studies=3,Beats=5,Plates=3,Veteran=Studies,Drills=Studies+1;
 static_assert(Beats==Judge::Count);
 constexpr double Period=7.,Duration=Period*Beats,Cutoff=5.;
 constexpr int Marks[Studies][Beats]={{1,0,2,1,0},{1,2,0,2,1},{1,2,0,1,2}};
 constexpr int Echoes[Beats]={2,0,1,1,0};
 constexpr bool Valid(int I){return I>=0&&I<Studies;}
 constexpr bool Available(int I){return I>=0&&I<Drills;}
 constexpr bool Target(int I){return I>=0&&I<Plates;}
 constexpr float Durability(int Level){return 410.f*(1.f+.035f*float(Level>1?Level-1:0));}
 constexpr float Incoming(int Wave){return 1.032f+.05f*float(Wave-1)+.078f*float(Wave>15?Wave-15:0);}
 struct FTrack
 {
  int Study=0;
  int Solved=0,Fired=0,Shattered=0,Weapons=0,Magic=0,NearMiss=0;
  int EchoHits=0,WakeUses=0,FrameUses=0;
  double Lost=0,Shielded=0;
  bool Done=false;
  Judge::FAttempt Plan;
  bool Advanced()const{return Study==Veteran&&Judge::ValidCourse(Plan.Course);}
  bool Matched(const FTrack& Other)const{
   return Study==Other.Study&&(Study!=Veteran||(Advanced()&&Other.Plan.Course==Plan.Course));
  }
  int Index(double T)const{return !(T>=0&&T<Duration)||(!Valid(Study)&&!Advanced())?-1:int(T/Period);}
  int Focus(int I)const{
   if(Advanced())return Judge::Plate(Judge::Order(Plan.Course,I)[0]);
   return Valid(Study)&&I>=0&&I<Beats?Marks[Study][I]:-1;
  }
  bool Won(int I)const{return I>=0&&I<Beats&&(Solved&(1<<I));}
  bool FiredAt(int I)const{return I>=0&&I<Beats&&(Fired&(1<<I));}
  bool Open(int I)const{return I>=0&&I<Beats&&!Won(I)&&!FiredAt(I);}
  int Stops()const{int Count=0;for(int I=0;I<Beats;++I)Count+=Won(I);return Count;}
  int Next(int I)const{
   if(Advanced())return Plan.Next(I);
   return Study==1&&I>=0&&I<Beats&&(Weapons&(1<<I))?Echoes[I]:Focus(I);
  }
  bool Crossing(int I)const{return Advanced()&&Open(I)&&Judge::Shift(Plan.Need(I));}
  int Points()const{return Advanced()?Plan.Points(Stops(),Lost):0;}
  int Medal()const{return Advanced()?Plan.Medal(Stops(),Lost):0;}
  float Armor(double T)const{
   const int I=Index(T);
   if(!Advanced()||I<0)return 1.f;
   return Won(I)?1.5f:Open(I)&&T-I*Period<Cutoff?.35f:1.f;
  }
  bool Shield(int K,double T)const{
   const int I=Index(T);
   return Study==2&&Focus(I)==K&&Open(I)&&T-I*Period<Cutoff;
  }
  // A contact may be a direct round, a real spell hit, a headshot,
  // a stagger applied between impacts, or an actual armor depletion.
  bool Touch(int K,double T,bool Direct,bool Spell,bool Critical,bool Stun,bool Break,double Y=0.){
   const int I=Index(T);
   if(!Target(K)||!Open(I)||T-I*Period>=Cutoff||K!=Next(I))return false;
   const int Flag=1<<I;
   if(Advanced()){
    if(!Plan.Advance(I,K,T-I*Period,Y,Direct,Spell,false))return false;
   }else if(Study==0){
    if(!(Critical||Stun||Break))return false;
   }else if(Study==1){
    if(!Direct)return false;
    if(!(Weapons&Flag)){Weapons|=Flag;return false;}
   }else{
    if(Direct)Weapons|=Flag;
    if(Spell)Magic|=Flag;
    if(!(Weapons&Magic&Flag))return false;
   }
   Solved|=Flag;return true;
  }
  bool Cross(double T,double Y){
   const int I=Index(T);
   if(!Crossing(I)||T-I*Period>=Cutoff)return false;
   const int Before=Plan.Step[I];
   Plan.Advance(I,-1,T-I*Period,Y,false,false,true);
   return Plan.Step[I]!=Before;
  }
  // Resolve each unanswered cue once. Tests exercise boundary crossings
  // independently of sampling frequency and the pause/resume path.
  bool Deadline(int I,double T){
   if(!Open(I)||!(T>=I*Period+Cutoff))return false;
   if(Advanced()){
    if(Plan.Step[I])NearMiss|=1<<I;
    Plan.Miss(I);
   }
   if((Weapons|Magic)&(1<<I))NearMiss|=1<<I;
   Fired|=1<<I;
   return true;
  }
 };
}
