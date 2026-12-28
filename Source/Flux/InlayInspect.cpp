#include "Inlay.h"
#include "Field.h"
#include "RailArt.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool FInlayViewer::Start(AField& F,int Selected)
{
 if(Viewing||!Filigree::Valid(Selected)||!F.Eye||!F.Weapon||!F.Bench||!F.FlashLight||!F.Trek.Mode(F))return false;
 auto* Mesh=Piece.Get();
 if(!Mesh){
  Mesh=NewObject<UProceduralMeshComponent>(&F);
  Mesh->SetupAttachment(F.Eye);Mesh->SetVisibility(false);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetGenerateOverlapEvents(false);Mesh->SetCanEverAffectNavigation(false);
  Piece=Mesh;Id=-1;
 }
 if(Id!=Selected){
  Mesh->ClearAllMeshSections();
  RailArt::Load(Mesh,FString::Printf(TEXT("inlay%d"),Selected),FInlay::Tint(Filigree::Group(Selected))*1.8f,0,true);
  Mesh->SetCastShadow(false);
  const double Radius=Mesh->CalcBounds(FTransform::Identity).SphereRadius;
  if(!Mesh->GetNumSections()||!FMath::IsFinite(Radius)||Radius<1||Radius>70){
   Mesh->ClearAllMeshSections();Id=-1;return false;
  }
  Id=Selected;
 }
 if(!Mesh->IsRegistered())Mesh->RegisterComponent();
 PreviousFOV=F.Eye->FieldOfView;Light=F.Bench->Intensity;Flash=F.FlashLight->Intensity;
 LightAt=F.Bench->GetRelativeLocation();GunHidden=F.Weapon->bHiddenInGame;
 if(auto* Screen=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall")))){
  WallScale=Screen->GetRelativeScale3D();WallSeen=Screen->IsVisible();
  Screen->SetRelativeScale3D(FVector(.004,1.65,2.85));Screen->SetVisibility(true);
 }
 F.Eye->SetFieldOfView(56);F.Weapon->SetHiddenInGame(true,true);
 F.FlashLight->SetIntensity(0);F.Bench->SetIntensity(135);
 Mesh->SetVisibility(true);
 Viewing=true;Turned=Dragging=Released=false;Spin=0;Yaw=-21;Tilt=10;
 F.BlockTrigger=true;
 return true;
}
void FInlayViewer::Step(AField& F,APlayerController& PC,float Dt)
{
 auto* Mesh=Piece.Get();
 if(!Mesh||!F.Bench){Stop(F);return;}
 auto Stick=[&](FKey K,FKey Positive,FKey Negative,FKey More,FKey Less){
  const float Raw=PC.GetInputAnalogKeyState(K);
  const float Dead=FMath::Clamp(F.Tune[3],.10f,.45f);
  const float V=!F.Rejoin.BlockPad&&FMath::IsFinite(Raw)?Raw:0;
  const float StickValue=FMath::Max(0.f,(FMath::Abs(V)-Dead)/(1.f-Dead))*FMath::Sign(V);
  const int P=int(PC.IsInputKeyDown(Positive)||(!F.Rejoin.BlockPad&&PC.IsInputKeyDown(More)));
  const int M=int(PC.IsInputKeyDown(Negative)||(!F.Rejoin.BlockPad&&PC.IsInputKeyDown(Less)));
  return FMath::Clamp(StickValue+P-M,-1.f,1.f);
 };
 const float Twist=Stick(EKeys::Gamepad_RightX,EKeys::Right,EKeys::Left,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_DPad_Left);
 const float Lift=Stick(EKeys::Gamepad_RightY,EKeys::Up,EKeys::Down,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down);
 const bool Mouse=PC.IsInputKeyDown(EKeys::LeftMouseButton);
 const bool Move=FMath::Abs(Twist)>.01f||FMath::Abs(Lift)>.01f;
 if(!Move&&!Mouse)Released=true;
 float DX=0,DY=0;
 if(Released&&Mouse&&Dragging)PC.GetInputMouseDelta(DX,DY);
 Dragging=Released&&Mouse;
 if(Released&&(Mouse||Move))Turned=true;
 const float Idle=Released&&!Turned&&F.Tune[6]>.5f?11.f:0.f;
 const float StepTime=FMath::Clamp(Dt,0.f,.07f);
 Spin=FMath::FInterpTo(Spin,Released?145*Twist+Idle:0,StepTime,13);
 Yaw=FRotator::NormalizeAxis(Yaw+StepTime*Spin+FMath::Clamp(DX,-80.f,80.f)*.48f);
 Tilt=FMath::Clamp(Tilt+(Released?StepTime*Lift*80:0)-FMath::Clamp(DY,-75.f,75.f)*.32f,-67.f,67.f);
 int32 Width=0,Height=0;PC.GetViewportSize(Width,Height);
 const double Unit=(Width>0&&Height>0)?FMath::Min(Width/1280.,Height/720.)/Width:1./1280.;
 constexpr double Depth=25.;
 const double Step=Depth*2.*FMath::Tan(FMath::DegreesToRadians(28.))*Unit;
 const FVector Center(Depth,Step*228.,Step*10.);
 const FBoxSphereBounds Bounds=Mesh->CalcBounds(FTransform::Identity);
 // A sphere remains inside the visible aperture at every yaw and tilt.
 const double Scale=Step*222./FMath::Max(1.,double(Bounds.SphereRadius));
 FRotator Rot=(-Center).Rotation();Rot.Pitch=Tilt;Rot.Yaw+=Yaw;
 Mesh->SetRelativeScale3D(FVector(Scale));
 Mesh->SetRelativeLocationAndRotation(Center-Rot.RotateVector(Bounds.Origin*Scale),Rot);
 F.Bench->SetRelativeLocation(FVector(9,Center.Y-10.,10.));
}
void FInlayViewer::Stop(AField& F)
{
 if(!Viewing)return;
 Viewing=false;
 if(auto* Mesh=Piece.Get())Mesh->SetVisibility(false);
 if(F.Eye)F.Eye->SetFieldOfView(PreviousFOV);
 if(F.Weapon)F.Weapon->SetHiddenInGame(GunHidden,true);
 if(F.FlashLight)F.FlashLight->SetIntensity(Flash);
 if(F.Bench){F.Bench->SetIntensity(Light);F.Bench->SetRelativeLocation(LightAt);}
 if(auto* Screen=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall")))){
  Screen->SetRelativeScale3D(WallScale);Screen->SetVisibility(WallSeen);
 }
}
