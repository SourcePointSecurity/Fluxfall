#pragma once
#include <cmath>
#include "ArcShowMotion.h"

// Camera-space centimetres. A single clock samples the equipped free hand and
// the channel that actually succeeded. No input, cooldown or RNG ownership.
namespace Spellhand
{
enum ECall : int { Mend=8, Pulse, Operator, Calls };
enum EGesture : int { Fan, Bowl, Finger };
enum ELink : int { Hub, Port, Starboard, Thread, Pieces };

struct FPlan
{
    float X=0,Y=0,Z=0;
    float Pitch=0,Yaw=0,Roll=0;
    float Size=0,Flare=0,Tip=0,Power=0;
    float Draw=0,Across=0,Rise=0;
    float Bend=0,Sweep=0,Twist=0,Index=0;
};
inline bool Valid(int Style,int Channel,int Shape)
{
    return Style>=0&&Style<3&&Channel>=0&&Channel<Calls&&Shape>=Fan&&Shape<=Finger;
}
inline FPlan Sample(int Style,int Channel,int Shape,float Remaining,float Fov,bool Paired,bool Quiet)
{
    using FathomMotion::Curve;
    using FathomMotion::Lerp;
    FPlan P{};
    if(!Valid(Style,Channel,Shape)||!(Remaining>0.f&&Remaining<.4f&&Fov>=47.f&&Fov<=120.f))return P;
    // An aimed bumper cast is also an LT command. Keep a window for that
    // gesture even while the trigger is held. The very narrow scope is exempt.
    const float U=1-Remaining/.4f;
    const float Reach=Curve((U-(Paired?.26f:.23f))/.071f)*
                      (1-Curve((U-(Paired?.578f:.511f))/.089f));
    if(Reach<.035f)return P;
    const bool Common=Channel>=Mend;
    const float Arm=Curve((U-.21f)/.125f);
    const float Snap=Curve((U-.34f)/.115f);
    const float Relax=Curve((U-.455f)/.145f);
    const float Back=Curve((U-.60f)/.1f);
    const float Catch=Arm-Snap;
    const float Throw=Snap-Relax;
    const float Quieting=Quiet?0.f:1.f;
    const float Motion=Quieting*Reach;
    const float Tight=Curve((Fov-46.f)/21.f);
    const float Width=Curve((Fov-46.f)/33.f);
    const float Act=Channel==Pulse?1.13f:Channel==Mend?.77f:Channel==Operator?1.02f:
                    Shape==Finger?1.09f:Shape==Fan?.93f:.82f;
    // Coiled wrist, follow-through, then align with the exact rest socket.
    // No change during draw, release to grip, ADS settle or loading.
    P.Draw=(-1.58f*Catch+1.89f*Throw)*Motion*Act;
    P.Across=-(.94f+.81f*Catch+.68f*Throw)*Motion;
    P.Rise=(-1.24f*Catch+.52f*Throw-.36f*Relax)*Motion;
    P.Bend=(-6.f*Catch+(Shape==Fan?3.f:6.f)*Throw)*Motion;
    P.Sweep=(-4.f*Catch-1.8f*Throw)*Motion;
    P.Twist=(Shape==Bowl?-1.f:1.f)*(-10.f*Catch+8.f*Throw)*Motion;
    P.Index=(7.f*Catch-4.f*Throw)*Motion;
    // Common abilities have a full silhouette even without an ArcShow
    // artefact. The eight spell channels keep their original glyph above.
    const auto Glyph=FathomMotion::Palm(Channel,false,.4f-Remaining,Fov,false);
    const float Slope=Glyph.X>0.f?Glyph.Y/Glyph.X:-.33f;
    const float Align=Common?0.f:Width*(.26f+.18f*Throw*Motion);
    const float Side=Lerp(.304f,.338f,Tight);
    const float Vertical=Common?-.025f:-.063f;
    P.X=33.f+Motion*(-.79f*Catch+1.08f*Throw);
    P.Y=P.X*Lerp(-Side,Slope,Align);
    P.Z=P.X*Vertical-.68f*(1-Reach)+Motion*(-.45f*Catch+.40f*Throw-.15f*Back);
    P.Pitch=-6.f+Motion*(6.f*Throw-3.f*Catch);
    P.Yaw=-17.f+Motion*.85f*(Throw-Catch);
    const float Swing=Style==0?5.f:Style==1?-7.f:11.f;
    P.Roll=(Style==2?29.f:0.f)+Motion*Swing*(Catch-.69f*Throw);
    P.Size=Reach*(Common?1.09f:.95f)*Lerp(.73f,1.f,Tight);
    const float Opening=Quiet?.88f:(.12f+.50f*Arm+.50f*Snap-.47f*Relax-.46f*Back);
    P.Flare=Style==0?4.f+80.f*Opening:Style==1?10.f+16.f*Opening:54.f+38.f*Opening;
    P.Tip=Quiet?0.f:(Style==0?5.f:10.f)*(Catch-Throw);
    P.Power=Quiet?1.31f:(1.29f+.65f*Arm+.86f*Throw-.52f*Relax);
    return P;
}
}
