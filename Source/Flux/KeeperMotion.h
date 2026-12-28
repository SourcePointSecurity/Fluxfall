#pragma once
#include "AuroraMotion.h"

// Extra mechanisms only. Stock bolt, magazine, support grip, trigger and muzzle
// remain under AuroraMotion. The functions have no knowledge of profile data.
namespace KeeperMotion
{
constexpr int Family(int Id)
{
    return Id==415?AuroraBook::Tapper:Id==431?AuroraBook::Longspur:Id==447?AuroraBook::Tine:-1;
}
inline void Articulate(int Model,const AuroraMotion::FDrive& Drive,AuroraMotion::FResult& Pose,float Reload)
{
    using namespace AuroraMotion;
    const float T=AuroraMotion::Clamp(Drive.Age/Drive.Travel);
    const float Inspect=Ease(.07f,.29f,Reload)*(1-Ease(.63f,.91f,Reload));
    auto& Detail=Pose.Motion[4];
    if(Model==Tapper)
    {
        // Pressure in the paired reed chests peaks slightly after the pistons.
        const float Breath=Ease(.06f,.48f,T)*(1-Ease(.53f,1.f,T));
        Detail.Shift.Z=1.59f*std::fmax(Breath,.84f*Pose.Return)+.28f*Drive.Draw+.12f*Inspect;
    }
    else if(Model==Longspur)
    {
        // Turn one eighth of the card per shot. Overshoot the new bearing and damp.
        const float Catch=Ease(.02f,.66f,T);
        const float Damped=std::sin(12.566371f*T)*T*(1-T);
        Detail.Shift={53,-10.55f,5.45f};
        Detail.Pitch=-13;
        Detail.Yaw=47;
        Detail.Roll=45*(Drive.Index-1+Catch)+41*Damped+24*Drive.Draw-72*Inspect;
    }
    else if(Model==Tine)
    {
        // Independent leading and trailing signal leaves for alternating pair shots.
        const int Lead=int(Drive.Index)&1;
        for(int J=0;J<2;++J)
        {
            const float Delay=J==Lead?0.f:.24f;
            const float Pulse=Ease(Delay,Delay+.25f,T)*(1-Ease(.51f,1.f,T));
            const float Flash=(J==Lead?11.f:4.f)*Pulse;
            Pose.Motion[J].Yaw=(J?1.f:-1.f)*(8*Pose.Return+3*Drive.Draw+Flash+3*Inspect);
        }
        Detail.Shift.X=-1.8f*std::fmax(Pose.Kick,.40f*Inspect);
    }
}
}
