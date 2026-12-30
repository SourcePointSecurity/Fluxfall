#include "Wardrobe.h"
#include "Field.h"
#include "Hero.h"
#include "Lacquer.h"
#include "OperatorModels.h"
#include "AudioFX.h"
#include "AcousticBank.h"
#include "Type.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace FluxWardrobe
{
int Worn(const UFluxSave* Profile)
{
 return Profile?Read(Profile->OutfitIds,Profile->Hero):int(Standard);
}
static bool Writable(const AField& F)
{
 return F.P&&Crew::Valid(F.P->Hero)&&!F.P->ReadOnly()&&!F.Proof.Active&&!F.Practice&&!F.Story;
}
static FLinearColor RGB(unsigned Hex)
{
 return FLinearColor::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255));
}
struct FPattern
{
 UMaterialInterface* Material=nullptr;
 UTexture2D* Tile=nullptr;
 explicit FPattern(int Id)
 {
  // Original profiles never pay for wardrobe assets. Keep the player's texture
  // scalability bias and allow inactive maps to be garbage collected.
  static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"))||
                           FParse::Param(FCommandLine::Get(),TEXT("ClassicLacquer"))||
                           FParse::Param(FCommandLine::Get(),TEXT("ClassicWardrobe"));
  if(Plain||!FApp::CanEverRender()||!Valid(Id)||Id==Standard)return;
  static TWeakObjectPtr<UMaterialInterface> Saved;
  static TWeakObjectPtr<UTexture2D> Swatches[Count];
  static bool Failed[Count]={};
  if(Failed[Id])return;
  if(!Saved.IsValid()){
   auto* Shader=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Wardrobe.M_Wardrobe"),nullptr,LOAD_Quiet|LOAD_NoWarn);
#if WITH_EDITOR
   // The first live editor preview may be captured while DDC still holds
   // the checkerboard. Finish this one material on its initial editor load.
   // The packaged game ships the compiled shader.
   if(Shader)Shader->EnsureIsComplete();
#endif
   Saved=Shader;
  }
  if(!Swatches[Id].IsValid()){
   if(auto* High=OperatorModels::Cloth(Id))Swatches[Id]=High;
  }
  if(!Swatches[Id].IsValid()){
   static const TCHAR* const Tiles[]={TEXT(""),TEXT("Cerulean"),TEXT("Gilt"),TEXT("Mangrove"),TEXT("Arcadia"),TEXT("Kintsugi"),TEXT("Ember")};
   static_assert(UE_ARRAY_COUNT(Tiles)==Count);
   const FString Path=FString::Printf(TEXT("/Game/Finish/T_Outfit%s.T_Outfit%s"),Tiles[Id],Tiles[Id]);
   auto* T=LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_Quiet|LOAD_NoWarn);
#if WITH_EDITOR
   if(T)T->BlockOnAnyAsyncBuild();
#endif
   if(!T||T->GetSizeX()!=2048||T->GetSizeY()!=2048||T->SRGB||T->VirtualTextureStreaming){
    UE_LOG(LogTemp,Display,TEXT("Outfit %d map missing or invalid. Keeping operator dyes."),Id);
    Failed[Id]=true;return;
   }
   T->bForceMiplevelsToBeResident=true;
   Swatches[Id]=T;
  }
  if(!Saved.IsValid()||!FluxLacquer::Detail()){Failed[Id]=true;return;}
  Material=Saved.Get();
  Tile=Swatches[Id].Get();
 }
};

