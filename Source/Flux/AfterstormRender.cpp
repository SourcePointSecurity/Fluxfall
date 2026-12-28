#include "AfterstormFire.h"
#include "Field.h"
#include "Finish.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AfterstormFrame
{
static FColor Primary(int M)
{
 static const FColor Tint[]={FColor(164,255,70),FColor(255,164,83),FColor(103,234,255),FColor(246,132,255)};
 static_assert(UE_ARRAY_COUNT(Tint)==Models);
 return Tint[M-Mainspring];
}
static FTransform Mount(const FPose& Link)
{
 const auto R=FRotator(Link.Pitch,Link.Yaw,Link.Roll).Quaternion();
 const FVector Socket(Link.PX,Link.PY,Link.PZ),D(Link.X,Link.Y,Link.Z);
 return FTransform(R,Socket-R.RotateVector(Socket)+D);
}
}
int32 FAfterstormRig::Identify(const FString& Shape)
{
 static const TCHAR* const Files[]={TEXT("mainspring_"),TEXT("turnstile_"),TEXT("crosstie_"),TEXT("palisade_")};
 static_assert(UE_ARRAY_COUNT(Files)==AfterstormBook::Models);
 for(int I=0;I<AfterstormBook::Models;++I)
  if(Shape.StartsWith(Files[I],ESearchCase::CaseSensitive))return AfterstormBook::Mainspring+I;
 return INDEX_NONE;
}
bool FAfterstormRig::IsEmitter(int32 Id,FColor Color)
{
 return AfterstormBook::Handles(Id)&&Color==AfterstormFrame::Primary(Id);
}
void FAfterstormRig::Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Lamp)
{
 *this=FAfterstormRig{};
 if(!AfterstormBook::Handles(Id)||!F.Weapon||!F.ReloadMag)return;
 F.Badge->SetRelativeLocation({0,-3.15,0});
 const FString Name=Enamel::Model(Id);
 bool All=F.VectorParts.Num()>=6&&Action&&Action->GetNumSections()&&F.Weapon->GetNumSections()&&F.ReloadMag->GetNumSections();
 static const TCHAR* const Keys[]={TEXT("_rotor"),TEXT("_pawl_l"),TEXT("_pawl_r"),TEXT("_trigger"),TEXT("_cam"),TEXT("_iron")};
 if(All)
 {
  for(int I=0;I<6;++I)
  {
   auto* Piece=F.VectorParts[I].Get();
   if(!IsValid(Piece)){All=false;break;}
   Lamps[I+1]=FFluxVectorRig::Load(Piece,Name+Keys[I],Finish);
   Piece->SetRelativeTransform(FTransform::Identity);
   All&=Piece->GetNumSections()>0;
  }
 }
 if(!All)
 {
  for(auto& Piece:F.VectorParts)if(IsValid(Piece)){Piece->SetVisibility(false);Piece->ClearAllMeshSections();}
  if(Action)Action->ClearAllMeshSections();
  F.ReloadMag->ClearAllMeshSections();
  FFluxVectorRig::Load(F.Weapon.Get(),Name+TEXT("_preview"),Finish);
  UE_LOG(LogTemp,Warning,TEXT("Incomplete Afterstorm parts for %s. Using assembled preview."),*Name);
  *this=FAfterstormRig{};
  return;
 }
 Drive=Action;Model=Id;Lamps[0]=Lamp;
 Pose(F,0,0);Pull(F,0);
}
void FAfterstormRig::Restore(AField& F)const
{
 if(!Active()||F.VectorParts.Num()<6)return;
 for(int I=0;I<6;++I)
 {
  const bool Visible=F.Weapon->IsVisible()&&(I!=5||!F.Sights.Ready());
  if(F.VectorParts[I]->IsVisible()!=Visible)F.VectorParts[I]->SetVisibility(Visible);
 }
}
void FAfterstormRig::Pose(AField& F,float Alpha,float Dt)
{
 using namespace AfterstormFrame;
 if(!Active()||!Drive.IsValid())return;
 const auto& State=F.Afterstorm.Cycle;
 Movement.Advance(Dt);
 const auto Parts=Movement.Solve(Model,State,Alpha,F.Ammo,F.P->Magazine());
 Drive->SetRelativeTransform(Mount(Parts.Slide));
 for(int I=0;I<5;++I)if(I!=3)F.VectorParts[I]->SetRelativeTransform(Mount(Parts.Body[I]));
 Restore(F);
 const float Flash=FMath::Min(1.f,FluxOutput::Lamp(F.OutputCab.Applied.Flash));
 const bool Ready=State.Charged&&Alpha<=0.f;
 const int Stage=FMath::RoundToInt(4+State.Energy*2+Parts.Pulse*(Movement.Spark?5:3)*Flash);
 const int Pack=Stage+(Ready?32:0);
 if(Pack==Glow)return;
 Glow=Pack;
 const auto Light=FMath::Lerp(FLinearColor::FromSRGBColor(Primary(Model)),FLinearColor::White,Ready?.38f:0.f);
 for(auto& Lamp:Lamps)if(auto* M=Lamp.Get())M->SetVectorParameterValue(TEXT("Color"),Light*(Stage*.48f));
}
void FAfterstormRig::Pull(AField& F,float Finger)const
{
 if(Active())F.VectorParts[3]->SetRelativeTransform(AfterstormFrame::Mount(AfterstormFrame::Trigger(Finger)));
}
void FAfterstormRig::ReloadPose(AField& F,float Dip)const
{
 if(!Active()||Dip<=0)return;
 auto At=F.Weapon->GetRelativeLocation();
 auto Facing=F.Weapon->GetRelativeRotation();
 const auto& Path=AfterstormFrame::ReloadPaths[Model-AfterstormBook::Mainspring];
 At.Z+=(Path.Lift-9.5)*Dip;
 Facing.Pitch+=(Path.Pitch-2.)*Dip;
 Facing.Yaw+=(Path.Yaw+23.)*Dip;
 Facing.Roll+=(Path.Roll-70.)*Dip;
 F.Weapon->SetRelativeLocationAndRotation(At,Facing);
}
FVector FAfterstormRig::Tip(const AField& F)const
{
 const int M=F.P->Gun().Model;
 if(!AfterstormBook::Handles(M)||!F.Weapon)return F.Eye->GetComponentLocation();
 const float End=AfterstormFrame::Barrel[M-AfterstormBook::Mainspring];
 return F.Weapon->GetComponentTransform().TransformPosition({End,0,2.5});
}
void FAfterstormRig::Shot(AField& F,float Delay,bool Bonus,bool Show)
{
 using namespace AfterstormFrame;
 if(!Active())return;
 Movement.Fire(Model,Delay,Bonus);
 if(!Show)return;
 const FVector Point=Tip(F);
 if(Point.ContainsNaN()||FVector::DistSquared(Point,F.Eye->GetComponentLocation())<256.)return;
 constexpr float Times[]={.025f,.043f,.047f,.052f};
 constexpr float Size[]={7.f,11.f,8.f,13.f};
 const int Id=Model-Mainspring;
 const float Limit=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
 const auto Hue=FMath::Lerp(FLinearColor::FromSRGBColor(Primary(Model)),FLinearColor::White,Bonus?.39f:.15f);
 F.FlashLight->SetWorldLocation(Point);
 F.FlashLight->SetLightColor(Hue);
 F.Energy=Times[Id];
 F.FlashLight->SetIntensity(F.Energy*22900.f*Limit);
 if(Limit<=0||F.Sparks.Num()>=218)return;
 F.Flare(Point,Hue*FMath::Min(1.f,Limit),Size[Id],F.Energy,2,1.16f);
 if(Limit<.9f)return;
 const auto Q=F.Weapon->GetComponentQuat();
 const auto X=Q.GetAxisX(),Y=Q.GetAxisY();
 if(Model==Crosstie)
 {
  F.TraceLight(Point+X,Point+X*29,5,.64f,.058f);
  return;
 }
 if(Model==Mainspring&&!Bonus)return;
 const auto Wing=Model==Palisade?Y.RotateAngleAxis(-F.Afterstorm.Cycle.Angle,X):Y;
 for(int S=-1;S<=1;S+=2)
 {
  const auto Side=Wing*double(S);
  if(Model==Palisade)F.TraceLight(Point+Side*3.117,Point+Side*5.+X*14.,5,.96f,.057f);
  else if(Model==Mainspring)F.TraceLight(Point+Side,Point+Side*2.+X*8.,1,.53f,.033f);
  else F.TraceLight(Point+Side*1.7,Point+Side*6.+X*12.,0,.54f,.045f);
 }
}
