#pragma once
#include "CoreMinimal.h"
#include "BreakshoreWeatherRules.h"

class AActor;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
namespace Nightglass {struct FStrata;}

namespace BreakshoreSky
{
struct FFront
{
    FForecast Weather;
    FReading State;
    TWeakObjectPtr<UProceduralMeshComponent> Arc;
    TWeakObjectPtr<UMaterialInstanceDynamic> Glow;
    TWeakObjectPtr<UAudioComponent> Voice;
    FLinearColor Backlight{},CloudColor{};
    float Veil=0.,Aurora=0.;
    double Next=0.,Heading=0.;
    int Built=-1,Heard=-1;
    bool Tint=false,Visible=false,Sparse=false;
    void Start(AActor* Owner,int Seed,int District,int Climate,int Mood,int Coast,const Nightglass::FStrata& Sky);
    void Advance(double Time,Nightglass::FStrata& Sky);
    void Hush();
};
}
