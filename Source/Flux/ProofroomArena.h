#pragma once
#include "CoreMinimal.h"

class UWorld;
class AActor;

// All coordinates are centimetres. Dry floor Z=0. The bank wall normal is
// +Y. The 8 cm disc's centre meets its surface at Y=-638.
namespace ProofLane
{
    inline constexpr double BankY=-646., BankNear=140., BankFar=1810.;
    inline constexpr double HalfWidth=805., Front=3650., Rear=-630.;
}
AActor* ProofroomOwner(UWorld* World);
void BuildProofroom(UWorld* World);
void FeedProofroom(UWorld* World);
void TickProofroom(UWorld* World,float Dt);
bool VerifyProofroom(UWorld* World,FString& Error);

// Used by the shared teardown path before either map builder runs.
void ReleaseProofroom(UWorld* World);
void ClearFluxArena(UWorld* World);
