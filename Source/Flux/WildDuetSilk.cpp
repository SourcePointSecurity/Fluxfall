#include "WildDuets.h"
#include "WildDuetMotion.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace WildDuet
{
 // Each gesture occupies one depth-tested, unlit section. Transparent
 // fragments are tapered at both ends and the spare faces are degenerate.
 // The mesh is allocated lazily, retained between actions and never collides.
 struct FSilk
 {
  TWeakObjectPtr<UProceduralMeshComponent> Mesh;
  TWeakObjectPtr<UMaterialInstanceDynamic> Ink;
  TArray<FVector> Vertices;
  TArray<FVector2D> UV,Recipe;
  TArray<FColor> Color;
  int Count=0;
  bool Built=false,Failed=false;
  void Hide()const
  {
   if(auto* M=Mesh.Get())if(M->IsVisible())M->SetVisibility(false);
  }
  bool Ready(AField& F)
  {
   if(Failed)return false;
   if(Mesh.IsValid()&&Ink.IsValid())return true;
   if(auto* Old=Mesh.Get())Old->DestroyComponent();
   auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasWake.M_AtlasWake"),nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(!Surface){Failed=true;return false;}
   auto* Panel=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
   auto* Instance=UMaterialInstanceDynamic::Create(Surface,Panel);
   if(!Instance){Panel->DestroyComponent();Failed=true;return false;}
   Panel->SetAbsolute(true,true,true);
   Panel->SetMobility(EComponentMobility::Movable);
   Panel->SetCanEverAffectNavigation(false);
   Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Panel->SetGenerateOverlapEvents(false);
   Panel->SetCastShadow(false);
   Panel->SetReceivesDecals(false);
   Panel->SetAffectDistanceFieldLighting(false);
   Panel->SetVisibleInRayTracing(false);
   Panel->ComponentTags.Add(TEXT("WildDuet"));
   Panel->SetMaterial(0,Instance);
   Panel->RegisterComponent();
   Panel->SetWorldTransform(FTransform::Identity);
   Panel->SetVisibility(false);
   Mesh=Panel;Ink=Instance;Built=false;
   Vertices.SetNumZeroed(4*Motion::Capacity);
   Color.SetNumZeroed(4*Motion::Capacity);
   UV.Reset();Recipe.Reset();
   for(int I=0;I<Motion::Capacity;++I){
    UV.Emplace(0.,0.);UV.Emplace(1.,0.);
    UV.Emplace(1.,.10);UV.Emplace(0.,.10);
    for(int J=0;J<4;++J)Recipe.Emplace(0.,.93*(I%8));
   }
   return true;
  }
  void Line(const Motion::FStroke& S,FVector From,FVector To,FVector Eye,FVector View,const FLinearColor& Tint,float Gain)
  {
   if(Count>=Motion::Capacity)return;
   const auto Mid=(From+To)*.5;
   const auto Ray=Mid-Eye;
   const double Depth=Ray|View;
   if(Depth<128.||FVector::DistSquared(From,Eye)<118.*118.||FVector::DistSquared(To,Eye)<118.*118.)return;
   const auto Dir=(To-From).GetSafeNormal();
   auto Right=(Dir^Ray).GetSafeNormal();
   if(Right.IsNearlyZero())Right=(Dir^FVector::UpVector).GetSafeNormal();
   if(Right.IsNearlyZero())return;
   // Narrow the core around the player's sight line. Never place a
   // full-bright screen-space sprite on the sight or clip the camera.
   const double Edge=Motion::Clamp((Ray-View*Depth).Size()/(Depth*.062));
   const double Alpha=S.Light*(.29+.71*Edge)*Motion::Ease(Depth,128.,260.)*Gain;
   if(Alpha<.015)return;
   const double Gauge=FMath::Min(1.,Depth/620.);
   const auto Base=Right*FMath::Max(S.WidthA*Gauge,Depth*.0013);
   const auto Tip=Right*FMath::Max(S.WidthB*Gauge,Depth*.0013);
   const auto End=Dir*FMath::Min(2.,(To-From).Size()*.12);
   const int I=4*Count++;
   Vertices[I]=From-Base-End;Vertices[I+1]=From+Base-End;
   Vertices[I+2]=To+Tip+End;Vertices[I+3]=To-Tip+End;
   auto Dye=Tint.ToFColor(false);
   Dye.A=uint8(255.*Motion::Clamp(Alpha));
   for(int J=I;J<I+4;++J)Color[J]=Dye;
  }
  void Draw(AField& F,const FWildDuets& D)
  {
   if(!Ready(F))return;
   Count=0;
   const auto& C=D.Clock;
   const auto Home=F.GetActorLocation()+FVector::UpVector*36.-D.Origin;
   const Motion::FScene Scene{C.Plan,{FVector::Dist2D(D.Aim,D.Origin),0.,D.Aim.Z-D.Origin.Z},
    {Home|D.Forward,Home|D.Side,Home.Z},C.Age,C.Strong,C.Hits>0};
   const auto Eye=F.Eye->GetComponentLocation();
   const auto View=F.Eye->GetForwardVector();
   const auto Fur=F.Pets.Ink(C.Plan.Pet);
   const auto RGB=C.Plan.Accent().Color;
   const auto ToneColor=FLinearColor::FromSRGBColor(FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255));
   const FLinearColor White(.90f,.97f,1.f);
   const float Gain=FMath::Clamp(.01f*F.OutputCab.Applied.Flash,.0f,1.f)*(F.OutputCab.Applied.Compact?.68f:1.f);
   Ink->SetVectorParameterValue(TEXT("AtlasState"),FLinearColor(float(C.Age),1.f,1.f));
   auto Place=[&](const Motion::FPoint& Pnt){
    return D.Origin+D.Forward*Pnt.X+D.Side*Pnt.Y+FVector::UpVector*Pnt.Z;
   };
   Motion::Weave(Scene,[&](const Motion::FStroke& S){
    const auto& Tint=S.Ink==Motion::EInk::Core?White:S.Ink==Motion::EInk::Element?ToneColor:Fur;
    Line(S,Place(S.A),Place(S.B),Eye,View,Tint,Gain);
   });
   if(!Count){Hide();return;}
   for(int I=4*Count;I<Vertices.Num();++I)Vertices[I]=Vertices[0];
   if(!Built){
    TArray<int32> Order;
    Order.Reserve(6*Motion::Capacity);
    for(int I=0;I<Vertices.Num();I+=4)Order.Append({I,I+1,I+2,I,I+2,I+3});
    Mesh->CreateMeshSection(0,Vertices,Order,{},UV,Recipe,{},{},Color,{},false);
    Built=true;
   }else Mesh->UpdateMeshSection(0,Vertices,{},UV,Recipe,{},{},Color,{});
   if(!Mesh->IsVisible())Mesh->SetVisibility(true);
  }
 };
}
void FWildDuets::Reset()
{
 if(Silk)if(auto* Panel=Silk->Mesh.Get())Panel->DestroyComponent();
 *this=FWildDuets{};
}
void FWildDuets::Hide()
{
 if(Silk)Silk->Hide();
 Painted=0;
}
void FWildDuets::Display(AField& F)
{
 if(!Clock.Active()||!FApp::CanEverRender()||!Eligible(F)||F.Aim>.5f||
    F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25||F.Shock>0){Hide();return;}
 if(!Silk)Silk=MakeShared<WildDuet::FSilk>();
 Silk->Draw(F,*this);
 Painted=Silk->Count;
}
