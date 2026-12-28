#pragma once
#include "CoreMinimal.h"
class UProceduralMeshComponent;
class UPointLightComponent;
class AActor;
namespace Skyvault
{
struct FHighAir
{
    TWeakObjectPtr<UProceduralMeshComponent> Body;
    TWeakObjectPtr<UPointLightComponent> Glow[3];
    TArray<FVector> Vertices,Normals;
    int Faces=0,Level=0;
    double Next=-1.,PaintedAt=-1.;
    void Mount(AActor* Host,int Theme,FVector Origin,double Heading,FLinearColor Key);
    void Sample(int Theme,FVector Eye,FVector Origin,double Angle,double Time);
    void Pose(int Theme,double Time,bool Assemble);
    bool Valid(int Theme) const;
};
}
