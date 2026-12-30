#pragma once
#include "GunLegacyRules.h"

namespace GunLegacy
{
 struct FBox2 {
  float X,Y,W,H;
  constexpr bool Contains(float A,float B)const{return A>=X&&B>=Y&&A<X+W&&B<Y+H;}
  template<class P>bool Hot(const P& Pointer)const{return Pointer.Over(X,Y,W,H);}
  template<class P>bool Click(const P& Pointer)const{return Pointer.Hit(X,Y,W,H);}
 };
 inline constexpr FBox2 Badge{613,580,300,42};
 inline constexpr FBox2 Select{55,626,280,48},Blank{346,626,232,48},Apply{589,626,342,48},Exit{942,626,281,48};
 inline constexpr FBox2 Lose{330,378,300,55},Keep{650,378,300,55};
 constexpr FBox2 PathCard(int I){return {55+393.f*I,175,382,106};}
 constexpr FBox2 ChoiceCard(int I,int J){return {55+319.f*J,321+136.f*I,306,104};}
 struct FStick {
  bool Armed=false;
  constexpr int Flick(double X,double Y,bool Suppressed){
   if(Suppressed){Armed=false;return 0;}
   const double AX=X<0?-X:X,AY=Y<0?-Y:Y;
   if(AX<.24&&AY<.24)Armed=true;
   if(!Armed||(AX<.74&&AY<.74))return 0;
   Armed=false;
   if(AX>AY)return X<0?-1:1;
   if(AY>AX)return Y<0?-2:2;
   return 0;
  }
 };
 struct FBoard {
  int Id=-1,MK=0,RowIndex=0,Shown=0,Base=0,Draft=0;
  int Options[Paths]={1,2,3};
  bool Locked=false,Ask=false,Neutral=false,ReadyPad=false;
  FStick Move;
  constexpr bool Open()const{return Id>=0;}
  constexpr int Preview()const{return Open()&&Shown>=0&&Shown<Paths?Options[Shown]:0;}
  constexpr int Side(int R)const{return R==1?!!(Preview()&Alternate):R==2?!!(Preview()&Signature):Shown;}
  constexpr bool Dirty()const{return Open()&&Draft!=Base;}
  constexpr bool Editable()const{return Open()&&!Locked&&!Ask;}
  constexpr bool Stageable()const{return Editable()&&Allowed(Preview(),MK)&&Preview()!=Draft;}
  constexpr bool Applicable()const{return Editable()&&Dirty()&&Allowed(Draft,MK);}
  constexpr void Show(int Gun,int Level,int Active,bool Protected){
   *this=FBoard{};
   if(Gun<0||Level<1||!Allowed(Active,Level))return;
   Id=Gun;MK=Level;Base=Draft=Active;Locked=Protected;
   if(Active){Shown=Row(Active);Options[Shown]=Active;}
  }
  constexpr void Look(int R,int I){
   if(!Open()||Ask||R<0||R>2||I<0||I>=(R==0?Paths:2))return;
   RowIndex=R;
   if(!R)Shown=I;
   else{
    const int Flag=R==1?Alternate:Signature;
    Options[Shown]=(Options[Shown]&~Flag)|(I?Flag:0);
   }
  }
  constexpr void Step(int X,int Y){
   if(!Open()||Ask)return;
   if(Y)RowIndex=(RowIndex+3+Y%3)%3;
   else if(X){
    const int Width=RowIndex?2:Paths;
    Look(RowIndex,(Side(RowIndex)+Width+X%Width)%Width);
   }
  }
  constexpr bool Stage(){
   if(!Stageable())return false;
   Draft=Preview();return true;
  }
  constexpr bool Clear(){
   if(!Editable()||!Draft)return false;
   Draft=0;return true;
  }
  constexpr bool Leave(){
   if(!Open()||Ask)return false;
   if(!Dirty())return true;
   Ask=true;Neutral=false;Move={};return false;
  }
  constexpr void Stay(){Ask=false;Neutral=false;Move={};}
 };
}
