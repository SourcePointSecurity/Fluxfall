#include "IronfoldRig.h"
#include "Field.h"
#include "IronfoldDrive.h"
#include "IronfoldParts.h"
#include "OutputRules.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Ironfold {
struct FRig {
 int Kind=0,Paint=0;
 bool Distant=false;
 Drive::FAdjust Adjust{};
 float Probe=0;
 bool Planted=false;
 double Surface[2]={};
 FVector Port=FVector::ZeroVector,Sensor=FVector::ZeroVector;
 FVector Thorax=FVector::ZeroVector,Seat=FVector::ZeroVector;
 FLinearColor LampColor=FLinearColor::Black;
 TWeakObjectPtr<UProceduralMeshComponent> Part[Slots];
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[2];
};
namespace Detail {
FVector Local(Drive::FPoint V){return FVector(V.X,V.Y,V.Z-85.);}
FTransform Relative(const Drive::FJoint& J){
 return FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),Local(J.P),FVector(J.Extension,1.,1.));
}
FLinearColor Glow(int Kind,int Paint){
 static const FLinearColor Pigments[2][Paints]={
  {{2.62f,.52f,.09f},{2.11f,1.64f,.29f},{.54f,2.75f,1.76f},{2.98f,.18f,.14f}},
  {{.21f,1.96f,2.88f},{2.72f,.36f,.94f},{.83f,.49f,2.91f},{2.37f,1.58f,.11f}}
 };
 return Pigments[Kind-4][Paint];
}
Drive::FAssembly Evaluate(const FRig& R,const FluxLife::FFrame& Frame){
 return R.Kind==4?Drive::Crawler(Frame,R.Adjust):Drive::Roller(Frame,R.Adjust);
}
void Apply(FRig& R,const Drive::FAssembly& Body){
 for(int I=0;I<Slots;++I){
  auto* Mesh=R.Part[I].Get();
  if(Mesh)Mesh->SetRelativeTransform(Relative(Body.Joint[I]));
 }
 R.Thorax=Local(Body.Joint[0].P);
 R.Seat=Local(Body.Joint[3].P);
 R.Port=Local(Body.Shot);
 R.Sensor=Local(Body.Joint[1].Map(R.Kind==4?23.:21.));
}
void Illuminate(FRig& R,const FluxLife::FFrame& Frame,int Level){
 // A visible charge rises from gold to a white core. Hit and stun states
 // have separate cues. Avoid dirtying shader uniforms every idle frame.
 const float W=FMath::Clamp(Frame.Wind,0.f,1.f);
 const float Flash=FMath::Clamp(FMath::Max(Frame.Hit,Frame.Shot),0.f,1.f)*FluxOutput::Lamp(Level);
 FLinearColor Tint=Glow(R.Kind,R.Paint);
 if(Frame.Stun>0.f)Tint=FLinearColor(.35f,.86f,1.16f);
 else if(W>.01f)Tint=FLinearColor(2.3f,.31f,.045f)+FLinearColor(.94f,1.82f,.39f)*W;
 else if(Frame.Guard>0.f)Tint=FLinearColor(.45f,1.58f,2.42f);
 Tint=Tint*FluxOutput::Signal(Level)+FLinearColor(1.2f,1.5f,1.5f)*Flash;
 Tint.A=1.f;
 if(R.LampColor.Equals(Tint,.025f))return;
 R.LampColor=Tint;
 for(auto& Light:R.Lamp)if(Light.IsValid())Light->SetVectorParameterValue(TEXT("Color"),Tint);
}
void Support(AField& F,const FHostile& B,FRig& R,const FluxLife::FFrame& Frame){
 if(R.Distant||Frame.Still||B.Scale<=.001f)return;
 const double Dt=Drive::Limit(Frame.Dt,0.,.1);
 if(B.Lift>3||Frame.Air>0){
  R.Adjust.Ground[0]=R.Adjust.Ground[1]=0.;
  R.Probe=0;R.Planted=false;
  return;
 }
 R.Probe-=float(Dt);
 if(R.Probe<=0){
  R.Probe=Frame.Speed>30?.052f:.17f;
  // Sample two local soles against the navigation sheet already used by AI.
  // Reject adjacent decks and ledges so a pivot cannot stretch across them.
  const auto World=B.Actor->GetActorTransform();
  const auto Contacts=Evaluate(R,Frame);
  for(int J=0;J<2;++J){
   const int Index=(R.Kind==4||Frame.Fold<=.26f?4:12)+J;
   const auto& Sole=Contacts.Joint[Index].P;
   const FVector Base=World.TransformPosition(FVector(Sole.X,Sole.Y,-85));
   double Height=0;
   if(F.Nav.Walkable(Base)){
    const double Dz=(F.Nav.OnFloor(Base).Z-Base.Z)/B.Scale;
    if(FMath::Abs(Dz)<22.)Height=Dz;
   }
   R.Surface[J]=Height;
  }
 }
 const double Blend=R.Planted?Drive::Limit(21.*Dt):1.;
 for(int J=0;J<2;++J)R.Adjust.Ground[J]=Drive::Mix(R.Adjust.Ground[J],R.Surface[J],Blend);
 R.Planted=true;
}
} // namespace Detail

