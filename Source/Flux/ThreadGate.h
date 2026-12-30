#pragma once
#include "CoreMinimal.h"
#include "ThreadGateRules.h"

class AField;
class AActor;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;
namespace ThreadGate
{
// All four moving assemblies are owned by the posts actor. Never retain
// components across a route change or a profile swap.
struct FSite
{
    FRun Run;
    TWeakObjectPtr<AActor> Root;
    TWeakObjectPtr<UProceduralMeshComponent> Parts[8];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lights[8];
    FVector Position{},Normal{},Side{},Last{};
    double Half=0;
    float Probe=0,Born=0,Hidden=0,Flash=0,Closed=-1000,Glow=-1;
    int Award=0;
    bool Placed=false,Visible=false;
    void Reset();
    void Tick(AField& F,float Dt);
    void Hit(AField& F,const FHostile& B,float Amount);
    void Finish(AField& F);
    FString Hint(const AField& F)const;
    FPoint Local(FVector Point)const;
private:
    bool Seek(AField& F);
    bool Create(AField& F);
    void Show(AField& F,FVector Where,FVector Face,double Width);
    void Hide();
    void Pose(float Now);
    void Advance(AField& F,EStep Step);
};
}

