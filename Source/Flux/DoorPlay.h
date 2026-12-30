#pragma once
#include "Arena.h"

class AField;
struct FHostile;

namespace DoorPlay
{
struct FGate
{
    FVector Center,Tangent,Out;
    double Half=0;
    float FreeAt=0;
    double Score(FVector Pos)const
    {
        const FVector D=Pos-Center;
        const double Depth=FMath::Abs(D|Out);
        if(Depth>310.)return 1.e10;
        const double Past=FMath::Max(0.,FMath::Abs(D|Tangent)-Half);
        return Past*Past+Depth*Depth;
    }
};
struct FUnit
{
    FVector Shade=FVector::ZeroVector,Arrival=FVector::ZeroVector;
    int Portal=INDEX_NONE,Posted=0;
    float Scan=0,Visible=0,Retreat=0,Recover=0,CoverUntil=0,RestUntil=0,Warning=0,Retry=0;
    bool Signal=false,Aiming=false,Waiting=false,Backing=false,Narrowing=false;
};
inline constexpr float AimTime=.24f,Separation=.34f,Hold=.38f;
inline constexpr bool Shoots(int Type){return Type==1||Type==18||Type==19;}
inline constexpr bool Crosses(int Type){return Shoots(Type)||Type==0||Type==2||Type==4||Type==7||Type==9||Type==16;}
inline constexpr bool FarEnough(double DistSquared,bool Advertised)
{
    return DistSquared>=(Advertised?2600.*2600.:1800.*1800.);
}

// A room footprint is not a doorway. Scan the actual padded walk grid on
// both sides of its rim. This rejects display windows, sealed panels and
// decorative archways without needing per-district socket metadata.
inline void Discover(const TArray<FFluxMapRect>& Map,const FFluxNav& Nav,TArray<FGate>& Gates)
{
    Gates.Reset();
    for(const auto& Room:Map)if(Room.Kind==2)
    {
        for(int Axis=0;Axis<4;++Axis)
        {
            const bool X=Axis<2;
            const int Sign=Axis%2?-1:1;
            const FVector N=X?FVector(Sign,0,0):FVector(0,Sign,0);
            const FVector T=X?FVector(0,1,0):FVector(1,0,0);
            FVector Edge=Room.Center+N*(X?Room.Half.X:Room.Half.Y);
            Edge.Z=0;
            const double Extent=X?Room.Half.Y:Room.Half.X;
            const int Begin=FMath::CeilToInt(((Edge|T)-Extent+42.)/64.);
            const int Last=FMath::FloorToInt(((Edge|T)+Extent-42.)/64.);
            int Run=0;
            for(int K=Begin;K<=Last+1;++K)
            {
                const FVector Center=Edge+T*(K*64.-(Edge|T));
                bool Open=K<=Last;
                if(Open)for(int Sample=-3;Sample<=3;++Sample)
                {
                    const FVector P=Center+N*(Sample*60.);
                    if(!Nav.Walkable(P)||Nav.OnFloor(P).Z>1.){Open=false;break;}
                }
                if(Open){++Run;continue;}
                if(Run>=2&&Run<=16)
                {
                    const FVector At=Center-T*(32.*(Run+1));
                    bool New=true;
                    for(const auto& G:Gates)if(FVector::DistSquared2D(At,G.Center)<154.*154.){New=false;break;}
                    if(New)Gates.Add({At,T,N,Run*32.,0});
                }
                Run=0;
            }
        }
    }
}
inline int Nearest(const TArray<FGate>& Gates,FVector At)
{
    int Key=INDEX_NONE;
    double Best=310.*310.;
    for(int I=0;I<Gates.Num();++I)
    {
        const auto& G=Gates[I];
        if(FMath::Abs(G.Center.X-At.X)>842.||FMath::Abs(G.Center.Y-At.Y)>842.)continue;
        const double Score=G.Score(At);
        if(Score<Best){Best=Score;Key=I;}
    }
    return Key;
}
inline bool Narrow(const TArray<FGate>& Gates,int Key,FVector At)
{
    return Key>=0&&Key<Gates.Num()&&Gates[Key].Score(At)<257.*257.;
}
}

namespace DoorPlay
{
// Recheck every frame near a threshold. Far from a room edge even the
// fastest eligible bot cannot cross the whole apron between rechecks.
inline bool Scan(FUnit& U,const TArray<FGate>& Gates,FVector Pos,float Dt)
{
    U.Scan-=Dt;
    if(U.Scan<=0)
    {
        U.Portal=Nearest(Gates,Pos);
        U.Scan=U.Portal>=0?.078f:.154f;
    }
    U.Narrowing=Narrow(Gates,U.Portal,Pos);
    return U.Narrowing;
}
inline bool Acquire(FUnit& U,bool Sight,float Dt,float FreeAt,float Now,float Attack)
{
    U.Visible=Sight?U.Visible+Dt:0.f;
    U.Waiting=Sight&&Attack<=.20f&&(U.Visible+.00001f<AimTime||FreeAt>Now);
    return !U.Waiting;
}
inline float PassageWeight(bool Inside,float Gap)
{
    return !Inside?1.f:Gap<=45.f?.48f:.12f;
}
inline bool RecoveryDue(float Blocked,float Retry)
{
    return Blocked>2.5f&&Retry<=0;
}
inline bool SafeWindow(float Delay,double DistanceSq,bool Hidden)
{
    return FarEnough(DistanceSq,!Hidden)&&(Hidden||Delay>=1.15f);
}
}

struct FDoorPlay
{
    TArray<DoorPlay::FGate> Gates;
    bool Active=false;
    int Crossings=0,Stops=0,Telegraphs=0,Withdrawals=0,Denied=0,Shots=0;
    int Rescues=0,Announced=0,Reveals=0,Probes=0;
    int Samples=0;
    double TotalUs=0,PeakUs=0;
    void Reset(AField& F);
    void Admit(AField& F,FHostile& B);
    void Arrived(AField& F,FHostile& B);
    bool Observe(AField& F,FHostile& B,bool Idle,bool Sight,float Dt);
    bool Free(const FHostile& B,float Age)const;
    void Commit(AField& F,FHostile& B);
    bool Release(AField& F,FHostile& B);
    bool Move(AField& F,FHostile& B,FVector& Route,float& Rate)const;
    void Recover(AField& F,FHostile& B,float Dt);
private:
    bool Shelter(AField& F,FHostile& B);
};
void FluxTacticsTrial(AField& F,float Previous);
