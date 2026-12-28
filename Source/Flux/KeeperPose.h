#pragma once
#include "SummitAct.h"

namespace BellKeeper
{
// Centimetres in the rooted enemy frame. The chest aperture and each
// hanging weight are single pivots for the mesh, hit query and auto aim.
constexpr int Parts=29;
static_assert(Parts<=SummitAct::Capacity);
inline void Pose(const SummitAct::FState& I,SummitAct::FPose& O,float Dt)
{
 using namespace SummitAct;
 auto& D=O.Drive;
 D.Advance(I,Dt);
 const float T=D.Turn;
 const float Breath=Wave(T*1.73f);
 const float Bell=Ease(I.Strike/.42f);
 const float Reveal=I.Open>0?1.f:D.Guard;
 const float Lift=6*Breath+11*D.Major-8*Bell-3*D.Hit;
 const float Sway=4*Wave(T*.91f);
 const V Chest={-6*D.Hit,Sway,200+Lift};
 const V Core=Chest+V{83+29*Reveal,0,15};
 const V Neck=Chest+V{0,0,135};
 const V Wheel=Neck+V{-66,0,-28};
 O.J[0]={Chest};
 Emit(O,0,Core,0,0,T*23,37);
 O.J[8]={Wheel,0,0,T*11+29*D.Major};
 O.J[21]={Neck,-3*D.Hit+2*Breath,5*Wave(T),0};
 O.J[22]={Neck+V{44,0,-23},5*Bell-9*D.Guard,0,4*Wave(T*1.7f)};
 O.J[23]={Wheel+V{14,0,0},36*Wave(.48f*T),29*Wave(.37f*T),-T*17};
 O.J[24]={Neck+V{0,0,49},0,0,0};
 O.J[27]={Wheel-V{13,0,0},-43*Wave(.56f*T),-31*Wave(.38f*T),T*29};
 O.J[28]={{0,0,9},0,-T*13+86*D.Major,0};
 for(int N=0;N<2;++N){
  const float Sign=N?1.f:-1.f;
  const float LiftArm=D.Lock[N],Drop=D.Sag[N];
  const float Osc=Wave(2.47f*T+N*1.83f);
  const V Cap=Chest+V{-6,Sign*(98+8*D.Guard),75-7*Drop};
  const V End=Cap+V{48+7*LiftArm,Sign*(91+8*LiftArm-7*Drop),5+26*LiftArm-14*Drop+6*Osc};
  const V Orb=End+V{16+10*Osc,Sign*(7*Osc-15*Drop),-95+14*LiftArm-27*Drop-18*Bell};
  Emit(O,1+N,Orb,0,0,Sign*11*Osc,34);
  // Petals part laterally. A cut retracts only the linked half.
  O.J[4+N]={Chest+V{90-11*Reveal,Sign*(3+35*Reveal+8*Drop),15+8*Reveal},0,
    -Sign*(7+32*Reveal),-Sign*(8*Reveal+3*Bell)};
  O.J[6+N]={Orb,0,0,Sign*(T*42+30*LiftArm)};
  const int Leg=9+3*N;
  const V Foot={2,Sign*62,0};
  const V Hip=Chest+V{-5,Sign*47,-55};
  O.J[Leg]={Foot,0,Sign*7,0};
  O.J[Leg+1]=Span(Foot+V{0,0,30},Hip,100);
  O.J[Leg+2]=Span(Foot+V{-3,Sign*27,24},Cap-V{0,0,17},100);
  O.J[15+N]={Cap,0,0,Sign*(6-9*LiftArm+10*Drop)};
  O.J[17+N]=Span(Cap,End,100);
  O.J[19+N]=Span(End,Orb,100);
  O.J[25+N]={Cap+V{-26,Sign*18,-8},5+6*Osc,0,-Sign*(5+4*Breath+16*D.Guard)};
 }
 O.Bodies=3;
 O.Body[0]={Neck,59};
 O.Body[1]={Chest,95};
 O.Body[2]={{-1,0,87+Lift*.5f},78};
}
}
