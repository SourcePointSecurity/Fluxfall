#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "ShotCredit.h"
#include "Wildhunt.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxBrandsTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  int Checks=0,Views=0,Before=-1,Scatter=-1;
  float Old=0,Other=0,Until=0;
  TWeakObjectPtr<AActor> Wall;
  bool Finished=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& M=F.Brands;
 auto End=[&](bool Good){
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Brands complete FAIL checks=%d t=%.2f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("Brands complete PASS checks=%d views=%d brands=2 volleys=2 occluded=1 swaps=2 saves=0"),S.Checks,S.Views);}
  FPlatformMisc::RequestExit(false);
 };
 const auto* Flags=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
    F.Dead||T>19||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxBrands"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool OK,const TCHAR* Label){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Brands FAIL %s t=%.2f open=%d neutral=%d choice=%d kind=%d charge=%d activations=%d pending=%d hits=%d"),
     Label,T,M.Active,M.Neutral,M.Selected,M.Meter.Kind,M.Meter.Charge,M.Activations,M.Pending,M.Hits);
  }
  return OK;
 };
 auto Snap=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Brands"))+Name+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Stamp,FKey K,float Hold=.075f){
  if(At(Stamp)||At(Stamp+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Stamp)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float Stamp,float X,float Y){
  if(!At(Stamp))return;
  F.Pointer.Synthetic=F.Pointer.Inject=true;F.Pointer.Width=1600;F.Pointer.Height=720;
  F.Pointer.Px=X+160;F.Pointer.Py=Y;
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left;
 const auto LR=EKeys::Gamepad_DPad_Right,RT=EKeys::Gamepad_RightTrigger;
 const auto Go=EKeys::Gamepad_Special_Right,LS=EKeys::Gamepad_LeftThumbstick;
 const bool Shoot=T>=4.53f&&T<5.53f;
 auto LockOn=[&](){
  PC->SetControlRotation((Wildhunt::Body(F.Bots[0])-F.Eye->GetComponentLocation()).Rotation());
 };
 if(Shoot&&F.Bots.Num())LockOn();
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTriggerAxis,Shoot?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 if(At(.17f)){
  Check(!F.Ready&&!P.PursuitWave&&!FBossBrands::Tier(P,1)&&!FBossBrands::Tier(P,2),TEXT("new career"));
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=9;P.Equipped=0;P.Wave=1;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  for(auto& V:F.Bots)V.Stun=80;
  S.Before=F.Ammo;
  Check(P.HuntFitted.IsValidIndex(1)&&!M.Live(F),TEXT("blank socket"));
  Check(M.Picture(1)&&M.Picture(2),TEXT("both hunt portraits packaged"));
 }
 Key(.44f,Go);Key(.68f,LS);
 if(At(.90f)){
  Check(M.CanView(F)&&P.Owned[F.Cursor]==0,TEXT("forge from controller"));
  Snap(TEXT("Forge"));
 }
 Key(1.04f,RT,.15f);
 if(At(1.31f))Check(M.Active&&M.Neutral&&M.Viewing==0&&M.Selected==1&&!M.Live(F),TEXT("trigger opens neutral socket"));
 Key(1.43f,A);
 if(At(1.67f)){
  Check(!M.Worn(P,0)&&M.Toast.Contains(TEXT("Furnaceback")),TEXT("locked boss hint"));
  Snap(TEXT("Locked"));
 }
 if(At(1.86f)){
  P.PursuitWave=2;P.HuntRanks={2,3};
  Check(M.Tier(P,2)==3&&M.Tier(P,1)==2,TEXT("collected ranks"));
 }
 Key(1.98f,A,.25f);
 if(At(2.15f)){
  Check(!M.Neutral&&M.Worn(P,0)==1&&M.Equipped==0&&M.Meter.Tier==2&&!M.Stamp(F),TEXT("fit once while holding"));
  Snap(TEXT("Kilnheart"));
 }
 Key(2.40f,LR);Key(2.40f,A);
 if(At(2.57f))Check(M.Selected==2&&M.Worn(P,0)==1,TEXT("navigation beats confirm"));
 Key(2.66f,X);
 if(At(2.86f))Check(!M.Worn(P,0)&&M.Tier(P,1)==2,TEXT("remove keeps ranks"));
 Key(2.97f,EKeys::Gamepad_LeftShoulder);Key(3.19f,A);Key(3.48f,B);
 Click(3.59f,802,310);
 if(At(3.64f))Check(!M.Active&&M.CanView(F)&&M.Worn(P,0)==1&&F.ForgeRow==4&&!P.Roll(0).ChipB,TEXT("back to forge, click previews only"));
 Key(3.76f,B);Key(4.04f,B);
 if(At(4.31f)){
  if(!Check(!F.Menu&&M.Live(F)&&M.Stamp(F)&&F.Ammo==S.Before,TEXT("resume without spill")))return;
  F.AddBot(1);
  if(!Check(F.Bots.Num()==2,TEXT("two targets")))return;
  for(int J=0;J<2;++J){
   auto& V=F.Bots[J];V.Stun=80;V.Attack=99;
   V.Pos=V.Prev=F.Nav.OnFloor(FVector(720,J?290:0,0));
   V.HP=V.Max=50000;V.Turn=180;F.Anim(V,.016f,0);
  }
  LockOn();
 }
 if(At(5.35f)){
  Check(M.Activations==1&&M.Meter.Active(F.Age)&&S.Before-F.Ammo>=4&&F.Bots[0].HP<50000,TEXT("real trigger strings ignite"));
  const auto O=FFluxShotCredit::Capture(F);
  FFluxShotCredit Hit;
  for(int I=0;I<13;++I)Hit.Multiplier(F,F.Bots[0],0,false,0,700,F.Ammo,O.S,&O);
  Check(Hit.BrandUsed&&FMath::IsNearlyEqual(Hit.BrandBoost,1.28f)&&!M.Meter.Charge&&M.Activations==1,TEXT("rank two damage held per volley"));
  S.Until=M.Meter.Lock;
  Snap(TEXT("Fire"));
 }
 Key(5.88f,EKeys::Tab);Key(6.13f,EKeys::T);Key(6.36f,EKeys::P);
 if(At(6.55f))Check(M.Active&&M.Worn(P,0)==1,TEXT("keyboard forge"));
 Click(6.68f,808,211);Click(6.95f,190,660);
 if(At(7.18f)){
  Check(M.Selected==2&&M.Worn(P,0)==2&&M.Meter.Lock==S.Until&&!M.Meter.Active(F.Age),TEXT("pointer changes brand only"));
  Snap(TEXT("Stormwake"));
 }
 Key(7.31f,EKeys::R);
 if(At(7.51f))Check(!M.Worn(P,0)&&M.Tier(P,2)==3,TEXT("keyboard removal"));
 Key(7.65f,EKeys::Enter);Click(7.94f,1139,669);
 if(At(8.14f))Check(!M.Active&&M.CanView(F)&&M.Worn(P,0)==2,TEXT("pointer returns one menu"));
 Click(8.23f,762,77);
 if(At(8.45f))Check(M.Active&&M.Selected==2,TEXT("forge pointer entry"));
 Key(8.56f,EKeys::Tab);Key(8.82f,EKeys::Escape);Key(9.09f,EKeys::Escape);
 if(At(9.33f)){
  if(!Check(M.Live(F)&&!F.Menu&&M.Meter.Kind==2&&M.Meter.Tier==3&&F.Bots.Num()==2,TEXT("storm ready")))return;
  Check(F.Age<S.Until&&M.Meter.Lock==S.Until,TEXT("armory stops combat time"));
  M.Strike(F,F.Bots[0],0,M.Stamp(F),true);
  Check(M.Meter.Charge==0,TEXT("fitting cannot bypass recovery"));
 }
 if(At(11.74f)){
  if(!Check(F.Age>S.Until&&M.Live(F),TEXT("recharged in real time")))return;
  const auto O=FFluxShotCredit::Capture(F);
  S.Old=F.Bots[0].HP;S.Other=F.Bots[1].HP;
  FFluxShotCredit Shot;
  for(int J=0;J<12;++J)Shot.Multiplier(F,F.Bots[0],0,true,0,720,F.Ammo,O.S,&O);
  Check(Shot.BrandUsed&&M.Meter.Charge==2&&M.Activations==1&&!M.Pending,TEXT("one crit stacks twice even on twelve contacts"));
  M.Strike(F,F.Bots[0],0,M.Stamp(F),true);
  M.Strike(F,F.Bots[1],0,M.Stamp(F),true);
  // A later impact must not steal the emitter, including when it has moved.
  auto& V=F.Bots[0];V.Pos.Y+=35;V.Prev=V.Pos;F.Anim(V,.016f,0);
  Check(M.Pending==3&&M.Activations==2&&M.Hits==0&&M.Emitter.Get()==V.Actor&&M.Previous.Get()==F.Bots[1].Actor,TEXT("queued contact anchored to instigator"));
 }
 if(At(11.82f)){
  Check(!M.Pending&&M.Hits==1&&F.Bots[0].HP==S.Old&&F.Bots[1].HP<S.Other,TEXT("one visible peer takes arc"));
  Snap(TEXT("Arc"));
 }
 if(At(13.41f)){
  auto* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Check(IsValid(Wall),TEXT("cover actor")))return;
  S.Wall=Wall;
  auto* Block=NewObject<UBoxComponent>(Wall);
  Wall->SetRootComponent(Block);Block->SetBoxExtent({350,14,600});
  Block->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Block->SetCollisionResponseToAllChannels(ECR_Ignore);
  Block->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Block->SetGenerateOverlapEvents(false);
  Block->RegisterComponent();Wall->SetActorLocation(FVector(720,159,118));
  S.Other=F.Bots[1].HP;F.Magic.Mana=3;
  M.Strike(F,F.Bots[0],0,M.Stamp(F),true);
  M.Strike(F,F.Bots[1],0,M.Stamp(F),false);
  Check(M.Pending==3&&M.Activations==3,TEXT("changed target awards two"));
  M.Resolve(F,.016f);
  Check(F.Magic.Mana==17&&M.Hits==1&&F.Bots[1].HP==S.Other&&F.Bots[0].HP==S.Old,TEXT("solid cover gives mana instead"));
  M.Resolve(F,.016f);
  Check(F.Magic.Mana==17&&!M.Pending,TEXT("no double refund"));
  Wall->Destroy();
 }
 if(At(15.06f)){
  for(int J=1;J<16;++J)if(P.Gun(J).Pellets>=4){S.Scatter=J;break;}
  if(!Check(S.Scatter>0&&P.HuntFitted.IsValidIndex(S.Scatter),TEXT("found shotgun")))return;
  const auto O=FFluxShotCredit::Capture(F);
  P.Owned.AddUnique(S.Scatter);P.HuntFitted[S.Scatter]=1;P.Equipped=S.Scatter;F.Equip();
  Check(M.Meter.Kind==1&&M.Stamp(F)!=O.BrandEpoch&&M.Worn(P,0)==2,TEXT("independent sockets"));
  P.Equipped=0;F.Equip();
  FFluxShotCredit Late;
  Late.Multiplier(F,F.Bots[0],0,true,0,700,F.Ammo,O.S,&O);
  Check(!M.Meter.Charge&&!M.Pending&&M.Stamp(F)!=O.BrandEpoch,TEXT("swapping back fences delayed hits"));
  P.Equipped=S.Scatter;F.Equip();
  auto& V=F.Bots[0];
  V.Pos=V.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(363,0,0));
  V.Stun=55;V.Turn=180;F.Anim(V,.016f,0);
 }
 if(T>15.23f&&T<15.95f&&F.Bots.Num())LockOn();
 if(At(15.84f)){
  S.Before=F.Ammo;S.Old=F.Bots[0].HP;
  F.Aim=1;F.Shoot();
  Check(M.Meter.Charge>=1&&M.Meter.Charge<=2&&M.Activations==3&&F.Ammo==S.Before-1&&F.Bots[0].HP<S.Old,TEXT("live scattergun counts one pull"));
  Snap(TEXT("Scatter"));
 }
 if(At(16.14f)){
  Check(M.Worn(P,0)==2&&M.Worn(P,S.Scatter)==1&&!F.SaveFail&&!P.SaveRevision(),TEXT("untouched persistent slot"));
  End(S.Views==7);
 }
}
#endif
