#include "Wardrobe.h"
#include "Field.h"
#include "Hero.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWardrobeMemoryTest,"Flux.Studio.Wardrobe",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::EngineFilter)
bool FFluxWardrobeMemoryTest::RunTest(const FString& Parameters)
{
 namespace W=FluxWardrobe;
 auto* P=NewObject<UFluxSave>();
 P->Hero=Crew::Kest;
 P->OutfitIds.Reset();
 P->Normalize();
 TestTrue(TEXT("Old profile starts in the artist's original outfit"),P->OutfitIds.Num()==Crew::Count&&W::Worn(P)==W::Standard);
 const float HP=P->MaxHP();
 const int32 Alloy=P->Alloy,Plate=P->Plate;
 const auto Skins=P->Skins;
 for(int I=0;I<Crew::Count;I++){
  const int Choice=1+(I%(W::Count-1));
  if(!TestTrue(TEXT("Independent operator outfit"),W::Equip(P->OutfitIds,I,Choice)&&W::Read(P->OutfitIds,I)==Choice))return false;
 }
 const auto Previous=P->OutfitIds;
 TestTrue(TEXT("Bad rows and duplicate confirmations are inert"),!W::Equip(P->OutfitIds,-1,1)&&
  !W::Equip(P->OutfitIds,Crew::Count,1)&&!W::Equip(P->OutfitIds,0,W::Count)&&!W::Equip(P->OutfitIds,0,Previous[0])&&
  Previous==P->OutfitIds);
 TestTrue(TEXT("Independent from equipment and character stats"),P->MaxHP()==HP&&P->Alloy==Alloy&&P->Plate==Plate&&P->Skins==Skins);
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("Serialize wardrobe into memory"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
 auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Read in-memory profile"),Copy))return false;
 Copy->Normalize();
 TestTrue(TEXT("All operator choices survive load and normalization"),Copy->OutfitIds==Previous&&W::Worn(Copy)==Previous[Crew::Kest]);
 Copy->OutfitIds[1]=255;Copy->OutfitIds.Add(3);Copy->Normalize();
 TestTrue(TEXT("Invalid IDs are contained to one operator"),Copy->OutfitIds.Num()==Crew::Count&&
    Copy->OutfitIds[0]==Previous[0]&&Copy->OutfitIds[1]==0&&Copy->OutfitIds[2]==Previous[2]&&Copy->OutfitIds[Crew::Kest]==Previous[Crew::Kest]);
 TestTrue(TEXT("Browse wraps"),W::Cycle(0,-1)==W::Count-1&&W::Cycle(W::Count-1,1)==0);
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// A replay fixture on the same in-memory, no-save path as the tailor trial.
// -FluxTrial -FluxTailor -FluxOutfits -NoGamepad -RenderOffscreen [-FluxShots]
void FluxOutfitTrial(AField& F,float Previous)
{
 namespace W=FluxWardrobe;
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  int32 Checks=0,Views=0;
  bool Done=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Done)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 const float T=F.Clock;
 auto& Dress=F.Deck.Wardrobe;
 const bool Classic=FParse::Param(Args,TEXT("ClassicWardrobe"))||FParse::Param(Args,TEXT("ClassicLacquer"))||
                    FParse::Param(Args,TEXT("NoSurfaceFinish"));
 auto Check=[&](bool OK,const TCHAR* Where){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;S.Done=true;
   UE_LOG(LogTemp,Error,TEXT("Outfits FAIL %s t=%.3f hero=%d choice=%d shown=%d worn=%d fitting=%d dressed=%d"),
          Where,T,Dress.Pilot,Dress.Preview,Dress.Shown,W::Worn(F.P.Get()),int(F.Deck.Fitting),int(F.Deck.Dressed));
   FPlatformMisc::RequestExit(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.TrialFail&&PC&&F.P&&
    !F.Dead&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&
    FParse::Param(Args,TEXT("FluxOutfits"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
    FParse::Param(Args,TEXT("RenderOffscreen"))&&T<13,TEXT("isolated fixture")))return;
 auto& P=*F.P;
 auto Due=[&](float At){return Previous<At&&T>=At;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float At,FKey K){
  if(Due(At)||Due(At+.078f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Due(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float At,float X,float Y){
  if(!Due(At))return;
  auto& M=F.Pointer;
  M.Synthetic=M.Inject=true;M.Width=2560;M.Height=1080;
  const float U=FMath::Min(M.Width/1280.f,M.Height/720.f);
  M.Px=M.Width*.5f+(X-640)*U;M.Py=M.Height*.5f+(Y-360)*U;
 };
 auto Snap=[&](int Index){
  ++S.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(
     FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Outfit%s%02d.png"),Classic?TEXT("Classic"):TEXT(""),Index),false,false);
 };
 auto Surface=[&](UProceduralMeshComponent* C,int Expected){
  if(!C||C->GetNumSections()<1)return false;
  int Count=0;
  for(int32 K=0;K<C->GetNumSections();++K){
   auto* MID=Cast<UMaterialInstanceDynamic>(C->GetMaterial(K));
   if(!MID)return false;
   auto* Tile=Cast<UTexture2D>(MID->K2_GetTextureParameterValue(TEXT("OutfitTile")));
   if(!Tile)continue;
   const bool bClassicThread=FParse::Param(FCommandLine::Get(),TEXT("ClassicThread"));
   constexpr int32 Width=2048;
   if(!Expected||Classic||Tile->GetSizeX()!=Width||Tile->GetSizeY()!=Width||Tile->SRGB||Tile->VirtualTextureStreaming)return false;
   static const TCHAR* const Suffix[]={TEXT(""),TEXT("Cerulean"),TEXT("Gilt"),TEXT("Mangrove"),TEXT("Arcadia"),TEXT("Kintsugi"),TEXT("Ember")};
   const FString TileName=FString::Printf(TEXT("%s%s"),bClassicThread?TEXT("T_Outfit"):TEXT("T_Op"),Suffix[Expected]);
   if(Tile->GetName()!=TileName||GetNameSafe(MID->GetMaterial())!=TEXT("M_Wardrobe"))return false;
   auto* Source=Cast<UTexture2D>(MID->K2_GetTextureParameterValue(TEXT("LacquerTile")));
   if(!Source||Source->GetSizeX()!=4096||Source->GetSizeY()!=4096||Source->SRGB||
      Source->GetName()!=(bClassicThread?TEXT("T_Lacquer"):TEXT("T_OpWeave")))return false;
   const auto Tailor=MID->K2_GetVectorParameterValue(TEXT("Tailor"));
   if(Tailor.R<=.5f||Tailor.R>2.f||Tailor.B<=0.f||Tailor.B>1.f)return false;
   const auto* Part=C->GetProcMeshSection(K);
   if(!Part||Part->ProcVertexBuffer.IsEmpty())return false;
   for(const auto& Vertex:Part->ProcVertexBuffer){
    const auto& Axis=Vertex.Tangent.TangentX;
    if(!Axis.IsNormalized()||FMath::Abs(Axis|Vertex.Normal)>.0001)return false;
   }
   Count++;
  }
  return !Expected||Classic||Count>0;
 };
 if(Previous<=0){
  P.OutfitIds.Init(0,Crew::Count);
  W::Equip(P.OutfitIds,Crew::Count-1,W::Kintsugi);
  P.Hero=0;P.PlateStock.Init(6,UndertowPlate::Count);P.Level=30;
  P.Plate=0;P.Lining=0;P.Alloy=1100;F.Tune[6]=0;
 }
 F.Spawn=999;
 for(auto& Enemy:F.Bots){Enemy.Stun=99;Enemy.Attack=99;}
 Key(.45f,EKeys::Gamepad_LeftShoulder);
 if(Due(.76f)){
  if(!Check(F.Deck.Selected==Crew::Count-1&&P.Hero==0&&Dress.Shown==W::Kintsugi&&
   Surface(F.DisplayGun.Get(),W::Kintsugi)&&Surface(F.Deck.Drive.Get(),W::Kintsugi)&&
   Surface(F.Deck.Cuirass.Get(),W::Kintsugi),TEXT("successor title outfit")))return;
  Snap(8);
 }
 Key(.91f,EKeys::Gamepad_RightShoulder);
 if(Due(1.19f)&&!Check(F.Deck.Selected==0&&Dress.Shown==W::Standard&&
            Surface(F.Deck.Cuirass.Get(),0),TEXT("same plate on second operator")))return;
 Key(1.38f,EKeys::Gamepad_FaceButton_Bottom);
 Key(1.70f,EKeys::Gamepad_DPad_Left);
 Key(1.91f,EKeys::Gamepad_LeftThumbstick);
 Key(2.13f,EKeys::Gamepad_RightThumbstick);
 Key(2.40f,EKeys::Gamepad_FaceButton_Top);
 if(Due(2.65f)){
  if(!Check(F.Deck.Dressed&&F.Deck.Fitting&&Dress.Shown==0&&Surface(F.DisplayGun.Get(),0),TEXT("original finish")))return;
  Snap(0);
 }
 Key(2.79f,EKeys::Gamepad_LeftShoulder);
 if(Due(3.01f)&&!Check(Dress.Shown==W::Ember&&!W::Worn(&P),TEXT("wrap without equip")))return;
 Key(3.15f,EKeys::Gamepad_RightShoulder);
 if(Due(3.39f)&&!Check(!Dress.Shown&&!W::Worn(&P)&&Surface(F.DisplayGun.Get(),0),TEXT("restore original material")))return;
 for(int I=1;I<W::Count;++I){
  const float Mark=3.55f+(I-1)*.52f;
  if(I==W::Mangrove)Click(Mark,59+54*I,492);
  else Key(Mark,I%2?EKeys::E:EKeys::Gamepad_RightShoulder);
  if(Due(Mark+.29f)){
   if(!Check(F.Deck.Dressed&&F.Deck.Fitting&&Dress.Pilot==P.Hero&&P.Hero==0&&
     Dress.Preview==I&&Dress.Shown==I&&!W::Worn(&P)&&!Dress.Plates.IsEmpty()&&
     P.Plate==0&&P.Lining==0&&P.Alloy==1100,TEXT("preview without equip or spend")))return;
   auto DressedPart=[&](UProceduralMeshComponent* C,const TCHAR* Label){
    return Check(C&&C->IsVisible()&&C->IsRegistered()&&Surface(C,I),Label);
   };
   if(!DressedPart(F.DisplayGun.Get(),TEXT("body finish and tangents"))||
      !DressedPart(F.Deck.Cuirass.Get(),TEXT("armor finish and tangents")))return;
   // The Keel torso is the display receiver itself. In this rig the old
   // chest component is either absent or left hidden from an earlier pilot.
   const auto& Rig=F.Deck.CastRig;
   if(Afterimage::Keel(P.Hero)){
    if(!Check(Rig.Last==P.Hero&&!Rig.Whole&&F.Deck.Portrait.Active==INDEX_NONE,TEXT("fitting rig active"))||
       !DressedPart(F.Deck.Drive.Get(),TEXT("head finish and tangents"))||
       !DressedPart(Rig.Part[Afterimage::UpperL].Get(),TEXT("left arm finish and tangents"))||
       !DressedPart(Rig.Part[Afterimage::UpperR].Get(),TEXT("right arm finish and tangents")))return;
   }else if(!Check(F.Deck.Portrait.Active==P.Hero,TEXT("legacy fitting rig active"))||
            !DressedPart(F.Deck.Portrait.Part[0].Get(),TEXT("legacy chest finish and tangents")))return;
   Snap(I);
  }
 }
 Click(6.67f,150,590);
 if(Due(6.88f)&&!Check(W::Worn(&P)==W::Ember,TEXT("ultrawide click equips")))return;
 Key(7.02f,EKeys::Q);
 Key(7.29f,EKeys::Gamepad_FaceButton_Right);
 if(Due(7.48f)&&!Check(W::Worn(&P)==W::Ember&&!F.Deck.Visible&&Dress.Plates.IsEmpty(),TEXT("revert unconfirmed preview")))return;
 Key(7.61f,EKeys::I);
 Key(7.89f,EKeys::C);
 if(Due(8.16f)&&!Check(Dress.Shown==W::Ember&&Dress.Preview==Dress.Shown,TEXT("reopen worn look")))return;
 Key(8.29f,EKeys::Gamepad_LeftShoulder);
 Key(8.53f,EKeys::Gamepad_FaceButton_Bottom);
 if(Due(8.74f)&&!Check(W::Worn(&P)==W::Kintsugi&&W::Read(P.OutfitIds,1)==0&&
             W::Read(P.OutfitIds,Crew::Count-1)==W::Kintsugi,TEXT("pad confirmation and isolated pilots")))return;
 Key(8.88f,EKeys::Gamepad_FaceButton_Right);
 Key(9.10f,EKeys::Escape);
 Key(9.37f,EKeys::Escape);
 Key(9.66f,EKeys::Gamepad_Special_Right);
 if(Due(10.23f)){
  if(!Check(!F.Menu&&F.Weapon->IsVisible()&&!F.Deck.Visible&&P.Alloy==1100&&P.Plate==0&&
   Surface(F.HandParts[FFluxHandRig::LeftSleeve].Get(),W::Kintsugi)&&
   Surface(F.HandParts[FFluxHandRig::Right].Get(),W::Kintsugi),TEXT("return to play with matching gloves")))return;
  Snap(9);
 }
 if(Due(10.52f)){
  S.Done=true;
  UE_LOG(LogTemp,Display,TEXT("Outfits complete PASS checks=%d views=%d classic=%d saves=0"),S.Checks,S.Views,int(Classic));
  FPlatformMisc::RequestExit(false);
 }
}
#endif


#if !UE_BUILD_SHIPPING
// -FluxTrial -FluxTailor -FluxMedals -NoGamepad -RenderOffscreen [-FluxShots]
void FluxMedalTrial(AField& F,float Previous)
{
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UProceduralMeshComponent> Pin,Bars;
  int Shown=0,Grades=0;
  bool Done=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Done)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 const float T=F.Clock;
 auto& D=F.Deck.Wardrobe;
 auto Check=[&](bool OK,const TCHAR* Where){
  if(!OK){
   F.TrialFail=true;S.Done=true;
   UE_LOG(LogTemp,Error,TEXT("Medals FAIL %s t=%.3f class=%d grade=%d shown=%d"),Where,T,D.MedalId,D.Grade,S.Shown);
   FPlatformMisc::RequestExit(false);
  }
  return OK;
 };
 // Compare the exact number of triangles in each approved callingNN.tri relief.
 // A partial import or a placeholder should fail even if the pin looks plausible.
 constexpr int PinFaces[]={
  1424,1192,1450,1666,2144,1372,1328,1770,1918,1818,1208,1806,
  2858,1747,1808,1710,1486,1302,1334,1572,2014,1980,1882,1086,
  1738,1152,1200,1152,1346,1264,1238,1064,1596,1142,1498,1136,
  1258,1426,1102,1368,1244,1592,1378,1234,1180,1280,1286,1664,
  1526,1319,1086,1838,1258,1210,1256,1102,1210,1006,1220,1166,
  1172,1046,1138,1354,1022,1030,1286,1248,1170,1152,1040,1170,
  1195,1346,1224,1268,1400,1436,1024,1184,1606,1240,1600,994,
  1418,1344,1366,1538,1324,1312,1744,1450,1532,1268,1966,1494,
#include "VocationSeasPins.inl"
 };
 static_assert(UE_ARRAY_COUNT(PinFaces)==FluxClasses::Count);
 constexpr float End=.28f+.33f*float(FluxClasses::Count);
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.TrialFail&&PC&&F.P&&
    !F.Dead&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&
    FParse::Param(Args,TEXT("FluxMedals"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
    FParse::Param(Args,TEXT("RenderOffscreen"))&&T<End+4.f,TEXT("isolated fixture")))return;
 auto& P=*F.P;
 auto Due=[&](float At){return Previous<At&&T>=At;};
 auto Snap=[&](int Index){
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(
     FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Medal%02d.png"),Index),false,false);
 };
 auto Bound=[&](UProceduralMeshComponent* Part,int Low,int High){
  if(!Part||!Part->IsVisible()||!Part->IsRegistered()||Part->IsCollisionEnabled()||
     Part->GetAttachParent()!=F.DisplayGun.Get()||Part->GetNumSections()<2||Part->GetNumSections()>12||
     Part->GetRelativeTransform().ContainsNaN())return false;
  int Triangles=0;
  for(int I=0;I<Part->GetNumSections();++I){
   auto* Shape=Part->GetProcMeshSection(I);
   if(!Shape||Shape->ProcIndexBuffer.IsEmpty()||!Part->GetMaterial(I))return false;
   Triangles+=Shape->ProcIndexBuffer.Num()/3;
  }
  return Triangles>=Low&&Triangles<=High;
 };
 if(Previous<=0){
  F.Tune[6]=0;P.Level=300;P.Hero=0;P.Equipped=0;
  P.PlateStock.Init(6,UndertowPlate::Count);P.Plate=5;P.Lining=0;
  P.Vocation.Experience.Init(0,FluxClasses::Count);
 }
 for(int I=0;I<FluxClasses::Count;I++){
  const float Start=.28f+.33f*I;
  if(Due(Start)&&!Check(P.ChooseCalling(I,0),TEXT("class activation")))return;
  if(Due(Start+.22f)){
   auto* Pin=D.Medal.Get();
   if(!I)S.Pin=Pin;
   if(!Check(D.MedalId==I&&P.Calling()==I&&Pin==S.Pin.Get()&&Bound(Pin,PinFaces[I],PinFaces[I])&&
       Pin->GetRelativeRotation().IsNearlyZero()&&D.Grade==0,TEXT("complete class display")))return;
   if(I==0||I==9||I==13||I==17||I==22||I==23||I==47||I==83||I==95)Snap(I);
   ++S.Shown;
  }
 }
 for(int I=0;I<4;++I){
  const float Start=End+I*.41f;
  const int Rank[]={5,15,30,1};
  if(Due(Start)){
   if(!Check(P.ChooseCalling(0,0),TEXT("restore class")))return;
   P.Vocation.Experience[0]=FluxMastery::Target(Rank[I]);
  }
  if(Due(Start+.24f)){
   const int Grade=(I+1)%4;
   auto* Bars=D.Chevrons.Get();
   if(!I)S.Bars=Bars;
   if(!Check(D.Grade==Grade&&P.ClassCrest()==Grade&&Bars&&Bars==S.Bars.Get()&&
     (Grade?Bound(Bars,400,820):!Bars->IsVisible()),TEXT("earned rank bars")))return;
   if(Grade){++S.Grades;Snap(FluxClasses::Count+I);}
  }
 }
 const float Deploy=End+1.82f;
 if(Due(Deploy)||Due(Deploy+.08f)){
  const auto ID=FInputDeviceId::CreateFromInternalId(0);
  PC->InputKey(FInputKeyEventArgs(nullptr,ID,EKeys::Gamepad_FaceButton_Bottom,
               Due(Deploy)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 }
 if(Due(Deploy+.35f)){
  if(!Check(!F.Deck.Visible&&S.Pin.IsValid()&&!S.Pin->IsVisible()&&S.Bars.IsValid()&&!S.Bars->IsVisible()&&
            S.Shown==FluxClasses::Count&&S.Grades==3,TEXT("no display components during play")))return;
  S.Done=true;
  UE_LOG(LogTemp,Display,TEXT("Medals complete PASS classes=%d grades=%d pooled=2 saves=0"),S.Shown,S.Grades);
  FPlatformMisc::RequestExit(false);
 }
}
#endif