struct FPatina
{
 FLinearColor Dye,Print,Foil,Surface,Settings;
 FPatina(int Id,FColor Source,FLinearColor Film,bool Hand)
 {
  const auto& Palette=Livery[Safe(Id)];
  const int High=FMath::Max3<int>(Source.R,Source.G,Source.B);
  const int Low=FMath::Min3<int>(Source.R,Source.G,Source.B);
  const bool Seal=High<69;
  const bool Metal=!Seal&&High-Low<52&&High<187;
  const bool Inset=!Seal&&!Metal&&High>195&&(High-Low<45||Film.G>.7f);
  const bool Under=!Seal&&!Metal&&!Inset&&High<105;
  const float Strength=Seal?.097f:Metal?.18f:Inset?.28f:Under?.46f:.97f;
  Foil=RGB(Palette.Foil);
  Print=RGB(Palette.Print);
  const FLinearColor Base=RGB(Palette.Base),Binding=RGB(Palette.Binding);
  const FLinearColor Original=FLinearColor::FromSRGBColor(Source);
  // Leave seals dark and distinguish a few bright trim edges from the broad
  // enamel panels. The same palette follows articulating hands into play.
  if(Seal){
   Dye=Binding*(.22f+.7f*High/69.f);Print=Base*.17f;Foil=Print;
   Film=FLinearColor(.67f,.015f,1.f,1.f);
  }else if(Metal){
   Dye=Original*.53f+Base*.13f+Foil*.115f;
   Print=Original*.76f+Print*.18f;
   Film=FLinearColor(.34f,.79f,0.f,1.f);
  }else if(Inset){
   Dye=Foil*.78f+Original*.09f;
   Print=Foil*.55f;Film=FLinearColor(.31f,.62f,0.f,1.f);
  }else if(Under){
   Dye=Binding*.48f+Base*.36f;Print=Print*.33f;Foil=Foil*.40f;
   Film=FLinearColor(.55f,.04f,.64f,1.f);
  }else{
   Dye=Base*(.56f+.46f*High/255.f);
   Film=FLinearColor(Hand&&Film.B>.4f?.54f:.39f,.065f,Film.B*.65f,1.f);
  }
  Surface=Film;
  Settings=FLinearColor((Hand?35.f:25.f)/Palette.Repeat,Palette.Relief,Strength,1.f);
  Dye.A=Print.A=Foil.A=1.f;
 }
 void Apply(UMaterialInstanceDynamic& MID,UTexture2D* Tile)const
 {
  MID.SetVectorParameterValue(TEXT("Color"),Dye);
  MID.SetVectorParameterValue(TEXT("Surface"),Surface);
  MID.SetVectorParameterValue(TEXT("Overprint"),Print);
  MID.SetVectorParameterValue(TEXT("Foil"),Foil);
  MID.SetVectorParameterValue(TEXT("Tailor"),Settings);
  MID.SetTextureParameterValue(TEXT("OutfitTile"),Tile);
  if(auto* Weave=OperatorModels::Cloth())MID.SetTextureParameterValue(TEXT("LacquerTile"),Weave);
 }
};

UMaterialInstanceDynamic* Glove(UProceduralMeshComponent* Part,FColor Source,bool Fabric,bool Rubber,bool Steel,FLinearColor& Fallback)
{
 const auto* F=Part?Cast<AField>(Part->GetOwner()):nullptr;
 const int Id=F?Worn(F->P.Get()):int(Standard);
 Fallback=FLinearColor::FromSRGBColor(Source);
 if(!Id)return nullptr;
 const FLinearColor Surface(Fabric?.73f:Rubber?.67f:Steel?.32f:.415f,Steel?.82f:.015f,Fabric||Rubber?1.f:0.f);
 const FPatina Press(Id,Source,Surface,true);
 Fallback=Press.Dye;
 const FPattern Pattern(Id);
 if(!Pattern.Material)return nullptr;
 auto* MID=UMaterialInstanceDynamic::Create(Pattern.Material,Part);
 if(MID)Press.Apply(*MID,Pattern.Tile);
 return MID;
}

void FDisplay::Gather(UProceduralMeshComponent* Part)
{
 if(!Part||!Part->IsVisible())return;
 for(int32 I=0;I<Part->GetNumSections();++I){
  auto* MID=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I));
  if(!MID)continue;
  const bool Coated=MID->K2_GetTextureParameterValue(TEXT("LacquerTile"))!=nullptr;
  // ClassicLacquer uses the simple engine material and has no tangent basis.
  // Its color can still be customized without affecting signal emitters.
  if(!Coated&&GetNameSafe(MID->GetMaterial())!=TEXT("BasicShapeMaterial"))continue;
  FPlate Plate;
  Plate.Part=Part;Plate.Section=I;Plate.Lacquer=Coated;
  Plate.Source=MID->K2_GetVectorParameterValue(TEXT("Color"));
  if(OperatorModels::FaceInk(Pilot,Plate.Source.ToFColorSRGB()))continue;
  if(Coated)Plate.Surface=MID->K2_GetVectorParameterValue(TEXT("Surface"));
  Plates.Add(Plate);
 }
}

