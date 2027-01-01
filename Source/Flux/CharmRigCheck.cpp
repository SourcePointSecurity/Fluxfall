#include "CharmRig.h"

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "ArsenalBook.h"
#include "Chasing.h"
#include "SilverLayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Exercise actual late-bound first-person components and an independent copy
// attached to the inspection receiver. Everything runs on a disposable loan.
void FluxCharmRigCheck(AField& F,APlayerController& PC,float Before)
{
 struct FSession
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Parked;
  TArray<uint8> Original;
  FCharmRig Gallery;
  bool Closed=false,Recoil=false,Reload=false,Started=false;
  float Begin=0,Last=0;
  int Model=-1,Stage=0,Checks=0,Views=0,Seats=0,Painted=0,ADS=0,Fire=0,Ammo=0;
 };
 static FSession S;
 if(S.Owner.Get()!=&F){S=FSession{};S.Owner=&F;}
 if(S.Closed)return;
 const float Time=F.Clock,Dt=Time-Before;
 const auto* Args=FCommandLine::Get();
 auto& Live=F.WorkshopRig.Charm;
 auto Pack=[](UFluxSave* Data){
  TArray<uint8> Bytes;
  if(Data)UGameplayStatics::SaveGameToMemory(Data,Bytes);
  return Bytes;
 };
 auto End=[&](bool OK){
  S.Gallery.Close();S.Closed=true;F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("CharmRig complete %s checks=%d families=%d finishes=%d ADS=%d shots=%d views=%d"),
    OK?TEXT("PASS"):TEXT("FAIL"),S.Checks,S.Seats,S.Painted,S.ADS,S.Fire,S.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* Message){
  ++S.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("CharmRig FAIL %s t=%.2f stage=%d model=%d item=%d clock=%.3f angle=%.3f kick=%.2f sight=%.2f visible=%d"),
    Message,Time,S.Stage,S.Model,Live.Current,Live.Time,Live.Angle,F.Kick,F.Aim,int(Live.Visible()));
   End(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&F.P&&!F.TrialFail&&!F.SaveFail&&F.P->SaveRevision()==0&&
   FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&Time<39,TEXT("isolated offscreen test")))return;
 if(Time<.26f)return;
 auto Snap=[&](const FString& Label){
  ++S.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(
    FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Trinket")+Label+TEXT(".png")),false,false);
 };
 if(!S.Started){
  S.Parked=F.P.Get();S.Original=Pack(F.P.Get());
  F.Proof.Enter(F,true);
  F.Menu=F.Tree=F.Proof.Console=false;
  F.Proof.Setup.Lane=3;F.Proof.Setup.Distance=1;F.Proof.Restart(F);
  if(!Check(F.Proof.Active&&F.Proof.Loan&&F.P&&F.P.Get()!=S.Parked.Get()&&F.DisplayGun&&F.Weapon&&F.ReloadMag,TEXT("loan range")))return;
  F.P->Bench.Range();F.P->Edges.Layout=0;F.P->QuickEnabled=false;
  S.Started=true;
 }
 auto& P=*F.P;
 const bool Detail=FluxChasing::Enabled()&&FluxSilver::Enabled()&&!FParse::Param(Args,TEXT("NoSurfaceFinish"));
 auto Equip=[&](int Model,int Item){
  int Gun=0;
  while(Gun<P.GunCount()&&P.Gun(Gun).Model!=Model)++Gun;
  int64 Code=BenchRules::Set(0,BenchRules::Charm,Item);
  Code=BenchRules::Set(Code,BenchRules::Magazine,2);
  Code=BenchRules::Set(Code,BenchRules::Grip,3);
  Code=BenchRules::Set(Code,BenchRules::Optic,1+Model%8);
  if(!Check(Gun<P.GunCount()&&P.Bench.Fit(P,Gun,Code)&&P.Equip(Gun),TEXT("owned gun and charm")))return false;
  F.Equip();F.FillMag();
  F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=F.Rebound=0;
  F.BlockTrigger=false;F.ToastTime=0;F.Cursor=P.Owned.IndexOfByKey(Gun);
  PC.SetControlRotation(FRotator::ZeroRotator);
  S.Model=Model;S.Last=Time;S.Ammo=F.Ammo;
  return true;
 };
 auto Inspect=[&](FCharmRig& Rig,UProceduralMeshComponent* Parent,bool Studio){
  if(!Check(Rig.Visible()&&Rig.Family==S.Model&&Rig.Current>=1&&Rig.Current<=FCharmRig::Count,
    TEXT("visible assembly on designated family")))return false;
  int Lamps=0;
  for(int I=0;I<FCharmRig::Parts;++I){
   auto* Piece=Rig.Mesh[I].Get();
   if(!Check(Piece&&Piece->IsRegistered()&&Piece->GetAttachParent()==Parent&&
    Piece->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!Piece->CastShadow&&
    !Piece->GetGenerateOverlapEvents()&&Piece->GetNumSections()>0&&!Piece->GetRelativeTransform().ContainsNaN()&&
    Piece->IsFirstPersonRelevant()==(!Studio&&Parent->IsFirstPersonRelevant()),TEXT("inert component on correct parent and depth layer")))return false;
   const auto Local=Piece->CalcBounds(Piece->GetRelativeTransform()).GetBox();
   if(!Check(Local.IsValid&&Local.Max.Z<8.f&&Local.Max.Y<0.f&&Local.Min.X>-11.f&&Local.Max.X<60.f,
    TEXT("side mount clears optic and camera")))return false;
   Lamps+=Rig.Lamps[I].IsValid();
   for(int K=0;K<Piece->GetNumSections();++K){
    auto* Ink=Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(K));
    if(!Check(Ink!=nullptr,TEXT("material on each section")))return false;
    if(Ink==Rig.Lamps[I].Get())continue;
    if(Detail){
     const auto* Section=Piece->GetProcMeshSection(K);
     if(!Check(Ink->K2_GetScalarParameterValue(TEXT("WorkshopDepth"))>.68f&&Section&&
        Section->ProcVertexBuffer.Num()>0&&Section->ProcVertexBuffer[0].Normal.IsNormalized()&&
        Section->ProcVertexBuffer[0].Color!=FColor::White,TEXT("microfinish independent from highlight")))return false;
     ++S.Painted;
    }
   }
  }
  return Check(Lamps>0,TEXT("powered enamel"));
 };
 if(S.Stage==0){
  if(S.Model<0){Equip(0,1);return;}
  // Leave frames between high-detail rebinds so image work cannot accumulate.
  if(Time-S.Last<.096f)return;
  const int Item=1+S.Model%8;
  if(!Check(Live.Current==Item&&P.Bench.Part(P.Equipped,BenchRules::Charm)==Item,TEXT("live bench item")))return;
  if(!Inspect(Live,F.Weapon.Get(),false))return;
  S.Gallery.Tick(F,Dt,S.Model,9-Item,F.DisplayGun.Get(),false);
  if(!Inspect(S.Gallery,F.DisplayGun.Get(),true))return;
  if(!Check(S.Gallery.Mesh[1]!=Live.Mesh[1]&&S.Gallery.Current==9-Item,TEXT("independent studio instance")))return;
  S.Gallery.Hide();
  if(!Check(Live.Visible()&&!S.Gallery.Visible(),TEXT("hide leaves first person live")))return;
  if(S.Model<8)Snap(FString::Printf(TEXT("Model%02d"),S.Model));
  ++S.Seats;
  if(S.Model+1<Arsenal::ModelCount){Equip(S.Model+1,1+(S.Model+1)%8);return;}
  S.Gallery.Close();
  if(!Check(!S.Gallery.Visible()&&!S.Gallery.Mesh[0].IsValid()&&S.Seats==Arsenal::ModelCount,TEXT("studio release")))return;
  if(!Equip(0,5))return;
  F.Tune[6]=1;
  S.Begin=Time;S.Stage=1;
  return;
 }
 auto At=[&](float T){return Before-S.Begin<T&&Time-S.Begin>=T;};
 const float T=Time-S.Begin;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Axis=[&](FKey Key,bool Held){PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,Held?1.f:0.f,Dt,1,FPlatformTime::Cycles64()));};
 auto Tap=[&](FKey Key,float AtTime){
  if(At(AtTime)||At(AtTime+.076f))PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(AtTime)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 if(S.Stage==1){
  Axis(EKeys::Gamepad_LeftTriggerAxis,T>.92f&&T<2.f);
  Axis(EKeys::Gamepad_RightTriggerAxis,(T>.33f&&T<.69f)||(T>1.36f&&T<1.73f));
  Tap(EKeys::Gamepad_FaceButton_Left,2.33f);
  if(T>.15f){
   if(!Check(Live.Current==5&&Live.Visible()&&FMath::Abs(Live.Angle)<=16.001f,TEXT("hinge travel")))return;
   if(F.Kick>.06f&&FMath::Abs(Live.Angle)>1.6f)S.Recoil=true;
   if(F.Aim>.95f){
    ++S.ADS;
    if(!Check(FMath::Abs(Live.Angle)<=6.51f,TEXT("restricted aim swing")))return;
   }
   if(F.Reload>0&&F.ReloadMag->GetRelativeLocation().Size()>1.f){
    if(!Check(Live.Mesh[0]->GetAttachParent()==F.Weapon.Get(),TEXT("charm stays on receiver during reload")))return;
    S.Reload=true;
   }
  }
  if(At(.71f)){Snap(TEXT("Recoil"));S.Fire=S.Ammo-F.Ammo;}
  if(At(1.81f))Snap(TEXT("Aiming"));
  if(At(2.19f))S.Fire=S.Ammo-F.Ammo;
  if(At(3.03f))Snap(TEXT("Reload"));
  if(T<4.63f)return;
  if(!Check(S.Recoil&&S.Fire>1&&S.ADS>4&&S.Reload,TEXT("controller fire, ADS and reload observed")))return;
  // Sample charge on the real hardware without giving the character a reward.
  auto* Glow=Live.Lamps[1].Get();
  if(!Glow)Glow=Live.Lamps[2].Get();
  if(!Glow)Glow=Live.Lamps[3].Get();
  if(!Check(Glow!=nullptr,TEXT("gauge light exists")))return;
  F.Tune[6]=0;
  for(int K=0;K<16;++K)Live.Tick(F,.033f,S.Model,5,nullptr,false);
  const float BeforeCharge=Glow->K2_GetVectorParameterValue(TEXT("Color")).GetMax();
  for(int K=0;K<16;++K)Live.Tick(F,.033f,S.Model,5,nullptr,true);
  if(!Check(Live.Light>.94f&&Glow->K2_GetVectorParameterValue(TEXT("Color")).GetMax()>BeforeCharge*1.55f&&
    Live.Angle==0&&Live.Speed==0,TEXT("power feedback honors reduced motion")))return;
  if(!Equip(0,0))return;
  S.Stage=2;return;
 }
 if(S.Stage==2&&Time>S.Last+.18f){
  if(!Check(!Live.Visible()&&!Live.Primed&&S.Parked.IsValid()&&S.Original==Pack(S.Parked.Get())&&!F.SaveFail,TEXT("unequip and parked profile")))return;
  End(true);
 }
}
#endif
