#pragma once

// No engine clock, actor or RNG dependencies. All deadlines are sector combat age.
namespace Lens
{
 constexpr int Specs=3,Rows=4,Thresholds[]={8,35,75,150};
 enum EStep:int {Hit,Reload,Dash,Spell,None};
 constexpr bool Valid(int S){return S>=0&&S<Specs;}
 constexpr bool Row(int R){return R>=0&&R<Rows;}
 constexpr int Pick(int C,int R){return Row(R)?(C>>(R*2))&3:0;}
 constexpr int Set(int C,int R,int V){
  return Row(R)&&V>=0&&V<=2?(C&~(3<<(R*2)))|(V<<(R*2)):C;
 }
 // A core can be switched off without forgetting the remaining three choices.
 constexpr bool Legal(int C){
  return C>=0&&C<256&&Pick(C,0)!=3&&Pick(C,1)!=3&&Pick(C,2)!=3&&Pick(C,3)!=3;
 }
 constexpr int Clean(int C,int Level){
  if(!Legal(C))return 0;
  for(int R=0;R<Rows;R++)if(Level<Thresholds[R])C=Set(C,R,0);
  return C;
 }
 constexpr EStep Need(int S,int C,int I){
  if(I<0||I>=3||!Valid(S)||!Pick(C,0))return None;
  constexpr EStep Routes[Specs][2][3]={
   {{Hit,Reload,Hit},{Hit,Dash,Hit}},
   {{Hit,Spell,Hit},{Hit,Dash,Hit}},
   {{Spell,Hit,Spell},{Hit,Spell,Reload}}};
  return Routes[S][Pick(C,0)==2][I];
 }
 constexpr float Duration(int S){return S==0?5.f:7.f;}
 constexpr float Lock=16;
 struct FRider
 {
  float Ammo=0,Mana=0,Shield=0,DashTrim=0,HealTrim=0,MagicTrim=0,Recovery=0,Stun=0;
  int School=-1;
  bool Event=false;
 };
 struct FRun
 {
  int Spec=-1,Code=0,Step=0,School=-1,Threads=0;
  unsigned Epoch=1,LastVictim=0;
  bool Victim=false,Extended=false,Rooted=false,Announced=false,BankedEvade=false;
  float Unlock=0,End=0,Start=0,Guard=0;
  void Advance(){if(!++Epoch)++Epoch;}
  void Sync(int S,int C){
   if(Spec==S&&Code==C)return;
   const float OldLock=Unlock;
   const unsigned OldEpoch=Epoch;
   *this=FRun{};
   Spec=S;Code=C;Unlock=OldLock;Epoch=OldEpoch;Advance();
  }
  bool Enabled()const{return Valid(Spec)&&Legal(Code)&&Pick(Code,0)>0;}
  bool Live(float T)const{return Enabled()&&Start<=T&&T<End;}
  bool Ready(float T)const{return Enabled()&&Step==3&&T>=Unlock;}
  float Dial(float T)const{
   if(!Enabled())return 0;
   if(Live(T))return (End-T)/(End-Start);
   return Step/3.f;
  }
  bool Feed(float T,EStep E){
   if(E==None||Live(T)||!Enabled()||Need(Spec,Code,Step)!=E)return false;
   ++Step;Advance();return true;
  }
  bool Spend(float T,bool Heal,FRider& Out,bool HealResetsEvade=false){
   if((Spec==1)!=Heal||!Ready(T))return false;
   Start=T;End=T+Duration(Spec);Unlock=T+Lock;
   Step=Threads=0;Victim=Extended=Rooted=Announced=false;School=-1;
   Guard=Spec==1?.14f:0.f;Advance();
   if(Spec<2){
    // Medic's heal-reset capstone would erase an immediate trim.
    // Snapshot it now. One following evade within this ward can consume it.
    BankedEvade=Spec==1&&HealResetsEvade&&Pick(Code,1)==1;
    if(Pick(Code,1)==1&&!BankedEvade)Out.DashTrim=2.f;
    if(Pick(Code,1)==2){if(Spec==0)Out.Ammo=.20f;else Out.Mana=16;}
   }
   return true;
  }
  FRider During(float T,EStep E,int Id){
   FRider Out;
   if(!Live(T))return Out;
   if(E==Dash&&BankedEvade){
    BankedEvade=false;Out.DashTrim=2.f;Out.Event=true;return Out;
   }
   if(Spec==2){
    if(E==Spell&&School<0&&Id>=0&&Id<8){
     School=Id;Threads=3;Advance();Out.Event=true;
     Out.School=Id;Out.Mana=16;Out.MagicTrim=1.25f;
     if(Pick(Code,1)==1)Out.HealTrim=2;
     if(Pick(Code,1)==2)Out.Shield=.06f;
    }
   }else if(!Extended&&((Pick(Code,2)==1&&E==Reload)||(Pick(Code,2)==2&&E==Spell))){
    Extended=true;Out.Event=true;
    if(Spec==0)End+=1.5f;
    else Guard+=.05f;
   }
   return Out;
  }
  // Mechanical benefit can only be claimed once per discharge. Extra pellets
  // inherit a target-specific gun multiplier and cannot spend more threads.
  float Contact(float T,unsigned Id,bool Boss,FRider& Out){
   if(!Live(T))return 1;
   if(Spec==0){
    const bool Same=Id==LastVictim;
    const bool Crown=Victim&&((Pick(Code,3)==1&&Same)||(Pick(Code,3)==2&&!Same));
    Victim=true;LastVictim=Id;
    return Crown?1.22f:1.12f;
   }
   if(Spec==2&&School>=0&&Threads>0){
    --Threads;Out.School=School;Out.Mana=3;
    if(Pick(Code,2)==1)Out.MagicTrim=.50f;
    if(Pick(Code,2)==2)Out.Recovery=.025f;
    if(Pick(Code,3)==1&&!Boss)Out.Stun=.55f;
    if(Pick(Code,3)==2)Out.Mana+=4;
   }
   return 1;
  }
  float Intercept(float T,float Health,float Incoming,bool Near){
   if(Spec!=1||!Live(T)||Incoming<=0||Health<=0)return Incoming;
   const bool Crown=(Near&&Pick(Code,3)==1)||(!Near&&Pick(Code,3)==2);
   if(Crown&&!Rooted){Guard+=.06f;Rooted=true;}
   const float Limit=Guard*Health,Want=Incoming*(Crown?.65f:.40f);
   const float Block=Limit<Want?Limit:Want;
   Guard=Block>=Limit?0.f:Guard-Block/Health;
   return Incoming-Block;
  }
 };
}
