#include "Field.h"
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void FluxFlightTest(AField& F,float Prev)
{
 static int32 Seen=0,Views=0;
 const float Now=F.Clock;
 auto End=[&](const TCHAR* Failure){
  if(Failure){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("FlightDeck FAIL %s t=%.3f selected=%d shown=%d live=%d"),Failure,Now,F.Deck.Selected,F.Deck.Shown,F.P?F.P->Hero:-1);
  }else{
   UE_LOG(LogTemp,Display,TEXT("FlightDeck complete PASS operators=%d views=%d"),Seen,Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
  End(TEXT("offscreen test profile required"));return;
 }
 auto* PC=CastChecked<APlayerController>(F.GetController());
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Due=[&](float T){return Prev<T&&T<=Now;};
 auto Press=[&](FKey K,float T){
  if(Due(T)||Due(T+.078f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Due(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Shot=[&](const FString& Name){
  ++Views;
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
 };
 auto Check=[&](bool Ok,const TCHAR* Message){
  if(!Ok)End(Message);
  return Ok;
 };
 if(Prev<=0){Seen=Views=0;F.P->Hero=0;}
 for(int32 I=0;I<Crew::Count;I++){
  const float Start=I*.43f;
  if(I>=16&&!Check(Afterimage::Available(I),TEXT("Furnace rig available")))return;
  if(I>0)Press(I%2?EKeys::Gamepad_RightShoulder:EKeys::Gamepad_DPad_Right,Start+.01f);
  if(Due(Start+.355f)){
   if(!Check(!F.Ready&&F.Deck.Visible&&F.Deck.Selected==I&&F.Deck.Shown==I&&F.P->Hero==0&&
    F.DisplayGun->IsVisible()&&F.DisplayGun->GetNumSections()>=6&&F.Weapon->bHiddenInGame&&
    FMath::IsNearlyEqual(F.Eye->FieldOfView,56.f),TEXT("operator preview or campaign isolation")))return;
   if(I>=Crew::Lyra&&!Check(F.Deck.Drive.IsValid()&&F.Deck.Drive->IsVisible()&&F.Deck.Mechanism==I&&F.Deck.Drive->GetNumSections()>0,TEXT("spinning ornament")))return;
   if(Afterimage::Available(I)){
    if(I>=14){
     using namespace Afterimage;
     static const TCHAR* const DeckIds[]={TEXT("deck_kora"),TEXT("deck_vale"),TEXT("deck_juno"),TEXT("deck_cairn"),TEXT("deck_rill"),TEXT("deck_orris"),TEXT("deck_suri"),TEXT("deck_kest")};
     static_assert(UE_ARRAY_COUNT(DeckIds)==Crew::Count-14);
     if(!Check(I-14<int32(UE_ARRAY_COUNT(DeckIds)),TEXT("operator coverage")))return;
     const TCHAR* Expected=DeckIds[I-14];
     if(!Check(FCString::Strcmp(Mesh(I,Body),Expected)==0,TEXT("operator torso")))return;
     for(int32 M=0;M<3;++M){
      FTransform A[JointCount],B[JointCount];
      Pose(I,EMove(M),0.f,A);Pose(I,EMove(M),.295f,B);
      if(!Check(!A[Afterimage::Device].Equals(B[Afterimage::Device],.01),TEXT("operator gesture movement")))return;
      for(int32 J=0;J<JointCount;++J)
       if(!Check(*Mesh(I,J)&&!B[J].ContainsNaN()&&B[J].GetRotation().IsNormalized(),TEXT("operator socket")))return;
     }
    }
    if(!Check(F.Deck.CastRig.Last==I,TEXT("operator rig binding")))return;
    for(int32 J=Afterimage::UpperL;J<=Afterimage::Waist;++J){
     auto* C=F.Deck.CastRig.Part[J].Get();
     if(!Check(C&&C->IsRegistered()&&C->IsVisible()&&C->GetNumSections()>0&&
       C->GetAttachParent()==F.DisplayGun.Get()&&!C->IsCollisionEnabled()&&!C->GetRelativeTransform().ContainsNaN(),TEXT("operator part")))return;
    }
   }
   ++Seen;Shot(TEXT("Deck")+FString(Crew::Name(I)));
  }
 }
 constexpr float After=.43f*Crew::Count;
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightX,(Now>After+0.13f&&Now<After+1.33f)?.98f:0.f,Now-Prev,1,FPlatformTime::Cycles64()));
 if(Due(After+1.25f)){
  if(!Check(F.Deck.Yaw>91.f&&F.P->Hero==0,TEXT("inspect rotation")))return;
  Shot(TEXT("DeckDetail"));
 }
 Press(EKeys::Gamepad_RightShoulder,After+1.45f);
 Press(EKeys::Gamepad_LeftShoulder,After+1.77f);
 if(Due(After+1.66f)&&!Check(F.Deck.Selected==0,TEXT("wrap forward")))return;
 if(Due(After+1.99f)&&!Check(F.Deck.Selected==Crew::Count-1,TEXT("wrap backward")))return;
 Press(EKeys::Gamepad_Special_Left,After+2.15f);
 if(Due(After+2.38f)&&!Check(F.Settings&&!F.Deck.Visible&&F.P->Hero==0,TEXT("settings")))return;
 Press(EKeys::Gamepad_FaceButton_Right,After+2.49f);
 Press(EKeys::Gamepad_FaceButton_Left,After+2.83f);
 if(Due(After+3.05f)&&!Check(F.Proof.Picker&&!F.Deck.Visible,TEXT("range picker")))return;
 Press(EKeys::Gamepad_FaceButton_Right,After+3.19f);
 Press(EKeys::Gamepad_FaceButton_Right,After+3.55f);
 if(Due(After+3.79f)&&!Check(F.ConfirmQuit&&F.P->Hero==0,TEXT("save and quit prompt")))return;
 Press(EKeys::Gamepad_FaceButton_Right,After+3.92f);
 if(Due(After+4.25f)&&!Check(F.Deck.Selected==Crew::Count-1&&F.Deck.Visible&&F.P->Hero==0,TEXT("return to preview")))return;
 Press(EKeys::Gamepad_FaceButton_Top,After+4.31f);
 if(Due(After+4.57f)){
  if(!Check(F.Practice&&F.Story&&F.Story->Hero==0&&F.P->Hero==Crew::Count-1&&!F.Deck.Visible,TEXT("Gauntlet preview copy")))return;
  F.ReturnHome();return;
 }
 if(Due(After+4.98f)&&!Check(!F.Practice&&!F.Ready&&F.Deck.Visible&&F.Deck.Selected==0&&F.P->Hero==0,TEXT("campaign restored")))return;
 Press(EKeys::Gamepad_LeftShoulder,After+5.08f);
 Press(EKeys::Gamepad_FaceButton_Bottom,After+5.56f);
 if(Due(After+6.02f)){
  const auto* Wall=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall")));
  if(!Check(F.Ready&&!F.Menu&&!F.Practice&&!F.Deck.Visible&&F.P->Hero==Crew::Count-1&&!F.DisplayGun->IsVisible()&&
   !F.Weapon->bHiddenInGame&&F.Weapon->IsVisible()&&Wall&&!Wall->IsVisible()&&
   F.Deck.Rim.IsValid()&&F.Deck.Rim->Intensity==0&&F.Bench->Intensity==0&&F.Eye->FieldOfView>90.f,
   TEXT("deploy and restore camera")))return;
  if(!Check(F.Deck.CastRig.Last==INDEX_NONE,TEXT("operator rig restored")))return;
  Shot(TEXT("DeckDeployed"));
 }
 if(Now>After+6.40f&&!FScreenshotRequest::IsScreenshotRequested()){
  if(!Check(Seen==Crew::Count&&Views==Crew::Count+2,TEXT("view count")))return;
  End(nullptr);
 }
}
#endif
