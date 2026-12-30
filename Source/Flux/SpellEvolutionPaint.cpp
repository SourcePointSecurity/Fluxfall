#include "SpellEvolution.h"
#if FLUX_SPELL_EVOLUTIONS
#include "Field.h"
#include "SpellEvolutionMotion.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace SpellEvo
{
 // A single translucent section covers the complete batch. Draw commands
 // grow in 96-line blocks. Mesh data remains on the arena's transient owner.
 struct FSketch
 {
  struct FPanel {FVector A,B,R;FColor Color;};
  TWeakObjectPtr<UProceduralMeshComponent> Mesh;
  TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
  TArray<FPanel> Lines;
  TArray<FVector> Points;
  TArray<FVector2D> UV,Mode;
  TArray<FColor> Dye;
  FVector Eye=FVector::ZeroVector,Facing=FVector::ForwardVector;
  bool Failed=false;
  int Allocated=0;
  float Gain=0;
  void Hide()const{
   if(Mesh.IsValid()&&Mesh->IsVisible())Mesh->SetVisibility(false);
  }
  bool Ready(AField& F){
   if(Failed)return false;
   if(Mesh.IsValid()&&Surface.IsValid())return true;
   if(Mesh.IsValid())Mesh->DestroyComponent();
   auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasWake.M_AtlasWake"),nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(!Material){Failed=true;return false;}
   auto* Part=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
   auto* DyeSource=UMaterialInstanceDynamic::Create(Material,Part);
   if(!DyeSource){Failed=true;Part->DestroyComponent();return false;}
   Part->SetAbsolute(true,true,true);
   Part->SetMobility(EComponentMobility::Movable);
   Part->SetCanEverAffectNavigation(false);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetGenerateOverlapEvents(false);
   Part->SetCastShadow(false);Part->SetReceivesDecals(false);
   Part->SetAffectDistanceFieldLighting(false);Part->SetVisibleInRayTracing(false);
   Part->ComponentTags.Add(TEXT("SpellEvolution"));
   Part->SetMaterial(0,DyeSource);Part->SetVisibility(false);
   Part->RegisterComponent();Part->SetWorldTransform(FTransform::Identity);
   Mesh=Part;Surface=DyeSource;Allocated=0;
   return true;
  }
  void Ink(const FPlot& Plot,const Motion::FStroke& S,FColor Primary){
   constexpr int LimitLines=Motion::PerMove*FSpellEvolution::MaxPasses+Motion::ForLink;
   if(Lines.Num()>=LimitLines)return;
   const auto A=Plot.World(S.A,S.Height),B=Plot.World(S.B,S.End);
   const auto Mid=(A+B)*.5-Eye;
   const auto Depth=Mid|Facing;
   if(Depth<135.||((A-Eye)|Facing)<90.||((B-Eye)|Facing)<90.)return;
   const auto Delta=B-A;
   auto Cross=(Delta^Mid).GetSafeNormal();
   if(Cross.IsNearlyZero())Cross=(Delta^FVector::UpVector).GetSafeNormal();
   if(Cross.IsNearlyZero())return;
   const double Outer=Clip((Mid-Facing*Depth).Size()/(Depth*.055));
   const double Alpha=S.Light*Gain*(.28+.72*Outer)*Clip((Depth-135.)/120.);
   if(Alpha<.02)return;
   const auto Width=FMath::Max(Depth*.00135,S.Width*Clip(Depth/447.,.45));
   const auto Tail=Delta.GetSafeNormal()*FMath::Min(Width*.58,Delta.Size()*.09);
   auto Hue=S.Ink==Motion::EInk::School?Primary:S.Ink==Motion::EInk::White?FColor(244,246,255):
    S.Ink==Motion::EInk::Gold?FColor(255,174,49):FColor(90,129,162);
   Hue.A=uint8(255.*Clip(Alpha));
   Lines.Add(FPanel{A-Tail,B+Tail,Cross*Width,Hue});
  }
  void Bake(float Time){
   if(Lines.IsEmpty()){Hide();return;}
   Surface->SetVectorParameterValue(TEXT("AtlasState"),FLinearColor(Time,.97f,1.f));
   const bool Grow=Lines.Num()>Allocated;
   if(Grow){
    Allocated=96*((Lines.Num()+95)/96);
    Points.SetNumZeroed(Allocated*4);Dye.SetNumZeroed(Allocated*4);
    UV.Reset();Mode.Reset();
    for(int I=0;I<Allocated;++I){
     UV.Emplace(0.,0.);UV.Emplace(1.,0.);UV.Emplace(1.,.08);UV.Emplace(0.,.08);
     for(int J=0;J<4;++J)Mode.Emplace(0.,.96*(I%7));
    }
   }
   int K=0;
   for(const auto& Line:Lines){
    Points[K]=Line.A-Line.R;Points[K+1]=Line.A+Line.R;
    Points[K+2]=Line.B+Line.R;Points[K+3]=Line.B-Line.R;
    for(int I=0;I<4;++I)Dye[K++]=Line.Color;
   }
   while(K<Points.Num())Points[K++]=Points[0];
   if(Grow){
    TArray<int32> Order;Order.Reserve(6*Allocated);
    for(int I=0;I<Points.Num();I+=4)Order.Append({I,I+1,I+2,I,I+2,I+3});
    Mesh->CreateMeshSection(0,Points,Order,{},UV,Mode,{},{},Dye,{},false);
   }else Mesh->UpdateMeshSection(0,Points,{},UV,Mode,{},{},Dye,{});
   if(!Mesh->IsVisible())Mesh->SetVisibility(true);
  }
  static FColor Tint(int Id){
   const auto V=Books[Id].Color;
   return FLinearColor::FromSRGBColor(FColor((V>>16)&255,(V>>8)&255,V&255)).ToFColor(false);
  }
  int Paint(AField& F,const FSpellEvolution& E){
   if(!Ready(F))return 0;
   const bool Quiet=F.OutputCab.Applied.Flash<=25||F.Tune[6]<=.5f;
   Gain=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f)*(F.OutputCab.Applied.Compact?.70f:1.f);
   Lines.Reset();
   Eye=F.Eye->GetComponentLocation();
   Facing=F.Eye->GetForwardVector();
   if(!Quiet)for(const auto& Play:E.Passes){
    const auto Source=Tint(Play.Action.Move.Plan.School);
    Motion::Draw({Play.Action.Move,Play.Action.Age,false},[&](const Motion::FStroke& S){
     Ink(Play.Place,S,Source);
    });
   }
   if(E.Link.Live()){
    const auto Source=Tint(E.Link.Plan.School);
    Motion::Mark(E.Link,Quiet,[&](const Motion::FStroke& S){Ink(E.Ring,S,Source);});
   }
   Bake(Quiet?0.f:F.Age);
   return Lines.Num();
  }
 };
}
void FSpellEvolution::Release()
{
 if(Sketch&&Sketch->Mesh.IsValid())Sketch->Mesh->DestroyComponent();
 Sketch.Reset();Painted=0;
}
void FSpellEvolution::Hide()
{
 if(Sketch)Sketch->Hide();
 Painted=0;
}
void FSpellEvolution::Post(AField& F)
{
 if(!F.Menu||!F.Tree||F.Node<60||!F.P||F.Rituals.Open||F.Bonds.Open||F.Rituals.Review.Active()||F.Reel.Active){
  Desk={};Reader.Reset();OpenStick={};Notice.Reset();
 }
 if(Issued&&(!IsCurrent(F)||(!F.Menu&&!Playing(F))))Cancel();
 if((!Pending()&&!Link.Live())||F.Menu||!FApp::CanEverRender()||!F.Eye||
    F.Aim>.62f||F.Shock>0||F.OutputCab.Applied.Flash<=0){Hide();return;}
 if(!Sketch)Sketch=MakeShared<SpellEvo::FSketch>();
 Painted=Sketch->Paint(F,*this);
}
#endif
