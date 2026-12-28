#pragma once
#include "CoreMinimal.h"
#include "MoonsailRules.h"
#include "SkylineVisual.h"

class AField;
class AFluxHUD;
class UCanvas;
struct FHostile;
namespace MoonsailVisual {struct FRig;}
namespace Wildhunt {struct FBodySample;}

struct FAviary
{
    // Called only from a normal signed Expedition warden. Enter is synchronous.
    // An accepted request consumes this tick even when deployment later fails.
    bool Eligible(const AField& F)const;
    bool Enter(AField& F);
    bool Active()const{return InCourt;}
    void Draw(AFluxHUD& Hud,AField& F,UCanvas& Canvas)const;

    void Reset(AField& F);
    void Bind(const AField& F);
    void Deploy(AField& F);
    void Flight(AField& F,float Dt);
    void Resolve(AField& F,float Dt);
    void Damage(AField& F,FHostile& B,float Amount,bool Crit);
    bool Strike(AField& F,FHostile& B,int Slot);
    static Wildhunt::FBodySample Sample(const FHostile& B,int Slot);

    Moonsail::FDance Beat;
    FSkylineVisual Sky;
    int32 Room=0,Promised=-1;
    bool Won=false,Failed=false,Ready=false;
    int32 Sent=0,SolarWarnings=0;
    float Solar=0;
    float Completion=0;

private:
    TSharedPtr<FHostile> Husk;
    bool Travel=false, InCourt=false;
    FVector Aim=FVector::ZeroVector, StrikeOrigin=FVector::ZeroVector;
    float Glint=0,Landing=0,Speed=0,LastSound=-1;
    int32 Heading=1;
    FVector Drift=FVector::ZeroVector;
    void Stop(AField& F);
    void Walk(AField& F,FHostile& B,float Dt);
    void Solstice(AField& F,FHostile& B);
    void Release(AField& F,FHostile& B,int Slot);
    void Hint(AField& F,FHostile& B);
};
