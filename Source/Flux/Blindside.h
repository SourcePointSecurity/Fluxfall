#pragma once

// Ordinary Expedition rushes only. The global pressure, path and order checks
// still decide whether a turn can start. Nothing here drives an attack in flight.
namespace Blindside
{
constexpr bool Eligible(bool Trek,bool Boss,bool Scripted)
{
    return Trek&&!Boss&&!Scripted;
}
constexpr bool Behind(double Forward){return Forward<0.;}
constexpr bool Candidate(int Type,double Forward,bool Directed)
{
    return !Directed&&(Type==0||Type==4)&&Behind(Forward);
}
struct FWindow
{
    bool Busy=false;
    // A stagger can pause an attack instead of cancelling it. Keep its place
    // until it ends, even if the player turns to face the attacker.
    constexpr void Observe(bool Rear,float Wind,float Dash)
    {
        Busy|=Rear&&(Wind>0||Dash>0);
    }
    constexpr bool Allows(bool Rear,float SinceHit)const
    {
        // A follow-up must not turn two formerly simultaneous swings into
        // two cheap hits immediately outside the 260 ms damage grace period.
        return !Rear||(!Busy&&SinceHit>=.80f);
    }
    constexpr float Start(int Type,float Original)
    {
        Busy=true;
        const float Minimum=Type==4?.75f:.56f;
        return Original<Minimum?Minimum:Original;
    }
};
constexpr float Progress(bool Rear,double Forward,float Wind,float Total,float Stun)
{
    return !Rear||!Behind(Forward)||Stun>0||Wind<=0||Total<=0?-1.f:
        Wind>=Total?0.f:1.f-Wind/Total;
}
// Draw in the existing radar annulus. The arrowhead never flashes. The gap
// between its two tail marks closes toward the centre as the attack winds up.
// Reduced effects and compact HUD keep the same information in a smaller area.
template<class Stroke>
void Chevron(float T,bool Quiet,Stroke Line)
{
    const float Width=Quiet?7.f:10.f;
    const float Back=Quiet?85.f:82.f;
    for(int Pass=0;Pass<2;++Pass)
    for(float Side=-1.f;Side<=1.f;Side+=2.f)
    {
        Line(92.f,0.f,Back,Side*Width,Pass?3.f:6.f,Pass);
        Line(Back-4.f,Side*Width,Back-4.f,Side*(Width-2.f)*(1.f-T),Pass?2.5f:5.f,Pass?2:0);
    }
}
}
