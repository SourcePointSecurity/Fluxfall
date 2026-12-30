#include "CallingGlyphs.h"
#include "Field.h"
#include "VocationArts.h"
#include "EscortMetal.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace CallingGlyphs
{
static_assert(FluxArts::Count==FluxClasses::Count*FluxClasses::Cols&&FluxClasses::Cols==3&&int32(FluxArts::EForm::Count)==18);
static bool InSet(int32 ArtID){return ArtID>=0&&ArtID<FluxArts::Count;}
static const FluxArts::FArt& Definition(int32 ArtID){return FluxArts::Art(ArtID/3,ArtID%3);}

FString Mark(int32 ArtID)
{
 return InSet(ArtID)?FString::Printf(TEXT("glyph_%02d"),ArtID):FString();
}
FString Ring(int32 ArtID)
{
 return InSet(ArtID)?FString::Printf(TEXT("glyph_r%02d"),int32(Definition(ArtID).Form)):FString();
}
bool Bind(UProceduralMeshComponent& Part,int32 ArtID,bool Outer,UMaterialInstanceDynamic* Lamp)
{
 return InSet(ArtID)&&EscortMetal::Set(Part,Outer?Ring(ArtID):Mark(ArtID),0,Lamp);
}

void FPlate::Destroy()
{
 for(auto& Link:Parts){
  if(auto* Part=Link.Get())Part->DestroyComponent();
  Link.Reset();
 }
 Signal.Reset();
 Loaded=LightStep=INDEX_NONE;
 Showing=false;
}
void FPlate::Hide()
{
 if(!Showing)return;
 for(auto& Link:Parts)if(auto* Part=Link.Get())Part->SetVisibility(false);
 Showing=false;
}
bool FPlate::Prepare(AField& F,int32 ArtID)
{
 if(!InSet(ArtID)||!F.GetWorld()||!IsValid(F.GetRootComponent()))return false;
 if(Loaded==ArtID&&Signal.IsValid()&&Parts[0].IsValid()&&Parts[1].IsValid()&&Parts[0]->GetOwner()==&F)return true;
 if(Loaded==-2-ArtID)return false;
 Destroy();
 auto Fail=[&](){
  Destroy();Loaded=-2-ArtID;
  UE_LOG(LogTemp,Display,TEXT("Cast engraving %d unavailable, keeping power active"),ArtID);
  return false;
 };
 auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
 if(!Material)return Fail();
 Signal=UMaterialInstanceDynamic::Create(Material,&F);
 if(!Signal.IsValid())return Fail();
 for(int32 I=0;I<2;++I){
  auto* Part=NewObject<UProceduralMeshComponent>(&F);
  Parts[I]=Part;
  Part->SetupAttachment(F.GetRootComponent());
  Part->SetAbsolute(true,true,true);
  Part->SetCanEverAffectNavigation(false);
  Part->SetGenerateOverlapEvents(false);
  Part->SetReceivesDecals(false);
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetVisibility(false);
  Part->SetCastShadow(false);
  if(!Bind(*Part,ArtID,I!=0,Signal.Get()))return Fail();
  Part->RegisterComponent();
 }
 Loaded=ArtID;
 return true;
}
void FPlate::Pose(AField& F,int32 ArtID,const FVector& WorldPos,const FVector& Normal,
                  float RollDegrees,float Scale,float Glow01)
{
 if(!InSet(ArtID)||!FApp::CanEverRender()||WorldPos.ContainsNaN()||Normal.ContainsNaN()||
    !FMath::IsFinite(RollDegrees)||!FMath::IsFinite(Scale)||!FMath::IsFinite(Glow01)||
    Scale<.005f||Normal.IsNearlyZero()||!Prepare(F,ArtID)){Hide();return;}
 const FVector Axis=Normal.GetSafeNormal();
 if(Axis.IsNearlyZero()){Hide();return;}
 // When the cast lies flat, its top points downrange. Upright casts retain
 // world up and only the surrounding aperture spins.
 const FVector Up=FMath::Abs(Axis.Z)<.985?FVector::UpVector:F.GetActorForwardVector();
 const FQuat Face=FRotationMatrix::MakeFromXZ(Axis,Up).ToQuat();
 const bool Quiet=F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25;
 const float Angle=Quiet?0.f:FMath::Fmod(RollDegrees,360.f);
 const FQuat Turn(Axis,FMath::DegreesToRadians(Angle));
 const FVector Size(FMath::Min(Scale,16.f));
 for(int32 I=0;I<2;++I){
  auto* Part=Parts[I].Get();
  const FTransform PoseAt(I?Turn*Face:Face,WorldPos,Size);
  Part->SetWorldTransform(PoseAt,false,nullptr,ETeleportType::TeleportPhysics);
  if(!Showing)Part->SetVisibility(true);
 }
 Showing=true;
 const float Flash=FMath::Clamp(float(F.OutputCab.Applied.Flash)*.01f,0.f,1.f);
 const int32 Step=FMath::RoundToInt(16.f*(.88f+Flash*1.52f*FMath::Clamp(Glow01,0.f,1.f)));
 if(LightStep!=Step){
  static const FColor Tones[]={{151,187,221},{255,131,76},{133,229,253},{109,185,255},
                               {255,219,117},{193,150,251},{145,226,151},{245,154,203},{71,202,255}};
  static_assert(UE_ARRAY_COUNT(Tones)==int32(FluxArts::ETone::Count));
  auto Color=FLinearColor::FromSRGBColor(Tones[int32(Definition(ArtID).Tone)])*(Step/16.f);
  Color.A=1.f;
  Signal->SetVectorParameterValue(TEXT("Color"),Color);
  LightStep=Step;
 }
}
}

