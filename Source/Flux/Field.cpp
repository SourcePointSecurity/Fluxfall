#include "Field.h"
#include "StudioProjection.h"
#include "Highcourt.h"
#include "HighcourtArt.h"
#include "Rainfront.h"
#include "Breakshore.h"
#include "TrainingMap.h"
#include "Standard.h"
#include "FluxWeakspot.h"
#include "ShellBeasts.h"
#include "ConvoyGiants.h"
#include "Chasing.h"
#include "ArsenalDraw.h"
#include "DistrictProbe.h"
#include "Causeway.h"
#include "Wildcoast.h"
#include "FieldPrizes.h"
#include "WatchPlan.h"
#include "Misc/ScopeExit.h"
#include "Aperture.h"
#include "ImpactRig.h"
#include "FieldContacts.h"
#include "Gunplay.h"
#include "SummitPlan.h"
#include "VaultPlan.h"
#if !UE_BUILD_SHIPPING
#include "PadHardware.h"
#include "HAL/PlatformProcess.h"
#endif
#include "Argent.h"
#include "Regalia.h"
#if !UE_BUILD_SHIPPING
namespace FluxResume { bool Requested(); void Step(AField&,float); void Store(AField&); }
#endif
#include "Undertow.h"
#include "Whitecap.h"
#include "Railhead.h"
#include "Skyvault.h"
#include "Cistern.h"
#include "ProofroomArena.h"
#include "ShotCredit.h"
#include "FrameProbe.h"
#include "SustainRate.h"
#include "StormWarden.h"
#include "FocusRules.h"
#include "Campaign.h"
#include "Hero.h"
#include "Finish.h"
#include "SurfaceFinish.h"
#include "TideplateStudio.h"
#include "LootUI.h"
#include "ArmoryPointer.h"
#include "FieldSalvage.h"
#include "SkillUI.h"
#include "Components/PointLightComponent.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/Archive.h"
#include "FluxShapeData.h"
#include "OperatorModels.h"
#include "Kismet/GameplayStatics.h"

