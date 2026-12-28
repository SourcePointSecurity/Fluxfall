#pragma once
#include "CoreMinimal.h"

class AField;
class AActor;
namespace Nightglass::Projectile
{
enum class EKind{Air,Surface,Panel,Supply,Enemy};
struct FContact
{
    EKind Kind=EKind::Air;
    int Index=INDEX_NONE,Slot=0;
    bool Critical=false,Inside=false;
    double Travel=0;
    FVector Normal=FVector::ZeroVector;
};
bool Reach(AField& F,FVector A,FVector B);
int Find(AField& F,const AActor* Body);
FContact QueryIgnoring(AField& F,FVector Start,FVector End,double Extent,const AActor* Ignore,bool Actors=true);
FContact Query(AField& F,FVector Start,FVector End,double Extent,bool Actors=true);
}
