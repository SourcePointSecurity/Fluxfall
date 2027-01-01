#pragma once
#include "CoreMinimal.h"

namespace Outland
{
// Each point stores the center of the real movement capsule. A transfer
// lives only in the district that accepted it, never in the player profile.
struct FCoverRoll
{
    static constexpr int32 Capacity=21;
    static constexpr double MinReach=205.,MaxReach=715.;
    FVector Path[Capacity]{};
    FVector Facing=FVector::ZeroVector;
    int32 Steps=0;
    float Age=-1.f,Duration=.6f,Settle=0.f;
    double EntryYaw=0.,RunYaw=0.;
    bool Active()const{return Age>=0.f;}
    double Fraction()const{return FMath::Clamp(double(Age)/Duration,0.,1.);}
    double Curl()const
    {
        const double T=Fraction();
        return FMath::SmoothStep(0.,.24,T)*FMath::SmoothStep(0.,.26,1.-T);
    }
    double Turn()const{return FMath::SmoothStep(.06,.94,Fraction());}
    double BodyYaw(double Look)const
    {
        // Rotate the hips into the roll and recover looking into the next
        // barrier. Never turn the view or overwrite a player's aim input.
        const double Exit=Facing.Rotation().Yaw;
        if(!Active())return Look+FRotator::NormalizeAxis(Exit-Look)*FMath::SmoothStep(0.,.22,double(Settle));
        const double T=Fraction();
        return RunYaw+FRotator::NormalizeAxis(EntryYaw-RunYaw)*(1.-FMath::SmoothStep(0.,.26,T))+
            FRotator::NormalizeAxis(Exit-RunYaw)*FMath::SmoothStep(.76,1.,T);
    }
    FVector At(double Progress)const
    {
        const double U=FMath::SmoothStep(0.,1.,Progress)*Steps;
        const int32 I=FMath::Clamp(FMath::FloorToInt(U),0,Steps-1);
        return FMath::Lerp(Path[I],Path[I+1],U-I);
    }
};
}