void FDisplay::Insignia(AField& F,int32 Hero)
{
 static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("ClassicInsignia"));
 if(Plain||!FApp::CanEverRender())return;
 // Both the split portrait and the articulated successors have a fixed
 // mounting point on the dais. Keep these components out of combat entirely.
 if(!Crew::Valid(Hero)||!F.P||!F.DisplayGun){
  if(auto* C=Medal.Get())C->SetVisibility(false);
  if(auto* C=Chevrons.Get())C->SetVisibility(false);
  return;
 }
 const int32 Id=F.P->Calling();
 static_assert(FluxClasses::Count==FluxClasses::PageSize*FluxClasses::Pages);
 if(!FluxClasses::Valid(Id))return;
 auto Attach=[&](TWeakObjectPtr<UProceduralMeshComponent>& Slot){
  if(auto* Existing=Slot.Get())Existing->SetRelativeTransform(FTransform(FVector(32.4,0,-53.74+F.Deck.CastRig.StandOffset)).GetRelativeTransform(F.Deck.CastRig.StageRoot));
  if(!Slot.IsValid()){
   auto* Part=NewObject<UProceduralMeshComponent>(&F);
   Part->SetupAttachment(F.DisplayGun.Get());
   Part->SetCanEverAffectNavigation(false);
   Part->SetGenerateOverlapEvents(false);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetCastShadow(false);
   Part->SetVisibility(false);
   Part->SetRelativeTransform(FTransform(FVector(32.4,0,-53.74+F.Deck.CastRig.StandOffset)).GetRelativeTransform(F.Deck.CastRig.StageRoot));
   Part->RegisterComponent();
   Slot=Part;
  }
  return Slot.Get();
 };
 const bool Changed=!Medal.IsValid()||Id!=MedalId;
 auto* Pin=Attach(Medal);
 if(Changed){
  FluxLoadMesh(Pin,FString::Printf(TEXT("calling%02d"),Id));
  Inserted=MedalId==INDEX_NONE?-1.f:F.Clock;
  MedalId=Id;
 }
 const bool Visible=Pin->GetNumSections()>0;
 if(Pin->IsVisible()!=Visible)Pin->SetVisibility(Visible);
 if(Inserted>=0.f){
  const float T=F.Tune[6]>.5f?FMath::Clamp((F.Clock-Inserted)*3.5f,0.f,1.f):1.f;
  const float Ease=(1.f-T)*(1.f-T);
  Pin->SetRelativeTransform(FTransform(FRotator(0,0,-7*Ease),FVector(32.4+.45*Ease,0,-53.74+F.Deck.CastRig.StandOffset)).GetRelativeTransform(F.Deck.CastRig.StageRoot));
  if(T>=1.f)Inserted=-1;
 }
 const int32 Rank=Visible?FMath::Clamp(F.P->ClassCrest(),0,3):0;
 if(Rank>0){
  const bool Reload=Grade!=Rank||!Chevrons.IsValid();
  auto* Bars=Attach(Chevrons);
  if(Reload)FluxLoadMesh(Bars,FString::Printf(TEXT("calling_crest%d"),Rank));
  const bool Present=Bars->GetNumSections()>0;
  if(Bars->IsVisible()!=Present)Bars->SetVisibility(Present);
 }else if(auto* Bars=Chevrons.Get()){
  if(Bars->IsVisible())Bars->SetVisibility(false);
 }
 Grade=Rank;
}

void FDisplay::Show(AField& F,int32 Hero)
{
 Insignia(F,Hero);
 if(Pilot!=Hero){Plates.Reset();Shown=Standard;Pilot=Hero;}
 if(!Crew::Valid(Hero)||!F.P)return;
 auto& Deck=F.Deck;
 const int Id=Deck.Fitting?Safe(Preview):Read(F.P->OutfitIds,Hero);
 if(Id==Shown)return;
 if(Plates.IsEmpty()){
  Gather(F.DisplayGun.Get());
  Gather(Deck.Cuirass.Get());
  if(Deck.Portrait.Active==Hero){
   for(const auto& C:Deck.Portrait.Part)Gather(C.Get());
  }else if(Afterimage::Available(Hero)){
   Gather(Deck.Drive.Get());
   for(int32 J=Afterimage::UpperL;J<(Deck.CastRig.Whole?Afterimage::JointCount:Afterimage::Waist);++J)Gather(Deck.CastRig.Part[J].Get());
  }
 }
 const FPattern Pattern(Id);
 UMaterialInterface* Original=Id==Standard?FluxLacquer::FPanel(TEXT("deck_original")).Parent:nullptr;
 for(const FPlate& Plate:Plates){
  auto* Part=Plate.Part.Get();
  if(!Part||Plate.Section<0||Plate.Section>=Part->GetNumSections())continue;
  auto* MID=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Plate.Section));
  if(!MID)continue;
  const bool Custom=Plate.Lacquer&&MID->K2_GetTextureParameterValue(TEXT("OutfitTile"))!=nullptr;
  if(Id==Standard){
   if(Custom&&Original){
    MID=UMaterialInstanceDynamic::Create(Original,Part);
    if(!MID)continue;
    Part->SetMaterial(Plate.Section,MID);
    MID->SetVectorParameterValue(TEXT("Surface"),Plate.Surface);
    if(auto* Weave=OperatorModels::Cloth())MID->SetTextureParameterValue(TEXT("LacquerTile"),Weave);
   }
   MID->SetVectorParameterValue(TEXT("Color"),Plate.Source);
   continue;
  }
  FPatina Patina(Id,Plate.Source.ToFColorSRGB(),Plate.Surface,false);
  if(Part==Deck.Cuirass.Get()){
   // Keep the armor's own color block and silhouette recognizable.
   Patina.Dye=Patina.Dye*.92f+Plate.Source*.08f;
   Patina.Print=Patina.Print*.94f+Plate.Source*.06f;
   Patina.Settings.B*=.79f;
  }
  if(Plate.Lacquer&&Pattern.Material){
   if(!Custom){
    MID=UMaterialInstanceDynamic::Create(Pattern.Material,Part);
    if(!MID)continue;
    Part->SetMaterial(Plate.Section,MID);
   }
   Patina.Apply(*MID,Pattern.Tile);
  }else{
   MID->SetVectorParameterValue(TEXT("Color"),Patina.Dye);
   if(Custom)MID->SetVectorParameterValue(TEXT("Tailor"),FLinearColor(1,0,0,1));
  }
 }
 if(Deck.Cuirass.IsValid()&&Deck.Cuirass->IsVisible())PlateCustom=Id!=Standard;
 Shown=Id;
}


