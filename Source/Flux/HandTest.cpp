#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "HandRig.h"
#include "Hero.h"
#include "Finish.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#endif

void AField::HandTest(float Previous){
#if !UE_BUILD_SHIPPING
 auto Cross=[&](float Time){return Previous<Time&&Clock>=Time;};
 auto* PC=CastChecked<APlayerController>(Controller);
 auto Capture=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){TrialFail=true;UE_LOG(LogTemp,Error,TEXT("HandTrial FAILED %s t=%.3f model=%d"),What,Clock,P->Gun().Model);}
 };
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float Time,FKey Key){
  if(Cross(Time)||Cross(Time+.067f))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Cross(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Key,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Value,Clock-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Choose=[&](int Type){
  int Id=0;while(Id<P->GunCount()&&P->Gun(Id).Model!=Type)++Id;
  if(Id==P->GunCount()){Check(false,TEXT("no gun found"));return;}
  P->Owned.AddUnique(Id);P->Equipped=Id;Equip();
  FillMag();Kick=Cast=Swap=0;
 };
 Ready=true;Spawn=999;BossPending=false;Left=5;HP=P->MaxHP();ToastTime=0;
 if(Cross(.05f)){
  P->Hero=Crew::Tern;BadgeSwap();
  // Keep the real magazine transform and hierarchy. Verify every registered component.
  for(int M=0;M<Highwater::ModelCount;++M){
   Choose(M);
   auto State=Hands.DebugState(*this);
   Check(State.Valid&&State.Model==M&&State.VisibleMeshes==(State.Style==INDEX_NONE?5:6)&&State.Built==FFluxHandRig::Count,TEXT("built held mesh set"));
   Check(Badge->GetNumSections()>0&&Weapon->GetNumSections()>0,TEXT("bare frame and receiver pin loaded"));
   for(float T:{.16f,.28f,.46f,.52f,.69f}){
    Hands.DebugPose(*this,T,0,1.f);State=Hands.DebugState(*this);
    Check(State.Valid&&FMath::Abs(State.TriggerYaw+10.)<.03,TEXT("finger bends independently"));
    if(M==35){
     const auto& Palm=HandParts[FFluxHandRig::Pair];
     Check(GlassView.Paired()&&Palm->GetRelativeScale3D().Y<0&&State.Wrist.Y<0&&
      Palm->GetRelativeLocation().Equals(GlassView.Support().GetTranslation(),.01),TEXT("mirrored palm follows paired gun"));
    }else if(M!=1&&(M!=2||Enamel::ServiceReady(2)))Check(State.ContactError<.01,TEXT("grip follows actual magazine"));
   }
   if(M>=2&&M<=4&&Enamel::ServiceReady(M)){
    const auto OldMag=ReloadMag->GetRelativeTransform();
    const FTransform Shift(FRotator(-18,9,-12),FVector(-6,3,-27));
    ReloadMag->SetRelativeTransform(Shift);
    Hands.DebugPose(*this,.43f,0,0);
    State=Hands.DebugState(*this);
    const auto Gripper=M==3?FFluxHandRig::Box:FFluxHandRig::Load;
    const FVector Socket=M==3?FVector(12,-14.38,-17.05):M==4?FVector(6.46,-5.04,-11.98):FVector(8.42,-5.15,-8.43);
    Check(State.Valid&&State.LeftMesh==FFluxHandRig::Asset(Gripper)&&State.ContactError<.01&&
       HandParts[Gripper]->GetRelativeTransform().Equals(FTransform(Shift.GetRotation(),Shift.TransformPosition(Socket)),.001),
       TEXT("service gripper independent magazine contact"));
    ReloadMag->SetRelativeTransform(OldMag);
    Hands.DebugPose(*this,0,0,0);
    const auto Support=M==4?FFluxHandRig::Vertical:FFluxHandRig::Cradle;
    const FVector Rest=M==4?Service.Fold().TransformPosition(FVector(16.58,-5.99,-7.07)):
       M==3?FVector(32,-8.415,-4.86):FVector(32+Service.Pump(),-8.51,-5.495);
    Check(Hands.DebugState(*this).LeftMesh==FFluxHandRig::Asset(Support)&&HandParts[Support]->GetRelativeLocation().Equals(Rest,.001),
        TEXT("service moving support contact"));
    UE_LOG(LogTemp,Display,TEXT("HandTrial service model=%d gripper=%s error=%.5f cm"),M,*State.LeftMesh,State.ContactError);
   }
   Hands.Cue(FFluxHandRig::Cup);Hands.DebugPose(*this,0,.2f,0);
   State=Hands.DebugState(*this);
   Check(State.Valid&&State.LeftMesh==FFluxHandRig::Asset(FFluxHandRig::Cup)&&FMath::Abs(State.TriggerYaw)<.01,TEXT("spell pose and relaxed finger"));
   Hands.Reset(*this);State=Hands.DebugState(*this);
   Check(State.Valid&&State.LeftMesh!=FFluxHandRig::Asset(FFluxHandRig::Cup),TEXT("returns to grip"));
  }
  Check(HandParts.Num()==FFluxHandRig::Capacity,TEXT("components reused across all gun swaps"));
  for(int I=0;I<Crew::Count;++I){
   P->Hero=I;BadgeSwap();
   Check(Badge->GetNumSections()>0&&Hands.DebugState(*this).Valid,TEXT("operator trim and pin"));
  }
  P->Hero=Crew::Tern;BadgeSwap();Choose(22);
  PC->SetControlRotation(FRotator(-8,0,0));
 }
 Axis(EKeys::Gamepad_RightTriggerAxis,Clock>.66f&&Clock<.77f?1.f:0.f);
 if(Cross(.52f))Capture(TEXT("GripTern"));
 if(Cross(.74f)){
  auto State=Hands.DebugState(*this);
  Check(State.Valid&&State.TriggerYaw<-.2&&Ammo<P->Magazine(),TEXT("controller shot and finger move"));
  Capture(TEXT("GripTrigger"));
 }
 Tap(1.12f,EKeys::Gamepad_FaceButton_Left);
 if(Clock>1.2f&&Clock<4.1f&&Reload>0){
  const float T=1-Reload/P->ReloadTime();
  const auto State=Hands.DebugState(*this);
  if(T>.20f&&T<.33f&&TrialStep==0){
   Check(State.Valid&&State.ContactError<.01,TEXT("ejected magazine moves in hand"));
   Capture(TEXT("GripRelease"));TrialStep=1;
  }
  if(T>.653f&&T<.70f&&TrialStep==1){
   Check(State.Valid&&State.ContactError<.01,TEXT("incoming magazine moves in hand"));
   Capture(TEXT("GripInsert"));TrialStep=2;
  }
 }
 if(Cross(4.14f)){
  Check(TrialStep==2&&!Firing&&Ammo==P->Magazine(),TEXT("completed mechanical reload"));
  HP=P->MaxHP()*.5f;Heal=0;
 }
 if(Clock>4.13f&&Clock<4.35f)HP=P->MaxHP()*.5f;
 Tap(4.24f,EKeys::Gamepad_LeftShoulder);
 if(Cross(4.46f)){
  Check(Heal>0&&Hands.DebugState(*this).LeftMesh==FFluxHandRig::Asset(FFluxHandRig::Cup),TEXT("heal gesture"));
  Capture(TEXT("GripHeal"));
 }
 Tap(4.98f,EKeys::Gamepad_RightShoulder);
 if(Cross(5.2f)){
  Check(Pulse>0&&Hands.DebugState(*this).LeftMesh==FFluxHandRig::Asset(FFluxHandRig::CastOpen),TEXT("Nova open palm"));
  Capture(TEXT("GripNova"));
 }
 if(Cross(5.82f)){P->Hero=Crew::Briar;BadgeSwap();Choose(21);}
 Axis(EKeys::Gamepad_LeftTriggerAxis,Clock>6.1f&&Clock<6.95f?1.f:0.f);
 if(Cross(6.65f)){
  Check(Aim>.8f&&Hands.DebugState(*this).Valid,TEXT("ADS rig valid"));
  Capture(TEXT("GripBriar"));
 }
 if(Cross(7.24f)){
  UE_LOG(LogTemp,Display,TEXT("HandTrial complete %s models=%d operators=%d built=%d"),TrialFail?TEXT("FAIL"):TEXT("PASS"),Highwater::ModelCount,Crew::Count,Hands.DebugState(*this).Built);
  FPlatformMisc::RequestExit(false);
 }
#endif
}

