#pragma once
#include "SaltVowRules.h"

// Shared centimeter-space rig for Blender and in-game combat. Each foot has
// a flat supporting half stride and a shortened, raised returning stride.
namespace SaltVow
{
inline constexpr int PartCount=22;
inline constexpr const char* Mesh[PartCount]={
    "oyster","mask","belt","shell","shell","port","starboard","fin","fin","sash",
    "thigh","thigh","shin","shin","boot","boot","upper","upper","vambrace","vambrace","fist","fist"
};
inline constexpr double Radians=Pi/180.;
inline constexpr double Clip(double Value,double Lo=0.,double Hi=1.)
{return Value<Lo?Lo:Value>Hi?Hi:Value;}
inline constexpr double Rise(double T)
{T=Clip(T);return T*T*(3.-2.*T);}
struct FJoint
{
    double X=0.,Y=0.,Z=0.,Pitch=0.,Yaw=0.,Roll=0.;
    FJoint Down(double Length)const
    {
        const double A=Pitch*Radians,B=Yaw*Radians,C=Roll*Radians;
        const double Dx=std::cos(C)*std::sin(A),Dy=-std::sin(C);
        return {X+Length*(Dx*std::cos(B)-Dy*std::sin(B)),
                Y+Length*(Dy*std::cos(B)+Dx*std::sin(B)),Z-Length*std::cos(A)*std::cos(C)};
    }
};
struct FPoses
{
    FJoint Bone[PartCount];
};
struct FFrame
{
    int Id=Lancer;
    double Seconds=0.,Stride=0.,Moving=0.,Wind=0.,Release=0.,Exposed=0.,Hit=0.;
    bool Calm=false;
};
inline FPoses Pose(const FFrame& In)
{
    const int K=Index(In.Id);
    const double T=In.Seconds,Step=In.Stride;
    const double Wind=Clip(In.Wind),Drive=Clip(In.Release);
    const double Limp=Rise(Clip(In.Exposed*2.7)),Hurt=Clip(In.Hit);
    const double Walk=Clip(In.Moving)*(1.-.9*Wind)*(1.-.64*Limp);
    const double Breathe=(In.Calm?.18:1.)*std::sin(T*2.96+.64*K);
    // Release runs from 1 back to 0. Reopen the guard only after the strike.
    const double Cock=Rise(Wind/.79)*(.91+.09*Rise((Wind-.79)/.21))+Rise((Drive-.62)/.38);
    const double Throw=Rise((1.-Drive)*3.2)*Rise(Drive*2.35);
    const double Lean=Throw*(K==0?24.:K==1?12.:K==2?7.:15.);
    const double Weight=Walk*std::sin(Step*2.);
    const double Hips=98.+2.2*Weight-8.*Cock-5.*Throw-12.*Limp-3.*Hurt;
    const double Turn=Walk*9.*std::cos(Step)+(K==1?-19.:K==0?14.:0.)*(Cock-Throw);
    const double Tilt=5.*Walk+(K==3?9.:3.)+Throw*(K==3?26.:10.)-Cock*10.+Limp*18.-Hurt*15.;
    const double Center=Lean-6.*Cock-3.*Hurt,Drift=Walk*3.*std::sin(Step);
    const double Chest=Hips+37.+Breathe;
    FPoses P;
    auto* J=P.Bone;
    J[2]={Center*.33,Drift,Hips,-Tilt*.33,-Turn*.35,Drift*.5};
    J[0]={Center*.71,Drift*.42,Chest,-Tilt,Turn,.74*Drift};
    J[1]={Center+8.+Tilt*.45,0.,Chest+34.+.45*Breathe-4.*Limp,-3.+Cock*4.-Limp*25.+Hurt*16.,Turn*.27,-Hurt*8.};
    J[9]={Center*.28+17.,Drift,Hips+3.,11.+Walk*(16.+8.*std::sin(2.*Step-.6))+12.*Cock,-Turn*.25,4.*std::cos(2.2*T)*!In.Calm};
    static constexpr double Hip[4]={17.,16.,18.,21.};
    static constexpr double Span[4]={32.,30.,33.,39.};
    for(int I=0;I<2;++I)
    {
        const double S=I?1.:-1.,Clock=Step+I*Pi,V=std::sin(Clock),U=std::cos(Clock);
        const double Lift=Clip(-U);
        const double Thrust=K==0?Throw:K==1?.42*Throw:K==2?.1*Throw:.34*Throw;
        const double AnkleX=(K==0?-8.*S:K==3?-3.*S:0.)-26.*V*Walk-6.*S*Cock+Thrust*(I?-2.:13.);
        const double AnkleZ=11.+14.*Lift*Lift*Walk;
        const double Dx=AnkleX-J[2].X,Dz=Hips-AnkleZ,Leg=48.;
        const double Reach=std::sqrt(Dx*Dx+Dz*Dz);
        const double Aim=std::atan2(Dx,Dz)/Radians,Knee=std::acos(Clip(Reach/(2.*Leg),0.,1.))/Radians;
        J[10+I]={J[2].X,S*Hip[K]+Drift,Hips,Aim+Knee,0.,0.};
        J[12+I]=J[10+I].Down(Leg);
        J[12+I].Pitch=Aim-Knee;
        J[14+I]=J[12+I].Down(Leg);
        J[14+I].Pitch=-10.*Lift*Lift*Walk;
        J[14+I].Yaw=S*(K==3?12.:7.);

        const double Pivot=Span[K],ArmX=Center*.78+Tilt*.18-S*Pivot*std::sin(Turn*Radians);
        const double ArmY=Drift*.42+S*Pivot*std::cos(Turn*Radians);
        const double ShoulderZ=Chest+16.+S*Weight*1.1+(K==3?1.:0.);
        const double Swap=Walk*V*19.;
        // Arm goals are different for each stance. Keep the weapon sockets
        // rigid through every blend so the hands always follow their grips.
        double Arm=-12.+Swap,Fore=52.+Swap*.65,Spread=9.,Fold=-4.;
        double Weapon=0.,Sweep=0.,Bank=0.;
        if(K==0)
        {
            Arm+=I? -22.*Cock+91.*Throw:20.+37.*Cock+14.*Throw;
            Fore+=I?8.+26.*Cock+45.*Throw:36.+11.*Cock-16.*Throw;
            Spread+=I?9.*Cock:4.*Throw;
            Weapon=I?18.+48.*Cock-19.*Throw:0.;
            Sweep=I?5.-10.*Throw:-14.+7.*Cock;
            Bank=I?-8.*Cock:7.*Cock;
        }
        else if(K==1)
        {
            // Scissor one hand above the other, keeping the guards separate.
            Arm+=9.+42.*Cock+(64.-7.*S)*Throw;Fore+=15.+55.*Cock+(25.-18.*S)*Throw;
            Spread+=42.*Cock-15.*Throw;Fold+=19.*Cock-26.*Throw;
            Weapon=-14.+48.*Cock-(21.+9.*S)*Throw;Sweep=S*(17.+10.*Cock-55.*Throw);
            Bank=S*(29.+30.*Cock-51.*Throw);
        }
        else if(K==2)
        {
            Arm+=14.+31.*Cock+70.*Throw;Fore+=41.+56.*Cock-4.*Throw;
            Spread+=23.*Cock+8.*Throw;Fold+=18.*Cock-20.*Throw;
            Weapon=12.+18.*Cock+6.*Breathe-14.*Throw;Sweep=S*(24.+7.*Cock-29.*Throw);
            Bank=S*(Breathe*6.+26.*Cock+96.*Throw);
        }
        else
        {
            Arm+=49.*Cock+39.*Throw;Fore+=1.+101.*Cock-36.*Throw;
            Spread+=16.*Cock;Fold+=3.*Cock-6.*Throw;
            Weapon=8.+67.*Cock-62.*Throw;Sweep=S*(4.+11.*Cock);
            Bank=S*(6.+7.*Cock);
        }
        Arm+=Limp*8.-Hurt*15.;Fore-=Limp*43.+Hurt*18.;Weapon-=Limp*(K==1?9.:23.);
        const double Rod=K==3?37.:34.;
        J[16+I]={ArmX,ArmY,ShoulderZ,Arm,0.,-S*Spread};
        J[18+I]=J[16+I].Down(Rod);
        J[18+I].Pitch=Fore;J[18+I].Roll=-S*Fold;
        J[20+I]=J[18+I].Down(Rod);
        J[20+I].Pitch=Weapon*.67;J[20+I].Yaw=Sweep*.61;J[20+I].Roll=Bank*.42;
        J[5+I]=J[20+I];
        J[5+I].Pitch=Weapon;J[5+I].Yaw=Sweep;J[5+I].Roll=Bank;
        J[3+I]={ArmX,ArmY,ShoulderZ+2.,Arm*.41,Turn*.3,-S*(Spread*.38+3.)};
        const double Bob=In.Calm?0.:3.*std::sin(T*3.5+I*.44);
        J[7+I]={Center*.65-15.,ArmY*.61,Chest+18.,3.+Tilt*.7+Throw*23.-11.*Limp,Turn*.5,
            S*(19.+K*4.+Bob+Cock*(K==2?6.:20.)-Throw*9.)};
    }
    return P;
}
// A closed four-second training pass at 30 fps for the source armatures.
inline FFrame Rehearsal(int Id,int Frame)
{
    const double X=Frame/120.;
    FFrame F;
    F.Id=Id;F.Seconds=4.*X;F.Stride=2.*Pi*4.*X;
    F.Moving=1.-Rise((X-.19)/.12)+Rise((X-.88)/.12);
    F.Wind=X<.62?Clip((X-.255)/.365):0.;
    F.Release=X>=.62?Clip(1.-(X-.62)/.129):0.;
    F.Hit=Rise((X-.746)*45.)*Rise((.825-X)*20.);
    F.Exposed=Rise((X-.75)*14.)*Rise((.945-X)*10.);
    return F;
}
}