bool Gunplay::Classic()
{
 static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicGunplay"));
 return Original;
}
namespace FluxOutput { FLinearColor Ink(int32 Index,int Level); }
namespace {
UMaterialInstanceDynamic* Paint(UObject* Outer,FLinearColor C,bool Glow=false){
 auto* Base=LoadObject<UMaterialInterface>(nullptr,Glow?TEXT("/Game/Finish/M_Signal.M_Signal"):TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 auto* M=UMaterialInstanceDynamic::Create(Base,Outer);
 if(M) M->SetVectorParameterValue(TEXT("Color"),C);
 return M;
}
FluxShapeData::FParts& ShapeList(const FString& Name,bool* Cold=nullptr,const AActor* Body=nullptr){
 check(IsInGameThread());
 auto& Cache=ArsenalDraw::Shapes();
 auto& Entry=Cache.FindOrAdd(Name);
 if(!Entry)Entry=MakeUnique<FluxShapeData::FParts>();
 auto& Parts=*Entry;
 if(!Parts.Num()){
  if(Cold)*Cold=true;
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
  DistrictProbe::FScope TraceLegacy(DistrictProbe::Shape,-1,&Name);
#endif
#if !UE_BUILD_SHIPPING
  ArsenalDraw::FSectionTime ReadTime(false);
#endif
  if(!HighcourtArt::FHostBind::Take(Body,Name,Parts)&&!ArsenalDraw::Take(Name,Parts))
   ArsenalDraw::Decode(FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri")),Parts);
  UE_LOG(LogTemp,Display,TEXT("Flux mesh %s : %d sections"),*Name,Parts.Num());
 }
 return Parts;
}
void Shape(UProceduralMeshComponent* Mesh,FString Name,int32 Finish=-1,FFluxHandRig* Gloves=nullptr,UMaterialInstanceDynamic** OutLamp=nullptr,UMaterialInstanceDynamic** OutTrim=nullptr){
#if !UE_BUILD_SHIPPING
 ArsenalDraw::FSectionTime BindTime(true,&Name);
#endif
 auto& Parts=ShapeList(FluxChasing::File(Name),nullptr,Mesh->GetOwner());
 // Retain scratch capacity across game-thread binds. Synchronous material
 // loading may re-enter Shape, so nested callers get private buffers.
 static FluxShapeData::FBuffers Shared;
 static bool Occupied=false;
 FluxShapeData::FBuffers Local;
 auto& Buffers=Occupied?Local:Shared;
 TGuardValue<bool> Hold(Occupied,true);
 Mesh->ClearAllMeshSections();
 if(Finish>=int32(UE_ARRAY_COUNT(Enamel::Coats)))Finish=-1;
 const FluxSurfaceFinish::FSurface Surface(Name,Finish,Gloves!=nullptr);
 const FluxLacquer::FPanel Panel(Name);
 const int OperatorId=OperatorModels::ModelId(Name);
 // The ammunition and receiver use authored emitter masks. Keep bright steel on the detail material.
 const int32 BrassMask=Name.StartsWith(TEXT("bobbin_"))?43:Name.StartsWith(TEXT("ratchet_"))?44:
      Name.StartsWith(TEXT("accord_"))?45:Name.StartsWith(TEXT("shrike_"))?46:INDEX_NONE;
 const int32 AuroraMask=FAuroraRig::Identify(Name);
 const int32 StormMask=FAfterstormRig::Identify(Name);
 TArray<FProcMeshTangent> WorkshopBasis;
 TArray<FColor> WorkshopFlags;
 int32 K=0;
 for(auto& Pair:Parts){
  const auto& S=Pair.Value;
  Buffers.Expand(S);
  FColor C=Pair.Key;
  FLinearColor Dye=FLinearColor::FromSRGBColor(C);
  bool Light=(Name.StartsWith(TEXT("carillon_"))||Name.StartsWith(TEXT("rootwake_"))||Name.StartsWith(TEXT("beacon_"))||Name.StartsWith(TEXT("iron_"))||Name==TEXT("slip_halo")||Name==TEXT("white_instrument")||
              Name==TEXT("bellvine_seed")||Name==TEXT("chasm_shard")||Name==TEXT("hailstone_round")||Name==TEXT("shiver_round")||Name==TEXT("diadem_round"))?C.R==255:(C.R>225 && C.G<65) || (C.B>220 && C.G>180 && C.R<140);
  if(Name.StartsWith(TEXT("garden_"))||Name.StartsWith(TEXT("crown_"))||Name.StartsWith(TEXT("canticle_"))||Name==TEXT("moon_blade")||Name==TEXT("moon_pearl")||Name==TEXT("wavecrest")||Name==TEXT("tide_spire"))Light=C.R==255;
  else if(Name==TEXT("focus7")||Name==TEXT("focus8"))Light=C==FColor(255,182,108)||C==FColor(255,247,138);
  else if(Name==TEXT("focus5")||Name==TEXT("focus6"))Light=C==FColor(85,246,238)||C==FColor(191,170,255);
  else if(Name.StartsWith(TEXT("sunsteel_"))||Name.StartsWith(TEXT("waystone_")))Light=C.R==255;
  else if(Name.StartsWith(TEXT("kora_"))||Name.StartsWith(TEXT("vale_"))||Name==TEXT("deck_kora")||Name==TEXT("deck_vale")||Name==TEXT("kora")||Name==TEXT("vale"))
   Light=C==FColor(254,208,91)||C==FColor(98,255,224);
  else if(Name.StartsWith(TEXT("juno_"))||Name==TEXT("deck_juno")||Name==TEXT("juno"))
   Light=C==FColor(255,212,112);
  else if(Name.StartsWith(TEXT("cairn_"))||Name==TEXT("deck_cairn")||Name==TEXT("cairn"))
   Light=C==FColor(150,255,224);
  else if(Name.StartsWith(TEXT("suri_"))||Name==TEXT("deck_suri")||Name==TEXT("suri"))
   Light=C==FColor(114,255,243);
  else if(Name.StartsWith(TEXT("kest_"))||Name==TEXT("deck_kest")||Name==TEXT("kest"))
   Light=C==FColor(160,244,255);
  else if(Name.StartsWith(TEXT("rill_"))||Name==TEXT("deck_rill")||Name==TEXT("rill"))
   Light=C==FColor(255,113,101);
  else if(Name.StartsWith(TEXT("orris_"))||Name==TEXT("deck_orris")||Name==TEXT("orris"))
   Light=C==FColor(255,224,154);
  if(OperatorModels::Has(OperatorId))Light=OperatorModels::Signal(OperatorId,C);
  if(Name.StartsWith(TEXT("skystep_")))Light=C==FColor(71,247,227)||C==FColor(255,188,66)||C==FColor(180,132,255);
  if(BrassMask!=INDEX_NONE)Light=FBrasslineRig::IsEmitter(BrassMask,C);
  if(AuroraMask!=INDEX_NONE)Light=FAuroraRig::IsEmitter(AuroraMask,C);
  if(StormMask!=INDEX_NONE)Light=FAfterstormRig::IsEmitter(StormMask,C);
  if(Gloves&&Name.StartsWith(TEXT("argent_"))){
   Light=C==FColor(90,226,255);
   if(!Light&&C!=FColor(48,178,155)){
    if(auto* GloveMaterial=Argent::Surface(Mesh,C,Buffers.N,WorkshopBasis)){
     Mesh->CreateMeshSection(K,S.V,Buffers.I,Buffers.N,Buffers.UV,{},WorkshopBasis,false);
     Mesh->SetMaterial(K++,GloveMaterial);
     continue;
    }
   }
  }
  if(!Light&&Panel.Parent){
   if(auto* Trim=Panel.Apply(Mesh,C,Buffers.N,WorkshopBasis)){
    Mesh->CreateMeshSection(K,S.V,Buffers.I,Buffers.N,Buffers.UV,{},WorkshopBasis,false);
    Mesh->SetMaterial(K++,Trim);
    continue;
   }
  }
  if(!Light&&Surface.Parent){
   if(auto* Detail=Surface.Prepare(Mesh,Finish,C,S.V,Buffers.N,WorkshopFlags,WorkshopBasis)){
    Mesh->CreateMeshSection(K,S.V,Buffers.I,Buffers.N,Buffers.UV,WorkshopFlags,WorkshopBasis,false);
    Mesh->SetMaterial(K++,Detail);
    continue;
   }
  }
  Mesh->CreateMeshSection(K,S.V,Buffers.I,Buffers.N,Buffers.UV, {}, {},false);
  if(Gloves && (C==FColor(48,178,155)||C==FColor(90,226,255))){
   auto& Accent=Light?Gloves->Signal:Gloves->Trim;
   if(!Accent.IsValid())Accent=Paint(Mesh,Light?Dye*4:Dye,Light);
   Mesh->SetMaterial(K++,Accent.Get());
   continue;
  }
 
  if(Finish>=0&&!Light&&C.R+C.G+C.B>106){
   auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Enamel.M_Enamel"));
   if(Base){
    const auto& Swatch=Enamel::Coats[Finish];
    auto* Coat=UMaterialInstanceDynamic::Create(Base,Mesh);
    float Level=FMath::Clamp((C.R+C.G+C.B)/240.f,.5f,1.38f);
    Coat->SetVectorParameterValue(TEXT("Color"),Finish?Enamel::RGB(Swatch.Body)*Level:Dye);
    Coat->SetVectorParameterValue(TEXT("Foil"),Enamel::RGB(Swatch.Detail)*Level);
    Coat->SetScalarParameterValue(TEXT("Finish"),Finish);
    Mesh->SetMaterial(K++,Coat);
    continue;
   }
  }
  auto* Painted=Paint(Mesh,Light?Dye*4:Dye,Light);
  if(Light&&OutLamp)*OutLamp=Painted;
  if(OutTrim&&C==FColor(183,160,116))*OutTrim=Painted;
  Mesh->SetMaterial(K++,Painted);
 }
 if(K>0&&Tideplate::Printed(Finish)){
  if(const auto* Relief=Tideplate::Seal(Finish,Name))
   Tideplate::Fit(Mesh,Name,Finish,ShapeList(Relief));
 }
}
}
void PrismHardware::FModule::Change(UProceduralMeshComponent* Component,int32 Id){
 Beacon.Reset();Edge.Reset();Light=0;Gold=false;
 Part=Id;
 Component->ClearAllMeshSections();
 if(!Id)return;
 UMaterialInstanceDynamic *Lamp=nullptr,*Trim=nullptr;
 Shape(Component,FString::Printf(TEXT("prism%d"),Id),-1,nullptr,&Lamp,&Trim);
 Beacon=Lamp;Edge=Trim;
}
const FluxShapeData::FParts& FluxModelParts(const FString& Name){return ShapeList(FluxChasing::File(Name));}
void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name){Shape(Mesh,Name);}
UMaterialInstanceDynamic* FluxLoadTread(UProceduralMeshComponent* Mesh){
 UMaterialInstanceDynamic* Lamp=nullptr;
 Shape(Mesh,TEXT("skystep_tread"),-1,nullptr,&Lamp);
 return Lamp;
}
bool DistrictWarm::Piece(const TCHAR* Name){
 bool Cold=false;
 ShapeList(Name,&Cold);
 return Cold;
}
UMaterialInstanceDynamic* Carillon::Load(UProceduralMeshComponent* Mesh,const TCHAR* Name){
 UMaterialInstanceDynamic* Signal=nullptr;
 Shape(Mesh,Name,-1,nullptr,&Signal);
 return Signal;
}
UMaterialInstanceDynamic* FFluxVectorRig::Load(UProceduralMeshComponent* Part,const FString& Mesh,int32 Finish){
 UMaterialInstanceDynamic* Signal=nullptr;
 Shape(Part,Mesh,Finish,nullptr,&Signal);
 return Signal;
}
void FluxLoadGlove(UProceduralMeshComponent* Mesh,const TCHAR* Name,FFluxHandRig& Rig){Shape(Mesh,Name,-1,&Rig);}
AFluxMode::AFluxMode(){DefaultPawnClass=AField::StaticClass(); HUDClass=AFluxHUD::StaticClass();}
AField::AField(){
 PrimaryActorTick.bCanEverTick=true;
 Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eye")); Eye->SetupAttachment(RootComponent);
 Eye->SetRelativeLocation(FVector(0,0,68)); Eye->bUsePawnControlRotation=true;
 Weapon=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Weapon")); Weapon->SetupAttachment(Eye);
 Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision); Weapon->SetCastShadow(false);
 for(int32 I=0;I<FFluxHandRig::Capacity;++I){
  auto* Part=CreateDefaultSubobject<UProceduralMeshComponent>(FName(FFluxHandRig::Asset(I)));
  const int32 ParentSlot=FFluxHandRig::Parent(I);
  Part->SetupAttachment(ParentSlot!=INDEX_NONE?HandParts[ParentSlot].Get():Weapon.Get());
  Part->SetCastShadow(false);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetCanEverAffectNavigation(false);Part->SetVisibility(false);
  HandParts.Add(Part);
 }
 Weapon->SetRelativeLocationAndRotation(FVector(38,16,-16),FRotator(0,-4,0));
 FocusMesh=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Wrist charm"));
 FocusMesh->SetupAttachment(HandParts[FFluxHandRig::LeftSleeve].Get());
 FocusMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);FocusMesh->SetCastShadow(false);
 FocusMesh->SetCanEverAffectNavigation(false);FocusMesh->SetVisibility(false);
 ReloadMag=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Magazine"));
 ReloadMag->SetupAttachment(Weapon);ReloadMag->SetCollisionEnabled(ECollisionEnabled::NoCollision);ReloadMag->SetCastShadow(false);
 Badge=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Insignia"));
 Badge->SetupAttachment(Weapon);Badge->SetCollisionEnabled(ECollisionEnabled::NoCollision);Badge->SetCastShadow(false);
 SpellLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("Arc"));
 SpellLight->SetVolumetricScatteringIntensity(0.f);
 SpellLight->SetupAttachment(Eye);SpellLight->SetRelativeLocation(FVector(105,0,15));
 SpellLight->SetIntensity(0);SpellLight->SetAttenuationRadius(800);SpellLight->SetCastShadows(false);
 auto* ActionMesh=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Action"));
 ActionMesh->SetupAttachment(Weapon);ActionMesh->SetCastShadow(false);ActionMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 for(int32 I=0;I<FFluxVectorRig::Count;++I){
  auto* Part=CreateDefaultSubobject<UProceduralMeshComponent>(FName(*FString::Printf(TEXT("VectorPart%d"),I)));
  Part->SetupAttachment(Weapon);Part->SetCastShadow(false);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetCanEverAffectNavigation(false);Part->SetVisibility(false);VectorParts.Add(Part);
 }
 for(int32 I=0;I<Argent::Links;++I){
  auto* Link=CreateDefaultSubobject<UProceduralMeshComponent>(FName(*FString::Printf(TEXT("ArgentLink%d"),I)));
  Link->SetupAttachment(Argent::Parent(*this,I));Link->SetCastShadow(false);
  Link->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Link->SetCanEverAffectNavigation(false);Link->SetVisibility(false);ArgentParts.Add(Link);
 }
 DisplayGun=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Bench model"));DisplayGun->SetupAttachment(Eye);
 Hardware.Setup(*this,ActionMesh);
 for(int32 I=0;I<PrismHardware::Count;++I){
  auto* Part=CreateDefaultSubobject<UProceduralMeshComponent>(FName(*FString::Printf(TEXT("Fitting%d"),I)));
  Part->SetupAttachment(I>=PrismHardware::Bench?DisplayGun.Get():Weapon.Get());
  Part->SetCastShadow(false);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetCanEverAffectNavigation(false);Part->SetVisibility(false);Fittings.Add(Part);
 }
 DisplayGun->SetCollisionEnabled(ECollisionEnabled::NoCollision);DisplayGun->SetCastShadow(false);DisplayGun->SetVisibility(false);
 auto* Screen=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StudioWall"));
 Screen->SetupAttachment(Eye);Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Screen->SetVisibility(false);Screen->SetCastShadow(false);
 Screen->SetRelativeLocation(FVector(41,0,0));Screen->SetRelativeScale3D(FVector(.004f,1.3f,1.1f));
 Bench=CreateDefaultSubobject<UPointLightComponent>(TEXT("Bench lamp"));Bench->SetupAttachment(Eye);
 Bench->SetVolumetricScatteringIntensity(0.f);
 Bench->SetRelativeLocation(FVector(12,-12,23));Bench->SetCastShadows(false);Bench->SetAttenuationRadius(125);Bench->SetIntensity(0);
 FlashLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("Muzzle"));
 FlashLight->SetVolumetricScatteringIntensity(0.f);
 FlashLight->SetupAttachment(Eye); FlashLight->SetRelativeLocation(FVector(95,12,0));
 FlashLight->SetIntensity(0); FlashLight->SetAttenuationRadius(310); FlashLight->SetCastShadows(false);
 FlashLight->SetLightColor(FLinearColor(1,.42f,.065f));
 LensGlyph=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Technique sigil"));
 LensGlyph->SetupAttachment(RootComponent);
 LensGlyph->SetAbsolute(true,true,true);
 LensGlyph->SetCastShadow(false);
 LensGlyph->SetCanEverAffectNavigation(false);
 LensGlyph->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 LensGlyph->SetVisibility(false);
 GetCharacterMovement()->MaxWalkSpeed=590;
 GetCharacterMovement()->AirControl=.55f;
 GetCharacterMovement()->JumpZVelocity=480;
}
void AField::BeginPlay(){
 Super::BeginPlay();
 FSunforgeFX::Warm();
 FIntaglio::Warm();
 PrepareLens();
#if !UE_BUILD_SHIPPING
 Test=FParse::Param(FCommandLine::Get(),TEXT("FluxTest"));
 TrialMode=FParse::Param(FCommandLine::Get(),TEXT("FluxTrial"));
 Showcase=FParse::Param(FCommandLine::Get(),TEXT("FluxGallery"));
 Expedition=FParse::Param(FCommandLine::Get(),TEXT("FluxExpedition"));
 Frontier=FParse::Param(FCommandLine::Get(),TEXT("FluxFrontier"));
 EclipseMode=FParse::Param(FCommandLine::Get(),TEXT("FluxEclipse"));
 // Route partial or invalid resume requests to the isolated failure path too.
 if(FluxResume::Requested())TrialMode=true;
 // Even an incomplete manual diagnostic must never select real storage.
 if(PadDiagnostic::Selected())TrialMode=true;
 Test|=TrialMode||Showcase||Expedition||Frontier||EclipseMode;
 Automation=FParse::Param(FCommandLine::Get(),TEXT("FluxAutomation"));
#endif
 Options(false);
 GateEnabled=!Test&&!Automation&&!GIsAutomationTesting&&!IsRunningCommandlet();
#if !UE_BUILD_SHIPPING
 if(Test&&TrialMode&&(FParse::Param(FCommandLine::Get(),TEXT("FluxGuideGallery"))||FParse::Param(FCommandLine::Get(),TEXT("FluxTrainSlot"))||FParse::Param(FCommandLine::Get(),TEXT("FluxLaunchGate"))||FParse::Param(FCommandLine::Get(),TEXT("FluxClassDesk"))||FParse::Param(FCommandLine::Get(),TEXT("FluxRangeHouse"))||FParse::Param(FCommandLine::Get(),TEXT("FluxBenchTrial"))||
    FParse::Param(FCommandLine::Get(),TEXT("FluxCompanions"))||FParse::Param(FCommandLine::Get(),TEXT("FluxHarborRun"))))GateEnabled=true;
#endif
 Rejoin.Begin(*this);
 OutputCab.Init(*this);
 Motes.Load(*this);
 if(auto* Screen=::Cast<UStaticMeshComponent>(GetDefaultSubobjectByName(TEXT("StudioWall")))){
  Screen->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
  Screen->SetMaterial(0,Paint(this,FLinearColor(.026f,.048f,.083f),true));
 }
 // Title scenery has no checkpoint identity. Only a confirmed journey
 // can bind the field to a player's file, even on first launch.
 P=NewObject<UFluxSave>();
 if(!Test&&!Automation){P->ProfileSlot=INDEX_NONE;P->Normalize();}
 SaveFail=P->ReadOnly();
#if !UE_BUILD_SHIPPING
 // FirstLight receives only a new, normalized campaign from an empty
 // in-memory backend. Test remains true to suppress config and slot I/O.
 if(Test&&TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxFirstLight"))){
  extern UFluxSave* FluxFirstLightProfile();
  P=FluxFirstLightProfile();
 }else
#endif
 if(Test){P->Owned={0,1,2};P->GunXP.SetNumZeroed(P->GunCount());}
#if !UE_BUILD_SHIPPING
 if(Test&&TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxOutlands")))P->JourneyId=FluxJourney::Outlands;
 if(Test&&TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxLifeline"))){P->JourneyId=FluxJourney::Lifeline;P->Wave=1;}
 if(Test&&TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxStronghold")))P->JourneyId=FluxJourney::Expedition;
 if(Test&&TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxSwarmRun")))P->JourneyId=FluxJourney::Swarm;
#endif
 if(!P->CampaignSeed){P->CampaignSeed=Test?757:FMath::RandRange(1,MAX_int32-1);if(!Automation&&P->ProfileSlot!=INDEX_NONE)Store();}
 P->Skins.SetNumZeroed(P->GunCount());
 P->Hero=FMath::Clamp(P->Hero,0,Crew::Count-1);
 P->HeroRanks.SetNumZeroed(Crew::RankSlots);P->HeroChoices.SetNumZeroed(Crew::ChoiceSlots);
 Seed=P->CampaignSeed;
 for(int32 Tone=0;Tone<5;++Tone)
  Paints.Add(Paint(this,FluxOutput::Ink(Tone,OutputCab.Applied.Flash),true));
 Paints.Add(Paint(this,FLinearColor(.8f,.46f,.13f)));
 Paints.Add(Paint(this,FLinearColor(.12f,.17f,.21f)));
 Paints.Add(Paint(this,FLinearColor(.025f,.002f,.015f),true));
 Sector();
}
void AField::Store(){
#if !UE_BUILD_SHIPPING
 if(FluxResume::Requested()){FluxResume::Store(*this);return;}
#endif
 if(Proof.Active){Proof.Edit(*this);return;}
 if(!Proof.Leaving&&Trek.Mode(*this))Inlay.Settle(*this);
 if(!Proof.Leaving&&!Test&&!Practice&&!Automation&&P->ProfileSlot!=INDEX_NONE) SaveFail=!P->Store();
}
void AField::Message(FString Text,int32 Sound){
 Cabinet.DropLine.Reset();
 NoticeColor=FLinearColor(1,.54f,.12f);Toast=Text; ToastTime=2.6f; FluxSound(GetWorld(),Sound);
}
void AField::EnterGauntlet(){
 if(Proof.Active)return;
 const int32 Guest=Deck.Visible?Deck.Selected:INDEX_NONE;
 Deck.Hide(*this,true);
 Story=P;Practice=true;Ready=true;
 P=NewObject<UFluxSave>(); if(Crew::Valid(Guest))P->Hero=Guest; P->PrismMask=255; P->Level=300;P->StyleBits=4095;P->Shards=9;P->BossKills=6;P->Relic=1;
 Seed=P->CampaignSeed=FMath::RandRange(1,MAX_int32-1);
 P->Wave=FluxRun::NextBoss(Seed,1);
 for(int32 Id=0;Id<P->GunCount();Id++)P->Owned.AddUnique(Id);
 for(int I=0;I<384;I++)P->RollLoot(true);
 // The gauntlet's throwaway profile can try late-game builds without changing the campaign.
 for(int SchoolId=0;SchoolId<UFluxSave::SchoolCount;SchoolId++) P->AwardSpellXP(SchoolId,50000);
 for(int RollId=0;RollId<4*UFluxSave::SchoolCount;RollId++) P->RollTome(true);
 P->Alloy=4000;
 P->LoanRelics();
 P->PlateStock.Init(UndertowPlate::Need[8],UndertowPlate::Count);
 for(int Id:P->Owned)P->GunXP[Id]=FMath::Max(P->GunXP[Id],24000);
 Sector();Menu=true;Tree=true;Node=0;Cursor=0;
}
void AField::ReturnHome(){
 if(Proof.Active){Proof.Leave(*this);return;}
 if(Summit.Active())Summit.Abandon(*this);
 if(Dungeon.Active())Dungeon.Pause(*this);
 if(Lantern.Active()){Lantern.Travel=false;Store();}
 if(Estuary.Active()){Estuary.Request=false;Store();}
 if(Opera.Active()){Opera.Travel=false;Store();}
 if(Redoubt.Active()){Redoubt.Travel=false;Store();}
 if(Passage.Active()){Passage.Travel=false;Store();}
 if(Practice){P=Story;Story=nullptr;Practice=false;}
 Seed=P->CampaignSeed;Ready=false;Node=0;Cursor=0;Sector();
 if(!Test&&!Automation){
  GateEnabled=true;GatePage=0;GateMode=P->JourneyId;GateSlot=FMath::Max(0,P->ProfileSlot);
  Journey.StickReady=false;Journey.Notice.Reset();
 }
}
namespace {
 float ChallengeHealth(const FHostile& B,int32 Tier,bool IsWarden){
  const auto Rule=Tempest::Rules(Tier);
  return B.Principal()?(IsWarden?Rule.WardenHP:Rule.DistrictHP):Rule.MobHP;
 }
}
void AField::RetuneChallenge(int32 NewTier){
 if(Practice||NewTier<0||NewTier>=ChallengeTier)return;
 for(auto& B:Bots){
  const float Change=ChallengeHealth(B,NewTier,HasBoss)/ChallengeHealth(B,ChallengeTier,HasBoss);
  B.HP*=Change;B.Max*=Change;
 }
 ChallengeTier=NewTier;
}
void AField::Sector(){
 HighcourtArt::Reset(*this);
 FieldPosts.Clear();
 Outlands.Reset(*this);
 Lifeline.Reset(*this);
 WaterLinks={};
 GearStudio.End(*this);
 Arts.Reset();
 Calling.Reset(*this);
 Duets.Reset();
 GunTrack.Reset();
 Craft.Clear();
 Classes.EarnedId=INDEX_NONE;Classes.EarnedUntil=0;
 Waymarks={};Stride={};Blades.Reset(*this);BenchDesk=FBenchDesk{};KitBag=FKitBagMenu{};BenchFX={};
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
 DistrictProbe::Census(*this);
 DistrictProbe::FScope TraceRoom(DistrictProbe::Room,P?P->Wave:0);
#endif
 BossPact.Pennants.Release();
 BossPact.Prize.Release();
 BossPact={};
 Brands.Bind(*this,true);
 Aviary.Reset(*this);
 Redoubt.Clear();
 Lantern.Clear();
 Zenith.Reset();Vigil.Reset(*this);Rescue.Reset(*this);
 Skiff.Reset(*this);
 Spillway.Reset();
 if(auto* Frost=FluxWinter(GetWorld()))Frost->Restore();
 Foundry.Reset(*this);
 Prism.Reset(*this);
 Stitch.Reset();
 Patterns.Equip(*this,true);
 Builds.Reset(*this);
 Vault.Reset(*this);
 Quick.Reset();
 Soundings.Reset();
 Sluice.Reset();Roofline=FGalleryFlight{};
 Swarm.Reset(*this);
 Cabinet.Reset();Lighthouse.Begin(*this);Dossier.Reset();
 Weatherline.Reset();
 PetEscort.Reset(*this);
 Pets.Reset(*this);PetDesk={};TalentDesk={};
 Technique.Clear();
 Paths.Cancel();
 Ward.Shop.Leave(*this);
 Ward.Kit.Weave.Clear();
 Ward=FFluxArmor{};
 if(P&&!Practice&&!Proof.Active)Ward.Kit.Relay.Begin(VictoryMantles::Ledger(*P));
 Deck.Hide(*this,true);LodTimer=0;
 OutputCab.Active=false;OutputCab.ReceiptUntil=0;
 TrainingDesk=FTrainingDesk{};
 PadFeel.Page=PadFeel.ConfirmReset=PadFeel.Sprinting=false;
 Workshop.Reset();Courier.Reset(*this);FinalBounty=0;
 ChallengeTier=P->BeginTempest(Practice);
 RequestMenu=FSalvageScreen{};P->Requests.Begin(*P,Practice);
 P->Drill.Reset();
 Circuit.Reset();
 Pursuers={};CourtSeats={};
 Rehearsal={};
 for(auto& B:Bots){if(B.Pursuit.Kind)Thunder::Release(B);if(B.Beacon)TitanBeam::End(B);StormWarden::Silence(B);B.Actor->Destroy();}
 Bots.Reset();
 Insignia.Reset();VanguardSpent=false;
 Convoy={};
 Bonds.Open=false;
 LineOps.Reset(*this);Vector.Reset(*this);Kiln.Reset(*this);Glass.Reset(*this);Lode.Reset(*this);Brass.Reset();Aurora.Reset();Afterstorm.Reset();Atelier.Reset();Rituals.Reset();Squad.Reset();Meridian=FMeridian{};
 Magic.Reset(*this);
 RivetFX.Reset();
 TomeTime=SpellNoteTime=0;SpellAim=BlockTrigger=BindTrigger=false;
 ResetFX();
 SkySteps.Reset();
 Valises.Reset();
 Opening.Pressure.Clear();
 for(auto& Supply:Supplies)Supply.Actor->Destroy();
 Supplies.Reset(); Relay=0;KillChain=0;
 Dice.Initialize(int32(uint32(Seed)+uint32(P->Wave)*7919u));
 NextBoss=FluxRun::NextBoss(Seed,P->Wave);
 HasBoss=NextBoss==P->Wave;
 BossPending=!HasBoss;
 const bool OldRoster=P->CacheWave==P->Wave&&P->StormRosterWave!=P->Wave;
 if(!OldRoster)P->StormRosterWave=P->Wave;
 const bool Twelve=P->CacheWave==P->Wave&&P->DriftWave!=P->Wave;
 const bool Thirteen=P->CacheWave==P->Wave&&P->CarillonRosterWave!=P->Wave;
 const bool Fourteen=P->CacheWave==P->Wave&&P->RootwakeRosterWave!=P->Wave;
 if(P->CacheWave!=P->Wave)P->RootwakeRosterWave=P->Wave;
 if(P->CacheWave!=P->Wave)P->CarillonRosterWave=P->Wave;
 BossType=OldRoster?FluxRun::LegacyEncounter(Seed,P->Wave):Twelve?
  FluxRun::TempestEncounter(Seed,P->Wave):Thirteen?FluxRun::DriftEncounter(Seed,P->Wave):
  Fourteen?FluxRun::CarillonEncounter(Seed,P->Wave):FluxRun::Encounter(Seed,P->Wave);
 if(!Practice&&!Proof.Active&&P->JourneyId==0&&HasBoss){
  // A partially cleared map keeps the original shape, warden and cache mask.
  if(P->CacheWave!=P->Wave)P->SummitRosterWave=P->Wave;
  if(P->SummitRosterWave==P->Wave)BossType=FluxRun::FieldWarden(Seed,P->Wave);
 }
 Trek.Bind(*this);
 Loom.Reset(*this);
 Inlay.Reset(*this);
 Summit.Bind(*this);
 Dungeon.Bind(*this);
 Lantern.Bind(*this);
 Estuary.Bind(*this);
 Opera.Bind(*this);
 Passage.Bind(*this);
 Redoubt.Bind(*this);
 Vigil.Bind(*this);
 Aviary.Bind(*this);
 IsleRun.Bind(*this);

 if(Practice){
  static constexpr int List[]={25,26,30,23,24,5,6,11,12,13,14,21,22,31,32};
  static_assert(UE_ARRAY_COUNT(List)==FluxRun::BossCount);
  BossType=List[FMath::Max(0,P->BossKills-6)%FluxRun::BossCount];
 }
 if(Practice&&Vault.TrialType>=0&&!Proof.Active)BossType=Vault.TrialType;
 HideStyle();ForgeRow=-1;OpenTrigger=false;Energy=Turbo=OrbitTime=Rebound=Bind=ContractFlash=0;Drift=FVector2D::ZeroVector;
 // Show the same forecast before and after signing, including Reserve.
 // Scored and destination-specific visits retain their original rules.
 const bool Forecast=Trek.Mode(*this)&&P->Wave>=Driftbound::ForecastStart&&Driftbound::FreshAssignments(*P)&&
  !Vigil.Active&&!Summit.Active()&&!Dungeon.Active()&&!Lantern.Active()&&!Estuary.Active()&&
  !Opera.Active()&&!Passage.Active()&&!Redoubt.Active()&&!Aviary.Active();
 Contract=Forecast?Driftbound::Bounty(uint32(Seed),P->Wave):FRandomStream(Seed^P->Wave^14853).RandRange(0,4);
 Counted=Contract==0&&P->CacheWave==P->Wave?FPlatformMath::CountBits64(uint64(uint32(P->CacheMask))):0;
 Mobility.Reset(*this);AirStep=FWindstep{};CrewMenu.Reset();ActiveCrew=Crew::FCast{};
 HeroPage=Settings=Chart=false;Trails.Reset();PowerTime=HeroCD=LastCast=Slide=0;Stick=FVector2D::ZeroVector;
 SpellLight->SetIntensity(0);BadgeSwap();
 ArmoryDesk.Reset();LootSort=LootFilter=0;
 NoticeColor=FLinearColor(1,.52f,.1f);
 Anomaly=P->Wave>2&&!HasBoss&&!Dungeon.Active()&&!Lantern.Active()&&!Estuary.Active()&&!Opera.Active()&&!Passage.Active()&&!Redoubt.Active()?FRandomStream(Seed^P->Wave^54321).RandRange(1,P->Wave>=17?7:4):0;
 if(Forecast)Anomaly=Driftbound::Anomaly(uint32(Seed),P->Wave);
 GetCharacterMovement()->GravityScale=Anomaly==1?.6f:1;
 GetCharacterMovement()->JumpZVelocity=Anomaly==1?530:480;
 Storm=6;ToastTime=BossReportTime=0;
 if(Anomaly){Toast=FluxRun::Rule(Anomaly);ToastTime=3.8f;}
 Biome=FluxRun::Biome(Seed,P->Wave);
 LayoutSeed=Dice.GetCurrentSeed();
 LayoutSeed=Lifeline.Layout(*this,LayoutSeed);
 Outlands.Plan(*this);
 // An active sector owns the same plan and ordered cache candidates up to
 // the next transition. Missing stamps distinguish the three earlier selectors.
 const bool Pinned=P->CacheWave==P->Wave&&(Practice||P->JourneyId!=FluxJourney::Outlands);
 const bool Legacy=Pinned&&P->DistrictWave!=P->Wave;
 const bool Breakline=Pinned&&!Legacy&&P->HighlineWave!=P->Wave;
 const bool HighlineEra=Pinned&&!Legacy&&!Breakline&&P->DriftWave!=P->Wave;
 const bool DriftEra=Pinned&&!Legacy&&!Breakline&&!HighlineEra&&P->RelayfallWave!=P->Wave;
 const bool RelayEra=Pinned&&!Legacy&&!Breakline&&!HighlineEra&&!DriftEra&&P->UndertowWave!=P->Wave;
 const bool UndertowEra=Pinned&&!Legacy&&!Breakline&&!HighlineEra&&!DriftEra&&!RelayEra&&P->LongreachWave!=P->Wave;
 const bool LongreachEra=Pinned&&!Legacy&&!Breakline&&!HighlineEra&&!DriftEra&&!RelayEra&&!UndertowEra&&P->WhitecapWave!=P->Wave;
 // A negative fresh selector requests the 80-plan lineage. The physical
 // layout seed is never remapped, including across exact old reloads.
 const int MapCard=Lifeline.Card(*this,Outlands.Card(*this,Pinned&&P->RailheadWave!=P->Wave?-P->Wave:P->Wave));
 const bool RailEra=Pinned&&P->RailheadWave==P->Wave&&P->SkyvaultWave!=P->Wave;
 const bool SkyEra=Pinned&&P->SkyvaultWave==P->Wave&&P->CisternWave!=P->Wave;
 const bool CisternEra=Pinned&&P->CisternWave==P->Wave&&P->CanopyWave!=P->Wave;
 const bool CanopyEra=Pinned&&P->CanopyWave==P->Wave&&P->ZephyrWave!=P->Wave;
 const bool ZephyrEra=Pinned&&P->ZephyrWave==P->Wave&&P->CausewayWave!=P->Wave;
 const bool Regional=!Practice&&Wildcoast::Enabled(!Pinned,P->Wave,P->WildcoastWave);
 const bool Wide=!Practice&&Rainfront::Current(Pinned,P->Wave,P->RainfrontWave);
 if(!Pinned&&Wide)P->BreakshoreWave=P->RainfrontWave=P->Wave;
 const bool BreakshoreEra=Wide&&P->BreakshoreWave==P->Wave;
 if(!Pinned)P->WildcoastWave=P->CausewayWave=P->ZephyrWave=P->CanopyWave=P->CisternWave=P->SkyvaultWave=P->RailheadWave=P->WhitecapWave=P->LongreachWave=P->UndertowWave=P->RelayfallWave=P->DriftWave=P->HighlineWave=P->DistrictWave=P->Wave;
 District=FluxDistrictName(LayoutSeed,Legacy,Breakline,HighlineEra,DriftEra,RelayEra,UndertowEra,LongreachEra,MapCard,RailEra,SkyEra,CisternEra,CanopyEra,ZephyrEra,Wide,BreakshoreEra);
 BiomeLabel=FluxBiomeLabel(Biome,LayoutSeed,Legacy,Breakline,HighlineEra,DriftEra,RelayEra,UndertowEra,LongreachEra,MapCard,RailEra,SkyEra,CisternEra,CanopyEra,ZephyrEra,Wide,BreakshoreEra);
 const bool OwnsDistrict=!Practice&&(P->JourneyId==FluxJourney::Lifeline||P->JourneyId==FluxJourney::Outlands);
 const int32 EndZone=Aviary.Active()?5:(OwnsDistrict||Dungeon.Active()||Lantern.Active()||Estuary.Active()||Opera.Active()||Passage.Active()||Redoubt.Active())?-1:SummitPlan::Resolve(FSummit::Zone(*this),HasBoss?BossType:-1);
 if(EndZone>=0){District=FluxSummitName(EndZone%3);BiomeLabel=District;}
 if(Aviary.Active()){District=TEXT("Moon Court");BiomeLabel=TEXT("The Aviary");}
 if(Dungeon.Active()){
  District=VaultPlan::Name(Dungeon.Visit.Zone,Dungeon.Visit.Room);
  BiomeLabel=VaultPlan::Name(Dungeon.Visit.Zone);
 }
 if(Lantern.Active()){District=TEXT("The Last Signal");BiomeLabel=TEXT("Beacon Reach");}
 if(Estuary.Active()){District=TEXT("Hanging Estuary");BiomeLabel=TEXT("Walled gardens");}
 if(Opera.Active()){District=TEXT("The Flooded Theatre");BiomeLabel=TEXT("Pearl Quay");}
 if(Redoubt.Active()){District=Redoubt.Title();BiomeLabel=TEXT("Redoubt");}
 if(Passage.Active()){District=Passage.Name(Passage.Area);BiomeLabel=TEXT("Passages");}
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
 DistrictProbe::FScope TraceYard(DistrictProbe::Yard);
#endif
 if(Proof.Active)Proof.Build(*this);else BuildArena(GetWorld(),LayoutSeed,Biome,Legacy,Breakline,HighlineEra,DriftEra,RelayEra,UndertowEra,LongreachEra,MapCard,RailEra,SkyEra,CisternEra,EndZone,Dungeon.Venue(),Lantern.Active(),Estuary.Active(),Opera.Venue(),Passage.Venue(),Redoubt.Venue(),CanopyEra,ZephyrEra,Regional,IsleRun.Chart,Wide,BreakshoreEra);
 if(Regional&&!Proof.Active)if(const auto* Coast=Wildcoast::Find(GetWorld()))
  BiomeLabel=ANSI_TO_TCHAR(Wildcoast::Names[Coast->SitesPlan.Kind()]);
 if(IsleRun.Active()){
  District=ANSI_TO_TCHAR(BrassIsles::Area[IsleRun.Chart]);
  BiomeLabel=ANSI_TO_TCHAR(BrassIsles::Routes[IsleRun.Kind()]);
 }
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
 TraceYard.Finish();
#endif
 if(!Proof.Active)FluxAperture::Apply(GetWorld(),OutputCab.Applied.Lighting);

 FieldTick=BarrierPulse=BarrelSpeed=BarrelAngle=Heat=0;
 Bank=BankSpeed=StrafeTilt=Carry=ConfirmKill=ConfirmCrit=0;ConfirmQuit=false;
 LastImpact={};
 Age=Shield=Evade=DashCD=Echo=Cast=Swap=Shock=Roll=SinceHit=0;
 TemperReadyAt=0;
 Weapon->SetRelativeLocationAndRotation(FVector(38,16,-16),FRotator(0,-4,0));
 ReloadMag->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);ReloadMag->SetVisibility(true);
 Revived=Menu=Tree=false;Arc=0;FlashLight->SetIntensity(0);
 Nav.Init(GetWorld());
 Slip.Deploy(*this);
 if(!Proof.Active&&(Practice||P->JourneyId!=FluxJourney::Outlands)&&!Summit.Active()&&!Dungeon.Active()&&!Lantern.Active()&&!Estuary.Active()&&!Opera.Active()&&!Passage.Active()&&!Redoubt.Active()){
  if(!Aviary.Active()){
  Scatter();IndoorLoot();LineOps.Deploy(*this);
  if(P->BeaconWave==P->Wave)Courier.Offer(*this);
  SkySteps.Plan(*this);
  }
 }
 if(Contract==0&&P->BountyWave!=P->Wave){
  int Available=Counted;
  for(auto& Item:Supplies)if(Item.Type==4)Available++;
  if(Available<Enamel::Goal(0)){Contract=2;Counted=0;}
 }
 SetActorLocationAndRotation(FVector(0,0,98),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
 if(Controller) Controller->SetControlRotation(FRotator::ZeroRotator);
 GetCharacterMovement()->StopMovementImmediately();
 Opening={};
 AfterAction.Begin(*this);
 // Preserve the scripted timing of legacy replays. -FluxSiege exercises production pacing.
 Opening.Siege.Enabled=!Practice&&!Proof.Active&&(!Test||FParse::Param(FCommandLine::Get(),TEXT("FluxSiege")));
 FluxLife::Begin(*this);
 HP=P->MaxHP(); Left=8+2*FMath::Min(26,P->Wave); Spawn=Flow=Wait=Fire=Heal=Pulse=Hurt=Hit=0;
 PadFeel.PadZoom=false;Stick=FVector2D::ZeroVector;
 Dead=Clear=false; Aim=0; Eye->SetFieldOfView(94); Mags.Reset(); Equip(); Kick=0;
 if(HasBoss) Left=6+FMath::Min(P->Wave,10);
 if(Summit.Active()) Left=Summit.Support();
 TrailHunt.Reset(*this);
 Orders.Reset(*this);
 SupportLine.Reset(*this);
 Doorways.Reset(*this);
 Packs.Reset();
 Guideway.Reset();
 if(Lifeline.Begin(*this)){HighcourtArt::Prepare(*this,BossType);Swap=0;return;}
 if(Outlands.Begin(*this))return;
 if(Proof.Active){Proof.Arm(*this);return;}
 if(Aviary.Active()){Aviary.Deploy(*this);Swap=0;return;}
 if(!Summit.Active()&&!Dungeon.Active()&&!Lantern.Active()&&!Estuary.Active()&&!Opera.Active()&&!Passage.Active()&&!Redoubt.Active()){
  Soundings.Build(*this);
  Cabinet.Build(*this);
  Sluice.Build(*this);
  Roofline.Begin(*this);
  FieldPosts.Begin(*this);
 }else if(Summit.Active())Summit.Start(*this);
 if(HasBoss&&Trek.Mode(*this))Trek.Crown.Enter(*this);
 if(Vigil.Active&&!HasBoss)Vigil.Lead(*this);
 else if(Dungeon.Active())Dungeon.Start(*this);
 else if(Lantern.Active())Lantern.Start(*this);
 else if(Estuary.Active())Estuary.Start(*this);
 else if(Opera.Active())Opera.Start(*this);
 else if(Redoubt.Active())Redoubt.Start(*this);
 else if(Passage.Active())Passage.Start(*this);
 else if(FSwarmRun::Active(*this))Swarm.Begin(*this);
 else{
  if(Opening.Siege.Enabled&&!Summit.Active()&&!Vigil.Active){
   Opening.Siege.Begin(P->Wave);
   BossPending=true;
   if(HasBoss)Left=FOpeningRanks::Regulars(P->Wave);
  }
  AddBot(HasBoss&&!BossPending?BossType:0);
  Spawn=HasBoss&&!BossPending?2.5f:1.f;
  Opening.Begin(*this);
 }
 Swap=0;
 // Swarm and the campaign siege both have a delayed guardian even in
 // districts where the major-boss reward flag is off.
 if(BossPending)HighcourtArt::Prepare(*this,BossType);
 Opening.Pressure.Build(*this);
 UE_LOG(LogTemp,Display,TEXT("Flux sector %d active"),P->Wave);
}
void AField::WearFocus(){
 const int32 Slot=P&&P->RitualOwned(P->RitualSlot)?P->RitualSlot:INDEX_NONE;
 if(Slot!=BoundFocus){
  FocusMesh->ClearAllMeshSections();
  if(Slot!=INDEX_NONE)Shape(FocusMesh,FString::Printf(TEXT("focus%d"),Slot+1));
  BoundFocus=Slot;
 }
 FocusMesh->SetVisibility(BoundFocus!=INDEX_NONE&&Weapon->IsVisible()&&HandParts[FFluxHandRig::LeftSleeve]->IsVisible());
}
void AField::BadgeSwap(){
 static const TCHAR* Names[]={TEXT("vega"),TEXT("moss"),TEXT("lux"),TEXT("flint"),TEXT("nyx"),TEXT("sol"),TEXT("rook"),TEXT("iris"),TEXT("tern"),TEXT("briar"),TEXT("lyra"),TEXT("beryl"),TEXT("echo"),TEXT("ferris"),TEXT("kora"),TEXT("vale"),TEXT("juno"),TEXT("cairn"),TEXT("rill"),TEXT("orris"),TEXT("suri"),TEXT("kest"),TEXT("ziva"),TEXT("garr"),TEXT("ione"),TEXT("hexa"),TEXT("omar"),TEXT("seya"),TEXT("nox"),TEXT("tycho"),TEXT("oona"),TEXT("brax"),TEXT("tala"),TEXT("orin"),TEXT("vexa"),TEXT("ulix"),TEXT("zeno"),TEXT("amra"),TEXT("ivo"),TEXT("reko"),TEXT("opia"),TEXT("wren"),TEXT("neve"),TEXT("doro"),TEXT("suko"),TEXT("jada"),TEXT("voss"),TEXT("myra"),TEXT("aris"),TEXT("beck"),TEXT("ceto"),TEXT("dian"),TEXT("enzo"),TEXT("faye"),TEXT("goro"),TEXT("hali"),TEXT("ivar"),TEXT("lumi"),TEXT("pax"),TEXT("yara")};
 static_assert(UE_ARRAY_COUNT(Names)==Crew::Count);
 const int32 BadgeId=Crew::Valid(P->Hero)?P->Hero:0;
 Shape(Badge,Afterimage::Keel(BadgeId)?FString(OperatorModels::Key(BadgeId,19)):
   FString(Names[BadgeId])+(BadgeId<8?TEXT("_pin"):TEXT("")));
 Hands.Tint(BadgeId);GlassView.Badge(*this);
}
void AField::RefreshSkin(){
 const int32 Model=P->Gun().Model;
#if !UE_BUILD_SHIPPING
 ArsenalDraw::FMeasure MeasureDraw(Model);
#endif
 const FString Name(FFluxVectorRig::Asset(Model));
 const int32 Finish=Enamel::Index(P,P->Equipped);
 const bool Mechanical=Enamel::ServiceReady(Model);
 UMaterialInstanceDynamic* ServiceLamp=nullptr;
 Shape(Weapon,Name+TEXT("_frame"),Finish,nullptr,(Mechanical||Lodestar::Handles(Model)||Brassline::Handles(Model)||AuroraBook::Handles(Model)||Highwater::SharedRig(Model))?&ServiceLamp:nullptr);
 auto* ActionMesh=::Cast<UProceduralMeshComponent>(GetDefaultSubobjectByName(TEXT("Action")));
 if(ActionMesh){
  ActionMesh->ClearAllMeshSections();
  ActionMesh->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
  if(Model>=13||Enamel::HeroReady(Model)||Mechanical)Shape(ActionMesh,Name+TEXT("_action"),Finish);
 }
 ReloadMag->ClearAllMeshSections();
 if(Model!=1&&(Model!=2||Mechanical))Shape(ReloadMag,Name+TEXT("_mag"),Finish);
 if(Model==1&&!Gunplay::Classic()&&Enamel::HeroReady(1))Shape(ReloadMag,TEXT("courier_mag"),Finish);
#if !UE_BUILD_SHIPPING
 MeasureDraw.Receiver();
#endif
 VectorView.Bind(*this,Model,Finish,ActionMesh);
 KilnView.Bind(*this,Model,Finish,ActionMesh);
 GlassView.Bind(*this,Model,Finish,ActionMesh);
 Service.Bind(*this,Model,Finish,ActionMesh,ServiceLamp);
 LodeView.Bind(*this,Model,Finish,ActionMesh,ServiceLamp);
 BrassView.Bind(*this,Model,Finish,ActionMesh,ServiceLamp);
 AuroraView.Bind(*this,Model,Finish,ActionMesh,ServiceLamp);
 AfterstormView.Bind(*this,Model,Finish,ActionMesh,ServiceLamp);
#if !UE_BUILD_SHIPPING
 MeasureDraw.Rig();
#endif
 RivetFX.Bind(*this,Model,ActionMesh);
 Hardware.Equip(*this);
 Sights.Equip(*this,Model);
 AuroraView.Restore(*this);AfterstormView.Restore(*this);
 Hands.Bind(*this,Model);
}
void AField::Equip(){
 Quick.Equip(P->Equipped);
 Optic.Equip(P->Gun().Model);
 PadFeel.TriggerHeld=false;PadFeel.Track.Reset();PadFeel.Brake=0.;PadFeel.Assisted=false;
 Prism.Changed();
 Patterns.Equip(*this);
 Brands.Bind(*this);
 Inlay.Bind(*this);
 PadFeel.Sprinting=false;
 BarrelSpeed=BarrelAngle=Heat=0;Firing=false;LineOps.Equip(*this);Vector.Equip(*this);Kiln.Cancel();Glass.Equip(*this);Lode.Equip(*this);Brass.Equip(*this);Aurora.Equip(*this);Afterstorm.Equip(*this);
 RefreshSkin();
 Ammo=FMath::Min(P->Magazine(),Mags.Contains(P->Equipped)?Mags[P->Equipped]:P->Magazine()); Reload=0;
 ReloadMag->SetRelativeTransform(FTransform::Identity);
 ReloadMag->SetVisibility(Weapon->IsVisible());
 VectorView.Readout(*this);
 Swap=.38f;
 CosmeticStock.Clear();
 Kick=1;
}
void AField::HideStyle(){
 if(StyleView>=0){DisplayGun->SetVisibility(false);Weapon->SetVisibility(true,true);Hands.RestoreVisibility(*this);VectorView.RestoreVisibility(*this);KilnView.RestoreVisibility(*this);GlassView.Restore(*this);Service.Restore(*this);LodeView.Restore(*this);BrassView.Restore(*this);AuroraView.Restore(*this);AfterstormView.Restore(*this);Bench->SetIntensity(0);Eye->SetFieldOfView(94);}
 if(auto* Screen=::Cast<UStaticMeshComponent>(GetDefaultSubobjectByName(TEXT("StudioWall"))))Screen->SetVisibility(false);
 StyleView=-1;Hardware.Exit(*this);
}
namespace {
void PoseStudio(AField* Owner){
 auto* Model=Owner->DisplayGun.Get();
 const double Step=StudioProjection::Slope(Owner->Eye.Get(),Cast<APlayerController>(Owner->GetController()),80.);
 const double H=.79*640.*Step,V=.61*360.*Step;
 auto Bounds=Model->CalcBounds(FTransform::Identity);
 FRotator Pose(0,90+Owner->InspectYaw+6*FMath::Sin(Owner->Clock*.88f),Owner->VectorView.BenchTilt+7*FMath::Sin(Owner->Clock*.72f));
 const double Depth=23,Offset=Depth*Step*(.046*360./FMath::Tan(FMath::DegreesToRadians(40.)));
 double Scale=Depth*.69/FMath::Max(1.,Bounds.BoxExtent.X);
 for(int Corner=0;Corner<8;Corner++){
  FVector D=Pose.RotateVector(Bounds.BoxExtent*FVector(Corner&1?1:-1,Corner&2?1:-1,Corner&4?1:-1));
  Scale=FMath::Min3(Scale,Depth*H/FMath::Max(.01,FMath::Abs(D.Y)-D.X*H),(Depth*V-Offset)/FMath::Max(.01,FMath::Abs(D.Z)-D.X*V));
 }
 Model->SetRelativeScale3D(FVector(Scale));
 Model->SetRelativeLocationAndRotation(FVector(Depth,0,Offset)-Pose.RotateVector(Bounds.Origin*Scale),Pose);
}
}
void AField::DisplayStyle(int Id){
 VectorView.Preview(*this,P->Gun(Id).Model,StyleView,Id);
 Weapon->SetVisibility(false,true);FlashLight->SetIntensity(0);Eye->SetFieldOfView(80);
 if(auto* Screen=::Cast<UStaticMeshComponent>(GetDefaultSubobjectByName(TEXT("StudioWall"))))Screen->SetVisibility(true);
 PoseStudio(this);DisplayGun->SetVisibility(true);Bench->SetIntensity(310);Hardware.Inspect(*this,Id);
}
void AField::AddBot(int32 Override){
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
 DistrictProbe::FScope TraceSpawn(DistrictProbe::Spawn);
#endif
 const int32 PatrolOverride=Override;
 if(Override>=111&&Override<=113)Override=Caravan::Host(Override-110);
 if(Override>=101&&Override<=104)Override=Vanguard::Host(Override-100);
 FHostile B;
 const int32 Pick=Dice.RandRange(0,99);
 B.Pack.Natural=Breakaway::Natural(PatrolOverride,Swarm.Issuing,Swarm.District,Swarm.Clock.Surge,Swarm.Emitted);
 B.Type=Override>=0?Override:Pick<16?0:Pick<27?1:Pick<34?2:Pick<42?3:Pick<50?4:Pick<57?7:Pick<64?8:Pick<71?9:Pick<77?10:Pick<81?15:Pick<85?16:Pick<89?17:Pick<93?18:Pick<96?19:20;
 if(Override<0&&Anomaly==4&&Pick<21)B.Type=4;
 // Introduce specialists one at a time, cycling the featured role per sector.
 // The same roll schedules variants and an ordinary spawn, without advancing the layout RNG.
 if(Override<0&&P->Wave>=4&&Left>1){
  const int SpecialistType=Wildhunt::Prism+(P->Wave-4+Left/6)%3;
  const int Slot=P->Wave<9?9:6;
  if((Left-2)%Slot==0&&!Bots.ContainsByPredicate([SpecialistType](const FHostile& Other){return Other.Type==SpecialistType;})) B.Type=SpecialistType;
 }
 if(Swarm.Issuing)B.Type=Swarm.ActorType;
 static constexpr float Scales[]={1,.95f,1.22f,1,1,2,1.85f,1.1f,1,.98f,1,1.7f,1.8f,2,1.65f,1.24f,1.12f,.99f,1,1.07f,.9f,1.86f,2.05f,1.83f,2.18f,1.89f,1.83f,1,1,1,1.66f,1.f,1.f,1.f,1.f,1.f};
 static constexpr float BaseHP[]={80,62,185,54,74,1060,920,165,88,108,102,1100,1040,1250,980,202,129,93,94,116,72,1240,1310,1180,1500,1345,1215,Wildhunt::HP(27),Wildhunt::HP(28),Wildhunt::HP(29),1520,1710,1850,1880,2050,1825};
 static_assert(UE_ARRAY_COUNT(Scales)==SummitDuel::Last+1&&UE_ARRAY_COUNT(BaseHP)==SummitDuel::Last+1);
 B.Scale=Scales[B.Type];B.Armor=B.Type==24?1.f:0.f;
 B.Lift=B.Flying()?85:0;
 if(B.Boss()&&!HasBoss)B.Scale*=SummitDuel::Boss(B.Type)?.68f:.8f;
 B.HP=B.Max=BaseHP[B.Type]*(1+.088f*(P->Wave-1)+.055f*FMath::Max(0,P->Wave-15));
 if(B.Principal()){
  // Wardens retain their campaign and encounter-specific multipliers.
  if(!HasBoss)B.Max*=.48f;
  else B.Max*=1+FMath::Min(4.f,.045f*FMath::Max(0,P->Wave-15));
  if(HasBoss)B.Max*=Trek.Health();
  if(Summit.Active())B.Max*=Summit.Health();
  B.HP=B.Max;
  if(Ready&&HasBoss)FluxSound(GetWorld(),16);
 }
 if(Redoubt.Active())
  B.HP=B.Max=WatchPace::Enemy(Redoubt.PaceLevel,BaseHP[B.Type],B.Max);
 if(Override<0&&P->Wave>=4&&(Pick%9==P->Wave%9||(Anomaly==6&&Pick%4==1))){
  B.Variant=1+int((uint32(Seed)^uint32(P->Wave)*23u^uint32(Left))%3u);
  B.HP=B.Max=B.Max*1.27f;B.Scale*=1.09f;
 }
 if(Wildhunt::New(B.Type))B.Lift=Wildhunt::RestLift(B.Type)*B.Scale;
 if(ChallengeTier>0)B.HP=B.Max=B.Max*ChallengeHealth(B,ChallengeTier,HasBoss);
 B.Attack=B.Boss()?1.5f:Dice.FRandRange(.55f,1.5f);
 B.Phase=Dice.FRandRange(0.f,6.f);
 B.Pos=FVector(B.Boss()?1600:2300,0,0);
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
 DistrictProbe::FScope TraceArrange(DistrictProbe::Arrange,B.Type);
#endif
 if(!Opera.Active()&&!Passage.Active()&&!Estuary.Active()&&!Lantern.Active()&&!Redoubt.Active()&&(Bots.Num()||Age>0)){
  for(int32 I=0;I<16;I++){
   B.Pos=FluxSpawn(GetWorld(),Dice.RandRange(0,23));
   if(I<12){
    FVector Try=GetActorLocation()+FVector(Dice.FRandRange(1950.f,3800.f),0,0).RotateAngleAxis(Dice.FRandRange(0.f,360.f),FVector::UpVector);Try.Z=0;
    if(!Highline::Reserved(Nav.Spans,Try)&&Nav.Walkable(Try)&&FMath::Max(FMath::Abs(Try.X),FMath::Abs(Try.Y))<FluxWorldHalf-850)B.Pos=Try;
    else continue;
   }
   if(FVector::Dist2D(B.Pos,GetActorLocation())>1350) break;
  }
 }
 if(Lantern.Active())Lantern.Place(*this,B);
 if(Estuary.Active())Estuary.Place(*this,B);
 if(Opera.Active())Opera.Place(*this,B);
 if(Redoubt.Active())Redoubt.Place(*this,B);
 if(Passage.Active())Passage.Place(*this,B);
 B.Pos=Nav.OnFloor(B.Pos);
 if(Dungeon.Active())Dungeon.Place(*this,B);
 if(Swarm.Issuing)Swarm.Arrive(*this,B);
 else if(Override<0&&Doorways.Active)Doorways.Admit(*this,B);
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
 TraceArrange.Finish();
#endif
 B.Actor=GetWorld()->SpawnActor<AActor>();
 auto* R=NewObject<USceneComponent>(B.Actor); B.Actor->SetRootComponent(R); R->RegisterComponent();
 B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,180,0));
 B.Actor->SetActorScale3D(FVector(B.Scale));
 HighcourtArt::FHostBind HostBind(*this,B);
 if(Lifeline.Recruit(*this,B,BaseHP[B.Type])){
  // Extraction patrols own the entire enemy rig, including its combat role.
 }else if(IsleRun.Recruit(*this,B)){
  // A chart guardian inherits challenge, siege health and the boss pact.
 }else if(OpalCourt::Bind(*this,B,PatrolOverride)){
  // The two dancers own their own parts and already include challenge scaling.
 }else if(Vanguard::Attach(*this,B,PatrolOverride)){
  if(ChallengeTier>0)B.HP=B.Max=B.Max*ChallengeHealth(B,ChallengeTier,HasBoss);
 }else if(Caravan::Recruit(*this,B,PatrolOverride)){
  if(ChallengeTier>0)B.HP=B.Max=B.Max*ChallengeHealth(B,ChallengeTier,HasBoss);
 }else if(FoldedCourt::Recruit(*this,B,PatrolOverride)){
  // An ordinary seat keeps its original health curve and challenge scalar.
 }else if(ShellBeasts::Recruit(*this,B,PatrolOverride,BaseHP[B.Type])){
  // A regular reinforcement keeps the original challenge and sector scalar.
 }else if(ConvoyGiants::Recruit(*this,B,PatrolOverride,BaseHP[B.Type])){
  // Mid-wave field boss. Leave the Warden, final surge and boss latch intact.
 }else if(FluxLife::Recruit(*this,B,PatrolOverride,BaseHP[B.Type])){
  // Keep the encounter director's seat and XP intact. The rig owns the body and weapon.
 }else if(B.Type==TitanBeam::Type&&!FParse::Param(FCommandLine::Get(),TEXT("ClassicTitan")))TitanBeam::Bind(*this,B);
 else if(SummitDuel::Boss(B.Type))SummitCombat::Start(*this,B);
 else if(B.Type==Rootwake::Type)Rootwake::Bind(*this,B);
 else if(B.Type==Carillon::Type)Carillon::Bind(*this,B);
 else if(B.Type==DriftOrrery::Type)DriftOrrery::Bind(B);
 else if(Wildhunt::New(B.Type))WildhuntVisual::Bind(B);
 else if(!MaelVisual::Bind(*this,B)&&!SightlineVisual::Attach(*this,B)&&!Regalia::Bind(B))for(int32 I=0;I<(B.Type>=7?6:5);I++){
  auto* Part=NewObject<UProceduralMeshComponent>(B.Actor); Part->SetupAttachment(R);
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  if(I<4){B.Limb[I]=Part;Part->SetRelativeLocation(FVector(0,(I%2?1:-1)*(I<2?17:36),I<2?0:53));}
  static const TCHAR* Keys[]={TEXT("charger"),TEXT("ranged"),TEXT("tank"),TEXT("drone"),TEXT("assassin"),TEXT("titan"),TEXT("seraph"),TEXT("warden"),TEXT("hornet"),TEXT("reaper"),TEXT("medic"),TEXT("kraken"),TEXT("pharaoh"),TEXT("forge"),TEXT("oracle"),TEXT("bastion"),TEXT("scorpion"),TEXT("specter"),TEXT("sapper"),TEXT("monk"),TEXT("wasp"),TEXT("hydra"),TEXT("regent"),TEXT("eclipse"),TEXT("citadel"),TEXT("carapace"),TEXT("nimbus")};
  static_assert(UE_ARRAY_COUNT(Keys)==Wildhunt::Prism);
  StormWarden::Mount(B.Type,I,*Part);
  if(B.Type==23&&I==2)Part->SetRelativeScale3D(FVector(1,-1,1));
  if(I==5){B.Core=Part;Part->SetRelativeLocation(FVector(30,0,45));}
  Shape(Part,FString(Keys[B.Type])+(I==5?TEXT("_core"):I==4?TEXT("_body"):I<(B.Type==26?3:2)?TEXT("_leg"):TEXT("_arm")));
  Part->RegisterComponent();
 }
 FluxLife::Arrive(*this,B,PatrolOverride);
 Doorways.Arrived(*this,B);
 if(Opening.Siege.Enabled)B.HP=B.Max=FluxSiege::Health(B.Max,B.Principal());
 FluxStandards::Admit(*this,B,PatrolOverride);
 BossPact.Begin(*this,B);
 Highcourt::Deploy(*this,B);
 if(B.Mael)Maelstrom::Fit(*this,B,0.f);
 Bots.Add(B); Left--;
 TrailHunt.Track(*this);
}
void AField::Particle(FVector At,FVector V,FVector Size,float Life,bool Blue){
 if(Sparks.Num()>280)return;
 auto* M=Sprite(Blue?1:0,At,Size);
 M->SetWorldRotation(V.Rotation());
 Sparks.Add({M,V,Life});
}
void AField::Burst(FVector At,int32 Count,bool Blue){
 for(int32 I=0;I<Count;I++) Particle(At,FMath::VRand()*FMath::FRandRange(130.f,620.f),FVector(10,2,2),FMath::FRandRange(.08,.36),Blue);
}
void AField::Damage(int32 Index,float Amount,bool Crit,int32 SourceGun){
 if(Proof.Active&&!Proof.Exercise.Enabled&&Proof.Setup.Drill()&&
    (!Bots.IsValidIndex(Index)||Bots[Index].Pos.Z< -1400.))return;
 const bool DuetContact=Duets.Match(*this,Bots[Index]);
 const bool GunContact=GunTrack.Match(*this,Bots[Index]);
 const bool StationShot=FieldPosts.ContactTime>=0&&FieldPosts.Match(*this,Bots[Index]);
 const uint8 CapeTicket=Ward.Kit.Weave.Mark(*this,Bots[Index],Amount);
 Amount=Pets.Amplify(Bots[Index],Amount);
 if(Bots[Index].Diadem&&Bots[Index].Diadem->Run.Open())Amount*=1.25f;
 if(Bots[Index].Moon.Active){Aviary.Damage(*this,Bots[Index],Amount,Crit);return;}
 if(Bots[Index].Pursuit.Kind){
  if(!(Amount>0)||!FMath::IsFinite(Amount)||Bots[Index].HP<=0)return;
  if(Bots[Index].Pursuit.Broken>0)Amount*=1.35f;
 }else{
  // Apply the timed ward before the contract opening. A banked Encore
  // still contributes its full bonus against the matching Warden.
  if(BossPact.Main&&BossPact.Warden&&BossPact.Target.Get()==Bots[Index].Actor)
   Amount=BossPact.Guard.Absorb(Age,Bots[Index].HP,Bots[Index].Max,Amount);
  if(BossPact.Flank.Drive.Enabled&&BossPact.Target.Get()==Bots[Index].Actor)Amount=BossPact.Flank.Hit(*this,Amount,Bots[Index].Max);
  Trek.Contact(*this,Bots[Index],Amount,Crit);
 }
 if(Dungeon.Active())Dungeon.Damage(*this,Amount,Crit);
 if(Vigil.Active)Vigil.Hit(*this,Bots[Index],Amount,Crit);
 auto& B=Bots[Index];
 if(Lifeline.Active())Amount=Lifeline.Screen(*this,B,Amount,Crit);
 if(Swarm.Linked&&B.Boss())Amount=Swarm.Screen(*this,B,Amount);
 if(B.Variant==3&&!Crit&&B.Stun<=0)Amount*=.75f;if(!B.CrownFight&&B.Boss()&&HasBoss&&!B.Enraged&&P->Wave>=24&&B.HP>B.Max*.5f)Amount=FMath::Min(Amount,B.HP-B.Max*.5f);
 if(B.CrownFight){
  if(Summit.Pair.Active()&&Summit.Pair.Run.Bonus>0)Amount*=1.25f;
  Amount=SummitCombat::Limit(B,Amount);
  if(Summit.Pair.Active()){
   Amount=Summit.Pair.Hit(*this,B,Amount);
   if(Amount<=0)return;
  }
 }
 if(B.Court.GuardedBy.IsValid())Amount=FoldedCourt::Ward(*this,B,Amount,Crit);
 if(B.Shell)Amount=ShellBeasts::Hit(*this,B,Amount,Crit);
 if(B.Giant)Amount=ConvoyGiants::Hit(*this,B,Amount,Crit);
 if(B.Maneuver.Custom())Amount=FluxLife::Hit(*this,B,Amount,Crit);
 if(B.Maneuver.Standard||B.Maneuver.ShelteredUntil>Age)Amount=FluxStandards::Hit(*this,B,Amount,Crit);
 if(B.Island&&B.Exposure>0)Amount*=1.25f;
 const float BeforeContact=B.HP;
 if(Proof.Active&&Proof.Exercise.Enabled){
  // Match floating numbers, spell attribution and score to actual plate HP.
  Amount=Proof.Exercise.Damage(*this,Index,Amount,Crit,Proof.SpellContact);
  Proof.Exercise.LastLoss=Amount;
 }else B.HP-=Amount;
 if(B.Diadem)Highcourt::Strike(B,BeforeContact-B.HP,Crit);
 if(B.Boss()&&B.HP>0&&BeforeContact>B.HP)BreakshoreReads::Hurt(B,Age,BeforeContact-B.HP,Crit);
 if(StationShot)FieldPosts.Hit(*this,B,BeforeContact,Crit);
 if(B.Ambush){
  if(B.HP<=0)BreakshoreSignals::Drop(B); // wrecks can outlive their combat slot
  else if(Crit&&BeforeContact>B.HP)BreakshoreSignals::Critical(*this,B);
 }
 if(CapeTicket)Ward.Kit.Weave.Settle(*this,B,CapeTicket,BeforeContact-B.HP);
 if(DuetContact||Duets.Issuing)Duets.Receive(*this,B,BeforeContact,Amount,Crit,DuetContact);
 if(GunContact||GunTrack.Resolving)GunTrack.Receive(*this,B,BeforeContact,Amount,GunContact);
 if(Craft.Tagged>=0)Craft.Hurt(*this,B,BeforeContact,Amount);
 if(B.Island)IsleRun.Wound(*this,B,BeforeContact-FMath::Max(0.f,B.HP),Crit);
 Calling.Record(*this,B,FMath::Min(BeforeContact,Amount));
 if(B.CrownFight&&B.HP>0)SummitCombat::Change(*this,B);
 if(B.Chorus&&Amount>0)OpalCourt::Hurt(*this,B,Crit);
 if(B.Caravan.Kind&&Amount>0)Caravan::Wound(*this,B,Amount,Crit);
 if(B.Patrol.Kind&&Amount>0)Vanguard::Hurt(*this,B,Crit);
 if(Foundry.Heat.Work())Foundry.Hit(*this,B,Amount,Crit);
 if(Crit&&Amount>0)Motes.Emit(*this,AetherFX::ECue::Crit,B.Maneuver.Custom()?FluxLife::Lens(B):B.At(157));
 B.Flash=.13f; Hit=.14f;if(Crit)ConfirmCrit=.14f;if(B.HP<=0)ConfirmKill=.21f;
 // Pool pellets and short intervals into a continuous total over the right enemy.
 // An actor key survives remove-at-swap and distinguishes overlapping targets.
 FFloatText* Total=Numbers.FindByPredicate([&](const FFloatText& N){
  return N.Life>=.39f&&N.Recipient.Get()==B.Actor;
 });
 if(Total){Total->Amount+=Amount;Total->Crit|=Crit;Total->Life=.65f;Total->Pos=B.At(B.Maneuver.Custom()?FluxLife::RoomHeight(B)+9.f:213.f);}
 else if(Numbers.Num()<36)Numbers.Add({B.At(B.Maneuver.Custom()?FluxLife::RoomHeight(B)+9.f:213.f),Amount,.65f,Crit,B.Actor});
 if(Proof.Active){
  if(!Proof.Exercise.Enabled){
   Proof.Current.Hit(Amount,Proof.SpellContact);B.HP=B.Max;
   if(Proof.ClassLabActive()&&Amount>0)Proof.Plate(*this,Index,Amount,Crit);
   if(Proof.Setup.Drill()&&Amount>0)Proof.Mark(*this,Index,Crit);
  }
  ConfirmKill=0;
  // One acoustic confirmation per group of impacts. A crit can supersede a body hit.
  if(Age>=Proof.NextHitCue||(Crit&&!Proof.LastHitCritical)){
   FluxWorldSound(GetWorld(),Crit?62:63,B.At(Crit?158:104),Crit?.72f:.75f,6800.f);
   Proof.NextHitCue=Age+(Crit?.115f:.08f);Proof.LastHitCritical=Crit;
  }
  return;
 }
 if(B.Pursuit.Kind){
  if(B.HP<=0)Pursuers.Down(*this,Index);
  else if(Crit&&Pursuers.Focus<=0){
   Pursuers.Focus=.15f;B.Pursuit.Hit=1;
   FluxWorldSound(GetWorld(),B.Pursuit.Kind==1?832:842,B.At(146),.32f,4200);
  }
  return;
 }
 if(B.Principal()){
  if(B.HP>0&&Amount>0)BossPact.Hit(*this,B,Crit);
  else if(B.HP<=0)BossPact.Knockout(*this,B);
 }
 if(B.Boss() && !B.Enraged && B.HP>0 && B.HP<=B.Max*.5f)Overload(B);
 if(B.HP>0){ImpactRig::React(*this,B,Amount,Crit);FluxSound(GetWorld(),7); return;}
 if(B.Patrol.Kind){
  Insignia.Credit(*this,B.Patrol.Kind,B.Patrol.Breaks);
  Vanguard::Down(*this,B);
 }
 if(B.Court.Kind)FoldedCourt::Down(*this,B);
 Calling.Down(*this,B);
 Orders.Down(*this,B);
 const int32 TrailTags=TrailHunt.Evaluate(*this,B,Crit);
 if(Crit)AdvanceContract(1);
 const auto GiveMastery=[&](int32 Points){
  TGuardValue<int32> CreditTo(P->Equipped,SourceGun==INDEX_NONE?P->Equipped:SourceGun);
  P->AwardMastery(Points);
 };
 if(Crit&&Anomaly==5)GiveMastery(40);
 if(B.Variant&&Anomaly==6)P->GrantAlloy(12);
 if(B.Stun>0&&Anomaly==7){
  for(auto& Other:Bots){
   if(&Other==&B||Other.Boss()||FVector::DistSquared2D(Other.Pos,B.Pos)>520.*520.)continue;
   if(GetWorld()->LineTraceTestByChannel(B.At(91),Other.At(91),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
   Other.Stun=FMath::Max(Other.Stun,1.25f);Other.Wind=Other.Dash=0;
   TraceLight(B.At(101),Other.At(101),1,5,.16f);
  }
  Flare(B.Pos+FVector(0,0,12),FLinearColor(.04f,.9f,2),115,.3f,1,10,true);
 }
 if(B.Stun>0)AdvanceContract(4);
 if(Dungeon.Active())Dungeon.Down(*this,B);
 if(Lantern.Active())Lantern.Down(*this,B);
 if(Estuary.Active())Estuary.Down(*this,B);
 if(Opera.Active())Opera.Down(*this,B);
 if(Redoubt.Active())Redoubt.Down(*this,B);
 if(Passage.Active())Passage.Down(*this,B);
 if(Vigil.Active)Vigil.Down(*this,B,Crit);
 Lifeline.Down(*this,B);
 Rescue.Down(*this,B);
 AdvanceContract(3);
 if(P->Hero==3)HeroCD-=Crew::Rank(P,5);
 if(B.Variant){P->GrantAlloy(4);Burst(B.At(140),12,true);}
 Flare(B.At(112),B.Boss()?FLinearColor(2,.5f,3):FLinearColor(3,.51f,.12f),B.Boss()?495:182,.35f,0,1.8f);
 Burst(B.At(110),B.Boss()?50:15);
 if(B.Boss()){
  const int Need=Contract==3&&P->BountyWave!=P->Wave?FMath::Max(3,Enamel::Goal(3)-Counted):3;
  Left=FMath::Min(Left,Need);Spawn=.3f;
  if(Dungeon.Active()||Lantern.Active()||Estuary.Active()||Opera.Active()||Passage.Active()||Redoubt.Active())Left=0;
  else if(Summit.Active())Summit.Down(*this,B.Type);
  else if(Practice){P->BossKills++;Message(TEXT("WARDEN DOWN   /   GAUNTLET"),13);}
  else if(!HasBoss)Message(TEXT("DISTRICT BOSS DOWN"),16);
  else if(P->LastRewardedBossWave!=P->Wave){
   P->LastRewardedBossWave=P->Wave;P->BossKills++;P->Shards++;
   if(P->BossKills<=6){
    if(!P->RelicChosen&&P->Relic!=P->BossKills){P->Relic=P->BossKills;Vault.Switch();}
    Message(FString(TEXT("WARDEN RELIC   /   "))+FFluxRelics::Name(P->BossKills),13);
   }else{GiveMastery(120);Message(TEXT("WARDEN DOWN   /   +120 MASTERY"),13);}
  }else Message(TEXT("WARDEN DOWN"),8);
  if(!Opera.Active()&&!Passage.Active()&&!Estuary.Active()&&!Lantern.Active()&&!Redoubt.Active()){BossReport=Toast;BossReportTime=3.6f;}
 }
 StormWarden::Silence(B);
 const bool OrdinaryReward=!B.Patrol.Kind&&!B.Caravan.Kind&&!B.Court.Kind;
 const int DrillOwner=B.DrillTag.Read(P->Equipped,Age);
 const auto Carrier=B.Caravan;
 const int MaskKind=B.Court.Kind,MaskBreaks=B.Court.Breaks;
 const int32 HuntType=B.Type;
 // A lens break counts in place of a severed coil on the Glass Hart.
 // One mark for a break, two for interrupting at least two phases.
 const int Severed=B.Island?IsleRun.Breaks:B.Surge.Severs;
 const int Interrupted=B.Island?int(IsleRun.Breaks>=2):B.Surge.Interrupts;
 bool Boss=B.Boss();FVector LootAt=B.At(85);
 const bool Officer=FluxStandards::Down(*this,B);
 const bool WingPart=Glasswing::BonusPart(*this,B);
 if(!Practice&&!Proof.Active&&Ready&&!Dead&&HP>0&&!Clear){
  const int32 ActiveCalling=P->Calling();
  const bool Elite=Officer||B.Variant!=0||FluxLife::Machine(B.Maneuver.Kind)||B.Giant||B.Shell||B.Patrol.Kind||B.Court.Kind||B.Caravan.Kind;
  const int32 Earned=FluxMastery::Reward(Boss,Elite,P->Vocation.PoweredId==ActiveCalling);
  if(P->Vocation.Gain(ActiveCalling,Earned))Classes.Promotion(*this);
 }
 if(B.Type==DriftOrrery::Type){DriftOrrery::Release(B);Meridian.Cancel();}
 if(Wildhunt::New(B.Type))WildhuntVisual::Release(B);
 if(Squad.Panel.Owner.Get()==B.Actor||Squad.Panel.Ward.Get()==B.Actor)Squad.Panel.Life=0;
 if(B.Maneuver.Custom())FluxLife::Scatter(*this,B);
 if(B.Shell)ShellBeasts::Death(*this,B);
 if(B.Giant)ConvoyGiants::Down(*this,B);
 if(B.Chimes)Carillon::Death(*this,B);
 if(B.Mael)Maelstrom::Death(*this,B);
 if(B.Beacon)TitanBeam::Death(*this,B);
 if(B.Diadem){
  Highcourt::Death(*this,B);
  Highcourt::Award(*this,B,P->EliteRewardWave!=P->Wave);
 }
 if(B.CrownFight)SummitCombat::Death(*this,B);
 if(B.Bloom)Rootwake::Death(*this,B);
 Wrecks.Add({B.Actor,B.Actor->GetActorLocation(),0,B.Chimes,B.Bloom,ImpactRig::Capture(*this,B,Crit)}); Bots.RemoveAtSwap(Index);
 int32 Old=P->Level,Drop=INDEX_NONE;
 { // Trigger-pull weapon receives mastery even if its owner swapped before impact.
  TGuardValue<int32> Source(P->Equipped,SourceGun==INDEX_NONE?P->Equipped:SourceGun);
  Drop=P->Kill(Blades.Applying);
  Pets.Credit(*this,Boss);
  Waymarks.Earn(*this,Old,Boss);
 }
 if(P->Plate==UndertowPlate::Cinder)Ward.Cue(*this,UndertowPlate::EEvent::Takedown);
 SavePending=true;
 const bool FirstBoss=Boss&&!Summit.Active()&&!Dungeon.Active()&&!Lantern.Active()&&!Estuary.Active()&&!Opera.Active()&&!Passage.Active()&&!Redoubt.Active()&&(Practice||P->EliteRewardWave!=P->Wave);
 Blades.Credit(*this,FirstBoss);
 BenchFX.Credit(*this,FirstBoss,Officer||WingPart);
 Ward.Kit.Credit(*this,FirstBoss||Officer);
 const int32 PactGrade=FirstBoss&&!Practice?BossPact.Reward(*this,SourceGun):0;
 if(FirstBoss&&!Practice)Vault.Reward(*this,HuntType,Severed,Interrupted);
 if(FirstBoss&&!Practice)Prism.Reward(*this);
 if(FirstBoss&&!Practice)Pets.Medal(*this);
 if(FirstBoss)P->EliteRewardWave=P->Wave;
 Vault.OnKill(*this);
 if(OrdinaryReward)Dossier.Defeat(*this,HuntType);
 GrantTome(LootAt,FirstBoss);
 if(!Practice)Rituals.Credit(*this,HuntType,FirstBoss,LootAt);
 Bonds.Credit(*this,HuntType,FirstBoss,LootAt);
 if(!Practice&&!Proof.Active&&Ready&&!Dead&&HP>0&&!Clear&&(!Boss||FirstBoss)){
  const int PrizeId=P->BrassDown(DrillOwner,true,Age);
  if(PrizeId>=0&&P->BrassStatus==1){
   const FVector BeaconAt=LootAt+FVector(0,0,122);
   Flare(BeaconAt,P->LootColor(PrizeId)*2,100,.75f,2,2.1f);
   Mint.Print(*this,BeaconAt,PrizeId,1.4f);
  }
 }
 if(P->Rank(13)&&P->Spec==0&&++KillChain>=3){FillMag();KillChain=0;}
 if(P->Spec==1&&P->Rank(14))DashCD=0;
 auto S=P->Skills();
 if(P->Hero==1)S.Life+=.015f*Crew::Rank(P,3);
 if(P->Hero==2)HeroCD-=.6f*Crew::Rank(P,4);
 if(Anomaly==3)S.Recovery*=2;
 if(Anomaly==4)S.Life+=.04f;
 Heal=FMath::Max(0.f,Heal-S.Recovery); Pulse=FMath::Max(InNova?FMath::Clamp(Pulse,0.f,1.5f):0.f,Pulse-S.Recovery);
 const bool BloodPayout=Vault.ClassicBlood(*this);
 HP=FMath::Min(P->MaxHP(),HP+P->MaxHP()*(S.Life+(BloodPayout?P->RelicLaw().Amount:0)));
 Ammo=FMath::Min(P->Magazine(),Ammo+S.Rounds);Mags.Add(P->Equipped,Ammo);
 if(BloodPayout && Reload>0) Reload=FMath::Max(.01f,Reload-P->RelicLaw().Span);
 if(Boss){
  if(Drop>=0)Prize(Drop,LootAt+FVector(0,0,74));
  if(FirstBoss){
   const int32 OwnedBefore=P->Owned.Num();
   const int32 Bonus=P->RollLoot(true,VaultTrail::ESource::Warden,PactGrade);
   if(Bonus>=0){
    // Capture this item before the extra chapter roll overwrites the banner.
    if(BossPact.Paid&&BossPact.Warden)
     BossPact.DropLine=FString::Printf(TEXT("%s    /    %s    /    %s"),P->Owned.Num()>OwnedBefore?TEXT("NEW"):TEXT("MATCH"),
      P->RarityName(Bonus),P->Gun(Bonus).Name);
    Prize(Bonus,LootAt);
   }
  }
  return;
 }
 if(Drop>=0)Prize(Drop,LootAt);
 else if(Old!=P->Level) Message(FString::Printf(TEXT("OPERATOR   /   LEVEL %d"),P->Level),13);
 else FluxSound(GetWorld(),8);
 if(!Practice&&!Proof.Active&&Ready&&P->PlateStock.Num()==UndertowPlate::Count){
  const int Part=FieldSalvage::Deposit(P->PlateStock.GetData(),P->Kills,P->CampaignSeed,P->PlateOrder);
  if(Part>=0){
   const FString Find=FString::Printf(TEXT("ARMOR   /   %s   +1   (%d/40)"),FFluxArmor::Name(Part),P->PlateStock[Part]);
   if((Drop>=0||Old!=P->Level)&&ToastTime>0)Cabinet.DropLine=Find;
   else Message(Find,13);
   Flare(LootAt+FVector(0,0,92),FFluxArmor::Tint(Part)*2.f,155,.65f,1,2.2f,true);
  }else if(Part==FieldSalvage::Overflow){
   P->GrantAlloy(8);
   if(Drop<0&&Old==P->Level)Message(TEXT("ARMOR SALVAGE   /   +8 ALLOY"),13);
  }
 }
 TrailHunt.Finish(*this,TrailTags,SourceGun,LootAt);
 if(MaskKind&&MaskBreaks>0)FieldPrizes::Mask(*this,MaskKind,MaskBreaks,LootAt);
 if(Carrier.Earned){
  const FString Receipt=Caravan::Claim(*this,Carrier);
  if(!Receipt.IsEmpty()){
   if(Drop>=0&&ToastTime>0&&BossReportTime<=0){Cabinet.DropLine=Receipt;ToastTime=FMath::Max(ToastTime,3.5f);}
   else Message(Receipt,-1);
  }
 }
}
void AField::Shoot(){
 Tideplate::Flash(*this);
 GunTrack.Trigger(*this);
 if(Highwater::SharedRig(P->Gun().Model)){Afterstorm.Shoot(*this);return;}
 if(AuroraBook::Handles(P->Gun().Model)){Aurora.Shoot(*this);return;}
 if(Brassline::Handles(P->Gun().Model)){Brass.Shoot(*this);return;}
 if(Lodestar::Handles(P->Gun().Model)){Lode.Shoot(*this);return;}
 if(Nightglass::Handles(P->Gun().Model)){Glass.Shoot(*this);return;}
 Prism.Launch(*this);
 if(Proof.Active){Proof.Start(*this);Proof.Current.Round();}
 bool RecordedContact=false;
 auto& G=P->Gun(); auto S=P->Skills(); FFluxShotCredit Credit;bool Proc=false;const float Cadence=P->IntervalFor(P->Equipped)*(G.Model==21?1.12f-.37f*Heat:1.f)*(P->Hero==0&&PowerTime>0?ActiveCrew.ShotInterval:1.f);
 const bool KilnGun=KilnFire::Handles(G.Model);
 const float Delay=KilnGun?Kiln.Begin(*this,Cadence):LineOps.BeginShot(*this,G.Model,Cadence);
 Fire=Delay+FMath::Clamp(Fire,-.04f,0.f);
 if(!KilnGun)Kick=G.Model==24?.18f:1.f;
 Ammo--;Mags.Add(P->Equipped,Ammo);
 RivetFX.Press(G.Model,Delay);
 const int ShotAmmo=Ammo;float Pressure=1000.f;
 static const int Reports[]={0,1,2,3,4,5,6,5,2,15,3,4,15,15,2,4,3,15,15,2,5,3,22,23,24,25,38,39,40,41};
 if(!KilnGun&&G.Model!=24)BenchFX.Report(*this,Reports[G.Model]);
 FVector Origin=Eye->GetComponentLocation();
 float Lengths[]={61,24,72,68,42,90,65,36,59,88,76,46,65,94,64,41,79,71,74,68,98,82,52,63,80,88,66,67,64,58};
 static_assert(UE_ARRAY_COUNT(Lengths)==30&&UE_ARRAY_COUNT(Reports)==30);
 FVector Tip(KilnGun?0.:Lengths[G.Model],0,G.Model==18?2.:G.Model==19?4.9:2.5);
 if(Service.Active()){Tip.X=Service.Tip();Service.Shot(*this,Delay);}
 if(G.Model==21)Tip=FVector(Lengths[21],0,5.1).RotateAngleAxis(BarrelAngle,FVector::ForwardVector);
 FVector Muzzle=KilnGun?Kiln.TipAt:Outlands.FlashSocket(*this,Weapon->GetComponentTransform().TransformPosition(Tip));
 if(!KilnGun){
  if(G.Model>=26)Vector.Report(*this,Muzzle,Cadence);
  else GunFX(Muzzle,GetControlRotation().Vector(),G.Model);
 }
 for(int32 J=0;J<G.Pellets;J++){
  const float ShotCone=FMath::DegreesToRadians(P->SpreadFor(P->Equipped)*Prism.Spread()*(1-.68f*Aim)*(G.Model==27&&Aim>=.7f?.45f:1.f));
  FVector Dir=G.Model==KilnFire::Cleaver?Kiln.Pellet(*this,J,P->SpreadFor(P->Equipped)*Prism.Spread()):
    Proof.Active?Proof.Spread.VRandCone(GetControlRotation().Vector(),ShotCone):FMath::VRandCone(GetControlRotation().Vector(),ShotCone);
  if(G.Model==KilnFire::Pitch){Kiln.Launch(*this,Origin,Dir,Muzzle);return;}
  if(G.Model==23){LineOps.Launch(*this,Origin,Dir,Muzzle);return;}
  if(G.Model==26||G.Model==29){Vector.Launch(*this,Origin,Dir,Muzzle);return;}
  FHitResult Wall;
  float Range=12000;
  if(GetWorld()->LineTraceSingleByChannel(Wall,Origin,Origin+Dir*Range,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))) Range=Wall.Distance;
  const float PanelAt=Squad.PanelHit(Origin,Dir,Range);
  const float WallRange=PanelAt>=0?PanelAt:Range;
  int32 Best=-1,BodySlot=-1; bool Crit=false;
  for(int32 I=0;I<Bots.Num();I++){
   auto& B=Bots[I];
   if(B.Maneuver.Custom()){
    const auto Contact=FluxWeakspot::Trace(*this,B,Origin,Dir,Range);
    if(Contact.Slot>=0){
     Range=float(Contact.Travel);Best=I;Crit=Contact.Critical;BodySlot=Contact.Slot;
    }
    continue;
   }
   for(int32 L=0;L<Wildhunt::SampleCount(B);L++){
    const auto Body=Wildhunt::Sample(B,L);
    FVector Delta=Body.Center-Origin;
    float T=Delta|Dir;
    if(T>0 && T<Range && (Delta-T*Dir).Size()<Body.Radius){
     Range=T;Best=I;Crit=Body.Critical;BodySlot=L;
    }
   }
  }
  int32 Object=-1;
  for(int32 I=0;I<Supplies.Num();I++){
   auto& Supply=Supplies[I];if(Supply.Type>=3)continue;
   FVector Center=Supply.Pos+FVector(0,0,Supply.Height());
   float T=(Center-Origin)|Dir;
   if(T>0&&T<Range){
    FVector Miss=Origin+Dir*T-Center;
    if(Miss.Size2D()<48&&FMath::Abs(Miss.Z)<Supply.Height()){Range=T;Object=I;Best=-1;}
   }
  }
  const bool Shielded=PanelAt>=0 && PanelAt<=Range;
  if(Shielded){
   Range=PanelAt;Best=Object=INDEX_NONE;
   PanelImpact(Origin+Dir*Range,P->Damage()*(Relay>0?1.35f:1.f)*(KilnGun?Kiln.Boost(G.Model):Vector.Instant(*this)));
  }else if(Object>=0)Trigger(Object);
  FVector End=Origin+Dir*Range;
  float IonScale=1.f;
  if(G.Model==24){
   IonScale=LineOps.Link(*this,Best>=0?Bots[Best].Actor:nullptr);
   LineOps.Beam(*this,Muzzle,End,Best>=0);
  }else if(G.Model==28){
   const float Peak=Vector.LastCharge;
   TraceLight(Muzzle,End,1,1.6f+2.f*Peak,.079f);
   if(Peak==1){
    const FVector Side=Eye->GetRightVector(),Up=Eye->GetUpVector();
    FVector Before=Muzzle;
    for(int L=1;L<=12;L++){
     const double U=L/12.;
     const FVector V=FMath::Lerp(Muzzle,End,U)+(Side*FMath::Cos(U*15)+Up*FMath::Sin(U*15))*FMath::Sin(U*PI)*16;
     TraceLight(Before,V,3,2.8f,.135f);Before=V;
    }
   }
  }else if(KilnGun){
   Kiln.Trace(*this,Muzzle,End,J);
  }else if(!J&&G.Model!=25){
   FVector D=End-Muzzle;
   Particle(Muzzle+D*.5,D.GetSafeNormal(),FVector(D.Size(),.85,.85),.072f,G.Model==9||G.Model==12||G.Model==13||G.Model==17||G.Model==18||G.Model==20);
  }
  if(Best>=0){
   auto& Bot=Bots[Best];
   if(!Bot.Maneuver.Custom()&&!Bot.Pursuit.Kind&&Bot.Core&&Bot.Sight.Tier==INDEX_NONE){
    FVector D=Bot.Core->GetComponentLocation()-Origin;
    if((D-Dir*(D|Dir)).Size()<(Bot.Boss()?18:12)*Bot.Scale)Crit=true;
   }
   if(KilnGun){
    Kiln.Contact(*this,Bot.Actor,!RecordedContact);
    IonScale=Kiln.Boost(G.Model);
   }
   const bool WeaponTechnique=(G.Model==27&&Aim>=.7f)||(G.Model==28&&Vector.LastCharge==1.f)||(KilnGun&&Kiln.Technique);
   Credit.Incoming=Dir;Credit.BodySlot=BodySlot;
   const float Mult=Credit.Multiplier(*this,Bot,P->Equipped,Crit,Aim,Range,ShotAmmo,S,nullptr,WeaponTechnique);
   if(Proof.Active&&!RecordedContact)Proof.Current.Contact(Crit);
   RecordedContact=true;
   if(G.Model==27||G.Model==28){
    ++Vector.Hits[G.Model-26];IonScale=Vector.Instant(*this);
    if(WeaponTechnique)Vector.Success(G.Model);
   }
   const bool Chain=P->Relic==2 && ++Arc%4==0;
   const int ChainRank=Chain?P->RelicRank(2):0;
   FVector From=FluxWeakspot::Center(Bot,120);
   if(G.Model==25)LineOps.Cable(*this,Bot,Muzzle);
   if(G.Model==22)++LineOps.Hits[0];
   Damage(Best,P->Damage()*Mult*(Relay>0?1.35f:1.f)*IonScale,Crit);
   if(G.Model==19)Pressure=FMath::Min(Pressure,Range);
   if(!Proc&&(G.Model==18||G.Model==20)){Proc=true;EclipseWeapon(G.Model,Origin,Dir,Range,WallRange,From);}
   if(Chain)FFluxShotCredit::Chain(*this,From,P->Equipped,P->Damage(),ChainRank);
  }
  if(G.Model==25&&Best<0)TraceLight(Muzzle,End,5,1.64f,.076f);
  if(!Shielded&&Range<12000){if(J==0&&Best<0&&Object<0)ImpactFX(End,Wall.ImpactNormal,G.Model);else Burst(End,2);}
 }
 if(Pressure<1000)EclipseWeapon(19,Origin,GetControlRotation().Vector(),Pressure,Pressure,Origin);
}

void AField::Tick(float Dt){
#if !UE_BUILD_SHIPPING
 // Fixed time step replays can otherwise submit frames as fast as the CPU
 // allows. Keep repeated offscreen tests at a bounded wall-clock rate.
 if(Test&&TrialMode){
  static const int Limit=[](){
   int FPS=0;
   return FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&!FParse::Param(FCommandLine::Get(),TEXT("NullRHI"))&&
    FParse::Value(FCommandLine::Get(),TEXT("FluxPace="),FPS)?FMath::Clamp(FPS,10,240):0;
  }();
  if(Limit>0){
   static double LastReplayFrame=0;
   const double Remaining=1./Limit-(FPlatformTime::Seconds()-LastReplayFrame);
   if(Remaining>.0001)FPlatformProcess::SleepNoStats(float(Remaining));
   LastReplayFrame=FPlatformTime::Seconds();
  }
 }
#endif
 BladeView.RestoreWeapon(*this);
 ArsenalDraw::Tick(*this,Dt);
 const double RehearsalStart=FPlatformTime::Seconds();
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
 DistrictProbe::Frame(*this);
 DistrictProbe::FScope TraceGame(DistrictProbe::Game);
#endif
 Super::Tick(Dt);
 if(PendingCourtHost!=INDEX_NONE&&Ready&&!GateEnabled&&Wait<=0.f&&!Clear&&!Dead)
  HighcourtArt::Start(*this);
 Tideplate::Sync(*this,LastTideLight);
 auto* PC=::Cast<APlayerController>(Controller);
 if(PC&&OutputCab.Viewport.Applied)OutputCab.ResizeIfNeeded(*this,*PC);
#if !UE_BUILD_SHIPPING
 if(PadDiagnostic::Selected()){PadDiagnostic::Sample(*this,PC);return;}
#endif
 ON_SCOPE_EXIT { if(PC&&P)Outlands.Frame(*this,*PC,Dt); };
 ON_SCOPE_EXIT { if(PC)Rehearsal.Tick(*this,Dt,RehearsalStart); };
 ON_SCOPE_EXIT {
  if(P&&PC)BenchFX.Tick(*this,Dt);
  if(P&&PC)BladeView.Tick(*this,Dt,Blades.Id,Blades.Playback,Blades.Combo,Blades.Heavy,
    Blades.Active()&&!Menu&&Ready&&!Dead&&!Clear&&Wait<=0&&!Proof.Console);
 };
 ON_SCOPE_EXIT { PetEscort.Tick(*this,Dt); Weatherline.Tick(*this); Mint.Refresh(*this); };
 ON_SCOPE_EXIT { Duets.Display(*this); };
 ON_SCOPE_EXIT { if(SkySteps.Lesson)SkySteps.Score(*this); };
 ON_SCOPE_EXIT { Magic.Evolution.Post(*this); };
 ON_SCOPE_EXIT { Magic.Verses.Post(*this); };
 ON_SCOPE_EXIT { Ward.Kit.Weave.Display(*this); };
 const auto LegacyTickStart=Age;
 ON_SCOPE_EXIT { GunTrack.Tick(*this,Age>LegacyTickStart?Dt:0.f); GunTrack.Post(*this); };
 ON_SCOPE_EXIT { Craft.Update(*this,Age>LegacyTickStart?Dt:0.f); };
 if(!PC||!P) return;
 Motes.Tick(*this,Dt);
 Magic.ArcShow.Suspend(Menu||Dead||Clear||Wait>0);
 if(Menu||Dead||Clear||Wait>0||!Ready)Hands.Shuttle.Hide();
 if(Menu||Dead||Clear||Wait>0||!Ready)
 {
  Magic.PauseGarden();
  Tally.Suspend();
  RivetFX.Reset();
  Slip.Suspend(*this);AirStep.Suspend();
  if(auto* Suspended=FluxSkyvault(GetWorld());Suspended&&Suspended->Flying())
  {
   Suspended->Lift.Stop();Suspended->Lock=.32f;Suspended->Link=0;++Suspended->Cancels;
  }
 }
 Dt=FMath::Min(Dt,.05f);
 Valises.Step(*this,Dt);
 SkySteps.Tick(*this,Dt);
 float Before=Clock; Clock+=Dt;
 auto Tap=[&](float T){return Before<T && Clock>=T;};
#if !UE_BUILD_SHIPPING
 // All editor-only routes, including direct Lifeline and Outlands trials,
 // share the same gated offscreen instrumentation and frame index.
 FluxRunMetrics::Tick(*this,Before);
 const FFluxMotionReview MotionReview{*this};
 if(FluxResume::Requested())FluxResume::Step(*this,Before);
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxSkyRange"))){
  extern void FluxSkyRangeTrial(AField&,APlayerController&,float);
  FluxSkyRangeTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxSkystep"))){
  extern void FluxSkystepTrial(AField&,APlayerController&,float);
  FluxSkystepTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxSoundCheck"))){
  extern void FluxSoundTrial(AField&,float);
  FluxSoundTrial(*this,Before);return;
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxBenchEvents"))){
  extern void FluxBenchEventsTrial(AField&,APlayerController&,float);
  FluxBenchEventsTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxOperators48"))){
  FluxOperators48Trial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxPilotFootage"))){
  extern void FluxPilotFootage(AField&,APlayerController&,float);
  FluxPilotFootage(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxLessonFootage"))){
  extern void FluxLessonFootage(AField&,APlayerController&,float);
  FluxLessonFootage(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxLessonDesk"))){
  extern void FluxLessonDesk(AField&,APlayerController&,float);
  FluxLessonDesk(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxGearFilm"))){
  extern void FluxGearFootage(AField&,APlayerController&,float);
  FluxGearFootage(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxClasses96"))){
  extern void FluxExpansionTrial(AField&,APlayerController&,float);
  FluxExpansionTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxPartners"))){
  extern void FluxPartnersTrial(AField&,APlayerController&,float);
  FluxPartnersTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxTrainingMap"))){
  extern void FluxTrainingMapTrial(AField&,APlayerController&,float);
  FluxTrainingMapTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxLootLens"))){
  extern void FluxLootLensTrial(AField&,APlayerController&,float);
  FluxLootLensTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxFieldcraft"))){
  extern void FluxFieldcraftTrial(AField&,APlayerController&,float);
  FluxFieldcraftTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxGunLegacy"))){
  extern void FluxGunLegacyTrial(AField&,APlayerController&,float);
  FluxGunLegacyTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxSpellVerses"))){
  extern void FluxSpellVerseTrial(AField&,APlayerController&,float);
  FluxSpellVerseTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxSpellEvolution"))){
  extern void FluxSpellEvolutionTrial(AField&,APlayerController&,float);
  FluxSpellEvolutionTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxWildDuets"))){
  extern void FluxWildDuetsTrial(AField&,APlayerController&,float);
  FluxWildDuetsTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxChordTest"))){
  extern void FluxChordTrial(AField&,APlayerController&,float);
  FluxChordTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxWildcoast"))){
  Wildcoast::Trial(*this,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxPathCasts"))){
  extern void FluxPathTrial(AField&,APlayerController&,float);
  FluxPathTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxPowers"))){
  extern void FluxPowerReplay(AField&,APlayerController&,float);
  FluxPowerReplay(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxClassDesk"))){
  extern void FluxClassDeskTrial(AField&,APlayerController&,float);
  FluxClassDeskTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxBenchTrial"))){
  extern void FluxBenchTrial(AField&,APlayerController&,float);
  FluxBenchTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxCharmRigCheck"))){
  extern void FluxCharmRigCheck(AField&,APlayerController&,float);
  FluxCharmRigCheck(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxKeepsakes"))){
  extern void FluxKeepsakeTrial(AField&,APlayerController&,float);
  FluxKeepsakeTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxStudioTrial"))){
  extern void FluxStudioTrial(AField&,APlayerController&,float);
  FluxStudioTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxWorkshopTrial"))){
  extern void FluxWorkshopTrial(AField&,APlayerController&,float);
  FluxWorkshopTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxCrownfall"))){
  FluxCrownfallTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxSaltVow"))){
  extern void FluxSaltVowTrial(AField&,APlayerController&,float);
  FluxSaltVowTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxCapeFlight"))){
  extern void FluxCapeFlightTrial(AField&,APlayerController&,float);
  FluxCapeFlightTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxRuneArms"))){
  extern void FluxRuneTrial(AField&,APlayerController&,float);
  FluxRuneTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxEdgeArts"))){
  extern void FluxEdgeArtsTrial(AField&,APlayerController&,float);
  FluxEdgeArtsTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxEdgeTrial"))){
  extern void FluxEdgeTrial(AField&,APlayerController&,float);
  FluxEdgeTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxHarborRun"))){
  extern void FluxHarborRun(AField&,APlayerController&,float);
  FluxHarborRun(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxCanticles"))){
  extern void FluxCanticleTrial(AField&,APlayerController&,float);
  FluxCanticleTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxCompanions"))){
  extern void FluxCompanionsTrial(AField&,APlayerController&,float);
  FluxCompanionsTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxTrainSlot"))){
  extern void FluxTrainSlotTrial(AField&,APlayerController&,float);
  FluxTrainSlotTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxGuideGallery"))){
  extern void FluxGuideGalleryTrial(AField&,APlayerController&,float);
  FluxGuideGalleryTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxShoulderKit"))){
  Outlands.KitTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxMainsail"))){
  Outlands.SailTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxOutlands"))){
  Outlands.Trial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxLifeline"))){
  FluxLifelineTrial(*this,*PC,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxBreakshoreFauna"))){
  FluxBreakshoreFaunaTrial(*this,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxBreakshoreTrial"))){
  FluxBreakshoreTrial(*this,Before);
 }
 else if(TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxLaunchGate"))){
  extern void FluxLaunchGateTrial(AField&,APlayerController&,float);
  FluxLaunchGateTrial(*this,*PC,Before);
 }
 else
#endif
 if(EclipseMode)EclipseTest(Before);
 else if(Frontier)FrontierTest(Before);
 else if(Expedition)ExpeditionTest(Before);
 else if(TrialMode||Showcase)Trial(Before);
 if(Test&&!TrialMode&&!Showcase&&!Expedition&&!Frontier&&!EclipseMode){
  const auto Device=FInputDeviceId::CreateFromInternalId(0);
  auto Button=[&](FKey K,float At){
   if(Tap(At)||Tap(At+.08f))
    PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  };
  auto InjectAxis=[&](FKey K,float Value){
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Value,Dt,1,FPlatformTime::Cycles64()));
  };
  Button(EKeys::Gamepad_FaceButton_Bottom,.4f);
  Button(EKeys::Gamepad_FaceButton_Left,1.6f);
  Button(EKeys::Gamepad_LeftShoulder,2.2f);
  Button(EKeys::Gamepad_RightShoulder,2.5f);
  Button(EKeys::Gamepad_Special_Right,3);
  Button(EKeys::Gamepad_DPad_Down,3.5f);
  // Browse from Gunner to Medic and apply in Classes before equipping
  // the highlighted gun. Keep the same amount of unpaused combat time.
  Button(EKeys::Gamepad_FaceButton_Top,3.9f);
  Button(EKeys::Gamepad_DPad_Right,4.f);
  Button(EKeys::Gamepad_Special_Right,4.1f);
  Button(EKeys::Gamepad_FaceButton_Bottom,4.2f);
  InjectAxis(EKeys::Gamepad_RightTriggerAxis,Clock>.6&&Clock<1.5);
  InjectAxis(EKeys::Gamepad_LeftTriggerAxis,Clock>.5&&Clock<1.5);
  InjectAxis(EKeys::Gamepad_LeftY,Clock>.5&&Clock<1.6);
  InjectAxis(EKeys::Gamepad_RightX,Clock>4.3&&Clock<4.6?.65f:0.f);
 }
 auto Press=[&](FKey Pad,FKey Key){
  return PC->WasInputKeyJustPressed(Pad)||PC->WasInputKeyJustPressed(Key);
 };
 Rejoin.Read(*this,*PC);
 auto SourceAxis=[&](FKey Key)->float{
  float V=Key==EKeys::Gamepad_RightTriggerAxis?Rejoin.Trigger:PC->GetInputAnalogKeyState(Key);
  float Deadzone=(Key==EKeys::Gamepad_RightTriggerAxis||Key==EKeys::Gamepad_LeftTriggerAxis)?.05f:Tune[3];
  if(FMath::Abs(V)<Deadzone)return 0;
  V=FMath::Sign(V)*(FMath::Abs(V)-Deadzone)/(1-Deadzone);
  if(Key==EKeys::Gamepad_RightX||Key==EKeys::Gamepad_RightY)V*=.52f+.48f*FMath::Abs(V);
  return V;
 };
 PadFeel.Read(*this,*PC,FVector2D(SourceAxis(EKeys::Gamepad_LeftX),SourceAxis(EKeys::Gamepad_LeftY)),
               FVector2D(SourceAxis(EKeys::Gamepad_RightX),SourceAxis(EKeys::Gamepad_RightY)));
 if(PadLink.Poll(*this,*PC)){
  Lifeline.InterruptRadio(*this);
  LineOps.StopFeedback();
  Arts.Grip.Cancel();
  if(FieldPosts.Live)FieldPosts.Decision.Interrupt();
  if(!Test)Clock=Before;
  return;
 }
 LineOps.ReadFeedback(*this,*PC);
 auto Axis=[&](FKey Key)->float{
  if(PadFeel.BlockLeft&&Key==EKeys::Gamepad_LeftTriggerAxis)return 0.f;
  if(PadFeel.BlockRight&&Key==EKeys::Gamepad_RightTriggerAxis)return 0.f;
  if(PadFeel.BlockLook&&(Key==EKeys::Gamepad_RightX||Key==EKeys::Gamepad_RightY))return 0.f;
  return SourceAxis(Key);
 };
 Quick.Release(*PC);
 Pointer.Update(*this,*PC);
 if(FieldPosts.Live&&(Menu||Chart||Quick.Active||Classes.Active||Rejoin.BlockPad||Rejoin.LensBlocked||(!Test&&!Rejoin.Foreground)))
  FieldPosts.Decision.Interrupt();
 if(!Ready||Menu||Dead||Clear||Wait>0||HP<=0||Quick.Active||Proof.Console||Reel.Active||
   Classes.Active||!FluxPathKeys::LivePad(Rejoin.Foreground,Rejoin.BlockPad,Rejoin.LensBlocked,
     PadLink.PreviewGuard,PadLink.Status.Suspect))Arts.Grip.Cancel();
 if(Reel.Active){Reel.Input(*this,*PC);return;}
 using TitleAction=FluxTitle::EAction;
 if(GateEnabled&&!Ready&&!Menu&&!Settings&&!ConfirmQuit){
  GateClock+=Dt;GateInput(*PC);return;
 }
 auto Held=[&](FKey Key){
  if(Quick.Blocked(Key))return false;
  if(Key==EKeys::LeftMouseButton)return Rejoin.Mouse;
  bool ReadHeld=!Test;
#if !UE_BUILD_SHIPPING
  if(TrialMode&&Quick.TrialModifiers&&(Key==EKeys::LeftShift||Key==EKeys::RightShift||Key==EKeys::RightMouseButton))ReadHeld=true;
  if(TrialMode&&Quick.TrialModifiers&&Outlands.RollTest&&
     (Key==EKeys::W||Key==EKeys::A||Key==EKeys::S||Key==EKeys::D))ReadHeld=true;
#endif
  return ReadHeld&&PC->IsInputKeyDown(Key);
 };
 bool Accept=Press(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||((!Test||TrialMode)&&PC->WasInputKeyJustPressed(EKeys::Enter));
 if(Test&&!TrialMode&&!Showcase&&!Expedition&&!Frontier&&!EclipseMode){
  if(Tap(.3f)||Tap(.49f)||Tap(.8f)||Tap(2.1f)||Tap(3.65f)||Tap(12)) FScreenshotRequest::RequestScreenshot(false);
  if(Tap(1.8f)) UE_LOG(LogTemp,Display,TEXT("FluxTest combat kills=%d ammo=%d reload=%.2f x=%.1f"),P->Kills,Ammo,Reload,GetActorLocation().X);
  if(Tap(4.5f)) UE_LOG(LogTemp,Display,TEXT("FluxTest spells=%.2f %.2f equipped=%d spec=%d yaw=%.1f"),Heal,Pulse,P->Equipped,P->Spec,GetControlRotation().Yaw);
  if(Tap(5)) HP=0;
  if(Tap(8.5f)){UE_LOG(LogTemp,Display,TEXT("FluxTest retry HP=%.1f kills=%d"),HP,P->Kills);Left=0;BossPending=false;while(Bots.Num()) Damage(0,100000);}
  if(Tap(12.5f)){UE_LOG(LogTemp,Display,TEXT("FluxTest complete sector=%d"),P->Wave); FPlatformMisc::RequestExit(false);}
 }
 if((Dead||Clear)&&(Brass.InFlight()||!Brass.Pool.IsEmpty()))Brass.Reset();
 if((Dead||Clear)&&Aurora.InFlight())Aurora.Reset();
 if((Dead||Clear)&&(Lode.InFlight()||Lode.Chain||Lode.Live.Num()))Lode.Reset(*this);
 if((Dead||Clear)&&After.Active())After.Reset(*this);
 if((Dead||Clear)&&Sol.Active())Sol.Reset(*this);
 if((Dead||Clear)&&Firefly.Active())Firefly.Reset(*this);
 if((Dead||Clear)&&PilotRites.Active())PilotRites.Reset(*this);
 if((Dead||Clear)&&OperatorArt.Active())OperatorArt.Reset(*this);
 if((Dead||Clear)&&Furnace.Active())Furnace.Reset(*this);
 if(Dead||Clear){
  if(Calling.Active()||Calling.Work.Num())Calling.Cancel(*this);
  if(Arts.Active())Arts.Cancel();
  Magic.EndCrown();Magic.EndGarden();Magic.Canticle.Clear();
  for(auto& Follow:Magic.Recasts)Follow.Clear();
 }
 if((Dead||Clear)&&Atelier.InFlight())Atelier.Reset();
 if((Dead||Clear)&&(Glass.InFlight()||Glass.Charging()))Glass.Reset(*this);
 if(Menu||Wait>0||!Ready||Dead||Clear)Sluice.Cancel();
 if(Menu||Wait>0||!Ready){Cabinet.Cancel();LineOps.Cancel();Vector.Cancel();Kiln.Cancel();Glass.Cancel();Lode.Cancel();Brass.Cancel();Aurora.Cancel();Afterstorm.Cancel();Firing=false;}
 // Settings can return before armory bindings run. Latch at the actual firing threshold,
 // including a partial pull that never crossed the Workshop's stronger threshold.
 const float TriggerDepth=Axis(EKeys::Gamepad_RightTriggerAxis);
 if(Menu||!Ready||Dead||Clear||Wait>0||Proof.Console||Swap>0||Reload>0)PadFeel.TriggerHeld=false;
 if(PadFeel.BlockRight)BlockTrigger=true;
 else if(TriggerDepth<.2f)BlockTrigger=false;
 else if(Menu&&TriggerDepth>.22f)BlockTrigger=true;
 Glass.Sample(*this,(Held(EKeys::LeftMouseButton)&&!Proof.MouseLatch)?1.f:SourceAxis(EKeys::Gamepad_RightTriggerAxis));
 Brass.Sample(*this,(Held(EKeys::LeftMouseButton)&&!Proof.MouseLatch)?1.f:SourceAxis(EKeys::Gamepad_RightTriggerAxis));
 if(Highwater::SharedRig(P->Gun().Model))Afterstorm.Sample(*this,(Held(EKeys::LeftMouseButton)&&!Proof.MouseLatch)?1.f:SourceAxis(EKeys::Gamepad_RightTriggerAxis));
 else Aurora.Sample(*this,(Held(EKeys::LeftMouseButton)&&!Proof.MouseLatch)?1.f:SourceAxis(EKeys::Gamepad_RightTriggerAxis));
 Lode.Sample(*this,(Held(EKeys::LeftMouseButton)&&!Proof.MouseLatch)?1.f:SourceAxis(EKeys::Gamepad_RightTriggerAxis));
 if(!Menu||Tree||HeroPage||Settings||StyleView>=0||ForgeRow>=0||Chart||Workshop.Active){Vector.PinReady=false;Vector.PageHeld=0;}
 if(Classes.Active){Classes.Input(*this,*PC,Accept);return;}
 if(GearStudio.Active){GearStudio.Input(*this,*PC,Dt,Accept);return;}
 if(Lifeline.Input(*this,*PC,Dt))return;
 if(AirGate.Input(*this,*PC))return;
 if(IsleRun.Open&&IsleRun.Input(*this,*PC,Dt))return;
 if(Trek.Hunts.Input(*this,*PC))return;
 if(Redoubt.Input(*this,*PC,Dt))return;
 if(Passage.Input(*this,*PC,Dt))return;
 if(Opera.Input(*this,*PC,Dt))return;
 if(Estuary.Input(*this,*PC,Dt))return;
 if(Lantern.Input(*this,*PC,Dt))return;
 if(Trek.Routes.Input(*this,*PC))return;
 if(Vigil.Input(*this,*PC))return;
 if(Zenith.Input(*this,*PC))return;
 if(Dungeon.Input(*this,*PC,Dt))return;
 if(Summit.Input(*this,*PC,Dt))return;
 if(Trek.Input(*this,*PC,Dt))return;
 if(Proof.Active)FeedProofroom(GetWorld());
 if(!Menu){
  if(Proof.Active)TickProofroom(GetWorld(),Dt);else TickArena(GetWorld(),Dt);
  const int32 Cue=Proof.Active?0:FluxConsumePlateCue(GetWorld());
  if(Cue>0&&Cue<=3)FluxSound(GetWorld(),51+Cue);
 }
 if(Dossier.Active){Dossier.Input(*this,*PC);return;}
 if(Settings&&OutputCab.Active){OutputCab.Input(*this,*PC,Accept);return;}
 const bool OperatorDesk=!Ready&&!Settings&&!ConfirmQuit&&!Menu&&!Practice&&!Proof.Active&&!Proof.Picker&&!Proof.Console&&
  !Proof.TitleLatch&&!Proof.Leaving&&!Quick.Active&&!Deck.Fitting&&!Lighthouse.Book.Active()&&!Journey.Screen.Open;
 if(OperatorDesk&&Deck.Visible&&Deck.Roster.Input(*this,*PC,Accept))return;
 if(OperatorDesk){
  const auto R=OperatorCards::ClassButton;
  if(Press(EKeys::Gamepad_Special_Right,EKeys::C)||Pointer.Hit(R.X,R.Y,R.W,R.H)){Classes.Open(*this);return;}
 }
 if(OperatorDesk&&GateClock>0){
  const bool Modes=Press(EKeys::Gamepad_DPad_Up,EKeys::M)||Pointer.Click(TitleAction::Modes);
  if(Modes||Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Pointer.Hit(548,659,184,48)){
   GateEnabled=true;GatePage=Modes?0:1;GateMode=P->JourneyId;GateSlot=FMath::Max(0,P->ProfileSlot);
   Journey.StickReady=false;Journey.Notice.Reset();Deck.Hide(*this,true);
   if(SaveFail&&!P->ReadOnly()){
    Store();
    Journey.Notice=SaveFail?TEXT("Still unsaved. Check storage, then reopen this slot to retry."):TEXT("Checkpoint saved.");
   }
   Quick.Fence(*this,*PC);FluxSound(GetWorld(),13);return;
  }
 }
 if(!Ready&&GateClock==0&&Journey.Input(*this,*PC,Accept,Dt))return;
 if(Lighthouse.Input(*this,*PC))return;
 if(Technique.Board){Technique.Input(*this,*PC,Accept);return;}
 if(Quick.Active){Quick.Input(*this,*PC,Dt,Accept);return;}
 const bool PressLT=Axis(EKeys::Gamepad_LeftTriggerAxis)>.45f;
 const bool SpellChord=PressLT||(!PadFeel.BlockLeft&&PC->IsInputKeyDown(EKeys::Gamepad_LeftTrigger));
 if(Proof.Input(*this,*PC,Accept,SpellChord)){Deck.Hide(*this);return;}
 // A held trigger or mouse click may never leak out of a dialog.
 auto FenceDeploy=[&](){
  if(PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>=.15f||
     PC->IsInputKeyDown(EKeys::Gamepad_RightTrigger))PadFeel.BlockRight=true;
  if(PC->IsInputKeyDown(EKeys::LeftMouseButton))Quick.Fence(*this,*PC);
 };
 if(!Ready&&!Settings){
  if(ConfirmQuit){
   if(Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Pointer.Click(TitleAction::Stay)){
    ConfirmQuit=false;FenceDeploy();return;
   }
   const bool Save=Accept||Pointer.Click(TitleAction::Save);
   const bool Discard=SaveFail&&!Save&&(Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Pointer.Click(TitleAction::Discard));
   if(Save||Discard){
    if(Save&&!Test&&!Automation)Store();
    if(Discard||!SaveFail){
#if !UE_BUILD_SHIPPING
     if(Test||Automation){
      Pointer.ExitIntent=true;
      if(!Test||!TrialMode||!Pointer.ExitProbe||!FParse::Param(FCommandLine::Get(),TEXT("FluxExitReplay")))return;
      UE_LOG(LogTemp,Display,TEXT("FluxExitReplay complete PASS dispatching desktop exit"));
     }
#endif
     FPlatformMisc::RequestExit(false);
    }
   }
   return;
  }
  if(Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Pointer.Click(TitleAction::Exit)){
   Deck.Hide(*this);ConfirmQuit=true;FenceDeploy();return;
  }
  if(Press(EKeys::Gamepad_RightThumbstick,EKeys::I)||Pointer.Click(TitleAction::Invert)){
   Tune[4]=Tune[4]<0.f?1.f:-1.f;Options(true);FenceDeploy();FluxSound(GetWorld(),13);return;
  }
 }
 if(!Settings&&!Menu&&((PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Left)&&!Lifeline.HoldsView())||
    PC->WasInputKeyJustPressed(EKeys::O)||Pointer.Click(TitleAction::Settings))){
  Deck.Hide(*this);
  PadFeel.Page=PadFeel.ConfirmReset=PadFeel.Sprinting=false;
  Settings=Menu=true;FlashLight->SetIntensity(0);GetCharacterMovement()->StopMovementImmediately();return;
 }
 if(Settings){
  if(PadFeel.Calibrate(*this,*PC,Accept))return;
  const bool MouseClose=Pointer.Click(TitleAction::Apply)||(PadFeel.Page&&Pointer.Hit(876,629,362,37))||
   (Proof.Active&&!PadFeel.Page&&Pointer.Hit(690,563,270,40));
  if(MouseClose||Press(EKeys::Gamepad_Special_Left,EKeys::O)||Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab)){
   PadFeel.Exit(*this,*PC);
   if(Lighthouse.SettingsFence){Quick.Fence(*this,*PC);Lighthouse.SettingsFence=false;}
   else if(!Ready)FenceDeploy();
   if(MouseClose)Quick.Fence(*this,*PC);
   Options(true);Settings=Menu=false;return;
  }
  if(PadFeel.Navigate(*this,*PC,Accept))return;
  if(Pointer.Hit(297,141,234,36)||Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)){OutputCab.Open();return;}
  int32 D=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
  SettingsRow=(SettingsRow+D+8)%8;
  int32 Dir=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
  if(Pointer.Pressed&&Pointer.X>=300&&Pointer.X<980&&Pointer.Y>=188&&Pointer.Y<556){
   SettingsRow=FMath::Clamp(int32((Pointer.Y-188)/46),0,7);
   Dir=Pointer.X<833?-1:1;
  }
  if(Dir||Accept){
   int32 K=SettingsRow;
   if(K==7)Tune[K]=FMath::Clamp(Tune[K]+Dir*.05f,0.f,1.f);
   else if(K>=4)Tune[K]=K==4?-Tune[K]:1-Tune[K];
   else if(K==3)Tune[K]=FMath::Clamp(Tune[K]+Dir*.02f,.01f,.35f);
   else Tune[K]=FMath::Clamp(Tune[K]+Dir*.1f,.3f,2.5f);
  }
  return;
 }
 if(!Ready){
  Kick=0;Deck.Inspect(*this,*PC,Dt);
  if(Reel.Active)return;
  if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::G)||Pointer.Click(TitleAction::Practice)){
   FenceDeploy();EnterGauntlet();return;
  }
  Ready=Accept||Pointer.Click(TitleAction::Deploy)||Axis(EKeys::Gamepad_RightTriggerAxis)>.4;
  if(Ready){
   if(Pointer.Click(TitleAction::Deploy))Quick.Fence(*this,*PC);
   if(Deck.BrowseDirection!=0&&FMath::Abs(PadFeel.MoveRaw.X)>.36)PadFeel.BlockMove=true;
   Deck.Deploy(*this);BlockTrigger=TriggerDepth>.2f;
  }
  return;
 }
 using ShelfKey=FluxShelf::EKey;
 const bool OnShelf=FluxShelf::Active(*this);
 if(OnShelf&&(Pointer.Hit(442,188,412,133)||PC->WasInputKeyJustPressed(EKeys::Z))){
  GearStudio.Enter(*this,*PC,FGearStudio::ESource::Armory);return;
 }
 auto ShelfAction=[&](ShelfKey Key){return OnShelf&&FluxShelf::Hit(Pointer,Key);};
 if(OnShelf&&Pointer.Pressed)
 {
  ArmoryDesk.Gesture.Sign=0;
  // Selecting a line only changes the inspection pane. In particular, a
  // button bound to Enter cannot also equip that line on this same frame.
  const int32 Chosen=FluxShelf::Select(*this);
  if(Chosen!=INDEX_NONE){Cursor=Chosen;Vector.PinReady=false;Vector.PageHeld=0;return;}
  if(ShelfAction(ShelfKey::Resume))
  {
   Menu=false;Quick.Fence(*this,*PC);PadFeel.Exit(*this,*PC);return;
  }
  Accept=ShelfAction(ShelfKey::Equip);
 }
 const bool StyleKey=ShelfAction(ShelfKey::Skins)||(PressLT&&!OpenTrigger)||(!PadFeel.BlockLeft&&PC->WasInputKeyJustPressed(EKeys::Gamepad_LeftTrigger))||PC->WasInputKeyJustPressed(EKeys::U);
 OpenTrigger=PressLT;
 const bool PressRT=TriggerDepth>.45f;
 const bool RightBind=ShelfAction(ShelfKey::Workshop)||(PressRT&&!BindTrigger)||(!Rejoin.BlockPad&&!PadFeel.BlockRight&&PC->WasInputKeyJustPressed(EKeys::Gamepad_RightTrigger))||PC->WasInputKeyJustPressed(EKeys::P);
 BindTrigger=PressRT;
 const bool ToolKey=ShelfAction(ShelfKey::Forge)||Press(EKeys::Gamepad_LeftThumbstick,EKeys::T);
 if(KitBag.Active){KitBag.Input(*this,*PC,Accept);return;}
 if(BenchDesk.Active){BenchDesk.Input(*this,*PC,Accept,RightBind&&!Rejoin.BlockPad&&!PadFeel.BlockRight&&!PC->WasInputKeyJustPressed(EKeys::P));return;}
 if(Blades.Open){
  if(!Blades.SkillPage&&!Blades.Arts.Page&&!Blades.Confirm&&((StyleKey&&!Rejoin.BlockPad&&!PadFeel.BlockLeft)||
     PC->WasInputKeyJustPressed(EKeys::U)||Pointer.Hit(501,208,410,205))){
   GearStudio.Enter(*this,*PC,FGearStudio::ESource::Melee);return;
  }
  Blades.Input(*this,*PC,Accept,RightBind&&!Rejoin.BlockPad&&!PadFeel.BlockRight&&!PC->WasInputKeyJustPressed(EKeys::P));return;
 }
 if(TalentDesk.Active){
  const bool Apply=PC->WasInputKeyJustPressed(EKeys::P)||(RightBind&&!Rejoin.BlockPad&&!PadFeel.BlockRight);
  TalentDesk.Input(*this,*PC,Accept,Apply,Dt);return;
 }
 if(PetDesk.Active){PetDesk.Input(*this,*PC,Accept);return;}
 if(Brands.Active){Brands.Input(*this,*PC,Accept);return;}
 if(Patterns.Board.Active){Patterns.Input(*this,*PC,Accept);return;}
 if((Craft.Desk.Open||(Menu&&Tree&&Node>=0&&Node<45))&&Craft.Desk.Read(*this,*PC))return;
 if(Menu&&Tree&&Node>=45&&Node<60&&GunTrack.Input(*this,*PC,Accept))return;
 if(ArmoryDesk.Handle(*this,*PC,Dt,Accept))return;
 if(Paths.Active){Paths.Input(*this,*PC,Accept,RightBind);return;}
 if(Vault.Active){Vault.Input(*this,*PC,Accept);return;}
 if(Builds.Active){Builds.Input(*this,*PC,Accept);return;}
 if(Ward.Active){Ward.Input(*this,*PC,Accept,Dt);return;}
 if(RequestMenu.Active){RequestMenu.Input(*this,*PC,Accept);return;}
 if(Prism.Active){Prism.Input(*this,*PC,Accept);return;}
 if(Workshop.Active){Workshop.Input(*this,*PC,Accept);return;}
 // Build edits preserve fractions of both weapon timers, including a second
 // edit that restores the previous build before the next live frame.
 const float OldReload=Menu&&Reload>0?P->ReloadTime():0.f;
 const float OldInterval=Menu&&Fire>0?P->IntervalFor(P->Equipped):0.f;
 auto RetainWeaponTimers=[&](){
  if(Reload>0&&OldReload>0)Reload*=P->ReloadTime()/OldReload;
  if(Fire>0&&OldInterval>0)Fire*=P->IntervalFor(P->Equipped)/OldInterval;
 };
 auto AppliedForge=[&](int GunId){
  RetainWeaponTimers();
  if(auto* Reserve=Mags.Find(GunId))*Reserve=FMath::Min(*Reserve,P->MagazineFor(GunId));
  Ammo=FMath::Min(Ammo,P->Magazine());Mags.Add(P->Equipped,Ammo);
  Store();FluxSound(GetWorld(),17);
 };
 if(TrainingDesk.Active){
  if(TrainingDesk.Input(*this,*PC,Accept))AppliedForge(TrainingDesk.Price.Gun);
  return;
 }
 if(Menu&&(StyleView>=0||ForgeRow>=0)){
  int Id=P->Owned[Cursor];
  int SX=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
  int SY=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
  bool Exit=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab);
  if(ForgeRow>=0){
   const bool ForgeClick=FBossBrands::CanView(*this)&&Pointer.Pressed;
   auto Choose=[&](float X,float Y,float W,float H){return ForgeClick&&Pointer.Hit(X,Y,W,H);};
   if(Exit||ToolKey||Choose(1015,646,208,42)||PC->WasInputKeyJustPressed(EKeys::RightMouseButton)){
    // A calibration unpin can remove the inspected weapon from Favorites.
    // Resolve now so next-frame modal actions agree with the visible list.
    ForgeRow=-1;Cursor=MoveLoot(P,Cursor,LootSort,LootFilter,0);return;
   }
   if(!Proof.Active&&(Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Choose(282,646,226,42))){Quick.Configure(*this,*PC,Id);return;}
   if(Press(EKeys::Gamepad_RightShoulder,EKeys::K)||Choose(697,32,252,33)){Prism.Open(*this,Id);return;}
   if(FBossBrands::CanView(*this)&&(RightBind||Pointer.Hit(697,65,252,33))){
    if(!Accept&&!SX&&!SY)Brands.Open(*this,*PC,Id);
    return;
   }
   if(Trek.Mode(*this)&&(Press(EKeys::Gamepad_RightThumbstick,EKeys::G)||Choose(392,32,276,65))){
    if(!Accept&&!SX&&!SY){Patterns.Note.Reset();Patterns.Board.Open(Id,PatternLaw::Worn(*P,Id));}
    return;
   }
   if((P->GlassGun(Id)||StarKit::Gun(Id)||BrassBook::Gun(Id)||AuroraBook::Gun(Id)||AfterstormBook::Gun(Id)||Highwater::Gun(Id)||Archipelago::Gun(Id)||Arsenal::Gun(Id))&&Press(EKeys::Gamepad_FaceButton_Top,EKeys::C)){
    if(!Practice&&!Proof.Active&&!SX&&!SY&&!Accept&&!Press(EKeys::Gamepad_LeftShoulder,EKeys::V)&&P->SwapTemper(Id)){
     Store();FluxSound(GetWorld(),(StarKit::Gun(Id)||BrassBook::Gun(Id))?214:17);
    }
    return;
   }
   if(!Practice&&!Proof.Active&&ForgeOrder::Training(ForgeRow)&&Press(EKeys::Gamepad_FaceButton_Left,EKeys::F)){
    if(!SX&&!SY&&!Accept&&!Press(EKeys::Gamepad_LeftShoulder,EKeys::V))TrainingDesk.Open(ForgeOrder::Quote(*P,Id,ForgeRow));
    return;
   }
   const bool Page=Press(EKeys::Gamepad_LeftShoulder,EKeys::V)||Choose(872,607,360,35);
   if(Page)ForgeRow=(ForgeRow+9)%27;
   ForgeRow=MoveForge(ForgeRow,SX,SY);
   // Browsing is separate from purchases. A click on a tile only previews it.
   if(ForgeClick&&!Page&&!SX&&!SY){
    for(int I=0;I<9;++I)if(Choose(502+246*(I%3),137+131*(I/3),234,88)){
     ForgeRow=9*(ForgeRow/9)+I;return;
    }
   }
   if(!Page&&!SX&&!SY&&(Accept||Choose(519,646,203,42))&&P->Forge(Id,ForgeRow))AppliedForge(Id);
  }else{
   if(Exit||PC->WasInputKeyJustPressed(EKeys::RightMouseButton)){
    Quick.Fence(*this,*PC);PadFeel.Exit(*this,*PC);HideStyle();return;
   }
   if(Tideplate::Handle(*this,*PC,Id))return;
   if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::Z)){
    GearStudio.Enter(*this,*PC,FGearStudio::ESource::Finish);return;
   }
   const bool ForwardStep=PC->WasInputKeyJustPressed(EKeys::MouseScrollDown);
   const bool BackStep=PC->WasInputKeyJustPressed(EKeys::MouseScrollUp);
   const bool Navigate=SX||SY||ForwardStep||BackStep||Press(EKeys::Gamepad_DPad_Left,EKeys::Left)||Press(EKeys::Gamepad_DPad_Up,EKeys::Up);
   if(Navigate){
    const int Pick=Enamel::Browse(P,StyleView,SX,SY,int(ForwardStep)-int(BackStep));
    if(Pick!=StyleView){StyleView=Pick;DisplayStyle(Id);FluxSound(GetWorld(),13);}
   }
   float MouseTurn=0,MousePitch=0;
   if(!Test)PC->GetInputMouseDelta(MouseTurn,MousePitch);
   InspectYaw+=Dt*(Axis(EKeys::Gamepad_RightX)+int(Held(EKeys::D))-int(Held(EKeys::A)))*133+MouseTurn*.35f;
   PoseStudio(this);
   if(!Navigate&&(Accept||PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))&&Enamel::Owned(P,StyleView)){
    P->Skins.SetNumZeroed(P->GunCount());P->Skins[Id]=StyleView;
    if(Id==P->Equipped)RefreshSkin();
    FluxSound(GetWorld(),17);Store();
   }
  }
  return;
 }
 if(Menu&&!Chart&&!HeroPage&&!Tree&&(ShelfAction(ShelfKey::Title)||Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace))){ReturnHome();FenceDeploy();return;}
 if(Wait>0){
  FlashLight->SetIntensity(0);
  if(AfterAction.Input(*this,*PC,Dt))return;
  UpdateFX(Dt);Wait-=Dt;
  if(Wait<=0)Sector();
  return;
 }
 bool Back=Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||PC->WasInputKeyJustPressed(EKeys::Escape);
 bool Cancel=Press(EKeys::Gamepad_FaceButton_Right,EKeys::I);
 bool ViewTree=Menu?(ShelfAction(ShelfKey::Skills)||Press(EKeys::Gamepad_RightShoulder,EKeys::K)):((!PadFeel.BlockLeft&&PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))||PC->WasInputKeyJustPressed(EKeys::K));
 if(Outlands.MapInput(*this,*PC,Dt))return;
 if(Chart){
  const bool CloseMap=Back||Cancel||Press(EKeys::Gamepad_DPad_Right,EKeys::M);
  if(!CloseMap&&Dossier.TryOpen(*this,*PC))return;
  if(!CloseMap&&Sluice.Input(*this,*PC))return;
  if(!CloseMap&&Press(EKeys::Gamepad_RightThumbstick,EKeys::N)&&Guideway.CycleClimb(*this))return;
  const bool BeforeTrack=Soundings.Track;
  if(Soundings.Input(*this,*PC,Accept,CloseMap)){
   if(BeforeTrack!=Soundings.Track){
    if(Soundings.Track)Sluice.Pin=-1;
    if(Soundings.Track&&(Guideway.Mode==FBreadcrumbs::EFocus::Strongbox||Guideway.Mode==FBreadcrumbs::EFocus::Ascent||Guideway.TrackingPost())){
     Guideway.Mode=FBreadcrumbs::EFocus::Auto;Guideway.Climb=-1;
    }
    Guideway.Tick(*this,0,true);
   }
   return;
  }
  if(!TrailHunt.Details&&Foundry.Input(*this,Press(EKeys::Gamepad_FaceButton_Top,EKeys::C),Accept,CloseMap,
       int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left))))return;
  if(TrailHunt.Input(ViewTree,CloseMap,Accept))return;
  if(!CloseMap&&!Accept&&!ToolKey&&Press(EKeys::Gamepad_DPad_Left,EKeys::Left)&&Guideway.CyclePost(*this))return;
  if(ToolKey&&!CloseMap&&!Accept&&!TrailHunt.Details&&!Foundry.Panel&&!Soundings.Panel){
   Sluice.Pin=-1;
   Guideway.Cycle(*this);return;
  }
  if(CloseMap)Chart=Menu=false;
  else if(Courier.ChartInput(*this,Accept,Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)))Chart=Menu=false;
  return;
 }
 const bool WheelKey=!Menu&&P->QuickEnabled&&!Proof.Active;
 if(!Menu&&Ready)Arts.Bind(*this);
 const auto BranchKey=Arts.Read(*this,*PC,SpellChord,Dt);
 const bool MaskPath=BranchKey.Mask;
 const auto EdgeIntent=EdgeLaw::Action(P->Edges.Layout,WheelKey,SpellChord,
   PC->WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick),
   PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left),
   !MaskPath&&!PadFeel.BlockLeft&&PC->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder),
   PC->WasInputKeyJustPressed(EKeys::X),PC->WasInputKeyJustPressed(EKeys::B),
   PC->WasInputKeyJustPressed(EKeys::MiddleMouseButton));
 if(!Back&&!Cancel&&!Dead&&!Clear&&((!Menu&&EdgeIntent==EdgeLaw::Locker)||(OnShelf&&
    (PC->WasInputKeyJustPressed(EKeys::B)||ShelfAction(ShelfKey::Edges))))){
  Blades.Show(*this,*PC,OnShelf);return;
 }
 if(!Back&&!Cancel&&!Dead&&!Clear&&((!Menu&&((SpellChord&&PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right))||
     PC->WasInputKeyJustPressed(EKeys::N)))||(OnShelf&&(ShelfAction(ShelfKey::Bench)||PC->WasInputKeyJustPressed(EKeys::L))))){
   BenchDesk.Enter(*this,*PC,OnShelf?P->Owned[Cursor]:P->Equipped,OnShelf);return;
 }
 if(!Menu&&!Proof.Active&&Press(EKeys::Gamepad_DPad_Right,EKeys::M)){
  Sluice.Cancel();Sluice.Layer=Canal::Auto;
  Guideway.Tick(*this,0,true);
  Chart=Menu=true;FlashLight->SetIntensity(0);GetCharacterMovement()->StopMovementImmediately();return;
 }
 if(FTrainingMap::Shortcut(TalentDesk,*this,*PC,Back||Cancel||ViewTree||StyleKey||RightBind||ToolKey||Accept))return;
 if(!Back&&!Cancel&&FFluxTalentDesk::Available(*this)&&
    ((StyleKey&&!RightBind&&((!PadFeel.BlockLeft&&!Rejoin.BlockPad)||PC->WasInputKeyJustPressed(EKeys::U)))||Pointer.Hit(618,38,170,36))){
  TalentDesk.Enter(*this,*PC);return;
 }
 if(!Back&&!Cancel&&FPetDesk::Enabled(*this)&&
    ((RightBind&&(!SpellChord||PC->WasInputKeyJustPressed(EKeys::P)))||Pointer.Hit(1080,38,148,36))){
  PetDesk.Open(*this,*PC);return;
 }
 if(Menu&&Tree&&Node<60&&(Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Pointer.Hit(932,580,289,42))){Technique.Open(*this);return;}
 if(Menu&&Tree&&Node>=60&&Magic.Verses.Input(*this,*PC,Accept,Back||Cancel))return;
 if(Menu&&Tree&&Node>=60&&Magic.Evolution.Input(*this,*PC,Accept,Back||Cancel))return;
 if(Menu&&Tree&&Node>=60&&!Back&&!Cancel&&Rituals.Lesson.Spell(*this,*PC))return;
 if(Menu&&Tree&&Node>=60&&!Rituals.Open&&Bonds.Input(*this,*PC,Accept))return;
 if(Menu&&Tree&&Node>=60&&Rituals.Input(*this,*PC,Accept))return;
 if(WheelKey&&(EdgeIntent==EdgeLaw::Wheel||PC->WasInputKeyJustPressed(EKeys::V))&&!Back&&!ViewTree&&!Cancel&&!Press(EKeys::Gamepad_FaceButton_Top,EKeys::Q)&&Quick.TryOpen(*this,*PC))return;
 bool ViewHero=ShelfAction(ShelfKey::Heroes)||(Menu&&PC->WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick))||PC->WasInputKeyJustPressed(EKeys::H)||(!Menu&&(EdgeIntent==EdgeLaw::Crew||PC->WasInputKeyJustPressed(EKeys::J)));
 if(HeroPage){
  if(ViewHero||Back||Cancel){HeroPage=false;return;}
  if(Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)){Builds.Open(*this);return;}
  if(Press(EKeys::Gamepad_LeftThumbstick,EKeys::O)){Ward.Open(*this);return;}
  // Two held triggers are a combat chord. Only a solo RT press opens Paths.
  if(RightBind&&(!SpellChord||PC->WasInputKeyJustPressed(EKeys::P))){Paths.Open(*this);return;}
  CrewMenu.Input(*this,*PC,Accept);return;
 }
 if(ViewHero){CrewMenu.Reset();HeroNode=0;HeroPage=Menu=true;Tree=false;Cursor=P->Owned.IndexOfByKey(P->Equipped);LootFilter=0;FlashLight->SetIntensity(0);GetCharacterMovement()->StopMovementImmediately();return;}
 const bool BookKey=PC->WasInputKeyJustPressed(EKeys::G)||(!Menu&&SpellChord&&PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up));
 if(Menu&&Tree&&Node>=60){
  if(BookKey){Menu=Tree=false;Node=0;return;}
  if(Back||Cancel){Tree=false;Node=0;return;}
  if(ToolKey||PC->WasInputKeyJustPressed(EKeys::K)){Node=0;return;}
  BookInput(PC,Accept,StyleKey,RightBind);return;
 }
 if(BookKey){
  if(!Menu){Cursor=P->Owned.IndexOfByKey(P->Equipped);LootFilter=0;}
  Menu=Tree=true;Node=60;School=P->SpellSlot(0);
  FlashLight->SetIntensity(0);GetCharacterMovement()->StopMovementImmediately();return;
 }
 if(Menu&&(Back||Cancel||ViewTree)){
  if(Tree){Tree=false;return;}
  if(ViewTree){Tree=true;return;}
  Menu=false;return;
 }
 if(!Menu&&(Back||ViewTree)){
  Menu=true;LootFilter=0;Tree=ViewTree;Cursor=P->Owned.IndexOfByKey(P->Equipped);if(!Tree)ArmoryDesk.Restore(*this);FlashLight->SetIntensity(0);
  GetCharacterMovement()->StopMovementImmediately();return;
 }
 auto PreserveCooldown=[&](float OldScale){
  // Keep the fraction recovered. Switching back and forth cannot produce an instant reset.
  const float Ratio=P->Cooldown()/FMath::Max(.01f,OldScale);
  if(Heal>0)Heal*=Ratio;
  if(Pulse>0)Pulse*=Ratio;
 };
 if(Menu){
  const float OldScale=P->Cooldown();
  float Fraction=HP/P->MaxHP();
  bool Changed=false;
  // Modal navigation takes precedence. Never change build and then return
  // before synchronizing health, timers, magazines and the checkpoint.
  if(!Tree&&(ShelfAction(ShelfKey::Relics)||Press(EKeys::Gamepad_FaceButton_Left,EKeys::R))){Vault.Open(*this);return;}
  if(!Tree&&!Practice&&P->Requests.Enabled){
   const bool Flick=Vector.PinReady&&Axis(EKeys::Gamepad_RightX)<-.76f&&FMath::Abs(Axis(EKeys::Gamepad_RightY))<.3f;
   if(Flick||ShelfAction(ShelfKey::Request)||PC->WasInputKeyJustPressed(EKeys::N)){RequestMenu.Open(*this);return;}
  }
  const bool StudioKey=!Tree&&(StyleKey||PC->WasInputKeyJustPressed(EKeys::RightMouseButton));
  const bool BrowsePage=Tree&&Pointer.Hit(350,38,265,34);
  const bool Navigating=ToolKey||BrowsePage||(!Tree&&(RightBind||StudioKey));
  if(!Navigating&&(ShelfAction(ShelfKey::Spec)||Press(EKeys::Gamepad_FaceButton_Top,EKeys::C)||(Tree&&Pointer.Hit(790,637,213,44)))){Classes.Open(*this);return;}
  int32 DY=int32(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int32(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
  if(Tree){
   if(ToolKey||BrowsePage){
    if(Node>=45){Node=60;School=P->SpellSlot(0);return;}
    Node+=15;return; // A simultaneous press must not spend on the destination page.
   }
   int32 DX=int32(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int32(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
   if(DX||DY)Node=MoveSkill(Node,DX,DY);
   if(Pointer.Pressed&&Node<60){
    for(int Cell=0;Cell<15;Cell++)if(Pointer.Hit(56+243*(Cell%3),183+82*(Cell/3),226,62)){
     Node=Node/15*15+Cell;Accept=false;
    }
    if(Pointer.Hit(1010,637,212,44)){
     Tree=false;Node=0;Quick.Fence(*this,*PC);PadFeel.Exit(*this,*PC);return;
    }
   }
   if(Accept||Pointer.Hit(261,637,171,44))Changed|=P->Learn(Node);
   if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Pointer.Hit(444,637,150,44))Changed|=P->Refund(Node);
   if(Press(EKeys::Gamepad_LeftShoulder,EKeys::Z)||Pointer.Hit(595,637,190,44))Changed|=P->Respec(Node);
  }else{
   if(RightBind){Workshop.Open(*this);return;}
   if(StudioKey){InspectYaw=0;StyleView=Enamel::Index(P,P->Owned[Cursor]);DisplayStyle(P->Owned[Cursor]);return;}
   if(ToolKey){ForgeRow=0;return;}
   if(ShelfAction(ShelfKey::Sort)||Press(EKeys::Gamepad_LeftShoulder,EKeys::V))LootSort=(LootSort+1)%5;
   if(!Accept&&!Pointer.Pressed&&OnShelf){
    DY+=int32(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))-int32(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp));
   }
   int32 DX=int32(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int32(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
   if(DX&&!Accept)ArmoryDesk.Gesture.Start(DX,LootFilter,Cursor);
   if(OnShelf&&Pointer.Pressed)
    DX=int32(ShelfAction(ShelfKey::Next))-int32(ShelfAction(ShelfKey::Previous));
   LootFilter=MoveLootFilter(LootFilter,DX);
   bool Pinned=false;
   if(DX)Vector.PinReady=false;
   if(!DX){
    Pinned=Vector.Pin(*this,Axis(EKeys::Gamepad_RightX),Axis(EKeys::Gamepad_RightY),
       ShelfAction(ShelfKey::Pin)||PC->WasInputKeyJustPressed(EKeys::F),
       ShelfAction(ShelfKey::PageBack)||PC->WasInputKeyJustPressed(EKeys::PageUp),
       ShelfAction(ShelfKey::PageNext)||PC->WasInputKeyJustPressed(EKeys::PageDown),DY,Dt);
    Changed|=Pinned;
   }
   Cursor=MoveLoot(P,Cursor,LootSort,LootFilter,DY);
   if(Accept&&!Pinned&&P->Owned.IsValidIndex(Cursor)){
    P->Equip(P->Owned[Cursor]);Equip();Changed=true;Menu=false;
    if(ShelfAction(ShelfKey::Equip)){Quick.Fence(*this,*PC);PadFeel.Exit(*this,*PC);}
   }
  }
  if(Changed){
   RetainWeaponTimers();
   PreserveCooldown(OldScale);
   HP=Fraction*P->MaxHP();Ammo=FMath::Min(Ammo,P->Magazine());Mags.Add(P->Equipped,Ammo);
   Store();FluxSound(GetWorld(),13);
  }
  return;
 }
 Technique.Tick(*this,Dt);
 Calling.Tick(*this,Dt);
 const bool CastingClass=BranchKey.Signature||PC->WasInputKeyJustPressed(EKeys::Three);
 if(CastingClass)Calling.Launch(*this);
 Arts.Tick(*this,Dt);
 if(!CastingClass&&BranchKey.Branch>=0)Arts.Launch(*this,BranchKey.Branch);
 if(Press(EKeys::Gamepad_DPad_Down,EKeys::Z)){
  const float PreviousHeroCooldown=HeroCD;
  if(!Firefly.Recall(*this)&&!Paths.Release(*this))HeroCast();
  if(HeroCD>PreviousHeroCooldown)Hands.Cue(OperatorRules::Valid(P->Hero)?FFluxHandRig::EPart(FOperatorDrive::Gesture(P->Hero)):
      P->Hero==1||P->Hero==Crew::Beryl||P->Hero==Crew::Orris||P->Hero==Crew::Suri?FFluxHandRig::Cup:
      P->Hero==Crew::Briar||P->Hero==Crew::Lyra||P->Hero==7||P->Hero==Crew::Rill?FFluxHandRig::Point:
      P->Hero==Crew::Orris?FFluxHandRig::Cup:FFluxHandRig::CastOpen,Spellhand::Operator);
 }
 // Taking cover or vaulting consumes A before any jump-only power can fire.
 if(Outlands.Traverse(*this,*PC,Accept))Accept=false;
 const bool StartJump=Accept&&CanJump();
 if(StartJump&&(Axis(EKeys::Gamepad_LeftTriggerAxis)>.2f||Held(EKeys::RightMouseButton)))Glasshouse::Jump(*this);
 if(Accept) Jump(); else StopJumping();
 if(!CastingClass&&BranchKey.Branch<0&&(BranchKey.Swap||PC->WasInputKeyJustPressed(EKeys::Q))){const float ScaleBefore=P->Cooldown();P->Cycle(1);Equip();PreserveCooldown(ScaleBefore);Store();}
 const auto Skills=P->Skills();
 const int32 ZoomModel=P->Gun().Model;
 const float ZoomDegrees=Arsenal::Handles(ZoomModel)?Arsenal::Zoom(ZoomModel):Archipelago::Handles(ZoomModel)?Archipelago::Zoom(ZoomModel):Highwater::Handles(ZoomModel)?Highwater::Zoom(ZoomModel):AfterstormBook::Handles(ZoomModel)?AfterstormBook::Zoom(ZoomModel):
  AuroraBook::Handles(ZoomModel)?AuroraBook::Zoom(ZoomModel):Brassline::Handles(ZoomModel)?Brassline::Zoom(ZoomModel):Lodestar::Handles(ZoomModel)?Lodestar::Zoom(ZoomModel):Nightglass::Handles(ZoomModel)?Nightglass::Zoom(ZoomModel):
     KilnFire::Handles(ZoomModel)?KilnFire::AimZoom(ZoomModel):
  FFluxVectorRig::Zoom(ZoomModel,(ZoomModel==5||ZoomModel==9||ZoomModel==13||ZoomModel==20)?52.f:26.f);
 const bool PadADS=Axis(EKeys::Gamepad_LeftTriggerAxis)>.2f;
 const bool MouseADS=Held(EKeys::RightMouseButton);
 if(PadADS||MouseADS||Aim<=0.f)PadFeel.PadZoom=PadADS&&!MouseADS;
 const float AimGoal=Reload<=0&&(PadADS||MouseADS)?1.f:0.f;
 const auto BenchStats=P->Bench.Stats(P->Equipped);
 const float ADSTime=Dt*BenchStats.Aim();
 Aim=PadFeel.PadZoom?float(FocusPad::Fraction(Aim,AimGoal,ADSTime)):FMath::FInterpTo(Aim,AimGoal,ADSTime,16.f);
 Optic.Step(*this,*PC,ZoomModel,ZoomDegrees,Dt,AimGoal>0.f);
 Prism.Tick(*this,Dt);
 float X=float(PadFeel.Move.Y)+Held(EKeys::W)-Held(EKeys::S);
 float Y=float(PadFeel.Move.X)+Held(EKeys::D)-Held(EKeys::A);
 FRotator Look=GetControlRotation();
 float MX=0,MY=0; if(!Test&&!Quick.CloseLook) PC->GetInputMouseDelta(MX,MY);
 Quick.CloseLook=false;
 float Speed=(1-.52f*Aim)*float(Optic.Gain);
 Drift.X=FMath::FInterpTo(Drift.X,FMath::Clamp(Stick.X+MX*.06,-1.,1.),Dt,13.);
 Drift.Y=FMath::FInterpTo(Drift.Y,FMath::Clamp(Stick.Y+MY*.06,-1.,1.),Dt,13.);
 Rebound=FMath::FInterpTo(Rebound,0.f,Dt,9.f);
 const FVector2D Turn=PadFeel.Step(Stick,Dt);
 const double PadSpeed=FluxPad::SightMultiplier(PadFeel.Config,Aim)*FocusPad::Scope(PadFeel.Config.Focus,ZoomDegrees,Aim)*Optic.Gain;
 const FVector2D Manual(Turn.X*225*Dt*Tune[0]*PadSpeed,Turn.Y*165*Dt*Tune[1]*Tune[4]*PadSpeed);
 Look.Yaw+=Manual.X+MX*.16f*Tune[2]*Speed;
 const double PriorPitch=FRotator::NormalizeAxis(Look.Pitch);
 Look.Pitch=FMath::Clamp(PriorPitch+Manual.Y+MY*.16f*Tune[2]*Speed,-83.,83.);
 PadFeel.Assist(*this,Look,Dt,PadADS&&MX==0&&MY==0,FVector2D(Manual.X,Look.Pitch-PriorPitch));
 PC->SetControlRotation(Look);
 FRotator Heading(0,Look.Yaw,0);

 // Reserve the first click for the optic as soon as aim is held. Neither
 // hold nor toggle sprint should start while the sight is still rising.
 const bool AimActive=PadADS||MouseADS||Aim>=.4f;
 const bool PadRun=PadFeel.Sprint(*PC,AimActive,Swap>0);
 const bool Sprint=!AimActive&&(Held(EKeys::LeftShift)||Held(EKeys::RightShift)||PadRun);
 Trek.Wake.Tick(*this,Dt);
 Loom.Tick(*this,Dt);
 Patterns.Tick(*this,Dt);
 Inlay.Tick(*this,Dt);
 Stitch.Tick(*this,Dt);
 Ward.Kit.Weave.Tick(*this);
 Ward.Update(*this,Dt);
 Vault.Update(*this);
 if(DashCD<=0 && !Outlands.Rolling() && (Cancel || PC->WasInputKeyJustPressed(EKeys::LeftControl) || PC->WasInputKeyJustPressed(EKeys::RightControl))){
  FVector Dir=Heading.RotateVector(FVector(X,Y,0)).GetSafeNormal2D();
  const bool CoverTransfer=P->JourneyId==FluxJourney::Outlands&&Outlands.TryRoll(*this,Heading.RotateVector(FVector(X,Y,0)));
  if(Dir.IsNearlyZero())Dir=P->JourneyId==FluxJourney::Outlands?Outlands.Dodge(*this,Heading.Vector()):Heading.Vector();
  // Dodging during Last Stand, a revive or a class effect must preserve
  // the longer grace period. A normal dash still grants just .27 s.
  DashCD=P->Relic==3?P->RelicLaw().Span:3.4f;
  Evade=FMath::Max(Evade,.27f);Roll=Y<0?-1:1;Blades.DashTime=.58f;
  Calling.Signal(*this,FluxTalents::EWhen::Dash);
  if(P->Hero==0)DashCD*=1-.12f*Crew::Rank(P,5);
  Slide=.35f;Bind=0;
  Ward.Kit.Trigger(*this,FAttireCombat::Dash);
  Ward.Cue(*this,UndertowPlate::EEvent::Dash);
  Inlay.Dash(*this);
  Vault.OnDash(*this);
  IsleRun.Heart.Dash(*this);
  Trek.Wake.Dash(*this);
  Spillway.Dash();
  FieldPosts.Merit.Dash();
  Paths.Signal(*this,SlipPaths::EGoal::Dash);
  Technique.Act(*this,Lens::Dash);
  if(P->JourneyId==FluxJourney::Outlands)Outlands.CommitDash(CoverTransfer);
  if(!CoverTransfer)LaunchCharacter(Dir*2300+FVector(0,0,104),true,true);
  FluxSoundAtGain(GetWorld(),FluxAcoustic::Dash,.46f);
  if(P->Spec==0&&P->Rank(14)) Shield=FMath::Max(Shield,25.f);
  if(P->Spec==2&&P->Rank(13))for(auto& B:Bots)if(FVector::Dist2D(B.Pos,GetActorLocation())<700){
   B.Stun=B.Boss()?.4f:2;Burst(B.At(120),5,true);
  }
  if(P->Relic==3)Nova(GetActorLocation(),P->RelicLaw().Amount);
 }
 GetCharacterMovement()->MaxWalkSpeed=(Aim>.5?345:Sprint?1060:660)*BenchStats.Movement()*Skills.Speed*(Bind>0?.68f:1.f)*(Turbo>0?1.18f:1.f)*(P->Hero==0?1+.06f*Crew::Rank(P,1):1)*Ward.Speed();
 if(auto* Line=FluxRailhead(GetWorld()))Line->Step(*this,Dt,Sprint);
 if(auto* Frost=FluxWinter(GetWorld()))Frost->Move(*this,Dt,Sprint,Aim>.18f,Heading.RotateVector(FVector(X,Y,0)));
 const bool PadJump=PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom);
 const bool HoldingJump=PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)||PC->IsInputKeyDown(EKeys::SpaceBar)||PC->IsInputKeyDown(EKeys::Enter);
 auto* Sky=FluxSkyvault(GetWorld());
 const FVector Wish=Heading.RotateVector(FVector(X,Y,0)).GetClampedToMaxSize2D(1.);
 if(Sky)Sky->Step(*this,Dt,Accept,Slide>0,Wish);
 const bool Sailing=Sky&&Sky->Flying();
 const bool AirTravel=AirStep.State.Path>=0&&(Slip.IsTethered()||Slip.Traveling());
 if(!Sailing)Slip.Move(*this,Dt,Accept,HoldingJump,PadJump,Slide>0,Wish);
 if(Accept&&!Sailing&&!PadADS&&!MouseADS)WatchPlan::Spring(*this,Wish);
 if(!Outlands.Move(*this,*PC,Wish,Dt)&&!Sailing&&!Slip.IsTethered()&&!Slip.Riding()){AddMovementInput(Heading.Vector(),X);AddMovementInput(Heading.RotateVector(FVector::RightVector),Y);}
 Eye->SetFieldOfView(Optic.View+Slip.View(*this)+float(FocusPad::DashLens(Evade,Tune[6])));
 if(GetCharacterMovement()->IsMovingOnGround() && LastZ<-150)Landing=FMath::Min(1.f,-LastZ/500);
 LastZ=GetVelocity().Z;
 Landing=FMath::FInterpTo(Landing,0.f,Dt,9.f); Shock=FMath::FInterpTo(Shock,0.f,Dt,10.f);
 Slide=FMath::Max(0.f,Slide-Dt);
 float Duck=Slide>0?FMath::Sin(Slide/.35f*PI)*25:0;
 Eye->SetRelativeLocation(FVector(0,0,68-Duck+Tune[6]*(-Landing*7+Shock*FMath::Sin(Clock*87)*3+FMath::Sin(Walk*2)*.75*(1-Aim))));
 AirStep.Move(*this,Dt,StartJump,Accept,HoldingJump,AirTravel||Sailing,Wish);
 Roofline.Step(*this,Dt,StartJump);
 Causeway::Visit(*this);
 if(auto* Shore=Breakshore::Find(GetWorld()))Shore->Touch(*this);
 if(auto* Tide=Rainfront::Find(GetWorld()))Tide->Touch(*this);
 WaterLinks.Step(*this);
 Wildcoast::Visit(*this,Dt);
 Energy=FMath::Max(0.f,Energy-Dt);FlashLight->SetIntensity(Energy*38500*(BenchRules::Has(BenchStats.Effects,BenchRules::Dim)?.14f:BenchRules::Has(BenchStats.Effects,BenchRules::Quiet)?.43f:1.f)*(1.f-.48f*FMath::SmoothStep(.18f,.92f,Aim))*FluxOutput::Lamp(OutputCab.Applied.Flash));
 if(!Proof.Active)
  if(auto* FlowState=FluxTides(GetWorld()))
   FlowState->Move(*this,Sprint,Heading.Vector()*X+FVector::CrossProduct(FVector::UpVector,Heading.Vector())*Y);
 Swap-=Dt;Cast-=Dt;Roll=FMath::FInterpTo(Roll,0.f,Dt,7.f);
 Walk+=Dt*GetVelocity().Size2D()*.019;
 // Practice has no Weatherline ground contacts. Use cadence only there.
 if((Practice||Proof.Active)&&Stride.Advance(Dt,GetVelocity().Size2D(),GetCharacterMovement()->IsMovingOnGround()&&!Sailing&&Slide<=0&&!Slip.Riding()&&!Slip.IsTethered(),Sprint,Aim>.5f)){
  const FVector Foot=Nav.OnFloor(GetActorLocation());
  const auto* IceField=FluxWinter(GetWorld());
  const int Surface=IceField&&IceField->On()?FluxAcoustic::Snow:
   Foot.Z>25||FluxRailhead(GetWorld())?FluxAcoustic::Deck:
   FluxTides(GetWorld())||Estuary.Active()||Opera.Active()?FluxAcoustic::Water:FluxAcoustic::Hard;
  FluxSoundAtGain(GetWorld(),Surface,Sprint?.31f:Aim>.5f?.135f:.22f);
 }
 Kick=FMath::FInterpTo(Kick,0.f,Dt,15.f/BenchStats.Recoil());
 float T=Reload>0?FMath::Clamp(1-Reload/P->ReloadTime(),0.f,1.f):0;
 float Dip=FMath::SmoothStep(0.f,.2f,T)*(1-FMath::SmoothStep(.7f,1.f,T));
 float Drop=FMath::SmoothStep(.16f,.4f,T)*(1-FMath::SmoothStep(.46f,.7f,T));
 float Draw=FMath::Clamp(Swap/.38f,0.f,1.f);
 float Spell=FMath::Max(0.f,Cast/.4f);
 float Sway=FMath::Min(1.,GetVelocity().Size2D()/500)*(1-Aim);
 // A damped stock spring recovers without changing the player's aim ray.
 const float Decay=FMath::Exp(-17.f*Dt);
 const float Momentum=BankSpeed+17.f*Bank;
 Bank=(Bank+Momentum*Dt)*Decay;BankSpeed=(BankSpeed-17.f*Momentum*Dt)*Decay;
 StrafeTilt=FMath::FInterpTo(StrafeTilt,float(FMath::Clamp(GetVelocity().Dot(Eye->GetRightVector())/640.,-1.,1.)),Dt,9.f);
 Carry=FMath::FInterpTo(Carry,Sprint?Sway:0.f,Dt,Sprint?8.f:13.f);
 float Run=Carry;
 ConfirmKill-=Dt;ConfirmCrit-=Dt;
 const float Hang=FMath::Sin(PI*Drop);
 const float Rack=FMath::Sin(PI*FMath::Clamp((T-.7f)*5.f,0.f,1.f));
 Draw=FMath::SmoothStep(0.f,1.f,Draw);
 const int32 FeedFamily=P->Gun().Model;
 if(Drop>0&&!Gunplay::Classic()&&Gunplay::Detachable(FeedFamily)&&ReloadMag->GetNumSections()>0){
  const auto Feed=Gunplay::Feed(FeedFamily,Drop,T<.43f,Tune[6]>.5f);
  const FRotator Swing(Feed.Pitch,Feed.Yaw,Feed.Roll);
  const FVector Coupling(Feed.SocketX,0,Feed.SocketZ);
  ReloadMag->SetRelativeLocationAndRotation(FVector(Feed.X,Feed.Y,Feed.Z)+Coupling-Swing.RotateVector(Coupling),Swing);
  ReloadMag->SetVisibility(true); // The hand carries the entire piece through the lower edge.
 }else{
  ReloadMag->SetRelativeLocationAndRotation(FVector(-4*Drop-4*Hang,2*Drop+(T<.43f?3:-4)*Hang+14*Drop*Drop*Drop,-32*Drop),FRotator(-20*Drop,(T<.43f?16:-19)*Hang,5*Drop-14*Hang));
  ReloadMag->SetVisibility(Drop<.96f);
 }
 if(FKilnRender::Handles(P->Gun().Model)){
  KilnView.Step(*this,T,Dt);
 }else if(FFluxVectorRig::Handles(P->Gun().Model)){
  Vector.Pose(*this,T,Dt);
  VectorView.Step(*this,T);
 }else if(Enamel::HeroReady(P->Gun().Model)){
  if(auto* HeroSlide=::Cast<UProceduralMeshComponent>(GetDefaultSubobjectByName(TEXT("Action")))){
   const bool Sidearm=P->Gun().Model==1;
   const float Stroke=Sidearm?3.16f:3.8f;
   const float SlideImpulse=Swap>0?0.f:FMath::Clamp(Kick,0.f,1.f);
   const float RackPhase=Sidearm&&Ammo<=0?1.f-FMath::SmoothStep(.73f,.9f,T):
    FMath::Sin(PI*FMath::Clamp((T-.65f)*4.f,0.f,1.f));
   HeroSlide->SetRelativeLocation(FVector(-Stroke*FMath::Max(SlideImpulse,RackPhase),0,0));
  }
 }else if(P->Gun().Model>=13&&P->Gun().Model<26){
  static constexpr float Distances[]={6,4.5f,3,5,6,5,7,6,3,4,6,5,8};
  if(auto* ActionMesh=::Cast<UProceduralMeshComponent>(GetDefaultSubobjectByName(TEXT("Action")))){
   float Travel=Distances[P->Gun().Model-13]*FMath::Max(Kick,FMath::Sin(PI*FMath::Clamp((T-.65f)*4,0.f,1.f)));
   ActionMesh->SetRelativeLocation(FVector(-Travel,0,0));
   if(P->Gun().Model==21){
    Heat=FMath::Clamp(Heat+Dt*(Firing?1.25f:-1.72f),0.f,1.f);
    BarrelSpeed=FMath::FInterpTo(BarrelSpeed,Firing?510+Heat*1170:0.f,Dt,Firing?13.f:4.f);
    BarrelAngle=FMath::Fmod(BarrelAngle+Dt*BarrelSpeed,360.f);
    ActionMesh->SetRelativeRotation(FRotator(0,0,BarrelAngle));
   }
  }
 }
 Weapon->SetRelativeLocation(VectorView.HipOffset+FVector(38-5*Kick-2*Rack-3*Run+11*Drop+(P->Gun().Model==22?18.f:7.f)*Dip,16-16*Aim-1.32*StrafeTilt*(1-Aim)+Bank*.22+1.5*Sway*FMath::Sin(Walk)+3*Roll-Drift.X*1.42*(1-Aim),
  ((P->Gun().Model==5||P->Gun().Model==9||P->Gun().Model==13||P->Gun().Model==20)?-20+2*Aim:-16+5*Aim)+9.5*Dip-19*Draw-10*Spell-4*Landing-Drift.Y*(1-Aim)+Sway*FMath::Sin(2*Walk)*1.15+.25*FMath::Sin(Age*2)));
 Weapon->SetRelativeRotation(FRotator((Aim>.6?1.6:4)*Kick+2*Dip-24*Draw-7*Run+Rebound*(1-Aim*.7),-4*(1-Aim)-23*Dip-11*Run-Drift.X,VectorView.RollBias+70*Dip-14*Roll+Bank+StrafeTilt*3.7*(1-Aim)+Rack*5+18*Spell+3*Drift.X+Rebound*1.15+1.6*Sway*FMath::Cos(Walk)));
 Service.ReloadPose(*this,Dip);
 LodeView.ReloadPose(*this,Dip);
 BrassView.ReloadPose(*this,Dip);
 AuroraView.ReloadPose(*this,Dip);
 AfterstormView.ReloadPose(*this,Dip);
 Fire-=Dt*BenchFX.Rate(*this); Hit-=Dt; Hurt-=Dt; Heal-=Dt; Pulse-=Dt; ToastTime-=Dt;BossReportTime-=Dt;
 if(Reload>0)Craft.Press(*this,*PC,MaskPath);
 if(Reload>0){Reload-=Dt*Foundry.Heat.Reload()*GunTrack.ReloadStep(*this);if(Reload<=0){
  BenchFX.Reload(*this,P->Magazine()-Ammo);
  if(P->Magazine()>Ammo)Ward.Kit.Trigger(*this,FAttireCombat::FinishReload);
  Ward.Cue(*this,UndertowPlate::EEvent::Reload,P->Magazine()-Ammo);
  Inlay.Reload(*this,P->Magazine()-Ammo);
  if(Ammo<P->Magazine())Calling.Signal(*this,FluxTalents::EWhen::Reload);
  Vault.OnReload(*this,P->Magazine()-Ammo);
  Paths.Signal(*this,SlipPaths::EGoal::Reload);
  Pets.RecentLoad=4;
  Technique.Act(*this,Lens::Reload);
  Craft.Finish(*this,Ammo<P->Magazine());
  Ammo=P->Magazine();Mags.Add(P->Equipped,Ammo);
 }}
 const FKey EdgeButton=P->Edges.Layout==2?EKeys::Gamepad_RightShoulder:
  P->Edges.Layout==1?EKeys::Gamepad_DPad_Left:EKeys::Gamepad_RightThumbstick;
 const bool HoldEdge=PC->IsInputKeyDown(EKeys::X)||(!WheelKey&&PC->IsInputKeyDown(EKeys::MiddleMouseButton))||
  (!(P->Edges.Layout==2&&(MaskPath||Arts.Grip.Busy))&&PC->IsInputKeyDown(EdgeButton)&&(P->Edges.Layout==0?(!WheelKey||SpellChord):!SpellChord));
 Blades.Step(*this,*PC,Dt,EdgeIntent,HoldEdge);
 // Let Simulate handle deaths and failed practice attempts on this same frame.
 SpellAim=SpellChord;
 const bool LeftBumper=!MaskPath&&!PadFeel.BlockLeft&&PC->WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder);
 const bool RightBumper=!MaskPath&&!PadFeel.BlockLeft&&PC->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder);
 TomeTime-=Dt;SpellNoteTime-=Dt;
 auto CastSlot=[&](int32 Slot){
  const int32 Id=P->SpellSlot(Slot);
  if(Id<0||Id>=int32(UE_ARRAY_COUNT(Magic.Casts)))return;
  const int32 PreviousCasts=Magic.Casts[Id];
  UseSpell(Slot);
  if(Magic.Casts[Id]!=PreviousCasts){
   Calling.Signal(*this,FluxTalents::EWhen::Cast,Id);
   FluxTalent::Activated(*this,FluxTalent::Spell,Id);
   Ward.Kit.Trigger(*this,FAttireCombat::Spell);
   Ward.Cue(*this,UndertowPlate::EEvent::Spell);
   Vault.OnSpell(*this,Id);
   Paths.OnSpell(*this);
   Technique.Act(*this,Lens::Spell,Id);
   Hands.Cue((Id==0||Id==5||Id==7)?FFluxHandRig::Cup:(Id==3||Id==4||Id==6)?FFluxHandRig::CastOpen:FFluxHandRig::Point,Id);
  }
 };
 if((SpellAim&&LeftBumper)||PC->WasInputKeyJustPressed(EKeys::One))CastSlot(0);
 if((SpellAim&&RightBumper)||PC->WasInputKeyJustPressed(EKeys::Two))CastSlot(1);
 if(Heal<=0 && ((!SpellAim&&LeftBumper)||PC->WasInputKeyJustPressed(EKeys::E))){
  AdvanceContract(2);
  Vault.Sprout(*this,FluxRelic::Aegis);
  if(HP<.5f*P->MaxHP())Vault.Sprout(*this,FluxRelic::Phoenix);
  HP=FMath::Min(P->MaxHP(),HP+P->MaxHP()*Skills.Heal); Heal=14*P->Cooldown(); Cast=.4f; Hands.Cue(FFluxHandRig::Cup,Spellhand::Mend);
  Paths.Signal(*this,SlipPaths::EGoal::Heal);
  Technique.Spend(*this,true);
  if(P->Relic==1)Shield=FMath::Max(Shield,40.f+P->RelicLaw().Amount*P->MaxHP());
  if(P->Hero==1)Shield=Crew::MossBarrier(Shield,P->MaxHP(),Crew::Rank(P,5));
  if(P->Spec==1&&P->Rank(12))Shield=FMath::Max(Shield,50.f);
  if(P->Spec==1&&P->Rank(13))DashCD=0;
  if(P->Spec==2&&P->Rank(14))Pulse=0;
  Waymarks.Invoke(*this,true);
  IsleRun.Heart.Use(*this,true);
  Calling.Signal(*this,FluxTalents::EWhen::Heal);
  Burst(GetActorLocation()+Look.Vector()*110,28,true);FluxSound(GetWorld(),10);
 }
 if(Pulse<=0 && ((EdgeIntent==EdgeLaw::Nova)||PC->WasInputKeyJustPressed(EKeys::F))){
  AdvanceContract(2);
  Pulse=10*P->Cooldown();Cast=.4f;Hands.Cue(FFluxHandRig::CastOpen,Spellhand::Pulse);
  if(P->Spec==2&&P->Rank(12))FillMag();
  Paths.Signal(*this,SlipPaths::EGoal::Burst);
  Technique.Spend(*this,false);
  Waymarks.Invoke(*this,false);
  Calling.Signal(*this,FluxTalents::EWhen::Nova);
  Trek.ManualNova(*this);
#if !UE_BUILD_SHIPPING
  const int BeforeNovaKills=P->Kills;
  const float BeforeMend=Heal,BeforePulse=Pulse;
#endif
  Nova(GetActorLocation(),1);
  IsleRun.Heart.Use(*this,false);
#if !UE_BUILD_SHIPPING
  if(Test&&!TrialMode&&!Showcase&&!Expedition&&!Frontier&&!EclipseMode){
   UE_LOG(LogTemp,Display,TEXT("FluxTest nova defeats=%d recovery=%.2f/%.2f"),P->Kills-BeforeNovaKills,BeforeMend-Heal,BeforePulse-Pulse);
  }
#endif
  Vault.Sprout(*this,FluxRelic::Echo);
  if(P->Relic==FluxRelic::Echo&&P->TideActive(FluxRelic::Echo))Vault.PrimeTide(*this,FluxRelic::Echo);
  else if(P->Relic==4){const auto Law=P->RelicLaw();Echo=Law.Span;EchoPos=GetActorLocation();Vault.EchoForce=Law.Amount;}
 }
 if(Reload<=0 && Ammo<P->Magazine() && (!Ammo||PC->WasInputKeyJustPressed(EKeys::R)||(!MaskPath&&PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)))){
  LineOps.Cancel();Vector.Cancel();Kiln.Cancel();
  if(Brassline::Handles(P->Gun().Model))Brass.Reload(Ammo<=0);
  if(AuroraBook::Handles(P->Gun().Model))Aurora.Reload(Ammo<=0);
  if(Ammo>0||!Lodestar::Auto(P->Gun().Model))Lode.Cancel();
  if(Ammo>0||!Nightglass::Auto(P->Gun().Model))Glass.Cancel();
  Reload=P->ReloadTime();
  GunTrack.StartReload(*this);
  Craft.Begin(*this);
  Inlay.BeginReload(*this);
  if(P->Relic==FluxRelic::Blood&&P->TideActive(P->Relic))Vault.Tide.Apply(Age,Reload);
  if(Highwater::SharedRig(P->Gun().Model))Afterstorm.Reload(*this);
  else FluxSound(GetWorld(),12);
 }
 const bool LegacyPull=P->Gun().Model<=34;
 PadFeel.TriggerHeld=FocusPad::Pull(PadFeel.TriggerHeld,TriggerDepth,LegacyPull&&!BlockTrigger&&Swap<=0&&Reload<=0&&Ammo>0);
 const bool TriggerDown=Swap<=0&&Reload<=0&&Ammo&&((Held(EKeys::LeftMouseButton)&&!Proof.MouseLatch)||
    (LegacyPull?PadFeel.TriggerHeld:(!BlockTrigger&&TriggerDepth>.22f)));
 const int32 Family=P->Gun().Model;
 const bool StormGun=Highwater::SharedRig(Family);
 const bool Released=Blades.Active()?false:StormGun?Afterstorm.Request(*this,Dt):AuroraBook::Handles(Family)?Aurora.Request(*this,Dt):Brassline::Handles(Family)?Brass.Request(*this):Lodestar::Handles(Family)?Lode.Request(*this,Dt):Nightglass::Handles(Family)?Glass.Request(*this,Dt):
     KilnFire::Handles(Family)?Kiln.Request(*this,TriggerDown,Dt):Vector.Request(*this,TriggerDown,Dt);
 const bool ContinueBurst=(Family==AuroraBook::Tine?Aurora.Pending:Family==Brassline::Bobbin?Brass.BobbinFollow():Family==KilnFire::Trident?Kiln.Remaining>0:Family==22&&LineOps.Burst>0)&&Swap<=0&&Reload<=0&&Ammo>0;
 if(Proof.Active&&Vector.Charging)Proof.Start(*this);
 const float BeforeReport=Kick;
 if(Blades.Active()){
  Firing=false;PadFeel.TriggerHeld=false;
 }else if(StormGun){
  const int StartGun=P->Equipped;
  SustainRate::Step(Fire,Dt,Firing,[&](){
   return SustainRate::CanFire(Released&&Afterstorm.Cycle.Held,Ready&&!Menu&&!Dead&&!Clear&&Wait<=0&&HP>0,
                          StartGun==P->Equipped,Ammo,Swap,Reload);
  },[&](){Shoot();});
 }else if(SustainRate::Automatic(Family)){
  // Only plain held-trigger automatics can consume elapsed cadence. Recheck each
  // physical round because hit, kill and reload callbacks can change state.
  const int StartingGun=P->Equipped;
  SustainRate::Step(Fire,Dt,Firing,[&](){
   const bool HeldNow=(Held(EKeys::LeftMouseButton)&&!Proof.MouseLatch)||(!BlockTrigger&&PadFeel.TriggerHeld);
   return SustainRate::CanFire(Released&&TriggerDown&&HeldNow,Ready&&!Menu&&!Dead&&!Clear&&Wait<=0&&HP>0,
       StartingGun==P->Equipped,Ammo,Swap,Reload);
  },[&](){Shoot();});
 }else if((Released||ContinueBurst)&&Fire<=0){
  if(!Firing&&!ContinueBurst)Fire=0;
  Shoot();
  // Preserve effective RPM under upgrades at low frame rates, with a strict catch-up bound.
  if(Fire<=0&&Ammo>0&&((AuroraBook::Handles(Family)&&Aurora.Held)||(Brassline::Auto(Family)&&Brass.Request(*this))||Lodestar::Auto(Family)||Nightglass::Auto(Family)||Family==24||Family==KilnFire::Bellows||
      (Family==KilnFire::Trident&&Kiln.Remaining>0)))Shoot();
 }
 Firing=Blades.Active()?false:StormGun?(Released&&Ammo>0&&Swap<=0&&Reload<=0):AuroraBook::Handles(Family)?(Swap<=0&&Reload<=0&&Ammo>0&&(Aurora.Held||Aurora.Pending)):Brassline::Handles(Family)?((Swap<=0&&Reload<=0&&Ammo>0&&Brass.Action.Held)||Brass.BobbinFollow()):Lodestar::Handles(Family)?(TriggerDown&&Lode.Down()):Nightglass::Handles(Family)?(TriggerDown&&Glass.Down()):TriggerDown||ContinueBurst;
 if(Kick>BeforeReport)Kick=BeforeReport+(Kick-BeforeReport)*BenchStats.Recoil()*GunTrack.Recoil(*this);
 // Present the impulse only after the final muzzle sample. Keep authoritative
 // Kick, camera and timing intact. Grips and nested parts follow this receiver.
 float OffsetPitch=0;
 // Keep the last impulse alive when the next frame starts an automatic
 // reload. Reverting to logical kick here would hit the shoulder twice.
 const bool Fitted=!Gunplay::Classic();
 const float Shift=StudioMotion::Legacy()?0.f:CosmeticStock.Difference(BeforeReport,Kick,Aim,Dt,
   Tune[6]>.5f&&Swap<=0&&!Dead&&!Clear&&(Reload<=0||(Fitted&&CosmeticStock.Value>0)),OffsetPitch);
 const bool ShowReport=Shift!=0||OffsetPitch!=0;
 const bool ShowingSight=Fitted&&Aim>.12f&&Family<26;
 if(ShowReport||ShowingSight){
  FVector Mount=Weapon->GetRelativeLocation();
  FRotator Bearing=Weapon->GetRelativeRotation();
  Mount.X+=Shift;Bearing.Pitch+=OffsetPitch;
  if(ShowingSight){
   const double FreeAim=1.-Aim;
   const auto Fit=Gunplay::Correction(Aim,Family==5||Family==9||Family==13||Family==20,
      (-1.32*StrafeTilt-Drift.X*1.42)*FreeAim+1.5*Sway*FMath::Sin(Walk),
      -Drift.Y*FreeAim+1.15*Sway*FMath::Sin(2*Walk)+.25*FMath::Sin(Age*2),
      Drift.X,StrafeTilt*3.7*FreeAim+3*Drift.X+1.6*Sway*FMath::Cos(Walk));
   Mount.Y+=Fit.Y;Mount.Z+=Fit.Z;Bearing.Yaw+=Fit.Yaw;Bearing.Roll+=Fit.Roll;
  }
  Weapon->SetRelativeLocationAndRotation(Mount,Bearing);
  // The dry sidearm stays open. Keep the authored rack after .65 unless
  // a new round was fired on the exact frame the reload completed.
  if(ShowReport&&(T==0||(Fitted&&(T<.65f||Kick>BeforeReport)))&&Enamel::HeroReady(Family)){
   if(auto* ReceiverPart=::Cast<UProceduralMeshComponent>(GetDefaultSubobjectByName(TEXT("Action")))){
    const float Throw=Family==1&&Ammo<=0?1.f:FMath::Clamp(BeforeReport-Shift*.2f,0.f,1.f);
    ReceiverPart->SetRelativeLocation(FVector(-(Family==1?3.16f:3.8f)*Throw,0,0));
   }
  }
 }
 RivetFX.Carry(*this,T,Dt);
 GlassView.Step(*this,T,Dt);
 Service.Step(*this,T,Dt);
 LodeView.Pose(*this,T,Dt);
 BrassView.Pose(*this,T,Dt);
 Hardware.Move(*this);
 Sights.Pose(*this,Aim);
 AuroraView.Pose(*this,T,Dt);
 AfterstormView.Pose(*this,T,Dt);
 Hands.Move(*this,T,Dt);
 IsleRun.Heart.Wear(*this);
 RivetFX.Step(*this,T,Dt);
 Tally.Pose(*this,Dt);
 if(!Firing&&P->Gun().Model==24)LineOps.Cancel();
 Dungeon.Sight=(PadADS||MouseADS)&&!PadFeel.BlockLeft&&!Rejoin.LensBlocked&&!Quick.Blocked(EKeys::RightMouseButton);
 Summit.Pair.Sight=Dungeon.Sight;
 FieldPosts.Step(*this,Dt,Dungeon.Sight,Firing);
 Magic.LensInput(PadADS||MouseADS,Reload<=0&&Swap<=0&&!Menu&&!Dead&&!Clear&&!PadFeel.BlockLeft&&!Rejoin.LensBlocked&&!Quick.Blocked(EKeys::RightMouseButton));
 Calling.Flush(*this);
 IsleRun.Heart.Tick(*this,Dt);
 Simulate(Dt);
 Calling.Flush(*this);
 VectorView.Readout(*this);
 if(!Aviary.Active())Dossier.Sight(*this,Dt);
 Sluice.Step(*this,Dt);
 Guideway.Tick(*this,Dt);
 Lighthouse.Step(*this,Dt);
 Bonds.Step(*this,Dt);
 Insignia.Step(*this,Dt);
 Circuit.Step(*this);
 if(P->BrassStatus&&ToastTime<=0&&!Practice&&!Proof.Active&&!Menu&&!Dead&&!Clear){
  const int ReceiptId=P->BrassReceipt;
  const auto& Blueprint=P->Gun(ReceiptId);
  if(P->BrassStatus==1){
   Message(FString::Printf(TEXT("DRILL   /   %s"),Blueprint.Name),213);
   NoticeColor=P->LootColor(ReceiptId);
   Cabinet.DropLine=P->AffixText(ReceiptId,false)+TEXT("    /    ")+P->AffixText(ReceiptId,true);
  }else if(P->BrassStatus==2){
   Message(FString::Printf(TEXT("BANKED   /   %s   LV %d"),Blueprint.Name,Blueprint.Unlock),213);
  }else Message(FString::Printf(TEXT("DRILL   /   +%d MK XP"),P->BrassGain),213);
  P->BrassStatus=0;
 }
 if(SavePending){Store();SavePending=false;}
}


