#pragma once
#include "CoreMinimal.h"

class AActor;
class UWorld;
namespace VaultPlan
{
struct FRoom;
struct FMotion;
struct FBackdrop;
#if !UE_BUILD_SHIPPING
bool ArtReady(const FBackdrop* Art,int Id);
#endif
TSharedPtr<FBackdrop> Dress(AActor* Owner,const FRoom& Room,FVector Machine);
void AdvanceArt(FBackdrop* Art,UWorld* World,const FMotion& Motion,double Dt);
}
