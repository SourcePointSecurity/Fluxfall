#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "Finish.h"

void FluxReceiverTest(AField& F,float Previous)
{
 const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicReceivers"));
 auto* PC=CastChecked<APlayerController>(F.Controller);
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 const float T=F.Clock;
 auto At=[&](float X){return Previous<X&&T>=X;};
 auto Check=[&](bool Pass,const TCHAR* Message){
  if(Pass)return;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("Receiver FAILED %s t=%.2f model=%d reload=%.3f ammo=%d aim=%.3f"),
   Message,T,F.P->Gun().Model,F.Reload,F.Ammo,F.Aim);
 };
 auto Capture=[&](const TCHAR* Key){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   FString Name=FString(Old?TEXT("Heritage"):TEXT("Receiver"))+Key+TEXT(".png");
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
  }
 };
 F.Spawn=999.f;
 for(auto& B:F.Bots){B.Stun=99;B.Attack=99;}
 auto Axis=[&](FKey Key,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Value,T-Previous,1,FPlatformTime::Cycles64()));
 };
 auto* Action=CastChecked<UProceduralMeshComponent>(F.GetDefaultSubobjectByName(TEXT("Action")));
 auto Choose=[&](int32 Model,int32 Style){
  int32 Id=0;
  while(Id<F.P->GunCount()&&F.P->Gun(Id).Model!=Model)++Id;
  if(Id==F.P->GunCount()){Check(false,TEXT("missing gun"));return;}
  F.P->Owned.AddUnique(Id);F.P->Equipped=Id;F.P->StyleBits|=1<<Style;
  F.P->Skins[Id]=Style;F.Equip();F.Fire=F.Reload=0;
  const bool HasSlide=!Old&&Model<=1;
  const bool Mechanical=!Old&&Model>=2&&Model<=4;
  Check(Enamel::HeroReady(Model)==HasSlide&&Enamel::ServiceReady(Model)==Mechanical&&
      F.Service.Active()==Mechanical&&F.Weapon->GetNumSections()>0&&
      (Action->GetNumSections()>0)==(HasSlide||Mechanical),TEXT("complete kit and matching action"));
 };
 if(At(.12f)){F.Ready=true;F.BlockTrigger=false;Choose(0,3);}
 Axis(EKeys::Gamepad_RightTriggerAxis,(T>.92f&&T<1.03f)||(T>2.96f&&T<3.11f)?.98f:0);
 Axis(EKeys::Gamepad_LeftTriggerAxis,(T>1.22f&&T<1.92f)||(T>6.18f&&T<6.91f)?.98f:0);
 if(At(.8f))Capture(TEXT("Kestrel"));
 if(At(.983f)){
  Check(F.Ammo<F.P->Magazine()&&(Old||Action->GetRelativeLocation().X<-.08),TEXT("Kestrel recoil travel"));
  Capture(TEXT("Impact"));
 }
 if(At(1.74f)){
  Check(F.Aim>.89f&&F.Hands.DebugState(F).Valid,TEXT("Kestrel sight alignment"));
  Capture(TEXT("Aim"));
 }
 if(At(2.14f)){Choose(1,4);F.Ammo=1;}
 if(At(2.77f))Capture(TEXT("Courier"));
 if(At(3.22f)){
  Check(F.Reload>0&&F.Ammo==0,TEXT("empty mag starts automatic reload"));
  Check(Old?FMath::Abs(Action->GetRelativeLocation().X)<.01:FMath::Abs(Action->GetRelativeLocation().X+3.16)<.04,TEXT("slide held open on empty"));
  Capture(TEXT("Lock"));
 }
 if(At(3.61f))Capture(TEXT("Exchange"));
 if(At(5.95f)){
  Check(F.Reload<=0&&F.Ammo==F.P->Magazine()&&FMath::Abs(Action->GetRelativeLocation().X)<.01,TEXT("closed after reload"));
  Capture(TEXT("Chamber"));
 }
 if(At(6.8f)){
  Check(F.Aim>.89f&&F.Hands.DebugState(F).Valid,TEXT("Courier sight alignment"));
  Capture(TEXT("Sight"));
 }
 if(At(7.24f)){
  Choose(2,0);
  Check(Old||F.Service.Pump()==0,TEXT("fresh pump after swap from Courier"));
  // Reed now has an action of its own. Continue to a receiver that
  // genuinely has no moving assembly to verify both actions are cleared.
  Choose(6,0);
  Check(!F.Service.Active()&&Action->GetNumSections()==0,TEXT("no stale slide or pump after swap"));
  UE_LOG(LogTemp,Display,TEXT("Receiver complete %s classic=%d views=8"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),int(Old));
  FPlatformMisc::RequestExit(false);
 }
}
#endif

