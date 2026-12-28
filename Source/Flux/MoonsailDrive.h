#pragma once
#include <cmath>

// Local +X forward, +Y right, +Z up. Pure pose shared with the art sampler.
namespace MoonsailDrive
{
constexpr int Count=29;
constexpr int Eyes=6;
constexpr float Pi=3.14159265359f,Rad=Pi/180.f;
constexpr int Lamp(int J)
{
    return J==1?0:J==17?1:J==18?2:(J>=9&&J<=12)?3+((J-9)&1):J==7?5:-1;
}
constexpr float Radius(int J)
{
    constexpr float R[]={37,34,34,77,40,35};
    return J>=0&&J<Eyes?R[J]:0;
}
struct V
{
    float X=0,Y=0,Z=0;
    V operator+(V B) const{return {X+B.X,Y+B.Y,Z+B.Z};}
    V operator-(V B) const{return {X-B.X,Y-B.Y,Z-B.Z};}
    V operator*(float M) const{return {M*X,M*Y,M*Z};}
    float Len() const{return std::sqrt(X*X+Y*Y+Z*Z);}
};
struct Joint
{
    V At{};
    float Pitch=0,Yaw=0,Roll=0,SX=1;
    V Place(float X,float Y=0,float Z=0) const
    {
        const float P=Pitch*Rad,H=Yaw*Rad,B=Roll*Rad;
        const float J=Y*std::cos(B)+Z*std::sin(B),K=Z*std::cos(B)-Y*std::sin(B);
        const float I=X*SX*std::cos(P)-K*std::sin(P);
        return At+V{I*std::cos(H)-J*std::sin(H),I*std::sin(H)+J*std::cos(H),K*std::cos(P)+X*SX*std::sin(P)};
    }
    V Tip(float X)const{return Place(X);}
};
inline Joint Aim(V A,V B,float Length,float Bank=0)
{
    const auto D=B-A;
    return {A,std::atan2(D.Z,std::sqrt(D.X*D.X+D.Y*D.Y))/Rad,
        std::atan2(D.Y,D.X)/Rad,Bank,D.Len()/Length};
}
inline float Sat(float N){return N<0?0:N>1?1:N;}
inline float Ease(float N){N=Sat(N);return N*N*(3-2*N);}
inline float Rise(float X,float A,float B){return Ease((X-A)/(B-A));}
inline float Sin(float X){return std::sin(X);}
inline float Mix(float A,float B,float T){return A+(B-A)*T;}
struct Motion
{
    float Clock=0,Forward=0,Slip=0,Hurt=0,Entry=1,Fall=0;
    float Banners=-1;
    float Raise=0,Strike=0,Stagger=0;
    int Phase=0,Action=0,Target=-1,Broken=0;
};
struct Frame
{
    Joint Part[Count]{};
    V Center[Eyes]{},Port[2]{};
    float Level[6]{};
};
inline void Solve(Frame& F,const Motion& M)
{
    const float T=M.Clock;
    const float Phase=M.Banners<0?(M.Phase>=2?1.f:M.Phase==1?.5f:0.f):Sat(M.Banners);
    const float Arrival=1-Rise(M.Entry,.02f,.81f);
    const float Loss=Rise(M.Fall,.04f,.89f);
    const float Sleep=Sat(Loss+Arrival);
    const float Alive=1-Sleep;
    const float Hit=Sin(Pi*Sat(M.Hurt))*Sat(M.Hurt);
    const float Broken=Rise(M.Stagger,.005f,.24f)*(1-Rise(M.Stagger,.91f,1.f));
    const float After=1-Sat(M.Strike);
    // Load arrives ahead of aim. The cast uncoils from the same locked pose.
    const float Load=(Rise(M.Raise,.03f,.79f)+1-Rise(After,0,.58f))*(1-Broken)*Alive;
    const float Charge=Sat(Load);
    const float Lock=Sat(Rise(M.Raise,.55f,.94f)+1-Rise(After,0,.31f))*(1-Broken)*Alive;
    const float Shot=Rise(After,.02f,.21f)*(1-Rise(After,.21f,.92f))*Alive;
    const float Kick=Sin(Pi*After)*Sat(M.Strike)*Alive;
    const float Arc=M.Action==1?Charge:0;
    const float Rain=M.Action==2?Charge:0;
    const float Beam=M.Action==3?Charge:0;
    const float Breath=Sin(2.12f*T);
    const float Flight=Sin(3.12f*T);
    const float Flap=(1-.74f*Charge)*(1-Broken)*Alive;
    const float Tremor=Sin(T*23.f)*Lock;
    const float Wave=Sin(Pi*Sat(M.Fall));
    const float Blink=Sin(Pi*Rise(M.Fall,.03f,.5f));
    const float Bank=(6.9f*M.Slip+3.8f*Breath)*Flap+7.4f*Shot+13*Wave;
    const float Pitch=(-6*M.Forward+3.8f*Flight)*Flap+2*Rain-6*Arc-4*Beam+7*Shot+5*Hit-9*Broken-9*Sleep;
    const float Dive=Sin(Pi*Rise(M.Entry,.36f,.96f))*13-84*Sleep;
    auto* A=F.Part;
    const V E={63,0,220+Dive};
    const V C={-9-7*Shot-3*Hit,0,E.Z+(8*Breath-5*M.Forward)*Flap+7*Rain-5*Beam-14*Broken};
    A[0]={C,Pitch,0,Bank};
    F.Center[0]=E;
    F.Center[3]=C+V{-5,0,-9};
    A[1]={E,0,0,std::fmod(T*19,360.f)+72*Lock+71*Shot-32*Broken+117*Loss};
    A[2]={E+V{-16,0,0},0,0,std::fmod(-T*11,360.f)-159*Charge+32*Kick+18*Broken+180*Loss};
    const float Nod=Broken+Sleep;
    const V N=A[0].Place(-5,0,48);
    const V H=C+V{-67-7*Load,5*Breath*Flap-5*Bank*.21f,125+4*Flight*Flap-18*Nod};
    const V Face=C+V{21+8*Arc-16*Kick+16*Nod,6*Flight*Flap-Bank*1.15f,165+10*Rain-6*Beam+6*Breath*Flap-21*Nod};
    A[3]=Aim(N,H,86,Bank*.6f);
    A[4]=Aim(H,Face,72,-Bank*.35f);
    const float Gaze=-14+5.5f*Breath*Flap+13*Rain-5*Charge-10*Nod+16*Kick+7*Hit;
    const float Track=(Sin(T*1.73f)*18-8)*Flap+M.Slip*7+26*Wave+17*Broken+13*Sleep;
    A[5]={Face,Gaze,Track,-Bank*.37f};
    A[6]={A[5].Place(15,0,-9),Gaze-4*Arc-8*Beam-11*Shot+2*Flight*Flap,Track,-Bank*.37f};
    F.Center[4]=Face+V{8,0,0};
    F.Center[5]=H;
    // A crown turns behind the throat. Its marker sweeps onto a new bearing
    // on charge. It pitches back on collapse instead of crossing the iris.
    const V Zenith=C+V{-166,0,116+3*Breath-18*Sleep};
    const V Bracket=A[0].Place(-164,0,127)-Zenith;
    A[7]={Zenith+V{Bracket.X*.28f,Bracket.Y*.33f,Bracket.Z*.36f},-4-9*Loss+4*Rain,0,
        std::fmod(-T*16,360.f)-68*Charge-52*Kick-200*Loss};
    A[8]={A[0].Place(-65,0,-38),26+6*Flight*Flap+13*Charge-12*Broken-18*Sleep,0,Bank*-1.3f};
    const float Fade=1-Rise(M.Fall,.12f,.82f);
    F.Level[0]=(.9f+.12f*Breath+1.52f*Beam+1.62f*Shot+.9f*Hit+1.55f*Broken+.39f*Blink)*Fade;
    F.Level[5]=(.28f+.29f*Phase+.15f*Flight+1.17f*Rain+.32f*Beam+.33f*Shot+Blink)*Fade;
    for(int J=0;J<2;++J)
    {
        const float S=J==0?-1.f:1.f;
        const bool Hot=M.Target==J+1;
        const bool Disabled=M.Broken==(J+1);
        const float Focus=Hot?Charge:0.f;
        const float Fire=Hot||M.Action==2?Shot:Shot*.23f;
        const float Loose=Broken*(Disabled?1.f:.45f);
        // The forepanel pulls the radial bone up, then the longer tips unfold.
        const float Wrist=Sin(T*3.12f-1.06f+S*.23f);
        const float Lift=Rise(M.Entry,.21f,.91f);
        const float Trumpet=Sin(Pi*Rise(M.Entry,.15f,.92f));
        const float Drop=Rise(M.Fall,.12f,.79f);
        const float Before=Rise(M.Fall,J?.25f:.09f,J?.79f:.64f);
        const float Hinge=17+15*Flight*Flap+6*Phase-1.1f*S*Bank+19*Focus+8*Rain+27*Beam-21*Fire
            -28*Loose+23*Trumpet-31*Before+11*S*Wave;
        const float Curl=-9+21*Wrist*Flap-.84f*S*Bank+47*Focus+34*Rain+21*Beam
            -25*Fire-27*Loose+26*Trumpet+26*Drop-12*S*Wave;
        const V Shoulder=C+V{-60,S*52,35+5*Breath*Flap};
        A[9+J]={Shoulder,0,S*(9-5*Beam+21*(1-Lift)+27*Before),-S*Hinge};
        const V Elbow=A[9+J].Place(-8,S*116,0);
        A[11+J]={Elbow,-6*Wrist*Flap,S*(14-9*Beam+22*(1-Lift)+20*Drop),-S*Curl};
        const float Instrument=(M.Action==2?Rain:Focus);
        const float Angle=Mix(-21+3*Flight, J==0?39.f:30.f,Rain)+17*Focus*(1-Rain)+8*Fire
            -8*Beam-27*Loose-4*Sleep+Tremor*.77f;
        const float Yaw=S*(11+3*Breath*Flap-9*Instrument+9*Loose);
        const V Root=C+V{24,S*(112+4*Phase+7*Instrument+4*Loose),9+4*Flight*Flap+6*Instrument-5*Loose};
        A[13+J]=Aim(A[0].Place(-4,S*42,12),Root,75,3*Flight);
        A[15+J]={Root,Angle,Yaw,S*(9*Flight*Flap+15*Focus)};
        const float Tube=(J==0?59.f:50.f)+11*Instrument-17*Fire;
        const V Sight=A[15+J].Tip(Tube);
        A[17+J]={Sight,Angle,Yaw,S*(std::fmod(T*(J==0?13.f:-21.f),360.f)+113*Instrument+85*Fire-37*Loose)};
        F.Center[1+J]=Sight;
        F.Port[J]=A[17+J].Tip(22.f);
        F.Level[1+J]=(.31f+1.04f*Instrument+1.33f*Focus+.39f*Lock+1.91f*Fire+.21f*Tremor)
            *(1-.95f*Loose)*Fade;
        F.Level[3+J]=(.08f+.12f*Phase+.79f*Instrument+.65f*Focus+.16f*Lock+.4f*Fire)
            *(1-Loose)*Fade;
        // Two flamecloth pennants unroll in stages from the wing spools.
        const float Silk=Sin(T*3.2f+S*1.4f);
        const auto Spool=A[9+J].Place(-43,S*67,-19);
        const float Length=.23f+Phase*.77f;
        A[27+J]={Spool,-51+9*Silk*Flap-12*Charge+18*Fire,S*(107+5*Breath+10*Shot),
            S*(17+12*Silk),Length*(1-.65f*Sleep-.36f*Loose)};
        // Bent stilts tuck up in flight and reach toward the floor on entry.
        const float Float=Sin(T*2.21f+S*.6f)*Flap;
        const V Thigh=A[0].Place(-13,S*34,-51);
        const V Knee=V{C.X+19+13*Float-32*Sleep,S*(43+5*Float),Mix(124+12*Float+10*Charge-7*Fire,64,Sleep)};
        const V Ankle=V{C.X-43-21*M.Forward-14*Float+41*Fire+99*Sleep,S*(56+4*Float),Mix(71+10*Float+12*Charge+9*Fire,27,Sleep)};
        A[19+J]=Aim(Thigh,Knee,76,S*4);
        A[21+J]=Aim(Knee,Ankle,82,-S*5);
        A[23+J]={Ankle,-7-5*Charge+5*Float+10*Sleep,S*(11+8*Float),S*4*Float};
        A[25+J]={A[23+J].Place(13,0,-1),-13+7*Float+12*Sleep-11*Fire,S*(12+6*Float),0};
    }
}
}
