#include "Field.h"
#include "SilverLayer.h"
#if !UE_BUILD_SHIPPING
#include "Finish.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// Isolated input through the live finish studio. One fixture with no clears,
// one with a single Heroic win, then all three. The campaign stays at 16.
void FluxPassageMetal(AField& F,float Previous)
{
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  FKey Press;
  float Last=0;
  int Step=0,Views=0,Tests=0;
  bool Done=false;
 };
 static FRun R;
 if(Previous<=0||R.Owner.Get()!=&F){R=FRun{};R.Owner=&F;}
 if(R.Done||F.Clock<.31f)return;
 const bool Basic=FParse::Param(FCommandLine::Get(),TEXT("ClassicPassageMetal"));
 const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](const TCHAR* Issue){
  R.Done=true;
  if(Issue){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("PassageMetal FAIL %s step=%d pick=%d checks=%d views=%d"),Issue,R.Step,F.StyleView,R.Tests,R.Views);
  }else{
   UE_LOG(LogTemp,Display,TEXT("PassageMetal complete PASS classic=%d checks=%d views=%d"),int(Basic),R.Tests,R.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||!PC||!F.P||F.Practice||F.Proof.Active||F.Story||F.Clock>15.f||
   !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))){
  Stop(TEXT("isolated visual test or timeout"));return;
 }
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Input=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 if(R.Press.IsValid()&&F.Clock-R.Last>.072f){Input(R.Press,false);R.Press=FKey();}
 if(F.Clock-R.Last<.31f||FScreenshotRequest::IsScreenshotRequested())return;
 auto Next=[&](FKey Key=FKey()){
  R.Last=F.Clock;++R.Step;R.Press=Key;
  if(Key.IsValid())Input(Key,true);
 };
 auto Check=[&](bool Good,const TCHAR* Why){
  if(!Good)Stop(Why);else ++R.Tests;
  return Good;
 };
 auto View=[&](const TCHAR* Key){
  ++R.Views;
  if(!Shots)return;
  const FString Stem=Basic?TEXT("MetalBasic"):TEXT("MetalPassage");
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Stem+Key+TEXT(".png")),false,false);
 };
 auto& P=*F.P;
 const FKey Accept=EKeys::Gamepad_FaceButton_Bottom,Right=EKeys::Gamepad_DPad_Right;
 const int First=SkyRuns::Coats;
 auto Surface=[&](UProceduralMeshComponent* Mesh){
  if(!Mesh||!Mesh->GetNumSections())return false;
  const FString Want=FluxSilver::Enabled()?
    FluxSilver::Path(Basic?FluxSilver::ECoat::Steel:FluxSilver::ECoat::Award):
    Basic?TEXT("/Game/Finish/M_Workshop.M_Workshop"):TEXT("/Game/Finish/M_Passage.M_Passage");
  int Matches=0;
  for(int I=0;I<Mesh->GetNumSections();++I){
   auto* M=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(I));
   if(!M||!M->GetMaterial()||M->GetMaterial()->GetPathName()!=Want)continue;
   auto* Map=Cast<UTexture2D>(M->K2_GetTextureParameterValue(TEXT("WorkshopTile")));
   if(!Map||Map->GetPathName()!=TEXT("/Game/Finish/T_Lacquer.T_Lacquer")||Map->SRGB||Map->GetSizeX()!=4096||
      !FMath::IsNearlyEqual(M->K2_GetScalarParameterValue(TEXT("WorkshopDepth")),1.f))return false;
   ++Matches;
  }
  UE_LOG(LogTemp,Display,TEXT("PassageMetal probe pick=%d expected=%s matches=%d"),F.StyleView,*Want,Matches);
  return Matches>0;
 };
 constexpr int Slot=0;
 auto On=[&](int K){return F.StyleView==First+K&&F.Menu&&F.DisplayGun&&F.DisplayGun->IsVisible()&&Surface(F.DisplayGun);};
 F.Spawn=900;F.Left=1;F.ToastTime=0;
 switch(R.Step){
 case 0:
  P.Owned={Slot};P.Equipped=Slot;P.JourneyId=1;P.Level=20;P.CampaignSeed=F.Seed=74001;P.Wave=5;
  P.Skins.Init(0,P.GunCount());P.PassageWins.Init(0,3);P.PassageGold.Init(0,3);
  F.Ready=F.Menu=true;F.Tree=F.Chart=F.HeroPage=false;F.Cursor=0;F.StyleView=F.ForgeRow=-1;
  F.Equip();Next(EKeys::Gamepad_LeftTrigger);break;
 case 1:
  if(!Check(F.StyleView==0&&F.DisplayGun->IsVisible()&&Enamel::Styles(&P)==First+4,TEXT("LT opens fifth row studio")))return;
  F.InspectYaw=15;Next(EKeys::Gamepad_DPad_Up);break;
 case 2:
  if(!Check(On(0)&&!Enamel::Owned(&P,First),TEXT("wrap up and locked surface")))return;
  View(TEXT("Locked"));Next(Accept);break;
 case 3:
  if(!Check(Enamel::Index(&P,Slot)==0&&P.Skins[Slot]==0,TEXT("preview cannot equip locked metal")))return;
  P.PassageWins[0]=P.PassageGold[0]=1;Next(Accept);break;
 case 4:
  if(!Check(On(0)&&Enamel::Index(&P,Slot)==First&&Surface(F.Weapon)&&!Enamel::Owned(&P,First+3),TEXT("one destination receipt")))return;
  View(TEXT("Cable"));Next(EKeys::Gamepad_DPad_Down);break;
 case 5:
  if(!Check(F.StyleView==0&&Enamel::Index(&P,Slot)==First,TEXT("wrap down without spending")))return;
  Next(EKeys::Left);break;
 case 6:
  if(!Check(On(3)&&!Enamel::Owned(&P,First+3),TEXT("keyboard wrap to locked set")))return;
  P.PassageWins[1]=P.PassageGold[1]=P.PassageWins[2]=P.PassageGold[2]=1;
  Next(EKeys::Gamepad_DPad_Left);break;
 case 7:
  if(!Check(On(2)&&Enamel::Owned(&P,First+2),TEXT("rain wire")))return;
  View(TEXT("Rain"));Next(EKeys::Left);break;
 case 8:
  if(!Check(On(1)&&Enamel::Owned(&P,First+1),TEXT("sun clock")))return;
  View(TEXT("Sun"));Next(Right);break;
 case 9:
  if(!Check(On(2),TEXT("right traversal")))return;
  Next(Right);break;
 case 10:
  if(!Check(On(3)&&Enamel::Owned(&P,First+3),TEXT("full tour gate")))return;
  Next(EKeys::Enter);break;
 case 11:{
  if(!Check(On(3)&&Enamel::Index(&P,Slot)==First+3&&Surface(F.Weapon),TEXT("matching receiver and preview")))return;
  TArray<uint8> Data;
  if(!Check(UGameplayStatics::SaveGameToMemory(&P,Data),TEXT("memory round trip")))return;
  auto* Clone=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(!Check(Clone!=nullptr,TEXT("load studio")))return;
  if(!Check(Enamel::Index(Clone,Slot)==First+3&&Enamel::Heroics(Clone)==7,TEXT("restored unlock")))return;
  for(int Mode:{0,2}){
   Clone->JourneyId=Mode;
   if(!Check(Enamel::Styles(Clone)==First&&Enamel::Index(Clone,Slot)==0&&
     Enamel::Browse(Clone,0,0,-1,0)==First-4,TEXT("campaign and swarm unaffected")))return;
  }
  View(TEXT("Star"));Next(EKeys::Gamepad_FaceButton_Right);break;
 }
 default:
  if(Check(F.StyleView<0&&F.Menu&&!F.DisplayGun->IsVisible()&&R.Views==5&&Surface(F.Weapon),TEXT("return to armory")))Stop(nullptr);
  break;
 }
}
#endif
