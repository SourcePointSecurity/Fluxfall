#include "FieldSuit.h"
#include "FieldSuitLens.h"
#include "OperatorModels.h"
#include "FittedCloth.h"
#include "Mainsail.h"
#include "FieldSuitPose.h"
#include "Field.h"
#include "Hero.h"
#include "AttireRules.h"
#include "RailArt.h"
#include "StudioProjection.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace FittingStudio
{
namespace R=FieldSuitRig;
using FPiece=FFieldSuit::FPiece;
using FKit=FFieldSuit::FKit;
static_assert(FluxAttire::Places==FFieldSuit::Slots&&FluxAttire::Fingers==10&&
              FluxAttire::Cuts==20&&FluxAttire::Bands==40&&Crew::Count==60);
constexpr int DigitStart=17;
constexpr int Stand=37,Badge=38,Wear=39,Pair=Wear+FFieldSuit::Slots,Meshes=Pair+6;
constexpr int Paired[]={3,6,7,9,10,11};
constexpr int Mounts[]={R::Head,R::Head,R::Neck,R::UpperR,R::Spine,R::Chest,R::ForeR,R::PalmR,
                        R::Pelvis,R::ThighR,R::CalfR,R::FootR,R::Cloak,R::Chain};
constexpr int LeftMounts[]={R::UpperL,R::ForeL,R::PalmL,R::ThighL,R::CalfL,R::FootL};
constexpr unsigned Enamel[]={0x267592,0x338769,0x7262ac,0xbc4633,0xaa6b3c,0xbc8b36,0x16717f,0x65799c,
 0x963833,0x4c8dad,0x544b9c,0x157775,0x8b6327,0x405b7a,0x426842,0x744776,
 0x126577,0xad3e32,0x75a5ab,0x523d83};
static_assert(UE_ARRAY_COUNT(Enamel)==FluxAttire::Cuts);
static_assert(UE_ARRAY_COUNT(Paired)==UE_ARRAY_COUNT(LeftMounts)&&UE_ARRAY_COUNT(Mounts)==FluxAttire::Body);
static int Location(int N){return N<Wear?INDEX_NONE:N<Pair?N-Wear:Paired[N-Pair];}
static int Hinge(int N){
 if(N<DigitStart)return N;
 if(N<Stand)return R::FirstFinger+(N-DigitStart);
 if(N==Stand)return INDEX_NONE;
 if(N==Badge)return R::Chest;
 const int Slot=Location(N);
 return N>=Pair?LeftMounts[N-Pair]:Slot<14?Mounts[Slot]:R::Finger(Slot-14);
}
static bool Opposite(int N){
 return N>=Pair||(N>=R::UpperL&&N<=R::PalmL)||(N>=R::ThighL&&N<=R::FootL)||
        (N>=DigitStart&&N<DigitStart+10)||(N>=Wear+14&&N<Wear+19);
}
static int PieceId(const FKit& Kit,int Slot){
 return FluxAttire::LocationOK(Slot)?FluxAttire::Item(Slot,Kit.Slot[Slot].Cut):INDEX_NONE;
}
static FString Source(const FKit& Kit,int N){
 if(N==R::Head){
  if(Afterimage::Keel(Kit.Hero))return OperatorModels::Key(Kit.Hero,Afterimage::Head);
  // The original twelve portrait busts and the ten articulated characters
  // store their authored face models under different prefixes.
  return (Kit.Hero<12?FString(TEXT("deck_")):FString())+FString(Crew::Name(Kit.Hero)).ToLower()+TEXT("_head");
 }
 static const TCHAR* Base[]={
  TEXT("hips"),TEXT("spine"),TEXT("chest"),TEXT("neck"),TEXT(""),
  TEXT("upper"),TEXT("fore"),TEXT("palm"),TEXT("upper"),TEXT("fore"),TEXT("palm"),
  TEXT("thigh"),TEXT("calf"),TEXT("foot"),TEXT("thigh"),TEXT("calf"),TEXT("foot")
 };
 static_assert(UE_ARRAY_COUNT(Base)==DigitStart);
 if(N<DigitStart)return FString(TEXT("suit_"))+Base[N];
 if(N<Stand)return (N-DigitStart)%2?TEXT("suit_tip"):TEXT("suit_digit");
 if(N==Stand)return TEXT("suit_stage");
 if(N==Badge){
  if(Afterimage::Keel(Kit.Hero))return OperatorModels::Key(Kit.Hero,20);
  return FString::Printf(TEXT("suit_pilot_%02d"),Kit.Hero);
 }
 const int Id=PieceId(Kit,Location(N));
 if(Id>=0&&FluxAttire::Cape(Id)<0&&VictoryMantles::Coated(Kit.Mantle,Location(N)))
  return FString::Printf(TEXT("victor_%02d_%02d"),Kit.Mantle,Location(N));
 return Id<0?FString():FString::Printf(TEXT("suit_gear_%03d"),Id);
}
static FLinearColor Linear(unsigned Packed){
 return FLinearColor::FromSRGBColor(FColor((Packed>>16)&255,(Packed>>8)&255,Packed&255));
}
static FLinearColor DefaultTone(const FPiece& Piece){
 const int K=FMath::Clamp(Piece.Tier,0,FluxAttire::Tiers-1);
 return Linear(FluxAttire::Hue[K]);
}
static FLinearColor Gem(const FPiece& Piece){
 if(Piece.Gem.Equals(FLinearColor::White)||Piece.Gem.A<=.001f)return DefaultTone(Piece);
 return Piece.Gem.GetClamped();
}
static FLinearColor Color(const FPiece& Piece,int Slot){
 const int Id=FluxAttire::Item(Slot,Piece.Cut);
 return Piece.Tint.A>0?Piece.Tint.GetClamped():Linear(Enamel[FMath::Max(0,FluxAttire::Set(Id))]);
}
static FVector Point(R::V A){return FVector(A.X,A.Y,A.Z);}
static FQuat Rotation(R::Q A){return FQuat(A.Imag.X,A.Imag.Y,A.Imag.Z,A.W);}
static FTransform Space(const R::FFrame& A){return FTransform(Rotation(A.Facing),Point(A.Origin));}
static FVector HeadScale(int Hero){
 // Fit different microphone booms, visors and crests to one crown socket.
 // Each model retains its source's authored color sections.
 static const FVector Ratios[]={
  {.476,.442,.435},{.514,.454,.500},{.506,.433,.447},{.481,.447,.480},
  {.478,.450,.436},{.469,.453,.428},{.395,.441,.462},{.471,.447,.460},
  {.456,.450,.447},{.464,.409,.443},{.461,.449,.447},{.479,.447,.490},
  {.506,.552,.504},{.488,.528,.478},{.488,.505,.482},{.494,.531,.493},
  {.606,.614,.659},{.533,.565,.509},{.563,.595,.560},{.525,.55,.502},
  {.562,.624,.680},{.577,.62,.680},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
  {.56,.59,.64},{.56,.59,.64},{.56,.59,.64},{.56,.59,.64},
 };
 static_assert(UE_ARRAY_COUNT(Ratios)==Crew::Count);
 return Afterimage::Keel(Hero)?FVector(.56,.59,.64):Ratios[Hero];
}
static FVector Proportion(int N,int Hero){
 const double Flip=Opposite(N)?-1.:1.;
 if(N==R::Head)return HeadScale(Hero);
 if((N>=DigitStart&&N<Stand)||(N>=Wear+14&&N<Wear+24)){
  const bool Ring=N>=Wear;
  const int D=Ring?(N-Wear-14)%5:((N-DigitStart)/2)%5;
  const double B=R::Width(D);
  return FVector(B,Flip*B,Ring?B:R::Length(D)/8.);
 }
 return FVector(1.,Flip,1.);
}
static bool Same(const FPiece& A,const FPiece& B){
 return A.Cut==B.Cut&&A.Tier==B.Tier&&A.Tint==B.Tint&&A.Gem==B.Gem&&
   A.Ranks[0]==B.Ranks[0]&&A.Ranks[1]==B.Ranks[1]&&A.Ranks[2]==B.Ranks[2];
}
static void Dye(UProceduralMeshComponent& C,const FLinearColor& Tint,const FPiece& Piece,UMaterialInstanceDynamic* Lamp){
 // Repaint only the dyable enamel and the three raised skill bars. The
 // structural metal, inlaid shell, bolts and cloth retain their finishes.
 const FLinearColor Tracks[]={{.34f,.93f,.73f},{.68f,.44f,1.f},{1.f,.58f,.2f}};
 for(int I=0;I<C.GetNumSections();++I){
  const auto* Original=C.GetProcMeshSection(I);
  if(!Original||C.GetMaterial(I)==Lamp)continue;
  auto* Plain=Cast<UMaterialInstanceDynamic>(C.GetMaterial(I));
  FProcMeshSection Out=*Original;
  bool Changed=false;
  for(auto& Vert:Out.ProcVertexBuffer){
   auto& V=Vert.Color;
   if(V.A!=0)continue;
   // Swatch thresholds include the baked wear and raised-edge light.
   if(V.B>96&&V.R<17&&V.G<48){
    V=(Tint*FMath::Clamp(V.B/180.f,.68f,1.18f)).ToFColor(false);
    V.A=0;Changed=true;
   }else{
    const int Id=V.R>105&&V.B<22&&V.G<10?0:V.G>132&&V.R<16&&V.B<40?1:V.B>103&&V.R>67&&V.G<20?2:INDEX_NONE;
    if(Id<0)continue;
    const int Rank=FMath::Clamp(Piece.Ranks[Id],0,3);
    V=(Rank?Tracks[Id]*(.22f+.26f*Rank):FLinearColor(.035f,.048f,.061f)).ToFColor(false);
    V.A=uint8(Rank*44);Changed=true;
   }
  }
  // Avoid replacing a section with a reference into its own storage.
  if(Changed){
   C.SetProcMeshSection(I,Out);
   // BasicRailArt keeps one Flat MID per raw swatch instead of a shared
   // vertex-color material. Dye the isolated fallback surface as well.
   if(Plain&&Plain->GetOuter()==&C&&Out.ProcVertexBuffer.Num()){
    const auto& V=Out.ProcVertexBuffer[0].Color;
    Plain->SetVectorParameterValue(TEXT("Color"),FLinearColor(V.R/255.f,V.G/255.f,V.B/255.f));
   }
  }
 }
}
static void Light(AField& F,TArray<TWeakObjectPtr<UPointLightComponent>>& Lights,
                  FVector Position,FLinearColor Tone,float Intensity){
 auto* Lamp=NewObject<UPointLightComponent>(&F);
 Lamp->SetupAttachment(F.Eye);
 Lamp->SetRelativeLocation(Position);
 Lamp->SetCastShadows(false);
 Lamp->SetVolumetricScatteringIntensity(0.f);Lamp->SetAttenuationRadius(65.f);
 Lamp->SetLightColor(Tone);Lamp->SetIntensity(Intensity);Lamp->RegisterComponent();
 Lights.Add(Lamp);
}
static int WristGroup(int N){
 const int Bone=Hinge(N);
 if(Bone==R::PalmL||Bone==R::ForeL)return 0;
 if(Bone==R::PalmR||Bone==R::ForeR)return 1;
 if(Bone>=R::FirstFinger)return Bone<R::FirstFinger+10?0:1;
 return INDEX_NONE;
}
struct FStudy
{
 FVector At;
 double Height;
 float Spin=0;
};
static FStudy Study(const R::FPose& P,int Focus){
 static constexpr R::V Aim[]={{0,0,16},{9,0,13},{4,0,0},{3,3,0},{6,0,1},{10,0,8},
  {4,4,-13},{1,1,-7},{0,0,-2},{7,1,-20},{1,1,-15},{5,0,0},{0,0,-54},{9,0,-11}};
 static constexpr double Span[]={54,43,54,62,51,57,55,36,61,78,69,48,139,37};
 if(Focus>=14){
  const int Digit=Focus-14,Hand=R::Hand(Digit);
  const auto Knuckle=P.World[R::Finger(Digit)].Apply({0,0,-1.8});
  const auto Palm=P.World[Hand].Apply({1,0,-8.1});
  const bool Thumb=Digit%5==0;
  return {Point(Thumb?Palm*.38+Knuckle*.62:Palm*.72+Knuckle*.28),Thumb?26.8:28.6,
          (Focus<19?1.f:-1.f)*(Thumb?35.f:90.f)};
 }
 if(Focus<0)return {{0,0,91},191.,0};
 const auto Surface=P.World[Mounts[Focus]].Apply(Aim[Focus]);
 const float Bearing=Focus==12?180.f:Focus==6||Focus==7?-61.f:Focus==3?-21.f:0.f;
 return {Point(Surface),Span[Focus],Bearing};
}
}

