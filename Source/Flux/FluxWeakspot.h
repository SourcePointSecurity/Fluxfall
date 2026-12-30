#pragma once
#include "Field.h"
#include "NightglassRules.h"
#include "ShotSweep.h"
#include "Mech.h"

// The animated rigs replace a foot soldier in its original spawn seat.
// Only these custom contacts own the shapes. Preserve all authored heights
// and special-case hit rules on the soldiers, bosses and training plates.
namespace FluxWeakspot
{
inline FVector Center(const FHostile& B,float LegacyHeight)
{
    return B.Maneuver.Custom()?Wildhunt::Body(B):B.At(LegacyHeight);
}
inline FVector ChainOrigin(const FHostile& B,const FVector& Socket)
{
    // Storm excludes its primary by point. Give it the same stable point
    // used in its target scan, even for a shot stuck to a moving wingtip.
    return B.Maneuver.Custom()?Wildhunt::Body(B):Socket;
}
struct FTouch
{
    double Travel;
    int Slot=INDEX_NONE;
    bool Critical=false;
};
// Call after clipping the shot to a solid surface. Test the closest point
// of entry, including initial overlap. Never award a second contact when a
// sphere intersects its neighbor. The same ordering and reach check are
// used by Nightglass, Aurora, Brassline, Lodestar and Afterstorm.
inline FTouch Trace(AField& F,const FHostile& B,const FVector& Start,const FVector& Unit,double Limit,double Radius=0.)
{
    FTouch Pick{Limit};
    if(!B.Maneuver.Custom()||B.HP<=0||Limit<=0.||!IsValid(B.Actor))return Pick;
    for(int K=Wildhunt::SampleCount(B)-1;K>=0;--K){
        const auto S=Wildhunt::Sample(B,K);
        const auto To=S.Center-Start;
        const double At=Nightglass::Entry(To|Unit,To.SizeSquared(),S.Radius+Radius,Pick.Travel);
        if(At<0.||!Nightglass::Projectile::Reach(F,Start+Unit*At,S.Center))continue;
        if(B.Maneuver.MachineRig&&!Mech::Confirm(B,K,Start,Start+Unit*Limit,float(Radius)))continue;
        Pick={At,K,S.Critical};
    }
    return Pick;
}
// Keep the existing input, angle, world and directional shield tests in
// FSightline. If the face is turned away, guide toward the exposed torso.
inline FVector Guide(AField& F,const FHostile& B,const FVector& Eye)
{
    const FVector Lens=Wildhunt::Aim(B),Ray=Lens-Eye;
    if(Trace(F,B,Eye,Ray.GetSafeNormal(),Ray.Size()+.1).Critical&&
       Nightglass::Projectile::Reach(F,Eye,Lens))return Lens;
    return Wildhunt::Body(B);
}
}
