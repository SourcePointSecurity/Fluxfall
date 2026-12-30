#include "FieldSuitLens.h"
#include "FieldSuitLensArt.h"
#include "FittedCloth.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace SuitLoupe
{
namespace
{
using FPiece=FFieldSuit::FPiece;
constexpr int Housing=0,ScaleRing=1,Claw=2,Panel=3;
constexpr int Crown=10,RankStart=Crown+1;
constexpr double Depth=7.;
static_assert(UE_ARRAY_COUNT(Art::Rest)==FluxAttire::Body+1&&
 UE_ARRAY_COUNT(Art::Paints)==Crown&&UE_ARRAY_COUNT(Art::Latches)==3);

FColor Swatch(int Paint,const FPiece& Design)
{
 FColor Result;
 if(Paint>=RankStart){
  const int Track=(Paint-RankStart)/3,Point=(Paint-RankStart)%3;
  static const FLinearColor Bands[]={{.34f,.93f,.73f},{.68f,.44f,1.f},{1.f,.58f,.2f}};
  const bool On=Design.Ranks[Track]>Point;
  Result=On?Bands[Track].ToFColor(false):FColor(12,23,36);
  Result.A=On?127:0;
 }else{
  const bool Top=Paint==Crown;
  const unsigned Color=Top?FluxAttire::Hue[FMath::Clamp(Design.Tier,0,FluxAttire::Tiers-1)]:Art::Paints[Paint];
  Result=FLinearColor::FromSRGBColor(FColor((Color>>16)&255,(Color>>8)&255,Color&255)).ToFColor(false);
  Result.A=Top?122:Paint==7?85:Paint==8?23:0;
 }
 return Result;
}

// Revolve each closed profile. Vertices are shared around each course
// for continuous highlights, with a split along every turned chamfer.
// A partial arc also receives two flat ends in opposite winding order.
FProcMeshSection Turned(int Node,const FPiece& Design)
{
 FProcMeshSection Out;
 const auto X=FVector::ForwardVector;
 auto Put=[&](const FVector& P,const FVector& N,const FVector& U,FColor Paint) {
  auto& V=Out.ProcVertexBuffer.AddDefaulted_GetRef();
  V.Position=P;V.Normal=N;V.Tangent=FProcMeshTangent(U,false);V.Color=Paint;
  V.UV0=FVector2D(P|U,P|(N^U))/286.;
  Out.SectionLocalBox+=P;
 };
 auto Face=[&](int A,int B,int C){
  Out.ProcIndexBuffer.Add(A);Out.ProcIndexBuffer.Add(B);Out.ProcIndexBuffer.Add(C);
 };
 for(const auto& Arc:Art::Sweeps){
  if(Arc.Node!=Node)continue;
  const auto Tint=Swatch(Arc.Paint,Design);
  const auto* Path=Art::Profile+Arc.First;
  for(int Copy=0;Copy<Arc.Copies;++Copy){
   const double Begin=Arc.Start+Copy*Arc.Delta;
   for(int I=0;I<=Arc.Steps;++I){
    const double T=FMath::DegreesToRadians(Begin+Arc.Arc*I/Arc.Steps);
    const FVector R(0.,FMath::Cos(T),FMath::Sin(T));
    // A radial strip has constant spacing between each pair of vertices.
    const int Base=Out.ProcVertexBuffer.Num();
    for(int K=0;K<Arc.Count;++K){
     const auto A=Path[K],B=Path[(K+1)%Arc.Count];
     const FVector N=(R*(B.Depth-A.Depth)-X*(B.Radius-A.Radius)).GetSafeNormal();
     const FVector U=FMath::Abs(N.X)>.94?(FVector::RightVector-N*N.Y).GetSafeNormal():X^R;
     Put(X*A.Depth+R*A.Radius,N,U,Tint);
     Put(X*B.Depth+R*B.Radius,N,U,Tint);
     if(I>0){
      const int D=Base+K*2,P=D-Arc.Count*2;
      if(B.Radius>0.)Face(P,P+1,D+1);
      if(A.Radius>0.)Face(P,D+1,D);
     }
    }
   }
   if(Arc.Arc<360.){
    for(int End=0;End<2;++End){
     const int Base=Out.ProcVertexBuffer.Num();
     const double T=FMath::DegreesToRadians(Begin+End*Arc.Arc);
     const FVector R(0.,FMath::Cos(T),FMath::Sin(T));
     const auto N=(X^R)*(End?1.:-1.);
     for(int K=0;K<Arc.Count;++K)Put(X*Path[K].Depth+R*Path[K].Radius,N,X,Tint);
     for(int K=1;K+1<Arc.Count;++K)Face(Base,Base+K+1-End,Base+K+End);
    }
   }
  }
 }
 return Out;
}

template<class T> void Release(TWeakObjectPtr<T>& Link)
{
 if(auto* Component=Link.Get())Component->DestroyComponent();
 Link.Reset();
}
}

bool FAssembly::Supported()
{
 static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"))||
                            FParse::Param(FCommandLine::Get(),TEXT("PlainCapeFlight"));
 return !Disabled&&FApp::CanEverRender();
}

int32 FAssembly::Layout(int32 Slot,bool Mantles)
{
 return Slot<FluxAttire::Body?(Mantles?3:0):Slot<19?1:2;
}

double FAssembly::ModelX(int32 LayoutId){return Art::Layouts[LayoutId].ModelX;}

bool FAssembly::Create(AField& F)
{
 auto* Metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Coinsmith.M_Coinsmith"),nullptr,LOAD_NoWarn|LOAD_Quiet);
 if(!Metal)return false;
 auto* Pivot=NewObject<USceneComponent>(&F,NAME_None,RF_Transient);
 Pivot->SetupAttachment(F.Eye);
 Pivot->SetCanEverAffectNavigation(false);
 Pivot->RegisterComponent();Mount=Pivot;
 auto Mesh=[&](const FProcMeshSection* Piece)->UProceduralMeshComponent*{
  auto* M=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
  M->SetupAttachment(Pivot);
  M->SetCanEverAffectNavigation(false);M->SetGenerateOverlapEvents(false);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetReceivesDecals(false);M->SetCastShadow(false);
  if(Piece){
   M->SetProcMeshSection(0,*Piece);
   M->SetMaterial(0,Metal);
  }
  M->RegisterComponent();
  return M;
 };
 const auto Case=Turned(Housing,{});
 const auto Ticks=Turned(ScaleRing,{});
 const auto Pawl=Turned(Claw,{});
 Body=Mesh(&Case);Vernier=Mesh(&Ticks);
 for(auto& Joint:Latch)Joint=Mesh(&Pawl);
 Stones=Mesh(nullptr);Stones->SetMaterial(0,Metal);
 Replica=Mesh(nullptr);
 auto Illuminate=[&](FLinearColor Tone,float Intensity,float Radius){
  auto* Lamp=NewObject<UPointLightComponent>(&F,NAME_None,RF_Transient);
  Lamp->SetupAttachment(F.Eye);
  Lamp->SetCastShadows(false);
  Lamp->SetVolumetricScatteringIntensity(0.f);
  Lamp->SetAttenuationRadius(Radius);
  Lamp->SetLightColor(Tone);Lamp->SetIntensity(Intensity);
  Lamp->RegisterComponent();
  return Lamp;
 };
 Key=Illuminate({1.f,.93f,.82f},1.45f,5.6f);
 // The short, constant fill reaches the underside of a tilted setting.
 // Both pools end in front of the wearer, keeping the outfit lights intact.
 Fill=Illuminate({.62f,.81f,1.f},.46f,4.7f);
 Start=F.Clock;
 return true;
}

bool FAssembly::Copy(UProceduralMeshComponent& Worn,const FittedCloth::FSilk* Weave)
{
 // Copy the fitted geometry after dyeing and relief mapping. Keep the
 // real fitted material instances, including the live tier lamp. No
 // mesh reads, second dye pass or section rebuilds on orbit frames.
 auto* Sample=Replica.Get();
 if(!Sample||!Worn.GetNumSections())return false;
 Sample->ClearAllMeshSections();Sample->EmptyOverrideMaterials();
 FBox Bounds(ForceInit);
 for(int K=0;K<Worn.GetNumSections();++K){
  const auto* Section=Worn.GetProcMeshSection(K);
  auto* Material=Worn.GetMaterial(K);
  if(!Section||!Material||!Section->ProcVertexBuffer.Num())return false;
  Sample->SetProcMeshSection(K,*Section);
  Sample->SetMaterial(K,Material);
  if(!Weave)Bounds+=Section->SectionLocalBox;
 }
 double Radius=0.;
 if(Weave){
  // A player may inspect at the peak of a gust. Fit the rest pattern
  // plus the spring lattice's full excursion, independent of that frame.
  Center=Weave->RestCenter;
  Radius=Weave->RestRadius+16.;
 }else{
  if(!Bounds.IsValid)return false;
  Center=Bounds.GetCenter();
  double R2=0.;
  for(int K=0;K<Worn.GetNumSections();++K){
   for(const auto& V:Worn.GetProcMeshSection(K)->ProcVertexBuffer)
    R2=FMath::Max(R2,FVector::DistSquared(V.Position,Center));
  }
  Radius=FMath::Sqrt(R2);
 }
 if(Radius<.1||!FMath::IsFinite(Radius))return false;
 Scale=73./Radius;
 Source=&Worn;
 return true;
}

bool FAssembly::Present(AField& F,UProceduralMeshComponent& Worn,const FPiece& Design,
 int32 Slot,int32 LayoutId,bool Refresh,const FittedCloth::FSilk* Weave,bool Motion,float Yaw,float Pitch,double UnitsPerDepth)
{
 if(!Mount.IsValid()&&!Create(F))return false;
 if(!Replica.IsValid()||!Key.IsValid()||!Fill.IsValid()||!Stones.IsValid()||!Vernier.IsValid()||!Body.IsValid())return false;
 const bool Changed=Focus!=Slot||Cut!=Design.Cut||Source.Get()!=&Worn;
 if(Changed||Refresh){
  if(!Copy(Worn,Weave))return false;
  Stones->SetProcMeshSection(0,Turned(Panel,Design));
  if(Changed)Picked=F.Clock;
  Focus=Slot;Cut=Design.Cut;
 }
 const auto Place=Art::Layouts[LayoutId];
 const double Unit=Depth*UnitsPerDepth;
 const FVector Position(Depth,(Place.X-640.)*Unit,(360.-Place.Y)*Unit);
 const double Deploy=Motion?FMath::SmoothStep(0.,.24,double(F.Clock-Start)):1.;
 const double Close=Motion?FMath::SmoothStep(0.,.30,double(F.Clock-Picked)):1.;
 const double Remain=1.-Close;
 const double Beat=Motion?FMath::Sin(double(F.Clock-Start)*1.45)*Close:0.;
 const double Size=Unit*Place.Size*.01*(.54+.46*Deploy);
 // Align the iris to the ray from the eye, including on wide screens.
 Mount->SetRelativeTransform(FTransform(Position.Rotation(),Position,FVector(Size)));
 const double Dial=Yaw+40.*Remain+4.*Beat;
 Vernier->SetRelativeRotation(FRotator(0.,0.,-Dial));
 for(int I=0;I<3;++I){
  if(!Latch[I].IsValid())return false;
  const FRotator Aim(0.,0.,-Art::Latches[I]);
  const double Slide=FMath::SmoothStep(0.,.8,Close-.1*I);
  Latch[I]->SetRelativeLocationAndRotation(Aim.RotateVector(FVector(-1.6*Remain,-6.8*(1.-Slide),0.)),Aim);
 }
 const bool Ring=Slot>=FluxAttire::Body;
 const double Rest=Art::Rest[FMath::Min(Slot,FluxAttire::Body)];
 const double Tilt=(Ring?24.:Slot==FluxAttire::Cloak?1.:9.)+FMath::Clamp(Pitch,-27.f,27.f)+3.*Beat;
 const auto Rotation=FRotator(Tilt,Yaw,0.).Quaternion()*FRotator(0.,Rest+6.*Beat-22.*Remain,0.).Quaternion();
 const double Factor=Scale*(.82+.18*Close);
 Replica->SetRelativeTransform(FTransform(Rotation,-Rotation.RotateVector(Center*Factor),FVector(Factor)));
 const double Sweep=Motion&&F.OutputCab.Applied.Flash>25?.57*Beat+2.7*Remain:0.;
 Key->SetRelativeLocation(Position+FVector(-2.8,-1.25+Sweep,1.36));
 Fill->SetRelativeLocation(Position+FVector(-2.17,1.48,-1.37));
 return true;
}

void FAssembly::Hide()
{
 Release(Fill);Release(Key);Release(Replica);Release(Stones);
 for(auto& Joint:Latch)Release(Joint);
 Release(Vernier);Release(Body);Release(Mount);
 Source.Reset();Focus=Cut=INDEX_NONE;
}

#if !UE_BUILD_SHIPPING
bool FAssembly::Inspect(UProceduralMeshComponent* Worn,const FPiece& Design,int32 Slot,
 FTransform& Model,FTransform& Slide)const
{
 const auto* Pivot=Mount.Get();
 auto* Sample=Replica.Get();
 if(!Worn||Source.Get()!=Worn||Focus!=Slot||Cut!=Design.Cut||!Pivot||!Sample||
    !Pivot->IsRegistered()||!Pivot->IsVisible()||Pivot->GetOwner()!=Worn->GetOwner()||
    Pivot->GetRelativeLocation().X<5.||!Key.IsValid()||!Key->IsRegistered()||
    Key->GetAttachParent()!=Pivot->GetAttachParent()||!Key->IsVisible()||
    !Fill.IsValid()||!Fill->IsRegistered()||!Fill->IsVisible()||
    Fill->GetAttachParent()!=Pivot->GetAttachParent()||
    !Fill->GetRelativeLocation().Equals(Pivot->GetRelativeLocation()+FVector(-2.17,1.48,-1.37),.0001))return false;
 if(const auto* Owner=Cast<AField>(Pivot->GetOwner());Owner&&(Owner->Tune[6]<=.5f||Owner->OutputCab.Applied.Flash<=25)){
  if(!Key->GetRelativeLocation().Equals(Pivot->GetRelativeLocation()+FVector(-2.8,-1.25,1.36),.0001))return false;
 }
 auto Live=[&](UProceduralMeshComponent* M){
  return M&&M->IsRegistered()&&M->IsVisible()&&M->GetAttachParent()==Pivot&&
    M->GetNumSections()>0&&M->Bounds.SphereRadius>0.&&M->GetComponentQuat().IsNormalized()&&
    !M->GetComponentTransform().ContainsNaN()&&M->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
    !M->GetGenerateOverlapEvents()&&(M==Sample||GetNameSafe(M->GetMaterial(0))==TEXT("M_Coinsmith"));
 };
 if(!Live(Body.Get())||!Live(Vernier.Get())||!Live(Stones.Get())||!Live(Sample)||
    Sample->GetNumSections()!=Worn->GetNumSections())return false;
 for(auto& Arm:Latch)if(!Live(Arm.Get()))return false;
 const auto* PanelMesh=Stones->GetProcMeshSection(0);
 if(!PanelMesh)return false;
 int32 Vtx=0;
 for(const auto& Arc:Art::Sweeps)if(Arc.Node==Panel){
  if(!PanelMesh->ProcVertexBuffer.IsValidIndex(Vtx)||PanelMesh->ProcVertexBuffer[Vtx].Color!=Swatch(Arc.Paint,Design))return false;
  Vtx+=Arc.Count*2*(Arc.Steps+1+(Arc.Arc<360.?1:0))*Arc.Copies;
 }
 if(Vtx!=PanelMesh->ProcVertexBuffer.Num())return false;
 Model=Sample->GetRelativeTransform();
 Slide=Latch[2]->GetRelativeTransform();
 for(int K=0;K<Sample->GetNumSections();++K){
  const auto* A=Worn->GetProcMeshSection(K);
  const auto* B=Sample->GetProcMeshSection(K);
  if(!A||!B||!Sample->GetMaterial(K)||Sample->GetMaterial(K)!=Worn->GetMaterial(K)||
     !A->bSectionVisible||!B->bSectionVisible||A->ProcIndexBuffer!=B->ProcIndexBuffer||
     A->ProcVertexBuffer.Num()!=B->ProcVertexBuffer.Num())return false;
  for(int I=0;I<A->ProcVertexBuffer.Num();++I){
   const auto& P=A->ProcVertexBuffer[I];
   const auto& Q=B->ProcVertexBuffer[I];
   if(P.Position!=Q.Position||P.Color!=Q.Color||P.Normal!=Q.Normal||P.UV0!=Q.UV0||
      P.Tangent.TangentX!=Q.Tangent.TangentX||P.Tangent.bFlipTangentY!=Q.Tangent.bFlipTangentY||
      Q.Normal.ContainsNaN()||Model.TransformPosition(Q.Position).SizeSquared()>77.*77.)return false;
  }
 }
 return true;
}
#endif
}
