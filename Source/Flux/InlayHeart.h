#pragma once
#include "InlayRules.h"

namespace Filigree
{
 constexpr float Rest(int Set){
  return Set==Quay?6.f:Set==Kiln?8.f:Set==Loom?7.f:Set==Choir?9.f:Set==Reef?12.f:Set==Gale?9.f:0.f;
 }
 constexpr float Plant=.5f,Stagger=.7f,HealCap=.06f,Shelter=.08f;
 constexpr int WindRounds(int Mag){return Mag>0?1+(Mag-1)/6:0;}
 constexpr float Ember(int Lv){return 16.f+1.35f*(Lv<1?1:Lv);}
 constexpr float Left(float Clock,float Dt){return Clock<=Dt+.00001f?0.f:Clock-Dt;}
 struct FProc
 {
  int Lock=0,Cinders=0,Hush=0,Ammo=0,Previous=-1;
  float Mana=0,Cool=0,Power=0,Heal=0,Guard=0,ReloadCut=0;
  bool ReturnDash=false;
 };
 // Independent cooldowns, but a new set inherits any longer remaining
 // cooldown from the old rig. Changing heroes and refitting cannot rearm.
 struct FBeat
 {
  int Hero=-1,Code=0,Gun=-1,School=-1;
  float Delay[Sets]={};
  float Still=0,Forge=0,Duel=0,Song=0,Reclaim=0,Lost=0,Draft=0;
  unsigned Serial=0;
  bool Armed(int S)const{return Tier(Code,S)&&Delay[S]<=0;}
  void Next(){Serial=Serial>=0x0fffffffU?1:Serial+1;}
  void Bind(int Owner,int Worn,int Held){
   const bool Refit=Owner!=Hero||Worn!=Code;
   if(!Refit&&Held==Gun)return;
   if(Refit){
    float Remaining=0;
    for(float Wait:Delay)if(Wait>Remaining)Remaining=Wait;
    for(int S=0;S<Sets;++S)if(Tier(Worn,S)&&!Tier(Code,S))Delay[S]=Remaining;
    Hero=Owner;Code=Worn;School=-1;Duel=Reclaim=Lost=0;
   }
   Next();Gun=Held;Still=Forge=Song=Draft=0;
  }
  void Step(float Dt,float Aim){
   if(!(Dt>0)||!std::isfinite(Dt))return;
   for(float& D:Delay)D=Left(D,Dt);
   Still=Aim>=.72f&&Armed(Quay)?(Still+Dt>=Plant-.00001f?Plant:Still+Dt):0;
   Forge=Left(Forge,Dt);Duel=Left(Duel,Dt);Song=Left(Song,Dt);
   Reclaim=Left(Reclaim,Dt);Draft=Left(Draft,Dt);
   if(!Duel)School=-1;
   if(!Reclaim)Lost=0;
  }
  void Reload(int Filled,int Mag){
   if(!Armed(Kiln)||Mag<1||Filled<Mag-Mag/2||Filled>Mag)return;
   Next();Forge=5;
  }
  void Wound(float Loss){
   if(Armed(Reef)&&Loss>0&&std::isfinite(Loss)){Lost=Loss;Reclaim=4;}
  }
  FProc Dash(float Missing,float Maximum){
   FProc Out;
   if(Armed(Gale)){Next();Draft=2.5f;}
   if(Armed(Reef)&&Reclaim>0&&Missing>0&&Maximum>0){
    Out.Heal=Lost>Missing?Missing:Lost;
    if(Out.Heal>Maximum*HealCap)Out.Heal=Maximum*HealCap;
    Out.Guard=Tier(Code,Reef)==4?Maximum*Shelter:0.f;
    Reclaim=Lost=0;Delay[Reef]=Rest(Reef);
   }
   return Out;
  }
  FProc Cast(int Id,float Space,float FirstLeft){
   FProc Out;
   if(!Armed(Loom)||Id<0)return Out;
   if(Duel>0&&School>=0&&School!=Id){
    if(Space>0)Out.Mana=Space<8?Space:8;
    if(Tier(Code,Loom)==4&&FirstLeft>.25f)Out.Cool=FirstLeft>2.05f?1.8f:FirstLeft-.25f;
    if(Out.Mana>0||Out.Cool>0){
     Out.Previous=School;School=-1;Duel=0;Delay[Loom]=Rest(Loom);
     return Out;
    }
   }
   School=Id;Duel=6;
   return Out;
  }
  // Preserve the eligibility at trigger time for projectiles. A weapon
  // change, a new reload primer or a fresh dash makes older tickets stale.
  unsigned Ticket()const{return Code&&Serial?(Serial<<1)|unsigned(Still>=Plant):0;}
  FProc Contact(unsigned Stamp,bool Regular,bool Crit,float PowerLeft,int Space,int Mag,float DashLeft,float ReloadLeft=0){
   FProc Out;
   if(!Stamp||(Stamp>>1)!=Serial)return Out;
   if(Regular&&(Stamp&1)&&Armed(Quay)){
    Out.Lock=Tier(Code,Quay)==4?4:1;Still=0;Delay[Quay]=Rest(Quay);
   }
   if(Forge>0&&Armed(Kiln)){
    Out.Cinders=Tier(Code,Kiln)==4?4:1;Forge=0;Delay[Kiln]=Rest(Kiln);
   }
   if(Crit&&PowerLeft>0&&Armed(Choir)){
    if(Song<=0)Song=4;
    else{
     Out.Power=PowerLeft<1.6f?PowerLeft:1.6f;
     Out.Hush=Tier(Code,Choir)==4?3:0;
     Song=0;Delay[Choir]=Rest(Choir);
    }
   }
   if(Draft>0&&Armed(Gale)){
    const int Fill=WindRounds(Mag);
    Out.Ammo=Space>0&&ReloadLeft<=0?(Fill<Space?Fill:Space):0;
    // A late rocket may arrive after an empty gun began reloading. Never
    // synthesize a reload completion, skip the refill, or go over capacity.
    if(ReloadLeft>.05f)Out.ReloadCut=ReloadLeft>=.5f?.45f:ReloadLeft-.05f;
    Out.ReturnDash=Tier(Code,Gale)==4&&DashLeft>0;
    if(Out.Ammo||Out.ReturnDash||Out.ReloadCut>0){Draft=0;Delay[Gale]=Rest(Gale);}
   }
   return Out;
  }
 };
}