bool Bind(AField& F,FHostile& B,int Kind,int Paint,bool Far){
 if(!Valid(Kind,Paint)||B.Walker||!IsValid(B.Actor)||!IsValid(B.Actor->GetRootComponent())||
    !F.GetWorld()||F.GetWorld()!=B.Actor->GetWorld())return false;
 auto R=MakeShared<FRig>();
 R->Kind=Kind;R->Paint=Paint;R->Distant=Far;
 R->LampColor=Detail::Glow(Kind,Paint)*FluxOutput::Signal(F.OutputCab.Applied.Flash);
 R->LampColor.A=1.f;
 auto Abort=[&](){
  for(auto& Mesh:R->Part)if(Mesh.IsValid())Mesh->DestroyComponent();
  return false;
 };
 // Complete the whole bill of materials before registering anything. No
 // partial body and no published references if the content is incomplete.
 for(int I=0;I<Slots;++I){
  auto* Mesh=NewObject<UProceduralMeshComponent>(B.Actor);
  if(!Mesh)return Abort();
  R->Part[I]=Mesh;
  Mesh->SetupAttachment(B.Actor->GetRootComponent());
  auto* Light=RailArt::Load(Mesh,Model(Kind,I,Paint,Far),R->LampColor,0,true);
  if(!Mesh->GetNumSections()||((I==1||(I==2&&Kind==4))&&!Light))return Abort();
  if(I==1||I==2)R->Lamp[I-1]=Light;
 }
 FluxLife::FFrame Rest;Rest.Still=true;
 Detail::Apply(*R,Detail::Evaluate(*R,Rest));
 for(auto& Part:R->Part){
  auto* Mesh=Part.Get();
  if(!Mesh)return Abort();
  Mesh->RegisterComponent();
  if(!Mesh->IsRegistered())return Abort();
 }
 B.Core=R->Part[1].Get();
 B.Walker=MoveTemp(R);
 return true;
}
void Pose(AField& F,FHostile& B,const FluxLife::FFrame& Frame){
 if(!B.Walker||!IsValid(B.Actor))return;
 FRig& R=*B.Walker;
 if(!Frame.Still&&Frame.Fold<.008f&&Frame.Speed>0&&Frame.Dt>0){
  const double Radius=R.Kind==4?16.:72.;
  const double Travel=Drive::Limit(Frame.Speed,0.,2400.)*Drive::Limit(Frame.Dt,0.,.1);
  R.Adjust.Travel=std::remainder(R.Adjust.Travel-Travel/(Radius*Drive::Radian*FMath::Max(.1f,B.Scale)),360.);
 }
 Detail::Support(F,B,R,Frame);
 Detail::Apply(R,Detail::Evaluate(R,Frame));
 Detail::Illuminate(R,Frame,F.OutputCab.Applied.Flash);
}
FVector Muzzle(const FHostile& B){
 return B.Walker&&IsValid(B.Actor)?B.Actor->GetActorTransform().TransformPosition(B.Walker->Port):B.At(100);
}
FVector Lens(const FHostile& B){
 return B.Walker&&IsValid(B.Actor)?B.Actor->GetActorTransform().TransformPosition(B.Walker->Sensor):B.At(100);
}
FVector Chest(const FHostile& B){
 return B.Walker&&IsValid(B.Actor)?B.Actor->GetActorTransform().TransformPosition(B.Walker->Thorax):B.At(85);
}
FVector Pelvis(const FHostile& B){
 return B.Walker&&IsValid(B.Actor)?B.Actor->GetActorTransform().TransformPosition(B.Walker->Seat):B.At(55);
}
void Scatter(AField& F,const FHostile& B){
 if(!B.Walker||!IsValid(B.Actor))return;
 const FRig& R=*B.Walker;
 // The lens and limb motion already carry the combat signal. Debris is
 // optional, so leave a still breakdown at the reduced-effects setting.
 if(F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25)return;
 const auto Origin=Lens(B);
 F.Flare(Origin,Detail::Glow(R.Kind,R.Paint),R.Kind==4?106.f:81.f,.21f,1,1.55f);
 for(int J=0;J<2;++J){
  const auto* Arm=R.Part[(R.Kind==4?12:16)+J].Get();
  if(!Arm)continue;
  const FVector Point=Arm->GetComponentLocation();
  const int Chips=F.OutputCab.Applied.Flash<100?2:4;
  for(int I=0;I<Chips;++I){
   const FVector Axis=FRotator(13.+I*17.,B.Turn+(J?1:-1)*(35.+I*22.),0.).Vector();
   F.Particle(Point,Axis*(216.+73.*I),FVector(10.+I*4.,3.5,2.2),.19f+.036f*I,R.Kind==5);
  }
 }
}
} // namespace Ironfold
