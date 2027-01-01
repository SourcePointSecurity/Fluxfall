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
 if(Arsenal::Handles(M)){
  const uint32 RGB=Arsenal::Design(M).Glow;
  return FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB));
 }
 static const FColor Tint[]={FColor(164,255,70),FColor(255,164,83),FColor(103,234,255),FColor(246,132,255),
   FColor(67,255,222),FColor(255,90,64),FColor(128,189,255),FColor(255,222,94),
  FColor(87,239,255),FColor(255,197,94),FColor(174,177,255),
  FColor(255,91,121),FColor(255,136,48),FColor(117,254,174)};
 static_assert(UE_ARRAY_COUNT(Tint)==Models+Highwater::Models+Archipelago::Models);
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
 static const TCHAR* const Files[]={TEXT("mainspring_"),TEXT("turnstile_"),TEXT("crosstie_"),TEXT("palisade_"),
   TEXT("gannet_"),TEXT("killick_"),TEXT("snowline_"),TEXT("thresher_"),TEXT("fulmar_"),TEXT("catspaw_"),TEXT("polestar_"),TEXT("cutwater_"),TEXT("helmsman_"),TEXT("shearwater_")};
 static_assert(UE_ARRAY_COUNT(Files)==AfterstormBook::Models+Highwater::Models+Archipelago::Models);
 for(int I=0;I<int(UE_ARRAY_COUNT(Files));++I)
  if(Shape.StartsWith(Files[I],ESearchCase::CaseSensitive))return AfterstormBook::Mainspring+I;
 for(int32 M=Arsenal::FirstModel;M<Arsenal::ModelCount;++M)
  if(Shape.StartsWith(Arsenal::Label(M).Prefix,ESearchCase::CaseSensitive))return M;
 return INDEX_NONE;
}
FColor FAfterstormRig::Tint(int32 Id)
{
 return Highwater::SharedRig(Id)?AfterstormFrame::Primary(Id):FColor::White;
}
bool FAfterstormRig::IsEmitter(int32 Id,FColor Color)
{
 return Highwater::SharedRig(Id)&&Color==AfterstormFrame::Primary(Id);
}
void FAfterstormRig::Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Lamp)
{
 *this=FAfterstormRig{};
 if(!Highwater::SharedRig(Id)||!F.Weapon||!F.ReloadMag)return;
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
 if(Arsenal::Handles(Model))Machine.Advance(Dt);
 const auto Parts=Arsenal::Handles(Model)?Machine.Solve(Model,State,Alpha):Movement.Solve(Highwater::Socket(Model),State,Alpha,F.Ammo,F.P->Magazine());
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
 const auto Path=Arsenal::Handles(Model)?Arsenal::ReloadPose(Model):AfterstormFrame::ReloadPaths[Highwater::Socket(Model)-AfterstormBook::Mainspring];
 At.Z+=(Path.Lift-9.5)*Dip;
 Facing.Pitch+=(Path.Pitch-2.)*Dip;
 Facing.Yaw+=(Path.Yaw+23.)*Dip;
 Facing.Roll+=(Path.Roll-70.)*Dip;
 F.Weapon->SetRelativeLocationAndRotation(At,Facing);
}
FVector FAfterstormRig::Tip(const AField& F)const
{
 const int M=F.P->Gun().Model;
 if(!Highwater::SharedRig(M)||!F.Weapon)return F.Eye->GetComponentLocation();
 const float End=AfterstormFrame::Barrel[Highwater::Socket(M)-AfterstormBook::Mainspring];
 return F.Outlands.FlashSocket(F,F.Weapon->GetComponentTransform().TransformPosition({End,0,2.5}));
}
void FAfterstormRig::Shot(AField& F,float Delay,bool Bonus,bool Show)
{
 using namespace AfterstormFrame;
 if(!Active())return;
 Movement.Fire(Highwater::Socket(Model),Delay,Bonus);
 if(Arsenal::Handles(Model))Machine.Fire(Model,Delay,Bonus);
 if(!Show)return;
 const FVector Point=Tip(F);
 if(Point.ContainsNaN()||FVector::DistSquared(Point,F.Eye->GetComponentLocation())<256.)return;
 constexpr float Times[]={.025f,.043f,.047f,.052f};
 constexpr float Size[]={7.f,11.f,8.f,13.f};
 const int Id=Highwater::Socket(Model)-Mainspring;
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
 if(Arsenal::Handles(Model)){
  const auto& Row=Arsenal::Design(Model);
  const auto& Cover=Arsenal::Shape(Model);
  const int Prongs=Bonus?4:2;
  const double Radius=2.84+.11*Cover.Teeth;
  const double Length=8.2+.013*Row.Period+(Bonus?6.:0.);
  for(int J=0;J<Prongs;++J){
   const auto Face=Y.RotateAngleAxis(360.*J/Prongs+Machine.Angle+Cover.Twist,X);
   const auto Edge=Face.RotateAngleAxis(Cover.Twist*1.2,X);
   const auto StartPoint=Point+Face*1.41;
   const auto EndPoint=Point+Edge*Radius+X*Length;
   F.TraceLight(StartPoint,EndPoint,Arsenal::Lamp(Row),Bonus?.85f:.54f,Bonus?.069f:.041f);
  }
  return;
 }
 if(Archipelago::Handles(Model)){
  // Keep the existing flash limit, spark budget and muzzle obstruction test.
  // Each discharge follows the actual bore axis, never the world axes.
  const int Color=Archipelago::Lamp(Model);
  const float Life=Bonus?.064f:.037f;
  const auto Z=Q.GetAxisZ();
  if(Model==Archipelago::Polestar||Model==Archipelago::Shearwater){
   const bool Rail=Model==Archipelago::Polestar;
   const double Gap=Rail?2.1:1.4;
   const double BeamReach=Rail?(Bonus?32.:17.):13.;
   for(int S:{-1,1}){
    const auto Offset=(Rail?Z:Y)*double(S);
    F.TraceLight(Point+Offset*Gap,Point+X*BeamReach+Offset*(Rail?0.:F.Aim>.74f?1.9:5.1),Color,.66f,Life);
   }
   return;
  }
  if(Model==Archipelago::Helmsman){
   if(Bonus)for(int S:{-1,1})F.TraceLight(Point+Y*(2.*S),Point+Y*(6.*S)+Z*7.+X*4.,Color,.71f,Life);
   return;
  }
  const bool Fan=Model==Archipelago::Cutwater;
  const bool Pistol=Model==Archipelago::Catspaw;
  const auto Axis=Fan?Y.RotateAngleAxis(-F.Afterstorm.Cycle.Angle,X):Pistol?Z:Y;
  for(int S:{-1,1}){
   const auto Side=Axis*double(S);
   F.TraceLight(Point+Side*(Fan?3.14:1.5),Point+Side*(Fan?8.:Pistol?3.:Bonus?1.:4.)+X*(Bonus?16.:8.),Color,.59f,Life);
  }
  return;
 }
 if(Highwater::Handles(Model)){
  // Thin slices of the discharge at the two induction rings or side bores.
  const int Arms=Model==Highwater::Killick?3:Model==Highwater::Thresher?6:4;
  for(int I=0;I<Arms;++I){
   const auto Dir=Y.RotateAngleAxis(360.*I/Arms+F.Afterstorm.Phase*19.,X);
   const double SizeCM=Bonus?7.:4.;
   const auto From=Point+Dir*1.8;
   const auto To=Point+X*(Model==Highwater::Snowline?26.:12.)+Dir*SizeCM;
   F.TraceLight(From,To,Model==Highwater::Killick||Model==Highwater::Thresher?0:5,.66f,Bonus?.075f:.044f);
  }
  return;
 }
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
