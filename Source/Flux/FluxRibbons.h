#pragma once
#include "CoreMinimal.h"
class AField;
class UProceduralMeshComponent;

// A pulse owns no actors, pointers into the enemy array or gameplay state.
// Each shape writes world-space points in centimetres, once per frame.
struct FFluxPen;
struct FFluxPulse
{
    using FShape=void (*)(FFluxPen&,const FFluxPulse&,double);
    FShape Shape=nullptr;
    FVector A=FVector::ZeroVector,B=FVector::ZeroVector;
    double Age=0, Duration=0, Phase=0;
    int32 Event=0, Family=0;
    int32 Handle=0;
    double Width=0.;
};
struct FFluxStrokes
{
    TArray<FVector> V;
    TArray<int32> I;
    void Reset(){V.Reset();I.Reset();}
};
struct FFluxPen
{
    static constexpr int32 Tones=5, Limit=512;
    FFluxStrokes Ink[Tones];
    int32 Count=0;
    FVector Eye=FVector::ZeroVector;
    void Reset(FVector At);
    void Line(int32 Tone,FVector A,FVector B,double W,double Taper=.8);
    void Arc(int32 Tone,FVector P,FVector R,FVector U,double Angle,double Turn,int32 Pieces,double W);
    static FVector Radial(double Angle){return {FMath::Cos(Angle),FMath::Sin(Angle),0.};}
};
struct FFluxRibbons
{
    static constexpr int32 MaxPulses=22;
    TWeakObjectPtr<UProceduralMeshComponent> Component;
    TArray<FFluxPulse> Pulses;
    FFluxPen Pen;
    float Quiet[9]{};
    void Queue(FFluxPulse::FShape Shape,int32 Event,int32 Family,FVector A,FVector B,
        double Seconds,double Phase=0.,int32 Handle=0,double Width=0.);
    void Remove(int32 Handle);
    void Frame(AField& F,float Dt);
    void Reset();
};
