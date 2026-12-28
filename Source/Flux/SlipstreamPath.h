#pragma once
#include <cmath>
#include <cstdint>

// Pure flight geometry in centimetres. The same functions drive the world,
// offscreen controller trials and the native layout/momentum simulations.
namespace Slipstream
{
constexpr int MaxRings=5,Segments=14;
constexpr double MinRange=650.,MaxRange=2180.,Overrun=274.,Height=667.,Edge=9160.;
constexpr float Recharge=3.5f,CastLimit=.94f;
constexpr double BlueFrom=.245,BlueUntil=.725,Decouple=.895;
struct V
{
    double X=0,Y=0,Z=0;
    V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    V operator*(double Scale)const{return {X*Scale,Y*Scale,Z*Scale};}
    double Dot(V B)const{return X*B.X+Y*B.Y+Z*B.Z;}
    double Length()const{return std::sqrt(Dot(*this));}
    double Flat()const{return std::sqrt(X*X+Y*Y);}
    bool Inside()const{return std::abs(X)<Edge&&std::abs(Y)<Edge;}
};
constexpr double Limit(double A,double Lo,double Hi){return A<Lo?Lo:A>Hi?Hi:A;}
constexpr double Blend(double A,double B,double T){return A+(B-A)*T;}
constexpr double Ease(double T){return T*T*(3.-2.*T);}
constexpr bool Blue(double Phase){return Phase>=BlueFrom&&Phase<=BlueUntil;}
constexpr double Window(bool Assisted){return Assisted?.9636304532:.9945218954;} // 15.5 or 6 degrees
constexpr bool Range(double Distance){return Distance>=MinRange&&Distance<=MaxRange;}
constexpr bool CanCast(bool Armed,bool Released,float SinceJump,double Z,double SpeedZ)
{
    return Armed&&Released&&SinceJump<=CastLimit&&Z>=128.&&Z<=371.&&SpeedZ>=-411.&&SpeedZ<=565.;
}
struct FArc
{
    V From,Along,Side;
    double Length=0,Duration=1,Throw=0;
    bool Make(V Start,V Ring,V Momentum={})
    {
        const V D{Ring.X-Start.X,Ring.Y-Start.Y,0};
        const double RangeXY=D.Flat();
        if(!Range(RangeXY)||!Start.Inside()||Start.Z<125||Start.Z>374)return false;
        From=Start;Along=D*(1./RangeXY);Side={-Along.Y,Along.X,0};
        Length=RangeXY+Overrun;
        const double Carry=Limit(Momentum.Dot(Along)/1100.,0.,1.);
        Duration=Limit((.48+Length/2500.)*(1.-.084*Carry),.92,1.51);
        Throw=430.-(From.Z+119.)*.5;
        return At(1.).Inside();
    }
    V At(double T,double Lane=0)const
    {
        const double U=.70*T+.30*Ease(T);
        V P=From+Along*(Length*U)+Side*(Lane*Ease(T));
        P.Z=Blend(From.Z,119.,T)+4.*Throw*T*(1.-T);
        return P;
    }
    double Position(V P)const
    {
        // Actual along-track motion is authoritative, including when PhysFalling
        // integrates a command with the next frame's different delta. Invert
        // the strictly increasing curve with four bounded Newton iterations.
        const double Goal=Limit((P-From).Dot(Along)/Length,0.,1.);
        double T=Goal;
        for(int I=0;I<4;++I)T=Limit(T-(.70*T+.30*Ease(T)-Goal)/(.70+1.8*T*(1.-T)),0.,1.);
        return T;
    }
    double Steer(double Lane,double Input,double Dt)const
    {
        // A bounded approach prevents a stick reversal moving the path under
        // the pawn. Only gestures are smoothed. Aim remains fully manual.
        return Lane+Limit(Limit(Input,-1.,1.)*230.-Lane,-435.*Dt,435.*Dt);
    }
};

struct FJourney
{
    int Ticket=0,Claimed=0;
    float Cooldown=0,JumpAge=0;
    bool Armed=false,Released=false;
    void Jump(){Armed=true;Released=false;JumpAge=0;}
    void Tick(float Dt,bool Held,bool Riding=false)
    {
        Cooldown=Cooldown>Dt?Cooldown-Dt:0;
        if(Armed)
        {
            JumpAge+=Dt;
            if(!Held)Released=true;
            if(JumpAge>(Riding?1.24f:CastLimit))Armed=false;
        }
    }
    void Catch(){Armed=false;Cooldown=Recharge;++Ticket;}
    bool Claim(int Stamp)
    {
        if(Stamp<=0||Stamp!=Ticket||Claimed==Stamp)return false;
        Claimed=Stamp;return true;
    }
};

struct FSite
{
    V Ring,RunUp;
};
struct FLayout
{
    FSite Points[MaxRings]{};
    int Count=0,Probes=0;
    // The approach at the start of a district is deliberately repeatable.
    // Additional bearings are a seeded permutation, with no campaign RNG calls.
    template<class Award>
    void Build(uint32_t Seed,Award Accept,const FSite* Priority=nullptr,int PriorCount=0)
    {
        Count=Probes=0;
        auto Place=[&](V At,V Face,double RangeXY)
        {
            At.Z=Height;
            V Run=At-Face*RangeXY;Run.Z=176.;
            FArc Trial;
            if(!Trial.Make(Run,At))return false;
            for(int I=0;I<Count;++I)if((Points[I].Ring-At).Flat()<3220.)return false;
            ++Probes;
            if(!Accept(At,Trial))return false;
            Points[Count++]={At,Run};return true;
        };
        if(!Place({1536.,0.,0.},{1.,0.,0.},1536.))
            Place({1248.,0.,0.},{1.,0.,0.},1248.);
        // Two optional launch lanes reserve their far rings. Each is
        // tested through the same walkability, height and collision probes.
        for(int I=0;Priority&&I<PriorCount&&Count<MaxRings;++I)
        {
            const auto& Site=Priority[I];
            V D=Site.Ring-Site.RunUp;D.Z=0.;
            const double L=D.Flat();
            if(Range(L))Place(Site.Ring,D*(1./L),L);
        }
        const int Base=int((Seed*196314165u+907633515u)%289u);
        for(int I=0;I<289&&Count<MaxRings&&Probes<248;++I)
        {
            const int N=(Base+I*137)%289;
            const V C{1024.*(N%17-8),1024.*(N/17-8),0};
            if(C.Flat()<2940.)continue;
            const int Side=(I+int(Seed&3u))%4;
            for(int Turn=0;Turn<2&&Probes<248;++Turn)
            {
                const int K=(Side+Turn)%4;
                const V D{K==0?1.:K==2?-1.:0.,K==1?1.:K==3?-1.:0.,0};
                if(Place(C,D,1376.))break;
            }
        }
    }
};
}
