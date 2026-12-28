#pragma once
#include "CoreMinimal.h"
class UProceduralMeshComponent;
class AField;

// One current deployment. Resources are spent only after placement succeeds.
// No movement or support state survives a sector reset or an operator change.
struct FCrewMotion {
 bool Launch=false,Airborne=false,Linked=false;
 float Elapsed=0,PaintTimer=0;
 int32 Pulses=0,Landings=0,Received=0;
 FVector Anchor=FVector::ZeroVector,Ground=FVector::ZeroVector;
 TWeakObjectPtr<UProceduralMeshComponent> Kite[4];
 bool Prepare(AField& F);
 void Begin(AField& F);
 void Update(AField& F,float Dt);
 void Reset(AField& F);
 FString Status(const AField& F) const;
 bool Deployed()const{return Kite[0].IsValid();}
private:
 void Release();
 void RecoverFlight(AField& F);
 void Land(AField& F);
 void Support(AField& F);
 void Paint(AField& F,float Dt);
};

