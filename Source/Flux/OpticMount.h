#pragma once
#include "CoreMinimal.h"

class AField;
class UProceduralMeshComponent;

// A real bore and two calibrated world-space markers. All transforms follow
// the first-person receiver, including the floating pistol slide.
struct FOpticMount
{
    static int32 Group(int32 Model)
    {
        switch(Model)
        {
        case 1:case 2:case 4:case 7:case 8:case 11:case 14:case 15:case 19:
        case 23:case 27:case 30:case 32:case 35:case 40:case 44:case 46:case 48:case 49:case 52:case 53:case 54:case 56:return 0;
        case 5:case 9:case 13:case 17:case 20:case 26:case 33:case 37:case 43:case 47:case 50:case 55:return 2;
        default:return 1;
        }
    }
    static bool Classic();
    void Equip(AField& F,int32 Model);
    void Pose(AField& F,float Aim);
    bool Ready() const;
    FVector Center() const;
    FVector Rim() const;
private:
    TWeakObjectPtr<UProceduralMeshComponent> Right,Left,ObjectiveR,ObjectiveL;
    int32 Index=INDEX_NONE,Attachment=INDEX_NONE;
    double Height=0.,Radius=0.,Raise=0.,Rail=0.;
    FTransform LastRaw=FTransform::Identity,LastPose=FTransform::Identity;
    bool Adjusted=false;
};