// Dress the world rig with the very same source, tint, skill stitches and
// animated gem used on the fitting stand. Collapse the clasp into this one
// vertex stream so metal edging and fabric can never tear apart in motion.
bool Mainsail::Assemble(UProceduralMeshComponent& Mesh,const UFluxSave& Profile,int32 Id,int32 Mantle,
                         float& Length,bool& Woven,TWeakObjectPtr<UMaterialInstanceDynamic>& Shader)
{
    using namespace FittingStudio;
    constexpr int Slot=FluxAttire::Cloak;
    if(!FluxAttire::Fits(Slot,Id))return false;
    const auto Kit=FluxDressing::Figure(Profile);
    if(PieceId(Kit,Slot)!=Id||Mantle!=Profile.Attire.Mantle)return false;
    const bool Trophy=VictoryMantles::Valid(Kit.Mantle);
    const auto& Fabric=Kit.Slot[Slot];
    const FString Model=Source(Kit,Wear+Slot);
    const auto DyeTone=Trophy&&Fabric.Tint.A<=0?Linear(VictoryMantles::Spec(Kit.Mantle).Paint):Color(Fabric,Slot);
    const auto Jewel=Gem(Fabric);
    auto* Lamp=RailArt::Load(&Mesh,Model,Jewel*1.2f,0.f,true);
    if(!Lamp||Mesh.GetNumSections()==0)return false;
    Dye(Mesh,DyeTone,Fabric,Lamp);
    Length=0.f;
    for(int I=0;I<Mesh.GetNumSections();++I){
        const auto* Section=Mesh.GetProcMeshSection(I);
        if(!Section)return false;
        for(const auto& V:Section->ProcVertexBuffer)Length=FMath::Max(Length,-float(V.Position.Z));
    }
    if(Length<=0||Length>165.f)return false;
    const bool Cloth=!Trophy||FluxAttire::Cape(Id)>=0;
    Woven=false;Shader.Reset();
    if(!Cloth)return true;
    auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Mainsail.M_Mainsail"),nullptr,LOAD_NoWarn);
    auto* Paint=Master?UMaterialInstanceDynamic::Create(Master,&Mesh):nullptr;
    if(!Paint){
        FittedCloth::Finish(Mesh,Lamp,Id,true);
        return true;
    }
    FProcMeshSection Sheet;
    for(int I=0;I<Mesh.GetNumSections();++I){
        const auto* Section=Mesh.GetProcMeshSection(I);
        const uint32 Start=uint32(Sheet.ProcVertexBuffer.Num());
        const bool GemStone=Mesh.GetMaterial(I)==Lamp;
        for(auto V:Section->ProcVertexBuffer){
            if(GemStone){V.Color=Jewel.ToFColor(false);V.Color.A=248;}
            const auto& P=V.Position;
            V.UV0=FVector2D(.5+P.Y/69.,-P.Z/85.);
            V.UV1=FVector2D(P.Y/37.,Mainsail::Weight(P.Z,Length));
            auto Width=(FVector::RightVector-V.Normal*V.Normal.Y).GetSafeNormal();
            if(!Width.IsNearlyZero())V.Tangent=FProcMeshTangent(Width,V.Normal.X>0.);
            Sheet.SectionLocalBox+=P;
            Sheet.ProcVertexBuffer.Add(V);
        }
        for(uint32 Index:Section->ProcIndexBuffer)Sheet.ProcIndexBuffer.Add(Start+Index);
    }
    Sheet.bEnableCollision=false;
    Mesh.ClearAllMeshSections();
    Mesh.EmptyOverrideMaterials();
    Mesh.SetProcMeshSection(0,Sheet);
    Mesh.SetMaterial(0,Paint);
    Mesh.ComponentTags.AddUnique(FName(*Model));
    Shader=Paint;
    Woven=true;
    return true;
}

