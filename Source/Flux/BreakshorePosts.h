#pragma once
#include "CoreMinimal.h"
#include "BreakshorePostRules.h"
#include "BreakshoreMerit.h"

class AField;
class AActor;
class AFluxHUD;
class UCanvas;
class UMaterialInstanceDynamic;
struct FHostile;

namespace BreakshorePosts
{
struct FStation
{
    TWeakObjectPtr<AActor> Body;
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
    FVector Floor=FVector::ZeroVector;
    int Tone=-1;
    FVector Emblem()const{return Floor+FVector(0,0,118);}
    // Route to the tested sight line with room to aim. Walking through the
    // model can leave the emblem behind the player's camera.
    FVector Approach()const{return Floor-Floor.GetSafeNormal2D()*StandOff;}
};
struct FPair
{
    FStation Site[2];
    FOrder Order;
    FDecision Decision;
    FGrant Grant;
    FMerit Merit;
    TWeakObjectPtr<AActor> Candidate;
    float ContactTime=-1,MeritNote=0;
    int Surge=0,Nearby=-1,Attempts=0,Catches=0,Painted=0,Refunds=0;
    bool Pending=false,Live=false,Quiet=false;
    float Cool=0,Note=0;
    FVector Facing=FVector::ForwardVector;
    void Clear(bool Preserve=false);
    void Begin(AField& F);
    bool Install(AField& F);
    void Step(AField& F,float Dt,bool Aiming,bool Firing);
    void Pay(AField& F,bool Both);
    bool Offer(const AField& F)const;
    void Mark(const AField& F,const FHostile& Bot,bool Crit,bool& Used);
    bool Match(const AField& F,const FHostile& Bot);
    void Hit(AField& F,const FHostile& Bot,float Before,bool Crit);
    void Settle(AField& F);
    FString MeritReceipt()const;
    void Active(AField& F,float Dt);
    void UpdateArt();
    int Focus(const AField& F);
    FString Hint(const AField& F)const;
    void Chart(AFluxHUD& HUD,const AField& F,UCanvas& Canvas,float X,float Y,float K,float Unit)const;
};
#if !UE_BUILD_SHIPPING
void Trial(AField& F,float Previous);
#endif
}
