#include "CallingGlyphs.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

bool CallingGlyphs::FPlate::Inspect(const AField& F,int32 ArtID,bool On)const
{
 if(Showing!=On||Loaded!=ArtID)return false;
 if(ArtID==INDEX_NONE)return !Signal.IsValid()&&!Parts[0].IsValid()&&!Parts[1].IsValid();
 if(!Signal.IsValid()||LightStep<0)return false;
 for(auto& Link:Parts){
  auto* Part=Link.Get();
  if(!Part||!Part->IsRegistered()||Part->IsVisible()!=On||Part->IsCollisionEnabled()||
     Part->GetOwner()!=&F||Part->GetComponentTransform().ContainsNaN()||
     Part->GetNumSections()!=2||Part->GetMaterial(1)!=Signal.Get()||Part->CastShadow)return false;
  for(int K=0;K<2;++K){
   const auto* Section=Part->GetProcMeshSection(K);
   if(!Section||Section->ProcIndexBuffer.IsEmpty()||Section->bEnableCollision||
      !Section->bSectionVisible||!Part->GetMaterial(K))return false;
  }
 }
 auto* Inner=Parts[0].Get();auto* Outer=Parts[1].Get();
 if(!Inner->GetComponentLocation().Equals(Outer->GetComponentLocation(),.01)||
    !Inner->GetForwardVector().Equals(Outer->GetForwardVector(),.001))return false;
 if(F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25){
  if(!Inner->GetComponentQuat().Equals(Outer->GetComponentQuat(),.001))return false;
 }
 return true;
}

// Offscreen cast studio. Rebind three pooled plates through the whole roster,
// checking all hardware combinations with and without motion. No rewards.
void FluxGlyphTrial(AField& F,float Previous)
{
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  CallingGlyphs::FPlate Group[3];
  TSet<FString> Centers,Rings;
  int Checks=0,Page=0,Frames=0;
  float Next=.98f;
  bool Done=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){
  for(auto& R:S.Group)R.Destroy();
  S={};S.Owner=&F;
 }
 if(S.Done)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 const float T=F.Clock;
 // Each sheet must stay visible for its full hold and three frames.
 // AField caps a single game tick at 50 ms, including offscreen tests.
 constexpr float SheetHold=.32f;
 constexpr float Deadline=5.f+float(FluxClasses::Count)*(SheetHold+.05f);
 auto Check=[&](bool OK,const TCHAR* Where,int Id=INDEX_NONE){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;S.Done=true;
   UE_LOG(LogTemp,Error,TEXT("Glyphs FAIL %s t=%.3f power=%d"),Where,T,Id);
   for(auto& R:S.Group)R.Destroy();
   FPlatformMisc::RequestExit(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.TrialFail&&PC&&F.P&&
    !F.Dead&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&
    FParse::Param(Args,TEXT("FluxGlyphs"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
    FParse::Param(Args,TEXT("RenderOffscreen"))&&T<Deadline,TEXT("isolated fixture")))return;
 auto Due=[&](float At){return Previous<At&&T>=At;};
 if(Due(.28f)||Due(.36f)){
  const auto ID=FInputDeviceId::CreateFromInternalId(0);
  PC->InputKey(FInputKeyEventArgs(nullptr,ID,EKeys::Gamepad_FaceButton_Bottom,
               Due(.28f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 }
 if(T<.65f)return;
 if(!Check(F.Ready&&!F.Menu&&F.Eye,TEXT("deployed")))return;
 PC->SetControlRotation(FRotator::ZeroRotator);
 F.Spawn=999;
 for(auto& Enemy:F.Bots){Enemy.Stun=99;Enemy.Attack=99;}
 const FVector Eye=F.Eye->GetComponentLocation();
 if(S.Page>=FluxClasses::Count){
  if(!Check(S.Centers.Num()==FluxArts::Count&&S.Rings.Num()==18&&CallingGlyphs::Mark(-1).IsEmpty()&&CallingGlyphs::Ring(FluxArts::Count).IsEmpty(),TEXT("inventory")))return;
  for(auto& R:S.Group){
   R.Pose(F,FluxArts::Count,Eye,FVector::UpVector,0.f,1.f,1.f);
   if(!Check(!R.Visible(),TEXT("invalid id hides")))return;
   R.Destroy();R.Destroy();
   if(!Check(R.Inspect(F,INDEX_NONE,false),TEXT("idempotent cleanup")))return;
  }
  S.Done=true;
  UE_LOG(LogTemp,Display,TEXT("Glyphs complete PASS centers=%d rings=18 checks=%d saves=0"),S.Centers.Num(),S.Checks);
  FPlatformMisc::RequestExit(false);return;
 }
 for(int I=0;I<3;++I){
  auto& R=S.Group[I];const int ID=3*S.Page+I;
  const FVector At=Eye+FVector(180.,77.*(I-1),6.);
  const FVector Normal=(Eye-At).GetSafeNormal();
  if(S.Frames==0){
   S.Centers.Add(CallingGlyphs::Mark(ID));S.Rings.Add(CallingGlyphs::Ring(ID));
   {
    TGuardValue<float> Quiet(F.Tune[6],0.f);
    R.Pose(F,ID,At,FVector::UpVector,118.f,1.26f,.4f);
    if(!Check(R.Inspect(F,ID,true),TEXT("quiet and ground-facing"),ID))return;
   }
   R.Hide();R.Hide();
   if(!Check(R.Inspect(F,ID,false),TEXT("return to pool"),ID))return;
   R.Pose(F,ID,At,FVector::ZeroVector,0.f,1.f,1.f);
   if(!Check(!R.Visible(),TEXT("missing normal"),ID))return;
  }
  R.Pose(F,ID,At,Normal,137.f*T,1.29f,.5f+.47f*FMath::Cos(T*4.8f));
  if(!Check(R.Inspect(F,ID,true),TEXT("visible surface, bearing, lamp, collision"),ID))return;
 }
 ++S.Frames;
 if(T>=S.Next&&S.Frames>=3){
  if((S.Page==0||S.Page==8||S.Page==15||S.Page==21||S.Page==22||S.Page==24||S.Page==49||S.Page==72||S.Page==95)&&FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    FString::Printf(TEXT("Glyph%02d.png"),S.Page),false,false);
  S.Next=T+SheetHold;S.Frames=0;++S.Page;
 }
}
#endif
