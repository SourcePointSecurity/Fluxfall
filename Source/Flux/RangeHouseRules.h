#pragma once
#include <cmath>
#include <cstdint>

// Every opportunity has a stable index and a half-open lifetime in simulation
// time. One damage batch cannot score twice, even with pellets and chain hits.
namespace RangeHouse
{
constexpr int Reflex=4, Headshot=5, Pursuit=6, Horde=7, Close=8, Lanes=9;
constexpr int MaxBots=6;
constexpr double Duration=20.;
constexpr bool Drill(int Lane){return Lane>=Reflex&&Lane<Lanes;}
constexpr int Count(int Lane)
{
    return Lane==Horde?MaxBots:Lane==Reflex?5:Lane==Headshot||Lane==Pursuit?3:
        Lane==2||Lane==3?3:1;
}
constexpr int Total(int Lane)
{
    return Lane==Reflex?16:Lane==Pursuit?40:Lane==Horde?20:Lane==Headshot||Lane==Close?10:0;
}
constexpr int WaveStart(int Wave){return Wave*(Wave+3)/2;}
constexpr int WaveOf(int I)
{
    int N=0;while(N<4&&I>=WaveStart(N+1))++N;return N;
}
struct FWindow
{
    int Target=-1;
    double Open=0,Shut=0;
    constexpr bool Live(double T)const{return Target>=0&&T>=Open&&T<Shut;}
    constexpr double Phase(double T)const{return Shut>Open?(T-Open)/(Shut-Open):0.;}
};
constexpr FWindow Window(int Lane,int I)
{
    if(I<0||I>=Total(Lane))return {};
    if(Lane==Reflex){
        constexpr int Order[]={2,0,4,1,2,3,0,2,4,3,1,0,3,4,2,1};
        return {Order[I],1.25*I,1.25*I+1.06-.008*I};
    }
    if(Lane==Horde){
        // Five pushes with two to six lanes. The leading target remains
        // directly in front for the first unarmed sight picture.
        // In the full six-plate fan the outer two start first. A fast
        // middle plate should never hide the next target from spawn.
        constexpr int Order[]={2,3, 0,5,2, 0,5,2,3, 0,5,1,4,2, 0,5,1,4,2,3};
        const int Wave=WaveOf(I),Rank=I-WaveStart(Wave);
        const double Start=Wave*4.+.225*Rank;
        return {Order[I],Start,Start+3.49-.236*Wave};
    }
    constexpr int Order[]={1,0,2,1,2,0,1,0,2,1};
    if(Lane==Pursuit)return {Order[I/4],.5*I,.5*I+.5};
    return {Lane==Headshot?Order[I]:0,2.*I,2.*I+1.79};
}
constexpr int Exposed(int Lane,int Target,double T)
{
    if(!Drill(Lane)||Target<0||Target>=Count(Lane)||!(T>=0.&&T<Duration))return -1;
    if(Lane==Horde){
        const int Wave=int(T/4.);
        for(int N=WaveStart(Wave);N<WaveStart(Wave+1);++N){
            const auto W=Window(Lane,N);
            if(W.Target==Target&&W.Live(T))return N;
        }
        return -1;
    }
    const int N=int(T/(Lane==Reflex?1.25:Lane==Pursuit?.5:2.));
    const auto W=Window(Lane,N);
    return W.Target==Target&&W.Live(T)?N:-1;
}
struct FPoint
{
    double X=0,Y=0;
};
inline FPoint Location(int Lane,int Target,double T,double Meters)
{
    const double D=100.*Meters;
    const int N=Exposed(Lane,Target,T);
    const auto W=Window(Lane,N);
    const double U=W.Phase(T);
    if(Lane==Reflex)return {D+83.*std::abs(Target-2),(Target-2)*164.};
    if(Lane==Headshot)return {D+115.*std::abs(Target-1),275.*(Target-1)+88.*std::sin(3.1*T)};
    if(Lane==Pursuit)return {D+197.*std::sin(1.5*T+2.*(Target-1)),
        225.*(Target-1)+162.*std::sin(2.3*T+.52*(Target-1))};
    if(Lane==Horde){
        const double Y=(Target-2.5)*156.*(1.-.42*U);
        const double Lead=N==0&&U<.2?78.*(1.-5.*U):0.;
        return {D+(241.-D)*U,Y+Lead+10.*std::sin(6.3*U)};
    }
    if(Lane==Close)return {200.+24.*std::sin(3.14*U),N<=0?0.:(N%2?1.:-1.)*(32.+31.*std::sin(3.14*U))};
    return {};
}
struct FTrack
{
    uint64_t Solved=0,Expired=0;
    int Points=0,Missed=0,Streak=0,Best=0;
    double Reaction=0.;
    static constexpr uint64_t Bit(int N){return N>=0&&N<40?uint64_t(1)<<N:0;}
    constexpr bool Won(int N)const{return (Solved&Bit(N))!=0;}
    constexpr bool Perfect(int Lane)const{return Drill(Lane)&&Points==Total(Lane);}
    constexpr int Settle(int Lane,double T)
    {
        int Last=-1;
        for(int N=0;N<Total(Lane);++N){
            if((Expired|Solved)&Bit(N))continue;
            if(T<Window(Lane,N).Shut)break;
            Expired|=Bit(N);++Missed;Streak=0;Last=N;
        }
        return Last;
    }
    constexpr int Score(int Lane,int Index,double T,bool Critical)
    {
        const int N=Exposed(Lane,Index,T);
        if(N<0||((Solved|Expired)&Bit(N))||(Lane==Headshot&&!Critical))return -1;
        Settle(Lane,T);
        Solved|=Bit(N);++Points;++Streak;
        if(Streak>Best)Best=Streak;
        Reaction+=T-Window(Lane,N).Open;
        return N;
    }
    constexpr int MeanMs()const{return Points>0?int(.5+1000.*Reaction/Points):0;}
};
}
