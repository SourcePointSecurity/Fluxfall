#include "ArmoryPointer.h"
#include "Field.h"
#include "LootUI.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxArmoryMouseTrial(AField& F,float Previous)
{
 struct FRun
 {
  TWeakObjectPtr<AField> Owner;
  bool Finished=false;
  int32 Checks=0,Views=0,Id=INDEX_NONE,Clicks=0,Page=0,Want=0,StartAmmo=0;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Flags=FCommandLine::Get();
 auto End=[&](bool Good){
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("ArmoryMouse complete FAIL checks=%d t=%.3f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("ArmoryMouse complete PASS checks=%d views=%d clicks=%d saves=0"),S.Checks,S.Views,S.Clicks);}
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
    F.Dead||T>17||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxArmoryMouse"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool OK,const TCHAR* Label){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("ArmoryMouse FAIL %s t=%.3f menu=%d index=%d filter=%d forge=%d equip=%d grid=%d timeline=%d selected=%d"),
      Label,T,F.Menu,F.Cursor,F.LootFilter,F.ForgeRow,P.Equipped,F.ArmoryDesk.Active,F.ArmoryDesk.Timeline,F.ArmoryDesk.Selection);
  }
  return OK;
 };
 auto Snap=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
       (FString(TEXT("Shelf"))+Name+TEXT(".png")),false,false);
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
 using KeyId=FluxShelf::EKey;
 auto Tap=[&](float Stamp,KeyId K){
  const auto L=FluxShelf::Area(K);
  Click(Stamp,L.Center(),L.Y+L.H*.5f);
 };
 auto Pick=[&](){return P.Owned.IsValidIndex(F.Cursor)?P.Owned[F.Cursor]:INDEX_NONE;};
 auto& D=F.ArmoryDesk;
 if(At(.18f))
 {
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=43;P.Wave=1;P.Equipped=0;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  for(auto& Unit:F.Bots)Unit.Stun=88;
  S.StartAmmo=F.Ammo;
  for(int I=0;I<24;++I)P.Owned.AddUnique(I);
  for(int I=0;I<14;++I)P.RollLoot(true,VaultTrail::ESource::Rayvolt,3);
  if(!Check(P.Findings.Count>=14&&P.HuntRanks.Num()==2,TEXT("full history")))return;
  P.HuntRanks[1]=1;
  S.Id=P.Owned[2];
  P.Rolls[S.Id].Favorite=false;
 }
 Key(.43f,EKeys::Gamepad_Special_Right);
 if(At(.68f)){Check(FluxShelf::Active(F)&&P.Equipped==0,TEXT("pad opens armory"));Snap(TEXT("01Inventory"));}
 Click(.79f,126,286);
 if(At(.97f))Check(Pick()==S.Id&&F.Menu&&P.Equipped==0,TEXT("preview only"));
 Tap(1.05f,KeyId::Pin);Tap(1.28f,KeyId::Previous);
 if(At(1.46f))Check(P.Roll(S.Id).Favorite&&F.LootFilter==17&&Pick()==S.Id,TEXT("favorites"));
 Tap(1.57f,KeyId::Next);
 if(At(1.74f)){Check(!F.LootFilter,TEXT("all classes"));S.Page=MoveLoot(&P,F.Cursor,F.LootSort,0,9);}
 Tap(1.88f,KeyId::PageNext);
 if(At(2.08f))Check(F.Cursor==S.Page,TEXT("next nine"));
 Tap(2.22f,KeyId::PageBack);
 if(At(2.38f))Check(Pick()==S.Id,TEXT("previous nine"));
 Tap(2.49f,KeyId::Sort);
 if(At(2.66f))
 {
  Check(F.LootSort==1&&Pick()==S.Id,TEXT("sort retains selected weapon"));
  S.Page=MoveLoot(&P,F.Cursor,F.LootSort,0,1);
 }
 Key(2.77f,EKeys::MouseScrollDown);
 if(At(2.96f))Check(F.Cursor==S.Page,TEXT("wheel on sorted list"));
 Tap(3.09f,KeyId::Grid);
 if(At(3.25f)){Check(D.Active&&!D.Timeline,TEXT("collection"));Snap(TEXT("02Grid"));}
 Click(3.36f,310,161);
 if(At(3.54f))Check(!D.Active&&F.LootFilter==1&&P.Equipped==0,TEXT("collection filter"));
 Tap(3.65f,KeyId::Recent);
 if(At(3.83f))Check(D.Active&&D.Timeline&&!D.Selection,TEXT("recent arrivals"));
 Click(3.94f,240,658);
 if(At(4.12f))Check(D.Selection==8,TEXT("older pickups"));
 Click(4.23f,193,210);
 if(At(4.40f)){
  if(!Check(D.Active&&D.Selection==9&&P.Findings.At(9),TEXT("historical preview")))return;
  S.Want=P.Findings.At(9)->Id;
  Snap(TEXT("03Receipt"));
 }
 Click(4.52f,717,661);
 if(At(4.70f))Check(!D.Active&&Pick()==S.Want&&!F.LootFilter&&P.Equipped==0,TEXT("inspect from receipt"));
 Tap(4.84f,KeyId::Forge);
 if(At(5.04f))Check(F.ForgeRow==0&&Pick()==S.Want,TEXT("direct forge"));
 Click(5.17f,780,76);
 if(At(5.38f)){
  Check(F.Brands.Active&&F.Brands.Viewing==S.Want&&F.Brands.Neutral,TEXT("brand opened"));
  Snap(TEXT("04Brands"));
 }
 Click(5.51f,859,345);Click(5.76f,192,664);
 if(At(5.96f))Check(FBossBrands::Worn(P,S.Want)==2&&P.Equipped==0,TEXT("brand fits inspected gun"));
 Click(6.10f,1118,663);Click(6.38f,1118,663);
 if(At(6.54f))Check(FluxShelf::Active(F)&&Pick()==S.Want,TEXT("nested back"));
 Tap(6.67f,KeyId::Skills);
 if(At(6.88f))Check(F.Tree&&F.Menu,TEXT("skill page"));
 Click(7.02f,1150,55);
 if(At(7.24f)){Check(F.PetDesk.Active&&F.Tree,TEXT("pet page"));Snap(TEXT("05Pets"));}
 Key(7.43f,EKeys::Gamepad_FaceButton_Right);
 Key(7.75f,EKeys::Gamepad_FaceButton_Right);
 if(At(7.94f))Check(FluxShelf::Active(F)&&P.Equipped==0,TEXT("pad back"));
 Tap(8.09f,KeyId::Recent);
 Click(8.39f,792,90);
 if(At(8.58f))Check(D.Active&&D.Medal,TEXT("insignia"));
 Click(8.71f,516,345);
 if(At(8.93f))Check(D.Medal==7,TEXT("preview insignia"));
 Click(9.05f,1148,662);Click(9.32f,1148,662);
 if(At(9.52f)){Check(FluxShelf::Active(F),TEXT("vault back"));Snap(TEXT("06Compare"));}
 Tap(9.65f,KeyId::Resume);
 if(At(9.89f))Check(!F.Menu&&!F.Firing&&P.Equipped==0&&F.Ammo==S.StartAmmo,TEXT("resume keeps gun and ammo"));
 Key(10.02f,EKeys::Tab);
 Tap(10.34f,KeyId::Recent);
 Click(10.62f,168,213);
 if(At(10.85f)){
  if(!Check(D.Selection==1&&P.Findings.At(1),TEXT("recent selection")))return;
  S.Want=P.Findings.At(1)->Id;
 }
 Click(10.96f,705,666);
 Tap(11.29f,KeyId::Equip);
 if(At(11.53f))Check(!F.Menu&&!F.Firing&&P.Equipped==S.Want,TEXT("equip, resume and no fire"));
 if(At(11.72f))End(S.Views==6&&S.Clicks>22&&P.Findings.Count>=14&&!P.SaveRevision());
}
#endif
