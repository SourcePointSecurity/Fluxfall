#include "SpellVerse.h"
#if FLUX_SPELL_VERSES
#include "SpellVerseArt.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace FluxVerses
{
 // One transient, depth-tested mesh for both hands. Growth is quantized,
 // the spare quads are folded flat, and the index buffer remains stable.
 struct FSketch {
  struct FRibbon {FVector A,B,Side;FColor Tint;};
  TWeakObjectPtr<UProceduralMeshComponent> Mesh;
  TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
  TArray<FRibbon> Lines;
  TArray<FVector> Points;
  TArray<FVector2D> UV,Phase;
  TArray<FColor> Color;
  FVector Eye=FVector::ZeroVector,Facing=FVector::ForwardVector;
  int Capacity=0;
  bool Missing=false;
  double Brightness=1.,Sight=0.;
  void Hide()const{
   if(Mesh.IsValid()&&Mesh->IsVisible())Mesh->SetVisibility(false);
  }
  bool Ensure(AField& F){
   if(Missing)return false;
   if(Mesh.IsValid()&&Surface.IsValid())return true;
   if(Mesh.IsValid())Mesh->DestroyComponent();
   auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasWake.M_AtlasWake"),nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(!Material){Missing=true;return false;}
   auto* Part=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
   auto* Ink=UMaterialInstanceDynamic::Create(Material,Part);
   if(!Ink){Missing=true;Part->DestroyComponent();return false;}
   Part->SetAbsolute(true,true,true);
   Part->SetMobility(EComponentMobility::Movable);
   Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetCastShadow(false);Part->SetReceivesDecals(false);
   Part->SetAffectDistanceFieldLighting(false);Part->SetVisibleInRayTracing(false);
   Part->ComponentTags.Add(TEXT("SpellVerse"));
   Part->SetVisibility(false);Part->SetMaterial(0,Ink);
   Part->RegisterComponent();Part->SetWorldTransform(FTransform::Identity);
   Mesh=Part;Surface=Ink;Capacity=0;
   return true;
  }
  void Stroke(const Art::FStroke& Segment,const FColor& Primary){
   if(Lines.Num()>=2*Art::MaxLines)return;
   FVector A(Segment.A.X,Segment.A.Y,Segment.A.Z),B(Segment.B.X,Segment.B.Y,Segment.B.Z);
   const double Start=(A-Eye)|Facing,End=(B-Eye)|Facing;
   constexpr double NearDepth=88.;
   if(Start<NearDepth&&End<NearDepth)return;
   if(Start<NearDepth)A=FMath::Lerp(A,B,(NearDepth-Start)/(End-Start));
   if(End<NearDepth)B=FMath::Lerp(B,A,(NearDepth-End)/(Start-End));
   const auto Mid=(A+B)*.5-Eye;
   const double Depth=Mid|Facing;
   if(Depth<=110.)return;
   const auto Axis=B-A;
   const auto Right=(Axis^Mid).GetSafeNormal();
   if(Right.IsNearlyZero())return;
   const bool Warning=Segment.Ink==Art::EInk::Warning;
   // Attenuate the reticle area, the camera near plane and the narrow
   // end of a sheet of fire. Preserve the thin gold edge of a telegraph.
   const double Side=Clamp((Mid-Facing*Depth).Size()/(Depth*.086));
   const double Contrast=Warning?.48+.52*Side:.15+.85*Side;
   const double SafeAim=1.-Sight*(Warning?.41:.82);
   const double Alpha=Segment.Alpha*Brightness*Contrast*SafeAim*Clamp((Depth-110.)/171.);
   if(Alpha<.013)return;
   const double Width=FMath::Max(Depth*.00125,Segment.Width*Clamp(Depth/435.,.43));
   const auto Cap=Axis.GetSafeNormal()*FMath::Min(Width*.54,Axis.Size()*.12);
   auto Dye=Primary;
   switch(Segment.Ink){
    case Art::EInk::Core:break;
    case Art::EInk::White:Dye=FColor(232,249,255);break;
    case Art::EInk::Warning:Dye=FColor(255,171,36);break;
    case Art::EInk::Edge:Dye=FColor(uint8(Primary.R*.52+90.),uint8(Primary.G*.60+91.),uint8(Primary.B*.60+95.));break;
    case Art::EInk::Low:Dye=FColor(73,108,153);break;
   }
   Dye.A=uint8(255.*Clamp(Alpha));
   Lines.Add(FRibbon{A-Cap,B+Cap,Right*Width,Dye});
  }
  void Upload(float Time){
   if(Lines.IsEmpty()){Hide();return;}
   Surface->SetVectorParameterValue(TEXT("AtlasState"),FLinearColor(Time,.96f,1.f));
   const bool Grow=Lines.Num()>Capacity;
   if(Grow){
    Capacity=64*((Lines.Num()+63)/64);
    Points.SetNumZeroed(Capacity*4);Color.SetNumZeroed(Capacity*4);
    UV.Reset(Capacity*4);Phase.Reset(Capacity*4);
    for(int I=0;I<Capacity;++I){
     UV.Emplace(0.,0.);UV.Emplace(1.,0.);UV.Emplace(1.,.08);UV.Emplace(0.,.08);
     for(int K=0;K<4;++K)Phase.Emplace(0.,.64*(I%10));
    }
   }
   int Cursor=0;
   for(const auto& Line:Lines){
    Points[Cursor]=Line.A-Line.Side;Points[Cursor+1]=Line.A+Line.Side;
    Points[Cursor+2]=Line.B+Line.Side;Points[Cursor+3]=Line.B-Line.Side;
    for(int K=0;K<4;++K)Color[Cursor++]=Line.Tint;
   }
   while(Cursor<Points.Num())Points[Cursor++]=Points[0];
   if(Grow){
    TArray<int32> Order;Order.Reserve(Capacity*6);
    for(int I=0;I<Points.Num();I+=4)Order.Append({I,I+1,I+2,I,I+2,I+3});
    Mesh->CreateMeshSection(0,Points,Order,{},UV,Phase,{},{},Color,{},false);
   }else Mesh->UpdateMeshSection(0,Points,{},UV,Phase,{},{},Color,{});
   if(!Mesh->IsVisible())Mesh->SetVisibility(true);
  }
  int Paint(AField& F,const FSpellVerse& Cast){
   if(!Ensure(F))return 0;
   const auto& Options=F.OutputCab.Applied;
   const bool Quiet=Options.Flash<=25||F.Tune[6]<=.5f;
   Sight=Clamp(F.Aim);
   Brightness=Clamp(Options.Flash*.01)*(Options.Compact?.72:1.);
   Eye=F.Eye->GetComponentLocation();Facing=F.Eye->GetForwardVector();
   Lines.Reset();
   for(const auto& Voice:Cast.Voices)if(Voice.Active()){
    const auto Hue=Page(Voice.Track.Plan.Id).Color;
    const auto Primary=FLinearColor::FromSRGBColor(FColor((Hue>>16)&255,(Hue>>8)&255,Hue&255)).ToFColor(false);
    Art::Draw(Voice.Track,Quiet,[&](const Art::FStroke& Segment){Stroke(Segment,Primary);});
   }
   Upload(Quiet?0.f:F.Age);
   return Lines.Num();
  }
 };
}
void FSpellVerse::Release()
{
 if(Sketch&&Sketch->Mesh.IsValid())Sketch->Mesh->DestroyComponent();
 for(auto& Voice:Voices){
  if(Voice.Running)++Retired;
  Voice=FluxVerses::FVoice{};
 }
 Sketch.Reset();Painted=0;Desk={};Reader.Reset();Notice.Reset();
}
void FSpellVerse::Hide()
{
 if(Sketch)Sketch->Hide();
 Painted=0;
}
void FSpellVerse::Post(AField& F)
{
 if(Desk.Open()&&(!F.P||!F.Menu||!F.Tree||F.Node<60||F.School!=Desk.Id||
    F.Rituals.Open||F.Rituals.Review.Active()||F.Bonds.Open||F.Reel.Active||
    F.Magic.Evolution.Desk.Id!=Desk.Id||F.Magic.Evolution.Desk.Confirm())){
  Desk={};Reader.Reset();Notice.Reset();
 }
 for(int Id=0;Id<FluxVerses::Schools;++Id)
  if(Voices[Id].Running&&!Current(F,Id))Cancel(F,Id);
 if(!Pending()||F.Menu||!F.Eye||!FApp::CanEverRender()||F.Shock>0.f||
    F.OutputCab.Applied.Flash<=0){Hide();return;}
 if(!Sketch)Sketch=MakeShared<FluxVerses::FSketch>();
 Painted=Sketch->Paint(F,*this);
}
#endif
