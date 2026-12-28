#pragma once
#include "CoreMinimal.h"

class AActor;
class AField;
struct FHostile;

// A lateral call between two ordinary spawns. The backliner stays under
// the regular fire controller. Only one member moves at a time.
namespace Breakaway
{
constexpr float Warn=.42f,Reacquire=.31f,Rest=3.8f;
constexpr int MaxShapes=4,MaxRays=14;
// OpeningRanks posts and scripted additions use explicit overrides. The
// Swarm's first five guided arrivals through district ten draw normal IDs.
constexpr bool Natural(int Override,bool Swarm,int District,int Surge,int Issued)
{
    return Override<0&&!(Swarm&&District<=10&&Surge==0&&Issued<5);
}
constexpr bool Tail(int Type){return Type==0||Type==2;}
constexpr bool Line(int Type){return Type==1||Type==3||Type==9||Type==18||Type==19;}

struct FMember
{
    bool Natural=false;
    float Health=-1,LossAt=-100,Pressed=-1;
    void Observe(float Age,float Current)
    {
        // Count distinct bursts of pressure, not every pellet in the frame.
        if(Health>Current&&Age-LossAt>=.08f)
        {
            if(Age-LossAt<1.04f)Pressed=Age+.89f;
            LossAt=Age;
        }
        Health=Current;
    }
};

enum class EStop:uint8 {Finish,Hit,Lost,Blocked,Change,TooSlow};
struct FAudit
{
    int32 Searches=0,Candidates=0,Clear=0,Paths=0,Launches=0,Peels=0;
    int32 Ends[6]{};
    int32 Rays=0,PeakRays=0,PeakShapes=0,Marks=0;
};
struct FPlan
{
    FVector Bend=FVector::ZeroVector,Post=FVector::ZeroVector;
    int32 Side=0;
};
struct FTeam
{
    TWeakObjectPtr<AActor> Runner,Guard;
    FPlan Track;
    FAudit Audit;
    FVector Start=FVector::ZeroVector;
    float Next=0,AuditAt=0,Called=0,Life=0,Best=0,Progress=0,Regroup=0;
    bool Enabled=false,Live=false,Second=false,Peel=false;

#if !UE_BUILD_SHIPPING
    bool Verbose=false;
    int32 Wave=0;
    void Summary()const;
#endif
    void Reset();
    void Think(AField& F,float Dt);
    bool Holds(const FHostile& B,float Time)const;
    bool Route(AField& F,const FHostile& B,FVector& Direction,float& Rate)const;
    void Show(AField& F,TFunctionRef<void(FVector,FVector,int,double)> Draw);
private:
    void Abort(AField& F,EStop Stop);
    bool Find(AField& F);
    void Follow(AField& F);
};
}
void FluxBreakawayTrial(AField&,float);
