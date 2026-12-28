#pragma once
#include "CoreMinimal.h"
class AField;
class APlayerController;

struct FRitualMenu
{
    bool Open=false;
    int32 Row=0;
    float Until=0;
    FString Title, Detail;
    void Reset(){*this=FRitualMenu{};}
    bool Input(AField& F,APlayerController& PC,bool Accept);
    void Credit(AField& F,int32 EnemyType,bool FirstBoss,FVector Where);
};
