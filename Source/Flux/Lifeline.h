#pragma once
#include "CoreMinimal.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
struct FHostile;
struct FFloatText;
namespace LifelineOps {struct FRun;}

// Only the current profile's sector owns this session. No progress is staged
// in a savegame, actor or inventory slot until the lift clears its attackers.
struct FLifeline
{
    bool Active()const{return Live.IsValid();}
    bool Wheel()const;
    bool HoldsView()const;
    void InterruptRadio(AField& F);
    // 0 medic, 1 breacher, 2 scout. An order pip denotes a personal assignment.
    bool Track(int32 Role,FVector& Position,bool& IsDown,bool& Ordered)const;
    void Reset(AField& F);
    bool Begin(AField& F);
    int32 Layout(const AField& F,int32 Normal)const;
    int32 Card(const AField& F,int32 Normal)const;
    bool Recruit(AField& F,FHostile& B,float StockHP);
    float Screen(const AField& F,const FHostile& B,float Amount,bool Critical);
    bool Input(AField& F,APlayerController& PC,float Dt);
    bool Engage(AField& F,FHostile& Bot,float Dt);
    void Down(AField& F,const FHostile& Bot);
    void Tick(AField& F,float Dt);
    FVector Target(const AField& F)const;
    const TCHAR* GuideTag(const AField& F)const;
    void PlaceDamage(AFluxHUD& HUD,const AField& F,UCanvas& Canvas,const FFloatText& Hit,FVector& Point)const;
    void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
    void Map(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
private:
    TSharedPtr<LifelineOps::FRun> Live;
#if !UE_BUILD_SHIPPING
    friend void FluxLifelineTrial(AField&,APlayerController&,float);
    friend void FluxLifelineTour(AField&,APlayerController&,float);
#endif
};

#if !UE_BUILD_SHIPPING
void FluxLifelineTrial(AField& F,APlayerController& PC,float Before);
#endif