void FFieldSuit::Show(AField& F,const FKit& Kit,int32 Focus,bool Zoom,float Yaw,float Pitch)
{
 using namespace FittingStudio;
 if(!F.Eye||!F.GetWorld()||!Crew::Valid(Kit.Hero)){Hide(F);return;}
 if(!FluxAttire::LocationOK(Focus))Focus=INDEX_NONE;
 Zoom=Zoom&&Focus!=INDEX_NONE;
 if(!FMath::IsFinite(Yaw))Yaw=0;
 if(!FMath::IsFinite(Pitch))Pitch=0;
 if(Root.IsValid()&&Root->GetOwner()!=&F)Hide(F);
 const bool Begin=!Root.IsValid();
 const bool Change=Begin||Current.Hero!=Kit.Hero;
 if(Begin){
  auto* Anchor=NewObject<USceneComponent>(&F);
  Anchor->SetupAttachment(F.Eye);
  Anchor->SetCanEverAffectNavigation(false);
  Anchor->RegisterComponent();Root=Anchor;
  Bones.SetNum(R::Count);Parts.SetNum(Meshes);Glows.SetNum(Meshes);
  for(int J=0;J<R::Count;++J){
   const int Parent=R::Bone(J).Parent;
   auto* Joint=NewObject<USceneComponent>(&F);
   Joint->SetupAttachment(Parent<0?Anchor:Bones[Parent].Get());
   Joint->SetCanEverAffectNavigation(false);
   Joint->RegisterComponent();Bones[J]=Joint;
  }
  Light(F,Lights,{12,-14,13},{1.f,.88f,.74f},138.f);
  Light(F,Lights,{29,9,7},{.36f,.71f,1.f},76.f);
  Light(F,Lights,{15,10,-6},{.58f,.74f,1.f},44.f);
  Began=F.Clock;
 }
 if(!Root.IsValid()||Bones.Num()!=R::Count){Hide(F);return;}
 const bool Animate=F.Tune[6]>.5f;
 const float Elapsed=FMath::Max(0.f,F.Clock-Began);
 const float Dt=FMath::Clamp(F.Clock-LastTime,0.f,.12f);
 LastTime=F.Clock;
 const float Blend=Begin||!Animate?1.f:1.f-FMath::Exp(-Dt*17.f);
 ZoomBlend=FMath::Lerp(ZoomBlend,Zoom?1.f:0.f,Blend);
 for(int D=0;D<10;++D)Present[D]=FMath::Lerp(Present[D],Zoom&&Focus==D+14?1.f:0.f,Blend);
 const auto Pose=R::Sample(Kit.Hero,Elapsed,Animate,ZoomBlend,Present);
 auto Frame=Study(Pose,Zoom?Focus:INDEX_NONE);
 const bool Trophy=VictoryMantles::Valid(Kit.Mantle);
 if(Trophy&&Zoom&&Focus==0){Frame.At.Z+=6.;Frame.Height=63.;}
 const FVector PointAt=Zoom?Frame.At:FVector(0,0,Trophy?97:91);
 // A close cut between opposite hands, or between knee and helmet,
 // would otherwise fly through an empty frame during fast navigation.
 const bool Refocus=Zoom&&ZoomTo>=0&&ZoomTo!=Focus&&
     ((ZoomTo>=14)!=(Focus>=14)||(ZoomTo>=19)!=(Focus>=19)||FVector::DistSquared(Pivot,PointAt)>52.*52.);
 const float FocusBlend=Refocus?1.f:Blend;
 Pivot=FMath::Lerp(Pivot,PointAt,double(FocusBlend));
 FrameHeight=FMath::Lerp(FrameHeight,float(Frame.Height),FocusBlend);
 Turn=FRotator::NormalizeAxis(Turn+FMath::FindDeltaAngleDegrees(Turn,Frame.Spin)*FocusBlend);
 ZoomTo=Zoom?Focus:INDEX_NONE;
 constexpr double Depth=25.;
 const double Fov=FMath::Clamp(double(F.Eye->FieldOfView),30.,120.);
 const double Slope=StudioProjection::Slope(F.Eye.Get(),Cast<APlayerController>(F.GetController()),Fov);
 const double Step=Depth*Slope;
 const bool Detail=Zoom&&SuitLoupe::FAssembly::Supported();
 const int LayoutId=SuitLoupe::FAssembly::Layout(Focus,F.Ward.Shop.Mantles.Active);
 const bool Exhibit=Detail&&PieceId(Kit,Focus)>=0;
 // Retain the same framing when comparing against an empty socket.
 const double Goal=Detail?SuitLoupe::FAssembly::ModelX(LayoutId):564.;
 StageX=FMath::Lerp(StageX,Goal,double(FocusBlend));
 const FVector Center{Depth,(StageX-640.)*Step,12.*Step};
 FRotator Rot=(-Center).Rotation();
 Rot.Pitch=FMath::Clamp(Pitch,-27.f,27.f);Rot.Yaw+=Turn+Yaw;
 // Keep both boot soles above the spin/reset controls at every tilt.
 const double FullHeight=Trophy?384.:423.;
 const double Scale=Step*FMath::Lerp(FullHeight,445.,double(ZoomBlend))/FMath::Clamp(double(FrameHeight),24.,191.);
 Root->SetRelativeTransform(FTransform(Rot,Center-Rot.RotateVector(Pivot*Scale),FVector(Scale)));
 for(int J=0;J<R::Count;++J){
  if(!Bones[J].IsValid()){Hide(F);return;}
  Bones[J]->SetRelativeTransform(Space(Pose.Local(J)));
 }
 const int OnlyHand=Zoom&&Focus>=14&&ZoomBlend>.53f?(Focus-14)/5:INDEX_NONE;
 const bool Pulse=Animate&&F.OutputCab.Applied.Flash>25;
 const float Blink=Pulse?.065f*FMath::Cos(Elapsed*3.f):0.f;
 bool RefreshLens=false;
 if(Silk&&(!Exhibit||Focus!=FluxAttire::Cloak))Silk->Twin.Reset();
 Ready=true;
 for(int N=0;N<Meshes;++N){
  const int Socket=Location(N);
  const bool BodyPart=Socket==INDEX_NONE;
  const int Id=PieceId(Kit,Socket);
  auto* C=Parts[N].Get();
  if(!BodyPart&&Id==INDEX_NONE){
   if(Socket==FluxAttire::Cloak)Silk.Reset();
   if(C){C->DestroyComponent();Parts[N].Reset();Glows[N].Reset();}
   continue;
  }
  const int H=Hinge(N);
  if(!C){
   C=NewObject<UProceduralMeshComponent>(&F);
   C->SetupAttachment(H<0?Root.Get():Bones[H].Get());
   C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   C->SetCastShadow(false);
   Parts[N]=C;
  }
  const bool Refresh=!C->IsRegistered()||(BodyPart?Change:(Socket<14&&Current.Mantle!=Kit.Mantle)||!Same(Kit.Slot[Socket],Current.Slot[Socket]));
  if(Refresh){
   if(N==Wear+Focus)RefreshLens=true;
   Glows[N].Reset();
   const FString Asset=Source(Kit,N);
   if(N==R::Head)FluxLoadMesh(C,Asset);
   else{
    const bool Coat=!BodyPart&&Trophy&&Socket<14&&Kit.Slot[Socket].Tint.A<=0;
    const auto DyeTone=BodyPart?Crew::Color(Kit.Hero)*.53f:Coat?Linear(VictoryMantles::Spec(Kit.Mantle).Paint):Color(Kit.Slot[Socket],Socket);
    const auto Lamp=BodyPart?Crew::Color(Kit.Hero):Gem(Kit.Slot[Socket]);
    Glows[N]=RailArt::Load(C,Asset,Lamp*1.2f,0.f,false);
    // A failed mesh read can leave the previous sections intact. Every
    // wearable has a separate animated jewel, so reject stale geometry.
    if(!BodyPart&&!Glows[N].IsValid())C->ClearAllMeshSections();
    Dye(*C,DyeTone,BodyPart?FPiece{}:Kit.Slot[Socket],Glows[N].Get());
    const bool Fabric=Socket==FluxAttire::Cloak&&(!Trophy||FluxAttire::Cape(Id)>=0);
    // Mantles only replace the fourteen suit pieces. The ten finger
    // sockets retain the same engraved metal regardless of equip order.
    if(N!=Stand&&(!VictoryMantles::Coated(Kit.Mantle,Socket)||Fabric))
     FittedCloth::Finish(*C,Glows[N].Get(),BodyPart?INDEX_NONE:Id,Fabric);
    if(Socket==FluxAttire::Cloak){
     if(!Fabric)Silk.Reset();
     else{
      if(!Silk)Silk=MakeShared<FittedCloth::FSilk>();
      Silk->Set(*C,Rot.Yaw);
     }
    }
   }
#if !UE_BUILD_SHIPPING
   C->ComponentTags.Reset();
   if(C->GetNumSections())C->ComponentTags.Add(FName(*Asset));
#endif
   C->SetRelativeScale3D(Proportion(N,Kit.Hero));
   // Thumbs face the edge of the palm. Turn their bezels out so neither
   // thumb setting buries its seal inside the gauntlet at rest.
   if(Socket==14||Socket==19)C->SetRelativeRotation(FRotator(0.,Socket==14?54.:-54.,0.));
   if(!C->IsRegistered())C->RegisterComponent();
   if(!C->GetNumSections())UE_LOG(LogTemp,Warning,TEXT("Fitting missing geometry %s"),*Asset);
  }
  if(N==Badge||Socket==13){
   const bool Shell=PieceId(Kit,5)>=0;
   if(Refresh||Shell!=(PieceId(Current,5)>=0)){
    // Both sit flush against the chest with and without a cuirass.
    const double Slide=N==Badge?(Shell?6.41:3.20):(Shell?0.:-7.);
    C->SetRelativeLocation({Slide,0.,0.});
   }
  }
  if(!C->GetNumSections())Ready=false;
  if(auto* Glow=Glows[N].Get()){
   const auto Tint=BodyPart?Crew::Color(Kit.Hero):Gem(Kit.Slot[Socket]);
   const float Gain=!BodyPart&&Focus==Socket?1.92f+Blink:BodyPart?.64f:1.12f;
   if(Refresh||(!BodyPart&&(Socket==Focus||Socket==LastFocus)))
    Glow->SetVectorParameterValue(TEXT("Color"),Tint*Gain);
  }
  const bool ShowPart=OnlyHand<0||WristGroup(N)==OnlyHand;
  if(C->IsVisible()!=ShowPart)C->SetVisibility(ShowPart);
  if(Socket==FluxAttire::Cloak&&Silk&&ShowPart)Silk->Frame(Elapsed,Dt,Rot.Yaw,Animate);
 }
 bool Displayed=false;
 if(Exhibit){
  auto* Worn=Parts[Wear+Focus].Get();
  if(Worn&&Worn->IsVisible()&&Worn->GetNumSections()){
   if(!Loupe)Loupe=MakeShared<SuitLoupe::FAssembly>();
   const bool Woven=Focus==FluxAttire::Cloak&&Silk.IsValid();
   Displayed=Loupe->Present(F,*Worn,Kit.Slot[Focus],Focus,LayoutId,RefreshLens,Woven?Silk.Get():nullptr,
                            Animate,Yaw,Pitch,Slope);
   if(Displayed&&Woven)Silk->Twin=Loupe->Replica;
  }
 }
 if(!Displayed&&Loupe){
  if(Silk)Silk->Twin.Reset();
  Loupe->Hide();Loupe.Reset();
 }
 auto AnchorFor=[&](int Slot)->USceneComponent*{
  return PieceId(Kit,Slot)>=0?Bones[Mounts[Slot]].Get():nullptr;
 };
 if(!Trim.Show(F,Kit.Mantle,Elapsed,Animate,OnlyHand<0,AnchorFor(0),AnchorFor(5),AnchorFor(8)))Ready=false;
 LastFocus=Focus;
 Current=Kit;
}