void AField::FillMag(){
 Ammo=P->Magazine();Mags.Add(P->Equipped,Ammo);Reload=0;
}
void AField::Scatter(){
 const auto* Plumbing=FluxCistern(GetWorld());
 FRandomStream R(Dice.GetCurrentSeed()^193023);
 static const TCHAR* Files[]={TEXT("fuel"),TEXT("frost"),TEXT("reactor"),TEXT("cache")};
 for(int32 I=0;I<56;I++){
  int32 Type=I<2?3:I<4?2:I%2;
  for(int32 Try=0;Try<60;Try++){
   FVector At=FVector(R.FRandRange(980.f-FluxWorldHalf,FluxWorldHalf-980.f),R.FRandRange(980.f-FluxWorldHalf,FluxWorldHalf-980.f),1);
   if(I<2)At=FVector(R.FRandRange(580.f,1200.f)*(I==0?1:-1),R.FRandRange(148.f,218.f)*(I==0?1:-1),1);
   if(Highline::Reserved(Nav.Spans,At))continue;
   if(Plumbing&&Plumbing->Sites.ContainsByPredicate([At](FVector Site){return FVector::DistSquared2D(Site,At)<490.*490.;}))continue;
   if(At.Size2D()<560||FMath::Abs(At.Y)<145)continue;
   if(Supplies.ContainsByPredicate([At](const FSupply& O){return FVector::Dist2D(O.Pos,At)<480;}))continue;
   if(GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,105),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(FVector(105,105,92))))continue;
   auto* A=GetWorld()->SpawnActor<AActor>();
   auto* M=NewObject<UProceduralMeshComponent>(A);A->SetRootComponent(M);
   M->SetCollisionEnabled(ECollisionEnabled::NoCollision); Shape(M,Files[Type]);M->RegisterComponent();
   A->SetActorLocationAndRotation(At,FRotator(0,R.FRandRange(0.f,360.f),0));
   Supplies.Add({A,At,Type});break;
  }
 }
}
void AField::Trigger(int32 Index,int32 SourceGun){
 if(Opening.Pressure.Burst(*this,Index,SourceGun))return;
 const FSupply O=Supplies[Index];
 if(O.Type!=4)O.Actor->Destroy();
 Supplies.RemoveAtSwap(Index);
 const FVector Center=O.Pos+FVector(0,0,O.Height());
 Burst(Center,28,O.Type!=0);
 if(O.Type==4){
  AdvanceContract(0);
  P->CacheMask|=O.CacheBit;
  const int32 CacheGun=P->RollLoot(true,VaultTrail::ESource::Cache);
  Prize(CacheGun,Center);GrantTome(Center,true);SavePending=true;
  Valises.Collect(*this,O.Actor,CacheGun);
  return;
 }
 if(O.Type==3){
  HP=FMath::Min(P->MaxHP(),HP+.35f*P->MaxHP());Message(TEXT("MED KIT   /   HEALTH RESTORED"),10);return;
 }
 if(O.Type==2){
  Relay=10;Message(TEXT("OVERCHARGE   /   +35% WEAPON DAMAGE"),13);return;
 }
 for(int32 I=Bots.Num()-1;I>=0;I--){
  auto& B=Bots[I];
  float D=FVector::Dist2D(B.Pos,Center);
  if(D>760)continue;
  if(Nav.Spans.Num()&&GetWorld()->LineTraceTestByChannel(Center,B.At(100),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
  if(GetWorld()->LineTraceTestByChannel(Center,B.At(103),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
  if(O.Type==1){B.Stun=B.Boss()?1:4;B.Wind=B.Dash=0;Burst(B.At(100),6,true);}
  Damage(I,(O.Type==0?180.f:45.f)*(1+.05f*P->Wave)*(1-.45f*D/760),false,SourceGun);
 }
 for(int I=0;I<28;I++)Particle(Center,FVector(1120,0,140).RotateAngleAxis(I*360.f/28,FVector::UpVector),FVector(86,6,6),.5f,O.Type==1);
 FluxSound(GetWorld(),O.Type==0?2:11);
}

void AField::IndoorLoot(){
 if(P->CacheWave!=P->Wave){P->CacheMask=0;P->CacheWave=P->Wave;}
 int Count=0,Index=0;
 // The first find is nearby. Spread the rest across the district, independent of lot generation order.
 TArray<FVector> Candidates,Chosen;
 for(const auto& R:FluxMap(GetWorld()))if(R.Kind==2&&Nav.Walkable(R.Center))Candidates.Add(R.Center);
 FRandomStream Choice(LayoutSeed^0x1E94D);
 while(!Candidates.IsEmpty()&&Chosen.Num()<8){
  int Best=0;
  double Score=-1.e15;
  for(int I=0;I<Candidates.Num();I++){
   double ScoreHere=Chosen.Num()?1.e12:-Candidates[I].Size2D();
   for(auto& Other:Chosen)ScoreHere=FMath::Min(ScoreHere,FVector::Dist2D(Candidates[I],Other));
   ScoreHere+=Choice.FRandRange(0.f,115.f);
   if(ScoreHere>Score){Best=I;Score=ScoreHere;}
  }
  Chosen.Add(Candidates[Best]);Candidates.RemoveAtSwap(Best);
 }
 for(FVector Loc:Chosen){
  Loc.Z=Highline::Floor(Nav.Spans,Loc)+2;
  int Bit=1<<Index++;if(P->CacheMask&Bit)continue;
  auto* A=GetWorld()->SpawnActor<AActor>();
  auto* M=NewObject<UProceduralMeshComponent>(A);A->SetRootComponent(M);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  auto* Beacon=NewObject<UStaticMeshComponent>(A);Beacon->SetupAttachment(M);
  Beacon->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
  Beacon->SetMaterial(0,Paints[3]);Beacon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Beacon->SetRelativeLocation(FVector(0,0,99));Beacon->SetRelativeScale3D(FVector(.03,.03,.9));
  auto* Glow=NewObject<UPointLightComponent>(A);Glow->SetupAttachment(M);Glow->SetVolumetricScatteringIntensity(.19f);
  Glow->SetRelativeLocation(FVector(0,0,130));Glow->SetAttenuationRadius(810);
  Glow->SetLightColor(FLinearColor(.52f,.32f,1));Glow->SetIntensity(4100);Glow->SetCastShadows(false);
  if(!Valises.Assemble(A,M,Beacon,Glow)){Shape(M,TEXT("gear"));M->RegisterComponent();}
  A->SetActorLocation(Loc);A->SetActorScale3D(FVector(1.5));
  Beacon->RegisterComponent();Glow->RegisterComponent();
  Supplies.Add({A,Loc,4,Bit});Count++;
 }
 UE_LOG(LogTemp,Display,TEXT("District %s, %d indoor caches"),*District,Count);
}
