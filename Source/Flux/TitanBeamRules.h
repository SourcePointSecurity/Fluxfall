#pragma once

// No UObject or RNG dependencies. Seconds, centimetres, and local mesh slots.
namespace TitanBeam
{
constexpr int Type=5, Samples=8, LensSlot=4;
constexpr float Open=1.64f, Sweep=.96f, Threshold=.160f, Radius=81.f;
enum class EMove { Lamp, Hammer, Volley };
constexpr EMove Move(int Step){return !(Step&1)?EMove::Lamp:(Step&2)?EMove::Volley:EMove::Hammer;}
constexpr int Side(int Step){return (Step>>1)&1;}
constexpr float Tell(EMove Action,bool District)
{
    return (Action==EMove::Lamp?1.40f:Action==EMove::Hammer?.94f:1.04f)+(District?.19f:0.f);
}
constexpr float SweepOffset(float Elapsed,int Lens)
{
    float T=Elapsed<=0?0:Elapsed>=Sweep?1:Elapsed/Sweep;
    return (Lens==0?1:-1)*(2*T-1)*178.f;
}
constexpr bool Live(int Step,int Slot,float Exposure,bool Alive)
{
    return Alive&&Exposure<=0&&Move(Step)==EMove::Lamp&&Slot==LensSlot+Side(Step);
}
constexpr bool Reachable(double SqDist){return SqDist>=140.*140.&&SqDist<=3650.*3650.;}
struct FHeat
{
    float Held=0;
    bool Spent=false;
    // A graze is free. Require a continuous observed dwell. A frame hitch
    // cannot fill the meter and a wall immediately interrupts the contact.
    bool Step(float Dt,bool Clear,double GapSquared)
    {
        if(Spent||Dt<=0)return false;
        Held=Clear&&GapSquared<Radius*Radius?Held+(Dt<.05f?Dt:.05f):0;
        if(Held+.00001f<Threshold)return false;
        Spent=true;return true;
    }
};
}
