#include "ShotCredit.h"
#include "ProceduralMeshComponent.h"
#include "Field.h"
#include "LootUI.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxArmorerTrial(AField& F,float Previous)
{
 struct FRun
 {
  TWeakObjectPtr<AField> Owner;
  bool Finished=false;
  int32 Checks=0,Views=0,Clicks=0,Before=0;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Flags=FCommandLine::Get();
 auto End=[&](bool Good){
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Armorer complete FAIL checks=%d t=%.3f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("Armorer complete PASS checks=%d views=%d clicks=%d saves=0"),S.Checks,S.Views,S.Clicks);}
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
    F.Dead||T>22||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxArmorer"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool OK,const TCHAR* Label){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Armorer FAIL %s t=%.3f menu=%d rack=%d row=%d style=%d plate=%d offer=%d serial=%d pet=%d"),
      Label,T,F.Menu,F.Ward.Active,F.Ward.Row,F.Ward.Style,P.Plate,F.Ward.Offer.Id,F.Ward.Serial,F.Pets.Id);
  }
  return OK;
 };
 auto Snap=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
       (FString(TEXT("Armorer"))+Name+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Stamp,FKey K){
  if(At(Stamp)||At(Stamp+.087f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Stamp)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float Stamp,float X,float Y){
  if(!At(Stamp))return;
  constexpr int32 Widths[]={1600,1024,2560,1920},Heights[]={900,768,1080,1200};
  const int I=S.Clicks++%4;
  auto& A=F.Pointer;
  A.Synthetic=A.Inject=true;A.Width=Widths[I];A.Height=Heights[I];
  const float U=FMath::Min(A.Width/1280.f,A.Height/720.f);
  A.Px=A.Width*.5f+(X-640)*U;A.Py=A.Height*.5f+(Y-360)*U;
 };
 using namespace UndertowPlate;
 auto& A=F.Ward;
 if(At(.18f)){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Wave=1;P.Level=30;P.Equipped=0;
  P.PlateStock={2,4,6,2,4,9};P.Plate=2;P.Lining=1;P.PlateOrder=4;P.PlatePhase=2;P.RepairArmor();
  if(!Check(P.PlateStock.Num()==Count&&P.PlateOrder==4&&P.Plate==2&&P.Lining==1&&P.PlateStock[5]==9,TEXT("six-piece migration")))return;
  for(int I=Harrier;I<Count;I++)if(!Check(!P.PlateStock[I],TEXT("new slots start empty")))return;
  P.Alloy=612;P.PetSlot=0;F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  for(auto& Unit:F.Bots)Unit.Stun=88;
 }
 Key(.42f,EKeys::Gamepad_DPad_Left);
 Key(.65f,EKeys::Gamepad_LeftThumbstick);
 if(At(.83f)){
  if(!Check(A.Active&&F.HeroPage&&A.Row==2&&A.Style==1,TEXT("current gear focus")))return;
  Snap(TEXT("01Legacy"));
 }
 Click(.94f,112,425);
 Click(1.15f,201,675);
 if(At(1.35f))Check(F.Deck.Fitting&&!F.Deck.Dressed&&P.Plate==2&&!P.PlateStock[Harrier],TEXT("unowned preview from Equip"));
 Click(1.44f,121,672);
 Click(1.65f,500,672);
 if(At(1.79f))Check(!F.Deck.Fitting&&P.PlateOrder==Harrier&&P.PlatePhase==2&&P.Plate==2,TEXT("order without loss"));
 Click(1.9f,820,674);
 Click(2.07f,359,500); // cannot change the selected item underneath a bid
 if(At(2.2f)){
  Check(A.Offer.Open()&&A.Row==Harrier&&A.Offer.Cost==55&&P.Alloy==612,TEXT("craft review"));
  Snap(TEXT("02Quote"));
 }
 Click(2.31f,1136,598);
 if(At(2.44f))Check(!A.Offer.Open()&&P.Alloy==612,TEXT("craft cancellation"));
 Click(2.54f,1037,483);Click(2.7f,941,598);
 if(At(2.84f)){
  Check(!A.Offer.Open()&&P.Alloy==557&&P.PlateRank(Harrier)==1&&P.Plate==2,TEXT("exactly one purchase"));
  P.PlateStock.Init(6,Count);P.RepairArmor();
 }
 for(int I=0;I<4;I++){
  const int Id=Harrier+I;
  const float Base=3.05f+I*2.f;
  Click(Base,I%2?358:116,I<2?421:509);
  Click(Base+.17f,I%2?1100:887,377);
  if(At(Base+.32f)){
   if(!Check(A.Row==Id&&A.Style==1+I%2&&P.Plate==2,TEXT("independent preview")))return;
   Snap(*FString::Printf(TEXT("%02dRack"),3+I*3));
  }
  if(I%2)Key(Base+.45f,EKeys::Gamepad_RightThumbstick);
  else Click(Base+.45f,1135,223);
  if(At(Base+.72f)){
   Check(F.Deck.Fitting&&!F.Deck.Dressed&&F.DisplayGun->GetNumSections()>=6,TEXT("model detail"));
   Snap(*FString::Printf(TEXT("%02dCasting"),4+I*3));
  }
  if(I%2)Key(Base+.88f,EKeys::Gamepad_FaceButton_Top);
  else Click(Base+.88f,1037,664);
  if(At(Base+1.32f)){
   auto* Mesh=F.Deck.Cuirass.Get();
   Check(F.Deck.Fitting&&F.Deck.Dressed&&Mesh&&Mesh->IsVisible()&&F.Deck.Fitted==Id&&
     Mesh->GetNumSections()>=6&&P.Plate==2&&P.Alloy==557,TEXT("worn armor and unchanged loadout"));
   Snap(*FString::Printf(TEXT("%02dWorn"),5+I*3));
  }
  if(I%2)Click(Base+1.5f,126,671);else Key(Base+1.5f,EKeys::Gamepad_FaceButton_Right);
  if(At(Base+1.72f))Check(!F.Deck.Fitting&&A.Active&&A.Row==Id,TEXT("return from fitting"));
 }
 Click(11.17f,194,671);
 if(At(11.31f))Check(P.Plate==Orbit&&P.Lining==2&&P.PlateOrder==Harrier,TEXT("commit one lining"));
 Key(11.41f,EKeys::Gamepad_DPad_Down);
 if(At(11.59f))Check(A.Row==1&&P.Plate==Orbit,TEXT("wrap to first row"));
 Key(11.69f,EKeys::MouseScrollUp);
 if(At(11.84f))Check(A.Row==Reef&&P.Plate==Orbit,TEXT("wheel selection"));
 Click(11.94f,1176,673);Key(12.14f,EKeys::Gamepad_FaceButton_Right);Key(12.38f,EKeys::Gamepad_Special_Right);
 auto Reset=[&](int Id,int Pet=0){
  P.PetSlot=Pet;
  if(!Check(P.FitPlate(Id,Id==Orbit?2:0),TEXT("fit legal build")))return false;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Shield=0;F.SinceHit=2;
  if(!Check(F.Bots.Num()==1&&A.Serial==0&&F.Pets.Id==Pet,TEXT("reset scene and companion")))return false;
  auto& B=F.Bots[0];B.Pos=B.Prev=F.Nav.OnFloor(FVector(920,0,0));
  B.HP=B.Max=25000;B.Turn=180;B.Stun=88;B.Attack=99;F.Anim(B,.016f,0);
  return true;
 };
 if(At(12.67f)){
  if(!Check(!F.Menu&&F.Ready&&!A.Active&&P.Plate==Orbit,TEXT("clean combat resume")))return;
  if(!Reset(Orbit))return;
  F.Ammo=1;F.TakeHit(15);
  Check(!A.Serial,TEXT("Eclipse is empty-mag only"));
  F.Ammo=0;F.SinceHit=2;F.TakeHit(15);
  Check(A.Serial==1&&A.LastBlock>5&&A.Speed()>1,TEXT("Orbit intercepts triggering hit"));
 }
 if(At(12.92f)){
  if(!Reset(Harrier))return;
  FFluxShotCredit Credit;
  auto Off=FFluxShotCredit::Capture(F);
  Credit.Multiplier(F,F.Bots[0],0,false,1,920,7,Off.S,&Off,false);
  Check(!A.Serial,TEXT("ordinary hit gives no Harrier guard"));
  Credit.Multiplier(F,F.Bots[0],0,true,1,920,7,Off.S,&Off,false);
  const float Guard=A.Reserve;
  F.TakeHit(3);
  Check(A.Serial==1&&Guard>3&&A.Reserve>0&&A.Reserve<Guard,TEXT("critical guard absorbs contact"));
 }
 if(At(13.26f)){
  if(!Reset(Cinder))return;
  F.Damage(0,50000,false,0);
  Check(A.Serial==1&&A.Speed()>1&&A.Life>0,TEXT("Cinder on actual kill"));
 }
 if(At(13.59f)){
  if(!Reset(Accord,3))return;
  F.Pets.Cooldown=.17f;F.Pets.Period=.17f;
 }
 if(At(14.22f)){
  Check(F.Pets.Assists==1&&F.Pets.Contacts>0&&A.Serial==1&&A.Life>0&&A.Speed()>1,TEXT("Accord on actual pet contact"));
  Snap(TEXT("15Accord"));
 }
 if(At(14.54f))End(!F.SaveFail&&!P.SaveRevision()&&S.Views==15&&S.Clicks>22);
}
#endif
