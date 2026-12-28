#pragma once
#include "CoreMinimal.h"
class AField;
class APlayerController;

// Pixel-to-design conversion shared by the title HUD, settings and quit sheet.
// Canvas is centered in a 1280 by 720 reference frame even on ultrawide.
namespace FluxTitle
{
 enum class EAction { None,Deploy,Practice,Range,Modes,Guide,Previous,Next,Settings,Invert,Exit,Stay,Save,Discard,Apply };
 struct FRect
 {
  float X,Y,W,H;
  constexpr bool Has(float Px,float Py)const{return Px>=X&&Px<X+W&&Py>=Y&&Py<Y+H;}
  constexpr float Center()const{return X+W*.5f;}
 };
 constexpr FRect Bounds(EAction Which)
 {
  switch(Which){
   case EAction::Deploy:return {52,436,452,62};
   case EAction::Practice:return {52,506,452,52};
   case EAction::Range:return {52,571,452,52};
   case EAction::Modes:return {327,134,183,31};
   case EAction::Guide:return {327,166,183,32};
   case EAction::Previous:return {581,270,57,76};
   case EAction::Next:return {1191,270,57,76};
   case EAction::Settings:return {52,659,208,48};
   case EAction::Invert:return {272,659,264,48};
   case EAction::Exit:return {1050,659,196,48};
   case EAction::Stay:return {394,389,236,51};
   case EAction::Save:return {650,389,236,51};
   case EAction::Discard:return {474,454,332,40};
   case EAction::Apply:return {742,565,226,36};
   default:return {0,0,0,0};
  }
 }
 struct FPointer
 {
  float X=-1,Y=-1;
  EAction Hover=EAction::None,Clicked=EAction::None;
  bool Cursor=false,Initialized=false,Pressed=false;
#if !UE_BUILD_SHIPPING
  bool Synthetic=false,Inject=false;
  int32 Width=1280,Height=720;
  float Px=-1,Py=-1;
  bool ExitIntent=false,ExitProbe=false;
#endif
  void Locate(float ScreenX,float ScreenY,int32 W,int32 H,bool Down,bool Confirm,bool Trouble,bool Settings);
  void Update(AField& F,APlayerController& PC);
  bool Over(float L,float T,float W,float H)const{return FRect{L,T,W,H}.Has(X,Y);}
  bool Hit(float L,float T,float W,float H)const{return Pressed&&Over(L,T,W,H);}
  bool Is(EAction Act)const{return Hover==Act;}
  bool Click(EAction Act)const{return Clicked==Act;}
 };
}
