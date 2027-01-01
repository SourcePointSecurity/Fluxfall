#pragma once
#include "JourneyRules.h"

// Presentation state only. Never stored in the player profile.
namespace BeaconGuide
{
 enum class Tip : int {None,Walk,Aim,Find,Partner,Spell,Magic,Recast,Mastery,Skill,Cache};
 constexpr int Pages=6,TabWidth=216,TabHeight=38,ArtsPage=4,EnemyPage=5;
 constexpr int TabX(int I){return 571+222*(I%3);}
 constexpr int TabY(int I){return 27+43*(I/3);}
 static_assert(TabY(2)+TabHeight<TabY(3));
 static_assert(TabX(Pages-1)+TabWidth<=1232);
 constexpr unsigned Bit(Tip T){return 1u<<int(T);}
 struct Context {
  bool Ready=false,Settings=false,Lab=false,Menu=false,Practice=false,Blocked=false;
 };
 struct Keys {
  bool Title=false,Room=false,Letter=false,Back=false,Prev=false,Next=false,Mute=false;
 };
 struct Frame {
  int Wave=0;
  bool Moving=false,Firing=false,NewGun=false,Cast=false,Mark=false,Point=false,Cache=false,Danger=false;
  bool Partner=false,CanCast=false,CanRecast=false,Recast=false;
 };
 struct Guide {
  int Page=-1;
  bool Room=false,Muted=false,Fresh=false,Started=false;
  unsigned Seen=0,Queue=0;
  Tip Showing=Tip::None;
  float Time=0,Gap=0,Age=0,Quiet=0;
  bool Active()const{return Page>=0;}
  bool Teaching(int Wave)const{return Fresh&&!Muted&&Wave>=1&&Wave<=3;}
  void Sector(bool Campaign,int Wave,int Kills,int Level,bool NewGun=false){
   Page=-1;Room=false;Showing=Tip::None;
   if(!Campaign)return;
   if(!Started){Started=true;Fresh=Wave==1&&!Kills&&Level==1;}
   Showing=Current=Tip::None;Gap=Time=Age=Quiet=0;
   // Preserve only an unacknowledged first find, even on the last kill.
   Queue=Fresh&&Wave>=1&&Wave<=3?((Queue|(NewGun?Bit(Tip::Find):0u))&Bit(Tip::Find)&~Seen):0u;
  }
  bool Input(const Context& C,const Keys& K){
   if(Active()){
    if(C.Blocked||C.Practice||C.Lab||Room!=C.Settings||(!Room&&C.Ready)||K.Back||K.Letter){Page=-1;return true;}
    if(K.Prev||K.Next){Page=(Page+Pages+int(K.Next)-int(K.Prev))%Pages;return true;}
    if(K.Mute&&Fresh){Muted=!Muted;Showing=Tip::None;Time=Gap=0;}
    return true;
   }
   if(C.Blocked||C.Practice||C.Lab||K.Back)return false;
   bool Title=!C.Ready&&!C.Menu&&!C.Settings;
   if(!(Title&&(K.Title||K.Letter))&&!(C.Settings&&(K.Room||K.Letter)))return false;
   Room=C.Settings;Page=0;
   return true;
  }
  void Tick(const Frame& F,float Dt){
   Showing=Tip::None;
   if(!Teaching(F.Wave)||Active())return;
   Age+=Dt;
   if(F.Moving)Seen|=Bit(Tip::Walk);
   if(F.Firing)Seen|=Bit(Tip::Aim);
   if(F.NewGun)Queue|=Bit(Tip::Find);
   // Give the player time to look around. If they already cast a spell
   // or used a follow-up, suppress that instruction immediately.
   if(F.Partner&&Age>=2.25f)Queue|=Bit(Tip::Partner);
   else Queue&=~Bit(Tip::Partner);
   if(F.Cast){Seen|=Bit(Tip::Spell);Queue|=Bit(Tip::Magic);}
   else if(F.CanCast&&Age>=4.5f)Queue|=Bit(Tip::Spell);
   else Queue&=~Bit(Tip::Spell);
   if(F.Recast)Seen|=Bit(Tip::Recast);
   else if(F.CanRecast)Queue|=Bit(Tip::Recast);
   if(F.Mark)Queue|=Bit(Tip::Mastery);
   if(!F.Point)Queue&=~Bit(Tip::Skill);
   else if(Age>12||F.Wave>1)Queue|=Bit(Tip::Skill);
   if(Age>4&&F.Wave==1&&F.Cache)Queue|=Bit(Tip::Cache);
   else Queue&=~Bit(Tip::Cache);
   if(F.Wave==1)Queue|=Bit(Tip::Walk)|Bit(Tip::Aim);
   Queue&=~Seen;
   if(F.Danger){Quiet=.4f;return;}
   if(Quiet>0){Quiet-=Dt;return;}
   if(Gap>0){Gap-=Dt;return;}
   if(Current!=Tip::None&&(!(Queue&Bit(Current))||Time<=0)){
    Seen|=Bit(Current);Current=Tip::None;Gap=1.75f;return;
   }
   if(Current==Tip::None){
    for(int I=1;I<=int(Tip::Cache);++I)if(Queue&Bit(Tip(I))){
     Current=Tip(I);Time=4.75f;break;
    }
   }
   Showing=Current;Time-=Dt;
  }
  Tip Current=Tip::None;
 };

 // One pawn can visit several profiles. Keep each profile's progress in
 // memory. Pages and clocks reset at sector entry. Mute lasts all session.
 struct Journal {
  struct Entry {
   bool Started=false,Fresh=false;
   unsigned Seen=0,Queue=0;
   int Guns=0,Seed=0;
  };
  static constexpr int Entries=FluxJourney::Count*FluxJourney::ProfilesPerMode;
  Entry Notes[Entries];
  int Active=-1;
  bool ValidEntry()const{return Active>=0&&Active<Entries;}
  bool NewGun(int Guns)const{return ValidEntry()&&Guns>Notes[Active].Guns;}
  void Enter(Guide& Book,int Id,bool Playing,int Wave,int Kills,int Level,int Guns,int Slot=0,int Seed=0){
   if(!Playing||!FluxJourney::Valid(Id)||!FluxJourney::ValidProfile(Slot)){
    Book.Sector(false,Wave,Kills,Level);
    return;
   }
   // A returning operator and a fresh character in the same mode have
   // independent lessons. A new seed replaces a deleted character's notes.
   const int Key=Slot*FluxJourney::Count+Id;
   if(Active!=Key||Notes[Key].Seed!=Seed){
    if(ValidEntry())
     Notes[Active]={Book.Started,Book.Fresh,Book.Seen,Book.Queue,Notes[Active].Guns,Notes[Active].Seed};
    Active=Key;
    if(Notes[Key].Seed!=Seed){Notes[Key]={};Notes[Key].Seed=Seed;}
    const auto& Page=Notes[Key];
    Book.Started=Page.Started;Book.Fresh=Page.Fresh;
    Book.Seen=Page.Seen;Book.Queue=Page.Queue;
   }
   Book.Sector(true,Wave,Kills,Level,Book.Started&&NewGun(Guns));
   Notes[Key].Guns=Guns;
  }
 };
}
