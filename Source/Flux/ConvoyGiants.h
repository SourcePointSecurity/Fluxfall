#pragma once
#include "CoreMinimal.h"
#include "ConvoyGiantRules.h"
#include "Wildhunt.h"

class AField;
class UFluxSave;
class AFluxHUD;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;

namespace WakeEngines {struct FDavit;}
namespace ConvoyGiants
{
struct FLane
{
    FMark Mark;
    FVector Floor=FVector::ZeroVector;
    bool Present=false;
};
struct FRig
{
    FDrive Drive;
    GlassMarshal::FSurvey Survey;
    TSharedPtr<WakeEngines::FDavit> Davit;
    float Gait=0;
    TWeakObjectPtr<UProceduralMeshComponent> Part[GlassMarshal::Parts+GlassMarshal::Plates];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[GlassMarshal::Parts+GlassMarshal::Plates];
    FLane Lanes[Marks];
    FVector Frame=FVector::ForwardVector,Size=FVector::OneVector;
    float Cycle=0,Filter=0,Probe=0,Flash=0,Landing=0;
    float Span=1,Height=1,Length=1;
    int Preview=0,Glow=-1,Zones=0;
};
bool Recruit(AField& F,FHostile& B,int Override,float Original);
bool Assemble(FHostile& B,EKind Kind);
void Begin(AField& F,FHostile& B);
void Update(AField& F,FHostile& B,float Dt);
void Launch(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
void ResetPlates(FRig& R);
void Reveal(AField& F,FHostile& B);
float Hit(AField& F,FHostile& B,float Amount,bool Crit);
void Down(AField& F,FHostile& B);
struct FSettlement
{
    int PetLevel=0;
    bool BladePoint=false;
};
FSettlement Settle(UFluxSave& P,FVisit& V,bool Cleared,bool Rewardable);
void Payout(AField& F);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
inline const TCHAR* Name(EKind Kind){
    if(Kind==EKind::Chainwright)return TEXT("CHAINWRIGHT");
    if(Kind==EKind::Heron)return TEXT("CINDER HERON");
    return Kind==EKind::Marshal?TEXT("GLASS MARSHAL"):Kind==EKind::Ferry?TEXT("COAL FERRY"):TEXT("STORM RAY");
}
FString Prompt(const FHostile& B);
FString Receipt(const FVisit& Visit);
}

