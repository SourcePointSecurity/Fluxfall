#include "Field.h"
#include "AviaryLoot.h"
#if !UE_BUILD_SHIPPING
#include "Continuity.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
namespace AirJourney
{
 struct FMemory final:FFluxStorage
 {
  TArray<uint8> Slots[2];
  int32 Writes=0;
  int32 Journey()const override{return 1;}
  EFluxRead Read(int32 I,TArray<uint8>& Data)override{
   if(I<0||I>=2)return EFluxRead::Unreadable;
   Data=Slots[I];return Data.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
  }
  bool Write(int32 I,const TArray<uint8>& Data)override{
   if(I<0||I>=2)return false;
   ++Writes;Slots[I]=Data;return true;
  }
 };
}
void FluxAirGateTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  AirJourney::FMemory Bank;
  int32 Checks=0,Views=0,Boss=-1,Original=0;
  bool End=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.End)return;
 const float T=F.Clock;
 auto& Panel=F.AirGate;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 auto End=[&](bool OK){
  S.End=true;F.TrialFail|=!OK;
  if(F.TrialFail){
   UE_LOG(LogTemp,Error,TEXT("AirGate complete FAIL checks=%d t=%.2f"),S.Checks,T);
  }else{
   UE_LOG(LogTemp,Display,TEXT("AirGate complete PASS checks=%d views=%d buttons=3 retry=1 pet=40 prizes=1 writes=%d"),S.Checks,S.Views,S.Bank.Writes);
  }
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||
   !PC||!F.P||T>12||F.Dead||F.Clear||F.P->ReadOnly()||F.SaveFail||
   !FParse::Param(Args,TEXT("FluxAirGate"))||!FParse::Param(Args,TEXT("NoGamepad"))||
   !FParse::Param(Args,TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&Time<=T;};
 auto Test=[&](bool Condition,const TCHAR* Label){
  ++S.Checks;
  if(!Condition){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("AirGate FAIL %s at %.2f menu=%d view=%d age=%.3f court=%d HP=%.1f stamp=%d pet=%d wave=%d"),
    Label,T,Panel.Open,int(Panel.View),F.Age,F.Aviary.Active(),F.HP,F.P->MoonsailWave,F.Pets.Id,F.P->Wave);
  }
  return Condition;
 };
 auto Shot=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("AirGate"))+Name+TEXT(".png")),false,false);
 };
 auto Fresh=[&](){
  F.P=FFluxContinuity::Load(S.Bank);
  if(!F.P||F.P->JourneyId!=1||F.P->ReadOnly())return false;
  auto& P=*F.P;
  P.CampaignSeed=F.Seed=757;P.Wave=8;P.Level=10;P.Equipped=0;P.TrekPaid=1;
  if(!Driftbound::Book(P,Driftbound::Temper,0))return false;
  P.TrekSeals=7;P.PetSlot=4;FieldPet::Repair(P);
  S.Original=P.GunXP[0];P.XP=P.NextXP()-9;
  F.Ready=true;F.Sector();S.Boss=F.BossType;
  return F.Aviary.Eligible(F)&&F.Trek.Plan.Room==3&&F.HasBoss&&!F.BossPending&&F.Pets.Id==4;
 };
 auto Home=[&](){
  auto& P=*F.P;
  return P.Wave==8&&P.TrekPaid==1&&P.TrekSeals==7&&Driftbound::Signed(P)&&
   F.HasBoss&&F.BossType==S.Boss&&P.BossKills==0&&!F.Aviary.Active()&&F.Ready;
 };
 auto Key=[&](float Time,FKey K,float Hold=.085f){
  if(At(Time)||At(Time+Hold)){
   PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
     At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
 };
 const auto X=EKeys::Gamepad_FaceButton_Left,A=EKeys::Gamepad_FaceButton_Bottom;
 using View=FAirGate::EView;
 Key(.10f,X,.41f);
 if(At(.24f)&&!Test(Fresh(),TEXT("first ticket")))return;
 // A background X must not start a duel. The held trigger should stay
 // fenced when the player returns and accepts the regular deployment.
 if(At(.57f)){F.Rejoin.Sim.Enabled=true;F.Rejoin.Sim.Pressure=.70f;F.Rejoin.Sim.Focus=false;}
 Key(.60f,X);
 if(At(.64f)){
  Test(!F.Rejoin.Foreground&&Panel.Open&&Panel.View==View::Brief&&F.Age==0&&Home(),TEXT("held input protected"));
  Test(FAirGate::Portrait()!=nullptr,TEXT("portrait"));
  Shot(TEXT("Brief"));
 }
 if(At(.72f))F.Rejoin.Sim.Focus=true;
 if(At(.80f))Test(F.Rejoin.Foreground&&F.Rejoin.BlockPad&&Panel.Open&&Home(),TEXT("held RT after focus"));
 Key(.82f,A);
 if(At(.95f)){
  Test(!Panel.Open&&Home()&&F.Rejoin.BlockPad&&F.Rejoin.Trigger==0&&!F.Firing,TEXT("deploy through held RT"));
  F.Rejoin.Sim.Pressure=0;
 }
 if(At(1.07f)){
  Test(!Panel.Open&&Home()&&F.Age>0&&F.P->MoonsailWave==0&&!F.Rejoin.BlockPad,TEXT("normal fight"));
  F.Rejoin.Sim={};
  F.Sector();
 }
 if(At(1.28f))Test(!Panel.Open&&Home()&&F.Age>0,TEXT("skip retained"));
 if(At(1.46f)&&!Test(Fresh(),TEXT("new profile")))return;
 if(At(1.74f))Test(Panel.Open&&F.Age==0&&F.Aviary.Eligible(F),TEXT("new profile offered"));
 Key(1.91f,X);
 if(At(2.23f)){
  if(!Test(!Panel.Open&&F.Aviary.Active()&&F.Aviary.Ready&&F.Bots.Num()==1&&F.Pets.Playing(F),TEXT("controller accepted")))return;
  F.HP=0;
 }
 if(At(2.53f)){
  Test(Home()&&F.HP==F.P->MaxHP()&&Panel.Open&&Panel.View==View::Retry&&!AviaryLoot::Claimed(F),TEXT("retry offered"));
  Shot(TEXT("Retry"));
 }
 Key(2.87f,EKeys::R);
 if(At(3.15f)){
  Test(F.Aviary.Active()&&F.Aviary.Ready&&!Panel.Open&&F.Bots.Num()==1&&F.HP>0,TEXT("keyboard retry"));
 }
 if(At(4.86f)){
  if(!Test(F.Bots.Num()==1&&F.Bots[0].Moon.Active&&F.Pets.Playing(F),TEXT("crane with companion")))return;
  F.Damage(0,F.Bots[0].Max*2);
 }
 if(At(5.18f)){
  Test(F.Aviary.Won&&F.Aviary.Active()&&AviaryLoot::Claimed(F)&&Panel.Gift.Weapon>=0,TEXT("land and pay"));
  Test(Panel.Gift.Bond==40&&FieldPet::XP(*F.P,4)==40,TEXT("forty bond XP"));
  Test(F.P->Level==11&&F.P->XP==91&&Panel.Gift.Promotion,TEXT("one level"));
  Test(Panel.Gift.Grade>=4&&Panel.Gift.Bonus&&Panel.Gift.Alloy>=125&&F.P->GunXP[0]>=S.Original+340,TEXT("purse"));
  const int32 Balance=F.P->Alloy;
  AviaryLoot::Claim(F,4,6);
  Test(F.P->Alloy==Balance&&F.P->XP==91&&FieldPet::XP(*F.P,4)==40,TEXT("duplicate landing denied"));
 }
 if(At(7.08f)){
  Test(Home()&&Panel.Open&&Panel.View==View::Prize&&!F.Aviary.Eligible(F)&&F.Age==0,TEXT("debrief"));
  const auto* R=F.P->Findings.At(0);
  Test(R&&R->Id==Panel.Gift.Weapon&&R->NewGrade>=4&&R->Source==VaultTrail::ESource::Suncrest,TEXT("vault origin"));
  Shot(TEXT("Prize"));
 }
 if(At(7.56f)){
  F.Pointer.Synthetic=F.Pointer.Inject=true;F.Pointer.Width=1600;F.Pointer.Height=720;
  F.Pointer.Px=940;F.Pointer.Py=626;
 }
 if(At(7.88f)){
  Test(!Panel.Open&&Home()&&F.Age>0,TEXT("mouse return"));
  Test(FFluxContinuity::Store(*F.P,S.Bank)&&S.Bank.Writes==1,TEXT("single bank write"));
  F.P=FFluxContinuity::Load(S.Bank);
  if(!Test(F.P&&F.P->MoonsailWave==8&&F.P->Owned.Contains(Panel.Gift.Weapon)&&
    F.P->PetSlot==4&&FieldPet::XP(*F.P,4)==40,TEXT("bank roundtrip")))return;
  F.Sector();
 }
 if(At(8.18f)){
  Test(Home()&&!Panel.Open&&!F.Aviary.Eligible(F)&&F.Age>0,TEXT("reload cannot reopen"));
  End(true);
 }
}
#endif
