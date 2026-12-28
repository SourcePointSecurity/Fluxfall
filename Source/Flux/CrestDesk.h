#pragma once
#include "CoreMinimal.h"

class APlayerController;
class AField;
class AFluxHUD;
class UCanvas;

struct FCrestDesk
{
 bool Open=false,Ready=false,Centered=false;
 int32 Id=0;
 void Begin(const AField& F,int Route);
 bool Input(AField& F,APlayerController& Player);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
};
