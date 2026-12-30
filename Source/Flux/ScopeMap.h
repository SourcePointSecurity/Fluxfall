#pragma once
class AField;
class AFluxHUD;
class UCanvas;
namespace ScopeMap
{
    void Draw(AFluxHUD& HUD,const AField& Field,UCanvas& Canvas);
#if !UE_BUILD_SHIPPING
    int Check();
    void Trial(AField& Field,float Previous);
#endif
}
