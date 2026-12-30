#pragma once
#include <cmath>
#include "PetBond.h"

namespace FieldPet
{
// A separate animation layer keeps the feet, eyes, muzzle, lenses and
// collision volume of the base pose intact. Nothing is integrated per-frame.
struct FReplyPose
{
 float Load=0,Push=0,Flow=0,Light=0;
 static constexpr float Ease(float V)
 {
  return V<=0.f?0.f:V>=1.f?1.f:V*V*(3.f-2.f*V);
 }
 static constexpr float ReplySpan=1.75f;
 static FReplyPose Sample(float LinkLeft,float AnswerLeft,float Flash,bool Reduced)
 {
  if(LinkLeft<=0&&AnswerLeft<=0)return {};
  const float A=FSpellLink::Window-LinkLeft;
  const float B=ReplySpan-AnswerLeft;
  const float Gone=Ease(LinkLeft/.2f);
  const float Rise=Ease(A/.28f)*Gone*(AnswerLeft>0?1.f-Ease(B/.19f):1.f);
  const float Sink=Ease(B/.13f)*(1.f-Ease((B-.22f)/.35f));
  const float Recoil=Ease(B/.09f)*(1.f-Ease((B-.13f)/.23f));
  // A slight, delayed counter-rotation follows the first push. The charge
  // returns smoothly to neutral if the target slips back behind cover.
  const float Return=Ease((B-.22f)/.17f)*(1.f-Ease((B-.39f)/.34f));
  const float L=Ease(Flash)*(.33f*Rise+.57f*Sink);
  if(Reduced)return {0,0,0,L*.32f};
  const float Hold=Rise*(1.f-.46f*Ease((A-.5f)/.45f));
  const float Tail=Rise*std::sin(A*6.1f)*.42f+Sink*std::sin(B*10.7f);
  return {Hold,Recoil-Return*.39f,Tail,L};
 }
 template<class Frame> void Ground(int Id,Frame& F)const
 {
  if(Id!=Faro&&Id!=Gasket&&Id!=Tock&&Id!=Rime&&Id!=Brim&&Id!=Mica)return;
  F.Lamp+=Light;
  auto* J=F.Parts;
  for(int I=0;I<2;++I){
   const float S=I?1.f:-1.f;
   if(Id==Rime){
    J[4+I].Roll+=S*(14*Load-11*Push+5*Flow);
    J[4+I].Pitch+=8*Load-9*Push;
    J[20+I].Roll-=S*(6*Load-12*Push);
   }else if(Id==Brim){
    J[4+I].Roll-=S*(10*Load-13*Push);
    J[20+I].Yaw+=S*(12*Flow-8*Push);
   }else if(Id==Mica){
    J[4+I].Roll+=S*(5*Load-9*Push);
    J[20+I].Pitch+=4*Load-6*Push+4*Flow;
   }else if(Id==Faro){
    // Wind the horn motors inward. The small vanes follow at release.
    J[4+I].Roll+=S*(-7.f*Load+10.f*Push);
    J[4+I].Pitch+=4.f*Load-6.f*Push;
    J[20+I].Roll+=S*(10.f*Flow+13.f*Push);
   }else if(Id==Gasket){
    // Paired shell vents flare before the telescopic loader fires.
    J[4+I].Roll+=S*(14.f*Load+3.f*Push);
    J[4+I].Pitch-=4.f*Flow;
   }else{
    // The near ear anticipates the spark and the far ear lags behind.
    J[4+I].Pitch+=(I?7.f:10.f)*Load-14.f*Push+S*6.f*Flow;
    J[4+I].Roll+=S*(-7.f*Load+11.f*Push);
    J[20+I].Yaw+=S*6.f*Flow;
   }
  }
 }
 template<class Frame> void Sky(int Id,Frame& F)const
 {
  if(Id!=Nori&&Id!=Cirrus&&Id!=Fin&&Id!=Lux)return;
  F.Signal+=Light;
  auto* J=F.J;
  if(Id==Fin){
   for(int I=0;I<2;++I){
    const float S=I?1.f:-1.f;
    J[5+I].Yaw+=S*(9*Load-16*Push+4*Flow);
    J[11+I].Roll+=S*(-7*Load+7*Push);
   }
   J[16].Pitch+=11*Load-9*Push+4*Flow;
  }else if(Id==Lux){
   for(int I=0;I<2;++I){
    const float S=I?1.f:-1.f;
    J[5+I].Roll+=S*(13*Load-11*Push);
    J[11+I].Yaw+=S*(13*Flow+4*Push);
   }
   J[13].Pitch+=13*Load-9*Push;
  }else if(Id==Nori){
   // Fan three pairs of gills, then let the wave travel down the veil.
   for(int I=0;I<3;++I){
    const float Amp=(I+1)/3.f;
    for(int Side=0;Side<2;++Side){
     const float S=Side?1.f:-1.f;
     J[5+2*I+Side].Roll+=S*(I-1)*(8.f*Load-10.f*Push);
     J[5+2*I+Side].Pitch+=Amp*(6.f*Flow+7.f*Push);
    }
    J[15+I].Pitch+=Amp*(4.f*Load-7.f*Push+3.f*Flow);
   }
  }else{
   // Lift the crest and fan the outer feathers without changing the
   // shoulder's bank solution or pushing a folded wing through the body.
   J[5].Pitch-=11.f*Load-6.f*Push;
   J[14].Pitch+=7.f*Load-11.f*Push;
   for(int Side=0;Side<2;++Side){
    const float S=Side?1.f:-1.f;
    J[15+Side].Yaw+=S*(8.f*Load-12.f*Push);
    J[15+Side].Roll+=S*5.f*Flow;
   }
  }
 }
};
}
