#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxEncore -NoGamepad -RenderOffscreen [-FluxShots]
// Use the real title, contract, controller, mana, damage and sector reset paths.
void FluxEncoreTrial(AField& F,float Previous)
{
 using WardenEncore::EStage;
 struct FRun
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  float First=-1,Due=-1,Pause=-1,Mana=0;
  int Casts=0,Views=0;
  bool Done=false;
 };
 static FRun Run;
 if(Run.Owner.Get()!=&F||Previous<=0){Run={};Run.Owner=&F;}
 if(Run.Done)return;
 const float Time=F.Clock;
 auto Stop=[&](bool OK){
  Run.Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Encore complete FAIL t=%.2f views=%d"),Time,Run.Views);}
  else{UE_LOG(LogTemp,Display,TEXT("Encore complete PASS views=%d"),Run.Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Proof.Active||!PC||!F.P||
    F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.SaveFail||F.TrialFail||Time>24||
    !FParse::Param(Args,TEXT("FluxTrial"))||!FParse::Param(Args,TEXT("FluxEncore"))||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){Stop(false);return;}
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&Time>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.08f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,
    At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Encore OK %s"),Label);return true;}
  UE_LOG(LogTemp,Error,TEXT("Encore FAILED %s sector=%d clock=%.2f age=%.2f"),Label,F.P->Wave,Time,F.Age);
  F.TrialFail=true;return false;
 };
 auto Capture=[&](const TCHAR* Label){
  ++Run.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Encore"))+Label+TEXT(".png")),false,false);
 };
 const auto Right=EKeys::Gamepad_DPad_Right,A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto RB=EKeys::Gamepad_RightShoulder;
 auto& Trek=F.Trek;
 auto& Award=Trek.Encore;
 if(At(.20f)&&!Check(!F.Ready&&!F.Menu&&F.P->JourneyId==FluxJourney::Campaign&&F.P->CampaignSeed==757,
    TEXT("Disposable start"))){Stop(false);return;}
 Key(.44f,EKeys::Gamepad_DPad_Up);Key(.72f,Right);Key(1.f,A);
 if(At(1.40f)){
  if(!Check(!F.Ready&&F.Deck.Visible&&Trek.Mode(F)&&F.P->Wave==1&&F.P->CampaignSeed==758,
     TEXT("Fresh Expedition"))){Stop(false);return;}
  if(!Check(F.P->PetSlot==FieldPet::Cirrus&&F.Pets.Id==FieldPet::Cirrus,
     TEXT("Fresh Expedition deploys Cirrus"))){Stop(false);return;}
  Run.Profile=F.P.Get();
 }
 Key(1.60f,A);
 if(At(1.98f))Check(Trek.Choosing(F)&&Trek.Neutral,TEXT("Unsigned board"));
 Key(2.21f,A);
 if(At(2.58f)){
  if(!Check(F.Ready&&!F.Menu&&F.P.Get()==Run.Profile.Get()&&Driftbound::Signed(*F.P)&&
     F.P->TrekLane==Driftbound::Collection&&Award.Read(F.Age)==EStage::Inactive,TEXT("Signed discovery"))){Stop(false);return;}
  // Skip only the districts. Keep the actual seeded warden and its original HP.
  F.P->Wave=4;F.Sector();
  if(!Check(F.HasBoss&&Trek.Plan.Room==3&&Trek.Objective(*F.P)==Driftbound::Close&&
     F.Bots.Num()==1&&F.Bots[0].Boss()&&F.P->SpellSlot(1)==1,TEXT("Real close-range warden"))){Stop(false);return;}
  if(!Check(F.ChallengeTier==0&&!Driftbound::Count(F.P->TrekSeals)&&
     !F.BossPact.Guard.Remaining(F.Age)&&!F.BossPact.Flank.Drive.Enabled,
     TEXT("Unsealed keep with no extra shell or flank multiplier"))){Stop(false);return;}
  F.Spawn=500;F.Left=0;
 }
 if(Time<2.58f)return;
 if(!F.Ready||!F.HasBoss||F.Bots.Num()!=1||F.P.Get()!=Run.Profile.Get()){Stop(false);return;}
 auto& Warden=F.Bots[0];
 // Park the opponent outside Nova range to separate arming from contact.
 Warden.Attack=99;Warden.Stun=30;
 Warden.Pos=F.GetActorLocation()+FVector(1700,0,-98);
 Warden.Actor->SetActorLocation(Warden.At(85));
 auto Contact=[&](bool Close,float Expected,const TCHAR* Label){
  if(Warden.HP<=Expected)return Check(false,TEXT("Unexpectedly low target HP"));
  const float Before=Warden.HP;
  if(Close)Warden.Pos=F.GetActorLocation()+FVector(800,0,-98);
  F.Damage(0,1.f,false);
  const float Loss=F.Bots.Num()==1?Before-F.Bots[0].HP:-1.f;
  UE_LOG(LogTemp,Display,TEXT("Encore contact %s loss=%.5f expected=%.5f mark=%.3f age=%.3f openUntil=%.3f charged=%d"),
    Label,Loss,Expected,F.Pets.MarkScale,F.Age,Trek.Progress.OpenUntil,int(Award.Loaded));
  return Check(F.Bots.Num()==1&&FMath::IsNearlyEqual(Loss,Expected,.005f),Label);
 };
 if(At(2.92f)){
  if(!Contact(true,1.1f,TEXT("Ordinary opening hit")))return;
  Run.First=F.Age;Run.Due=Award.Due;
  Check(Award.Read(F.Age)==EStage::Waiting&&Award.Due==Run.First+7.f&&Trek.Progress.OpenUntil==Run.First+4.f,
   TEXT("First guard and seven seconds of live time"));
 }
 if(At(3.28f))Capture(TEXT("Opening"));
 Key(3.52f,Right);
 if(At(3.86f)){
  Check(F.Chart&&F.Menu&&Trek.Hint(F).Contains(TEXT("7s")),TEXT("Chart explains bonus"));
  Run.Pause=F.Age;Capture(TEXT("Map"));
 }
 if(At(4.18f))Check(F.Age==Run.Pause&&Award.Due==Run.Due,TEXT("Map does not advance the window"));
 Key(4.34f,B);
 if(At(9.5f))Check(!F.Menu&&Award.Read(F.Age)==EStage::Waiting&&F.Age>=Trek.Progress.OpenUntil,
  TEXT("Guard ended before the offer"));
 if(At(11.27f)){
  Check(Award.Read(F.Age)==EStage::Ready&&Trek.EncorePrompt(F).Contains(TEXT("RB")),TEXT("Ready after combat time"));
  Capture(TEXT("Ready"));
 }
 // Turn across the lane. A real slot-two fireball must spend mana but miss the warden.
 if(At(11.56f)){
  Run.Mana=F.Magic.Mana;Run.Casts=F.Magic.Casts[1];
  PC->SetControlRotation(FRotator(0,90,0));
 }
 const bool Aim=Time>=11.67f&&Time<12.16f;
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f,Time-Previous,1,FPlatformTime::Cycles64()));
 Key(11.92f,RB);
 if(At(12.35f)){
  Check(F.Magic.Casts[1]==Run.Casts+1&&F.Magic.Mana<Run.Mana&&F.Magic.Cooldown[1]>0&&F.Pulse<=0&&
   Award.Read(F.Age)==EStage::Charged,TEXT("LT + RB paid cast"));
  PC->SetControlRotation(FRotator::ZeroRotator);
  // The 17 m parking spot is inside the starting hawk's attack range. A
  // real mark buffs the ordinary point before the contract scales it. A
  // linked assist is worth another 8% if it landed after the paid cast.
  const auto& Team=F.Pets;
  const float Mark=Team.Answers==1?.20f:.12f;
  if(!Check(Team.Id==FieldPet::Cirrus&&Team.Contacts>0&&Team.Answers<=1&&
     Team.Marked.Get()==Warden.Actor&&Team.MarkTime>0&&FMath::IsNearlyEqual(Team.MarkScale,Mark,.0001f),
     TEXT("Live Cirrus mark on the parked warden")))return;
  auto Banked=[&](){
   return Award.Read(F.Age)==EStage::Charged&&!Award.SpentOnce&&Award.Due==Run.Due&&
    Trek.Progress.OpenUntil==Run.First+4.f&&Trek.Progress.OpenUntil<=F.Age;
  };
  if(!Contact(false,.85f*(1.f+Mark),TEXT("Closed guard scales a marked hit without Encore"))||
     !Check(Banked(),TEXT("Cirrus mark neither opens the guard nor spends the charge")))return;
  // Dismiss through the same team sync used by the companion menu. Repeat
  // the unit hit on the same target, in the same frame, with no mark.
  F.P->PetSlot=FieldPet::Alone;F.Pets.Sync(F);
  if(!Check(Team.Id==FieldPet::Alone&&!Team.Marked.IsValid()&&Team.MarkTime==0&&Team.MarkScale==0,
     TEXT("Solo clears target paint"))||
     !Contact(false,.85f,TEXT("No damage bonus through a closed guard")))return;
  Check(Banked()&&Trek.EncorePrompt(F).Contains(TEXT("Open guard")),TEXT("Charge retained"));
 }
 if(At(12.69f))Capture(TEXT("Held"));
 const float Extra=.08f*Warden.Max;
 if(At(13.02f)){
  if(!Contact(true,1.1f+Extra,TEXT("One weak hit spends the charge on reopen"))||
     !Contact(true,1.1f,TEXT("A second pellet gets no additional award")))return;
  Check(!Award.Loaded&&Award.SpentOnce&&Award.Due==F.Age+7.f,TEXT("Rearmed seven seconds after spend"));
 }
 if(At(13.31f))Capture(TEXT("Hit"));
 if(At(20.48f)){
  Run.Mana=F.Magic.Mana;
  Check(Award.Read(F.Age)==EStage::Ready&&F.Pulse<=0&&!F.SpellAim,TEXT("Manual Nova available"));
 }
 Key(20.75f,RB);
 if(At(21.11f)){
  Check(F.Pulse>0&&F.Magic.Mana>=Run.Mana&&F.Magic.Casts[1]==Run.Casts+1&&Award.Loaded,
   TEXT("RB alone arms without mana or aim"));
  if(!Contact(true,1.1f+Extra,TEXT("Nova charge paid on a weak hit")))return;
 }
 if(At(21.48f)){
  F.P->PetSlot=FieldPet::Cirrus;
  F.Sector();
  Check(!Award.Loaded&&!Award.SpentOnce&&Award.Read(F.Age)==EStage::Inactive&&Run.Views==5&&
   F.Pets.Id==FieldPet::Cirrus&&!F.Pets.Marked.IsValid()&&!F.Pets.Contacts,
   TEXT("Retry clears all temporary state"));
  Stop(!F.TrialFail);
 }
}
#endif
