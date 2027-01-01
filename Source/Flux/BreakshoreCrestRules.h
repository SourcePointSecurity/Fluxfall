#pragma once
#include "SightlineMotion.h"

// All displacements are local to the moving eye joint in centimetres. The
// established strike, dash and stun clocks are the only source of action time.
namespace BreakshoreCrest
{
using SightlineMotion::FInput;
using SightlineMotion::FJoint;
constexpr int Kinds=6,FirstFilm=9;
constexpr int Roles[Kinds]={0,1,2,3,8,20};
constexpr int Index(int Type)
{
    return Type>=0&&Type<=3?Type:Type==8?4:Type==20?5:-1;
}
inline FJoint Pose(const FInput& I,float Dash,bool Still,int Side)
{
    using SightlineMotion::Ease;
    const float S=Side?1.f:-1.f;
    const float Disabled=Ease(I.Stun*5.f);
    const float Follow=I.Strike>0?Ease((.34f-I.Strike)/.107f):0.f;
    const float Cast=(I.Strike>0?1.f-Follow:Ease(I.Wind))*(1.f-Disabled);
    const float Recoil=Follow*Ease(I.Strike/.24f)*(1.f-Disabled);
    const float Travel=Ease(Dash*8.f)*(1.f-Disabled);
    const float Idle=Still?0.f:std::sin(I.Clock*2.34f+.68f*I.Type+I.Phase*.1f+S*.26f)*
        (1.f-Disabled)*(1.f-Cast)*(1.f-Recoil);
    const float Power=Still?.68f:1.f;
    const float Wind=Cast*Power,Fire=Recoil*Power,Fold=Disabled*Power;
    switch(I.Type){
    case 0: // Ram horns tilt forward as a unit, one tooth leading the other.
        return {4,18*S,14+2*Wind,-1-36*Wind+14*Fire-8*Travel+27*Fold,
            S*(3+5*Wind+4*Fire),S*(9+Idle*2+8*Wind+6*Fire-4*Fold)+I.Alternation*(3*Wind+4*Fire)};
    case 1: // Twin rails move from a swept rest into a vertical charge.
        return {-3+4*Wind-5*Fire,(19+3*Wind)*S,12+8*Wind-4*Fire-4*Fold,25-30*Wind+18*Fire+29*Fold,
            S*(6-5*Wind),S*(17+2*Idle+12*Wind-8*Fire+22*Fold)};
    case 2: // A lifted piston and an abrupt downward cheek shield.
        return {4-2*Wind,21*S,12+12*Wind-7*Fire-5*Fold+.55f*Idle,2+8*Wind-14*Fire+4*Fold,
            S*(7+15*Wind-6*Fire),S*(5+6*Wind-10*Fire+12*Fold)};
    case 3: // Twin rudders rotate out to brake, then bank on discharge.
        return {1,18*S,13-2*Fire,6+12*Wind-11*Fire+4*Idle,S*(3+9*Wind-4*Fire),
            S*(-23+2*Idle+41*Wind-9*Fire-24*Fold)+I.Alternation*10*Fire};
    case 8: // The ivory index hand advances to the next cup before dropping.
        return {11,25*S,14+4*Wind-3*Fire,-8+3*Idle-48*Wind-72*Fire+32*Fold,
            -S*(35+27*Wind-6*Fire),S*(2+6*Fire+9*Fold)};
    case 20: // Triple-shot prongs tuck together, then snap back outside.
        return {1+5*Wind-3*Fire,18*S,13+3*Wind-5*Fold,-7+10*Wind-7*Fire-18*Fold+2*Idle,
            S*(31-26*Wind+15*Fire),S*(2+5*Wind+4*Fold)};
    default:return {};
    }
}
}
