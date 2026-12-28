#include "Field.h"
#include "Camera/CameraComponent.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"

// Existing throwaway test profile only. Skip the ordinary combat between
// fixtures. The first release uses the actual paid cast and gun path.
void FluxLoomTrial(AField& F,float Previous)
{
 struct FRehearsal{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Views=0;
  float Countdown=0;
  bool Done=false;
 };
 static FRehearsal Run;
 if(Previous<=0||Run.Owner.Get()!=&F){Run=FRehearsal{};Run.Owner=&F;Run.Profile=F.P.Get();}
 if(Run.Done)return;
 const float T=F.Clock;
 auto Stop=[&](bool Success){
  Run.Done=true;
  if(Success&&!F.TrialFail){
   UE_LOG(LogTemp,Display,TEXT("LoomTrial complete PASS checks=%d views=%d"),Run.Checks,Run.Views);
  }else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("LoomTrial complete FAIL t=%.2f checks=%d"),T,Run.Checks);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.TrialFail||F.Proof.Active||F.Practice||!F.P||F.Story||
    Run.Profile.Get()!=F.P.Get()||T>20||!FParse::Param(FCommandLine::Get(),TEXT("FluxLoom"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto& P=*F.P;
 auto& W=F.Loom;
 const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto At=[&](float Time){return Previous<Time&&Time<=T;};
 auto Check=[&](bool OK,const TCHAR* Note){
  ++Run.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("LoomTrial FAIL %s t=%.2f wave=%d draft=%d worn=%d armed=%d fired=%d victims=%d targets=%d lock=%.2f"),Note,T,P.Wave,W.Board.Draft,P.LoomCode,W.Triggers,W.Pulses,W.Victims,F.Bots.Num(),W.Clock.Lock);
  }else{
   UE_LOG(LogTemp,Display,TEXT("LoomTrial OK %s"),Note);
  }
 };
 auto Snap=[&](const TCHAR* Tag){
  if(!Shots)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture overlap"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   FString::Printf(TEXT("Loom%s.png"),Tag),false,false);
  ++Run.Views;
 };
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Time,FKey K){
  if(At(Time)||At(Time+.07f))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,
    At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,V,T-Previous,1,FPlatformTime::Cycles64()));};
 if(At(.09f)){
  F.Ready=true;P.JourneyId=1;P.Wave=1;P.TrekPaid=P.TrekHall=P.LoomCode=0;
  P.Equipped=0;P.EquipSpell(0,0);F.Sector();
 }
 F.Spawn=99;
 auto Pair=[&](){
  // Signing the contract can spawn an escort before the first menu closes.
  // Isolate the two targets so the nearby escort cannot absorb a cut.
  for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.Spawn=99;F.Left=15;F.BossPending=false;
  F.AddBot(0);F.AddBot(1);
  Check(F.Bots.Num()==2,TEXT("isolated pair"));
  return F.Bots.Num()==2;
 };
 Key(.30f,EKeys::Gamepad_FaceButton_Bottom);
 Key(.60f,EKeys::Gamepad_DPad_Left);
 Key(.82f,EKeys::Gamepad_Special_Left);
 Key(1.04f,EKeys::Gamepad_RightThumbstick);
 if(At(1.28f)){
  Check(F.Menu&&F.HeroPage&&F.Builds.Active&&W.Board.Active&&W.Board.Draft==1&&P.LoomCode==0,TEXT("open on first playable recipe"));
  Snap(TEXT("First"));
 }
 Key(1.40f,EKeys::Gamepad_DPad_Left);
 Key(1.60f,EKeys::Gamepad_FaceButton_Top);
 Key(1.80f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.f)){
  Check(W.Board.Active&&W.Board.Draft==27&&!P.LoomCode&&!W.Note.IsEmpty(),TEXT("preview full locked set without changing gear"));
  Snap(TEXT("Locked"));
 }
 Key(2.14f,EKeys::Gamepad_FaceButton_Right);
 Key(2.34f,EKeys::G);
 Key(2.54f,EKeys::Enter);
 Key(2.77f,EKeys::Gamepad_FaceButton_Left);
 if(At(3.f)){
  Check(P.LoomCode==1&&F.Builds.Active&&!W.Board.Active&&P.Presets.IsValidIndex(0)&&P.Presets[0].LoomCode==1,TEXT("keyboard wear and gamepad save"));
 }
 Key(3.14f,EKeys::Gamepad_FaceButton_Right);
 Key(3.36f,EKeys::Gamepad_FaceButton_Right);
 Key(3.58f,EKeys::Gamepad_FaceButton_Right);
 if(At(3.80f)){
  Check(!F.Menu&&W.Clock.Code==1,TEXT("return through existing crew path"));
  if(!Pair()){Stop(false);return;}
  for(int I=0;I<F.Bots.Num();++I){
   auto& B=F.Bots[I];
   B.Pos=B.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(760,I*172,0));
   B.HP=B.Max=99999;B.Attack=120;B.Stun=20;F.Anim(B,.016f,0);
  }
  F.Magic.Mana=F.Magic.MaxMana;F.Magic.Cooldown[0]=0;
 }
 if(T>=3.80f&&T<5.42f&&F.Bots.Num()>=2){
  PC->SetControlRotation((Wildhunt::Body(F.Bots[T<4.73f?0:1])-F.Eye->GetComponentLocation()).Rotation());
 }
 Axis(EKeys::Gamepad_LeftTriggerAxis,T>=3.97f&&T<4.35f?1.f:0.f);
 Key(4.16f,EKeys::Gamepad_LeftShoulder);
 if(At(4.63f)){
  Check(W.Triggers==1&&W.Clock.Shot()!=0&&W.Pulses==0,TEXT("real spell damage primes once across a chain"));
  Snap(TEXT("Primed"));
 }
 Axis(EKeys::Gamepad_RightTriggerAxis,T>=5.10f&&T<5.38f?1.f:0.f);
 if(At(5.30f))Snap(TEXT("Release"));
 if(At(5.54f)){
  Check(W.Pulses==1&&W.Victims==2&&W.Clock.Lock>5&&F.Ammo<P.Magazine(),TEXT("automatic fire resolves one area stagger"));
  Run.Countdown=W.Clock.Lock;
 }
 Key(5.64f,EKeys::J);
 Key(5.87f,EKeys::BackSpace);
 Key(6.06f,EKeys::G);
 Key(6.26f,EKeys::R);
 Key(6.46f,EKeys::Enter);
 if(At(6.68f)){
  Check(!P.LoomCode&&!W.Board.Active&&F.Builds.Active&&W.Clock.Lock>=Run.Countdown-.25f,TEXT("remove preserves cooldown and pauses while editing"));
 }
 Key(6.81f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(7.01f)){
  Check(P.LoomCode==1&&!F.Builds.Active&&W.Clock.Lock>4,TEXT("recall restores equipment without free proc"));
  P.Wave=17;P.TrekPaid=4;P.TrekHall=5;P.TrekLane=Driftbound::Temper;P.TrekGun=0;F.Sector();
 }
 Key(7.26f,EKeys::J);Key(7.46f,EKeys::BackSpace);Key(7.66f,EKeys::G);
 Key(7.86f,EKeys::Right);
 Key(8.06f,EKeys::Down);Key(8.26f,EKeys::Left);
 if(At(8.46f)){
  Check(W.Board.Active&&W.Board.Draft==8&&P.LoomCode==1,TEXT("hybrid options do not auto equip"));
  Snap(TEXT("Mix"));
 }
 Key(8.58f,EKeys::Gamepad_FaceButton_Top);
 if(At(8.80f)){
  Check(W.Board.Draft==27&&P.TrekPaid==4,TEXT("match set from any row"));Snap(TEXT("Set"));
 }
 Key(8.92f,EKeys::Enter);
 Key(9.13f,EKeys::Escape);
 Key(9.35f,EKeys::Gamepad_FaceButton_Right);
 Key(9.55f,EKeys::Gamepad_FaceButton_Right);
 if(At(9.83f)){
  Check(P.LoomCode==27&&!F.Menu&&P.Presets[0].LoomCode==1,TEXT("wearing a new set leaves saved slot untouched"));
  if(!Pair()){Stop(false);return;}
  for(int I=0;I<2;++I){
   auto& B=F.Bots[I];B.HP=B.Max=20000;B.Pos=B.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(520,I*74,0));B.Stun=10;F.Anim(B,.016f,0);
  }
  // Exercise the deferred cut with a forced lethal bystander, so removing it
  // moves the direct target into another slot before the second half cut.
  const FVector Spot=Wildhunt::Body(F.Bots[1]);
  F.Bots[0].HP=2;
  W.Arm(F,W.Clock.Permit(),F.Eye->GetComponentLocation(),Spot);
  const unsigned Pass=W.Clock.Shot();
  bool Used=false;
  W.Hit(F,F.Bots[1],Pass,0,0,Used);W.Hit(F,F.Bots[1],Pass,0,0,Used);
  Check(W.Clock.Half&&!W.Clock.Queued,TEXT("pellets share one contact"));
  Used=false;W.Hit(F,F.Bots[1],Pass,0,0,Used);
  Check(W.Clock.Queued&&F.Bots[0].HP==2,TEXT("enemy list unchanged during shot"));
  const auto Direct=TWeakObjectPtr<AActor>(F.Bots[1].Actor);
  const int Power=SpellLoom::Cut(P.Level);
  W.Tick(F,.02f);
  auto* Left=F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==Direct.Get();});
  Check(W.Victims==2&&Left&&FMath::IsNearlyEqual(Left->HP,20000.f-.5f*Power),TEXT("one splash and a weaker second cut survive remove-at-swap"));
  if(!Left){Stop(false);return;}
  W.Clock.Tick(7.f);P.LoomCode=14;W.Change(F);
  F.Magic.Mana=0;F.Ammo=FMath::Max(0,P.Magazine()-10);F.Reload=0;const int Before=F.Ammo;
  W.Arm(F,W.Clock.Permit(),F.Eye->GetComponentLocation(),Wildhunt::Body(*Left));
  Used=false;W.Hit(F,*Left,W.Clock.Shot(),0,0,Used);
  Check(!W.Clock.Queued&&W.Clock.Left>0,TEXT("wrong stance preserves line"));
  Used=false;W.Hit(F,*Left,W.Clock.Shot(),0,1,Used);W.Tick(F,.02f);
  Check(F.Ammo==Before+SpellLoom::Rounds(P.Magazine())&&F.Magic.Mana==6&&F.Mags.FindRef(0)==F.Ammo,TEXT("supply grants bounded ammo and mana"));
  Stop(!Shots||Run.Views==6);
 }
}
#endif
