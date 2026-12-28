#pragma once
#include "CoreMinimal.h"

class UWorld;

// A pressure pad powers a temporary firing screen above a fixed waist-high
// plinth. Its only dynamic collision channel is visibility. Times in seconds.
struct FDriftPlate
{
    FVector Pad=FVector::ZeroVector;
    FVector Normal=FVector::ForwardVector;
    static constexpr float Up=.31f, Warning=3.08f, Retract=3.86f, Down=4.29f, Recharge=8.4f;
    float Age=Recharge;
    bool Armed=true;
    FVector Face() const { return Pad+Normal*342.; }
    FVector Side() const { return FVector::CrossProduct(FVector::UpVector,Normal); }
    double Lift() const
    {
        const double T=FMath::Clamp(FMath::Min(double(Age/Up),double((Down-Age)/(Down-Retract))),0.,1.);
        return T*T*(3.-2.*T);
    }
    int Bars() const
    {
        if(Armed)return 4;
        if(Age>=Retract)return 0;
        return Age>=Warning?1:Age>=2.2f?2:Age>=1.32f?3:4;
    }
    // One cue per edge. Standing on a spent pad never retriggers cover.
    int Advance(float Dt,FVector Player)
    {
        const double Gap=FVector::DistSquared2D(Pad,Player);
        if(Armed)
        {
            if(Gap>138.*138. || Player.Z<24. || Player.Z>162.)return 0;
            Armed=false;
            Age=0;
            return 1;
        }
        const float Last=Age;
        Age=FMath::Min(Recharge,Age+Dt);
        if(Age>=Recharge && Gap>176.*176.){ Armed=true;return 3; }
        return Last<Warning && Age>=Warning?2:0;
    }
    FTransform Screen(double Amount) const
    {
        const double H=86.+178.*Amount;
        return FTransform(Normal.Rotation(),Face()+FVector(0,0,H*.5+4.),FVector(.38,5.08,H*.01));
    }
    FTransform Band(double Amount) const
    {
        return FTransform(Normal.Rotation(),Face()+FVector(0,0,99.+178.*Amount),FVector(.52,5.14,.14));
    }
    FTransform Lamp(int Index,bool On) const
    {
        return FTransform(Normal.Rotation(),Face()-Normal*(On?49.:0.)+Side()*((Index-1.5)*101.)+
            FVector(0,0,On?69.:23.),FVector(.09,.81,.16));
    }
};
const TArray<FDriftPlate>& FluxPlates(UWorld* World);
// Call once immediately after TickArena. 1 engage, 2 retract soon, 3 ready.
int32 FluxConsumePlateCue(UWorld* World);
