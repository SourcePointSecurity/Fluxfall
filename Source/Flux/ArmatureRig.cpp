#include "ArmatureRig.h"
#include "Field.h"
#include "ArsenalMetal.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);
namespace TackleView
{
 UProceduralMeshComponent* Piece(AField& Field);
 UMaterialInstanceDynamic* Finish(UProceduralMeshComponent* Mesh,int Id);
}
namespace Armature
{
 const TCHAR* Preview(int Id)
 {
  static const TCHAR* const Labels[]={
#include "ArmatureAssets.inl"
  };
  static_assert(UE_ARRAY_COUNT(Labels)==EdgeLaw::Count-First);
  return EdgeLaw::Armature(Id)?Labels[Id-First]:TEXT("");
 }
 FLinearColor Dye(int Id,int K)
 {
  static constexpr uint32 Inks[][10]={
#include "ArmatureInks.inl"
  };
  static_assert(UE_ARRAY_COUNT(Inks)==EdgeLaw::Count-First);
  if(K<0||K>=10||!EdgeLaw::Armature(Id))return FLinearColor::White;
  const uint32 C=Inks[Id-First][K];
  return FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C)));
 }
 static UTexture2D* Tile(int Id)
 {
  static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicArmature"));
  return Classic||!EdgeLaw::Armature(Id)?nullptr:ArsenalMetal::Die(Layout(Id).Die);
 }
 void Prepare(UProceduralMeshComponent* Mesh,int Section,int Id)
 {
  if(!Mesh||!Tile(Id))return;
  auto* Data=Mesh->GetProcMeshSection(Section);
  if(!Data)return;
  // FluxShapeData projects the flat sections at 25 cm. M_Workshop samples
  // at twice its incoming UV. The Blender die uses the same physical repeat.
  const double Period=8.15+.54*(Id%4),Ratio=12.5/Period;
  for(auto& V:Data->ProcVertexBuffer){
   auto& UV=V.UV0;
   UV.X*=Ratio;UV.Y=UV.Y*Ratio+.053*UV.X;
  }
 }
 void Stamp(UProceduralMeshComponent* Mesh,int Section,int Id,int Swatch)
 {
  auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Section));
  if(!Mat)return;
  if(auto* Print=Tile(Id)){
   Mat->SetTextureParameterValue(TEXT("WorkshopTile"),Print);
   Mat->SetScalarParameterValue(TEXT("WorkshopDepth"),Swatch<2?.935f:.868f);
   Mat->SetVectorParameterValue(TEXT("CutProfile"),FLinearColor(.77f+.028f*(Id%5),.11f*(Id%4),.19f*Swatch,1.f));
  }
 }
 bool Dressed(UProceduralMeshComponent* Mesh,int Id)
 {
  const auto* Print=Tile(Id);
  if(!Mesh||!Print||!Mesh->GetNumSections())return false;
  int Total=0;
  for(int I=0;I<Mesh->GetNumSections();++I){
   auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(I));
   if(!Mat)return false;
   if(Mat->K2_GetTextureParameterValue(TEXT("WorkshopTile"))==Print){++Total;continue;}
   const auto Hue=Mat->K2_GetVectorParameterValue(TEXT("Color"));
   const auto Light=Dye(Id,9);
   // Only signal sections use the unlit emitter instead of the 2K die.
   const FVector Channel(Hue.R,Hue.G,Hue.B),Expected(Light.R,Light.G,Light.B);
   if(!Channel.IsNearlyZero()&&!Channel.GetSafeNormal().Equals(Expected.GetSafeNormal(),.003f))return false;
  }
  return Total>0;
 }
 bool FRig::Ready(int Item)const
 {
  if(!EdgeLaw::Armature(Item))return Count==0;
  if(Id!=Item||Count!=Layout(Item).Links)return false;
  for(int I=0;I<Count;++I)if(!Parts[I].IsValid())return false;
  return true;
 }
 void FRig::Hide()
 {
  for(auto& Part:Parts)if(Part.IsValid())Part->SetVisibility(false);
 }
 bool FRig::Bind(AField& F,int Item,bool OnePiece)
 {
  if(Ready(Item))return true;
  if(Id!=Item||!EdgeLaw::Armature(Item)){
   Hide();Id=-1;Count=0;
   if(!EdgeLaw::Armature(Item))return true;
   Id=Item;
  }
  const int Need=Layout(Item).Links;
  // Resume an idle bind on the actual draw. An invalidated component
  // restarts its suffix, so no stale mesh from a prior item can appear.
  for(int I=0;I<Count;++I)if(!Parts[I].IsValid()){Count=I;break;}
  const int End=OnePiece?FMath::Min(Need,Count+1):Need;
  for(int I=Count;I<End;++I){
   if(!Parts[I].IsValid())Parts[I]=TackleView::Piece(F);
   auto* Component=Parts[I].Get();
   if(!Component)return false;
   FluxLoadMesh(Component,FString::Printf(TEXT("armjoint%d_%d"),Item,I));
   if(Component->GetNumSections()<=0)return false;
   Glow[I]=TackleView::Finish(Component,Item);
   ++Count;
  }
  return Count==Need;
 }
 void FRig::Tick(const FTransform& Grip,double Phase,int Combo,bool Heavy,double Motion,
                 bool Contacted,float Pulse,float Signal)
 {
  if(!EdgeLaw::Armature(Id)||!Count)return;
  const auto A=Drive(Id,Phase,Combo,Heavy,Motion,Contacted);
  const auto Ink=Dye(Id,9);
  for(int I=0;I<Count;++I){
   auto* Mesh=Parts[I].Get();
   if(!Mesh)continue;
   const auto& L=A.Link[I];
   const FTransform Local(FRotator(L.Pitch,L.Yaw,L.Roll),FVector(L.X,L.Y,L.Z));
   Mesh->SetRelativeTransform(Local*Grip);
   if(!Mesh->IsVisible())Mesh->SetVisibility(true);
   const float Peak=2.05f+.67f*float(I+1)/Count;
   if(Glow[I].IsValid())Glow[I]->SetVectorParameterValue(TEXT("Color"),Ink*(1.96f*Signal+Peak*Pulse));
  }
 }
#if !UE_BUILD_SHIPPING
 bool FRig::Check(int Item,bool Shaded)const
 {
  if(!Ready(Item)||!Count)return false;
  for(int I=0;I<Count;++I){
   auto* Mesh=Parts[I].Get();
   if(!Mesh||!Mesh->IsVisible()||Mesh->GetRelativeTransform().ContainsNaN()||
      Mesh->GetNumSections()<2||Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
      (Shaded&&!Dressed(Mesh,Item)))return false;
  }
  return true;
 }
#endif
}
