#include "Fieldcraft.h"
#include "Field.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/App.h"

namespace FluxFieldcraft
{
 void FTraining::Paint(AField& F,int Wave)
 {
  if(!FApp::CanEverRender()||F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25)return;
  const auto& Path=Cast.Route;
  const int Style=Path.Page;
  const FLinearColor Tint=Style==Gunnery?FLinearColor(.093f,.73f,1.f):
    Style==Bladework?FLinearColor(1.f,.28f,.078f):FLinearColor(.69f,.24f,1.f);
  const float FlashLimit=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
  const FVector Center=Cast.Pivot(Wave);
  const FVector Side(-Cast.Axis.Y,Cast.Axis.X,0);
  const float Span=FVector::Dist2D(Cast.Origin,Cast.Point);
  if(!Halo.IsValid()){
   auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasWake.M_AtlasWake"),nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(!Base)return;
   auto* Mesh=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
   auto* Surface=UMaterialInstanceDynamic::Create(Base,Mesh);
   if(!Surface){Mesh->DestroyComponent();return;}
   Mesh->SetCastShadow(false);Mesh->SetReceivesDecals(false);Mesh->SetCanEverAffectNavigation(false);
   Mesh->SetGenerateOverlapEvents(false);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Mesh->SetMobility(EComponentMobility::Movable);Mesh->SetAbsolute(true,true,true);
   Mesh->RegisterComponent();Mesh->SetMaterial(0,Surface);Halo=Mesh;Light=Surface;
  }
  auto* Mesh=Halo.Get();
  if(!Mesh||!Light.IsValid())return;
  // A ring of luminous kites traces the actual playable outline. Use the
  // impact's own floor height, never a strip across the camera plane.
  const FVector Pivot=Center-FVector(0,0,Path.OnUser(Wave)?125.:64.);
  Mesh->SetWorldLocation(Pivot);
  TArray<FVector> Vert;
  TArray<FVector2D> UV,Phase;
  TArray<int32> Faces;
  TArray<FColor> Tints;
  auto Stroke=[&](FVector A,FVector B,float Width,float Alpha){
   if(Vert.Num()>=1024)return;
   const auto Across=FVector::CrossProduct(B-A,FVector::UpVector).GetSafeNormal()*double(Width);
   if(Across.IsNearlyZero())return;
   const int K=Vert.Num();
   Vert.Append({A-Across,A+Across,B+Across*.34,B-Across*.34});
   UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,.19),FVector2D(0,.19)});
   Faces.Append({K,K+1,K+2,K,K+2,K+3});
   FColor Hue=Tint.ToFColor(false);
   Hue.A=uint8(FMath::Clamp(Alpha*FlashLimit,0.f,1.f)*220.f);
   for(int I=0;I<4;++I){Tints.Add(Hue);Phase.Emplace(0.,.59*((K/4)%8));}
  };
  const int Bound=Wave==0?16:13;
  const int Step=80;
  for(int X=-Bound;X<=Bound;X++)for(int Y=-Bound;Y<=Bound;Y++){
   const float A=float(X*Step),B=float(Y*Step);
   if(!Path.Hits(Wave,A,B,Span))continue;
   const auto Here=Cast.Axis*A+Side*B;
   if(FVector::DistSquared(Pivot+Here,F.Eye->GetComponentLocation())<135.*135.)continue;
   for(int D:{0,1,2,3}){
    const float DX=D==0?1.f:D==1?-1.f:0.f,DY=D==2?1.f:D==3?-1.f:0.f;
    if(Path.Hits(Wave,A+DX*Step,B+DY*Step,Span))continue;
    const auto Out=Cast.Axis*DX+Side*DY,Along=Cast.Axis*DY-Side*DX;
    const auto Rim=Here+Out*39.;
    const auto Rise=FVector(0,0,11.+6.*((X+Y+32)%4));
    Stroke(Rim-Along*36.,Rim+Along*31.+Rise*.26,8.f,.99f);
    if(!((X+Y+D)&3))Stroke(Rim-Out*13.,Rim+Rise*1.8-Out*30.,6.f,.71f);
   }
  }
  if(Vert.IsEmpty()){Mesh->SetVisibility(false);return;}
  Light->SetVectorParameterValue(TEXT("AtlasState"),FLinearColor(F.Age,.85f*FlashLimit,1.f));
  Mesh->CreateMeshSection(0,Vert,Faces,{},UV,Phase,{},{},Tints,{},false);
  Mesh->SetVisibility(true);
  Life=.295f;
 }
}