void FDisplay::Input(AField& F,APlayerController& PC)
{
 if(!F.P||!F.Deck.Fitting||!F.Deck.Dressed)return;
 auto Press=[&](FKey Button,FKey Key){
  return PC.WasInputKeyJustPressed(Key)||(!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(Button));
 };
 const auto& Mouse=F.Pointer;
 int Choice=Preview;
 const int Advance=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E)||PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-
                   int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q)||PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
 if(Advance)Choice=Cycle(Choice,Advance);
 for(int I=0;I<Count;++I)if(Mouse.Hit(36+54*I,475,50,42))Choice=I;
 if(Choice!=Preview){
  Preview=Choice;
  FluxSoundAtGain(F.GetWorld(),FluxAcoustic::Navigation,.63f);
  return;
 }
 const bool Confirm=Press(EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter)||
                    PC.WasInputKeyJustPressed(EKeys::SpaceBar)||Mouse.Hit(36,571,374,42);
 if(!Confirm||!Writable(F))return;
 if(Equip(F.P->OutfitIds,F.P->Hero,Preview)||F.SaveFail){
  F.Store();
  FluxSound(F.GetWorld(),F.SaveFail?FluxAcoustic::Navigation:91);
 }
}

void FDisplay::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 if(!F.P)return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Tint){
  HUD.DrawRect(Tint,X0+X*U,Y0+Y*U,W*U,H*U);
 };
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor Tint,bool Center=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,Tint,Center);
 };
 const FLinearColor Ink(.003f,.009f,.019f),Grid(.061f,.108f,.165f),Soft(.53f,.71f,.83f),
     White(.96f,.99f,1),Mint(.16f,.95f,.81f),Gold(1,.63f,.19f);
 const int Id=Safe(Preview),Active=Worn(F.P.Get());
 const auto& Outfit=Livery[Id];
 const bool Enabled=Writable(F),Change=Id!=Active,Retry=Enabled&&F.SaveFail&&!Change;
 Label(FString::Printf(TEXT("OUTFITS    /    %s"),Crew::Name(F.P->Hero)),36,450,16,Soft);
 Label(TEXT("LB  RB  /  Q  E"),340,450,16,White,true);
 for(int I=0;I<Count;++I){
  const float X=36+54*I;
  const auto& Palette=Livery[I];
  const bool Hover=F.Pointer.Over(X,475,50,42);
  Box(X,475,50,42,I==Id?White:Hover?Soft:Grid);
  Box(X+2,477,46,38,Ink);
  Box(X+4,479,42,34,I?RGB(Palette.Base):Crew::Color(F.P->Hero)*.67f);
  Box(X+4,501,42,12,RGB(Palette.Print));
  Box(X+30,479,6,34,RGB(Palette.Foil));
  if(I==Active)Box(X+12,520,26,3,Mint);
 }
 Label(FString(ANSI_TO_TCHAR(Outfit.Name)),36,530,22,White);
 Label(FString(ANSI_TO_TCHAR(Outfit.Motif)),323,536,15,Soft,true);
 const bool Hot=F.Pointer.Over(36,571,374,42);
 const auto Tint=!Enabled?Soft:Retry?Gold:Change?(Hot?White:Mint):Mint;
 Box(36,571,374,42,Enabled&&(Change||Retry)?Tint:Grid);
 const TCHAR* Caption=!Enabled?TEXT("PREVIEW ONLY"):Retry?TEXT("A  /  ENTER     Retry save"):
                      Change?TEXT("A  /  ENTER     Equip outfit"):TEXT("EQUIPPED");
 Label(Caption,223,581,17,Enabled&&(Change||Retry)?Ink:Tint,true);
}
}

