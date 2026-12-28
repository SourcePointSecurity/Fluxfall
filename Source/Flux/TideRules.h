#pragma once

namespace TideRules
{
constexpr int MaxBlades=4;
constexpr double Step=36.,Foam=48.,Gap=55.,Depth=145.,Pillar=220.;
constexpr float Rise=.58f;
constexpr double Branch(int Mode,int Index){return Mode!=2?0.:(Index?18.:-18.);}
constexpr float Weight(bool Burst,bool Back){return Burst?.65f:Back?.55f:1.f;}
constexpr float Recharge(bool Focused){return Focused?.25f:.32f;}
constexpr float Reward(float Existing,float Maximum)
{
    const float Next=Existing+.05f*Maximum;
    return Existing>=.25f*Maximum?Existing:Next>.25f*Maximum?.25f*Maximum:Next;
}
constexpr bool Launch(unsigned int Source,unsigned int Epoch,int Mode,int Left,float Wait,float Life)
{
    return Source&&Source==Epoch&&Mode!=1&&Left>0&&Wait<=0&&Life>0;
}
constexpr double Clamp(double A,double Low,double High){return A<Low?Low:A>High?High:A;}
constexpr int Segments(double Distance){return 1+int(Distance/Step);}
constexpr double Advance(double Needed,double Remaining)
{
    return Remaining>0?Clamp(Needed/Remaining,0.,1.):1.;
}
constexpr bool Contact(double Ahead,double Side,double Height,double Width)
{
    return Ahead>=-Foam&&Ahead<=Foam&&Side>=-Width&&Side<=Width&&Height>=-Depth&&Height<=Depth;
}
}
