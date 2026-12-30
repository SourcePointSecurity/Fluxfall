#pragma once
#include "CoreMinimal.h"
#include "Wildhunt.h"
#include "SaltVowRules.h"

class AField;
class UFluxSave;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;

namespace SaltVow
{
inline constexpr int Samples=14;
inline constexpr float Follow=.52f;
struct FState
{
    FContest Cast;
    FVector Floor=FVector::ZeroVector,Axis=FVector::ForwardVector,Side=FVector::RightVector;
    TWeakObjectPtr<UProceduralMeshComponent> Warning;
    TWeakObjectPtr<UMaterialInstanceDynamic> Ink;
    float Slump=0.f,Blink=0.f,Color=-1.f;
    int Touches=0,Compact=0,Unsafe=0;
    FVector World(FPoint P)const{return Floor+Axis*P.Along+Side*P.Across;}
    FPoint Local(FVector V)const{return {(V-Floor)|Axis,(V-Floor)|Side};}
};
inline const TCHAR* Name(int Id)
{
    switch(Id)
    {
    case Lancer:return TEXT("TIDE LANCER");
    case Vane:return TEXT("EMBER VANE");
    case Cantor:return TEXT("HALO CANTOR");
    case Mason:return TEXT("QUAY MASON");
    default:return TEXT("SALT VOW");
    }
}
inline const TCHAR* Hint(int Id,bool Tight)
{
    if(Tight)return TEXT("LEAVE SMALL RING");
    switch(Id)
    {
    case Lancer:return TEXT("STEP SIDEWAYS");
    case Vane:return TEXT("LEAVE THE CROSS");
    case Cantor:return TEXT("ENTER OR LEAVE RING");
    default:return TEXT("MOVE IN OR OUT");
    }
}

bool Recruit(AField& F,FHostile& B,float Stock);
void Prepare(AField& F,FHostile& B,float Dt);
void Tell(AField& F,FHostile& B);
void Release(AField& F,FHostile& B);
float Hit(AField& F,FHostile& B,float Damage,bool Crit);
void Death(AField& F,FHostile& B);
void Animate(AField& F,FHostile& B,float Dt,float Speed);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
FString Receipt(const FVisit& Visit);
bool Settle(UFluxSave& P,FVisit& Visit,bool Cleared,bool Rewardable);
void Payout(AField& F);

namespace Workshop
{
bool Bind(FHostile& B,int Id);
FVector Pivot(const FHostile& B,int Part,FVector Offset=FVector::ZeroVector);
bool Quiet(const AField& F);
FLinearColor Light(int Id);
bool Eligible(const AField& F);
bool Sight(const AField& F,const FHostile& B,FVector Target);
bool Lay(AField& F,FHostile& B);
bool Visible(const FState& V);
void Tint(const AField& F,FHostile& B);
void Lift(FState& V,bool Destroy=false);
void Impact(AField& F,FHostile& B);
}
}
