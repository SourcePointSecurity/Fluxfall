#pragma once
#include <cmath>
#include <cstdint>

// Keep spawn order, host IDs, map rolls and try-again rewards independent.
namespace FoldedCourt
{
enum EKind : int { None, Riftclaw, Quillwright, Veilmoth, Gongkeeper };
constexpr bool Valid(int K){return K>=Riftclaw&&K<=Gongkeeper;}
constexpr int Fixture(int K){return K==1?0:K==2?1:K==3?3:19;}
constexpr float Reach(int K){return K==1?216.f:K==2?2110.f:K==3?1810.f:1480.f;}
constexpr float Wind(int K){return K==1?1.10f:K==2?1.32f:K==3?1.56f:1.55f;}
constexpr float Recovery(int K){return K==1?1.52f:K==2?2.02f:K==3?2.75f:3.85f;}
constexpr float Force(int K){return K==1?13.f:K==2?10.f:K==3?11.f:9.f;}
constexpr int WindCue(int K){return 906+2*(K-1);}
constexpr int Seats(int Mode,int Sector){return Sector<6||Mode<0||Mode>1?0:2+Mode+(Sector>=13);}
constexpr unsigned Scramble(unsigned X)
{
    X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;return X^(X>>16);
}
struct FRoster
{
    int Bound=0,Last=-1,Seen=0;
    int Pick(unsigned Campaign,int Mode,int Sector,int Quota,int Left,int Host,int Busy)const
    {
        const int Count=Seats(Mode,Sector),Issued=Quota-Left;
        if(Bound>=Count||Left<2||Issued<4||Issued<=Last+1||Busy<0)return None;
        const unsigned Mix=Scramble(Campaign+unsigned(Sector)*0x318d5a5u);
        const int Slice=(Quota-5)/Count;
        // Leave the opening formation alone. If the selected slot is a protected
        // specialist, the next ordinary seat can carry the part instead.
        if(Issued<4+Bound*Slice+int((Mix>>(Bound*4))%3))return None;
        int K=None;
        switch(Host)
        {
        case 0:case 2:K=Riftclaw;break;
        case 1:case 9:
            K=((Seen|Busy)&(1<<Quillwright))&&!((Seen|Busy)&(1<<Gongkeeper))?
                Gongkeeper:((Mix^unsigned(Issued))%4?Quillwright:Gongkeeper);
            if(Busy&(1<<K))K=K==Quillwright?Gongkeeper:Quillwright;
            break;
        case 3:case 8:case 20:K=Veilmoth;break;
        case 18:case 19:K=Gongkeeper;break;
        default:return None;
        }
        if(Busy&(1<<K))return None;
        if((Seen&(1<<K))&&Issued<4+Bound*Slice+Slice/2)return None;
        return K;
    }
    void Commit(int K,int Issued){++Bound;Last=Issued;Seen|=1<<K;}
};
constexpr bool ClearWind(float Age,float Quiet,float Bind,float Since,float Disrupt)
{
    return Age>=Quiet&&Bind<=0&&Since>=.42f&&Disrupt<=0;
}
constexpr bool Wedge(float Forward,float Side,float Height)
{
    // 50 degrees each side. No tracking once the arms have started to open.
    return Forward>=0&&Forward*Forward+Side*Side<=244.f*244.f&&
        Side*Side<=1.42028f*Forward*Forward&&Height>-125&&Height<125;
}
constexpr float Gap=133.f,Radius=56.f;
constexpr float WardTime=4.f,Supply=850.f,Pulse=194.f;
constexpr float Screen(float Power,float Max,bool Precision)
{
    if(Precision||Power<=0||Max<=0)return Power;
    return Power-(Power*.35f<Max*.15f?Power*.35f:Max*.15f);
}
constexpr float LaneHalf=370.f;
inline bool InLanes(float X,float Y)
{
    return std::abs(X)<=LaneHalf&&std::abs(std::abs(Y)-Gap)<=Radius;
}
template<class Pen> void Sketch(int K,Pen Draw)
{
    auto Segment=[&](float X,float Y,float A,float B,float W=5.f){Draw(X,Y,A,B,W);};
    if(K==Riftclaw||K==Gongkeeper)
    {
        const bool Slash=K==Riftclaw;
        const int Count=Slash?12:28;
        const float R=Slash?244.f:Pulse;
        for(int I=0;I<Count;++I)
        {
            const float A=(Slash?-50.f+I*100.f/Count:I*360.f/Count)*.01745329252f;
            const float B=A+(Slash?100.f:360.f)/Count*.01745329252f;
            Segment(R*std::cos(A),R*std::sin(A),R*std::cos(B),R*std::sin(B));
            if(Slash&&(I==0||I==Count-1))
            {
                const float Edge=I?B:A;
                Segment(28*std::cos(Edge),28*std::sin(Edge),R*std::cos(Edge),R*std::sin(Edge));
            }
            if(I%4==2)
                Segment((R-38)*std::cos(A),(R-38)*std::sin(A),(R-14)*std::cos(A),(R-14)*std::sin(A),7);
        }
    }
    if(K==Veilmoth)
    {
        for(int S=-1;S<=1;S+=2)
        {
            const float Y=Gap*S;
            Segment(-LaneHalf,Y-Radius,LaneHalf,Y-Radius);
            Segment(-LaneHalf,Y+Radius,LaneHalf,Y+Radius);
            for(int T=-1;T<=1;T+=2)Segment(T*LaneHalf,Y-Radius,T*LaneHalf,Y+Radius);
            for(int I=-3;I<=3;++I)
            {
                const float X=I*103.f;
                Segment(X-31,Y+14*S,X-2,Y-12*S,6);
                Segment(X-2,Y-12*S,X+22,Y+12*S,6);
            }
        }
    }
}
constexpr bool CanMask(int Slot,bool Windup,bool Live,bool Impaired)
{
    return Slot==3&&Windup&&Live&&!Impaired;
}
}
