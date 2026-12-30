#pragma once
#include "CoreMinimal.h"
#include "CrewRules.h"
#include "OperatorCardRules.h"
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UTexture2D;
class UFluxSave;

struct FCrewPanel
{
    bool Advanced=false;
    OperatorCards::FSentinel Screening;
    OperatorCards::FSelector Flick,Across;
    void Reset(){Advanced=false;Screening={};Flick={};Across={};}
    void Input(AField& F,APlayerController& PC,bool Accept);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const;
};

namespace Crew
{
    FString Description(const FCast& S);
    FCast Preview(const UFluxSave& Save,int Hero);
    FString Training(const FCast& Cast,int Focus,bool Advanced);
    FString TrainingEffect(const FCast& Cast,int Focus);
    UTexture2D* Picture(int Hero);
    bool CanCast(const AField& F);
    void Start(AField& F);
}
