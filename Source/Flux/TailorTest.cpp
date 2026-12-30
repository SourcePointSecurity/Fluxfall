#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxTailorTrial(AField& F,float Prior)
{
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGearStudio"))){
  extern void FluxGearTrial(AField&,float);
  FluxGearTrial(F,Prior);
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGlyphs"))){
  extern void FluxGlyphTrial(AField&,float);
  FluxGlyphTrial(F,Prior);
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAllies"))){
  extern void FluxAllyTrial(AField&,float);
  FluxAllyTrial(F,Prior);
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMedals"))){
  extern void FluxMedalTrial(AField&,float);
  FluxMedalTrial(F,Prior);
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxOutfits"))){
  extern void FluxOutfitTrial(AField&,float);
  FluxOutfitTrial(F,Prior);
  return;
 }
 auto* PC=CastChecked<APlayerController>(F.Controller);
 const float T=F.Clock;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Prior<When&&T>=When;};
 auto Press=[&](float When,FKey Key){
  if(At(When)||At(When+.07f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Tailor FAILED %.2f %s row=%d phase=%d wear=%d spin=%.1f"),T,What,F.Ward.Row,int(F.Deck.Fitting),int(F.Deck.Dressed),F.Deck.FittingYaw);
  }
 };
 auto Shot=[&](FString Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
 };
 if(T<.08f){
  F.P->PlateStock.Init(6,UndertowPlate::Count);F.P->Level=30;
  F.P->Plate=0;F.P->Lining=0;F.P->Hero=0;F.P->Alloy=1100;
 }
 F.Spawn=999;
 for(auto& Enemy:F.Bots){Enemy.Stun=99;Enemy.Attack=99;}
 auto Worn=[&](int Id){
  auto* Plate=F.Deck.Cuirass.Get();return Plate&&Plate->IsVisible()&&Plate->GetNumSections()>=6&&F.Deck.Fitted==Id;
 };
 if(At(.56f)){
  Check(F.Deck.Visible&&Worn(0)&&F.Deck.Selected==0,TEXT("equipped plate on title"));
  Shot(TEXT("TailorTitle"));
 }
 Press(.71f,EKeys::Gamepad_FaceButton_Bottom);
 Press(.93f,EKeys::Gamepad_DPad_Left);
 Press(1.11f,EKeys::Gamepad_LeftThumbstick);
 float Ax=0,Tilt=0;
 for(int I=0;I<6;++I){
  const float Start=1.32f+I*1.70f;
  if(I)Press(Start-.14f,(I&1)?EKeys::Gamepad_DPad_Right:EKeys::Gamepad_DPad_Down);
  if(I>0&&!(I&1))Press(Start-.23f,EKeys::Gamepad_DPad_Left);
  const int Row=I;
  Press(Start,I%2?EKeys::I:EKeys::Gamepad_RightThumbstick);
  if(At(Start+.38f)){
   Check(F.Deck.Fitting&&!F.Deck.Dressed&&F.DisplayGun->IsVisible()&&F.Ward.Row==Row&&F.DisplayGun->GetNumSections()>=6,TEXT("rotating plate detail"));
   Shot(FString::Printf(TEXT("TailorPlate%d"),I+1));
  }
  if(T>Start+.42f&&T<Start+.74f){Ax=.73f;Tilt=.91f;}
  if(At(Start+.78f))Check(F.Deck.FittingYaw>-2&&F.Deck.FittingTilt>11,TEXT("stick rotation"));
  Press(Start+.85f,EKeys::Gamepad_FaceButton_Top);
  Press(Start+.96f,EKeys::Gamepad_FaceButton_Bottom);
  if(At(Start+1.27f)){
   Check(Worn(Row)&&F.Deck.Dressed&&F.P->Plate==0&&F.P->Lining==0&&F.P->Alloy==1100,TEXT("composite fitting is read only"));
   Shot(FString::Printf(TEXT("TailorWear%d"),I+1));
  }
  Press(Start+1.40f,EKeys::Gamepad_FaceButton_Right);
 }
 for(auto Pair:{TPair<FKey,float>(EKeys::Gamepad_RightX,Ax),TPair<FKey,float>(EKeys::Gamepad_RightY,Tilt)})
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Pair.Key,Pair.Value,T-Prior,1,FPlatformTime::Cycles64()));
 if(At(11.58f)){
  Check(!F.Deck.Fitting&&!F.Deck.Visible&&F.Ward.Active&&F.P->Plate==0&&!F.DisplayGun->IsVisible(),TEXT("return to armor"));
  Shot(TEXT("TailorRack"));
 }
 Press(11.76f,EKeys::Escape);
 if(At(11.91f))Check(!F.Ward.Active&&F.Menu&&F.HeroPage,TEXT("return to Crew"));
 Press(11.98f,EKeys::Escape);
 if(At(12.14f))Check(F.Menu&&!F.HeroPage,TEXT("return to armory"));
 Press(12.20f,EKeys::Gamepad_Special_Right);
 if(At(12.48f)){
  Check(!F.Menu&&!F.Ward.Active&&F.Weapon->IsVisible()&&!F.Weapon->bHiddenInGame&&F.Eye->FieldOfView>85,TEXT("restore combat camera and weapon"));
  UE_LOG(LogTemp,Display,TEXT("Tailor complete %s views=14"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
}
#endif

