#pragma once
#include "CoreMinimal.h"
#include "SightlineRules.h"
#include "StickCalibration.h"

class AField;
class APlayerController;
class AHUD;
class UCanvas;

struct FSightline
{
 FluxPad::FConfig Config;
 FluxPad::FCalibration Calibration;
 FluxPad::FPair MoveRaw,LookRaw,Move,Look;
 int32 Row=0;
 int32 Repeat=0;
 float NextStep=0;
 bool Page=false,ConfirmReset=false,Sprinting=false;
 bool BlockLeft=false,BlockRight=false,BlockMove=false,BlockLook=false,BlockClick=false;
 bool MenuLeft=false,MenuRight=false,MenuLook=false;
 bool Assisted=false;
 TWeakObjectPtr<AActor> Track;
 double Brake=0.;
 bool PadZoom=false,TriggerHeld=false;
 void Read(AField& F,APlayerController& PC,FVector2D LegacyMove,FVector2D LegacyLook);
 void Exit(AField& F,APlayerController& PC);
 bool Calibrate(AField& F,APlayerController& PC,bool Accept);
 bool Navigate(AField& F,APlayerController& PC,bool Accept);
 void Draw(AHUD* HUD,const AField& F,UCanvas* Canvas)const;
 void Options(bool Save,const FString& Ini);
 bool Sprint(APlayerController& PC,bool Aiming,bool Switching);
 FVector2D Step(FVector2D& Stick,float Dt)const;
 void Assist(AField& F,FRotator& Rotation,float Dt,bool Held,FVector2D Manual=FVector2D::ZeroVector);
};
