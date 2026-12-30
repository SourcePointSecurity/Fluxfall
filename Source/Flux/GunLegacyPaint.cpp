#include "GunLegacy.h"
#if FLUX_GUN_LEGACY
#include "Field.h"
#include "GunLegacyGlyph.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace GunLegacy
{
 // A mark only exists after a scored hit. It uses one reusable section,
 // no per-stroke actors, translucent polygons and no physics or navigation.
 struct FBrush {
  TWeakObjectPtr<UProceduralMeshComponent> Mesh;
  TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
  TArray<FVector> Vertices;
  TArray<FColor> Tints;
  TArray<FVector2D> UV,Mode;
  bool Failed=false,Uploaded=false;
  void Hide()const{
   if(Mesh.IsValid()&&Mesh->IsVisible())Mesh->SetVisibility(false);
  }
  bool Open(AField& F){
   if(Failed)return false;
   if(Mesh.IsValid()&&Surface.IsValid())return true;
   if(Mesh.IsValid())Mesh->DestroyComponent();
   auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasWake.M_AtlasWake"),
     nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(!Material){Failed=true;return false;}
   auto* Part=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
   auto* Stain=UMaterialInstanceDynamic::Create(Material,Part);
   if(!Stain){Failed=true;Part->DestroyComponent();return false;}
   Part->SetAbsolute(true,true,true);
   Part->SetMobility(EComponentMobility::Movable);
   Part->SetCanEverAffectNavigation(false);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetGenerateOverlapEvents(false);
   Part->SetCastShadow(false);Part->SetReceivesDecals(false);
   Part->SetAffectDistanceFieldLighting(false);Part->SetVisibleInRayTracing(false);
   Part->ComponentTags.Add(TEXT("GunLegacy"));Part->SetMaterial(0,Stain);
   Part->SetVisibility(false);Part->RegisterComponent();Part->SetWorldTransform(FTransform::Identity);
   Mesh=Part;Surface=Stain;Uploaded=false;
   Vertices.SetNumZeroed(Glyph::Limit*4);Tints.SetNumZeroed(Glyph::Limit*4);
   UV.Reset();Mode.Reset();
   for(int I=0;I<Glyph::Limit;++I){
    UV.Emplace(0.,0.);UV.Emplace(1.,0.);UV.Emplace(1.,.08);UV.Emplace(0.,.08);
    for(int J=0;J<4;++J)Mode.Emplace(0.,.84*(I%6));
   }
   return true;
  }
  static FColor Dye(unsigned RGB){
   return FLinearColor::FromSRGBColor(FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255)).ToFColor(false);
  }
  int Show(AField& F,const FGunLegacy& Legacy,const FVector& Anchor,bool FinalBeat){
   const FVector Eye=F.Eye->GetComponentLocation(),Front=F.Eye->GetForwardVector(),
                 Right=F.Eye->GetRightVector(),Up=F.Eye->GetUpVector();
   const double Depth=(Anchor-Eye)|Front;
   if(Depth<=120.)return 0;
   const double Fov=FMath::Clamp(double(F.Eye->FieldOfView),12.,140.);
   const double Span=Depth*FMath::Tan(FMath::DegreesToRadians(Fov*.5));
   const double Side=(Anchor-Eye)|Right;
   if(FMath::Abs(Side)>Span||FMath::Abs((Anchor-Eye)|Up)>Span)return 0;
   // Lift the dial outside the physical scope rim as it comes into view.
   // Keep this clearance in screen space even for a distant small glyph.
   const double Sight=FMath::SmoothStep(.04,.64,double(F.Aim));
   const double Sign=Side>.79*Span||(-.79*Span<Side&&Side<-.04*Span)?-1.:1.;
   const double Scale=FMath::Min(2.7,Span/810.);
   const double Clearance=FMath::Lerp(Scale,Span/810.,Sight);
   const double Rise=((Anchor-Eye)|Up)>.34*Span?-1.:1.;
   const FVector Base=Anchor-Front*FMath::Min(40.,Depth*.06)+
     (Right*((64.+60.*Sight)*Sign)+Up*((21.+85.*Sight)*Rise))*Clearance;
   const bool Shot=Legacy.Burst.Active(),Still=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;
   const auto& Chain=Legacy.Chain;
   const auto& Rule=Shot?Legacy.Burst.Kit:Chain.Kit;
   const auto SchoolId=FinalBeat?Legacy.Beat.Partner:Shot?Legacy.Burst.School:Chain.ElementId;
   const auto U=Shot?double(Legacy.Burst.Age/Legacy.Burst.Duration()):
    Chain.Wait>0&&Rule.Delay()>0?1.-Chain.Wait/Rule.Delay():1.-Chain.Left/Rule.Window();
   const auto Primary=Dye(Card(Rule.Code).RGB);
   const auto Secondary=School(SchoolId)?Dye(Element(SchoolId).RGB):Primary;
   const auto Gain=Clip(F.OutputCab.Applied.Flash*.01f,0.f,1.f)*
     (F.OutputCab.Applied.Compact?.62:.86)*Glyph::Clamp((Depth-120.)/80.);
   if(Gain<.02||!Open(F))return 0;
   int K=0;
   auto World=[&](Glyph::FPoint P){return Base+(Right*P.X-Up*P.Y)*Scale;};
   auto Emit=[&](const Glyph::FStroke& S){
    if(K+4>Vertices.Num())return;
    const auto A=World(S.A),B=World(S.B);
    const auto Axis=(B-A).GetSafeNormal();
    const auto Width=Scale*S.Size*.73;
    const auto Edge=(Axis^Front)*Width,Tail=Axis*(Width*.45);
    auto Color=S.Shade==Glyph::EInk::Element?Secondary:S.Shade==Glyph::EInk::White?
      FColor(237,249,255):S.Shade==Glyph::EInk::Hot?FColor(255,184,56):Primary;
    Color.A=uint8(255.*Glyph::Clamp(Gain*S.Alpha));
    Vertices[K]=A-Tail-Edge;Vertices[K+1]=A-Tail+Edge;
    Vertices[K+2]=B+Tail+Edge;Vertices[K+3]=B+Tail-Edge;
    for(int J=0;J<4;++J)Tints[K++]=Color;
   };
   if(FinalBeat){
    const auto& Beat=Legacy.Beat;
    const bool Won=Beat.Phase==EBeat::Won;
    const bool Ready=Beat.Phase==EBeat::Open&&Beat.Released&&!Beat.Loading;
    const double Phase=Won?(1.32-Beat.Feedback)/.74:Beat.Phase==EBeat::Lead?
      1.-Beat.Left/LeadTime(Rule):Ready?1.-Beat.Left/GoldTime(Rule):1.;
    Glyph::DrawBeat({Rule.Code,SchoolId,Rule.MK,Phase,Won,Ready,Still},Emit);
   }else Glyph::Draw({Rule.Code,SchoolId,Rule.MK,U,Shot,Chain.Open(),Still},Emit);
   if(K==0)return 0;
   const int Count=K/4;
   while(K<Vertices.Num())Vertices[K++]=Vertices[0];
   Surface->SetVectorParameterValue(TEXT("AtlasState"),FLinearColor(Still?0.f:F.Age,.95f,1.f));
   if(!Uploaded){
    TArray<int32> Triangles;Triangles.Reserve(6*Glyph::Limit);
    for(int I=0;I<Vertices.Num();I+=4)Triangles.Append({I,I+1,I+2,I,I+2,I+3});
    Mesh->CreateMeshSection(0,Vertices,Triangles,{},UV,Mode,{},{},Tints,{},false);
    Uploaded=true;
   }else Mesh->UpdateMeshSection(0,Vertices,{},UV,Mode,{},{},Tints,{});
   if(!Mesh->IsVisible())Mesh->SetVisibility(true);
   return Count;
  }
 };
}

