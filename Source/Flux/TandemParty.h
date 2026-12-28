#pragma once
#include "CoreMinimal.h"
#include "TandemRun.h"

class AField;
class AFluxHUD;
class UCanvas;
struct FHostile;
struct FSummit;

namespace Tandem
{
struct FHardware;
struct FParty
{
    TandemRun::FRelay Run;
    bool Review=false,Ready=false,Sight=false;
    int32 Prior=0;
    FVector Positions[2]{};
    bool Active()const{return Run.Active();}
#if !UE_BUILD_SHIPPING
    bool ReadyCourts()const;
#endif
    void Bind(AField& F);
    void Start(AField& F);
    void Close();
    void Advance(AField& F,float Dt);
    float Hit(AField& F,FHostile& Host,float Amount);
    void Board(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
    void Hud(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
    FString Hint()const;
    FString Brief(const AField& F)const;
    FString Promise()const;
    FString Outcome()const;
    int Grade()const{return TandemRun::Floor(Prior,Run.Risk,Run.Gold);}
    FVector Goal()const;
private:
    TSharedPtr<FHardware> Hardware;
    float Time=0,Flash=0,BlockAt=0,BeamAt=0,AidAt=0,PeelAt=0,Peel=0;
    FVector Suppress{};
    void Move(AField& F);
    void Support(AField& F);
    int Focus(const AField& F)const;
    void Cue(AField& F,TandemRun::EEvent Event);
};
}
