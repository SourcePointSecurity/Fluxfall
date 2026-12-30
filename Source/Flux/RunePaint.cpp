#include "RuneStroke.h"
#include "Field.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/App.h"

namespace RuneArms
{
// One moving, unlit mesh for the telegraph. All positions are world space
// before conversion to a local frame at the player for large-map precision.
void FStrike::Draw(AField& F)
{
 if(!FApp::CanEverRender()||F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25||F.Aim>.55f){
  if(Mesh.IsValid())Mesh->SetVisibility(false);
  return;
 }
 if(!Mesh.IsValid()){
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasWake.M_AtlasWake"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  if(!Base)return;
  auto* Part=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
  auto* Light=UMaterialInstanceDynamic::Create(Base,Part);
  if(!Light){Part->DestroyComponent();return;}
  Part->SetCastShadow(false);Part->SetReceivesDecals(false);Part->SetCanEverAffectNavigation(false);
  Part->SetGenerateOverlapEvents(false);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetMobility(EComponentMobility::Movable);Part->SetAbsolute(true,true,true);
  Part->RegisterComponent();Part->SetMaterial(0,Light);Mesh=Part;Surface=Light;
 }
 auto* FX=Mesh.Get();
 if(!FX||!Surface.IsValid())return;
 const float Strength=FMath::Min(1.f,F.OutputCab.Applied.Flash*.01f);
 const float T=FMath::Clamp(Time/Shape.Seconds,0.f,1.f);
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Here=F.GetActorLocation();
 const auto Face=F.Eye->GetForwardVector(),Side=F.Eye->GetRightVector(),Up=FVector::UpVector;
 const auto Axis=Face.GetSafeNormal2D();
 const FVector Deck=Here-FVector(0,0,67);
 FX->SetWorldLocation(Here);
 auto Ink=Mode<=Orbit?FLinearColor(1,.434f,.071f):
  Mode==Lamp?(Missed?FLinearColor(.58f,.40f,.31f):FLinearColor(.06f,1,.73f)):
  Mode==Cloud?FLinearColor(.41f,.74f,1.f):Brace(Mode)?FLinearColor(1.f,.76f,.26f):FLinearColor(.633f,.253f,1.f);
 TArray<FVector> Vert;
 TArray<int32> Faces;
 TArray<FVector2D> UV,Phase;
 TArray<FColor> Tints;
 Vert.Reserve(320);Faces.Reserve(480);UV.Reserve(320);Phase.Reserve(320);Tints.Reserve(320);
 auto Stroke=[&](const FVector& A,const FVector& B,const FVector& Normal,float Width,float Light){
  const auto Direction=B-A;
  auto Across=FVector::CrossProduct(Direction,Normal).GetSafeNormal();
  if(Across.IsNearlyZero()||Vert.Num()>=512||FVector::DistSquared(A,Eye)<72.*72.||FVector::DistSquared(B,Eye)<72.*72.)return;
  Across*=Width;
  const int K=Vert.Num();
  Vert.Append({A-Across-Here,A+Across-Here,B+Across*.58-Here,B-Across*.58-Here});
  Faces.Append({K,K+1,K+2,K,K+2,K+3});
  UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,.23),FVector2D(0,.23)});
  auto Tint=Ink.ToFColor(false);
  Tint.A=uint8(FMath::Clamp(227.f*Light*Strength,0.f,227.f));
  for(int I=0;I<4;++I){Tints.Add(Tint);Phase.Emplace(0.,.56*((K/4)%8));}
 };
 auto Rim=[&](const FVector& Base,double Radius,double A,int Steps,float Width,float Alpha,bool Tilt){
  for(int I=0;I<Steps;++I){
   const double Angle=A+UE_TWO_PI*I/Steps;
   const double Stop=Angle+UE_TWO_PI*(I%4==0?.54:.86)/Steps;
   const auto At=[&](double R){return Base+FVector(FMath::Cos(R),FMath::Sin(R),Tilt?.23*FMath::Cos(R*2.):0)*Radius;};
   Stroke(At(Angle),At(Stop),Up,Width,Alpha);
   if(I%4==0)Stroke(At(Angle),FMath::Lerp(Base,At(Angle),.85)+Up*14.,Up,Width*.57f,Alpha*.81f);
  }
 };
 if(Mode==Skip){
  const double Out=Ease(T/.25f),Back=Ease((T-.25f)/.75f);
  const auto Hand=Eye+Face*116.+Side*24.-Up*27.;
  const auto At=FMath::Lerp(Hand,Point,Out*(1.-Back));
  if(F.Calling.Visible(F,Eye,At)){
   Rim(At,53.,Time*13.,20,6.f,.98f,true);
   Rim(At,29.,-Time*17.,12,3.f,.89f,false);
   if(T>.25f&&T<.93f)for(double Offset:{-1.,1.}){
    const auto Rail=(Point-Eye).GetSafeNormal2D();
    const auto Wing=FVector(-Rail.Y,Rail.X,0)*Shape.Radius*Offset;
    Stroke(At+Wing*.81-Up*32.,Hand+Wing*.67-Up*32.,Up,2.9f,.49f);
   }
  }
 }else if(Mode==Orbit){
  Rim(Deck+Up*28.,Shape.Radius,T*1.35,40,5.2f,.78f,false);
  const double Spin=T*UE_TWO_PI*1.23;
  const auto Moving=Deck+FVector(FMath::Cos(Spin)*283.,FMath::Sin(Spin)*283.,75.);
  if(F.Calling.Visible(F,Eye,Moving))Rim(Moving,62.,Time*14.,20,6.3f,.98f,true);
 }else if(Mode==Reel){
  const FVector Start=Eye+Face*87.+Side*31.-Up*28.;
  for(const auto& L:Lines)if(L.Target.IsValid()){
   const int Id=F.Calling.Find(L.Target,F);
   if(!F.Bots.IsValidIndex(Id))continue;
   const auto End=Wildhunt::Body(F.Bots[Id]);
   auto Last=Start;
   for(int I=1;I<=13;++I){
    const double U=I/13.;
    const auto Next=FMath::Lerp(Start,End,U)+Up*FMath::Sin(UE_PI*U)*
        (FMath::Sin(U*21.-T*8.)*8.-36.*(1.-T));
    Stroke(Last,Next,Side,4.7f,I%2?.98f:.5f);Last=Next;
   }
  }
 }else if(Brace(Mode)){
  const double Angle=FMath::Atan2(Axis.Y,Axis.X);
  const double Rise=(Mode==Bell?49.:21.)+12.*FMath::Sin(Time*4.);
  for(int I=0;I<14;++I){
   const double A=Angle+(I-6.5)*.16;
   const FVector N(FMath::Cos(A),FMath::Sin(A),0);
   const FVector Wing(-N.Y,N.X,0);
   const auto Base=Deck+N*176.+Up*Rise;
   const float K=I<2||I>11?.95f:.53f;
   Stroke(Base-Wing*11.,Base+Wing*11.,Up,4.f,K);
   if(I<4||I>9)Stroke(Base,Base+Up*(I%2?62.:42.),Wing,3.8f,K);
  }
  if(Mode==Bell)Rim(Deck+Up*6.,Shape.Radius,-T*.61,32,4.f,.67f,false);
 }else if(F.Calling.Visible(F,Eye,Point)){
  const auto Center=Foot+Up*7.;
  Rim(Center,Shape.Radius,.54*T,36,5.2f,Missed?.42f:.89f,false);
  Rim(Center,Shape.Radius*(1.-.84*T),-1.92*T,24,3.8f,.83f,false);
  if(Mode==Lamp){
   Rim(Center+Up*(67.+7.*FMath::Sin(7.*Time)),28.,Time*4.,12,4.f,.91f,true);
   for(int I=0;I<5;++I){
    const double A=I*UE_TWO_PI/5.+Time*4.;
    auto Strand=Center+FVector(FMath::Cos(A)*40.,FMath::Sin(A)*40.,34.);
    Stroke(Strand,Center+Up*102.,Side,4.f,.91f);
   }
  }else if(Mode==Cloud){
   for(int I=0;I<3;++I){
    const auto Tip=Center+Up*(349.-I*70.-T*88.);
    Stroke(Tip-Side*27.+Up*12.,Tip-Side*4.-Up*23.,Face,4.5f,.89f);
    Stroke(Tip+Side*27.+Up*12.,Tip+Side*4.-Up*23.,Face,4.5f,.89f);
   }
  }else{
   for(int I=0;I<5;++I){
    const double A=I*UE_TWO_PI/5.-Time;
    const auto Outer=Center+FVector(FMath::Cos(A),FMath::Sin(A),0)*Shape.Radius;
    Stroke(Outer,Center+Up*55.,Up,4.f,.78f);
   }
  }
 }
 if(Vert.IsEmpty()){FX->SetVisibility(false);return;}
 Surface->SetVectorParameterValue(TEXT("AtlasState"),FLinearColor(F.Age,.83f*Strength,1.f));
 if(FX->GetNumSections()&&FX->GetProcMeshSection(0)->ProcVertexBuffer.Num()==Vert.Num())
  FX->UpdateMeshSection(0,Vert,{},UV,Phase,{},{},Tints,{});
 else FX->CreateMeshSection(0,Vert,Faces,{},UV,Phase,{},{},Tints,{},false);
 FX->SetVisibility(true);
}
}
