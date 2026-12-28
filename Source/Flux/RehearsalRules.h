#pragma once

// Pure simulation rules. No UObjects, global random stream or profile data.
// Marks are indexed by the articulated range targets, left to right.
namespace Rehearsal
{
 constexpr int Studies=3,Beats=5,Plates=3;
 constexpr double Period=7.,Duration=Period*Beats,Cutoff=5.;
 constexpr int Marks[Studies][Beats]={{1,0,2,1,0},{1,2,0,2,1},{1,2,0,1,2}};
 constexpr int Echoes[Beats]={2,0,1,1,0};
 constexpr bool Valid(int I){return I>=0&&I<Studies;}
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
  int Index(double T)const{return T<0||T>=Duration||!Valid(Study)?-1:int(T/Period);}
  int Focus(int I)const{return Valid(Study)&&I>=0&&I<Beats?Marks[Study][I]:-1;}
  bool Won(int I)const{return I>=0&&I<Beats&&(Solved&(1<<I));}
  bool FiredAt(int I)const{return I>=0&&I<Beats&&(Fired&(1<<I));}
  bool Open(int I)const{return I>=0&&I<Beats&&!Won(I)&&!FiredAt(I);}
  int Stops()const{int Count=0;for(int I=0;I<Beats;++I)Count+=Won(I);return Count;}
  int Next(int I)const{return Study==1&&I>=0&&I<Beats&&(Weapons&(1<<I))?Echoes[I]:Focus(I);}
  bool Shield(int K,double T)const{
   const int I=Index(T);
   return Study==2&&Focus(I)==K&&Open(I)&&T-I*Period<Cutoff;
  }
  // A contact may be a direct round, a real spell hit, a headshot,
  // a stagger applied between impacts, or an actual armor depletion.
  bool Touch(int K,double T,bool Direct,bool Spell,bool Critical,bool Stun,bool Break){
   const int I=Index(T);
   if(!Target(K)||!Open(I)||T-I*Period>=Cutoff||K!=Next(I))return false;
   const int Flag=1<<I;
   if(Study==0){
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
  // Resolve each unanswered cue once. Tests exercise boundary crossings
  // independently of sampling frequency and the pause/resume path.
  bool Deadline(int I,double T){
   if(!Open(I)||T<I*Period+Cutoff)return false;
   if((Weapons|Magic)&(1<<I))NearMiss|=1<<I;
   Fired|=1<<I;
   return true;
  }
 };
}
