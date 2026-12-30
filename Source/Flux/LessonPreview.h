#pragma once
#include "CoreMinimal.h"
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;

// Shared input and preview geometry for the Spellbook, its subpages and Pets.
// RS is a flick, not R3. R3 continues to open the Moonwell in the Spellbook.
namespace FluxLesson
{
 enum class EPage:uint8 { Off,Book,Foci,Sigils,Moonwell,Pet };
 struct FRect {float X,Y,W,H;};
 constexpr FRect Bounds(EPage Page){
  switch(Page){
   case EPage::Book:return {918,31,309,55};
   case EPage::Foci:return {923,534,288,54};
   case EPage::Sigils:return {297,37,191,57};
   case EPage::Moonwell:return {1014,35,213,60};
   case EPage::Pet:return {56,175,272,181};
   default:return {};
  }
 }
 struct FWatch
 {
  EPage Page=EPage::Off;
  bool Armed=false;
  bool Check(EPage Screen,AField& F,APlayerController& PC);
  bool Spell(AField& F,APlayerController& PC);
  bool Pet(AField& F,APlayerController& PC,int Id,int Skill);
 };
 void Draw(AFluxHUD& HUD,UCanvas& Canvas,const AField& F,EPage Page,int Id,FLinearColor Tone,const TCHAR* Detail=nullptr);
}
