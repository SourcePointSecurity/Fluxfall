#include "SunforgeFX.h"
#include "SunforgeMotion.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace FluxContact { bool Path(AField*,FVector,FVector); }

namespace Sunforge
{
static UMaterialInterface* SurfaceAsset()
{
 static TStrongObjectPtr<UMaterialInterface> Material(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Kindling.M_Kindling")));
 return Material.Get();
}
struct FBolt
{
 FVector A,B;
 float Width,Tip;
};
struct FLightPath
{
 FVector Point=FVector::ZeroVector,End=FVector::ZeroVector,Normal=FVector::UpVector;
 TArray<FBolt,TInlineAllocator<36>> Tree;
 float Age=0,Duration=1,Scale=1,Seed=0;
 int32 Noise=0;
 bool Arc=false,Violet=false,Ground=true;
};
struct FSheet
{
 TArray<FVector> Vertices;
 TArray<int32> Indices;
 TArray<FVector2D> UV,Flow,Form;
 TArray<FColor> Dye;
 TWeakObjectPtr<UProceduralMeshComponent> Mesh;
 int32 Quads=0,Last=0,Allocated=0;
 FVector Eye=FVector::ZeroVector,Side=FVector::RightVector;
 float Gain=1;
 bool Quiet=false,Failed=false;
 void Start(AField& F)
 {
  Eye=F.Eye->GetComponentLocation();Side=F.Eye->GetRightVector();
  Gain=Soft(F.OutputCab.Applied.Flash);
  Quiet=F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25;
  Quads=0;Vertices.Reset();UV.Reset();Flow.Reset();Form.Reset();Dye.Reset();
 }
 bool Ready(AField& F)
 {
  if(Mesh.IsValid())return true;
  if(Failed)return false;
  auto* Surface=SurfaceAsset();
  if(!Surface){Failed=true;return false;}
  auto* M=NewObject<UProceduralMeshComponent>(&F);
  M->SetAbsolute(true,true,true);
  M->SetMobility(EComponentMobility::Movable);
  M->SetCanEverAffectNavigation(false);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetGenerateOverlapEvents(false);
  M->SetCastShadow(false);M->SetReceivesDecals(false);
  M->SetMaterial(0,Surface);
  M->RegisterComponent();
  M->SetWorldTransform(FTransform::Identity);
  Mesh=M;
  Allocated=Last=0;
  return true;
 }
 void Quad(FVector A,FVector B,FVector C,FVector D,FColor Color,int32 Shape,float Age,float Power,float Seed,
           double Bottom=0,double Top=1)
 {
  if(Power<.004f||Quads>=FSunforgeFX::MaxQuads)return;
  ++Quads;
  Vertices.Add(A);Vertices.Add(B);Vertices.Add(C);Vertices.Add(D);
  UV.Emplace(0.,Bottom);UV.Emplace(1.,Bottom);UV.Emplace(1.,Top);UV.Emplace(0.,Top);
  for(int32 I=0;I<4;++I){
   Flow.Emplace(Age,Power*Gain);Form.Emplace(double(Shape),Seed);Dye.Add(Color);
  }
 }
 FVector Normal(FVector A,FVector B)const{
  const auto R=FVector::CrossProduct(B-A,Eye-A);
  return R.GetSafeNormal(1.e-6,Side);
 }
 void Segment(FVector A,FVector B,float First,float LastWidth,FColor Color,int32 Shape,float Age,float Power,float Seed)
 {
  const auto N=Normal(A,B);
  Quad(A-N*First,A+N*First,B+N*LastWidth,B-N*LastWidth,Color,Shape,Age,Power,Seed);
 }
 void Finish(AField& F)
 {
  if(!Quads){
   if(auto* M=Mesh.Get())M->SetVisibility(false);
   return;
  }
  if(!Ready(F))return;
  auto* M=Mesh.Get();
  const int32 Limit=Quads>256?FSunforgeFX::MaxQuads:Quads>112?256:112;
  const bool Grow=Allocated<Limit;
  if(Grow){
   Indices.Reset();
   for(int32 J=0;J<Limit;++J){
    const int32 I=J*4;
    Indices.Append({I,I+1,I+2,I,I+2,I+3});
   }
   Allocated=Limit;
  }
  const int32 N=4*Allocated;
  // Degenerate quads stay close to the first live point, keeping culling tight.
  const auto Rest=Vertices[0];
  Vertices.SetNumUninitialized(N,EAllowShrinking::No);
  for(int32 J=4*Quads;J<N;++J)Vertices[J]=Rest;
  UV.SetNumZeroed(N,EAllowShrinking::No);Flow.SetNumZeroed(N,EAllowShrinking::No);
  Form.SetNumZeroed(N,EAllowShrinking::No);Dye.SetNumZeroed(N,EAllowShrinking::No);
  if(Grow)M->CreateMeshSection(0,Vertices,Indices,{},UV,Flow,Form,{},Dye,{},false);
  else M->UpdateMeshSection(0,Vertices,{},UV,Flow,Form,{},Dye,{});
  Last=Quads;
  M->SetVisibility(true);
 }
};
static bool Allow(const AField& F,FVector At)
{
 return FApp::CanEverRender()&&F.Eye&&!At.ContainsNaN()&&F.OutputCab.Applied.Flash>0&&
        FVector::DistSquared(At,F.Eye->GetComponentLocation())<7800.*7800.;
}

static void Locate(AField& F,FLightPath& P)
{
 const FVector Span=P.End-P.Point;
 const double Long=Span.Size();
 const auto Axis=Span.GetSafeNormal();
 FVector Side,Up;
 Axis.FindBestAxisVectors(Side,Up);
 const int32 Links=FMath::Clamp(FMath::RoundToInt(Long/93.),6,20);
 const double Jitter=FMath::Min(74.,Long*.073);
 FRandomStream Roll(P.Noise);
 FVector Last=P.Point;
 for(int32 I=1;I<=Links;++I){
  const float Step=float(I)/Links;
  const auto Noise=Side*Roll.FRandRange(-1,1)+Up*Roll.FRandRange(-1,1);
  auto To=I==Links?P.End:P.Point+Span*Step+Noise*Jitter*Shoulder(Step);
  if(!FluxContact::Path(&F,Last,To)){
   To=P.Point+Span*Step;
   if(!FluxContact::Path(&F,Last,To))break;
  }
  const float W=P.Scale*(I>=Links-1?.86f:1.f);
  P.Tree.Add({Last,To,W,W*.9f});
  if(I%5==3&&I<Links-1){
   FVector Branch=To;
   const auto Tip=Axis*.32+Side*(I%2?1:-1)+Up*Roll.FRandRange(-.8,.8);
   for(int32 J=0;J<3;++J){
    const auto End=Branch+Tip*(Jitter*(.64-.09*J))+Up*(Jitter*Roll.FRandRange(-.55,.55));
    if(!FluxContact::Path(&F,Branch,End))break;
    P.Tree.Add({Branch,End,W*(.76f-.12f*J),W*(.63f-.12f*J)});
    Branch=End;
   }
  }
  Last=To;
 }
}
static void Discharge(FSheet& Pen,const FLightPath& P,float T)
{
 const auto Color=P.Violet?FColor(109,35,255):FColor(12,110,255);
 const float Fuel=(Pen.Quiet?.59f:1.69f)*Spark(T);
 for(const auto& V:P.Tree){
  const double Dist=FVector::Dist(Pen.Eye,(V.A+V.B)*.5);
  if(Dist<44)continue;
  const float W=FMath::Clamp(float(.0098*Dist),2.9f,25.f)*(1.f-.49f*T);
  Pen.Segment(V.A,V.B,V.Width*W,V.Tip*W,Color,1,T,Fuel,P.Seed);
 }
}
static void Plume(FSheet& Pen,const FLightPath& P,float T)
{
 const float R=P.Scale;
 const bool Quiet=Pen.Quiet;
 const float D=float(FVector::Distance(P.Point,Pen.Eye));
 if(D<42)return;
 const float Boost=FMath::Clamp((D-42.f)/205.f,.05f,1.f);
 const float Power=Boost*(Quiet?.28f:.81f);
 const auto Axis=P.Normal;
 FVector U,V;
 Axis.FindBestAxisVectors(U,V);
 const auto Base=P.Point+Axis*6.;
 const auto BaseHue=FColor(255,53,6);
 if(P.Ground){
  const float Radius=R*(.66f+Smooth(T*1.75f)*.82f);
  const auto A=U*Radius,B=V*Radius;
  Pen.Quad(Base-A-B,Base+A-B,Base+A+B,Base-A+B,BaseHue,3,T,Power*Spark(T),P.Seed);
 }
 FRandomStream Rand(P.Noise);
 const int Cost=Quiet?2:D>2850?4:7;
 for(int I=0;I<Cost;++I){
  const float Bearing=I*2.39996f+P.Seed;
  const auto Out=U*FMath::Cos(Bearing)+V*FMath::Sin(Bearing);
  const auto Cross=FVector::CrossProduct(Axis,Out);
  const float Wait=I==0?0.f:Rand.FRandRange(0.f,.15f);
  const float Life=I==0?.94f:Rand.FRandRange(.47f,.83f);
  const float H=I==0?1.87f:Rand.FRandRange(.82f,1.52f);
  const float Rise=Sat((T-Wait)/Life);
  if(Rise>=1||Rise<=0)continue;
  const float Height=H*R*(.36f+.63f*Smooth(Rise*3.f))*(1-.43f*Rise);
  const float Offset=I?R*Rand.FRandRange(.16f,.52f):0;
  const auto Root=Base+Out*Offset+Axis*(Rise*Rise*.40f*R);
  const auto Wind=(FVector::UpVector*.31+Out*(I?.28:.07))*Height;
  const auto Right=Pen.Normal(Root,Root+Axis*Height+Wind);
  const float W=R*(I?.29f:.50f)*(1.f-.44f*Rise);
  const auto Tint=I%3==0?FColor(255,105,10):FColor(255,31,2);
  const int Cuts=Quiet?2:4;
  FVector Edge=Root,Width=Right*W;
  for(int J=1;J<=Cuts;++J){
   const float F=float(J)/Cuts;
   const float Curl=Quiet?0:.115f*FMath::Sin(4.9f*F+Bearing-5.1f*Rise);
   const auto Tip=Root+Axis*(Height*F)+Wind*(F*F)+Cross*(Height*F*Curl);
   const auto Spread=(Right+Out*(Curl-.13f))*W*(1.f-F*.52f);
   Pen.Quad(Edge-Width,Edge+Width,Tip+Spread,Tip-Spread,Tint,0,Rise,
            Power*Envelope(Rise)*(I?.94f:1.03f),Bearing,F-1.f/Cuts,F);
   Edge=Tip;Width=Spread;
  }
 }
 if(Quiet)return;
 Rand.Initialize(P.Noise^0x51f18a);
 const int Sparks=D>3100?6:16;
 for(int I=0;I<Sparks;++I){
  const float Angle=I*2.39996f+P.Seed;
  const auto Direction=U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
  const float Side=Rand.FRandRange(.77f,3.1f),Lift=Rand.FRandRange(1.98f,5.9f);
  const float Life=Rand.FRandRange(.37f,.78f);
  const float Time=P.Age-Rand.FRandRange(0,.11f);
  if(Time<=0||Time>=Life)continue;
  const auto Head=Flight(Time,Life,Side,Lift,R);
  const auto Tail=Flight(FMath::Max(0.f,Time-.045f),Life,Side,Lift,R);
  const auto A=Base+Direction*Head.Forward+Axis*Head.Height;
  const auto B=Base+Direction*Tail.Forward+Axis*Tail.Height;
  Pen.Segment(B,A,R*.011f,R*.044f,BaseHue,2,T,Head.Opacity*Power*4.7f,P.Seed);
 }
}
}

struct FSunforgeScene
{
 Sunforge::FSheet Pen;
 TArray<Sunforge::FLightPath> Pulses;
 TWeakObjectPtr<UPointLightComponent> Lamp;
 Sunforge::FStats Stats;
 uint32 Serial=0;

