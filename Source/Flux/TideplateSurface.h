#pragma once

#include "CoreMinimal.h"
#include "FluxShapeData.h"
#include "TideplateBook.h"

class AField;
class UFluxSave;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace Tideplate
{
FString Requirement(const UFluxSave& Profile,int Id);
UMaterialInterface* Resolve(int Id);
void Prepare(UProceduralMeshComponent* Receiver,UMaterialInstanceDynamic* Coat,int Id);
const TCHAR* Seal(int Id,const FString& Name);
void Fit(UProceduralMeshComponent* Receiver,const FString& Name,int Id,const FluxShapeData::FParts& SealParts);
int32 ReceiverSections(UProceduralMeshComponent& Receiver,int ExpectedId=INDEX_NONE);
void Flash(AField& F);
void Sync(AField& F,int32& LastLight);
#if !UE_BUILD_SHIPPING
bool Inspect(UProceduralMeshComponent* Receiver,int Id,bool Shaded,int Motion=-1);
#endif
}
