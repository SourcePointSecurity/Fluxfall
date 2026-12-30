#include "ChasingFinish.h"
#include "Chasing.h"
#include "Field.h"
#include "SurfaceFinish.h"
#include "OutputRules.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace FluxChasing
{
bool Coat(UProceduralMeshComponent* Mesh,int32 Section,FLinearColor Color,int32 Swatch)
{
 // This runs on equip only. The original triangle buffer already holds UVs in
 // 25 cm receiver units. Supply the same tangent space, wear and metallic
 // flags as the factory finishes, without allocating another texture or pass.
 static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"));
 if(!Enabled()||Plain||!FluxSilver::Enabled()||!Mesh||Swatch<0||Swatch>=9)return false;
 auto* Data=Mesh->GetProcMeshSection(Section);
 if(!Data||Data->ProcVertexBuffer.IsEmpty())return false;
 auto* Base=FluxSilver::Resolve(FluxSilver::ECoat::Steel,TEXT("/Game/Finish/M_Workshop.M_Workshop"));
 if(!Base)return false;
 auto* Detail=UMaterialInstanceDynamic::Create(Base,Mesh);
 if(!Detail||!FMath::IsNearlyEqual(Detail->K2_GetScalarParameterValue(TEXT("WorkshopDepth")),1.f))return false;
 static constexpr uint8 Metal[]={0,0,83,23,26,123,161,101,149};
 static constexpr uint8 Rubber[]={115,247,0,0,0,0,0,0,0};
 auto& Verts=Data->ProcVertexBuffer;
 if(Verts.Num()%3)return false;
 for(int32 Face=0;Face<Verts.Num();Face+=3){
  FVector Normal=Verts[Face].Normal;
  if(!Normal.IsNormalized()){
   // Sub-millimetre chamfers can fall below the generic safe-normal
   // threshold. Their serialized nondegenerate triangles retain a basis.
   const FVector A=Verts[Face].Position;
   Normal=((Verts[Face+2].Position-A)^(Verts[Face+1].Position-A)).GetSafeNormal(1.e-16);
  }
  FProcMeshTangent Basis;
  if(!FluxSurfaceFinish::FSurface::Tangent(Normal,Basis))return false;
  const uint8 Wear=Swatch<2?0:Normal.GetAbsMax()<.95?219:37;
  for(int32 I=0;I<3;++I){
   auto& V=Verts[Face+I];
   V.Normal=Normal;
   V.Tangent=Basis;
   V.Color=FColor(Metal[Swatch],Rubber[Swatch],Wear,255);
  }
 }
 if(auto* Tile=FluxLacquer::Detail())Detail->SetTextureParameterValue(TEXT("WorkshopTile"),Tile);
 Detail->SetVectorParameterValue(TEXT("Color"),Color);
 Detail->SetVectorParameterValue(TEXT("Substrate"),Color);
 Detail->SetVectorParameterValue(TEXT("Foil"),Color);
 Detail->SetVectorParameterValue(TEXT("Alloy"),Color*.88f+FLinearColor(.067f,.063f,.061f,0.f));
 Detail->SetVectorParameterValue(TEXT("CutProfile"),FLinearColor(.92f,.21f,.21f*Swatch,1.f));
 Detail->SetScalarParameterValue(TEXT("WorkshopDepth"),Swatch==1?.93f:.79f);
 Detail->SetScalarParameterValue(TEXT("Finish"),0.f);
 // Changing the material dirties the freshly populated mesh proxy, so the
 // tangent / flag edits reach the render thread before its first frame.
 Mesh->SetMaterial(Section,Detail);
 return true;
}
void FMonitor::Tick(AField& F,float Dt,int32 Family,double Length,double Height)
{
 if(!Enabled()||!Legacy(Family)||!F.Weapon||!F.P||!F.Ready||!F.Eye||F.Menu||F.Clear||F.Wait>0||
    F.Dead||F.StyleView>=0||F.Proof.Console||F.BladeView.Visible()||!F.Weapon->IsVisible())return;
 auto* Head=F.Weapon->GetMaterial(0);
 if(Family!=Model||Receiver.Get()!=Head){
  Model=Family;Receiver=Head;Ink.Reset();
  Shots=F.BenchFX.Shots;Capacity=F.P->Magazine();
  Probe=Impulse=Near=0;Covered=Loading=false;
  const auto Key=FLinearColor::FromSRGBColor(FColor(80,242,237))*4.f;
  for(int32 K=0;K<F.Weapon->GetNumSections();++K){
   auto* M=Cast<UMaterialInstanceDynamic>(F.Weapon->GetMaterial(K));
   if(M&&M->K2_GetVectorParameterValue(TEXT("Color")).Equals(Key,.001f)){
    Ink=M;break;
   }
  }
 }
 if(!Ink.IsValid())return;
 const float Step=FMath::Clamp(Dt,0.f,.1f);
 if(F.BenchFX.Shots!=Shots){Impulse=1;Shots=F.BenchFX.Shots;}
 else Impulse=FMath::Max(0.f,Impulse-Step*4.1f);
 if(Loading&&F.Reload<=0)Capacity=F.P->Magazine();
 Loading=F.Reload>0;
 Probe-=Step;
 if(Probe<=0&&F.GetWorld()){
  Probe=.085f;
  const FVector Tip=F.Weapon->GetComponentTransform().TransformPosition(FVector(Length,0,Height));
  const FCollisionQueryParams Params(NAME_None,false,&F);
  Covered=F.GetWorld()->LineTraceTestByChannel(F.Eye->GetComponentLocation(),Tip,ECC_Visibility,Params);
 }
 // A steady copper flag when the chamber is low. The flag warms up near
 // cover even on a full magazine. It never changes fire or hit detection.
 Near=FMath::FInterpTo(Near,(Covered&&!Loading&&F.Swap<=0)?1.f:0.f,Step,13.f);
 const bool Low=F.Ammo<=FMath::Max(1,Capacity/5);
 const FLinearColor Ready(.11f,.76f,.68f),Reserve(1.f,.38f,.064f),Blocked(.9f,.13f,.05f),Charge(.29f,.51f,1.f);
 FLinearColor Tone=Loading?Charge:Low?Reserve:Ready;
 Tone=FMath::Lerp(Tone,Blocked,Near);
 const float Flash=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
 const float Power=(.63f+(Loading?.21f:Low?.27f:.04f)+Impulse*.57f*Flash)*(1.f-.55f*F.Aim);
 Ink->SetVectorParameterValue(TEXT("Color"),Tone*Power);
}
}
