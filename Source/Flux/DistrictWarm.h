#pragma once
#include "CoreMinimal.h"

class AField;

// Game-thread work only. Charge a measured read against subsequent frames.
// A loose file read cannot be preempted. One cold asset is the hard cap,
// and a busy frame defers even that. Ordinary binding never waits for us.
namespace DistrictWarm
{
struct FQuota
{
    double Debt=0;
    bool Ready(double Dt,double GameMs)
    {
        if(!(Dt>0.))return false;
        // Spend up to a tenth of a frame, never bank idle allowance.
        // One operation can overrun, with its balance carried forward.
        const double Allowance=Dt<.034?Dt*100.:3.4;
        Debt=Debt>Allowance?Debt-Allowance:0.;
        return Debt<Allowance&&GameMs>=0.&&GameMs<4.;
    }
    void Charge(double CostMs)
    {
        Debt+=CostMs>40.?40.:CostMs;
    }
};

// Positions only, never object references, held buffers, or entropy.
struct FOrder
{
    FQuota Quota;
    int Hunt[2]{};
    int Escort[2]{};
    int Final=0;
    void Tick(const AField& F,float Dt,double Since);
};
bool Piece(const TCHAR* Name);
// Only the four dedicated binders use this exact set of ShapeList keys.
// Collect their resolved names on the game thread before dispatching a job.
void DedicatedParts(int Type,TArray<FString>& Names);
bool NextHunt(int Kind,int& Cursor);
bool NextEscort(int Kind,int& Cursor);
}