 Sunforge::FLightPath* Begin(FVector At,float Size,bool Arc)
 {
  if(Pulses.Num()>=FSunforgeFX::MaxLive){++Stats.Dropped;return nullptr;}
  if(Pulses.Max()==0)Pulses.Reserve(FSunforgeFX::MaxLive);
  auto& P=Pulses.AddDefaulted_GetRef();
  P.Point=At;
  P.Scale=Size;
  P.Noise=int32(++Serial*0x097add63u&0x7fffffffu);
  P.Seed=float(P.Noise%6097)*.001f;
  P.Arc=Arc;
  return &P;
 }
 void Shine(AField& F,const Sunforge::FLightPath* Best,float Fuel)
 {
  if(!Best||Fuel<=0||Pen.Quiet){
   if(auto* L=Lamp.Get())L->SetVisibility(false);
   return;
  }
  auto* L=Lamp.Get();
  if(!L){
   L=NewObject<UPointLightComponent>(&F);
   L->SetAbsolute(true,true,true);
   L->SetMobility(EComponentMobility::Movable);
   L->SetCanEverAffectNavigation(false);
   L->SetIntensity(0.f);
   L->SetCastShadows(false);
   L->SetAttenuationRadius(542.f);
   L->SetSpecularScale(.16f);
   L->SetSourceRadius(67.f);
   L->SetMaxDrawDistance(3900.f);
   L->RegisterComponent();Lamp=L;
  }
  L->SetWorldLocation(Best->Arc?Best->End+FVector(0,0,39):Best->Point+Best->Normal*79.);
  L->SetLightColor(Best->Arc?(Best->Violet?FLinearColor(.45f,.13f,1):FLinearColor(.11f,.54f,1)):
    FLinearColor(1,.22f,.028f));
  L->SetIntensity(FMath::Clamp(19700.f*Pen.Gain*Fuel,0.f,26100.f));L->SetVisibility(true);
 }
 void Draw(AField& F,float Dt)
 {
  using namespace Sunforge;
  Pen.Start(F);
  for(int I=Pulses.Num()-1;I>=0;--I){
   FLightPath& P=Pulses[I];
   P.Age+=Dt;
   if(P.Age>=P.Duration||Pen.Gain<=0)Pulses.RemoveAtSwap(I,1,EAllowShrinking::No);
  }
  const FLightPath* Best=nullptr;
  float Fuel=0;
  // Give the short-lived sparks and arcs priority over lingering embers.
  for(int Pass=0;Pass<2;++Pass){
   for(int32 I=Pulses.Num()-1;I>=0;--I){
    const auto& P=Pulses[I];
    if(P.Arc!=(Pass==0))continue;
    const float T=P.Age/P.Duration;
    const auto Q=P.Arc?P.End:P.Point;
    const float Distance=float(FVector::Distance(Q,Pen.Eye));
    const float Power=(P.Arc?.48f*Spark(T):Envelope(T)*FMath::Min(1.3f,P.Scale*.013f))*
     Sat((Distance-70.f)/140.f)*Sat((3500.f-Distance)/1300.f);
    if(Power>Fuel){Fuel=Power;Best=&P;}
    if(Pen.Quads>=FSunforgeFX::MaxQuads)continue;
    if(P.Arc)Discharge(Pen,P,T);
    else Plume(Pen,P,T);
   }
  }
  Stats.Live=Pulses.Num();
  const bool Was=Pen.Mesh.IsValid();
  Pen.Finish(F);Shine(F,Best,Fuel);
  Stats.Quads=Pen.Quads;
  if(!Was&&Pen.Mesh.IsValid())++Stats.Built;
  Stats.Peak=FMath::Max(Stats.Peak,Pen.Quads);
  Stats.Sheet=Pen.Mesh.IsValid()&&Pen.Mesh->IsVisible();
  Stats.Light=Lamp.IsValid()&&Lamp->IsVisible();
  if(Stats.Light)++Stats.Glowing;
 }
};

void FSunforgeFX::Warm()
{
 if(FApp::CanEverRender())Sunforge::SurfaceAsset();
}
void FSunforgeFX::Fire(AField& F,FVector At,float Radius,FVector Surface,bool Ground)
{
 if(!FMath::IsFinite(Radius)||Radius<=0||Surface.ContainsNaN()||!Sunforge::Allow(F,At))return;
 if(!Scene)Scene=MakeShared<FSunforgeScene>();
 auto* P=Scene->Begin(At,Sunforge::Width(Radius),false);
 if(!P)return;
 P->Duration=.69f+.0016f*P->Scale;
 P->Ground=Ground;
 P->Normal=Surface.GetSafeNormal(1.e-6,FVector::UpVector);
 ++Scene->Stats.Hot;
}
void FSunforgeFX::Arc(AField& F,FVector A,FVector B,float Width,bool Violet)
{
 if(!FMath::IsFinite(Width)||Width<=0||A.ContainsNaN()||B.ContainsNaN()||FVector::DistSquared(A,B)<15.*15.||
    FVector::DistSquared(A,B)>12500.*12500.||!Sunforge::Allow(F,(A+B)*.5))return;
 if(!Scene)Scene=MakeShared<FSunforgeScene>();
 auto* P=Scene->Begin(A,FMath::Clamp(Width,.18f,3.f),true);
 if(!P)return;
 P->End=B;P->Violet=Violet;P->Duration=Violet?.275f:.31f;
 Sunforge::Locate(F,*P);
 ++Scene->Stats.Arcs;
}
void FSunforgeFX::Hit(AField& F,FVector At,float Radius,Sunforge::EMark Type)
{
 if(Type==Sunforge::EMark::Fire){
  Fire(F,At+FVector(0,0,4),Radius*.82f);
 }else if(Type==Sunforge::EMark::Storm&&Sunforge::Allow(F,At)){
  const auto Start=At+FVector(0,0,638);
  if(FluxContact::Path(&F,Start,At+FVector(0,0,12)))Arc(F,Start,At+FVector(0,0,11),1.62f);
  Fire(F,At+FVector(0,0,4),Radius*.43f);
 }
}
void FSunforgeFX::Tick(AField& F,float Dt)
{
 if(!Scene||!F.Eye||Dt<=0||!FMath::IsFinite(Dt))return;
 if(Scene->Pulses.IsEmpty())return;
 Scene->Draw(F,Dt);
}
void FSunforgeFX::Reset()
{
 if(!Scene)return;
 if(auto* M=Scene->Pen.Mesh.Get())M->DestroyComponent();
 if(auto* L=Scene->Lamp.Get())L->DestroyComponent();
 Scene.Reset();
}
Sunforge::FStats FSunforgeFX::Check()const
{
 return Scene?Scene->Stats:Sunforge::FStats{};
}
