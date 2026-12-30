#pragma once
#include "GunLegacyRules.h"
#include <cmath>
#include <initializer_list>

// The same animated strokes identify the three rhythms on the board
// and on their marked target in the game. No textures or movies required.
namespace GunLegacy::Glyph
{
 inline constexpr int Limit=112,DeskLimit=360;
 inline constexpr double Turn=6.283185307179586;
 enum class EInk:unsigned char { Bright,Hot,White,Faint,Metal,Black,Element };
 struct FPoint {
  double X=0,Y=0;
  constexpr FPoint operator+(FPoint V)const{return {X+V.X,Y+V.Y};}
  constexpr FPoint operator-(FPoint V)const{return {X-V.X,Y-V.Y};}
  constexpr FPoint operator*(double U)const{return {X*U,Y*U};}
  constexpr double Length2()const{return X*X+Y*Y;}
 };
 constexpr double Clamp(double U){return U>0.?(U<1.?U:1.):0.;}
 constexpr double Ease(double U){const auto T=Clamp(U);return T*T*(3.-2.*T);}
 constexpr FPoint Mix(FPoint A,FPoint B,double U){return A+(B-A)*U;}
 inline FPoint Polar(double Phase,double Radius){return {Radius*std::cos(Phase*Turn),Radius*std::sin(Phase*Turn)};}
 struct FStroke {FPoint A,B;double Size,Alpha;EInk Shade;};
 struct FFrame {
  int Code=0,School=-1,MK=8;
  double U=0;
  bool Burst=false,Ready=false,Still=false;
 };
 template<class T>inline int Draw(FFrame V,T&& Emit)
 {
  if(!Valid(V.Code)||!V.Code)return 0;
  const auto Kind=Route(V.Code);
  const bool Alt=V.Code&Alternate,Wide=V.Code&Signature;
  const auto U=V.Still?.57:Clamp(V.U),EaseOut=1.-(1.-U)*(1.-U);
  const double Fade=V.Burst?(V.Still?.77:1.-Ease((U-.57)/.43)):1.;
  int Count=0;
  auto Pen=[&](FPoint A,FPoint B,EInk Shade,double Size=2.4,double Light=1.){
   if(Light*Fade<=.005||(A-B).Length2()<.0001)return;
   Emit(FStroke{A,B,Size,Light*Fade,Shade});++Count;
  };
  auto Arc=[&](FPoint A,double Start,double Span,double Radius,int Pieces,EInk Shade,double Size,double Light){
   for(int J=0;J<Pieces;++J)
    Pen(A+Polar(Start+J*Span/Pieces,Radius),A+Polar(Start+(J+1)*Span/Pieces,Radius),Shade,Size,Light);
  };
  const auto Accent=V.Ready||V.Burst?EInk::Hot:EInk::Bright;
  // The prestige tier adds a second fine set of timing gates. It does
  // not increase the brightness or number of flashes.
  if(V.MK>=TopMK)for(int I=0;I<4;++I){
   const double Angle=.25*I+.125;
   Pen(Polar(Angle-.025,24.),Polar(Angle,26.),Accent,1.45,.72);
   Pen(Polar(Angle,26.),Polar(Angle+.025,24.),Accent,1.45,.72);
  }
  if(Kind==EPath::Switchback){
   const double D=V.Burst?7.+15.*EaseOut:11.+3.*std::sin(U*Turn);
   for(int I:{-1,1}){
    const double S=I;
    const FPoint X{S*D,0};
    Pen(X+FPoint{-7.*S,-11},X,Accent,2.8);
    Pen(X+FPoint{-7.*S,11},X,Accent,2.8);
    Pen(X+FPoint{S*4.,-6.},X+FPoint{S*8.,0},EInk::Bright,2.,.72);
    Pen(X+FPoint{S*8.,0},X+FPoint{S*4.,6.},EInk::Bright,2.,.72);
    if(Alt){
     const FPoint Foot{S*6.,S*(16.-3.*U)};
     Pen(Foot,Foot+FPoint{8.*S,0},EInk::White,2.2);
    }else Arc({},I<0?.645:.145,.21,17.,6,EInk::White,1.75,.85);
   }
   if(Wide){
    for(int I=-1;I<=1;++I)Pen({-3.,I*5.},{3.,I*5.},EInk::Hot,2.7);
   }else{
    Pen({-4.,0},{4.,0},EInk::White);Pen({0,-5.},{0,5.},EInk::White);
   }
  }
  if(Kind==EPath::Faultline){
   const double R=V.Burst?10.+22.*EaseOut:V.Ready?12.:26.-14.*EaseOut;
   for(int I=0;I<4;++I){
    const double Angle=.25*I+(Alt?.125:0.);
    const auto A=Polar(Angle,R),B=Polar(Angle+.25,R);
    Pen(A,Mix(A,B,.38),Accent,2.4);
    Pen(Mix(A,B,.62),B,Accent,2.4);
    if(Wide)Pen(Mix(A,B,.43),Mix(A,B,.57),EInk::White,2.);
    Pen(Polar(Angle,R+1.5),Polar(Angle,R+5.),EInk::Bright,1.9);
   }
   Pen({2.,-8.},{-3.,.7},EInk::White,2.6);
   Pen({-3.,.7},{3.,-.7},EInk::White,2.6);
   Pen({3.,-.7},{-2.,8.},EInk::White,2.6);
   if(V.Burst)for(int I=0;I<(Wide?14:8);++I){
    const double A=I*.61803398875;
    Pen(Polar(A,7.+EaseOut*(14.+I%4)),Polar(A,10.+EaseOut*(17.+I%5)),EInk::Hot,2.,.9);
   }
  }
  if(Kind==EPath::Rainmaker){
   const double Phase=(Alt?-1.:1.)*(V.Burst?.36*EaseOut:.19*U);
   const int Rays=School(V.School)?5+V.School%4:5;
   const auto Dye=School(V.School)?EInk::Element:EInk::Bright;
   for(int I=0;I<Rays;++I){
    const double A=Phase+double(I)/Rays;
    const auto Stem=Polar(A,7.),Mid=Polar(A+.064,13.);
    const auto Tip=Polar(A,18.+(V.Burst?14.*EaseOut:0.));
    Pen(Stem,Mid,Dye,2.1,.93);Pen(Mid,Tip,Dye,2.2,.95);
    if(Wide)Pen(Tip,Polar(A-.055,13.),Accent,1.7);
   }
   Arc({},Phase,.78,6.,12,EInk::White,2.0,.97);
   Pen({-1.,0},{1.,0},EInk::White,2.4);
   if(V.Burst){
    const double R=11.+16.*EaseOut;
    for(int J=0;J<4;++J)Arc({},Phase+J*.25,.18,R,6,Accent,1.8,.85);
   }
  }
  return Count;
 }
 // Four open arcs gather around the current task. They become a fitted
 // gold dial on the firing beat. A scored hit breaks the dial into rays.
 // The static variant changes shape and hue without animating its radius.
 template<class T>inline int DrawBeat(FFrame V,T&& Emit)
 {
  if(!Valid(V.Code)||!V.Code||V.MK<TopMK)return 0;
  const auto Kind=Route(V.Code);
  const double U=V.Still?.50:Ease(V.U);
  const bool Gold=V.Burst||V.Ready;
  const auto Tip=Gold?EInk::Hot:EInk::Bright;
  const double Radius=V.Burst?21.+8.*U:Gold?21.:31.-10.*U;
  int Count=0;
  auto Stroke=[&](FPoint A,FPoint B,EInk Ink,double Width=2.,double Glow=1.){
   if((A-B).Length2()<.0001)return;
   Emit(FStroke{A,B,Width,Glow,Ink});++Count;
  };
  for(int I=0;I<4;++I){
   const double Center=.25*I;
   const double Span=V.Burst?.035:Gold?.109-.055*U:.058+.051*U;
   for(int J=0;J<8;++J){
    const double A=Center-Span+J*.25*Span;
    Stroke(Polar(A,Radius),Polar(A+.25*Span,Radius),Tip,Gold?2.55:1.65,.93);
   }
   if(V.Burst){
    for(int J:{-1,1}){
     const double A=Center+.0625*J;
     Stroke(Polar(A,16.+10.*U),Polar(A,23.+13.*U),EInk::Hot,2.35,1.-.53*U);
    }
   }else Stroke(Polar(Center,Radius-3.),Polar(Center,Radius+3.),EInk::White,1.9);
  }
  if(V.Burst){
   Stroke({-11.,0.},{-3.,8.},EInk::White,3.4);
   Stroke({-3.,8.},{12.,-9.},EInk::White,3.4);
  }else if(Kind==EPath::Switchback){
   // Two chevrons pointing along the same line signal another step.
   const double Offset=Gold?0.:3.*U-3.;
   for(double X:{-4.,6.}){
    Stroke({X-5.+Offset,-9.},{X+2.+Offset,0.},Tip,2.9);
    Stroke({X+2.+Offset,0.},{X-5.+Offset,9.},Tip,2.9);
   }
  }else if(Kind==EPath::Faultline){
   for(int I=0;I<4;++I){
    const double A=.25*I;
    Stroke(Polar(A,11.),Polar(A+.25,11.),Tip,1.8);
    Stroke(Polar(A,4.),Polar(A,14.),EInk::White,1.6);
   }
   Stroke({-1.2,0.},{1.2,0.},Tip,3.);
  }else{
   // Interlocked drops distinguish the paid link from the other school.
   for(int J:{-1,1}){
    const auto Tone=J<0?EInk::Bright:EInk::Element;
    const double X=J*5.5;
    const FPoint Base{X,J*3.};
    auto At=[&](int N){return Base+Polar(.5*int(J<0)+N/12.,5.);};
    for(int I=0;I<6;++I)Stroke(At(I),At(I+1),Tone,2.35);
    const FPoint Peak{X,-J*10.};
    Stroke(At(0),Peak,Tone,2.15);Stroke(Peak,At(6),Tone,2.15);
   }
  }
  return Count;
 }
 // Profile-view silhouette. The receiver, grip, magazine, stock, guard,
 // vent pitch and barrel length differ by handling style. The procedural
 // drawing is a teaching aid, not a replacement for the 3D Gunsmith.
 template<class T>inline int Weapon(FKit Kit,FPoint Muzzle,double Kick,double Cycle,T&& Emit)
 {
  const auto StyleId=Style(Kit.Model);
  const bool Light=StyleId==EStyle::Sidearm,Scatter=StyleId==EStyle::Scatter;
  const bool Scope=StyleId==EStyle::Precision,Heavy=StyleId==EStyle::Siege,Powered=StyleId==EStyle::Channel;
  const int Barrel=Light?7:Heavy?29:Scope?49:Scatter?38:Powered?28:33;
  const double Lean=.09*Clamp(Kick),Slide=9.*Clamp(Kick);
  const double Drop=17.*Ease(Cycle);
  int Count=0;
  auto At=[&](FPoint V){
   const double X=V.X-Barrel;
   return Muzzle+FPoint{X-Slide,V.Y-(X+80.)*Lean};
  };
  auto Line=[&](FPoint A,FPoint B,double W,EInk Ink){
   if((A-B).Length2()<.0001)return;
   Emit(FStroke{At(A),At(B),W,1.,Ink});++Count;
  };
  auto Bar=[&](double X,double Y,double W,double H,EInk Ink){Line({X,Y},{X+W,Y},H,Ink);};
  if(!Light){
   Bar(-79,-1,29,7,EInk::Metal);
   Line({-81.,-3.},{-82.,10.},4.4,EInk::White);
   Line({-76.,8.},{-57.,.8},4.5,EInk::Faint);
  }
  Bar(0,0,Barrel,Heavy?13.:4.2,EInk::Metal);
  Bar(Barrel-6,-.4,7,Heavy?17.:7.,EInk::White);
  Bar(-54,1,56,Heavy?20.:16.,EInk::Metal);
  Bar(-54,-5,55,3,EInk::White);
  Bar(-47,1,13,5,EInk::Black);
  Bar(-46-Slide*.32,1,4,2,EInk::Hot);
  Line({-42.,6.},{-48.,24.},9,EInk::Metal);
  Line({-40.,7.},{-45.,21.},2,EInk::Bright);
  Line({-40.,13.},{-31.,13.},2,EInk::White);
  Line({-31.,13.},{-29.,8.},2,EInk::White);
  if(Light){
   Bar(-56.-Slide*.4,-4.,58.,8.,EInk::Metal);
   Bar(-55.-Slide*.4,-8.,4.,3.,EInk::White);
   Bar(-5.,-8.,3.,3.,EInk::Bright);
   Bar(-55.,25.+Drop*.6,13.,3.,EInk::White);
  }else if(Heavy){
   for(int J=0;J<12;++J)Line(FPoint{-20.,4.}+Polar(J/12.,9.),FPoint{-20.,4.}+Polar((J+1)/12.,9.),3.4,EInk::White);
   Bar(-25.,4.,10.,8.,EInk::Bright);
  }else if(Scatter){
   Bar(2,5,Barrel-8,4,EInk::White);
   Bar(6-Slide,7,21,7,EInk::Bright);
   for(int I=0;I<4;++I)Bar(8+5*I-Slide,7,1.4,7,EInk::Black);
  }else{
   Line({-18.,7.+Drop},{-13.,22.+Drop},11,EInk::Metal);
   Line({-17.,8.+Drop},{-13.,19.+Drop},2,EInk::Bright);
   Bar(-20.,23.+Drop,13.,2.,EInk::White);
   Bar(-7.,0,24.,12.,EInk::Metal);
   for(int J=0;J<5;++J)Bar(-6.+5.*J,0,2.,6,Powered?EInk::Element:EInk::Black);
  }
  if(Scope||Heavy){
   Bar(-38,-10,18,4,EInk::Faint);Bar(-47,-14,38,5,EInk::White);
   Bar(-52,-14,8,9,EInk::Metal);Bar(-14,-14,9,11,EInk::Bright);
  }else if(!Light){
   Bar(-35,-10,12,4,EInk::Metal);Bar(-30,-12,5,4,EInk::Bright);
  }
  if(Powered)Bar(-35,-2,24,2.5,EInk::Element);
  return Count;
 }
 // Normalized playback for easy comparison. Numerical timings and
 // distances are printed alongside the diagram at their actual scale.
 template<class T>inline int Preview(FKit Kit,double Time,int SchoolId,bool Still,T&& Emit)
 {
  if(!Kit.Ready())return 0;
  const auto U=Still?.76:Clamp(Time);
  int Count=0;
  auto Out=[&](FStroke S){Emit(S);++Count;};
  auto Line=[&](FPoint A,FPoint B,double Size,EInk Ink,double Alpha=1.){
   if(Alpha>0&&(A-B).Length2()>.0001)Out({A,B,Size,Alpha,Ink});
  };
  auto Bot=[&](FPoint A,double Lit){
   const auto Shade=Lit>.1?EInk::White:EInk::Metal;
   Line(A+FPoint{-4,-14},A+FPoint{4,-14},7,Shade);
   Line(A+FPoint{-8,-2},A+FPoint{8,-2},13,Shade);
   Line(A+FPoint{-7,-4},A+FPoint{6,-4},2,EInk::Hot);
   for(int I:{-1,1}){
    const double D=I;
    Line(A+FPoint{D*5,4},A+FPoint{D*7,15},4,Shade);
    Line(A+FPoint{D*9,-5},A+FPoint{D*13,4},3,Shade);
   }
  };
  const bool Wind=Kit.Path()==EPath::Switchback;
  const bool Rain=Kit.Path()==EPath::Rainmaker;
  const bool Two=Kit.Path()==EPath::Faultline&&Kit.Alt();
  const auto Recoil=[&](double At){return U>=At?1.-Ease((U-At)/.11):0.;};
  const auto Rise=Wind&&Kit.Alt()?Ease((U-.27)/.24):0.;
  const double Pulse=Still?0.:Recoil(.14)+Recoil(.60);
  const FPoint Muzzle{151,Wind&&Kit.Alt()?71.-Rise*29.:54.};
  const FPoint Near{Two?328.:374.,Two?36.:54.},Far=Two?FPoint{426.,72.}:Near;
  const auto Late=Clamp((U-.70)/.30);
  Weapon(Kit,Muzzle,Pulse,Wind&&!Kit.Final()?std::sin(Turn*.5*Late):0.,Out);
  Bot(Near,Still?0.:Recoil(.24));
  if(Two)Bot(Far,Still?0.:Recoil(.70));
  if(Kit.Final()&&!Wind&&!Two){
   Bot({312.,70.},0.);Bot({437.,42.},0.);
  }
  if(Two)for(int J=0;J<6;++J)
   Line(Mix(Near,Far,J/6.),Mix(Near,Far,(J+.46)/6.),1.,EInk::Faint);
  for(int J=0;J<2;++J){
   const auto To=J?Far:Near;
   const bool Cast=Rain&&(J==int(Kit.Alt()));
   const double Start=J?.60:.14;
   const double Travel=Clamp((U-Start)/.10);
   const double Tail=Clamp((U-Start-.059)/.10);
   if(U>Start||Still){
    const auto Shade=Cast?EInk::Element:J?EInk::Hot:EInk::Bright;
    if(Cast){
     for(int K=0;K<20;++K){
      auto Pt=[&](int I){
       const double A=I/20.;
       return Mix(Muzzle,To,A)+FPoint{0.,-17.*std::sin(Turn*.5*A)+6.*std::sin(Turn*3.*A)};
      };
      Line(Pt(K),Pt(K+1),2.,Shade,K/20.<Travel&&K/20.>=Tail?1.:.38);
     }
    }else{
     for(int K=0;K<12;++K)Line(Mix(Muzzle,To,K/12.),Mix(Muzzle,To,(K+.47)/12.),1.4,Shade,.38);
     Line(Mix(Muzzle,To,Tail),Mix(Muzzle,To,Travel),3.4,Shade);
    }
   }
   if(Wind&&!Kit.Alt()&&J&&U>.35){
    const auto A=Mix(Muzzle,To,.27);
    for(int I=0;I<20;++I)Line(A+Polar(I/20.,15.),A+Polar((I+1)/20.,15.),1.8,EInk::Bright);
    for(int I=0;I<4;++I)Line(A+Polar(I*.25,9.),A+Polar(I*.25,20.),1.5,EInk::White);
   }
  }
  if(U>=.18){
   const auto Point=U<.70?Near:Far;
   Draw({Kit.Code,SchoolId,Kit.MK,U<.70?Clamp((U-.18)/.32):Late,U>=.70,U>=.50,Still},
    [&](FStroke S){S.A=S.A+Point;S.B=S.B+Point;Out(S);});
  }
  return Count;
 }
}
