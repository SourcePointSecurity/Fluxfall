#pragma once

#include "CoreMinimal.h"

class AActor;
class AField;
class UProceduralMeshComponent;
namespace Breakshore
{
struct FSite;
struct FStage;
namespace Banks
{
struct FGarden;
TSharedPtr<FGarden> Plant(AActor* Owner,const FSite& Site);
void Wind(FGarden* Garden,double T);
void Visit(FGarden* Garden,AField& Field,bool Ground,double T);
void Splash(FGarden* Garden,FVector Point,int Seat,double T);
#if !UE_BUILD_SHIPPING
FGarden* Growth(FStage& Stage);
struct FProbe
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    FVector Root{},Tip{},StaticTip{};
    int Patches=0,Vertices=0,Faces=0,Uploads=0,Updated=0,Footsteps=0,Sprays=0,NearCount=0;
    double Height=0.,Gap=1000.,Offset=0.,Force=0.,Cost=0.,Fan=0.,Heads=0.;
    bool Sparse=false,Quiet=false;
};
bool Inspect(FStage& Stage,int Seat,FProbe& View,bool Full);
void Trial(AField& Field,float Previous);
#endif
}
}
