#pragma once
#include "SummitDuel.h"

// All coordinates relative to the last marked player foot in the locked frame.
// The line overlay and swept contacts are two views of the same strike.
namespace Custodian
{
using SummitDuel::EPlay;
using SummitDuel::FClock;
constexpr float Reach=6850.f,ClampStep=.05f;
constexpr float Rad=.01745329252f;
constexpr float Lock=.24f; // fraction of the tell that tracks the target
// Only undo the stock health *curve*. Keep boss-specific base HP and
// independent challenge bonuses. The smooth replacement never reads the
// player's build, damage or controller. Every added wave increases health.
inline float Health(int Sector,bool Heroic,int Zone)
{
    const double W=static_cast<double>(std::max(1,Sector));
    const double X=W-15.,K=std::max(0.,X);
    const double Incoming=(1.+.088*(W-1)+.055*K)*(1.+std::min(4.,.045*K));
    const double Growth=1.+.088*(W-1)+.0275*(X+std::sqrt(X*X+9.));
    const double Cushion=1.44+.69*W*W/(144.+W*W);
    // Raincut has the longest exposure to direct fire and the smallest
    // stock health pool. Keep the three courtyards close in duration.
    const double Profile=Zone==0?1.13:Zone==1?1.06:1.19;
    return float(Growth*Cushion*Profile*(Heroic?1.21:1.)/Incoming);
}
constexpr int Sound(int Zone,int Cue){return 664+Zone*8+Cue;}
constexpr int Plan(int Zone,int Stage,int Position)
{
    constexpr int Pattern[3][3][6]={
        {{1,2,4,1,3,4},{3,4,1,2,4,3},{4,2,3,4,3,1}},
        {{2,1,4,3,1,4},{4,2,1,3,4,3},{3,4,1,4,2,4}},
        {{1,2,3,4,2,4},{3,4,2,3,4,1},{4,1,4,2,3,4}}
    };
    return Pattern[Zone][Stage][Position%6];
}
constexpr float Warning(const FClock& S)
{
    constexpr float Base[3]={1.54f,1.73f,1.55f};
    return Base[S.Zone]+(S.Move==4?.81f:S.Move==3?.42f:0.f)-.035f*S.Stage-(S.Level?.13f:0.f);
}
constexpr bool Return(const FClock& S){return S.Level&&S.Move==4;}
constexpr float Travel(const FClock& S)
{
    return S.Zone==0?(S.Move==4?1.02f:.83f):
        S.Zone==1?(S.Move==4?2.34f:S.Move==3?1.66f:1.17f):.27f;
}
constexpr float Late(const FClock& S)
{
    return S.Zone==2&&S.Move>=3?(S.Level?.54f:.64f):0.f;
}
constexpr float Tail(const FClock& S){return Late(S)+Travel(S)+.62f;}
constexpr float EchoTime(int Zone){return Zone==0?.88f:Zone==1?1.34f:.34f;}
constexpr float CastTime(const FClock& S)
{
    return (Return(S)?Tail(S)+EchoTime(S.Zone):Late(S)+Travel(S))+.31f;
}
constexpr float Power(const FClock& S)
{
    return (S.Move==4?22.f:S.Move==3?17.f:13.f)+S.Stage*1.35f;
}
constexpr float CutAge(const FClock& S){return S.Play==EPlay::Cast?S.Length-S.Left:0.f;}
inline int Tick(FClock& S,float Dt,bool Ready)
{
    const int E=S.Step(Dt,Ready);
    const float Carry=S.Length-S.Left;
    if(E==SummitDuel::Raise){
        S.Move=Plan(S.Zone,S.Stage,(S.Turn+7)%8);
        S.Turn%=6;
        S.Set(EPlay::Tell,Warning(S),Carry);
    }
    if(E==SummitDuel::Release)S.Set(EPlay::Cast,CastTime(S),Carry);
    if(E==SummitDuel::Reveal)S.Set(EPlay::Open,S.Level?1.35f:1.64f,Carry);
    return E;
}
struct V
{
    float X=0,Y=0;
    V operator+(V P)const{return {X+P.X,Y+P.Y};}
    V operator-(V P)const{return {X-P.X,Y-P.Y};}
    V operator*(float T)const{return {X*T,Y*T};}
    float Dot(V P)const{return X*P.X+Y*P.Y;}
    V Left()const{return {-Y,X};}
};
inline V Axis(float Degrees){return {std::cos(Degrees*Rad),std::sin(Degrees*Rad)};}
enum class EPath:unsigned char { Cable, Dive, Hand, Slash, Ghost };
struct FStroke
{
    EPath Path=EPath::Cable;
    int Port=0;
    V A{},D{};
    float Length=0,Width=0,Height=0,Start=0,Time=1;
    // Linear displacement or signed angle change of the clock hand.
    float Sweep=0;
    bool Live(float Age)const{return Age>=Start&&Age<=Start+Time;}
    float Local(float Age)const{return SummitDuel::Limit((Age-Start)/Time,0,1);}
    V First(float T)const{return Path==EPath::Cable?A+D.Left()*(T*Sweep):Path==EPath::Dive?A+D*(T*Sweep):A;}
    V Along(float T)const{
        if(Path!=EPath::Hand)return D;
        const auto Q=Axis(Sweep*T);
        return D*Q.X+D.Left()*Q.Y;
    }
    float Offset()const{return Path==EPath::Hand?157.f:0.f;}
    V Point(float T,float U,float W)const{return First(T)+Along(T)*(Offset()+Length*U)+Along(T).Left()*(Width*W);}
    bool Contains(V P,float Feet,float Before,float After)const{
        if(Feet< -69||Feet>Height||After<Start||Before>Start+Time)return false;
        if(Path==EPath::Hand)
        {
            // Exact angular interval test. A step can cross a narrow blade
            // without either endpoint ever touching the player.
            const V Q=P-A;
            const float R=std::sqrt(Q.Dot(Q));
            const float Inner=Offset(),Outer=Inner+Length;
            if(R<Inner||R>std::sqrt(Outer*Outer+Width*Width))return false;
            const float Angle=std::atan2(Q.Dot(D.Left()),Q.Dot(D))/Rad;
            const float Travelled=Sweep*Local(Before);
            const float Span=Sweep*(Local(After)-Local(Before));
            const float Nearest=SummitDuel::Delta(Angle,Travelled+.5f*Span);
            const float E=std::max(0.f,std::abs(Nearest)-.5f*std::abs(Span));
            if(E>90.f||R*std::sin(E*Rad)>Width||R*std::cos(E*Rad)<Inner)return false;
            // If the nearest radial line overshoots a squared-off blade tip,
            // test whether a more oblique line still reaches with its corner.
            const float Far=std::min(90.f,std::abs(Nearest)+.5f*std::abs(Span));
            return R*std::cos(Far*Rad)<=Outer;
        }
        const V Q=P-First(Local(Before));
        const float Slide=(Local(After)-Local(Before))*Sweep;
        const float MoveX=Path==EPath::Dive?Slide:0;
        const float MoveY=Path==EPath::Cable?Slide:0;
        return Q.Dot(D)>=std::min(0.f,MoveX)&&Q.Dot(D)<=Length+std::max(0.f,MoveX)&&
               Q.Dot(D.Left())>=std::min(0.f,MoveY)-Width&&Q.Dot(D.Left())<=std::max(0.f,MoveY)+Width;
    }
};
struct FPattern
{
    FStroke Lines[4]{};
    int Num=0;
    void Add(FStroke L){if(Num<4)Lines[Num++]=L;}
    int Contact(V P,float Feet,float Before,float After)const{
        for(int I=0;I<Num;++I)if(Lines[I].Contains(P,Feet,Before,After))return Lines[I].Port;
        return 0;
    }
};
inline FPattern Pattern(const FClock& S,float Range)
{
    FPattern P;
    const int Mask=S.Live()|S.Lit();
    if(!Mask)return P;
    const float R=SummitDuel::Limit(Range,0.f,Reach);
    const bool Major=S.Move==4;
    const float T=Travel(S),Reverse=((S.Stage+S.Turn)&1)?1.f:-1.f;
    for(int Port=1;Port<=2;++Port)if((Mask&Port)!=0)
    {
        const float Sign=Port==1?-1.f:1.f;
        if(S.Zone==0){
            // A step across the ground cable or an airborne escape. The
            // high dive is a moving pair of independently broken wing lanes.
            if(Major)P.Add({EPath::Dive,Port,{-R-185,Sign*164},{1,0},247,170,228,0,T,R+775});
            else P.Add({EPath::Cable,Port,{-848,Sign*392},{1,0},1696,62,76,0,T,-Sign*797});
            if(Return(S))P.Add({EPath::Cable,Port,{-880,-Sign*417},{1,0},1760,67,79,Tail(S),EchoTime(0),Sign*834});
        }else if(S.Zone==1){
            // The face of the dial is stamped a few paces towards the caster.
            // Keep its hub still while the two asymmetric hands turn.
            const V Hub={-445,0};
            const float Dir=S.Move<3?Sign:Reverse;
            const float A=Dir*(-39.f+(S.Move>=3&&Port==2?180.f:0.f));
            const float Arc=Dir*(Major?228.f:S.Move==3?155.f:126.f);
            P.Add({EPath::Hand,Port,Hub,Axis(A),742,80,Major?206.f:77.f,0,T,Arc});
            if(Return(S))P.Add({EPath::Hand,Port,Hub,Axis(A+Arc),742,75,76,Tail(S),EchoTime(1),-Dir*137.f});
        }else{
            const V U=Axis(Sign*(Major?44.f:25.f));
            P.Add({EPath::Slash,Port,U*(-872.f),U,1744,Major?147.f:123.f,224,
                Port==1?0.f:Late(S),T,0});
        }
    }
    if(S.Zone==2&&Return(S)){
        // One remaining hand can still conjure the echo. Both cut cancels it.
        const int Port=(Mask&1)?1:2;
        P.Add({EPath::Ghost,Port,{0,-938},{0,1},1876,154,77,Tail(S),EchoTime(2),0});
    }
    return P;
}
}