void FGunLegacy::Reset()
{
 const unsigned StampId=Epoch+1;
 if(Brush&&Brush->Mesh.IsValid())Brush->Mesh->DestroyComponent();
 *this=FGunLegacy{};
 Epoch=StampId?StampId:1;
}
void FGunLegacy::Hide()
{
 if(Brush)Brush->Hide();
 Segments=0;
}
void FGunLegacy::Post(AField& F)
{
 if(!F.Menu||!F.Tree||F.Node<45||F.Node>=60||!F.P||F.Reel.Active||F.Technique.Board||
    F.TalentDesk.Active||F.PetDesk.Active||F.Proof.Console||F.Chart||F.HeroPage){
  Desk={};Reader.Reset();Entry={};Notice.Reset();
 }
 const bool FinalBeat=(Beat.Active()&&(!Burst.Active()||Burst.Reprise||Burst.Age>=Burst.Delay()+.18f))||
   (Beat.Phase==GunLegacy::EBeat::Won&&Beat.Feedback>.58);
 if((!Chain.Armed()&&!Burst.Active()&&!FinalBeat)||(Burst.Reprise&&Beat.Phase==GunLegacy::EBeat::Lost)||
    !Running(F)||!FApp::CanEverRender()||!F.Eye||
    F.Shock>0||F.OutputCab.Applied.Flash<=0){Hide();return;}
 const auto& Target=FinalBeat?BeatMark:Burst.Active()?Burst.Target:Mark;
 if(!Target.Sequence){Hide();return;}
 const int Index=F.Calling.Find(Target.Actor,F);
 // The area burst is fixed at the point of impact. A mark on the
 // original enemy follows it only while that enemy remains visible.
 const bool Anchored=!FinalBeat&&Burst.Active()&&!Burst.Reprise&&Burst.Kit.Final()&&Burst.Kit.Path()!=GunLegacy::EPath::Switchback;
 if(!Anchored&&(Index==INDEX_NONE||F.Bots[Index].Cloaked||F.Bots[Index].HP<=0)){Hide();return;}
 const auto At=Anchored?Target.At:Wildhunt::Body(F.Bots[Index]);
 if(!F.Calling.Visible(F,F.Eye->GetComponentLocation(),At,Target.Actor.Get())){Hide();return;}
 if(!Brush)Brush=MakeShared<GunLegacy::FBrush>();
 Segments=Brush->Show(F,*this,At,FinalBeat);
 if(!Segments)Hide();
}
#endif
