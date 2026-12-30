#include "VocationCast.h"
#include "Field.h"
#include "Camera/CameraComponent.h"

// A short, legible second beat for the selected cast. The strokes are
// drawn on a plane facing the eye, with depth behind each corner. Damage
// uses the actual landing site, including when that site is off camera.
void FPathCast::Afterglow(AField& F,EAction Action,const FVector& Where)const
{
 if(!FApp::CanEverRender()||!F.Eye||Action==EAction::None||Action>=EAction::Count)return;
 using A=EAction;
 using Effect=AetherFX::ECue;
 const int Hue=FluxArts::TraceTint(Tone());
 const bool Soft=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;
 const bool Short=Soft||F.OutputCab.Applied.Compact!=0;
 const FVector Eye=F.Eye->GetComponentLocation();
 const FVector Ray=F.Eye->GetForwardVector();
 const FVector Across=F.Eye->GetRightVector();
 const FVector Vertical=F.Eye->GetUpVector();
 const auto AimVector=Where-Eye;
 const float Range=float(AimVector.Size());
 const bool InView=Range>193&&Range<2420&&(AimVector.GetSafeNormal()|Ray)>.85&&F.Calling.Visible(F,Eye,Where);
 // Avoid the center sight. Self effects and actions behind you leave their
 // mark at the left wrist. Far marks scale with range to stay readable.
 const bool Grant=Action>=A::Heal;
 const bool Wrist=Grant||!InView;
 const float Unit=Wrist?11.8f:FMath::Clamp(.058f*Range,16.f,92.f);
 const FVector Mark=Wrist?Eye+Ray*124.-Across*52.-Vertical*12.:Where+Vertical*Unit*.89-Across*Unit*1.11-Ray*Unit*.6;
 if(Wrist&&!F.Calling.Visible(F,Eye,Mark))return;
 const float Life=Soft?.24f:.43f;
 auto Pt=[&](double X,double Y,double Depth=0.){return Mark+(Across*X+Vertical*Y+Ray*Depth)*Unit;};
 auto Edge=[&](double X,double Y,double X2,double Y2,float W=.112f){
  F.TraceLight(Pt(X,Y),Pt(X2,Y2),Hue,FMath::Max(.71f,Unit*W),Life);
 };
 auto Arc=[&](int Segments,double Radius,double Begin,double End){
  for(int I=0;I<Segments;++I){
   const double T=FMath::DegreesToRadians(FMath::Lerp(Begin,End,double(I)/Segments));
   const double V=FMath::DegreesToRadians(FMath::Lerp(Begin,End,double(I+1)/Segments));
   Edge(FMath::Cos(T)*Radius,FMath::Sin(T)*Radius,FMath::Cos(V)*Radius,FMath::Sin(V)*Radius);
  }
 };
 auto Bar=[&](double X,double H){
  Edge(X,-.58,X,H,.19f);Edge(X,H+.08,X,H+.27,.15f);
 };
 auto Diamond=[&](double S){Arc(4,S,-90,270);};
 auto Arrow=[&](double Dir,double X,double Y){
  Edge(X-.46*Dir,Y+.39,X,Y);Edge(X,Y,X-.46*Dir,Y-.39);
 };
 F.Flare(Mark,Color*(Soft?.45f:1.34f),Unit*(Short?1.32f:1.73f),Life,1,1.44f);
 if(Soft)return;
 auto Particle=Effect::Mote;
 switch(Action){
 case A::Burst:
  for(int J=0;J<6;++J){const double T=J*PI/3;Edge(FMath::Cos(T)*.38,FMath::Sin(T)*.38,FMath::Cos(T),FMath::Sin(T));}
  Particle=Effect::Bloom;break;
 case A::Fork:
  Edge(0,-.86,0,0);Edge(0,0,-.65,.71);Edge(0,0,.65,.71);Edge(-.65,.71,-.34,.71);Edge(.65,.71,.34,.71);
  Particle=Effect::Spark;break;
 case A::Return:
  Arc(6,.67,-85,164);Arrow(-1,-.66,.17);Particle=Effect::Skip;break;
 case A::Orbit:
  Arc(4,.74,12,149);Arc(4,.74,192,329);Diamond(.26);Particle=Effect::Bloom;break;
 case A::Lance:
  Edge(-.72,-.72,.72,.72);Edge(.12,.67,.72,.72);Edge(.67,.12,.72,.72);Edge(-.68,-.18,-.21,-.66);
  Particle=Effect::Shear;break;
 case A::Pull:case A::Repel:{
  const bool Out=Action==A::Repel;
  for(int D=-1;D<=1;D+=2){
   Arrow(D*(Out?1:-1),D*(Out?.94:.21),0);
   Edge(D*.19,0,D*.92,0);
  }
  Particle=Out?Effect::Vent:Effect::Lock;break;
 }
 case A::Freeze:
  for(int J=0;J<3;++J){
   const double T=J*PI/3.+PI/6.;Edge(FMath::Cos(T),FMath::Sin(T),-FMath::Cos(T),-FMath::Sin(T));
  }
  Arc(6,.5,30,390);Particle=Effect::Ice;break;
 case A::Burn:
  Arc(5,.64,152,406);Edge(-.57,.29,-.1,1.01);Edge(-.1,1.01,.15,.15);Edge(.15,.15,.45,.46);
  Particle=Effect::Coal;break;
 case A::Shock:
  Edge(.48,.9,-.48,-.05,.16f);Edge(-.48,-.05,.38,.05,.16f);Edge(.38,.05,-.48,-.9,.16f);
  Particle=Effect::Spark;break;
 case A::Stun:
  for(int J=0;J<5;++J){
   const double T=J*PI*.8+PI*.5,Q=T+PI*.8;
   Edge(FMath::Cos(T),FMath::Sin(T),FMath::Cos(Q),FMath::Sin(Q));
  }
  Particle=Effect::Shatter;break;
 case A::Heal:
  Edge(0,-.78,0,.78,.29f);Edge(-.78,0,.78,0,.29f);Particle=Effect::Thorn;break;
 case A::Guard:
  Edge(-.61,.63,.61,.63);Edge(-.61,.63,-.49,-.37);Edge(.61,.63,.49,-.37);
  Edge(-.49,-.37,0,-.8);Edge(.49,-.37,0,-.8);Edge(0,-.45,0,.32);
  Particle=Effect::Fence;break;
 case A::Ammo:
  Bar(-.48,.38);Bar(0,.59);Bar(.48,.38);Particle=Effect::Receipt;break;
 case A::Mana:
  Diamond(.87);Diamond(.41);Particle=Effect::Brine;break;
 case A::Spell:
  Arc(8,.77,92,367);Diamond(.34);Particle=Effect::Mote;break;
 case A::HealCD:
  Arc(7,.78,95,355);Edge(-.38,0,.38,0,.17f);Edge(0,-.38,0,.38,.17f);Particle=Effect::Thorn;break;
 case A::Nova:
  Arc(6,.67,0,360);Edge(0,-.96,0,.96);Edge(-.96,0,.96,0);Particle=Effect::Sun;break;
 case A::Evade:
  Arrow(1,.09,0);Arrow(1,.74,0);Edge(-.94,0,.05,0);Particle=Effect::Skip;break;
 case A::Hero:
  Edge(-.73,.51,-.45,-.43);Edge(-.73,.51,-.29,.09);Edge(-.29,.09,0,.74);Edge(0,.74,.29,.09);
  Edge(.29,.09,.73,.51);Edge(.73,.51,.45,-.43);Edge(-.45,-.43,.45,-.43);
  Particle=Effect::Sun;break;
 case A::Pet:
  Edge(-.32,-.5,.32,-.5,.26f);Edge(-.32,-.5,0,-.03,.22f);Edge(0,-.03,.32,-.5,.22f);
  for(int J=-1;J<=1;++J){const double Y=.6-.22*J*J;Edge(J*.54,Y-.14,J*.54,Y+.14,.25f);}
  Particle=Effect::Thorn;break;
 case A::Cape:
  Edge(-.35,.56,.35,.56,.21f);
  for(int D:{-1,1}){
   Edge(.35*D,.56,.68*D,-.65);
   Edge(.68*D,-.65,0,-.39);
   Edge(.12*D,.32,.3*D,-.27);
  }
  Particle=Effect::Mote;break;
 case A::Bond:
  for(int D:{-1,1}){
   Edge(-.73*D,0,-.42*D,.44);Edge(-.73*D,0,-.42*D,-.44);
   Edge(-.42*D,.44,.14*D,0);Edge(-.42*D,-.44,.14*D,0);
  }
  Particle=Effect::Sun;break;
 case A::Duet:
  for(int D:{-1,1}){
   Edge(.12*D,.7*D,.62*D,.06*D);
   Edge(.62*D,.06*D,.1*D,.06*D);
   Edge(.1*D,.06*D,.1*D,-.42*D,.21f);
  }
  Particle=Effect::Spark;break;
 default:return;
 }
 if(!Short){
  if(!Wrist)F.Motes.Emit(F,Particle,Mark);
  // Each trained row lights another pip on the small trailing arc.
  const int Pips=FMath::Clamp(1+Plan.FocusN/3,1,6);
  for(int I=0;I<Pips;++I){
   const double T=(I-.5*(Pips-1))*.285;
   const auto P=Pt(FMath::Sin(T)*1.26,-FMath::Cos(T)*1.26,.15);
   F.Flare(P,Color*1.68f,Unit*.3f,Life+.06f,2,1.2f);
  }
 }
}
