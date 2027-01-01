#include "PathTree.h"
#include "Field.h"
#include "Hero.h"

// A compact motion study for the action under the cursor. Drawn entirely in
// menu space. No world actors, profile state, hidden timers or media loads.
namespace PathDisplay
{
namespace Chart
{
enum class EPattern
{
 Fan,Heal,Burst,Cone,Step,Pair,Stop,Focus,Slice,Lob,Line,Needle,Plant,
 Pin,Burn,Decoy,Cross,Return,Pull,Glide,Wire,Links,Guard,Gate,Disc,Notes,Push
};
using P=EPattern;
constexpr P First[]={P::Fan,P::Heal,P::Burst,P::Cone,P::Step,P::Pair,P::Stop,P::Burst,P::Burst,P::Burst,P::Focus,
 P::Burst,P::Burst,P::Stop,P::Slice,P::Gate,P::Slice,P::Lob,P::Line,P::Cone,P::Pair,P::Burst,
 P::Cross,P::Burst,P::Burst,P::Links,P::Pull,P::Push,P::Fan,P::Needle,P::Burst,P::Push,P::Links,P::Cross,P::Fan,P::Links,P::Needle,P::Burst,P::Push,P::Fan,P::Burst,P::Line,P::Cross,P::Line,P::Pull,P::Fan,P::Needle,P::Burst,
 P::Fan,P::Push,P::Links,P::Cross,P::Pull,P::Burst,P::Burst,P::Push,P::Links,P::Pull,P::Burst,P::Cross};
constexpr P Second[]={P::Needle,P::Plant,P::Pin,P::Burn,P::Decoy,P::Cross,P::Return,P::Pull,P::Glide,P::Wire,P::Links,
 P::Needle,P::Guard,P::Pull,P::Stop,P::Gate,P::Disc,P::Burst,P::Decoy,P::Notes,P::Links,P::Push,
 P::Fan,P::Line,P::Fan,P::Needle,P::Line,P::Cross,P::Burst,P::Cross,P::Pull,P::Line,P::Needle,P::Burst,P::Burst,P::Needle,P::Line,P::Cross,P::Pull,P::Links,P::Line,P::Pull,P::Push,P::Needle,P::Push,P::Cross,P::Links,P::Burst,
 P::Line,P::Burst,P::Burst,P::Needle,P::Push,P::Links,P::Fan,P::Burst,P::Needle,P::Line,P::Pull,P::Pull};
static_assert(UE_ARRAY_COUNT(First)==SlipPaths::Heroes&&UE_ARRAY_COUNT(Second)==SlipPaths::Heroes);

struct FStrokes
{
 AFluxHUD& HUD;
 float X,Y,U,T;
 FLinearColor Accent;
 const FLinearColor Foe{1.f,.47f,.21f},Light{.93f,.98f,1.f},Quiet{.088f,.186f,.248f},Grid{.021f,.058f,.092f},Guard{.23f,.91f,.69f};
 void L(float A,float B,float C,float D,FLinearColor Color,float Width=2.f)const{
  HUD.DrawLine(X+A*U,Y+B*U,X+C*U,Y+D*U,Color,FMath::Max(1.f,U*Width));
 }
 void Rect(float A,float B,float W,float H,FLinearColor Color)const{
  HUD.DrawRect(Color,X+A*U,Y+B*U,W*U,H*U);
 }
 void Loop(float A,float B,float R,FLinearColor Color,int N=18,float Rotation=0.f,float Width=2.f)const{
  float C=A+FMath::Cos(Rotation)*R,D=B+FMath::Sin(Rotation)*R;
  for(int J=1;J<=N;++J){
   const float Angle=Rotation+2.f*UE_PI*J/N;
   const float E=A+FMath::Cos(Angle)*R,H=B+FMath::Sin(Angle)*R;
   L(C,D,E,H,Color,Width);C=E;D=H;
  }
 }
 void Enemy(float A,float B,bool Tagged=false)const{
  Loop(A,B,8,Foe,4);
  Rect(A-1.5f,B-1.5f,3,3,Foe);
  if(Tagged){
   L(A-13,B-9,A-13,B-15,Accent);
   L(A-13,B-15,A-7,B-15,Accent);
   L(A+7,B-15,A+13,B-15,Accent);
   L(A+13,B-15,A+13,B-9,Accent);
  }
 }
 void Pawn(float A,float B,bool Ghost=false)const{
  const auto C=Ghost?Accent:Light;
  L(A-8,B-10,A+10,B,C,2.4f);
  L(A+10,B,A-8,B+10,C,2.4f);
  L(A-8,B+10,A-4,B,C,2.4f);
  L(A-4,B,A-8,B-10,C,2.4f);
  L(A-19,B,A-12,B,C);
 }
 void Plus(float A,float B,float S=7.f)const{
  L(A-S,B,A+S,B,Guard,3.f);L(A,B-S,A,B+S,Guard,3.f);
 }
 void Beam(float A,float B,float C,float D,float U0,FLinearColor Ink,float Width=2.f)const{
  L(A,B,C,D,Quiet,1.f);
  const float E=FMath::Clamp(U0,0.f,1.f);
  const float H=FMath::Max(0.f,E-.28f);
  L(FMath::Lerp(A,C,H),FMath::Lerp(B,D,H),FMath::Lerp(A,C,E),FMath::Lerp(B,D,E),Ink,Width);
  if(E>0)Loop(FMath::Lerp(A,C,E),FMath::Lerp(B,D,E),3.f,Light,6,0,1.8f);
 }
 void Area(float A,float B,float Radius,FLinearColor Ink)const{
  Loop(A,B,Radius,Quiet,22,0,1.f);
  Loop(A,B,Radius*(.16f+.84f*T),Ink,22,0,2.2f);
 }
 void Plate(float A,float B)const{
  L(A-10,B-38,A,B-27,Guard,3.f);
  L(A,B-27,A,B+27,Guard,3.f);
  L(A,B+27,A-10,B+38,Guard,3.f);
 }
 void Show(int Hero,bool Alt)const{
  // The background grid keeps trajectories and rebound paths distinct
  // at low resolution. White chevrons are the operator, diamonds are foes.
  Rect(-204,-54,408,108,FLinearColor(.004f,.013f,.03f));
  for(int J=-8;J<=8;++J)L(22.f*J,-52,22.f*J,52,Grid,1);
  for(int J=-2;J<=2;++J)L(-201,22.f*J,201,22.f*J,Grid,1);
  for(int S:{-1,1})for(int W:{-1,1}){
   L(198.f*S,48.f*W,184.f*S,48.f*W,Quiet,1.5f);
   L(198.f*S,48.f*W,198.f*S,38.f*W,Quiet,1.5f);
  }
  const P Form=Alt?Second[Hero]:First[Hero];
  const float Shot=FMath::Min(1.f,T*1.44f);
  const float Sweep=FMath::Clamp(2.f*T-.5f,0.f,1.f);
  switch(Form){
   case P::Fan:case P::Cone:case P::Pair:case P::Push:{
    Pawn(-132,0);
    for(int J=-1;J<=1;++J){
     if(!J&&Form==P::Pair)continue;
     const float K=J?47.f:85.f,B=J*32.f;
     const float A=K+(Form==P::Push?70.f*Sweep:0.f);
     Beam(-117,0,A-10,B,Shot,Accent,Form==P::Cone?4.f:2.f);
     Enemy(A,B);
    }
    if(Form==P::Push)for(int J:{-1,1})L(-115,0,130,46.f*J,Accent,1.f);
    break;
   }
   case P::Heal:case P::Plant:case P::Guard:case P::Notes:{
    const bool Plant=Form==P::Plant;
    const float A=Plant?28.f:-32.f;
    if(Plant)Beam(-117,0,A-12,0,Shot,Accent);
    Area(A,0,45,Form==P::Heal||Plant?Guard:Accent);
    Pawn(Plant?-132.f:A,0);
    if(Plant)Plus(A,0,10);
    for(int S:{-1,1}){
     if(Form==P::Heal||Plant)Plus(A+S*26.f,22.f*S-15.f*T,5.f);
     else Beam(142,32.f*S,A+36,14.f*S,Shot,Foe);
    }
    if(Form==P::Notes)for(int J=0;J<5;++J){
     const float H=10.f+9.f*FMath::Sin(T*8.f+J*1.4f);
     L(A-19+8.f*J,-17,A-19+8.f*J,-17-H,Accent);
    }
    break;
   }
   case P::Burst:case P::Lob:{
    const bool Self=Hero==8||Hero==21;
    Pawn(Self?0.f:-140.f,0);
    const float A=Self?0.f:65.f;
    if(Form==P::Lob){
     auto Arc=[](float V){return 16.f-204.f*V*(1.f-V);};
     for(int J=0;J<16;++J)L(-128.f+12*J,Arc(J/16.f),-116.f+12*J,Arc((J+1)/16.f),Quiet,1.f);
     Loop(-128.f+192.f*Shot,Arc(Shot),4.f,Accent,7);
    }else if(!Self)Beam(-124,0,A,0,Shot,Accent);
    Area(A,0,45,Accent);
    Enemy(A+29,-16);Enemy(A-19,21);Enemy(A-17,-22);
    break;
   }
   case P::Focus:case P::Needle:{
    Pawn(-131,0);
    for(int J=-1;J<=1;++J){
     if(J&&(Form==P::Focus||Hero==Crew::Beryl))continue;
     Beam(-115,24.f*J,96,0,Shot,Accent,Hero==Crew::Beryl?4.f:2.f);
    }
    Enemy(112,0,true);Loop(112,0,31.-11.f*Shot,Accent,12,T*2,1.f);break;
   }
   case P::Step:case P::Glide:{
    const float Floor=Form==P::Step?0.f:28.f;
    const float A=-127+252.f*Shot;
    const float B=Floor-49.f*FMath::Sin(Shot*UE_PI);
    L(-139,Floor+18,146,Floor+18,Quiet);
    for(int J=-1;J<=1;++J)L(A-46.f,J*7.f+B+4,A-19.f,J*7.f+B,Accent);
    Pawn(A,B);Enemy(66,31);
    break;
   }
   case P::Stop:case P::Gate:case P::Wire:case P::Return:{
    Pawn(-119,0);Plate(-13,0);
    if(Form==P::Wire){Loop(-13,0,9,Accent,4);L(-102,0,-21,0,Guard);}
    const bool Back=Form==P::Return;
    for(int J=-1;J<=1;++J){
     if(Back&&J)continue;
     Beam(135,35.f*J,-13,22.f*J,Back?2.f*T:Shot,Foe);
     if(Back)Beam(-13,0,133,0,2.f*T-1.f,Accent,3.2f);
    }
    Enemy(146,0);
    if(Form==P::Gate&&!Alt)Area(-13,0,34,Accent);
    break;
   }
   case P::Decoy:{
    Pawn(-144,30);Pawn(-22,-15,true);
    Loop(-22,-15,20.f,Accent,6,T*2.f,1.f);
    for(int S:{-1,1}){
     Enemy(137.f,S*32.f);Beam(124,S*32.f,-8,-15,Shot,Foe);
    }
    break;
   }
   case P::Cross:case P::Slice:case P::Burn:{
    Pawn(-132,0);Beam(-118,0,58,0,Shot,Accent);
    if(Form==P::Cross)for(int J:{-1,1}){
     L(-10,42.f*J,126,-42.f*J,Accent,2.5f);
     Enemy(104,29.f*J);
    }
    if(Form==P::Slice||Form==P::Burn){
     L(57,-43,57,43,Accent,3.f);
     for(int J=-1;J<=1;++J)Enemy(Form==P::Burn?103.f-65.f*Shot:75.f,29.f*J);
    }else Enemy(58,0);
    break;
   }
   case P::Line:case P::Disc:case P::Pull:{
    Pawn(-142,0);
    for(int J=-1;J<=1;++J){
     const bool Pulling=Form==P::Pull;
     const float A=Pulling?52.f+J*(82.f-50.f*Sweep):J*69.f;
     Enemy(A,(J==1?-1:1)*(Pulling?27.f-13.f*Sweep:14.f));
    }
    if(Form==P::Disc){
     Beam(-123,-6,133,-6,2.f*T,Accent);Beam(133,5,-123,5,2.f*T-1,Accent);
     Loop(133.f-256.f*FMath::Abs(2.f*T-1.f),0,14.f,Accent,5,T*12.f);
    }else if(Form==P::Pull){Area(50,0,41,Accent);Beam(-123,0,50,0,Shot,Accent);}
    else Beam(141,0,-125,0,Shot,Accent,5.f);
    break;
   }
   case P::Links:case P::Pin:{
    const int Cap=Form==P::Pin?2:3;
    Pawn(-142,0);float A=-124,B=0;
    for(int J=0;J<Cap;++J){
     const float C=-40.f+J*85.f,D=J==1?26.f:-23.f;
     Beam(A,B,C,D,T*Cap-J,Accent,2.4f);Enemy(C,D,T*Cap>J+.6f);
     A=C;B=D;
    }
    break;
   }
  }
 }
};
}
void Diagram(AFluxHUD& HUD,float X,float Y,float U,int H,bool Alt,float Elapsed,bool Motion)
{
 const float T=Motion?FMath::Min(1.f,FMath::Frac((Elapsed+.08f)/2.35f)*1.24f):.73f;
 const Chart::FStrokes Strokes{HUD,X,Y,U,T,Crew::Color(H)};
 Strokes.Show(H,Alt);
}
}

