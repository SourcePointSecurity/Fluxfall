#include "WorkshopRig.h"
#include "Field.h"
#include "OutputRules.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace WorkshopFit
{
struct FAnchor
{
 double Exit,Axis,Length,Width,Height,Tube,Shell,Top,Hold,Chin,Stop;
 double Heel,Side,Foot,Feed,Depth,Rear,Cheek,Pad,Rail,Face,Rise,Size;
 double FeedPitch,GripX,GripZ,GripPitch,GripScaleX,GripScaleY,GripScaleZ;
};
static constexpr FAnchor Table[]={
#include "WorkshopSeats.inl"
};
static_assert(UE_ARRAY_COUNT(Table)==134);
struct FPin {double X,Y,Z,Scale;};
struct FRow {FPin Pivot[FWorkshopRig::AuxCount];};
static constexpr FRow Moving[]={
#include "FiringSeats.inl"
};
static_assert(UE_ARRAY_COUNT(Moving)==UE_ARRAY_COUNT(Table));
static_assert(BenchRules::Legacy==BenchRules::TriggerGroup&&
              BenchRules::Functional-BenchRules::Legacy==FWorkshopRig::AuxCount);
static constexpr double Aperture[]={7.43,8.44,6.13,7.82,7.91,8.43,9.52,8.64};
static constexpr uint32 Tones[]={0xff312e,0xffc647,0x5affd5,0x85aae9,0xf5f0e2,0xff6934,0x74cdff,0xcf84ff};
static_assert(UE_ARRAY_COUNT(Aperture)==FWorkshopRig::Variants&&UE_ARRAY_COUNT(Tones)==FWorkshopRig::Variants);
static bool Valid(int32 Model){return Model>=0&&Model<int32(UE_ARRAY_COUNT(Table));}
static FLinearColor Signal(int32 Item)
{
 const uint32 Hex=Tones[FMath::Clamp(Item,1,FWorkshopRig::Variants)-1];
 return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
}
static UProceduralMeshComponent* Mesh(AField& Field,USceneComponent* Parent,bool Handheld=true)
{
 auto* Piece=NewObject<UProceduralMeshComponent>(&Field);
 Piece->SetupAttachment(Parent);
 // The receiver has its own depth scale. A late-bound magazine or stock
 // must use that same projection, but a dot on a wall remains in the world.
 if(Handheld&&Field.Weapon&&Field.Weapon->IsFirstPersonRelevant())
  Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
 Piece->SetCastShadow(false);
 Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Piece->SetGenerateOverlapEvents(false);
 Piece->SetCanEverAffectNavigation(false);
 Piece->SetVisibility(false);
 Piece->RegisterComponent();
 return Piece;
}
static void Reveal(USceneComponent* Part,bool Show)
{
 if(!Part)return;
 if(Part->bHiddenInGame==Show)Part->SetHiddenInGame(!Show);
 if(Part->IsVisible()!=Show)Part->SetVisibility(Show);
}
// Cyclone's outer barrel exits circle the bore axis at 5.1 cm. Expand just
// the aperture at bind time, retaining the bevels and all rotating inlays.
static void Widen(UProceduralMeshComponent* Piece)
{
 for(int I=0;I<Piece->GetNumSections();++I){
  auto* Section=Piece->GetProcMeshSection(I);
  if(!Section)continue;
  TArray<FVector> Positions;
  Positions.Reserve(Section->ProcVertexBuffer.Num());
  for(const auto& V:Section->ProcVertexBuffer){
   FVector P=V.Position;
   const double Radius=FMath::Sqrt(P.Y*P.Y+P.Z*P.Z);
   const double Scale=.43+1.58/FMath::Max(Radius,.1);
   P.Y*=Scale;P.Z*=Scale;Positions.Add(P);
  }
  Piece->UpdateMeshSection(I,Positions,{},{},{},{});
 }
}
static UMaterialInstanceDynamic* Skin(UProceduralMeshComponent* Part,int Item)
{
 const auto Ink=Signal(Item);
 UMaterialInstanceDynamic* Glow=nullptr;
 for(int K=0;K<Part->GetNumSections();++K){
  auto* Mat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(K));
  if(!Mat)continue;
  const auto Dye=Mat->K2_GetVectorParameterValue(TEXT("Color"));
  if(Dye.B>1.8f&&Dye.G>1.8f){
   Glow=Mat;Mat->SetVectorParameterValue(TEXT("Color"),Ink*2.f);continue;
  }else if(Dye.Equals(FLinearColor::FromSRGBColor(FColor(52,115,173)),.001f)){
   Mat->SetVectorParameterValue(TEXT("Color"),Ink*.38f+FLinearColor(.036f,.049f,.073f));
  }else if(Item>=6&&Dye.Equals(FLinearColor::FromSRGBColor(FColor(25,54,95)),.001f)){
   Mat->SetVectorParameterValue(TEXT("Color"),Ink*.16f+FLinearColor(.017f,.023f,.041f));
  }
  static constexpr uint32 Palette[]={0x101524,0x21283b,0x3b4759,0x19365f,0x3473ad,0x98b5d0,0xc9d6e1,0xf4faff,0xdda854};
  for(int32 J=0;J<int32(UE_ARRAY_COUNT(Palette));++J){
   const auto Hue=Palette[J];
   if(!Dye.Equals(FLinearColor::FromSRGBColor(FColor(uint8(Hue>>16),uint8(Hue>>8),uint8(Hue))),.001f))continue;
   FluxChasing::Coat(Part,K,Mat->K2_GetVectorParameterValue(TEXT("Color")),J);
   break;
  }
 }
 return Glow;
}
}
const TCHAR* FWorkshopRig::Asset(int32 Station,int32 Variant)
{
 static const TCHAR* const Names[Count][Variants]={
 {TEXT("fit_muzzle_1"),TEXT("fit_muzzle_2"),TEXT("fit_muzzle_3"),TEXT("fit_muzzle_4"),TEXT("fit_muzzle_5"),TEXT("fit_muzzle_6"),TEXT("fit_muzzle_7"),TEXT("fit_muzzle_8")},
 {TEXT("fit_barrel_1"),TEXT("fit_barrel_2"),TEXT("fit_barrel_3"),TEXT("fit_barrel_4"),TEXT("fit_barrel_5"),TEXT("fit_barrel_6"),TEXT("fit_barrel_7"),TEXT("fit_barrel_8")},
 {TEXT("fit_grip_1"),TEXT("fit_grip_2"),TEXT("fit_grip_3"),TEXT("fit_grip_4"),TEXT("fit_grip_5"),TEXT("fit_grip_6"),TEXT("fit_grip_7"),TEXT("fit_grip_8")},
 {TEXT("fit_mag_1"),TEXT("fit_mag_2"),TEXT("fit_mag_3"),TEXT("fit_mag_4"),TEXT("fit_mag_5"),TEXT("fit_mag_6"),TEXT("fit_mag_7"),TEXT("fit_mag_8")},
 {TEXT("fit_stock_1"),TEXT("fit_stock_2"),TEXT("fit_stock_3"),TEXT("fit_stock_4"),TEXT("fit_stock_5"),TEXT("fit_stock_6"),TEXT("fit_stock_7"),TEXT("fit_stock_8")},
 {TEXT("fit_laser_1"),TEXT("fit_laser_2"),TEXT("fit_laser_3"),TEXT("fit_laser_4"),TEXT("fit_laser_5"),TEXT("fit_laser_6"),TEXT("fit_laser_7"),TEXT("fit_laser_8")}
 };
 return Station>=0&&Station<Count&&Variant>0&&Variant<=Variants?Names[Station][Variant-1]:TEXT("");
}
FTransform FWorkshopRig::Socket(int32 Model,int32 Station)
{
 if(!WorkshopFit::Valid(Model))return FTransform::Identity;
 const auto& S=WorkshopFit::Table[Model];
 switch(Station){
 case Muzzle:return FTransform(FQuat::Identity,FVector(S.Exit,0,S.Axis),FVector(S.Length,S.Width,S.Height));
 case Barrel:return FTransform(FQuat::Identity,FVector(S.Exit,0,S.Axis),FVector(S.Tube,S.Shell,S.Top));
 case Grip:return FTransform(FQuat::Identity,FVector(S.Hold,0,S.Chin),FVector(S.Stop));
 case Magazine:return FTransform(FRotator(S.FeedPitch,0,0),FVector(S.Heel,S.Side,S.Foot),FVector(S.Feed,S.Depth,S.Stop));
 case Stock:return FTransform(FQuat::Identity,FVector(S.Rear,0,S.Cheek),FVector(S.Pad,S.Stop,S.Stop));
 case Laser:return FTransform(FQuat::Identity,FVector(S.Rail,S.Face,S.Rise),FVector(S.Size));
 default:return FTransform::Identity;
 }
}
FTransform FWorkshopRig::FittedSocket(int32 Model,int32 Station,int32 Item)
{
 if(Station==Grip&&Item==3&&WorkshopFit::Valid(Model)){
  const auto& S=WorkshopFit::Table[Model];
  if(S.GripX>0)return FTransform(FRotator(S.GripPitch,0,0),FVector(S.GripX,0,S.GripZ),
    FVector(S.GripScaleX,S.GripScaleY,S.GripScaleZ));
 }
 return Socket(Model,Station);
}
namespace WorkshopFit
{
static UMaterialInstanceDynamic* Assemble(UProceduralMeshComponent* Child,int32 Model,int32 Station,int32 Item)
{
 using Rig=FWorkshopRig;
 // A factory vertical support receives the split clamp over its handle.
 // Keep the standard fore-end rail for bipods, lights and the other stops.
 const bool Integral=Station==Rig::Grip&&Item==3&&Table[Model].GripX>0;
 FluxLoadMesh(Child,Integral?TEXT("fit_grip_sleeve"):Rig::Asset(Station,Item));
 auto Mount=Rig::FittedSocket(Model,Station,Item);
 if(Model==21&&(Station==Rig::Muzzle||Station==Rig::Barrel)){
  Widen(Child);
  const double Scale=Station==Rig::Muzzle?2.98:2.93;
  Mount.SetScale3D(FVector(Mount.GetScale3D().X,Scale,Scale));
 }
 Child->SetRelativeTransform(Mount);
 return Skin(Child,Item);
}
}
void FWorkshopRig::MountDisplay(UProceduralMeshComponent* Child,int32 Model,int32 Station,int32 Item)
{
 if(!IsValid(Child))return;
 WorkshopFit::Reveal(Child,false);
 if(!WorkshopFit::Valid(Model)||!*Asset(Station,Item)){Child->ClearAllMeshSections();return;}
 WorkshopFit::Assemble(Child,Model,Station,Item);
 WorkshopFit::Reveal(Child,Child->GetNumSections()>0);
}
FTransform FWorkshopRig::AuxSocket(int32 Model,int32 Station,float Kick,float Aim,float Sway)
{
 if(!WorkshopFit::Valid(Model)||Station<0||Station>=AuxCount)return FTransform::Identity;
 const auto& Foot=WorkshopFit::Moving[Model].Pivot[Station];
 FVector Scale(Foot.Scale);
 double Pitch=0;
 switch(Station+BenchRules::Legacy){
 case BenchRules::TriggerGroup: Pitch=-7.*Kick;break;
 case BenchRules::Sling: Pitch=FMath::Clamp(double(Sway),-8.,8.);break;
 case BenchRules::Spring: Scale.X*=1.-.16*Kick;break;
 case BenchRules::ThrowLever: Pitch=24.*Aim;break;
 default: break;
 }
 return FTransform(FRotator(Pitch,0,0),FVector(Foot.X,Foot.Y,Foot.Z),Scale);
}
UMaterialInstanceDynamic* FWorkshopRig::AuxDisplay(UProceduralMeshComponent* Piece,int32 Model,int32 Station,int32 Item)
{
 using namespace WorkshopFit;
 if(!IsValid(Piece))return nullptr;
 Reveal(Piece,false);
 if(!Valid(Model)||Station<0||Station>=AuxCount||Item<1||Item>Variants){
  Piece->ClearAllMeshSections();return nullptr;
 }
 FluxLoadMesh(Piece,FString::Printf(TEXT("fit_motion_%d_%d"),Station,Item));
 Piece->SetRelativeTransform(AuxSocket(Model,Station));
 auto* Glow=Skin(Piece,Item);
 Reveal(Piece,Piece->GetNumSections()>0);
 return Glow;
}
void FWorkshopRig::Operate(AField& Field,int32 Model,int64 Code,float Dt)
{
 using namespace WorkshopFit;
 const float Kick=FMath::Clamp(Field.Kick,0.f,1.f);
 const float Aim=FMath::Clamp(Field.Aim,0.f,1.f);
 const float Motion=Field.Tune[6]>.01f?1.f:0.f;
 const auto& Timing=Field.BenchFX.Timing;
 const float Flash=FluxOutput::Lamp(Field.OutputCab.Applied.Flash);
 // Short damped motion with a fixed maximum physics substep. A mount is
 // never allowed to swing outside its measured receiver envelope.
 if(Model!=Current||Motion==0||!BenchRules::Read(Code,BenchRules::Sling))Swing=Velocity=0;
 else{
  const float Drive=-6.f*Kick+(Field.Reload>0?5.f:0.f)+
     FMath::Clamp(float(Field.GetVelocity().Size2D())/200.f,0.f,2.5f)*FMath::Sin(Clock*10.f);
  float Left=FMath::Clamp(Dt,0.f,.08f);
  while(Left>0.f){
   const float Step=FMath::Min(Left,1.f/120.f);
   Velocity+=((Drive-Swing)*360.f-17.f*Velocity)*Step;
   Swing=FMath::Clamp(Swing+Velocity*Step,-8.f,8.f);
   Left-=Step;
  }
 }
 for(int S=0;S<AuxCount;++S){
  auto& Module=Aux[S];
  const int Slot=BenchRules::Legacy+S;
  const int Item=BenchRules::Read(Code,Slot);
  if(Item<=0||Item>Variants){
   Reveal(Module.Piece.Get(),false);Reveal(Module.Twin.Get(),false);
   Module.Item=0;continue;
  }
  auto* Partner=Model==35&&Field.VectorParts.Num()>0?Field.VectorParts[0].Get():nullptr;
  if(Module.Item!=Item||Current!=Model||!Module.Piece.IsValid()||
       (Partner&&(!Module.Twin.IsValid()||Module.Twin->GetAttachParent()!=Partner))){
   if(!Module.Piece.IsValid())Module.Piece=Mesh(Field,Field.Weapon.Get());
   Module.Glow=AuxDisplay(Module.Piece.Get(),Model,S,Item);
   if(Partner){
    if(Module.Twin.IsValid()&&Module.Twin->GetAttachParent()!=Partner)Module.Twin->DestroyComponent();
    if(!Module.Twin.IsValid())Module.Twin=Mesh(Field,Partner);
    Module.Mirror=AuxDisplay(Module.Twin.Get(),Model,S,Item);
   }
   Module.Item=Item;Module.LastLevel=-1;
  }
  const bool Twin=Partner&&Partner->IsVisible()&&Field.GlassView.Paired();
  const auto Pose=AuxSocket(Model,S,Kick*Motion,Aim*Motion,Swing);
  const auto Place=[&](UProceduralMeshComponent* Piece,bool Visible){
   if(!Piece)return;
   if(Visible&&!Piece->GetRelativeTransform().Equals(Pose,.0001))Piece->SetRelativeTransform(Pose);
   Reveal(Piece,Visible&&Piece->GetNumSections()>0);
  };
  Place(Module.Piece.Get(),true);Place(Module.Twin.Get(),Twin);
  float Pulse=0;
  switch(Slot){
  case BenchRules::TriggerGroup:Pulse=Kick;break;
  case BenchRules::Sling:Pulse=Timing.RollUntil>Field.Age||Timing.LandUntil>Field.Age?.88f:0.f;break;
  case BenchRules::Spring:Pulse=Field.Reload>0?.7f:Kick*.54f;break;
  case BenchRules::Sensor:Pulse=Field.Pets.MarkTime>0?.92f:0.f;break;
  case BenchRules::ThrowLever:Pulse=Aim;break;
  }
  const float Level=(1.33f+Pulse*.73f*Flash)*(1.f-.42f*Aim);
  if(FMath::Abs(Level-Module.LastLevel)>.008f){
   const auto Ink=Signal(Item)*Level;
   if(Module.Glow.IsValid())Module.Glow->SetVectorParameterValue(TEXT("Color"),Ink);
   if(Twin&&Module.Mirror.IsValid())Module.Mirror->SetVectorParameterValue(TEXT("Color"),Ink);
   Module.LastLevel=Level;
  }
 }
}
void FWorkshopRig::Fit(AField& Field,int32 Model,int32 Part,int32 Item)
{
 using namespace WorkshopFit;
 Choice[Part]=Item;
 Lamps[Part].Reset();
 Reveal(Modules[Part].Get(),false);
 Reveal(Paired[Part].Get(),false);
 if(Item<=0)return;
 USceneComponent* Parent=Part==Magazine?Field.ReloadMag.Get():Field.Weapon.Get();
 if(!Parent)return;
 if(!Modules[Part].IsValid())Modules[Part]=Mesh(Field,Parent);
 Lamps[Part]=Assemble(Modules[Part].Get(),Model,Part,Item);
 // Duet uses independently driven offhand frame and magazine transforms.
 if(Model==35&&Field.VectorParts.Num()>2){
  auto* Partner=Field.VectorParts[Part==Magazine?2:0].Get();
  if(!Partner)return;
  if(!Paired[Part].IsValid())Paired[Part]=Mesh(Field,Partner);
  Assemble(Paired[Part].Get(),Model,Part,Item);
 }
}
void FWorkshopRig::Hide()
{
 using namespace WorkshopFit;
 Charm.Hide();
 Swing=Velocity=0;
 for(auto& Module:Aux){Reveal(Module.Piece.Get(),false);Reveal(Module.Twin.Get(),false);}
 for(int I=0;I<Count;++I){Reveal(Modules[I].Get(),false);Reveal(Paired[I].Get(),false);}
 Reveal(Beam.Get(),false);Reveal(Dot.Get(),false);Reveal(Light.Get(),false);
}
int32 FWorkshopRig::VisibleCount()const
{
 int32 Sum=0;
 for(const auto& Part:Modules)if(Part.IsValid()&&Part->IsVisible()&&!Part->bHiddenInGame)++Sum;
 return Sum;
}
void FWorkshopRig::Illuminate(AField& Field,float,int32 Item)
{
 using namespace WorkshopFit;
 const bool Visible=Item>0&&Modules[Laser].IsValid()&&Modules[Laser]->IsVisible()&&Field.Eye&&
  Field.Aim<.90f&&Field.Reload<=0.f&&Field.Swap<=0.f&&!Field.Menu&&!Field.Blades.Active()&&Field.GetWorld();
 if(!Visible){Reveal(Beam.Get(),false);Reveal(Dot.Get(),false);Reveal(Light.Get(),false);return;}
 if(!Beam.IsValid()||!Dot.IsValid()){
  auto Make=[&](TWeakObjectPtr<UProceduralMeshComponent>& Part,const TCHAR* Name){
   if(!Part.IsValid())Part=Mesh(Field,Field.Weapon.Get(),false);
   FluxLoadMesh(Part.Get(),Name);return Skin(Part.Get(),Item);
  };
  Ray=Make(Beam,TEXT("fit_ray"));
  Spot=Make(Dot,TEXT("fit_dot"));
 }
 const auto Ink=Signal(Item);
 const FVector Origin=Modules[Laser]->GetComponentTransform().TransformPosition(FVector(Aperture[Item-1],-2.31,0));
 const FVector Eye=Field.Eye->GetComponentLocation();
 const FVector Forward=Field.Eye->GetForwardVector();
 const FVector Axis=(Eye+Forward*2350.-Origin).GetSafeNormal();
 // Visibility-only traces with no hit events or aim assistance. Check the
 // camera-to-device segment too, so cover never shows a dot on its far side.
 FCollisionQueryParams Params(NAME_None,false,&Field);
 FHitResult Surface;
 const bool Covered=Field.GetWorld()->LineTraceTestByChannel(Eye,Origin,ECC_Visibility,Params);
 if(Covered){Reveal(Beam.Get(),false);Reveal(Dot.Get(),false);Reveal(Light.Get(),false);return;}
 const bool Found=Field.GetWorld()->LineTraceSingleByChannel(Surface,Origin,Origin+Axis*4000.,ECC_Visibility,Params);
 const double Range=Found?FMath::Max(0.,double(Surface.Distance)-.65):4000.;
 const bool Project=Range>2.&&Item!=5;
 const bool Sweep=Item==4||Item==7||Item==8;
 const float Breathe=Sweep?.85f+.15f*FMath::Sin(Clock*6.f):1.f;
 if(Project){
  const double Width=(Item==7?.95:.58)*Breathe;
  Beam->SetWorldTransform(FTransform(Axis.Rotation(),Origin,FVector(Range/100.,Width,Width)));
  if(Ray.IsValid())Ray->SetVectorParameterValue(TEXT("Color"),Ink*(Breathe*1.54f));
  if(Found){
   const double Size=FMath::Clamp(.86+Range*.00089,1.,4.5);
   Dot->SetWorldTransform(FTransform(Surface.ImpactNormal.Rotation(),Surface.ImpactPoint+Surface.ImpactNormal*.76,FVector(1.,Size,Size)));
   if(Spot.IsValid())Spot->SetVectorParameterValue(TEXT("Color"),Ink*3.31f);
  }
 }
 Reveal(Beam.Get(),Project);Reveal(Dot.Get(),Project&&Found);
 const bool LampOn=(Item==5||Item==6||Item==8)&&Range>13.;
 if(LampOn){
  if(!Light.IsValid()){
   auto* L=NewObject<USpotLightComponent>(&Field);
   L->SetupAttachment(Field.Weapon);
   L->SetIntensityUnits(ELightUnits::Candelas);
   L->SetInnerConeAngle(8.f);L->SetOuterConeAngle(21.f);
   L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(0.f);
   L->SetSourceRadius(2.f);L->SetSpecularScale(.24f);
   L->SetVisibility(false);L->RegisterComponent();
   Light=L;
  }
  Light->SetWorldLocationAndRotation(Origin,Axis.Rotation());
  Light->SetLightColor(Ink);
  Light->SetAttenuationRadius(float(FMath::Clamp(Range+65.,70.,1130.)));
  Light->SetIntensity((Item==5?330.f:110.f)*Breathe);
 }
 Reveal(Light.Get(),LampOn);
}
void FWorkshopRig::Tick(AField& Field,float Dt,int32 Model,const int32* Slots,int32 CharmItem,bool Powered)
{
 using namespace WorkshopFit;
 Charm.Tick(Field,Dt,Model,CharmItem,nullptr,Powered);
 if(Valid(Model)){
  const auto& Frame=Table[Model];
  Witness.Tick(Field,Dt,Model,Frame.Exit,Frame.Axis);
 }
 if(!Slots||!Valid(Model)||!Field.Weapon||!Field.ReloadMag||!Field.Ready||Field.Menu||Field.Dead||
    Field.Clear||Field.Wait>0||Field.StyleView>=0||Field.Weapon->bHiddenInGame||!Field.Weapon->IsVisible()||
    Field.BladeView.Holstered()||Field.Proof.Console){
  Hide();return;
 }
 Clock=FMath::Fmod(Clock+FMath::Clamp(Dt,0.f,.1f),120.f);
 Operate(Field,Model,Field.P?Field.P->Bench.Get(Field.P->Equipped):0,Dt);
 bool Any=false;
 for(int I=0;I<Count;++I){
  const int Item=Slots[I]>=1&&Slots[I]<=Variants?Slots[I]:0;
  if(Item!=Choice[I]||Current!=Model||(Item&&!Modules[I].IsValid()))Fit(Field,Model,I,Item);
  if(!Item||!Modules[I].IsValid()){
   Reveal(Modules[I].Get(),false);Reveal(Paired[I].Get(),false);continue;
  }
  Any=true;
  auto* Part=Modules[I].Get();
  const bool Active=I!=Magazine||(Field.ReloadMag->IsVisible()&&Field.ReloadMag->GetNumSections()>0);
  auto Mount=FittedSocket(Model,I,Item);
  const float Kick=FMath::Clamp(Field.Kick,0.f,1.f);
  if(I==Muzzle||I==Barrel){
   Mount.AddToTranslation(FVector(-Kick*(I==Muzzle?.41:.26),0,0));
   if(Model==21){
    const double S=I==Muzzle?2.98:2.93;
    Mount.SetScale3D(FVector(Mount.GetScale3D().X,S,S));
    Mount.SetRotation(FRotator(0,0,-Field.BarrelAngle).Quaternion());
   }
  }
  if(I==Stock)Mount.AddToTranslation(FVector(Kick*.31,0,0));
  if(I==Magazine&&Item==8){
   // Small ratchet shift, preserving the magazine coupling through the reload.
   Mount.AddToTranslation(Mount.GetRotation().RotateVector(FVector(0,0,Field.Reload>0?-.14:-Kick*.21)));
  }
  if(!Part->GetRelativeTransform().Equals(Mount,.0001))Part->SetRelativeTransform(Mount);
  if(auto* Glow=Lamps[I].Get()){
   const float High=Item>=6?.25f*FMath::Sin(3.5f*Clock+I):0.f;
   const float Bright=I==Magazine&&Field.Ammo<=0?.44f:1.68f+High+Kick*.56f;
   Glow->SetVectorParameterValue(TEXT("Color"),Signal(Item)*Bright);
  }
  Reveal(Part,Active);
  auto* Twin=Paired[I].Get();
  if(Twin){
   const bool OffHand=Active&&Model==35&&Field.GlassView.Paired()&&Twin->GetAttachParent()&&Twin->GetAttachParent()->IsVisible();
   if(OffHand&&!Twin->GetRelativeTransform().Equals(Mount,.0001))Twin->SetRelativeTransform(Mount);
   Reveal(Twin,OffHand);
  }
 }
 Current=Model;
 Illuminate(Field,Dt,Any?Choice[Laser]:0);
}
