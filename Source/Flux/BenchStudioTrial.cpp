#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxStudioTrial(AField& F,APlayerController& PC,float Before)
{
 using namespace BenchRules;
 struct FTrack {
  int Views=0,Checks=0,Family=-1,Gun=0,Ammo=0,Seen=0,Old=-1;
  int64 Original=0;
  bool Stopped=false;
  TArray<uint8> Data;
 };
 static FTrack R;
 if(R.Stopped)return;
 auto& D=F.BenchDesk;
 auto& S=D.Studio;
 const float T=F.Clock;
 auto End=[&](bool OK){
  F.TrialFail|=!OK;R.Stopped=true;
  UE_LOG(LogTemp,Display,TEXT("BenchStudio complete %s checks=%d families=%d views=%d"),OK?TEXT("PASS"):TEXT("FAIL"),R.Checks,R.Seen,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Test=[&](bool OK,const TCHAR* Description){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("BenchStudio FAIL %s t=%.2f gun=%d family=%d open=%d active=%d slot=%d item=%d draft=%lld shown=%lld compare=%d zoom=%.2f yaw=%.2f"),
     Description,T,D.Gun,R.Family,D.Active,S.Active,D.Slot,D.Item,D.Draft,S.Showing,S.Compare,S.Zoom,S.Yaw);
   End(false);
  }
  return OK;
 };
 auto Snap=[&](FString Name){
  ++R.Views;
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(
   FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Studio")+Name+TEXT(".png")),false,false);
 };
 constexpr float SweepStart=4.56f,FamilyBeat=.19f;
 constexpr float Deadline=SweepStart+FamilyBeat*Highwater::ModelCount+1.f;
 if(!Test(F.Test&&F.TrialMode&&!F.Automation&&F.P&&T<Deadline&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&
  FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&F.P->SaveRevision()==0,TEXT("isolated command")))return;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float Time){return Before<Time&&T>=Time;};
 auto Tap=[&](FKey K,float Time){
  if(At(Time)||At(Time+.074f))PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float Time,int X,int Y){
  if(!At(Time))return;
  F.Pointer.Synthetic=true;F.Pointer.Px=X;F.Pointer.Py=Y;F.Pointer.Inject=true;
 };
 auto Pack=[&](){TArray<uint8> Data;UGameplayStatics::SaveGameToMemory(F.P.Get(),Data);return Data;};
 if(At(.22f)){
  F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
  F.Proof.Setup.Lane=3;F.Proof.Restart(F);
  F.P->Bench.Range();F.P->QuickEnabled=false;
  R.Original=Set(Set(Set(0x122332,Optic,8),Reticle,8),Tint,2);
  if(!Test(F.Proof.Active&&F.Proof.Loan&&F.P!=F.Story&&F.P->Bench.Fit(*F.P,0,R.Original)&&F.P->Equip(0),TEXT("loan kit")))return;
  F.Equip();F.FillMag();F.ToastTime=F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=0;
  R.Ammo=F.Ammo;
 }
 if(T<.28f)return;
 Tap(EKeys::N,.49f);
 if(At(.68f)){
  if(!Test(D.Active&&D.Gun==0&&F.Menu&&D.Draft==R.Original,TEXT("live gun draft")))return;
  R.Data=Pack();
 }
 Tap(EKeys::Gamepad_Special_Right,.8f);
 auto Valid=[&](){
  if(!Test(S.Active&&S.Rim.IsValid()&&F.DisplayGun->IsVisible()&&!F.Weapon->IsVisible()&&S.Limits.IsValid&&
    S.Showing>=0&&F.DisplayGun->GetRelativeScale3D().X>0&&!F.DisplayGun->GetRelativeTransform().ContainsNaN(),
    TEXT("finite pose and lamp")))return false;
  for(int I=0;I<7;++I){
   auto* C=S.Parts[I].Get();
   const bool Visible=I<6?Read(S.Showing,I)>0:F.P->PrismPart(D.Gun,0)==0;
   if(!Test(C&&C->GetAttachParent()==F.DisplayGun&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!C->CastShadow&&
     C->IsVisible()==Visible&&(!Visible||C->GetNumSections()>0)&&!C->GetRelativeTransform().ContainsNaN(),TEXT("preview parts")))return false;
  }
  for(int I=0;I<FWorkshopRig::AuxCount;++I){
   auto* C=S.Parts[8+I].Get();
   const bool Visible=Read(S.Showing,Legacy+I)>0;
   if(!Test(C&&C->GetAttachParent()==F.DisplayGun&&!C->IsCollisionEnabled()&&!C->CastShadow&&C->IsVisible()==Visible&&
      (!Visible||(C->GetNumSections()>0&&C->GetRelativeTransform().Equals(FWorkshopRig::AuxSocket(F.P->Gun(D.Gun).Model,I),.001))),
      TEXT("receiver mechanism in 3D comparison")))return false;
  }
  return true;
 };
 if(At(1.06f)){if(!Valid())return;Snap(TEXT("Assembly"));}
 Tap(EKeys::Gamepad_DPad_Right,1.16f);Tap(EKeys::Gamepad_DPad_Right,1.31f);
 Tap(EKeys::Gamepad_FaceButton_Left,1.42f);
 if(T>1.42f&&T<2.f)PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightX,T<1.8f?.8f:0.f,T-Before,1,FPlatformTime::Cycles64()));
 if(At(2.09f)){
  if(!Valid()||!Test(S.Yaw>89&&S.Zoom>.94f&&D.Item==1&&D.Draft==R.Original&&D.Proposal!=D.Draft,TEXT("rotation and close view")))return;
  Snap(TEXT("Iron"));
 }
 Tap(EKeys::Gamepad_FaceButton_Top,2.28f);
 if(At(2.51f)){
  if(!Test(S.Compare&&S.Showing==R.Original&&D.Item==1,TEXT("hold comparison without losing candidate")))return;
  Snap(TEXT("Compare"));
 }
 Click(2.63f,714,664);Click(2.82f,368,656);Tap(EKeys::Gamepad_FaceButton_Bottom,3.03f);
 if(At(3.32f)){
  if(!Test(!S.Compare&&S.Zoom<.06f&&D.Draft==D.Proposal&&D.Draft!=R.Original&&Pack()==R.Data,TEXT("draft never installed")))return;
  Snap(TEXT("Draft"));
 }
 Tap(EKeys::Gamepad_FaceButton_Right,3.53f);
 if(At(3.74f)){
  if(!Test(D.Active&&!S.Active&&!S.Rim.IsValid()&&D.Showroom.Stage.Active&&D.Showroom.Stage.Showing==D.Proposal&&
    F.DisplayGun->IsVisible()&&!F.Weapon->IsVisible()&&F.Ammo==R.Ammo&&Pack()==R.Data,
   TEXT("docked preview resumes without changing inventory")))return;
  Snap(TEXT("Dock"));
 }
 Click(3.95f,182,68);
 if(At(4.22f)&&!Valid())return;
 Tap(EKeys::I,4.34f);
 if(T<SweepStart)return;
 if(R.Family<0){
  if(!Test(!S.Active&&D.Active,TEXT("keyboard closes preview")))return;
  R.Family=0;
 }
 const int Family=FMath::FloorToInt((T-SweepStart)/FamilyBeat);
 if(Family>=Highwater::ModelCount){
  if(!Test(R.Seen==Highwater::ModelCount&&S.Active&&Pack()==R.Data,TEXT("all gun families unchanged")))return;
  S.End(F);D.End(F,PC);
  if(!Test(!D.Active&&!S.Active&&!F.DisplayGun->IsVisible()&&F.P->Bench.Get(0)==R.Original&&F.Ammo==R.Ammo&&!F.SaveFail,
    TEXT("end inspection in range")))return;
  End(true);return;
 }
 if(Family!=R.Old){
  if(S.Active)S.End(F);
  R.Family=R.Old=Family;
  int Gun=0;
  while(Gun<F.P->GunCount()&&F.P->Gun(Gun).Model!=Family)++Gun;
  if(!Test(Gun<F.P->GunCount()&&F.P->Owned.Contains(Gun),TEXT("owned model")))return;
  D.Gun=Gun;D.Draft=Set(Set(0x112121,Reticle,1+Family%8),Tint,1+(Family*7)%8);
  D.Draft=Set(D.Draft,Legacy+Family%FWorkshopRig::AuxCount,1+(Family/FWorkshopRig::AuxCount)%8);
  D.Slot=Optic;D.Item=1+(Family*5)%8;D.Refresh(F);S.Enter(F);
  ++R.Seen;
  if(!Valid())return;
 }
 if(At(SweepStart+FamilyBeat*Family+.128f)&&(Family==1||Family==5||Family==6||Family==21||Family==35||Family==57||Family==59||Family==60))
  Snap(FString::Printf(TEXT("Family%02d"),Family));
}
#endif
