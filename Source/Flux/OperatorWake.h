#pragma once
#include "CoreMinimal.h"

class AField;
struct FOperatorWakeBatch;

// A short-lived world-space ink layer for Signal Crew. No targeting or
// damage depends on this component. All data are points, never bot handles.
struct FOperatorWake
{
    void Begin(AField& Field,int32 Pilot);
    void End();
    void Trace(FVector A,FVector B,float Width,float Life,float Born);
    void Cue(FVector Center,FVector Axis,double Span,double Phase,int Variant,float Born);
    void Contact(FVector Point,FVector Aim,bool Final,float Born);
    void Draw(AField& Field,float Elapsed);
    bool Ready()const;
    bool Visible()const;

    int32 Frames=0,VisibleFrames=0,Signatures=0,Contacts=0,Peak=0;
    float PeakArea=0;
private:
    TSharedPtr<FOperatorWakeBatch> Batch;
};
