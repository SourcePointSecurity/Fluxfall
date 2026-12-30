#pragma once
#include <cmath>

// Shared head-to-toe fitting skeleton. World coordinates are centimeters,
// local +X forward, +Y right. All meshes are authored about their joints.
// The offline armature and the runtime sample the same curves and planted
// knee solve. Position and orientation stay stable across a missed frame.
namespace FieldSuitRig
{
constexpr double Tau=6.28318530717958647693,Seconds=8.;
enum EJoint:int
{
 Pelvis,Spine,Chest,Neck,Head,UpperL,ForeL,PalmL,UpperR,ForeR,PalmR,
 ThighL,CalfL,FootL,ThighR,CalfR,FootR,Cloak,Chain,FirstFinger,Count=FirstFinger+20
};
struct V
{
 double X=0,Y=0,Z=0;
 constexpr V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
 constexpr V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
 constexpr V operator*(double K)const{return {K*X,K*Y,K*Z};}
 constexpr double Dot(V B)const{return X*B.X+Y*B.Y+Z*B.Z;}
 constexpr double Sq()const{return Dot(*this);}
 constexpr V Cross(V B)const{return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
 V Unit()const{return Sq()<1.e-16?V{}:*this*(1./std::sqrt(Sq()));}
};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
struct Q
{
 V Imag;
 double W=1;
 constexpr Q Inverse()const{return {Imag*(-1.),W};}
 constexpr Q operator*(Q B)const{return {B.Imag*W+Imag*B.W+Imag.Cross(B.Imag),W*B.W-Imag.Dot(B.Imag)};}
 constexpr V Rotate(V P)const{return P+Imag.Cross(P*W+Imag.Cross(P))*2.;}
 constexpr double Sq()const{return Imag.Sq()+W*W;}
};
inline Q Around(V Axis,double Degrees){
 const double R=Degrees*Tau/720.;
 return {Axis*std::sin(R),std::cos(R)};
}
inline Q Bend(double A,double B,double C){return Around(Z,C)*Around(Y,B)*Around(X,A);}
inline Q FromTo(V A,V B){
 const V D=A.Unit(),E=B.Unit(),Axis=D.Cross(E);
 const double W=1.+D.Dot(E);
 const double I=1./std::sqrt(W*W+Axis.Sq());
 return {Axis*I,W*I};
}
struct FBone
{
 int Parent;
 V Rest;
};
constexpr FBone Trunk[]={
 {-1,{0,0,95}}, {Pelvis,{0,0,108}}, {Spine,{0,0,123}}, {Chest,{.5,0,148}}, {Neck,{1,0,155}},
 {Chest,{0,-22,139}}, {UpperL,{0,-30,109}}, {ForeL,{7,-35,84}},
 {Chest,{0,22,139}}, {UpperR,{0,30,109}}, {ForeR,{7,35,84}},
 {Pelvis,{0,-10,93}}, {ThighL,{4,-12,51}}, {CalfL,{-1,-14,9}},
 {Pelvis,{0,10,93}}, {ThighR,{4,12,51}}, {CalfR,{-1,14,9}},
 {Chest,{-13,0,143}}, {Chest,{16,0,140}}
};
static_assert(sizeof(Trunk)/sizeof(Trunk[0])==FirstFinger);
constexpr int Finger(int K){return FirstFinger+2*K;}
constexpr int Hand(int FingerId){return FingerId<5?PalmL:PalmR;}
constexpr double Length(int D){return D==0?6.2:D==1?7.9:D==2?8.8:D==3?8.:6.95;}
constexpr double Width(int D){return D==0?1.08:D==4?.88:1.;}
constexpr FBone Bone(int J){
 if(J<FirstFinger)return Trunk[J];
 const int K=(J-FirstFinger)/2,D=K%5,Base=Finger(K),Parent=Hand(K);
 const double S=K<5?-1.:1.;
 const V Station=Trunk[Parent].Rest+V{D==0?6.55:6.-(D-1)*2.87,S*(D==0?-1.96:1.14),D==0?-4.5:D==4?-8.2:-9.2};
 return J==Base?FBone{Parent,Station}:FBone{Base,Station-Z*(Length(D)*.48)};
}
struct FFrame
{
 V Origin;
 Q Facing;
 constexpr V Apply(V P)const{return Origin+Facing.Rotate(P);}
 constexpr FFrame Relative(const FFrame& Parent)const{
  return {Parent.Facing.Inverse().Rotate(Origin-Parent.Origin),Parent.Facing.Inverse()*Facing};
 }
};
struct FPose
{
 FFrame World[Count];
 FFrame Local(int J)const{
  const int Parent=Bone(J).Parent;
  return Parent<0?World[J]:World[J].Relative(World[Parent]);
 }
 void Set(int J,const Q& Rotation){
  const auto Child=Bone(J);
  const auto& Parent=World[Child.Parent];
  World[J]={Parent.Apply(Child.Rest-Bone(Child.Parent).Rest),Parent.Facing*Rotation};
 }
 void Leg(int Hip){
  // Two-link inverse kinematics, with the unanimated knee as a pole vector.
  // The planted boot is kept at its exact original world transform.
  const V A=Bone(Hip).Rest,B=Bone(Hip+1).Rest,C=Bone(Hip+2).Rest;
  const V Now=World[Pelvis].Apply(A-Bone(Pelvis).Rest);
  const V Down=(C-Now).Unit(),Side=(X-Down*X.Dot(Down)).Unit();
  const double D=std::sqrt((C-Now).Sq()),Top=(B-A).Sq(),Bottom=(C-B).Sq();
  const double Mid=(D*D+Top-Bottom)/(2.*D),Offset=Top-Mid*Mid;
  const V Knee=Now+Down*Mid+Side*std::sqrt(Offset<0.?0.:Offset);
  World[Hip]={Now,FromTo(B-A,Knee-Now)};
  World[Hip+1]={Knee,FromTo(C-B,C-Knee)};
  World[Hip+2]={C,Q{}};
 }
};
inline FPose Sample(int Hero,double Time,bool Motion,double Inspect=0.,const float* Present=nullptr)
{
 FPose P{};
 const double Phase=Time*Tau/Seconds;
 const double Base=Hero*.5784,Lean=(Hero%5-2)*.32;
 const double Side=Motion?std::sin(Phase+Base):0.;
 const double Inhale=Motion?std::sin(2.*Phase+Base*.53):0.;
 const double Swell=Motion?std::cos(2.*Phase+Base*.53):0.;
 const double Drift=Motion?std::sin(3.*Phase+Base):0.;
 const double Breath=.86*Inhale+.14*Drift;
 // A relaxed stagger, head tracking independent of the shoulder line.
 P.World[Pelvis]={Bone(Pelvis).Rest+V{.14*Swell,.85*Side,-.24+.16*Inhale},
    Bend(.47*Side,.18*Breath,Lean+.95*Side)};
 P.Set(Spine,Bend(-.82*Side,-.72*Breath,-.57*Side));
 P.Set(Chest,Bend(-.52*Side,-.76*Breath,Lean-1.11*Side));
 P.Set(Neck,Bend(.65*Side,.73*Breath,.76*Drift));
 P.Set(Head,Bend(.55*Drift,1.2*Inhale+1.25*Drift+3.3*Inspect,-1.1*Lean+3.4*Side+1.9*Drift));
 for(int I=0;I<2;++I){
  const double Sign=I?1.:-1.;
  const int Arm=I?UpperR:UpperL;
  // The sum stays at one while passing focus between fingers, so
  // shifting to an adjacent band never drops the hand between poses.
  double Display=0.;
  if(Present)for(int D=0;D<5;++D)Display+=Present[5*I+D];
  P.Set(Arm,Bend(Sign*(1.15+.9*Breath+3.1*Display)+.41*Side,.6*Drift+Sign*.68*Swell,-Sign*(.73+1.05*Side)));
  P.Set(Arm+1,Bend(Sign*(-1.05+.68*Drift),-2.55+1.75*Breath+Sign*.9*Swell-9.2*Display,-Sign*.71));
  P.Set(Arm+2,Bend(-Sign*(1.72+.82*Drift+Display*(5.+2.1*Breath)),1.61*Swell+Display*(6.3+2.*Swell),
                   Sign*(2.+2.*Side-Display*(4.6+3.2*Drift))));
  for(int D=0;D<5;++D){
   const int BaseId=Finger(5*I+D);
   const double Curl=Motion?std::sin(Phase*3.+.19*D+Sign*1.6+Base):0.;
   // Extend the selected finger, curl the neighbors toward the palm
   // and let the wrist turn the stone into the key light.
   const double Reach=Present?Present[5*I+D]:0.;
   const double Rest=Display-Reach;
   const double Roll=(D?3.1+.72*D+2.3*Curl:14.+1.46*Curl)+Rest*(D?5.8:1.2);
   const double Spread=D==4?4.5:D==1?-3.:D==0?-9.:0.;
   const double Tip=(D?16.+3.*Curl+1.2*D:12.+1.3*Curl)+Rest*(D?10.:3.);
   P.Set(BaseId,Bend(-Sign*(Roll-11.8*Reach),(D?1.7*(D-2):-19.)+Spread*Reach,0.));
   P.Set(BaseId+1,Bend(-Sign*(Tip-9.5*Reach),D?0.:6.,0.));
  }
  P.Leg(I?ThighR:ThighL);
 }
 P.Set(Cloak,Bend(1.12*Side+.65*Drift,1.15+.72*Swell+1.4*Breath,-1.1*Side));
 P.Set(Chain,Bend(2.17*Side+1.54*Drift,-1.3-.82*Swell,-1.61*Side));
 return P;
}
}

