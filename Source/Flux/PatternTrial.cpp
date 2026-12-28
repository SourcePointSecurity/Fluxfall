#include "Field.h"
#include "Camera/CameraComponent.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"

// Development-only controller replay on the existing transient profile.
// No profile, configuration or device access. Synthetic target health and
// a late MK fixture isolate charge, collision and movement behavior.
void FluxPatternsTrial(AField& F,float Previous)
{
 struct FPatternRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Views=0;
  float Countdown=0;
  unsigned Stamp=0;
  bool Done=false;
 };
 static FPatternRun Run;
 if(Previous<=0||Run.Owner.Get()!=&F){Run=FPatternRun{};Run.Owner=&F;Run.Profile=F.P.Get();}
 if(Run.Done)return;
 const float T=F.Clock;
 auto Stop=[&](bool Success){
  Run.Done=true;
  if(Success&&!F.TrialFail){
   UE_LOG(LogTemp,Display,TEXT("PatternsTrial complete PASS checks=%d views=%d"),Run.Checks,Run.Views);
  }else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("PatternsTrial complete FAIL t=%.2f checks=%d"),T,Run.Checks);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.TrialFail||F.Proof.Active||F.Practice||!F.P||F.Story||
    Run.Profile.Get()!=F.P.Get()||T>20||!FParse::Param(FCommandLine::Get(),TEXT("FluxPatterns"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto& P=*F.P;
 auto& W=F.Patterns;
 const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto At=[&](float Time){return Previous<Time&&Time<=T;};
 auto Check=[&](bool OK,const TCHAR* Note){
  ++Run.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("PatternsTrial FAIL %s t=%.2f wave=%d draft=%d worn=%d armed=%d fired=%d"),Note,T,P.Wave,W.Board.Choice,W.Press.Die,W.Press.Charge,W.Fires);
  }else{
   UE_LOG(LogTemp,Display,TEXT("PatternsTrial OK %s"),Note);
  }
 };
 auto Snap=[&](const TCHAR* Tag){
  if(!Shots)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture overlap"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   FString::Printf(TEXT("Patterns%s.png"),Tag),false,false);
  ++Run.Views;
 };
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Time,FKey K){
  if(At(Time)||At(Time+.07f))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,
    At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,V,T-Previous,1,FPlatformTime::Cycles64()));};
 if(At(.09f)){
  F.Ready=true;P.JourneyId=1;P.Wave=1;P.TrekPaid=P.TrekHall=0;
  P.Equipped=0;F.Sector();
 }
 F.Spawn=99;
 Key(.30f,EKeys::Gamepad_FaceButton_Bottom);
 Key(.58f,EKeys::Gamepad_Special_Right);
 if(At(.79f)){
  Check(F.Menu&&!F.Tree&&P.Owned.IsValidIndex(F.Cursor)&&P.Owned[F.Cursor]==0,TEXT("signed route to armory"));
  Snap(TEXT("Armory"));
 }
 Key(.92f,EKeys::Gamepad_LeftThumbstick);
 Key(1.13f,EKeys::Gamepad_RightThumbstick);
 if(At(1.33f)){
  Check(W.Board.Active&&W.Board.Id==0&&W.Board.Choice==1&&P.PatternCuts.IsEmpty(),TEXT("fresh preview keeps original weapon"));
  Snap(TEXT("First"));
 }
 Key(1.47f,EKeys::Gamepad_DPad_Down);
 Key(1.66f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(1.87f)){
  Check(W.Board.Active&&W.Board.Choice==2&&!W.Note.IsEmpty()&&P.PatternCuts.IsEmpty(),TEXT("locked design cannot print"));
  Snap(TEXT("Locked"));
 }
 Key(2.01f,EKeys::Gamepad_DPad_Up);
 Key(2.01f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.18f))Check(P.PatternCuts.IsEmpty()&&W.Board.Choice==1,TEXT("move plus A only moves"));
 Key(2.28f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.46f)){
  Check(PatternLaw::Worn(P,0)==1&&W.Press.Die==1&&W.Board.Active&&F.Ammo==P.Magazine(),TEXT("fit from pad without changing magazine"));
  Run.Stamp=W.Press.Ticket();
 }
 Key(2.57f,EKeys::Gamepad_FaceButton_Right);
 Key(2.78f,EKeys::Gamepad_FaceButton_Right);
 Key(2.99f,EKeys::Gamepad_FaceButton_Right);
 auto Targets=[&](){
  F.AddBot(0);F.AddBot(1);
  for(int I=0;I<F.Bots.Num();++I){
   auto& B=F.Bots[I];
   B.Pos=B.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(770,I?168:-168,0));
   B.HP=B.Max=99999;B.Attack=120;B.Stun=30;F.Anim(B,.016f,0);
  }
  Check(F.Bots.Num()>=2&&!F.Trek.Choosing(F),TEXT("signed range on live terrain"));
 };
 if(At(3.20f)){
  Check(!F.Menu&&!W.Board.Active&&W.Press.Ticket()==Run.Stamp,TEXT("leave through forge and armory"));
  Targets();
 }
 if(At(5.05f)){
  Check(W.Fires==1&&W.Bounces==1&&W.Press.Lock>5&&F.Ammo<P.Magazine(),TEXT("real RT group fires one arc"));
  P.GunXP[0]=1200;Run.Countdown=W.Press.Lock;
 }
 Key(5.16f,EKeys::Tab);
 Key(5.36f,EKeys::T);
 Key(5.56f,EKeys::G);
 Key(5.76f,EKeys::Down);
 if(At(5.97f)){
  Check(W.Board.Active&&W.Board.Choice==2&&PatternLaw::Worn(P,0)==1&&P.GunLevel(0)==9,TEXT("keyboard preview at MK nine"));
  Snap(TEXT("Master"));
 }
 Key(6.10f,EKeys::Enter);
 Key(6.29f,EKeys::Gamepad_FaceButton_Left);
 if(At(6.48f)){
  Check(W.Board.Active&&!W.Board.Choice&&W.Press.Die==2&&W.Press.Lock>=Run.Countdown-.26f,TEXT("new print preserves shared cooldown and X only previews removal"));
 }
 Key(6.61f,EKeys::Escape);
 Key(6.81f,EKeys::Escape);
 Key(7.01f,EKeys::Escape);
 if(At(7.23f)){
  Check(!F.Menu&&W.Press.Die==2&&PatternLaw::Worn(P,0)==2,TEXT("Esc cancels removal"));
  F.Sector();F.Spawn=99;Targets();
  bool Spent=false;
  if(F.Bots.Num())W.Hit(F,F.Bots[0],Run.Stamp,0,Spent,1,777,false);
  Check(!Spent&&!W.Press.Charge&&!W.Press.Lock,TEXT("old projectile ticket rejected after sector reset"));
 }
 if(At(9.32f)){
  Check(W.Press.Active>0&&W.Fires==1&&W.Press.Gold,TEXT("enhanced catch armed by RT"));
  Snap(TEXT("Catch"));
  const FVector Here=F.GetActorLocation();
  F.Bolt(Here+FVector(530,0,12),Here,1250,7);
 }
 if(At(10.01f)){
  Check(W.Blocks==1&&W.Press.Active==0&&F.Shield>0&&F.HP==P.MaxHP(),TEXT("real bolt stopped once and grants shield"));
 }
 Key(10.17f,EKeys::Gamepad_Special_Right);
 Key(10.37f,EKeys::Gamepad_LeftThumbstick);
 Key(10.57f,EKeys::Gamepad_RightThumbstick);
 Key(10.77f,EKeys::Gamepad_DPad_Down);
 if(At(10.97f)){
  Check(W.Board.Choice==3&&W.Press.Die==2,TEXT("preview passage without overwriting"));
  Snap(TEXT("Passage"));
 }
 Key(11.10f,EKeys::Gamepad_FaceButton_Bottom);
 Key(11.30f,EKeys::Gamepad_FaceButton_Right);
 Key(11.50f,EKeys::Gamepad_FaceButton_Right);
 Key(11.70f,EKeys::Gamepad_FaceButton_Right);
 if(At(11.91f)){
  Check(!F.Menu&&PatternLaw::Worn(P,0)==3,TEXT("passage equipped"));
  F.Sector();F.Spawn=99;Targets();
 }
 if(At(13.94f)){
  Check(W.Press.Active>0&&!W.Steps,TEXT("move prompt before step"));
  F.DashCD=5;F.Magic.Mana=0;
  Snap(TEXT("Move"));
 }
 Axis(EKeys::Gamepad_LeftY,T>=14.10f&&T<14.85f?1.f:0.f);
 if(At(15.12f)){
  Check(W.Steps==1&&!W.Press.Active&&F.Magic.Mana>=18&&F.DashCD<2.2f,TEXT("left stick exits ring, dash and mana awarded once"));
  Stop(!Shots||Run.Views==7);
 }
 const bool One=T>=3.40f&&T<4.78f;
 const bool Two=T>=7.76f&&T<9.07f;
 const bool Three=T>=12.48f&&T<13.72f;
 if((One||Two||Three)&&F.Bots.Num()>=2){
  const int I=One&&T>=3.88f?1:0;
  PC->SetControlRotation((Wildhunt::Body(F.Bots[I])-F.Eye->GetComponentLocation()).Rotation());
 }
 Axis(EKeys::Gamepad_RightTriggerAxis,One||Two||Three?1.f:0.f);
}
#endif