void FFieldSuit::Hide(AField& F)
{
 Silk.Reset();
 if(Loupe){Loupe->Hide();Loupe.Reset();}
 Trim.Hide();
 for(auto& Ref:Lights)if(auto* Lamp=Ref.Get())Lamp->DestroyComponent();
 for(auto& Ref:Parts)if(auto* Link=Ref.Get())Link->DestroyComponent();
 for(int J=Bones.Num()-1;J>=0;--J)if(auto* Bone=Bones[J].Get())Bone->DestroyComponent();
 if(auto* PivotRoot=Root.Get())PivotRoot->DestroyComponent();
 Root.Reset();Lights.Reset();Glows.Reset();Parts.Reset();Bones.Reset();
 Current=FKit{};Ready=false;LastFocus=ZoomTo=INDEX_NONE;
 for(float& Amount:Present)Amount=0.f;
 ZoomBlend=LastTime=Turn=Began=0;StageX=564.;Pivot={0,0,91};FrameHeight=191;
}

#if !UE_BUILD_SHIPPING
bool FFieldSuit::InspectLoupe(int32 Slot,FTransform& Model,FTransform& Slide)const
{
 return Loupe&&ZoomTo==Slot&&LastFocus==Slot&&FluxAttire::LocationOK(Slot)&&
  Parts.IsValidIndex(FittingStudio::Wear+Slot)&&
  Loupe->Inspect(Parts[FittingStudio::Wear+Slot].Get(),Current.Slot[Slot],Slot,Model,Slide);
}
bool FFieldSuit::InspectWeave(bool Moving)const
{
 if(!Loupe||!Silk||!Silk->Cloth.IsValid()||!Silk->Twin.IsValid()||
    Silk->Twin.Get()!=Loupe->Replica.Get()||Silk->InMotion!=Moving)return false;
 bool Changed=false;
 for(int K=0;K<Silk->Layers.Num();++K){
  const auto& Part=Silk->Layers[K];
  const auto* Mesh=Silk->Cloth->GetProcMeshSection(K);
  if(!Mesh||Mesh->ProcVertexBuffer.Num()!=Part.Source.Num())return false;
  for(int N=0;N<Part.Source.Num();++N){
   const auto& V=Mesh->ProcVertexBuffer[N];
   if(!V.Normal.IsNormalized()||!V.Tangent.TangentX.IsNormalized()||
      FMath::Abs(V.Normal|V.Tangent.TangentX)>.001)return false;
   if(Part.Source[N].Z>=-12.&&V.Position!=Part.Source[N])return false;
   if(!Moving&&(V.Position!=Part.Source[N]||V.Normal!=Part.RestNormals[N]||
       V.Tangent.TangentX!=Part.RestTangents[N].TangentX))return false;
   if(!V.Normal.Equals(Part.RestNormals[N],.001)&&!V.Position.Equals(Part.Source[N],.01))Changed=true;
  }
 }
 return Changed==Moving;
}
bool FFieldSuit::ClothProbe(int32& Frames,float& Swing,bool& Lit)const
{
 if(!Silk||!Silk->Cloth.IsValid()||!Silk->Cloth->IsVisible())return false;
 Frames=Silk->Orders;Swing=Silk->Max;
 const auto* Mat=Silk->Cloth->GetMaterial(0);
 Lit=Mat&&Mat->GetName()==TEXT("M_Filament");
 if(Silk->Nodes[0].SizeSquared()!=0.f||Silk->Layers.IsEmpty())return false;
 for(auto& Pos:Silk->Nodes)if(!FMath::IsFinite(Pos.X)||!FMath::IsFinite(Pos.Y)||Pos.SizeSquared()>225.f||Pos.X>.36f)return false;
 return true;
}
bool FFieldSuit::InspectOperator(int32 Pilot)const
{
 using namespace FittingStudio;
 if(!Ready||!Crew::Valid(Pilot)||Current.Hero!=Pilot||Parts.Num()!=Meshes||Bones.Num()!=R::Count||
    !Glows.IsValidIndex(Badge)||!Glows[Badge].IsValid())return false;
 for(int32 Id:{int32(R::Head),int32(Badge)}){
  const auto* C=Parts[Id].Get();
  if(!C||!C->IsRegistered()||!C->IsVisible()||C->GetAttachParent()!=Bones[Hinge(Id)].Get()||
     !C->ComponentHasTag(FName(*Source(Current,Id)))||C->GetNumSections()<=0||!C->GetMaterial(0)||
     C->Bounds.SphereRadius<=0.||C->GetComponentTransform().ContainsNaN())return false;
 }
 return true;
}
bool FFieldSuit::Inspect(int32 Slot,int32 Cut)const
{
 using namespace FittingStudio;
 if(!Ready||!Root.IsValid()||!Root->IsRegistered()||!Root->IsVisible()||
     Bones.Num()!=R::Count||Parts.Num()!=Meshes||!FluxAttire::LocationOK(Slot)||Cut<INDEX_NONE)return false;
 const auto* Owner=Cast<AField>(Root->GetOwner());
 if(!Owner||!Owner->GetWorld()||Root->GetAttachParent()!=Owner->Eye.Get())return false;
 auto Sane=[&](const USceneComponent* Node){
  if(!Node||!Node->IsRegistered()||Node->GetOwner()!=Owner||Node->GetComponentTransform().ContainsNaN())return false;
  const FVector S=Node->GetComponentScale().GetAbs();
  return Node->GetComponentQuat().IsNormalized()&&S.GetMin()>1.e-6&&S.GetMax()<100.&&
         FVector::DistSquared(Node->GetComponentLocation(),Owner->Eye->GetComponentLocation())<1500.*1500.;
 };
 if(!Sane(Root.Get())||Current.Slot[Slot].Cut!=Cut)return false;
 for(int J=0;J<R::Count;++J){
  const int Parent=R::Bone(J).Parent;
  if(!Sane(Bones[J].Get())||Bones[J]->GetAttachParent()!=(Parent<0?Root.Get():Bones[Parent].Get()))return false;
 }
 bool Visited=false;
 for(int N=Wear;N<Meshes;++N)if(Location(N)==Slot){
  Visited=true;
  const auto* C=Parts[N].Get();
  if(Cut==INDEX_NONE){if(C)return false;continue;}
  if(Cut>=FluxAttire::Options(Slot)||!Sane(C)||C->GetAttachParent()!=Bones[Hinge(N)].Get()||
     !C->IsVisible()||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
     !Glows.IsValidIndex(N)||!Glows[N].IsValid()||!C->ComponentHasTag(FName(*Source(Current,N)))||
     C->GetNumSections()<=0||!C->GetMaterial(0)||C->Bounds.SphereRadius<=0.)return false;
  if(Slot>=FluxAttire::Body&&FApp::CanEverRender()&&
     !FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"))&&
     !FParse::Param(FCommandLine::Get(),TEXT("PlainCapeFlight"))){
   int32 Engraved=0;
   for(int32 Part=0;Part<C->GetNumSections();++Part){
    auto* Surface=C->GetMaterial(Part);
    if(Surface==Glows[N].Get())continue;
    if(GetNameSafe(Surface)!=TEXT("M_Coinsmith"))return false;
    ++Engraved;
   }
   if(!Engraved)return false;
  }
 }
 return Visited;
}
#endif

