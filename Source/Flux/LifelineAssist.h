#pragma once
#include "LifelineRules.h"

// Paired support uses an existing order and a paid call. These checks are
// shared by the wheel, the actual call and the deterministic rule probe.
namespace LifelineOps
{
namespace Paired
{
constexpr int FirstStage=Road::Length+1;
constexpr double MaxTrail=450.,Slope=140.,BreacherReach=1200.,Direct=135.;
constexpr float ExtraBleed=6.f,FirstAid=.95f,BreakTime=1.35f;
constexpr bool Available(int Wave,bool Orders)
{
    return Orders&&Wave>=FirstStage;
}
constexpr float Radius(int Wave){return Road::Veteran(Wave)>=6?1575.f:1075.f;}
constexpr bool Ordered(bool Up,EOrder Action,float Left,EOrder Needed)
{
    return Up&&Left>0&&Action==Needed;
}
// Only the bonus depends on the specialist. An ordinary paid call is
// still available when a partner is down, helping someone or out of sight.
enum class EAdvice : unsigned char
{
    Missing, Busy, Order, Nobody, Patched, Range, Triage, Retarget, Sight, Guide, Disrupt
};
constexpr EAdvice KitAdvice(bool Up,bool Guarding,bool Down,bool Untreated,bool Patient)
{
    return !Up?EAdvice::Missing:Down&&!Untreated?EAdvice::Patched:!Guarding?EAdvice::Order:
        !Down?EAdvice::Nobody:Patient?EAdvice::Triage:EAdvice::Range;
}
constexpr EAdvice StrikeAdvice(bool Up,bool Helping,bool Focus,bool Matched,bool Tracking,bool CanDisrupt)
{
    return !Up?EAdvice::Missing:Helping?EAdvice::Busy:!Focus?EAdvice::Order:
        !Matched?EAdvice::Retarget:!Tracking?EAdvice::Sight:CanDisrupt?EAdvice::Disrupt:EAdvice::Guide;
}
constexpr bool Treat(float Bleed,bool Patched,bool InKit,bool Seen,float Earlier)
{
    return Bleed>0&&!Patched&&InKit&&Seen&&(Earlier<=0||Bleed<Earlier);
}
constexpr float Stabilize(float Help){return Help<FirstAid?FirstAid:Help;}
constexpr bool Follow(bool Ready,bool Visible,bool Same,bool ClearPath,double GapSq,double Height)
{
    return Ready&&Visible&&Same&&ClearPath&&GapSq<=MaxTrail*MaxTrail&&Height>=-Slope&&Height<=Slope;
}
constexpr bool Interrupt(bool OnCall,bool Ready,bool InSight,bool Linked,double RangeSq,double MissSq)
{
    return OnCall&&Ready&&InSight&&Linked&&RangeSq<=BreacherReach*BreacherReach&&MissSq<=Direct*Direct;
}
}
}
