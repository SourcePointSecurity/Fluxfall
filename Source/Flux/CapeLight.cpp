#include "CapeArts.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/App.h"

namespace CapeFlight
{
// Faceted wakes unroll from the shoulder line into two physical arcs. One
// transient draw, fixed topology during a stroke, no overlapping primitives.
void FWeave::Shade(AField& F,int Id,float T)
{
 if(!FApp::CanEverRender()||F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25||F.Aim>.55f){
  if(Mesh.IsValid())Mesh->SetVisibility(false);
  return;
 }
 if(!Mesh.IsValid()){
  auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasWake.M_AtlasWake"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  if(!Material)return;
  auto* M=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
  auto* D=UMaterialInstanceDynamic::Create(Material,M);
  if(!D){M->DestroyComponent();return;}
  M->SetMobility(EComponentMobility::Movable);
  M->SetGenerateOverlapEvents(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetCastShadow(false);M->SetReceivesDecals(false);M->SetCanEverAffectNavigation(false);
  M->SetAbsolute(true,true,true);M->RegisterComponent();M->SetMaterial(0,D);
  Mesh=M;Surface=D;
 }
 auto* M=Mesh.Get();
 if(!M||!Surface.IsValid())return;
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Origin=F.GetActorLocation();
 const auto Up=FVector::UpVector;
 const auto Right=Up.Cross(Path).GetSafeNormal();
 M->SetWorldLocation(Origin);
 const float Phase=FMath::Sin(T*UE_PI);
 const float Pop=1.f-FMath::Square(1.f-T);
 const float Alpha=FMath::Clamp(T*9.f,0.f,1.f)*FMath::Min(1.f,(1.f-T)*1.87f);
 const float Strength=FMath::Min(1.f,F.OutputCab.Applied.Flash*.01f);
 const auto Ink=Gleam(Id);
 const auto File=FMath::Lerp(Ink,FLinearColor::White,.44f);
 TArray<FVector> V;
 TArray<FVector2D> UV,Wave;
 TArray<FColor> Tint;
 TArray<int32> I;
 V.Reserve(536);UV.Reserve(536);Wave.Reserve(536);Tint.Reserve(536);I.Reserve(804);
 auto Leaf=[&](FVector Root,FVector Point,FVector Side,float Base,float Tip,float Value,bool Seam=false){
  if(V.Num()>=536||FVector::DistSquared(Root,Eye)<4900.||FVector::DistSquared(Point,Eye)<4900.)return;
  auto Across=(Point-Root).Cross(Side).GetSafeNormal();
  if(Across.IsNearlyZero())return;
  const int L=V.Num();
  V.Append({Root-Origin-Across*Base,Root-Origin+Across*Base,Point-Origin+Across*Tip,Point-Origin-Across*Tip});
  I.Append({L,L+1,L+2,L,L+2,L+3});
  UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,.28),FVector2D(0,.28)});
  auto C=(Seam?File:Ink).ToFColor(false);
  C.A=uint8(FMath::Clamp(216.f*Alpha*Value,0.f,216.f));
  for(int K=0;K<4;++K){Wave.Emplace(0.,.44*((L/4)%11));Tint.Add(C);}
 };
 const int Count=Id==1||Id==10?8:Id==6||Id==8?4:Id==11?5:6;
 for(int S:{-1,1}){
  const auto Out=Right*S;
  for(int J=0;J<Count;++J){
   const float D=float(J)/(Count-1);
   const float Curl=FMath::Sin(4.4f*T+3.28f*D);
   const float A=1.28f-Pop*.73f+D*.28f;
   const auto Root=Origin+Path*(94.+168.*Pop)+Out*(125.+27.*D+83.*T)+Up*(2.+40.*D-18.*T);
   const float Rise=Id==0?81.f:Id==1?12.f:Id==3?-61.f:Id==6?-23.f:
      Id==8?19.f:Id==9?-31.f:Id==10?88.f:Id==11?-67.f:47.f;
   const auto Flank=Path*FMath::Cos(A)-Out*FMath::Sin(A);
   auto Tip=Root+Path*(89.+165.*Phase+38.*D)-Out*(51.+58.*Phase-65.*D)+
    Up*(Rise*Phase+D*136.-71.+Curl*(Id==5?44.:16.));
   if(Id==8)Tip+=Out*93.*D+Up*52.*(1.-D)*Phase;
   if(Id==9)Tip+=Path*132.*Phase*D+Out*28.*FMath::Sin(8.*T+D);
   if(Id==10)Tip+=Out*97.*D*Phase-Up*41.*D;
   if(Id==11)Tip+=Out*(J%2?63.:-37.)*Phase;
   const auto Elbow=FMath::Lerp(Root,Tip,.51)+Flank*(13.+27.*Phase)+Up*(15.+3.*J);
   const auto Width=(Id==2?2.13f:4.9f+Phase*3.2f)*(1.f-.35f*D);
   Leaf(Root,Elbow,Out,1.2f,Width,.48f);
   Leaf(Elbow,Tip,Out,Width,.27f,.64f);
   if(Id==1||Id==4||Id==8||Id==10){
    const auto Spine=FMath::Lerp(Root,Tip,.67)-Up*(Id==4?25.:16.);
    Leaf(Elbow,Spine,Out,Width*.5f,1.f,.70f,true);
    Leaf(Spine,Tip,Out,1.f,.22f,.8f,true);
   }else if(Id==2||Id==11){
    const auto Break=FMath::Lerp(Elbow,Tip,.57)+Up*(J%2?-17.:19.);
    Leaf(Elbow,Break,Out,1.42f,1.9f,.96f,true);
    Leaf(Break,Tip,Out,1.9f,.3f,.91f,true);
   }else{
    Leaf(Elbow,Tip,Out,.91f,.18f,.86f,true);
    if(Id==6)Leaf(Tip,Tip-Path*32.-Up*36.,Out,6.1f,.25f,.8f);
   }
   const auto Chip=Tip+Path*(26.+106.*T)+Out*(72.*Curl)+Up*(28.*Curl+48.*T-60.*T*T);
   Leaf(Chip,Chip+Path*23.+Up*(Id==0?29.:11.),Out,2.34f,.2f,.81f,true);
  }
 }
 const double Radius=133.+343.*Pop;
 auto Tide=[&](double A){
  const double Z=Id==3?14.*FMath::Sin(A*6.-8.*T):Id==7?68.*FMath::Cos(3.*A+5.*T):
    Id==8?46.*FMath::Sin(A*4.-T*3.):Id==9?20.*FMath::Cos(A*7.+T*7.):
    Id==10?62.*Phase+12.*FMath::Sin(2.*A):Id==11?37.*FMath::Abs(FMath::Sin(5.*A)):0.;
  return Origin+(Path*FMath::Cos(A)+Right*FMath::Sin(A))*Radius+Up*(-61.+Z+17.*Phase);
 };
 for(int J=-22;J<22;++J){
  double A=J*.134+T*.32;
  const bool Cut=J%4==0;
  Leaf(Tide(A),Tide(A+(Cut?.088:.13)),Up,Cut?5.f:2.2f,Cut?1.f:2.18f,.67f,Cut);
 }
 if(!V.Num()){M->SetVisibility(false);return;}
 Surface->SetVectorParameterValue(TEXT("AtlasState"),FLinearColor(F.Age,.73f*Strength,1.f));
 if(M->GetNumSections()&&M->GetProcMeshSection(0)->ProcVertexBuffer.Num()==V.Num())
  M->UpdateMeshSection(0,V,{},UV,Wave,{},{},Tint,{});
 else M->CreateMeshSection(0,V,I,{},UV,Wave,{},{},Tint,{},false);
 M->SetVisibility(true);
}
}
