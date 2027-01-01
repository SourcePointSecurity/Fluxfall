#pragma once
#include "CoreMinimal.h"
class AField;
class UProceduralMeshComponent;
namespace Afterimage
{
enum EJoint : int32
{
    Body,Head,UpperL,LowerL,HandL,UpperR,LowerR,HandR,PanelL,PanelR,Device,
    Waist,ThighL,ShinL,BootL,ThighR,ShinR,BootR,JointCount
};
enum class EMove:uint8 {Deck,Run,Cast};
// The first twelve have a classic articulated and a monolithic fallback.
bool Keel(int32 Pilot);
inline bool Available(int32 Pilot){return (Pilot>=12&&Pilot<=59)||Keel(Pilot);}
const TCHAR* Mesh(int32 Pilot,int32 Joint);
// Out must have JointCount entries. Run and Cast are relative to a floor pivot.
// Deck has torso pivot at origin. Below-waist members are unused on the menu.
void Pose(int32 Pilot,EMove Move,float Seconds,FTransform* Out);
struct FPresentation
{
    int32 Last=INDEX_NONE;
    TWeakObjectPtr<UProceduralMeshComponent> Part[JointCount+1];
    bool Whole=false;
    double StandOffset=0.,Performance=0.;
    float Opened=0;
    FTransform StageRoot=FTransform::Identity;
    void Update(AField& F,int32 Pilot,TWeakObjectPtr<UProceduralMeshComponent>& Drive,int32& Mechanism);
    void Hide();
};
}
