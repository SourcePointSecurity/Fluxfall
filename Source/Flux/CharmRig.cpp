#include "CharmRig.h"
#include "ChasingFinish.h"
#include "ArsenalBook.h"
#include "Field.h"
#include "OutputRules.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace TrinketArt
{
struct FSeat {double X,Y,Z,Reach;};
static constexpr FSeat Seats[]={
#include "TrinketSeats.inl"
};
static_assert(UE_ARRAY_COUNT(Seats)==Arsenal::ModelCount);
static constexpr uint32 Hues[]={0xff993c,0x8bf4ff,0xf36e4d,0x62e3a4,0xff5953,0x84b6ff,0xffda74,0xffb960};
static FLinearColor Signal(int32 Item)
{
 const auto Ink=Hues[Item-1];
 return FLinearColor::FromSRGBColor(FColor(uint8(Ink>>16),uint8(Ink>>8),uint8(Ink)));
}
static void Show(UProceduralMeshComponent* M,bool Visible)
{
 if(!M)return;
 if(M->bHiddenInGame==Visible)M->SetHiddenInGame(!Visible);
 if(M->IsVisible()!=Visible)M->SetVisibility(Visible);
}
static UMaterialInstanceDynamic* Skin(UProceduralMeshComponent* M,int32 Item)
{
 UMaterialInstanceDynamic* Glow=nullptr;
 for(int32 I=0;I<M->GetNumSections();++I){
  auto* Ink=Cast<UMaterialInstanceDynamic>(M->GetMaterial(I));
  if(!Ink)continue;
  const auto Hue=Ink->K2_GetVectorParameterValue(TEXT("Color"));
  if(Hue.G>1.8f&&Hue.B>1.8f){
   Glow=Ink;
   Ink->SetVectorParameterValue(TEXT("Color"),Signal(Item));
   continue;
  }
  const int32 Swatch=Hue.GetMax()<.067f?1:Hue.R>Hue.B*1.45f?8:Hue.GetMax()>.63f?6:2;
  FluxChasing::Coat(M,I,Hue,Swatch);
 }
 return Glow;
}
}
FString FCharmRig::Asset(int32 Item,int32 Piece)
{
 if(Item<1||Item>Count||Piece<0||Piece>=Parts)return {};
 if(!Piece)return TEXT("trinket_pin");
 return FString::Printf(TEXT("trinket_%d_%d"),Item,Piece);
}
void FCharmRig::Hide()
{
 for(auto& M:Mesh)TrinketArt::Show(M.Get(),false);
 Primed=false;
}
void FCharmRig::Close()
{
 for(auto& M:Mesh)if(M.IsValid())M->DestroyComponent();
 *this=FCharmRig{};
}
bool FCharmRig::Visible()const
{
 for(const auto& M:Mesh)if(!M.IsValid()||!M->IsVisible()||M->bHiddenInGame)return false;
 return true;
}
bool FCharmRig::Bind(AField& F,int32 Item,UProceduralMeshComponent* Studio)
{
 auto* Parent=Studio?Studio:F.Weapon.Get();
 if(!IsValid(Parent))return false;
 bool Ready=Current==Item;
 for(const auto& M:Mesh)Ready&=M.IsValid()&&M->GetAttachParent()==Parent;
 if(Ready)return true;
 if(Mesh[0].IsValid()&&Mesh[0]->GetAttachParent()!=Parent)Close();
 if(Current<0&&-Current==Item)return false;
 for(int32 I=0;I<Parts;++I){
  const auto Name=Asset(Item,I);
  if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri")))){
   Current=-Item;return false;
  }
  auto* M=Mesh[I].Get();
  if(!M){
   // A world-space rifle travels with the third-person body. Its charm
   // must share that lifetime and become hidden along with its parent.
   auto* Owner=Parent->GetOwner();
   if(!Owner)return false;
   M=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient);
   if(Owner!=&F)M->ComponentTags.Add(FName(TEXT("FluxFieldKit")));
   M->SetupAttachment(Parent);
   M->SetCanEverAffectNavigation(false);
   M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   M->SetGenerateOverlapEvents(false);
   M->SetCastShadow(false);
   M->SetReceivesDecals(false);
   M->SetVisibility(false);
   if(!Studio&&Parent->IsFirstPersonRelevant())M->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
   M->RegisterComponent();
   Mesh[I]=M;
  }
  if(!I&&M->GetNumSections())continue;
  FluxLoadMesh(M,Name);
  if(M->GetNumSections()<1){Current=-Item;return false;}
  Lamps[I]=TrinketArt::Skin(M,Item);
 }
 Current=Item;Primed=false;
 return true;
}
void FCharmRig::Tick(AField& F,float Dt,int32 Model,int32 Item,UProceduralMeshComponent* Studio,bool Powered)
{
 using namespace TrinketArt;
 if(Item<1||Item>Count||Model<0||Model>=int32(UE_ARRAY_COUNT(Seats))||
    (!Studio&&(!F.Weapon||!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0||F.Proof.Console||
      F.StyleView>=0||!F.Weapon->IsVisible()||F.Weapon->bHiddenInGame||F.BladeView.Holstered()))||
    !Bind(F,Item,Studio)){
  if(Current)Hide();
  return;
 }
 const auto& Base=Seats[Model];
 const float Step=FMath::Clamp(Dt,0.f,.075f);
 const auto Gun=(Studio?Studio:F.Weapon.Get())->GetComponentTransform();
 const bool Inspecting=Studio&&Studio->GetOwner()==&F;
 const float Kick=Inspecting?0.f:FMath::Clamp(F.Kick,0.f,1.f);
 const double Heading=Gun.Rotator().Yaw;
 const bool Motion=Inspecting||F.Tune[6]>.01f;
 if(!Primed||Family!=Model){
  Primed=true;Family=Model;Facing=Heading;LastKick=Kick;
  Angle=Speed=Light=Wheel=Time=0;
 }
 // 3.1 and 3.9 radians per second both wrap on this boundary. Modulo a
 // fixed two-minute interval would pop the wick and the gauge at the seam.
 Time=FMath::Fmod(Time+Step,20.f*PI);
 const float Report=FMath::Max(0.f,Kick-LastKick);
 LastKick=Kick;
 const float Aim=Inspecting?0.f:FMath::Clamp(F.Aim,0.f,1.f);
 Light=FMath::FInterpTo(Light,Powered?1.f:0.f,Step,9.f);
 // A damped hinge, integrated at capped substeps. Hard stops keep the
 // gravity-driven swing within the lower side of the sight at every pitch.
 const float Turn=float(FMath::FindDeltaAngleDegrees(Facing,Heading));
 Facing=Heading;
 const float G=Inspecting?0.f:float(Gun.InverseTransformVectorNoScale(FVector::UpVector).Y);
 const float Limit=16.f-10.f*Aim;
 const float Goal=FMath::Clamp(15.f*G+FMath::Sin(Time*3.1f)*(1.1f+Light),-Limit,Limit);
 Speed+=Motion?FMath::Clamp(Report*148.f-Turn*1.58f,-139.f,139.f):0.f;
 const int32 N=FMath::Max(1,FMath::CeilToInt(Step*120.f));
 for(int32 K=0;K<N;++K){
  Speed+=(195.f*(Goal-Angle)-11.f*Speed)*(Step/N);
  Angle+=Speed*(Step/N);
 }
 if(FMath::Abs(Angle)>Limit){Angle=FMath::Clamp(Angle,-Limit,Limit);Speed=0;}
 if(!Motion){Angle=Speed=0;}
 Wheel=FMath::Fmod(Wheel+(Motion?Step*(27.f+92.f*Light)+Report*19.f:0.f),360.f);
 const FVector Foot(Base.X,Base.Y,Base.Z);
 const FVector Hook=Foot-FVector(0,Base.Reach,0);
 const auto Body=FRotator(0,-61,0).Quaternion()*FRotator(Angle,0,0).Quaternion();
 const float Bob=Motion?FMath::Sin(Time*3.9f):0.f;
 float A=Angle*.62f,B=Bob*6.f;
 FRotator One(0,0,0),Two(0,0,0);
 FVector Offset=FVector::ZeroVector;
 switch(Item){
 case 1:Offset.Z=(Bob+.33f*Light)*.14f;Two.Yaw=Wheel;break;
 case 2:One.Yaw=Wheel;Two.Yaw=-Wheel;break;
 case 3:A=4.f+Light*13.f+FMath::Abs(Angle)*.39f;One.Pitch=A;Two.Pitch=-A;break;
 case 4:One.Yaw=Wheel;Two.Yaw=-Wheel*2.f;break;
 case 5:One.Pitch=39.-75.*Light-(Motion?78.*Kick:0.)+B;Two.Pitch=Wheel;break;
 case 6:One.Yaw=-Wheel*2.f;Two.Yaw=Wheel;break;
 case 7:One.Pitch=Inspecting?Wheel:(Motion?Heading:0.);Two.Pitch=-B;break;
 case 8:One.Pitch=Angle*.54f;Two.Pitch=-A*1.35f+B;break;
 default:break;
 }
 const auto Color=Signal(Item)*((.72f+Light*.88f+Report*FluxOutput::Lamp(F.OutputCab.Applied.Flash)*.29f)*(1.f-.48f*Aim));
 for(int32 I=0;I<Parts;++I){
  auto* M=Mesh[I].Get();
  FTransform Pose(Body,Hook);
  if(!I)Pose=FTransform(FQuat::Identity,Foot,FVector(1,Base.Reach/3.,1));
  else if(I>=2){
   const FVector Axis=Item==4?FVector(I==2?-.78:.78,0,-2.45):
      Item==3?FVector(I==2?-.37:.37,0,-1.65):Item==8?FVector(0,0,-1.27):FVector(0,0,-2.68);
   Pose=FTransform(Body*(I==2?One:Two).Quaternion(),Hook+Body.RotateVector(Axis+(I==2?Offset:FVector::ZeroVector)));
  }
  if(!M->GetRelativeTransform().Equals(Pose,.0001))M->SetRelativeTransform(Pose);
  if(Lamps[I].IsValid())Lamps[I]->SetVectorParameterValue(TEXT("Color"),Color);
  Show(M,true);
 }
}
