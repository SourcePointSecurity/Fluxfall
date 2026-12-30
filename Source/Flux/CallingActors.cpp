#include "CallingActors.h"
#include "Field.h"
#include "EscortMetal.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace CallingActors
{
void FRig::Destroy()
{
 for(auto& Link:Pieces){
  if(auto* Part=Link.Get())Part->DestroyComponent();
  Link.Reset();
 }
 Signal.Reset();
 Loaded=LightStep=INDEX_NONE;
 Low=Showing=false;
 Tip=FVector::ZeroVector;
}

void FRig::Hide()
{
 if(!Showing)return;
 for(auto& Link:Pieces)if(auto* Part=Link.Get())Part->SetVisibility(false);
 Showing=false;
}

bool FRig::Bind(AField& F,int32 Variant)
{
 const int32 Count=CallingKinematics::Count(Variant);
 if(!Count||!IsValid(F.GetRootComponent())||!F.GetWorld())return false;
 if(Loaded==Variant&&Signal.IsValid()&&Pieces[0].IsValid()&&Pieces[0]->GetOwner()==&F)return true;
 // A damaged art file should never trigger another disk read every frame.
 if(Loaded==-2-Variant)return false;
 Destroy();
 auto Fail=[&](){
  Destroy();Loaded=-2-Variant;
  UE_LOG(LogTemp,Display,TEXT("Summon %d unavailable, keeping combat active"),Variant);
  return false;
 };
 auto* Shader=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
 if(!Shader)return Fail();
 Signal=UMaterialInstanceDynamic::Create(Shader,&F);
 if(!Signal.IsValid())return Fail();
 for(int32 I=0;I<Count;++I){
  auto* Part=NewObject<UProceduralMeshComponent>(&F);
  Pieces[I]=Part;
  Part->SetupAttachment(F.GetRootComponent());
  Part->SetAbsolute(true,true,true);
  Part->SetCanEverAffectNavigation(false);
  Part->SetGenerateOverlapEvents(false);
  Part->SetReceivesDecals(false);
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetVisibility(false);
  Part->SetCastShadow(Variant>=3&&Variant<=4&&I<3);
  const FString Asset=FString::Printf(TEXT("calling_actor_%d_%02d"),Variant,I);
  if(!EscortMetal::Pair(*Part,Asset,0,Signal.Get()))return Fail();
  Part->RegisterComponent();
 }
 Loaded=Variant;
 return true;
}

void FRig::Pose(AField& F,int32 Variant,const FVector& Ground,float Yaw,float Pitch,
                float Seconds,float Pace,float Fire,float Presence)
{
 const bool Quiet=F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25;
 const auto PoseData=CallingKinematics::Sample(Variant,Seconds,Pitch,Pace,Fire,Quiet);
 if(!PoseData.Size||Ground.ContainsNaN()||!FMath::IsFinite(Yaw)||!FMath::IsFinite(Presence)){
  Hide();Tip=FVector::ZeroVector;return;
 }
 const float Scale=FMath::Lerp(.17f,1.f,FMath::SmoothStep(0.f,1.f,FMath::Clamp(Presence,0.f,1.f)));
 const FTransform Root(FRotator(0,Yaw,0),Ground,FVector(Scale));
 FTransform World[CallingKinematics::Capacity];
 for(int32 I=0;I<PoseData.Size;++I){
  const auto& J=PoseData.Links[I];
  const FTransform Local(FRotator(J.Pitch,J.Yaw,J.Roll),FVector(J.At.X,J.At.Y,J.At.Z));
  World[I]=Local*(J.Parent>=0?World[J.Parent]:Root);
 }
 const auto& M=PoseData.Tip;
 const FVector Socket=World[PoseData.Socket].TransformPosition(FVector(M.X,M.Y,M.Z));
 // Calculate the socket even without a renderer. Test, low-end and high-end
 // presentations feed the same muzzle reference to the caller.
 if(Presence<=.005f||!FApp::CanEverRender()||!Bind(F,Variant)){
  Hide();Tip=Socket;return;
 }
 Tip=Socket;
 const double Distance2=FVector::DistSquared(Ground,F.Eye?F.Eye->GetComponentLocation():F.GetActorLocation());
 const bool Small=Distance2>FMath::Square(Low?735.:885.);
 for(int32 I=0;I<PoseData.Size;++I){
  auto* Part=Pieces[I].Get();
  if(!Part){Destroy();Tip=Socket;return;}
  if(Small!=Low){
   EscortMetal::Detail(*Part,Small);
   if(Variant>=3&&Variant<=4&&I<3)Part->SetCastShadow(!Small);
  }
  Part->SetWorldTransform(World[I],false,nullptr,ETeleportType::TeleportPhysics);
  if(!Showing)Part->SetVisibility(true);
 }
 Low=Small;Showing=true;
 // Quantize the small light source change. The whole rig shares one dynamic
 // lamp material. No extra point lights and no pulses at zero flash settings.
 const float Weight=FMath::Clamp(float(F.OutputCab.Applied.Flash)*.01f,0.f,1.f);
 const int32 Key=FMath::RoundToInt(16.f*(1.28f+Weight*.83f*FMath::Clamp(Fire,0.f,1.f)));
 if(Key!=LightStep&&Signal.IsValid()){
  static const FColor Tone[]={{105,255,203},{114,230,255},{148,255,222},{255,200,85},{255,195,116},
    {128,255,234},{221,154,255},{173,232,129}};
  static_assert(UE_ARRAY_COUNT(Tone)==CallingKinematics::Variants);
  auto Color=FLinearColor::FromSRGBColor(Tone[Variant])*(Key/16.f);
  Color.A=1.f;
  Signal->SetVectorParameterValue(TEXT("Color"),Color);
  LightStep=Key;
 }
}
}

