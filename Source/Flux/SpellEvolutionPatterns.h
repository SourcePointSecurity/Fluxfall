#pragma once
#include "SpellEvolutionRules.h"
#include <cmath>
#include <initializer_list>

// The runtime and the animated spellbook diagram both ask this solver for
// the next strike. Coordinates are in centimetres. +X is the firing lane
// and +Y is the operator's right. A capsule with no length is a disc.
namespace SpellEvo
{
 inline constexpr double Circle=6.283185307179586;
 struct FPoint
 {
  double X=0,Y=0;
  constexpr FPoint operator+(FPoint B)const{return {X+B.X,Y+B.Y};}
  constexpr FPoint operator-(FPoint B)const{return {X-B.X,Y-B.Y};}
  constexpr FPoint operator*(double V)const{return {X*V,Y*V};}
  constexpr double Dot(FPoint B)const{return X*B.X+Y*B.Y;}
  constexpr double Length2()const{return X*X+Y*Y;}
  FPoint Turn(double Angle)const{
   const double C=std::cos(Angle),S=std::sin(Angle);
   return {X*C-Y*S,X*S+Y*C};
  }
 };
 constexpr double Clip(double A,double Lo=0,double Hi=1){return A<Lo?Lo:A>Hi?Hi:A;}
 inline FPoint Radial(double T,double R){return {R*std::cos(T),R*std::sin(T)};}
 constexpr FPoint Mix(FPoint A,FPoint B,double T){return A+(B-A)*T;}
 struct FBand
 {
  FPoint A,B;
  double Width=0,Hole=0;
  constexpr bool Ring()const{return Hole>0;}
  constexpr bool Contains(FPoint Here)const{
   const auto Delta=B-A,Span=Here-A;
   const double Reach=Delta.Length2();
   const auto T=Reach>0?Clip(Span.Dot(Delta)/Reach):0.;
   const double D=(Span-Delta*T).Length2();
   return Width>0&&D<=Width*Width&&D>=Hole*Hole;
  }
 };
 inline constexpr int MaxBands=4;
 struct FPattern
 {
  FBand Areas[MaxBands]{};
  int Count=0;
  constexpr void Add(FPoint A,FPoint B,double Width,double Hole=0){
   if(Count<MaxBands&&Width>Hole&&Hole>=0)Areas[Count++]={A,B,Width,Hole};
  }
  constexpr bool Contains(FPoint Here,double Height)const{
   if(!(Height>=-212.&&Height<=212.))return false;
   for(int I=0;I<Count;++I)if(Areas[I].Contains(Here))return true;
   return false;
  }
 };
 struct FScore
 {
  double Wind,Pace;
  int Steps;
 };
 inline constexpr FScore Scores[]={
  {.18,.18,2},{.16,.15,3},{.22,.16,3},{.20,.13,3},
  {.16,.15,3},{.22,.17,3},{.14,.12,4},{.19,.13,4},
  {.13,.095,6},{.16,.11,4},{.16,.20,2},{.12,.10,6},
  {.17,.15,3},{.13,.11,5},{.12,.085,7},{.23,.17,3},
  {.16,.12,1},{.22,.14,1},{.24,.12,1},{.16,.14,2},
  {.15,.15,3},{.12,.15,2},{.29,.12,1},{.21,.12,1}
 };
 static_assert(sizeof(Scores)/sizeof(*Scores)==Schools*3);
 struct FBeat
 {
  FPlan Plan;
  bool Reply=false;
  double Span=320.;
  constexpr int Form()const{return Plan.Shape(Reply);}
  constexpr bool Active()const{return Form()>=0&&Form()<Schools*3;}
  constexpr int Steps()const{return Active()?Scores[Form()].Steps:0;}
  constexpr double At(int I)const{
   if(I<0||I>=Steps())return 0;
   const auto S=Scores[Form()];
   return (S.Wind+I*S.Pace)*(Reply?1.:Plan.Speed());
  }
  constexpr double Life()const{return Steps()?At(Steps()-1)+.32:0.;}
  FPattern Trace(int Step)const{
   FPattern Draw;
   const int N=Steps();
   if(Step<0||Step>=N)return Draw;
   const int I=!Reply&&Plan.Reverse()?N-1-Step:Step;
   const auto U=N>1?double(I)/(N-1):0.;
   const auto Angle=Reply?0.:Plan.Turn();
   const auto Scale=Reply?1.:Plan.Gain();
   const auto T=Reply?-1:Plan.Trick(),Ranked=Plan.Level();
   const auto X=T==4?50.*Step*Ranked:T==6?-65.*Ranked:T==13?75.*Ranked:0.;
   const auto Extra=T==5?26.*Ranked:T==7?12.*Ranked:0.;
   auto Map=[&](FPoint P){return (P*Scale).Turn(Angle)+FPoint{X,0};};
   auto Bar=[&](FPoint A,FPoint B,double W){
    Draw.Add(Map(A),Map(B),W*Scale+Extra);
   };
   auto Ball=[&](FPoint AtPt,double R){Bar(AtPt,AtPt,R);};
   auto Rim=[&](double Inner,double Outer){
    const auto Center=Map({});
    Draw.Add(Center,Center,Outer*Scale+Extra,Clip(Inner*Scale-Extra,0.,9999.));
   };
   switch(Form()){
    case 0:{ // Switchyard
     const FPoint H=I?FPoint{0,468}:FPoint{468,0};
     Bar(H*(-1.),H,97);break;
    }
    case 1:{ // Delta relay. A short lead from the center touches the first foe.
     const auto A=Radial(I*Circle/3.,373.),B=Radial((I+1)*Circle/3.,373.);
     Bar(A,B,114);if(!I)Bar({},A,76);break;
    }
    case 2: // Kiln wheel
     Rim(142.*I,164.+142.*I);break;
    case 3: // Split flue
     for(double D:{-1.,1.})Bar({I*137.,D*I*105.},{(I+1)*137.,D*(I+1)*105.},121);
     break;
    case 4: // Glacier run
     Bar({-I*184.,-195.},{-I*184.,195.},137);break;
    case 5: // Hail cups
     Ball({I==1?95.:-55.,(I-1)*288.},186);break;
    case 6: // Pincer hunt
     for(double D:{-1.,1.}){
      const auto A=Radial(.5*Circle-.24*Circle*I/4.,410.);
      const auto B=FPoint{88.-(3-I)*115.,(3-I)*94.};
      Bar({A.X,D*A.Y},{B.X,D*B.Y},99);
     }
     break;
    case 7:{ // Den watch
     const double Dir=Circle*(.31+I*.13);
     Bar({0,0},Radial(Dir,465.),127);break;
    }
    case 8:{ // Sinkhole
     const double Dir=I*Circle/6.;
     Bar(Radial(Dir,414.-U*310.),Radial(Dir+1.18,247.-U*225.),132);break;
    }
    case 9: // Twin wakes
     for(double D:{-1.,1.})Bar({D*I*126.,-111.},{D*I*126.,111.},105);
     break;
    case 10:{ // Phase cut
     const auto A=Radial(I?.785:-.785,443.);
     Bar(A,A*(-1.),105);break;
    }
    case 11: // Twin orbit
     for(double D:{0.,.5*Circle}){
      const double Dir=I*Circle/12.+D;
      Bar(Radial(Dir,242.),Radial(Dir+Circle/12.,245.),132);
      if(!I)Bar({},Radial(Dir,242.),71);
     }
     break;
    case 12: // Rose trellis
     Ball({0,I==0?0.:I==1?-312.:312.},181);break;
    case 13: // Heartvine
     for(double D:{-1.,1.}){
      const double A=I*.25*Circle;
      Bar({-I*95.,D*163.*std::sin(A)},{-(I+1)*95.,D*163.*std::sin(A+.25*Circle)},108);
     }
     break;
    case 14: // Noon sweep
     Bar({},Radial((U-.5)*.5*Circle,466.),99);break;
    case 15: // Pin focus
     Rim(144.*(2-I),188.+144.*(2-I));break;
    case 16: // Spark gap
     Bar({-Clip(Span,0.,ReplyRadius),0},{},137);break;
    case 17: // Kiln seam
     Bar({0,-425},{0,425},171);break;
    case 18: // Cold snap
     Rim(158.,384.);break;
    case 19: // Full chase
     for(double D:{-1.,1.})Bar({-307.,D*(347.-170.*I)},{134.,D*150.*(1-I)},104.);
     break;
    case 20: // Water lock
     for(double D:{-1.,1.})Bar({-156.,D*(340.-I*170.)},{156.,D*(340.-I*170.)},103.);
     break;
    case 21: // Dark side
     for(double D:{-1.,1.}){
      const double T0=.5*I;
      Bar({16.+284.*T0,D*274.*(1.-T0)},{146.+269.*T0,D*(161.-322.*T0)},119.);
     }
     break;
    case 22: // Thorn cage
     for(int J=0;J<3;++J)Bar(Radial((J+.5)*Circle/3.,347.),Radial((J+1.5)*Circle/3.,347.),112.);
     break;
    case 23: // Prism cross
     for(int J=0;J<3;++J){
      const auto A=Radial(J*Circle/6.,438.);
      Bar(A,A*(-1.),86.);
     }
     break;
    default:break;
   }
   return Draw;
  }
 };
 struct FTimer
 {
  FBeat Move;
  double Age=0;
  int NextStep=0;
  constexpr void Step(double Dt){if(Dt>0&&Dt<1.e9&&Move.Active())Age+=Dt;}
  constexpr int Take(){
   return NextStep<Move.Steps()&&Age+1.e-6>=Move.At(NextStep)?NextStep++:-1;
  }
  constexpr bool Done()const{return Age+1.e-6>=Move.Life();}
 };
}
