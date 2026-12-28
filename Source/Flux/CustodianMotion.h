#pragma once
#include "CustodianDuel.h"
#include "SummitAct.h"

// A shared 32-slot convention keeps the live damage sockets, material masks
// and off-line Blender motion samples in lockstep. All transforms are local cm.
namespace CustodianRig
{
using namespace SummitAct;
using SummitDuel::FClock;
using SummitDuel::EPlay;
constexpr int Count(int Kind){return Kind>=33&&Kind<=35?32:0;}
struct FKinetics
{
    float T=0,Stride=0,Breath=0,Open=0,Shift=0,Hit=0,Dive=0,After=0,Power=0;
    float Draw[2]{},Snap[2]{},Broken[2]{};
};
inline FKinetics Read(const FState& I,const FPose& P,const FClock& S)
{
    FKinetics A;
    const bool Hit=S.Play==EPlay::Cast;
    const float Age=Custodian::CutAge(S);
    A.T=I.Age;A.Breath=Wave(I.Age*2.38f);
    A.Stride=Bound(I.Stride);
    A.Shift=S.Play==EPlay::Shift?Wave(S.U()*Half):0.f;
    A.Open=I.Open>0?.84f+.16f*P.Drive.Guard:.8f*P.Drive.Guard;
    A.Hit=P.Drive.Hit;A.Power=float(I.Phase);
    A.Dive=Hit?Wave(Half*Ease(Age/(S.Zone==0?1.12f:S.Zone==2?.74f:2.18f))):0.f;
    A.After=Hit&&Custodian::Return(S)?Wave(Half*Ease((Age-Custodian::Tail(S)+.6f)/1.14f)):0.f;
    for(int K=0;K<2;++K){
        const int Port=1<<K;
        const bool Used=(S.Live()&Port)!=0;
        const float Wind=Ease(S.U());
        const float Delay=K?Custodian::Late(S):0.f;
        // On a cut the tension bleeds out through the existing damper instead
        // of snapping a charged wing, arm or blade back to its rest frame.
        A.Draw[K]=(S.Lit()&Port)?Wind:Used?1-Ease((Age-Delay)/.28f):Ease(P.Drive.Lock[K]);
        A.Snap[K]=Used?Ease((Age-Delay)/.155f)*(1-Ease((Age-Delay-.17f)/.51f)):0;
        A.Broken[K]=P.Drive.Sag[K];
        if(Used&&A.After>0)A.Snap[K]=std::max(A.Snap[K],A.After);
    }
    return A;
}
inline void Stride(const FState& I,FPose& O,const FKinetics& A,int K,V Hip,float Width,float Height,float Scale)
{
    const float S=K?1.f:-1.f;
    const float Phase=I.Step*.72f+Half*float(K);
    const float Raise=std::max(0.f,Wave(Phase));
    const float Travel=std::cos(Phase)*A.Stride*37;
    const float L=Raise*Raise*21*A.Stride;
    const int N=19+K*10;
    const V Heel={S*19+Travel,Width*S,Height+L};
    const V Knee=Hip+(Heel-Hip)*.48f+V{34+L+20*A.Shift,11*S,7};
    O.J[N]=Span(Hip,Knee,70);
    O.J[N+1]=Span(Knee,Heel,75);
    O.J[N+2]=Scaled(Heel,0,S*9,0,Scale);
}
inline void Condor(const FState& I,FPose& O,const FKinetics& A)
{
    const float Cruise=Wave(3.69f*A.T);
    const float Sailing=Wave(A.T*2.91f+1.2f);
    const float Bank=4.2f*Sailing+7*(A.Draw[0]-A.Draw[1]);
    const float Duck=A.Dive*85+A.Open*27+16*A.Hit;
    const V Body={0,0,292+Cruise*14-Duck+51*A.Shift};
    const V Heart=Body+V{93,0,-21};
    O.J[0]={Body,-2-11*A.Dive+4*A.Shift,0,Bank};
    Emit(O,0,Heart,I.Aim*.38f,0,A.T*42,42);
    O.J[8]={Body+V{-42,0,36},1,0,22*A.T};
    const V Head=Body+V{53+25*A.Dive,0,57-10*A.Open+7*Sailing};
    O.J[9]={Head,I.Aim*.52f+6-15*A.Open-8*A.Hit,5*Sailing,Bank*.24f};
    O.J[10]={Head+V{24,0,-10},-8-35*A.Dive-18*A.Shift+I.Aim*.27f,4*Sailing,0};
    O.J[11]={Body+V{-72,0,-22},-21+12*Sailing+35*A.Dive,180+Bank,-Bank};
    O.Bodies=3;
    O.Body[0]={Body,92};O.Body[1]={Head,59};O.Body[2]={Body+V{-87,0,-11},57};
    for(int K=0;K<2;++K){
        const float S=K?1.f:-1.f,W=A.Draw[K],Q=A.Snap[K],Drop=A.Broken[K];
        const int N=12+K*10;
        const V Joint=Body+V{0,63*S,14};
        const V Spool=Body+V{95+38*Q-11*W,(154+15*W-12*Q)*S,17+28*W-26*Drop-18*Q+12*S*Cruise};
        Emit(O,K+1,Spool,I.Aim*.68f-15*Q,-S*(7.f+6*W),S*(A.T*78+115*W),48);
        O.J[K+6]={Spool,I.Aim*.53f,-S*5,S*(111*Q-58*A.T-139*W)};
        O.J[K+4]={Heart+V{46-45*A.Open,S*(12+57*A.Open),-8*A.Open},-11*A.Open,
            S*(14+49*A.Open),-S*(3+17*A.Open)};
        const V Wrist=Body+V{-27+54*Q,(178+9*A.Shift)*S,
            67+Cruise*21+64*W-45*Q-38*Drop+18*Bank*S/7};
        O.J[N]=Span(Joint,Wrist,130);
        O.J[N+1]=Span(Wrist,Spool,125);
        for(int J=0;J<3;++J){
            const float F=float(J);
            const float Attack=(49-5*F)*W-(19-5*F)*Q-5*A.Hit;
            const float Sweep=4+F*19+18*A.Dive-16*W+5*Drop;
            const float Flap=12+(15-8*W)*Wave(A.T*3.69f-.27f*F)+Attack+S*Bank-12*F+13*A.Shift-7*Drop;
            O.J[N+2+J]={Wrist+V{-F*8,0,3-F*6},Flap,S*(90+Sweep),S*(3+18*Q-14*W-5*F)};
        }
        const auto Tip=O.J[N+2].P+O.J[N+2].Forward()*167;
        O.J[N+5]=Span(Spool,Tip,220);
        O.J[N+6]=Span(Joint,Tip,288);
        const V Hip=Body+V{-24,43*S,-50};
        const V Heel=Hip+V{-38+73*A.Dive,(21+12*A.Dive)*S,-67-17*A.Open};
        const V Foot=Heel+V{39+33*A.Dive,12*S,-41+38*A.Dive};
        O.J[N+7]=Span(Hip,Heel,82);
        O.J[N+8]=Span(Heel,Foot,58);
        O.J[N+9]={Foot,-30+29*A.Dive,9*S,S*7};
    }
}
inline void Gnomon(const FState& I,FPose& O,const FKinetics& A,const FClock& S)
{
    const float Slam=std::max(A.Snap[0],A.Snap[1]);
    const float Lower=24*A.Shift+11*A.Open+13*A.Hit+11*Slam;
    const V Body={0,0,313-Lower+4*A.Breath};
    O.J[0]={Body,-2*Slam,2*A.Breath,3*(A.Draw[1]-A.Draw[0])};
    const V Heart=Body+V{114,0,15};
    Emit(O,0,Heart,I.Aim*.4f,0,-A.T*37,45);
    const V Head=Body+V{0,0,119+8*Wave(A.T*1.72f)};
    O.J[8]={Head,0,0,-A.T*(19+7*A.Power)};
    O.J[9]={Head,5+I.Aim*.39f,5*A.Breath,0};
    const V Glass=Body+V{0,0,-126+Lower*.52f};
    const float Flip=180*float(I.Phase)-180*float(S.Play==EPlay::Shift)*(1-Ease(S.U()));
    O.J[10]={Glass,0,0,Flip+4*A.Breath};
    O.J[11]={Glass,0,A.T*21,0};
    O.Bodies=2;O.Body[0]={Body+V{9,0,49},125};O.Body[1]={Glass+V{0,0,-28},106};
    for(int K=0;K<2;++K){
        const int N=12+K*10;
        const float Sign=K?1.f:-1.f,W=A.Draw[K],Q=A.Snap[K],Drop=A.Broken[K];
        const float Swing=Wave(A.T*1.56f+K*Half);
        O.J[4+K]={Heart+V{49-41*A.Open,Sign*(13+62*A.Open),0},0,Sign*(9+54*A.Open),Sign*(8+32*A.Open)};
        const V Port=Body+V{134-22*W+45*Q,Sign*(161+21*W-18*Q),-37+17*Swing+23*W-38*Drop-24*Q};
        Emit(O,K+1,Port,I.Aim*.58f,-8*Sign,Sign*(A.T*37+122*Q),43);
        O.J[6+K]={Port,I.Aim*.48f,-Sign*7,-Sign*(A.T*48+89*W)};
        const V Shoulder=Body+V{0,89*Sign,52};
        const V Elbow=Body+V{-20+68*Q,Sign*(182+14*Swing),39+57*W-30*Q};
        const V Fist=Body+V{22+154*Q-32*W,Sign*(242-18*W+13*Q),85+65*W+7*Swing-97*Q-36*Drop};
        O.J[N]=Span(Shoulder,Elbow,97);
        O.J[N+1]=Span(Elbow,Fist,100);
        O.J[N+2]={Fist,23+33*W-42*Q,Sign*21,Sign*13};
        const bool Live=(S.Live()&(1<<K))!=0;
        const float Time=Custodian::CutAge(S);
        const float Stroke=Live?(1-Ease((Time-Custodian::Travel(S))/.29f))*Ease(Time/.45f):0.f;
        const float Traverse=Ease(Time/Custodian::Travel(S));
        O.J[N+3]={Fist,39+31*W-62*Q-18*Stroke,
            Sign*(57-26*W-19*Q+Stroke*(98*Traverse-78)),Sign*(Swing*16+44*Q+Stroke*144)};
        const V LowerElbow=Body+V{11,137*Sign,-131+28*W+16*Swing};
        O.J[N+4]=Span(Body+V{-11,81*Sign,-51},LowerElbow,110);
        O.J[N+5]=Span(LowerElbow,Port,145);
        O.J[N+6]={LowerElbow,0,Sign*28,Sign*A.T*41};
        Stride(I,O,A,K,{0,54*Sign,125-Lower*.36f},84,24,1.2f);
    }
}
inline void Raincut(const FState& I,FPose& O,const FKinetics& A)
{
    const float Dash=A.Dive*39+16*A.Shift;
    const float Twist=22*(A.Snap[1]-A.Snap[0])+14*(A.Draw[0]-A.Draw[1]);
    const V Body={Dash,0,203-Dash*.83f-12*A.Hit+3*A.Breath-16*A.Open};
    O.J[0]={Body,-Dash*.28f,Twist,-Twist*.28f};
    const V Heart=Body+V{72,0,14};
    Emit(O,0,Heart,I.Aim*.67f,0,A.T*18,40);
    const V Head=Body+V{19+13*A.Dive,0,77+4*A.Breath};
    O.J[8]={Body+V{-52,0,38},0,0,A.T*26};
    O.J[9]={Head,I.Aim*.74f-12*A.Open,4*A.Breath,3*Twist/13};
    O.J[10]={Head+V{2,0,16},-5+I.Aim*.56f+8*A.Shift,3*A.Breath+Twist*.28f,4*Wave(A.T*1.42f)};
    O.J[11]={Head+V{-24,0,-18},-12+7*A.Breath+14*A.Dive,180+21*Wave(A.T*1.83f),Twist};
    O.Bodies=2;O.Body[0]={Body+V{0,0,32},81};O.Body[1]={Body+V{-8,0,-75},65};
    for(int K=0;K<2;++K){
        const int N=12+10*K;
        const float S=K?1.f:-1.f,W=A.Draw[K],Q=A.Snap[K],Drop=A.Broken[K];
        const float Flutter=Wave(A.T*4.17f+S);
        O.J[4+K]={Heart+V{45-42*A.Open,S*(13+51*A.Open),-12*A.Open},-20*A.Open,
            S*(11+42*A.Open),S*(3+24*A.Open)};
        const V Shoulder=Body+V{-S*Twist,54*S,25};
        const V Elbow=Body+V{-4+42*Q-32*W,(100+22*W+5*Flutter)*S,-31-8*Drop};
        const V Hand=Body+V{61+51*Q-37*W,S*(125+25*W-19*Q),-21+42*W+13*Flutter-18*Q-25*Drop};
        const V Port=Hand+V{24,0,0};
        Emit(O,K+1,Port,I.Aim*.57f,-7*S,S*(13*Flutter+48*Q),32);
        O.J[K+6]={Port,0,-S*12,S*(A.T*68-94*Q)};
        O.J[N]=Span(Shoulder,Elbow,74);
        O.J[N+1]=Span(Elbow,Hand,78);
        O.J[N+2]={Hand,0,S*14,S*24};
        const float Angle=-11+87*W-11*Q+6*Flutter-5*A.Hit;
        const float Heading=S*(65+47*W-74*Q);
        const V Guard=Hand+V{0,S*24,-5};
        O.J[N+3]={Guard,Angle,Heading,S*(7+38*Q)};
        O.J[N+4]={Guard,Angle+14*Q,Heading+S*(2+26*Q),S*8,1,.07f+.85f*Q,.23f+.75f*Q};
        O.J[N+5]={Shoulder,6+13*W-7*Q,S*78,19*S};
        O.J[N+6]={Body+V{-13,S*46,-48},-59+22*A.Dive+12*Flutter,S*(123-15*W),13*S};
        Stride(I,O,A,K,Body+V{-13,31*S,-55},53,20,1);
    }
}
// Gold always means cuttable. An idle Gnomon uses the deep blue
// of the celestial iris so it never resembles a charging shield.
inline FLight Lamp(const FState& I,const FPose& O,int N)
{
    auto L=SummitAct::Signal(I,O,N);
    if(L.Tone==0){
        const V Rest=I.Kind==33?V{.11f,.69f,.62f}:I.Kind==34?V{.18f,.18f,.84f}:V{.43f,.18f,.80f};
        L.Color=Rest*(.1f*L.Level);
    }
    if(L.Tone==1)L.Color=V{.58f,1,.96f}*(.1f*L.Level);
    if(L.Tone==4)L.Color=V{1,.41f,.02f}*(.1f*L.Level);
    if(L.Tone==5)L.Color=V{1,.78f,.11f}*(.1f*L.Level);
    return L;
}
inline bool Shadow(int Kind,int N)
{
    if(N<12)return N==0||N==9||N==10||N==11;
    const int J=(N-12)%10;
    if(Kind==33)return J==0||J==1||J==2||J==4||J==8||J==9;
    if(Kind==34)return J==0||J==1||J==4||J==5||J>=7;
    return J==1||J==3||J==5||J==6||J>=7;
}
inline void Move(const FState& I,FPose& O,float Dt,const FClock& S)
{
    O.Drive.Advance(I,Dt);
    const auto A=Read(I,O,S);
    if(I.Kind==33)Condor(I,O,A);
    else if(I.Kind==34)Gnomon(I,O,A,S);
    else if(I.Kind==35)Raincut(I,O,A);
    else O.Bodies=0;
}
}
