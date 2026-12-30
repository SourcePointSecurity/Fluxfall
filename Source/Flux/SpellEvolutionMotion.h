#pragma once
#include "SpellEvolutionPatterns.h"

// Simple world-space strokes drive the spellbook projection and the field
// mesh. No recorded movie or screenshot stands in for an alternate form.
namespace SpellEvo::Motion
{
 enum class EInk:unsigned char {School,White,Gold,Guide};
 inline constexpr int PerMove=262,ForLink=72;
 struct FStroke
 {
  FPoint A,B;
  double Height,End,Width,Light;
  EInk Ink;
 };
 struct FFrame
 {
  FBeat Action;
  double Age=0;
  bool Still=false;
 };
 template<class T> inline int Emblem(int School,FPoint At,double Radius,double Height,double Glow,T&& Emit)
 {
  if(!Valid(School)||Radius<=0||Glow<=0)return 0;
  int Total=0;
  auto Edge=[&](FPoint A,FPoint B){
   Emit(FStroke{At+A*Radius,At+B*Radius,Height,Height,Radius*.16,Glow,EInk::White});++Total;
  };
  switch(School){
   case 0: // folded lightning fork
    Edge({1,.16},{.08,-.62});Edge({.08,-.62},{-.13,.39});Edge({-.13,.39},{-.99,-.31});
    Edge({.08,-.62},{.38,-.65});break;
   case 1: // twin tongues of flame
    for(double D:{-1.,1.}){
     Edge({-.73,0},{-.32,.68*D});Edge({-.32,.68*D},{.58,.42*D});Edge({.58,.42*D},{1,0});
     Edge({-.61,0},{-.07,.3*D});Edge({-.07,.3*D},{.33,0});
    }
    break;
   case 2: // six ice teeth
    for(int I=0;I<6;++I){
     const double A=Circle/6.*I;
     Edge({},Radial(A,1));
     Edge(Radial(A,.53),Radial(A+.38,.82));
    }
    break;
   case 3: // hare's track
    for(double D:{-1.,0.,1.}){
     Edge({-.60+.19*D,D*.46},{.18+.11*D,D*.46+.06});
     Edge({.18+.11*D,D*.46+.06},{.73-.16*D*D,D*.46-.26});
    }
    break;
   case 4: // two wave crests
    for(double D:{-.32,.32}){
     Edge({D-.14,-1},{D+.28,-.5});Edge({D+.28,-.5},{D-.25,.45});
     Edge({D-.25,.45},{D+.15,1});
    }
    break;
   case 5: // crescent
    for(int I=0;I<8;++I){
     const double T=Circle*(.14+.09*I);
     Edge(Radial(T,.88),Radial(T+.09*Circle,.88));
    }
    Edge({.56,.68},{-.22,0});Edge({-.22,0},{.56,-.68});break;
   case 6: // paired leaf
    for(double D:{-1.,1.}){
     Edge({-.91,0},{.08,D*.73});Edge({.08,D*.73},{1,0});Edge({-.32,0},{.26,D*.37});
    }
    Edge({-.91,0},{1,0});break;
   case 7: // diamond lens
    for(int I=0;I<4;++I){
     const double A=.25*Circle*I;
     Edge(Radial(A,.61),Radial(A+.25*Circle,.61));
     Edge(Radial(A,.73),Radial(A,1.13));
    }
    break;
   default:break;
  }
  return Total;
 }
 template<class T> inline int Draw(const FFrame& Frame,T&& Emit)
 {
  const auto& Action=Frame.Action;
  if(!Action.Active()||Frame.Age<0||(!Frame.Still&&Frame.Age>=Action.Life()))return 0;
  const int School=Action.Plan.School;
  const EInk Color=Action.Reply?EInk::Gold:EInk::School;
  int Count=0;
  auto Line=[&](FPoint A,FPoint B,double Z,double Z2,double W,double Light,EInk Ink){
   if(Light<.022||W<=0||(B-A).Length2()+(Z-Z2)*(Z-Z2)<.04)return;
   Emit(FStroke{A,B,Z,Z2,W,Clip(Light),Ink});++Count;
  };
  const auto N=Action.Steps();
  for(int Step=0;Step<N;++Step){
   const double Time=Frame.Age-Action.At(Step);
   if(!Frame.Still&&(Time<-.178||Time>.266))continue;
   const auto Area=Action.Trace(Step);
   const bool Before=Frame.Still||Time<0;
   const double U=Frame.Still?.55:Clip(Time/.266);
   const double Spark=std::sin(Circle*.5*U);
   const double Glow=Frame.Still?.86:Time<0?.22+.18*Clip((Time+.18)/.18):.99*(1.-U*U);
   const double Z=8.+(Before?0.:22.+Spark*39.);
   const double Width=Before?4.2:6.8+3.*Spark;
   for(int J=0;J<Area.Count;++J){
    const auto& Band=Area.Areas[J];
    const auto Delta=Band.B-Band.A;
    const auto Distance=std::sqrt(Delta.Length2());
    const auto R=Band.Width;
    if(Distance<1.){
     // A radial wave expands from the true inner edge, including hollow
     // rings where standing in the middle avoids every point of damage.
     const int Loops=Band.Hole>0?2:1;
     for(int K=0;K<Loops;++K){
      const int S=20;
      const double Radius=K==0?R:Band.Hole;
      for(int I=0;I<S;++I){
       const double A=Circle*I/S,B=Circle*(I+1)/S;
       const auto Pt=Band.A+Radial(A,Radius);
       const auto Next=Band.A+Radial(B,Radius);
       Line(Pt,Next,Z,Z,Width,Glow,K?EInk::White:Color);
       if(!Before&&K==0&&I%4==0){
        const double Size=(I%8==0?108.:71.)*Spark;
        const auto Tip=Band.A+Radial(A+.16*U,Radius*(1.-.20*U));
        Line(Pt,Tip,Z,Z+Size,6.,Glow,EInk::White);
       }
      }
     }
     if(!Before&&!Band.Hole){
      for(int I=0;I<6;++I){
       const auto V=Radial(Circle*I/6.+.32*U,R);
       Line(Band.A+V*(.17+.48*U),Band.A+V*(.58+.32*U),16.,Z,7.,Glow,Color);
      }
     }
     continue;
    }
    // Two colored rails show the capsule. White carries the moving crest.
    const auto Dir=Delta*(1./Distance);
    const auto Edge=FPoint{-Dir.Y,Dir.X}*R;
    for(double D:{-1.,1.}){
     const auto Offset=Edge*D;
     Line(Band.A+Offset,Band.B+Offset,Z,Z,Width,Glow,Color);
     const auto End=D<0?Band.A:Band.B;
     auto Prior=End+Edge;
     for(int I=1;I<=4;++I){
      const auto Next=End+Edge.Turn(-D*I*.125*Circle);
      Line(Prior,Next,Z,Z,Width,Glow,Color);
      Prior=Next;
     }
    }
    if(!Before){
     const auto Head=Band.A+Delta*Clip(.12+1.31*U);
     const auto Trail=Band.A+Delta*Clip(U-.31);
     Line(Trail,Head,Z+13.,Z+19.,9.7,Glow,EInk::White);
     Line(Head-Edge*.72,Head+Edge*.72,Z+11.,Z+11.,6.,Glow,Color);
     for(double D:{-1.,1.}){
      const auto At=Head+Edge*(D*.72);
      Line(At,At-Dir*31.,Z,Z+Spark*93.,6.,Glow,Color);
     }
    }else if(Frame.Still)Line(Band.A,Band.B,Z,Z,3.,Glow*.42,EInk::Guide);
   }
  }
  if(!Frame.Still){
   const double T=Clip(Frame.Age/Action.Life());
   const auto Gain=Clip(T*10.)*Clip((1.-T)*5.);
   Count+=Emblem(School,{},56.+23.*T,14.+T*144.,Gain*.74,Emit);
  }
  return Count;
 }
 template<class T> inline int Mark(const FLink& Link,bool Still,T&& Emit)
 {
  if(!Link.Live())return 0;
  const double Fill=Clip(Link.Left/ReplyTime);
  const int Teeth=36;
  int Count=0;
  for(int I=0;I<Teeth;++I){
   const auto A=Circle*I/Teeth;
   const auto Start=Radial(A,ReplyRadius);
   const auto End=Radial(A+.11,ReplyRadius);
   Emit(FStroke{Start,End,8.,8.,5.4,I+1<=Fill*Teeth?.66:.22,I+1<=Fill*Teeth?EInk::Gold:EInk::Guide});
   ++Count;
   if(I%6==0){
    Emit(FStroke{Start,Start*.93,8.,34.,4.,.57,EInk::School});++Count;
   }
  }
  const double Z=Still?37.:37.+7.*std::sin(2.*Circle*Fill);
  return Count+Emblem(Link.Plan.School,{},84.,Z,.91,Emit);
 }
}
