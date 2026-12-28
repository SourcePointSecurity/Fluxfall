#pragma once
#include "CoreMinimal.h"
class AField;
struct FHostile;

// A primary spell hit primes a target for another school. The mark belongs
// to that exact hostile, so a death or sector change cannot transfer it.
namespace ArcPair {
struct FRule {
 const TCHAR* Name;
 const TCHAR* Effect;
 float Multiplier, Stun, Mana, Shield, Heal;
};
struct FMark {
 int32 School=INDEX_NONE;
 float Until=0, Ready=0;
 const FRule* Apply(int32 Incoming,float Time);
};
const FRule* Rule(int32 A,int32 B);
void Trigger(AField& Field,FHostile& Enemy,int32 Incoming,float& Damage);
}

