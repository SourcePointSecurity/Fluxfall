#pragma once
#include "ArmatureTravel.h"

// The shipped assembly, Blender actions and reach probes all sample the
// same centimetre-scale pivots at the same fractions of a complete swing.
namespace Armature
{
 inline constexpr int First=EdgeLaw::Classic*EdgeLaw::Variants,MaxLinks=9;
 inline constexpr double Rad=.017453292519943295;
 struct FLayout {
  double Pole,Tip,Width,Stroke,Arc,Scale;
  int Work,Links,Die;
 };
 inline constexpr FLayout Layouts[]={
#include "ArmatureLayouts.inl"
 };
 static_assert(First==144&&sizeof(Layouts)/sizeof(*Layouts)==EdgeLaw::Count-First);
 inline constexpr const FLayout& Layout(int Id){return Layouts[EdgeLaw::Armature(Id)?Id-First:0];}
 struct FProfile {
  double Lead,Release,Drive,Cocking,Rest,Carry,Roll,Bank,Brake,Sweep,Drop;
  bool Thrust;
 };
 inline constexpr FProfile Profiles[]={
  {.182,.226,14,4,4,.84,58,27,.17,46,16,false}, // Fan, draw outward
  {.202,.213,18,7,4,.61,43,18,.44,34,24,false}, // Shears, cross the wrist
  {.224,.239,24,9,5,.62,17,47,.46,11, 6,true},  // Auger, axial drive
  {.264,.307,12,6,8,.62,38,29,.38,46,27,false}, // Flail, long follow-through
  {.154,.185,17,6,3,.57,68,38,.49,31,16,false}, // Tonfa, fast overhand block
  {.221,.244,16,6,6,.64,52,23,.38,43,19,false}, // Saw, crossing stroke
  {.233,.242,25,8,4,.84,18,21,.29,15, 9,true},  // Trident, yaw the tines
  {.172,.182,20,5,5,.78,37,31,.34,23,12,true},  // Claw, hook and retract
  {.229,.278,13,6,7,.55,29,19,.36,41,26,false}, // Staff, shake the bell
  {.248,.268,14,8,7,.35,19,32,.49,41,35,false}, // Pick, descending arc
  {.196,.213,21,7,3,.55,64,16,.51,18,10,true},  // Vise, brace the jaws
  {.189,.196,26,8,3,.77,52,27,.21, 9, 8,true},  // Foil, long lunge
  {.219,.264,25,7,4,.66,15,21,.55,11,10,true},  // Shunt, drive and recoil
  {.235,.282,15,6,6,.68,43,17,.42,42,18,false}, // Harrow, comb sideways
  {.213,.244,25,6,5,.63,21,34,.29,16,11,true},  // Gaff, pull and lift
  {.225,.267,17,6,5,.74,26,36,.22,37,17,false}, // Orrery, wind around the wrist
  {.177,.192,19,4,3,.70,61,23,.17,33,12,false}, // Rotor, backhand
  {.256,.289,13,6,7,.63,54,32,.36,46,22,false}  // Reaper, gather low
 };
 static_assert(sizeof(Profiles)/sizeof(*Profiles)==EdgeLaw::Families-EdgeLaw::Classic);
 inline constexpr const FProfile& Profile(int Id){
  return Profiles[EdgeLaw::Armature(Id)?EdgeLaw::Family(Id)-EdgeLaw::Classic:0];
 }
 struct FMount {
  double X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0;
  FPoint Forward(double Dist)const{
   const double A=Pitch*Rad,B=Yaw*Rad,R=Dist*std::cos(A);
   return {X+R*std::cos(B),Y+R*std::sin(B),Z+Dist*std::sin(A)};
  }
 };
 inline constexpr double Blend(double Lo,double Hi,double T){return Lo+(Hi-Lo)*T;}
 inline constexpr double EaseBetween(double Lo,double Hi,double T){return Smooth(Bound((T-Lo)/(Hi-Lo)));}
 inline constexpr double Contact(bool Heavy){return Heavy?.58f:.42f;}
 inline FMount Handle(int Id,double Phase,int Combo,bool Heavy,double Motion,bool Impact)
 {
  if(!EdgeLaw::Armature(Id))return {};
  const auto& L=Layout(Id);const auto& P=Profile(Id);
  const double H=Contact(Heavy),M=Bound(Motion),S=Combo&1?-1.:1.;
  const double A=P.Lead*(Heavy?1.12:1.),B=P.Release*(Heavy?1.06:1.);
  const double Show=EaseBetween(.026,H-A*.61,Phase)*(1.-EaseBetween(H+B*.44,1.,Phase));
  const auto Pulse=[Phase](double Lo,double Mid,double Hi){
   return EaseBetween(Lo,Mid,Phase)*(1.-EaseBetween(Mid,Hi,Phase));
  };
  const double Cock=Pulse(.018,H-A,H),Back=Pulse(H,H+B*.61,1.);
  const double T=2.*Bound(.5+.5*(Phase-H)/(Phase<H?A:B))-1.;
  const double Resistance=Impact&&T>0.?P.Brake*M:0.;
  const double U=T-Resistance*T*(1.-T)*(1.-T)*1.78;
  const double Swipe=U*(1.5-.5*U*U);
  const double Catch=Resistance*Pulse(H,H+.062,H+.19);
  const double Drive=EaseBetween(H-A,H,Phase)*(1.-EaseBetween(H+.028,H+B,Phase));
  const double Travel=.57+.43*M,Width=Heavy?P.Carry:1.,Leverage=(Heavy?1.14:1.)*Travel;
  const double X=36.+P.Drive*Drive+7.*(1.-Show)-M*(P.Cocking*Cock+P.Rest*Back)-5.*Catch;
  const double Y=(P.Thrust?4.:9.)+Travel*(4.8*Swipe*Swipe-S*Swipe*(P.Thrust?7.:13.)*Width);
  const double Z=P.Thrust?-3.-4.5*Swipe*Swipe:-8.-Travel*(Heavy?10.:S*5.5)*Swipe;
  // The tip, rather than the handle, crosses the camera axis at contact.
  const double R=L.Tip*L.Scale;
  const double V=R*R-Y*Y-Z*Z;
  const double D=std::sqrt(V<1.?1.:V);
  const double Yaw=std::atan2(-Y,D)/Rad-Swipe*S*P.Sweep*Width*Leverage;
  const double Pitch=std::atan2(-Z,std::sqrt(Y*Y+D*D))/Rad-Swipe*(Heavy?1.:S)*P.Drop*Leverage+Catch*6.;
  const double Roll=S*P.Roll*(Heavy?.59:1.)+M*(P.Bank*Swipe+S*(Back*9.-Cock*12.));
  return {X,Blend(33.,Y,Show),Blend(-36.,Z,Show),Blend(-42.,Pitch,Show),Blend(31.,Yaw,Show),Roll};
 }
 struct FMechanism {
  FMount Link[MaxLinks]{};
  FPoint Tip{};
  int Count=0;
 };
 inline FMechanism Drive(int Id,double Phase,int Combo,bool Heavy,double Motion,bool Impact)
 {
  FMechanism R;
  if(!EdgeLaw::Armature(Id))return R;
  const auto& D=Layout(Id);
  const int Kind=EdgeLaw::Family(Id);
  const double H=Contact(Heavy),M=Bound(Motion),Sign=Combo&1?-1.:1.;
  const double T=Bound(Phase),U=T-H;
  const double Rise=EaseBetween(H-.284,H,T);
  const double Return=EaseBetween(H+.074,H+.362,T);
  const double Draw=(1.-Rise+Return)*M;
  const double Press=Impact&&U>0.?M*std::sin(44.*U)*std::exp(-15.*U):0.;
  const double Slide=D.Stroke*(Draw+.17*Press);
  const double Rotation=Sign*M*360.*(EaseBetween(.044,.932,T)-EaseBetween(.044,.932,H));
  const double Pole=D.Pole,Span=D.Tip-Pole,W=D.Width;
  auto* L=R.Link;R.Count=D.Links;R.Tip={D.Tip,0.,0.};
  switch(Kind){
   case EdgeLaw::Gale:{
    const int Mid=(D.Links-1)/2;
    for(int I=0;I<D.Links;++I){
     const double F=double(I-Mid)/Mid;
     const double Open=D.Arc*(1.-Draw*.89)+Press*3.;
     L[I]={Pole,.43*(I-Mid),0.,F*Open,0.,0.};
    }
    break;
   }
   case EdgeLaw::Shears:{
    const double Jaw=D.Arc*(.4*Draw+.6*M*EaseBetween(H-.34,H-.105,T)*(1.-EaseBetween(H-.105,H,T)))+2.*Press;
    L[0]={Pole,-.53,0.,Jaw};L[1]={Pole,.53,0.,-Jaw};
    R.Tip=L[0].Forward(Span);R.Tip.Y=0.;
    break;
   }
   case EdgeLaw::Auger:{
    L[0]={Pole-Slide,0.,0.,0.,0.,Rotation*(Heavy?2.7:1.85)};
    L[1]={Pole-3.-Slide*.35,0.,0.,0.,0.,-Rotation*1.35};
    L[2]={Pole-8.-Slide*.25,0.,0.,0.,0.,Rotation*.61};
    R.Tip.X-=Slide;break;
   }
   case EdgeLaw::Flail:{
    const int N=D.Links-1;
    const double Length=(Span-W)/N;
    FPoint A{Pole,0.,0.};
    for(int I=0;I<N;++I){
     // An inextensible chain. Progressively delayed pitch and yaw create
     // the trailing wave. All links become taut at the contact frame.
     const double K=double(I+1)/N;
     const double Bend=M*std::sin(U*10.7-K*.66)*std::sin(U*7.2);
     const double Pitch=-Draw*(8.+24.*K)+Bend*13.+Press*(9.+7.*K);
     const double Yaw=Sign*(Bend*(12.+K*14.)-Draw*10.*K);
     L[I]={A.X,A.Y,A.Z,Pitch,Yaw,(I%2)*90.+5.*Bend};
     A=L[I].Forward(Length);
    }
    L[N]={A.X,A.Y,A.Z,L[N-1].Pitch,L[N-1].Yaw,Rotation*.49};
    R.Tip=L[N].Forward(W);
    break;
   }
   case EdgeLaw::Tonfa:{
    const double Angle=Sign*(D.Arc*Draw+8.*Press);
    L[0]={Pole,-4.35,0.,Angle};
    const auto A=L[0].Forward(Span-Slide);
    const auto B=L[0].Forward(-6.2+Slide*.43);
    L[1]={A.X,A.Y,A.Z,Angle};
    L[2]={B.X,B.Y,B.Z,Angle};
    R.Tip={A.X,0.,A.Z};break;
   }
   case EdgeLaw::Coral:{
    L[0]={Pole,-1.23,0.,Rotation*1.91};
    L[1]={Pole,1.23,0.,-Rotation*1.31};
    break;
   }
   case EdgeLaw::Trident:{
    L[0]={Pole-Slide,0.,0.};
    for(int I=1;I<=2;++I){
     const double S=I==1?1.:-1.;
     L[I]={Pole-4.-Slide*.33,0.,S*3.5,S*(D.Arc*(1.-.72*Draw)+Press*2.)};
    }
    L[3]={Pole-9.-Slide*.33,0.,0.,0.,0.,Rotation*.31};
    R.Tip.X-=Slide;break;
   }
   case EdgeLaw::Claw:{
    const double Length=Span*.49;
    for(int I=0;I<3;++I){
     const double K=I-1.;
     const double Bend=D.Arc*Draw+Press*6.;
     const double Pitch=K*14.+Bend*.78;
     L[I]={Pole,K*4.72,0.,Pitch,K*5.};
     const auto A=L[I].Forward(Length);
     L[I+3]={A.X,A.Y,A.Z,-K*24.+Bend*1.45,K*4.};
    }
    R.Tip=L[4].Forward(Span-Length);break;
   }
   case EdgeLaw::Chime:{
    const double Swing=Sign*M*std::sin(U*(Heavy?18.:14.));
    L[0]={Pole,0.,0.,Swing*9.+Press*5.,0.,Rotation*.22};
    L[1]={Pole,0.,0.,-Swing*12.-Press*7.};
    L[2]={Pole+1.,0.,W*.76,D.Arc*Draw+4.*Press};
    L[3]={Pole+1.,0.,-W*.76,-D.Arc*Draw-4.*Press};
    R.Tip=L[1].Forward(Span);break;
   }
   case EdgeLaw::Starpick:{
    L[0]={Pole-Slide,0.,0.};
    L[1]={Pole,0.,3.1,D.Arc*(1.-.7*Draw)+4.*Press};
    L[2]={Pole,0.,-3.1,-D.Arc*(1.-.7*Draw)-4.*Press};
    R.Tip.X-=Slide;break;
   }
   case EdgeLaw::Vise:{
    L[0]={Pole,0.,Slide};L[1]={Pole,0.,-Slide};
    L[2]={Pole-3.,0.,0.,0.,Rotation*1.36};
    R.Tip.Z=Slide;break;
   }
   case EdgeLaw::Foil:{
    L[0]={Pole-Slide,0.,0.,0.,0.,Rotation*.54};
    L[1]={Pole-1.25,0.,0.,0.,0.,Rotation*.82};
    L[2]={Pole-1.25,0.,0.,Rotation*.71};
    L[3]={Pole-1.25,0.,0.,0.,Rotation*.46};
    R.Tip.X-=Slide;break;
   }
   case EdgeLaw::Shunt:{
    for(int I=0;I<3;++I)L[I]={Pole-Slide*(I+1)/3.,0.,0.,0.,0.,Rotation*(I==1?-.32:.18)};
    R.Tip.X-=Slide;break;
   }
   case EdgeLaw::Harrow:{
    for(int I=0;I<5;++I){
     const double F=.5*(I-2);
     L[I]={Pole-Slide*(.5+.5*std::abs(F)),0.,1.54*W*F,F*(D.Arc*(1.-.83*Draw)+3.*Press)};
    }
    R.Tip.X-=.5*Slide;break;
   }
   case EdgeLaw::Gaff:{
    L[0]={Pole-Slide,0.,0.};
    L[1]={Pole-Slide+.67*Span,0.,0.,D.Arc*Draw-6.*Press};
    L[2]={Pole-Slide*.62,0.,0.,0.,0.,-.61*Rotation};
    R.Tip.X-=Slide;break;
   }
   case EdgeLaw::Orrery:{
    L[0]={Pole-Slide,0.,0.,0.,0.,Rotation*.61};
    for(int I=0;I<4;++I){
     const double Roll=(I%2?180.:0.)+(I>=2?90.:0.)+(I>=2?-.65:1.)*Rotation;
     L[1+I]={Pole-Slide+.36*Span,0.,0.,0.,0.,Roll};
    }
    R.Tip.X-=Slide;break;
   }
   case EdgeLaw::Rotor:{
    L[0]={Pole-Slide,0.,0.,0.,0.,Rotation*.33};
    for(int I=0;I<3;++I)L[1+I]={Pole-Slide+.46*Span,0.,0.,0.,0.,Rotation*1.44+I*120.};
    R.Tip.X-=Slide;break;
   }
   case EdgeLaw::Reaper:{
    L[0]={Pole-Slide,0.,0.};
    L[1]={Pole-Slide+.62*Span,0.,0.,-D.Arc*Draw+5.*Press};
    L[2]={Pole-Slide+.62*Span,0.,0.,D.Arc*.8*Draw-3.*Press};
    R.Tip.X-=Slide;break;
   }
   default:break;
  }
  return R;
 }
 // Profiles show the scissors open, the side handle turned and the clamp
 // partway through its close. Each is an actual pose on the light track.
 inline FMechanism Inspection(int Id){
  switch(EdgeLaw::Family(Id)){
   case EdgeLaw::Shears:return Drive(Id,Contact(false)-.109,0,false,1.,false);
   case EdgeLaw::Tonfa:return Drive(Id,Contact(false)-.145,0,false,1.,false);
   case EdgeLaw::Vise:return Drive(Id,Contact(false)-.089,0,false,1.,false);
   default:return Drive(Id,Contact(false),0,false,0.,false);
  }
 }
}
