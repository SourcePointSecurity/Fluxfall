#pragma once
#include "PetReplyPose.h"

namespace FieldPet
{
// The release travels from the root of the pet's crest to the outermost
// fittings. All offsets are local and leave the muzzle and feet untouched.
struct FBondPose
{
 float Hold=0,Beat=0,Tail=0,Glow=0;
 template<class Pose> static FBondPose Sample(const Pose& P)
 {
  auto Smooth=[](float X){return FReplyPose::Ease(X);};
  const float Rise=Smooth(P.ArtLoad);
  const float Q=1.f-P.ArtPulse;
  const float Drive=Smooth(Q/.21f)*(1.f-Smooth((Q-.21f)/.61f));
  const float Follow=Smooth((Q-.23f)/.29f)*(1.f-Smooth((Q-.52f)/.47f));
  const float Light=P.Flash*(.29f*Rise+.54f*Drive+.19f*Follow);
  if(P.Reduced)return {0,0,0,Light*.32f};
  return {Rise,Drive,Follow,Light};
 }
 template<class Frame> void Ground(int Id,Frame& F)const
 {
  F.Lamp+=Glow;
  auto* J=F.Parts;
  for(int I=0;I<2;++I)
  {
   const float Side=I?1.f:-1.f;
   if(Id==Rime)
   {
    J[4+I].Pitch+=9*Hold-17*Beat+6*Tail;
    J[20+I].Roll+=Side*(9*Hold-15*Beat+7*Tail);
   }
   else if(Id==Brim)
   {
    J[4+I].Roll-=Side*(12*Hold-9*Beat);
    J[20+I].Roll+=Side*(9*Hold-10*Tail);
   }
   else if(Id==Mica)
   {
    J[4+I].Pitch-=7*Hold+6*Beat-4*Tail;
    J[20+I].Pitch+=7*Beat-6*Tail;
   }
   else if(Id==Faro)
   {
    J[4+I].Pitch-=7*Hold+12*Beat-4*Tail;
    J[4+I].Yaw+=Side*(-6*Hold+8*Beat);
    J[20+I].Roll+=Side*(9*Hold-12*Tail);
   }
   else if(Id==Gasket)
   {
    J[4+I].Roll+=Side*(11*Hold+13*Beat-4*Tail);
    J[4+I].Pitch+=Side*7*(Beat-Tail);
   }
   else if(Id==Tock)
   {
    // Offset the pair by a fraction of the pulse.
    J[4+I].Pitch+=8*Hold-(I?15*Beat:17*Tail);
    J[4+I].Yaw+=Side*(12*Hold-8*Beat+3*Tail);
    J[20+I].Yaw+=Side*(4*Hold+9*Tail);
   }
  }
  if(Id==Gasket)J[6].Pitch+=18*Hold+25*Beat-9*Tail;
  if(Id==Tock)J[6].Pitch-=7*Hold-14*Tail;
 }
 template<class Frame> void Sky(int Id,Frame& F)const
 {
  auto* J=F.J;
  F.Signal+=Glow;
  for(int I=0;I<2;++I)
  {
   const float Side=I?1.f:-1.f;
   if(Id==Fin)
   {
    J[5+I].Pitch+=11*Hold-9*Beat+5*Tail;
    J[11+I].Roll-=Side*(10*Beat-9*Tail);
   }
   if(Id==Lux)
   {
    J[5+I].Pitch+=9*Hold-12*Beat+3*Tail;
    J[7+I].Roll-=Side*(8*Hold-12*Beat);
    J[11+I].Pitch+=7*Beat-10*Tail;
   }
   if(Id==Nori)
   {
    for(int Gill=0;Gill<3;++Gill)
    {
     const float Response=Beat+(Tail-Beat)*Gill*.5f;
     J[5+Gill*2+I].Roll+=Side*(7*Hold+15*Response);
     J[5+Gill*2+I].Pitch-=5*Hold+7*Response;
    }
   }
   if(Id==Cirrus)
   {
    J[15+I].Yaw+=Side*(12*Hold+8*Beat-3*Tail);
    J[15+I].Pitch+=6*Beat-10*Tail;
   }
  }
  if(Id==Nori)for(int I=0;I<3;++I)J[15+I].Yaw+=(I+1)*(2*Hold+3*Tail);
  if(Id==Cirrus)
  {
   J[5].Pitch+=10*Hold-14*Beat+3*Tail;
   J[14].Pitch-=6*Hold-9*Tail;
  }
 }
};
}
