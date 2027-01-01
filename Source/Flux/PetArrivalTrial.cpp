#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// Start at the real mode gate. F.Test and the empty preview backend ensure
// this is isolated even if the machine has all fifty live slots occupied.
void FluxCompanionsTrial(AField& F,APlayerController& PC,float Previous)
{
 struct FCase
 {
  TWeakObjectPtr<AField> Owner;
  int32 Checks=0,Views=0;
  float LowHP=0;
  bool Done=false;
 };
 static FCase Run;
 if(Run.Owner.Get()!=&F||Previous<=0){Run={};Run.Owner=&F;}
 if(Run.Done)return;
 const auto* Args=FCommandLine::Get();
 constexpr float SoloAt=7.8f+.24f*(FieldPet::Count-FieldPet::Tock);
 auto End=[&](bool Pass){
  Run.Done=true;
  if(!Pass||F.TrialFail){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Companions complete FAIL checks=%d t=%.2f"),Run.Checks,F.Clock);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Companions complete PASS checks=%d views=%d pets=%d"),Run.Checks,Run.Views,int32(FieldPet::Count));
  }
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.P||!F.Eye||
    F.P->GetOuter()!=GetTransientPackage()||F.P->SaveRevision()||F.P->ReadOnly()||F.SaveFail||F.Dead||
    F.TrialFail||F.Clock>SoloAt+1.5f||!FParse::Param(Args,TEXT("FluxCompanions"))||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){
  End(false);return;
 }
 auto At=[&](float T){return Previous<T&&F.Clock>=T;};
 auto Tap=[&](FKey Key,float T){
  if(At(T)||At(T+.08f))
   PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
    At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool Success,const TCHAR* Name){
  ++Run.Checks;
  if(!Success){
   UE_LOG(LogTemp,Error,TEXT("Companions FAIL %s t=%.2f slot=%d gate=%d ready=%d pet=%d draft=%d hits=%d spells=%d"),
    Name,F.Clock,F.P->ProfileSlot,F.GateEnabled,F.Ready,F.P->PetSlot,F.Deck.Partner,F.Pets.Contacts,F.Pets.Answers);
   F.TrialFail=true;
  }
  return Success;
 };
 auto Snap=[&](const TCHAR* Name){
  ++Run.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
     (FString(TEXT("Companions"))+Name+TEXT(".png")),false,false);
 };
 using namespace FieldPet;
 if(At(.4f))Check(F.GateEnabled&&!F.Ready&&!F.GatePage,TEXT("start at modes"));
 Tap(EKeys::Gamepad_FaceButton_Bottom,.7f);
 Tap(EKeys::Gamepad_DPad_Right,1.05f);
 if(At(1.24f)){
  const auto* Empty=F.PreviewSlot(FluxJourney::Campaign,1);
  Check(F.GateSlot==1&&Empty&&!Empty->PetSlot&&!Empty->CampaignSeed,TEXT("fresh preview does not commit"));
 }
 Tap(EKeys::Gamepad_FaceButton_Bottom,1.35f);
 if(At(1.86f)){
  Check(!F.GateEnabled&&F.P->ProfileSlot==1&&F.P->PetSlot==Nori&&F.Pets.Id==Nori,TEXT("automatic Nori"));
  Snap(TEXT("Deck"));
 }
 Tap(EKeys::Gamepad_LeftThumbstick,2.f);
 if(At(2.18f))Check(F.Deck.Partner==Cirrus&&F.P->PetSlot==Nori,TEXT("gamepad preview"));
 Tap(EKeys::P,2.30f);
 if(At(2.48f))Check(F.Deck.Partner==Tock&&F.P->PetSlot==Nori,TEXT("keyboard preview"));
 Tap(EKeys::P,2.60f);
 if(At(2.80f))Check(F.Deck.Partner==Rime&&F.P->PetSlot==Nori,TEXT("new companion preview"));
 Tap(EKeys::Gamepad_FaceButton_Right,2.9f);
 if(At(3.12f))Check(F.GateEnabled&&F.Deck.Partner<0&&F.P->PetSlot==Nori,TEXT("back cancels selection"));
 Tap(EKeys::Gamepad_FaceButton_Bottom,3.24f);
 if(At(3.65f)||At(4.04f)){
  F.Pointer.Synthetic=true;F.Pointer.Inject=true;
  F.Pointer.Px=At(3.65f)?692:605;F.Pointer.Py=431;
 }
 if(At(3.92f))Check(F.Deck.Partner==Cirrus,TEXT("pointer next"));
 if(At(4.32f))Check(F.Deck.Partner==Nori,TEXT("pointer previous"));
 Tap(EKeys::Gamepad_FaceButton_Bottom,4.50f);
 if(At(4.79f)){
  if(!Check(F.Ready&&F.P->PetSlot==Nori&&F.Pets.Playing(F)&&!F.Bots.IsEmpty(),TEXT("live deployment")))return;
  F.Spawn=90;F.Anomaly=0;F.ToastTime=0;
  auto& B=F.Bots[0];
  B.Pos=B.Prev=F.Nav.OnFloor(FVector(920,0,0));B.HP=B.Max=25000;B.Stun=90;B.Attack=99;B.Turn=180;
  F.Anim(B,.016f,0);
  F.HP=Run.LowHP=F.P->MaxHP()*.5f;F.Shield=0;
 }
 if(At(5.23f)){
  Check(F.Pets.TravelTime>.3f&&!F.PetEscort.Source(F).IsNearlyZero(),TEXT("visible first partner"));
  Snap(TEXT("Arrive"));
 }
 if(At(5.49f)){
  F.Magic.Mana=0;
  Check(!F.Magic.Cast(F,1)&&F.Pets.Link.Ready(),TEXT("failed cast ignored"));
  F.Magic.Mana=F.Magic.MaxMana;
  Check(F.Magic.Cast(F,1)&&F.Pets.Link.Live(Nori)&&F.Pets.Cooldown<=.73f,TEXT("spell accelerates assist"));
 }
 if(At(5.80f))Snap(TEXT("Cast"));
 if(At(6.66f)){
  Check(F.Pets.Answers==1&&F.Pets.Assists==1&&F.Pets.Contacts==1&&F.Pets.AnswerTime>0,
   TEXT("one linked assist"));
  Check(F.HP>=Run.LowHP+F.P->MaxHP()*.129f,TEXT("bonus healing delivered"));
  Snap(TEXT("Reply"));
 }
 if(At(7.08f)){
  const float Rest=F.Pets.Link.Rest;
  F.P->PetSlot=Alone;F.Pets.Sync(F);
  F.P->PetSlot=Tock;F.Pets.Sync(F);F.Pets.LinkCast(F);
  Check(F.Pets.Link.Rest==Rest&&Rest>0&&!F.Pets.Link.Live(Tock),TEXT("swap cannot reset recovery"));
  // Re-enter this slot through the normal operator picker and commit solo.
  F.ReturnHome();F.GateEnabled=true;F.GatePage=1;F.GateMode=0;F.GateSlot=1;
 }
 Tap(EKeys::Gamepad_FaceButton_Bottom,7.42f);
 for(int I=Rime;I<=Count;++I){
  const float Start=7.8f+.24f*(I-Rime);
  Tap(EKeys::Gamepad_LeftThumbstick,Start);
  if(At(Start+.17f))Check(F.Deck.Partner==I&&F.P->PetSlot==Tock,TEXT("new partner available before launch"));
 }
 Tap(EKeys::Gamepad_LeftThumbstick,SoloAt);
 if(At(SoloAt+.2f))Check(F.Deck.Partner==Alone&&F.P->PetSlot==Tock,TEXT("solo remains a draft"));
 Tap(EKeys::Gamepad_FaceButton_Bottom,SoloAt+.42f);
 if(At(SoloAt+.87f)){
  Check(F.Ready&&F.P->PetSlot==Alone&&F.Pets.Id==Alone&&F.PetEscort.Source(F).IsNearlyZero(),
    TEXT("solo committed on deploy"));
  End(Run.Views==4);
 }
}
#endif
