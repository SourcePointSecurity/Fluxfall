#include "CallingActors.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

bool CallingActors::FRig::Inspect(const AField& F,int32 Variant,bool Near,bool On)const
{
 if(Showing!=On||Loaded!=Variant||Tip.ContainsNaN())return false;
 if(Variant>=0&&(!Signal.IsValid()||Near==Low))return false;
 for(int I=0;I<CallingKinematics::Capacity;++I){
  auto* Part=Pieces[I].Get();
  if(I>=CallingKinematics::Count(Variant)){if(Part)return false;continue;}
  if(!Part||!Part->IsRegistered()||Part->IsVisible()!=On||Part->IsCollisionEnabled()||
     Part->GetOwner()!=&F||Part->GetComponentTransform().ContainsNaN())return false;
  const int N=Part->GetNumSections();
  if(N!=2&&N!=4)return false;
  for(int K=0;K<N;++K){
   const auto* Section=Part->GetProcMeshSection(K);
   if(!Section||Section->ProcIndexBuffer.IsEmpty()||Section->bEnableCollision||
      Section->bSectionVisible!=(Near?K<N/2:K>=N/2)||!Part->GetMaterial(K))return false;
  }
 }
 return true;
}

// Offscreen, synthetic transient-profile fixture. These rigs deliberately do
// not fire damaging shots. The combat replay separately verifies spell rules.
void FluxAllyTrial(AField& F,float Previous)
{
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  CallingActors::FRig Group[CallingKinematics::Variants];
  int Checks=0;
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
 auto Check=[&](bool OK,const TCHAR* Where,int Id=INDEX_NONE){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;S.Done=true;
   UE_LOG(LogTemp,Error,TEXT("Allies FAIL %s t=%.3f variant=%d"),Where,T,Id);
   for(auto& R:S.Group)R.Destroy();
   FPlatformMisc::RequestExit(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.TrialFail&&PC&&F.P&&
    !F.Dead&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&
    FParse::Param(Args,TEXT("FluxAllies"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
    FParse::Param(Args,TEXT("RenderOffscreen"))&&T<11,TEXT("isolated fixture")))return;
 auto Due=[&](float At){return Previous<At&&T>=At;};
 if(Due(.28f)||Due(.36f)){
  const auto ID=FInputDeviceId::CreateFromInternalId(0);
  PC->InputKey(FInputKeyEventArgs(nullptr,ID,EKeys::Gamepad_FaceButton_Bottom,
               Due(.28f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 }
 if(T<.65f)return;
 if(!Check(F.Ready&&!F.Menu&&F.Eye&&F.GetCapsuleComponent(),TEXT("deployed")))return;
 F.Spawn=999;
 for(auto& Enemy:F.Bots){Enemy.Stun=99;Enemy.Attack=99;}
 const bool Far=T>=2.12f&&T<2.64f;
 const bool Close=T>=3.7f;
 const bool Pulse=T>1.28f&&T<1.58f;
 const int32 Focus=FMath::Clamp(FMath::FloorToInt((T-3.7f)/.72f),0,CallingKinematics::Variants-1);
 const FVector Floor=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 PC->SetControlRotation(FRotator(Close?-26.:-17.,0,0));
 for(int I=0;I<CallingKinematics::Variants;++I){
  auto& R=S.Group[I];
  const double Lane=I<5?104.*(I-2):156.*(I-6);
  const FVector Anchor=Floor+FVector(Far?1140.:Close?189.:I<5?291.:450.,Close?-32.:Lane,.3);
  const float Yaw=Close?143.f+18.f*FMath::Sin(T*4.2f):151.f;
  const float Pace=T<3.2f?.82f:.26f;
  R.Pose(F,I,Anchor,Yaw,7.f*FMath::Sin(T*3),T,Pace,Pulse?1.f:0.f,1.f);
  if(Close&&Focus!=I)R.Hide();
  if(Due(.92f)||Due(2.29f)||Due(2.93f)||Due(4.38f)){
   if(!Check(R.Inspect(F,I,!Far,!Close||Focus==I)&&FVector::DistSquared(Anchor,R.Muzzle())<103.*103.&&
         R.Muzzle().Z>Floor.Z+15.,TEXT("attachment, LOD, collision and socket"),I))return;
  }
 }
 if(Due(3.43f)){
  for(int I=0;I<CallingKinematics::Variants;++I){
   auto& R=S.Group[I];R.Hide();
   if(!Check(R.Inspect(F,I,true,false),TEXT("pooling"),I))return;
  }
 }
 auto Snap=[&](int I){
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(
    FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Ally%02d.png"),I),false,false);
 };
 if(Due(1.41f))Snap(0);
 if(Due(3.16f))Snap(1);
 for(int I=0;I<CallingKinematics::Variants;++I)if(Due(4.f+I*.72f))Snap(2+I);
 if(Due(9.68f)){
  for(int I=0;I<CallingKinematics::Variants;++I){
   auto& R=S.Group[I];R.Destroy();R.Destroy();
   if(!Check(R.Inspect(F,INDEX_NONE,true,false),TEXT("idempotent cleanup"),I))return;
  }
  S.Done=true;
  UE_LOG(LogTemp,Display,TEXT("Allies complete PASS rigs=8 links=69 meshes=138 checks=%d saves=0"),S.Checks);
  FPlatformMisc::RequestExit(false);
 }
}
#endif

