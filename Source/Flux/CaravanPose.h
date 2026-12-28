#pragma once
#include "CaravanLaw.h"

namespace CaravanPose
{
    // The three meshes share a receiver-local origin. Angles are Unreal
    // degrees. The Blender master reads the same samples with axis conversion.
    struct FSocket
    {
        double X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0;
    };
    struct FSet
    {
        FSocket Part[3];
        float Energy=0;
    };
    struct FSeat { double X,Y,Z,Scale; };
    inline constexpr FSeat Seats[]={
#include "CaravanSeats.inl"
    };
    static_assert(sizeof(Seats)/sizeof(Seats[0])==62);
    constexpr double Clamp(double V){return V<=0?0:V>=1?1:V;}
    inline FSet Pose(int Kind,double Ready,double Recoil,double Time,bool Motion)
    {
        FSet S;
        const double A=Clamp(Ready),Kick=Clamp(Recoil);
        S.Energy=static_cast<float>(.8+1.25*A+.46*Kick);
        if(!Motion)return S;
        const double Breath=std::sin(4.8*Time)*A;
        if(Kind==CaravanLaw::Giltspike)
        {
            S.Part[1]={-.52*A+.43*Kick,0,0};
            S.Part[2]={-.19*A,0,0,0,0,57*A+13*Kick+2*Breath};
        }
        if(Kind==CaravanLaw::Murmur)
        {
            const double Swing=18*A+4*Breath+12*Kick;
            S.Part[1]={-.34*A,0,.18*A,0,0,Swing};
            S.Part[2]={-.34*A,0,-.18*A,0,0,-Swing};
        }
        if(Kind==CaravanLaw::Cinderwell)
        {
            S.Part[1]={0,0,0,0,0,63*A+54*(1-Kick)+2*Breath};
            S.Part[2]={-.39*A-.23*Kick,0,0,0,0,-18*A};
        }
        return S;
    }
}
