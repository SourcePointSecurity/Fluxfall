#pragma once
#include "CoreMinimal.h"
#include "TempestRules.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;

struct FWorkshop
{
    bool Active=false,Research=false,Confirm=false;
    int32 Tier=0,Row=0,GunId=INDEX_NONE;
#if !UE_BUILD_SHIPPING
    mutable int32 RenderedResearch=INDEX_NONE;
#endif
    void Reset();
    void Open(AField& F);
    void Input(AField& F,APlayerController& PC,bool Accept);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const;

private:
    Tempest::EAction Pending=Tempest::EAction::Schedule;
    int32 Target=0;
    FString Notice;
    void Commit(AField& F,Tempest::EAction Action,int32 Choice);
};
