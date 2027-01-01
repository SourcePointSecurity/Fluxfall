#include "ArsenalBook.h"
#include "GearStudio.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Finish.h"
#include "ArmoryPointer.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// Transient-only input replay. Add -FluxGearCatalog to exercise every gun,
// all 360 melee items and every plate both on and off the operator.
void FluxGearTrial(AField& F,float Previous)
{
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  int Checks=0,Guns=0,Edges=0,Plates=0,Ammo=0;
  float Still=0;
  bool Done=false;
  TArray<uint8> Baseline;
  TSet<int32> Families;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Done)return;
 const auto* Args=FCommandLine::Get();
 const bool Catalog=FParse::Param(Args,TEXT("FluxGearCatalog"));
 constexpr float SweepStart=10.71f;
 constexpr int SweepTicks=Arsenal::End+EdgeLaw::Count+2*UndertowPlate::Count;
 constexpr float SweepDeadline=SweepStart+SweepTicks*.05f+3.f;
 auto* PC=Cast<APlayerController>(F.GetController());
 const float T=F.Clock;
 auto& G=F.GearStudio;
 auto Test=[&](bool OK,const TCHAR* Why){
  ++S.Checks;
  if(!OK){
   S.Done=true;F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("GearStudio FAIL t=%.3f %s active=%d shown=%d index=%d coat=%d row=%d melee=%d armor=%d hero=%d"),
    T,Why,int(G.Active),G.Shown,G.Index,G.Paint,F.Cursor,int(F.Blades.Open),int(F.Ward.Active),int(F.HeroPage));
   FPlatformMisc::RequestExit(false);
  }
  return OK;
 };
 if(!Test(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.TrialFail&&PC&&F.P&&
    !F.Dead&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&
    FParse::Param(Args,TEXT("FluxGearStudio"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
    FParse::Param(Args,TEXT("RenderOffscreen"))&&T<(Catalog?SweepDeadline:SweepStart+1.f),TEXT("isolated fixture")))return;
 auto& P=*F.P;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Due=[&](float At){return Previous<At&&T>=At;};
 auto Key=[&](float At,FKey K){
  if(Due(At)||Due(At+.074f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Due(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float At,float X,float Y){
  if(!Due(At))return;
  auto& M=F.Pointer;
  M.Synthetic=M.Inject=true;M.Width=2560;M.Height=1080;
  const float U=FMath::Min(M.Width/1280.f,M.Height/720.f);
  M.Px=M.Width*.5f+(X-640)*U;M.Py=M.Height*.5f+(Y-360)*U;
 };
 auto Snap=[&](int Index){
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(
    FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Gear%02d.png"),Index),false,false);
 };
 auto Pack=[&](){TArray<uint8> Data;UGameplayStatics::SaveGameToMemory(&P,Data);return Data;};
 auto Ready=[&](int Id,bool IsBlade){
  if(!Test(G.Active&&F.Menu&&G.HasArt&&G.Shown==Id&&G.Item(F)==Id&&G.Blade()==IsBlade&&!FluxShelf::Active(F)&&
    G.Stage.Active&&G.Stage.Limits.IsValid&&G.Stage.Rim.IsValid()&&F.DisplayGun->IsVisible()&&!F.Weapon->IsVisible()&&
    !F.DisplayGun->GetRelativeTransform().ContainsNaN()&&F.DisplayGun->GetRelativeScale3D().X>.0001&&
    !F.DisplayGun->IsCollisionEnabled()&&F.DisplayGun->GetNumSections()>0,TEXT("visible assembly")))return false;
  if(IsBlade)return Test(G.Stage.Parts[0].Get()==nullptr,TEXT("melee uses no firearm sockets"));
  if(!Test(G.Stage.Showing==P.Bench.Get(Id),TEXT("mounted weapon draft")))return false;
  for(auto& Link:G.Stage.Parts){
   auto* Part=Link.Get();
   if(!Test(Part&&!Part->IsCollisionEnabled()&&!Part->CastShadow&&Part->GetAttachParent()==F.DisplayGun&&
    !Part->GetRelativeTransform().ContainsNaN()&&(!Part->IsVisible()||Part->GetNumSections()>0),TEXT("safe socket")))return false;
  }
  return true;
 };
 auto Closed=[&](){
  return Test(!G.Active&&!G.Stage.Active&&!G.Stage.Rim.IsValid()&&!F.DisplayGun->IsVisible()&&F.Weapon->IsVisible()&&
             F.Ammo==S.Ammo&&P.Equipped==0&&P.Edges.Worn()==0&&P.Plate==0&&F.Eye->FieldOfView>85,TEXT("restored held gear"))&&
         Test(Pack()==S.Baseline,TEXT("profile unchanged"));
 };
 if(Due(.14f)){
  P.PlateStock.Init(6,UndertowPlate::Count);P.Plate=0;P.Lining=0;P.Hero=0;P.Level=72;
  for(int I=0;I<P.GunCount();++I)P.Owned.AddUnique(I);
  P.Edges.Repair();P.Bench.Repair(P);P.Bench.Range();
  using namespace BenchRules;
  if(!Test(P.Bench.Fit(P,0,Set(Set(0x122332,Optic,8),Reticle,8)),TEXT("test equipment")))return;
  F.Equip();
 }
 F.Spawn=999;
 for(auto& Enemy:F.Bots){Enemy.Stun=99;Enemy.Attack=99;}
 Key(.28f,EKeys::Gamepad_FaceButton_Bottom);
 Key(.58f,EKeys::Gamepad_Special_Right);
 if(Due(.76f)){
  if(!Test(FluxShelf::Active(F)&&F.Cursor==0,TEXT("armory")))return;
  S.Ammo=F.Ammo;S.Baseline=Pack();Snap(0);
 }
 Click(.86f,640,232);
 if(Due(1.07f)){if(!Ready(0,false))return;Snap(1);}
 Key(1.17f,EKeys::Gamepad_RightShoulder);Key(1.17f,EKeys::Gamepad_FaceButton_Bottom);
 Key(1.41f,EKeys::Gamepad_FaceButton_Left);
 if(T>1.48f&&T<1.91f){
  for(const auto K:{EKeys::Gamepad_RightX,EKeys::Gamepad_RightY})
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,T<1.81f?.75f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 }
 if(Due(1.98f)){
  if(!Ready(1,false)||!Test(G.Zoom>.9f&&G.Tilt>7&&G.Yaw>94&&!G.Spin&&F.Cursor==0,TEXT("rotate and zoom")))return;
  Snap(2);
 }
 Key(2.08f,EKeys::Gamepad_FaceButton_Top);
 if(Due(2.29f)&&(!Ready(0,false)||!Test(G.Compare&&G.Index==1,TEXT("compare mounted"))))return;
 Click(2.37f,973,658);Click(2.56f,973,658);
 if(Due(2.74f)&&(!Closed()||!Test(FluxShelf::Active(F)&&F.Cursor==1,TEXT("highlight only"))))return;
 Key(2.88f,EKeys::Gamepad_LeftTrigger);Key(3.10f,EKeys::Gamepad_DPad_Right);
 Key(3.32f,EKeys::Gamepad_FaceButton_Left);
 if(Due(3.53f)&&(!Ready(1,false)||!Test(G.Paint==1&&!P.Skins[1],TEXT("unapplied finish"))))return;
 Key(3.69f,EKeys::Gamepad_FaceButton_Right);
 if(Due(3.87f)&&!Test(!G.Active&&F.StyleView==1&&F.DisplayGun->IsVisible()&&!P.Skins[1],TEXT("finish restored")))return;
 Key(3.98f,EKeys::Gamepad_FaceButton_Right);
 Click(4.21f,302,64);
 if(Due(4.38f)){
  if(!Test(F.Blades.Open&&!G.Active,TEXT("melee locker")))return;
  Snap(3);
 }
 Key(4.47f,EKeys::Gamepad_LeftTrigger);Key(4.72f,EKeys::Gamepad_DPad_Down);Key(4.96f,EKeys::Gamepad_RightShoulder);
 if(Due(5.16f)){if(!Ready(13,true))return;Snap(4);}
 Key(5.25f,EKeys::Gamepad_RightThumbstick);
 if(Due(5.42f)&&!Test(!G.Spin&&G.Yaw==84&&G.Tilt==0,TEXT("reset framing")))return;
 Key(5.55f,EKeys::Gamepad_FaceButton_Bottom);
 if(Due(5.74f)&&(!Closed()||!Test(F.Blades.Open&&F.Blades.Choice==13&&F.Blades.Family==1,TEXT("preview locked blade"))))return;
 Key(5.85f,EKeys::Escape);Key(6.06f,EKeys::Gamepad_RightThumbstick);
 Key(6.28f,EKeys::Gamepad_LeftThumbstick);Key(6.51f,EKeys::Gamepad_RightThumbstick);
 Key(6.72f,EKeys::Gamepad_RightShoulder);Key(6.94f,EKeys::U);
 if(Due(7.12f)){
  if(!Test(F.Deck.Fitting&&!F.Deck.Dressed&&F.Deck.PlateMatch&&F.Ward.Row==1&&P.Plate==0,TEXT("compare plate")))return;
  Snap(5);
 }
 Key(7.24f,EKeys::U);Key(7.44f,EKeys::Gamepad_FaceButton_Left);
 if(Due(7.68f)&&!Test(!F.Deck.PlateMatch&&F.Deck.PlateFocus>.83f,TEXT("plate zoom")))return;
 Key(7.82f,EKeys::Gamepad_FaceButton_Top);
 if(Due(8.04f)){
  if(!Test(F.Deck.Dressed&&F.Deck.Fitted==1&&P.Plate==0,TEXT("operator preview")))return;
  Snap(6);
 }
 Key(8.15f,EKeys::Escape);Key(8.36f,EKeys::Escape);Key(8.57f,EKeys::Escape);
 if(Due(8.75f)){
  if(!Closed()||!Test(FluxShelf::Active(F),TEXT("back to armory")))return;
  F.Tune[6]=0;
 }
 Key(8.86f,EKeys::Z);
 if(Due(9.05f)){if(!Ready(P.Equipped,false))return;S.Still=G.Yaw;}
 Key(9.16f,EKeys::U);
 if(Due(9.39f)&&!Test(!G.Spin&&G.Yaw==S.Still,TEXT("reduced motion")))return;
 // The preview must not consume the user's selection or equip a locked
 // variant. This also exercises the reduced-motion default without media.
 Key(9.45f,EKeys::Gamepad_RightTrigger);
 if(Due(9.63f)){
  if(!Test(F.Reel.Active&&F.Reel.Paused&&F.Reel.Chosen==FReel::Gun(0)&&!F.Reel.Hint.IsEmpty()&&
     F.Reel.Heading.Contains(P.Gun(0).Name)&&G.Active,TEXT("gun family demonstration")))return;
  if(F.Reel.Count()>0)Snap(7);
 }
 Key(9.72f,EKeys::Gamepad_FaceButton_Right);
 if(Due(9.91f)){
  if(!Test(!F.Reel.Active&&G.Yaw==S.Still,TEXT("preserve orientation"))||!Ready(0,false))return;
  G.End(F);F.Blades.Show(F,*PC,true);G.Enter(F,*PC,FGearStudio::ESource::Melee);
  G.Index=13;G.Show(F);G.Pose(F,.03f);
 }
 Click(10.07f,764,655);
 if(Due(10.26f)){
  if(!Test(F.Reel.Active&&F.Reel.Paused&&F.Reel.Chosen==FReel::Edge(1)&&
    F.Reel.Hint.Contains(EdgeText::Trait(1))&&F.Reel.Heading.Contains(EdgeText::Family(1))&&
    !P.Edges.Owned(13),TEXT("locked melee demonstration")))return;
  if(F.Reel.Count()>0)Snap(8);
 }
 Key(10.36f,EKeys::Escape);
 if(Due(10.55f)){
  if(!Test(!F.Reel.Active,TEXT("return from locked example"))||!Ready(13,true))return;
  G.End(F);F.Blades.End(F,*PC);G.Enter(F,*PC,FGearStudio::ESource::Armory);
 }
 if(T<SweepStart)return;
 if(Due(SweepStart)&&!Ready(0,false))return;
 if(Catalog){
  if(S.Guns<P.GunCount()){
   G.Index=S.Guns++;G.Show(F);G.Pose(F,.03f);
   if(!Ready(G.Index,false))return;
   const int Family=P.Gun(G.Shown).Model;
   if(!S.Families.Contains(Family)&&(Family==18||Family==30||Family==47||Family==60))Snap(10+Family);
   S.Families.Add(Family);return;
  }
  if(S.Edges<EdgeLaw::Count){
   if(!S.Edges){G.End(F);F.Blades.Show(F,*PC,true);G.Enter(F,*PC,FGearStudio::ESource::Melee);}
   G.Index=S.Edges++;G.Show(F);G.Pose(F,.03f);
   if(!Ready(G.Index,true))return;
   if(G.Index%12==7)Snap(80+G.Index/12);
   return;
  }
  if(S.Plates<2*UndertowPlate::Count){
   if(!S.Plates){
    G.End(F);F.Blades.End(F,*PC);F.HeroPage=true;F.Ward.Open(F);
    F.Deck.Visible=F.Deck.Fitting=true;F.Deck.Dressed=false;
    F.Eye->SetFieldOfView(56);F.Weapon->SetHiddenInGame(true,true);F.Bench->SetIntensity(136);
   }
   F.Ward.Row=S.Plates/2;F.Deck.Dressed=bool(S.Plates%2);F.Deck.Refit=true;
   if(!Test(F.Deck.Look(F,*PC,.03f)&&F.DisplayGun->IsVisible()&&F.DisplayGun->GetNumSections()>=6&&
     (!F.Deck.Dressed||(F.Deck.Fitted==F.Ward.Row&&F.Deck.Cuirass.IsValid()&&F.Deck.Cuirass->IsVisible())),
      TEXT("all plate seats")))return;
   ++S.Plates;return;
  }
  F.Deck.Hide(F,true);F.Ward.Active=F.HeroPage=false;
  if(!Test(S.Families.Num()==Highwater::ModelCount,TEXT("all gun families")))return;
 }else G.End(F);
 if(!Closed())return;
 S.Done=true;
 UE_LOG(LogTemp,Display,TEXT("GearStudio complete PASS checks=%d guns=%d models=%d melee=%d plateViews=%d saves=0"),
  S.Checks,S.Guns,S.Families.Num(),S.Edges,S.Plates);
 FPlatformMisc::RequestExit(false);
}
#endif
