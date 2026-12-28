#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AField::Flare(FVector Point,FLinearColor Tint,float Width,float Duration,int Shape,float Expansion,bool Ground){
 if(Duration<=0||Width<=0||Point.ContainsNaN())return;
 FCorona* F=Flares.FindByPredicate([](const FCorona& Elem){return Elem.Age>=Elem.Duration;});
 if(!F){
  if(Flares.Num()>=56)return;
  auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Corona.M_Corona"));
  auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
  if(!Surface||!Plane)return;
  F=&Flares.AddDefaulted_GetRef();
  F->Component=NewObject<UStaticMeshComponent>(this);
  F->Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  F->Component->SetCastShadow(false);
  F->Component->SetStaticMesh(Plane);
  F->Material=UMaterialInstanceDynamic::Create(Surface,F->Component);
  F->Component->SetMaterial(0,F->Material);
  F->Component->RegisterComponent();
 }
 F->Point=Point;F->Tint=Tint;F->Width=Width;F->Age=0;F->Duration=Duration;
 F->Expansion=Expansion;F->Ground=Ground;F->Spin=Shape==2?-148:Shape==1?117:32;
 F->Material->SetScalarParameterValue(TEXT("Kind"),Shape);
 const int Level=OutputCab.Applied.Flash;
 const bool NearEye=Level<100&&!Ground&&FVector::DistSquared(Eye->GetComponentLocation(),Point)<FMath::Square(FMath::Max(225.f,Width));
 F->Material->SetVectorParameterValue(TEXT("Color"),Tint*FluxOutput::Corona(Level,Ground,NearEye));
 F->Component->SetWorldLocation(Point);
 F->Component->SetWorldScale3D(FVector(Width/100.f));
 F->Component->SetWorldRotation(Ground?FQuat::Identity:FRotationMatrix::MakeFromZ(Eye->GetComponentLocation()-Point).ToQuat());
 F->Component->SetVisibility(true);
}
void AField::Optics(float Dt){
 const FVector View=Eye->GetComponentLocation();
 for(auto& FX:Flares){
  if(FX.Age>=FX.Duration)continue;
  FX.Age+=Dt;
  if(FX.Age>=FX.Duration){FX.Component->SetVisibility(false);continue;}
  const float T=FX.Age/FX.Duration;
  const FVector N=FX.Ground?FVector::UpVector:(View-FX.Point).GetSafeNormal();
  if(N.IsNearlyZero())continue;
  const FQuat Q=FRotationMatrix::MakeFromZ(N).ToQuat();
  FX.Component->SetWorldRotation(FQuat(N,FMath::DegreesToRadians(FX.Spin*FX.Age))*Q);
  FX.Component->SetWorldScale3D(FVector(FX.Width*.01f*FMath::Lerp(1.f,FX.Expansion,T*(2-T))));
  const int Level=OutputCab.Applied.Flash;
  const bool NearEye=Level<100&&!FX.Ground&&FVector::DistSquared(View,FX.Point)<FMath::Square(FMath::Max(225.f,float(FX.Width)));
  FX.Material->SetVectorParameterValue(TEXT("Color"),FX.Tint*((1-T*T)*FluxOutput::Corona(Level,FX.Ground,NearEye)));
 }
}
