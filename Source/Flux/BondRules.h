#pragma once
#include <initializer_list>
// Stable IDs, packed only in a choice or preset. Earning and equipping are independent.
namespace MoonBond
{
 constexpr int Base=0,Hound=1,Hart=2,Unlock=2,Master=4,Gate=3;
 constexpr bool Legal(int I){return I>=0&&I<3;}
 constexpr bool Choice(int Code){return Code>=0&&Code<9;}
 constexpr int Source(int Enemy){
  return Enemy==7||Enemy==15?Hound:Enemy==3||Enemy==17?Hart:Base;
 }
 constexpr float Bite(int Form){return Form==Hound?.72f:Form==Hart?.88f:1.f;}
 constexpr int ClampMarks(int N){return N<0||N>Master?0:N;}
 struct Record {
  int Guard=0,Run=0,GuardAt=0,RunAt=0,BossAt=0,Track=0,Code=0;
  constexpr int Marks(int F)const{return F==Hound?Guard:F==Hart?Run:0;}
  constexpr int Claimed(int F)const{return F==Hound?GuardAt:F==Hart?RunAt:0;}
  constexpr bool Missing(int F)const{return (F==Hound||F==Hart)&&Marks(F)<Master;}
  constexpr bool Own(int F)const{return F==Base||(Legal(F)&&Marks(F)>=Unlock);}
  constexpr bool Can(int F,int G,int MK)const{
   return Own(F)&&Legal(G)&&(!G||(MK>=Gate&&(F==Base||Marks(F)>=Master)));
  }
  constexpr int ValidCode(int MK)const{
   return Choice(Code)&&Own(Code/3)?(Can(Code/3,Code%3,MK)?Code:Code/3*3):0;
  }
  constexpr void Repair(int Wave,int MK){
   Guard=ClampMarks(Guard);Run=ClampMarks(Run);
   for(int* Stamp:{&GuardAt,&RunAt,&BossAt}){
    if(*Stamp<0)*Stamp=0;
    if(*Stamp>Wave)*Stamp=Wave>0?Wave:0;
   }
   if(!Missing(Track))Track=0;
   Code=ValidCode(MK);
  }
  constexpr bool Pick(int F,int G,int MK){
   if(!Can(F,G,MK))return false;
   Code=3*F+G;return true;
  }
  constexpr bool Toggle(int F){
   if(!Missing(F))return false;
   Track=Track==F?0:F;return true;
  }
  constexpr bool Open(int F,int Wave)const{return Wave>0&&Missing(F)&&Wave>Claimed(F);}
  constexpr int Next(int Wave)const{
   if(Wave<=BossAt)return 0;
   if(Open(Track,Wave))return Track;
   if(!Open(Hound,Wave))return Open(Hart,Wave)?Hart:0;
   if(!Open(Hart,Wave))return Hound;
   // Prefer a locked form, then the less complete track.
   return Guard<=Run?Hound:Hart;
  }
  constexpr int Find(int Enemy,bool FirstBoss,int Wave,bool Eligible){
   if(!Eligible||Wave<=0)return 0;
   const int F=FirstBoss?Next(Wave):Source(Enemy);
   if(FirstBoss&&Wave>BossAt)BossAt=Wave;
   if(!Open(F,Wave))return 0;
   (F==Hound?GuardAt:RunAt)=Wave;
   ++(F==Hound?Guard:Run);
   if(Track==F&&!Missing(F))Track=0;
   return F;
  }
 };
 enum class Action {Wait,Close,Move,Pick,Track};
 struct Input{
  bool Close=false,Up=false,Down=false,Left=false,Right=false,Learn=false,Track=false;
  constexpr Action Resolve(int& Row,int& Gift)const{
   if(Close)return Action::Close;
   if(Up||Down||Left||Right){
    if(Up||Down){if(Up==Down)return Action::Wait;Row=(Row+3+int(Down)-int(Up))%3;Gift=0;}
    else{if(Left==Right)return Action::Wait;Gift=(Gift+3+int(Right)-int(Left))%3;}
    return Action::Move;
   }
   if(Learn==Track)return Action::Wait;
   return Learn?Action::Pick:Action::Track;
  }
 };
}
