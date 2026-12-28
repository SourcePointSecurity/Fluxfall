#pragma once
#include <cmath>

// Optional side-grade on an earned weapon track. Only one line or recovery
// can exist on the player, including after an equipment or operator change.
namespace Crossstitch
{
 constexpr float Span=7.f,Live=3.f,Recovery=9.f,Drag=1.4f,Speed=.65f;
 constexpr int Limit=3;
 constexpr double Reach=80.,Catch=58.;
 constexpr int Tier(int Precision){return Precision>=3?2:Precision>=1?1:0;}
 constexpr bool Allowed(bool Boss,int Elite,bool Protected){return !Boss&&!Elite&&!Protected;}
 constexpr bool Width(double Distance2,double Height){
  return Distance2>=200.*200.&&Distance2<=1300.*1300.&&Height>=-165.&&Height<=165.;
 }
 constexpr double Unit(double V){return V<0?0:V>1?1:V;}
 template<class V> bool Fits(const V& A,const V& B){
  return Width((B-A).SizeSquared(),B.Z-A.Z);
 }
 // A creature must move between the marks. Exclude the two original
 // endpoints so the linked enemies do not immediately spend all charges.
 template<class V> bool Touch(const V& A,const V& B,const V& P,V& Nearest){
  const V D=B-A;
  const double Size=D.SizeSquared();
  if(!(Size>0))return false;
  const double Along=((P-A)|D)/Size;
  if(!(Along>.04&&Along<.96))return false;
  Nearest=A+D*Along;
  return (Nearest-P).SizeSquared()<=Reach*Reach;
 }
 // Closest contact of two finite segments. A bolt's segment must already
 // be clipped to the first actual wall, current, defender or body impact.
 template<class V> bool Intersects(const V& A,const V& B,const V& From,const V& To,V& Hit,V& Near){
  const V U=B-A,D=To-From,R=A-From;
  const double L=U.SizeSquared(),M=D.SizeSquared();
  if(!(L>0&&M>1.e-10))return false;
  const double K=U|D,X=U|R,Y=D|R,Div=L*M-K*K;
  double S=Div>L*M*1.e-12?Unit((K*Y-M*X)/Div):0.;
  const double T=Unit((Y+K*S)/M);
  S=Unit((K*T-X)/L);
  Hit=From+D*T;Near=A+U*S;
  return (Hit-Near).SizeSquared()<=Catch*Catch;
 }
 enum class EReply { Ignore,Prime,Refresh,Form };
 struct FClock
 {
  float Primed=0,Field=0,Lock=0,Hold[Limit]{};
  int Tagged=0;
  bool Guard=false;
  void ClearMark(){Primed=0;}
  void Trim(){Field=0;Guard=false;}
  void Step(float Dt){
   if(!(Dt>0.f)||!std::isfinite(Dt))return;
   auto Down=[Dt](float& V){V=V>Dt+.0001f?V-Dt:0;};
   Down(Primed);Down(Field);Down(Lock);
   if(!Field)Guard=false;
   for(float& V:Hold)Down(V);
   if(Field<=0&&Tagged>0&&Hold[Tagged-1]<=0)Tagged=0;
  }
  EReply Strike(int Rank,bool Same,bool Connect){
   if(Lock>0||!Tier(Rank))return EReply::Ignore;
   if(!Primed||Same||!Connect){
    const bool Fresh=!Primed;
    Primed=Span;return Fresh?EReply::Prime:EReply::Refresh;
   }
   Primed=0;Field=Live;Lock=Recovery;Guard=Tier(Rank)==2;Tagged=0;
   for(float& V:Hold)V=0;
   return EReply::Form;
  }
  int TouchSlot(){
   if(Field<=0||Tagged>=Limit)return -1;
   Hold[Tagged]=Drag;return Tagged++;
  }
  bool Cut(){
   if(Field<=0||!Guard)return false;
   Guard=false;return true;
  }
 };
}
