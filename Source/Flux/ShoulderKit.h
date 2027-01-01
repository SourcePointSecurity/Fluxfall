#pragma once
#include "CoreMinimal.h"
#include "CharmRig.h"
#include "PrismHardware.h"

class AField;
class UFluxSave;
class UProceduralMeshComponent;

namespace Outland
{
// World-space components owned by the travelling operator. The player's
// hidden first-person receiver keeps its own animation and near-plane rules.
struct FShoulderKit
{
    static constexpr int32 Main=6,Optic=Main,Aux=Optic+2,Prisms=Aux+5,Count=Prisms+4;
    struct FFitting
    {
        int32 Gun=INDEX_NONE,Model=INDEX_NONE,Finish=INDEX_NONE,Prism=0;
        int64 Design=0;
        bool Unique=false;
        static FFitting Worn(const UFluxSave& Profile);
        bool operator==(const FFitting& Other)const=default;
    };
    static bool Enabled();
    bool Matches(const UFluxSave& Profile)const;
    bool Carries(int32 Id)const{return Id!=INDEX_NONE&&Id==Worn.Gun;}
    void Update(AField& F,UProceduralMeshComponent& Rifle,double& Barrel,float Dt,float Kick,float Aim,float Reload);
    void Stow();
private:
    FFitting Worn;
    TWeakObjectPtr<UProceduralMeshComponent> Mounts[Count];
    PrismHardware::FModule Links[2];
    FCharmRig Charm;
    FVector Exit=FVector::ZeroVector;
    double Swing=0.,Velocity=0.;
    UProceduralMeshComponent* Require(UProceduralMeshComponent& Parent,int32 Slot);
    void Bind(AField& F,UProceduralMeshComponent& Rifle,const FFitting& Next);
    void Dismiss(int32 Slot);
public:
    FVector Muzzle(const FTransform& Rig)const{return Rig.TransformPosition(Exit);}
};
}
