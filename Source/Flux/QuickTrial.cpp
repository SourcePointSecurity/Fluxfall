#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxQuickdrawTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static int Views,Drawn,PriorStrikes;
 static float Age,Reload,Heal,WalkSpeed,RightSprint;
 static FVector Rest;
 static bool Done;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Views=Drawn=0;Done=false;}
 if(Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Quickdraw complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Quickdraw complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>24.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxQuickdraw"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;
 auto& Q=F.Quick;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K,float Span=.078f){
  if(At(When)||At(When+Span))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float Value){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Value,T-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Quickdraw OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Quickdraw FAILED %s at %.2f menu=%d crew=%d forge=%d wheel=%d setup=%d index=%d gun=%d ammo=%d layout=%d locker=%d strikes=%d nova=%.2f"),
     Label,T,int(F.Menu),int(F.HeroPage),F.ForgeRow,int(Q.Active),int(Q.Setup),Q.At,P.Equipped,F.Ammo,
     int(P.Edges.Layout),int(F.Blades.Open),F.Blades.Serial,F.Pulse);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
 };
 if(At(.14f)){
  P.CampaignSeed=F.Seed=757;P.Wave=10;P.Level=40;P.CacheWave=0;
  P.Owned={0,1,2,5,6,264};P.Equip(0);P.QuickSlots.Reset();P.RepairQuick();
  P.Rolls[0].Favorite=P.Rolls[1].Favorite=true;
  P.PrismMask=255;P.PrismRepair();P.PrismFit(1,Prism::Pair(Prism::Blink,Prism::Tandem));
  F.Sector();F.Ready=true;F.Anomaly=0;F.Spawn=999;F.Left=12;F.BossPending=false;F.ToastTime=0;
  for(auto& Bot:F.Bots)if(Bot.Actor)Bot.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();
  F.HP=P.MaxHP();F.Ammo=9;F.Mags.Add(0,9);F.Mags.Add(1,6);
 }
 const auto Stick=EKeys::Gamepad_RightThumbstick,West=EKeys::Gamepad_DPad_Left,Back=EKeys::Gamepad_FaceButton_Right;
 Key(.45f,West);
 if(At(.62f))Check(P.Edges.Layout==0&&!P.QuickEnabled&&F.Menu&&F.HeroPage&&!Q.Active,TEXT("Default D-pad left opens Crew"));
 Key(.72f,EKeys::Gamepad_FaceButton_Right);
 Key(.94f,EKeys::Gamepad_LeftThumbstick);
 Key(1.2f,EKeys::Gamepad_Special_Left);
 if(At(1.39f)){
  Check(F.Menu&&Q.Active&&Q.Setup&&Q.Candidate==0&&!P.QuickEnabled&&F.ForgeRow>=0,TEXT("View from Forge is setup, no home transition"));
  Snap(TEXT("QuickSetup"));
 }
 Key(1.61f,EKeys::Gamepad_FaceButton_Top);
 Key(1.82f,EKeys::Gamepad_DPad_Right);
 Key(2.02f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.18f)){
  Check(Q.Confirm==1&&P.QuickEnabled&&Q.At==1&&P.QuickId(0)==0&&P.QuickId(1)==1&&P.QuickId(5)>=0,TEXT("Autofill respects pins, exchange is not destructive"));
  Snap(TEXT("QuickExchange"));
 }
 Key(2.36f,EKeys::Gamepad_FaceButton_Right);
 if(At(2.51f))Check(Q.Active&&!Q.Confirm&&P.QuickId(0)==0&&P.QuickId(1)==1,TEXT("B cancels pending transaction first"));
 Key(2.57f,EKeys::Gamepad_FaceButton_Left);
 Key(2.78f,EKeys::Gamepad_FaceButton_Left);
 if(At(2.92f))Check(P.QuickId(1)<0&&P.Owned.Num()==6&&P.Roll(1).Favorite,TEXT("Clear keeps weapon and pin"));
 Key(3.f,EKeys::Gamepad_LeftShoulder);
 if(At(3.16f))Check(P.QuickId(1)==1&&P.Equipped==0&&F.Ammo==9,TEXT("Fill only vacant slots"));
 Key(3.3f,EKeys::Gamepad_FaceButton_Right);
 if(At(3.46f))Check(!Q.Active&&F.Menu&&F.ForgeRow>=0&&P.Owned.IsValidIndex(F.Cursor)&&P.Owned[F.Cursor]==0,TEXT("Setup exits to same Forge"));
 Key(3.54f,EKeys::Gamepad_FaceButton_Right);
 Key(3.77f,EKeys::Gamepad_RightThumbstick);
 if(At(3.95f))Check(F.Menu&&F.HeroPage&&!Q.Active,TEXT("R3 in Armory still opens Crew"));
 Key(4.03f,EKeys::Gamepad_RightThumbstick);
 if(At(4.21f))Check(F.Menu&&!F.HeroPage&&!Q.Active,TEXT("R3 from Crew returns to Armory without losing focus"));
 Key(4.31f,EKeys::Gamepad_FaceButton_Right);
 Key(4.55f,EKeys::Gamepad_FaceButton_Top,.10f);
 if(At(4.62f))Check(!F.Menu&&F.Arts.Grip.Armed&&P.Equipped==0&&F.Ammo==9,TEXT("Y waits for a tap or a class chord"));
 if(At(4.76f))Check(!F.Menu&&!F.Arts.Grip.Armed&&P.Equipped==1&&F.Ammo==6,TEXT("Releasing a Y tap draws the next pinned gun once"));
 Key(4.88f,EKeys::Q,.23f);
 if(At(5.04f))Check(P.Equipped==0&&F.Ammo==9&&Q.Remember==1,TEXT("Q while held still cycles pinned pair"));
 if(At(5.19f)){F.Reload=1.2f;F.Heal=7;F.Pulse=6;}
 const bool Held=T>=5.26f&&T<7.79f,Turn=T>=6.03f&&T<7.79f;
 Axis(EKeys::Gamepad_LeftY,Held?.94f:0.f);
 Axis(EKeys::Gamepad_RightX,Turn?.93f:Held&&T<5.74f?-.9f:0.f);
 Axis(EKeys::Gamepad_RightY,Turn?.65f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,((T>=6.18f&&T<7.79f)||(T>=8.05f&&T<8.2f))?1.f:0.f);
 Key(5.42f,EKeys::Gamepad_RightThumbstick);
 if(At(5.64f)){
  Check(Q.Active&&!Q.Setup&&F.Menu&&Q.At==0&&!Q.Pointer.Analog,TEXT("Existing held turn ignored on open"));
  Age=F.Age;Reload=F.Reload;Heal=F.Heal;Rest=F.GetActorLocation();
 }
 if(At(6.44f)){
  Check(Q.Active&&Q.At==1&&Q.Pointer.Analog&&P.Equipped==0&&F.Ammo==9,TEXT("Fresh stick chooses gun without firing"));
  Check(F.Age==Age&&F.Reload==Reload&&F.Heal==Heal&&F.Reload>0,TEXT("Wheel freezes simulation and does not complete reload"));
  Snap(TEXT("QuickWheel"));
 }
 Key(6.74f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(7.5f)){
  Check(!F.Menu&&!Q.Active&&P.Equipped==1&&Q.Remember==0&&F.Reload<=0&&F.Ammo==6&&F.Heal>4,TEXT("Confirmed draw restores partial magazine and keeps active cooldown"));
  Check(F.PadFeel.BlockMove&&F.PadFeel.BlockLook&&F.PadFeel.BlockRight&&!F.Firing&&F.BlockTrigger&&F.PadFeel.Move.Radius()==0&&
    FVector::Dist2D(Rest,F.GetActorLocation())<3,TEXT("Held movement, aim and trigger cannot leak through commit"));
 }
 if(At(7.97f))Check(!F.PadFeel.BlockMove&&!F.PadFeel.BlockLook&&!F.PadFeel.BlockRight&&!F.BlockTrigger&&F.Ammo==6,TEXT("Returning to center and releasing trigger rearms"));
 if(At(8.34f)){Drawn=F.Ammo;Check(Drawn>0&&Drawn<6,TEXT("Fresh trigger fires after release"));}
 Key(8.47f,EKeys::V);
 Key(8.68f,EKeys::MouseScrollDown);
 if(At(8.83f))Check(Q.Active&&Q.At==2,TEXT("Wheel scroll advances clockwise"));
 Key(8.91f,EKeys::One);
 if(At(9.14f)){
  Check(Q.Active&&Q.At==0&&P.Equipped==1&&Q.Remember==0,TEXT("Number binding previews without auto-equipping"));
  Snap(TEXT("QuickRecall"));
 }
 Key(9.37f,EKeys::R);
 if(At(9.55f))Check(!F.Menu&&P.Equipped==0&&Q.Remember==1&&F.Ammo==9,TEXT("Previous gun recalls stored magazine"));
 Key(9.69f,EKeys::MiddleMouseButton);
 Key(9.93f,EKeys::Two);
 Key(10.01f,EKeys::RightShift,.37f);
 Key(10.13f,EKeys::LeftMouseButton,.25f);
 if(At(10.29f))Check(Q.Blocked(EKeys::RightShift)&&!Q.Blocked(EKeys::LeftShift),TEXT("wheel latches only the held sprint key"));
 if(At(10.28f))Check(!Q.Active&&!F.Menu&&P.Equipped==1&&F.Ammo==Drawn&&Q.Blocked(EKeys::LeftMouseButton),TEXT("Mouse click commits without ammo gain and latches down"));
 if(At(10.49f))Check(!Q.Blocked(EKeys::RightShift),TEXT("right Shift rearms after release"));
 Key(10.53f,EKeys::V);
 Key(10.73f,EKeys::One);
 Key(10.94f,EKeys::Gamepad_FaceButton_Right);Key(10.94f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(11.10f))Check(!F.Menu&&!Q.Active&&P.Equipped==1&&!Q.Blocked(EKeys::LeftMouseButton),TEXT("Simultaneous cancel wins and mouse latch clears"));
 Key(11.18f,EKeys::H);
 if(At(11.34f))Check(F.Menu&&F.HeroPage&&!Q.Active,TEXT("H still opens Crew while enabled"));
 Key(11.42f,EKeys::Gamepad_FaceButton_Right);
 Key(11.64f,EKeys::T);
 Key(11.89f,EKeys::BackSpace);
 Key(12.13f,EKeys::C);
 if(At(12.31f))Check(Q.Active&&Q.Setup&&!P.QuickEnabled&&P.QuickId(1)==1,TEXT("Keyboard opts out without erasing assignments"));
 Key(12.43f,EKeys::Escape);Key(12.66f,EKeys::Escape);Key(12.89f,EKeys::Tab);
 // Exercise the saved melee binding through the locker. Only R3 is borrowed
 // by the wheel, and the normal action must come back on the very next press.
 if(At(13.07f)){
  Check(!F.Menu&&!F.HeroPage&&!Q.Active&&!P.QuickEnabled,TEXT("Leaving setup with Quickdraw disabled"));
  PriorStrikes=F.Blades.Serial;
 }
 auto Strike=[&](int Layout,int Count,const TCHAR* Label){
  Check(!Q.Active&&!F.Menu&&!F.HeroPage&&!P.QuickEnabled&&P.Edges.Layout==Layout&&F.Blades.Active()&&
   F.Blades.Serial==PriorStrikes+Count&&P.Equipped==1&&F.Ammo==Drawn,Label);
 };
 Key(13.15f,Stick);
 if(At(13.30f))Strike(0,1,TEXT("Opt-out immediately restores R3 melee without spending ammo"));
 Key(13.90f,West);
 if(At(14.05f))Check(F.Menu&&F.HeroPage&&!Q.Active,TEXT("D-pad left still opens Crew after opt-out"));
 Key(14.16f,Stick);Key(14.39f,Back);
 Key(14.65f,EKeys::B);Key(14.88f,Stick);Key(15.14f,Back);
 Key(15.38f,Stick);
 if(At(15.55f))Check(P.Edges.Layout==1&&F.Menu&&F.HeroPage&&!Q.Active,TEXT("D-pad melee layout restores R3 Crew"));
 Key(15.68f,Stick);Key(15.90f,Back);
 Key(16.14f,West);
 if(At(16.30f))Strike(1,2,TEXT("D-pad left strikes in the alternate layout"));
 Key(17.01f,EKeys::B);Key(17.25f,Stick);Key(17.48f,Back);
 if(At(18.78f))Check(P.Edges.Layout==2&&!F.Menu&&F.Pulse<=0,TEXT("Nova has naturally recovered before R3 test"));
 Key(18.94f,Stick);
 if(At(19.11f))Check(!F.Menu&&!Q.Active&&!F.Blades.Active()&&F.Pulse>0,TEXT("RB melee layout restores R3 Nova"));
 Key(19.36f,EKeys::Gamepad_RightShoulder);
 if(At(19.51f))Strike(2,3,TEXT("RB strikes during Nova cooldown"));
 // Verify actual character movement and priority when aiming.
 if(At(20.05f)){
  WalkSpeed=F.GetCharacterMovement()->MaxWalkSpeed;
  Q.TrialModifiers=true;
 }
 Key(20.15f,EKeys::RightShift,.73f);
 if(At(20.36f)){
  RightSprint=F.GetCharacterMovement()->MaxWalkSpeed;
  Check(WalkSpeed>0&&RightSprint>WalkSpeed*1.45f,TEXT("right Shift engages sprint"));
 }
 Key(20.43f,EKeys::RightMouseButton,.25f);
 if(At(20.59f))Check(F.Aim>.4f&&F.GetCharacterMovement()->MaxWalkSpeed<=WalkSpeed*1.01f,
  TEXT("aim overrides right Shift sprint"));
 Key(21.14f,EKeys::LeftShift,.23f);
 if(At(21.29f))Check(FMath::IsNearlyEqual(F.GetCharacterMovement()->MaxWalkSpeed,RightSprint,.1f),
  TEXT("both Shift keys give the same movement"));
 if(At(21.44f))Q.TrialModifiers=false;
 Key(21.52f,West);
 if(At(21.72f)){
  Check(!Q.Active&&F.HeroPage&&F.Menu&&P.QuickId(0)==0&&P.QuickId(1)==1&&P.Owned.Num()==6,TEXT("Crew, slots and weapons survive all three layouts"));
  Stop(!Gallery||Views==4);
 }
}
#endif
