#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxGuideTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done,Assist;
 static int Views,Ammo;
 static float Frozen;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Done=false;Views=Ammo=0;Frozen=0;}
 if(Done)return;
 const float T=F.Clock;
 const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Finish=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Lighthouse complete FAIL t=%.3f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Lighthouse complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||T>15||F.TrialFail||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxGuide"))||
    (Shots&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Finish(false);return;}
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float Time){return Previous<Time&&Time<=T;};
 auto Key=[&](float Time,FKey K){
  if(At(Time)||At(Time+.076f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,T-Previous,1,FPlatformTime::Cycles64()));};
 auto& Book=F.Lighthouse.Book;
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Lighthouse OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Lighthouse FAILED %s t=%.2f ready=%d menu=%d settings=%d lab=%d guide=%d tip=%d ammo=%d fire=%d"),
     Label,T,int(F.Ready),int(F.Menu),int(F.Settings),int(F.PadFeel.Page),Book.Page,int(Book.Showing),F.Ammo,int(F.Firing));
  }
 };
 auto Capture=[&](const TCHAR* Name){
  if(!Shots)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Pending capture"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Up=EKeys::Gamepad_DPad_Up,Down=EKeys::Gamepad_DPad_Down,Left=EKeys::Gamepad_DPad_Left,Right=EKeys::Gamepad_DPad_Right;
 const auto LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
 const bool Held=(T>=1.94f&&T<2.61f)||(T>=5.56f&&T<6.53f);
 Axis(EKeys::Gamepad_RightTriggerAxis,Held||(T>=6.87f&&T<7.05f)?1.f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,Held||(T>=7.46f&&T<7.96f)?1.f:0.f);
 Axis(EKeys::Gamepad_LeftY,Held?.75f:0.f);
 Axis(EKeys::Gamepad_RightX,Held?-.64f:0.f);
 if(At(.28f)){
  Check(!F.Ready&&!F.Menu&&Book.Fresh&&F.Deck.Visible,TEXT("Fresh operator screen"));
  Capture(TEXT("GuideTitle"));
 }
 Key(.45f,Down);Key(.45f,A);
 if(At(.69f)){
  Check(!F.Ready&&F.Menu&&Book.Page==0&&!F.Proof.Picker,TEXT("Help and deploy together cannot deploy"));
  Capture(TEXT("GuideFirstContact"));
 }
 Key(.82f,Right);Key(.82f,RB);
 if(At(1.08f)){
  Check(Book.Page==1&&F.P->Hero==0,TEXT("Two forward inputs advance one page"));
  Capture(TEXT("GuideMagic"));
 }
 Key(1.22f,Right);Key(1.22f,Left);
 if(At(1.39f))Check(Book.Page==1,TEXT("Opposite inputs cancel"));
 Key(1.51f,EKeys::Right);
 if(At(1.77f)){
  Check(Book.Page==2,TEXT("Keyboard page"));Capture(TEXT("GuideProgress"));
 }
 Key(1.85f,RB);Key(1.93f,X);
 if(At(2.08f)){
  Check(Book.Muted&&!F.Proof.Picker,TEXT("Mute without opening range"));
  Check(Book.Page==3,TEXT("Partner and combo page"));
  Capture(TEXT("GuidePartners"));
 }
 Key(2.17f,B);Key(2.17f,A);
 if(At(2.48f))Check(!F.Ready&&!Book.Active()&&!F.Menu&&!F.ConfirmQuit&&F.PadFeel.BlockRight,TEXT("Held triggers cannot deploy after guide"));
 Key(2.80f,EKeys::L);Key(3.01f,EKeys::R);Key(3.22f,EKeys::Escape);
 if(At(3.4f)){
  Check(!Book.Active()&&!Book.Muted&&!F.Menu&&!F.Ready,TEXT("Keyboard restore and close"));
  F.Spawn=999;F.Evade=90;
  if(F.Bots.Num()){
   auto& Target=F.Bots[0];Target.Stun=90;Target.HP=Target.Max=50000;
   Target.Pos=Target.Prev=F.Nav.OnFloor(FVector(1500,0,0));Target.Actor->SetActorLocation(Target.At(85));
  }
  Ammo=F.Ammo;
 }
 Key(3.52f,A);
 if(At(3.94f)){
  Check(F.Ready&&!F.Menu&&Book.Showing==BeaconGuide::Tip::Walk&&F.Ammo==Ammo,TEXT("Movement cue only in deployment"));
  Capture(TEXT("GuideDeployment"));
 }
 Key(4.07f,EKeys::Gamepad_Special_Left);
 if(At(4.27f)){
  Check(F.Settings&&!F.PadFeel.Page&&!Book.Active(),TEXT("Settings from gameplay"));
  Frozen=F.Age;Assist=F.PadFeel.Config.SlipAssist;Capture(TEXT("GuideControls"));
 }
 Key(4.42f,RB);Key(4.61f,Y);
 if(At(4.76f))Check(F.PadFeel.Page&&F.PadFeel.Config.SlipAssist!=Assist&&!Book.Active(),TEXT("Lab Y stays ring assist"));
 Key(4.87f,Y);Key(5.06f,LB);Key(5.25f,Y);
 if(At(5.43f))Check(F.Settings&&Book.Room&&Book.Active()&&F.PadFeel.Config.SlipAssist==Assist,TEXT("Reopen during campaign"));
 Key(5.72f,B);Key(5.72f,X);
 if(At(5.9f))Check(F.Settings&&!Book.Active()&&!Book.Muted&&F.Menu&&Frozen==F.Age,TEXT("Back returns to original settings without edits"));
 Key(6.03f,B);
 if(At(6.36f)){
  Check(!F.Menu&&!F.Settings&&!F.Firing&&F.PadFeel.BlockLeft&&F.PadFeel.BlockRight&&F.PadFeel.Move.Radius()==0&&
   F.PadFeel.Look.Radius()==0&&F.Ammo==Ammo&&F.Aim<.01f,TEXT("No held input leaks on resume"));
 }
 if(At(7.22f))Check(F.Ammo<Ammo&&!F.PadFeel.BlockRight,TEXT("Neutral and new trigger resume shooting"));
 Key(7.67f,RB);
 if(At(8.17f))Check(F.Magic.Casts[F.P->SpellSlot(1)]==1&&F.Magic.Mana<100&&F.Pulse<=0,TEXT("LT and RB still cast rather than Nova"));
 Key(8.32f,Up);
 if(At(8.49f))Check(F.Menu&&F.Tree&&F.Node<15&&!Book.Active(),TEXT("Skills accessible during tips"));
 Key(8.61f,B);Key(8.82f,B);Key(9.02f,EKeys::O);Key(9.23f,EKeys::L);
 if(At(9.41f))Check(Book.Room&&Book.Active()&&F.Settings,TEXT("Keyboard O then L works during play"));
 Key(9.57f,EKeys::Escape);Key(9.79f,EKeys::O);
 if(At(9.99f)){
  Check(!F.Menu&&!F.Settings&&!Book.Active(),TEXT("Keyboard exit"));
  F.ReturnHome();
 }
 Key(10.26f,X);Key(10.47f,Down);
 if(At(10.64f))Check(F.Proof.Picker&&!Book.Active(),TEXT("Range kit choices keep D-pad priority"));
 Key(10.79f,A);Key(11.04f,B);
 if(At(11.28f))Check(F.Proof.Active&&!F.Menu&&Book.Showing==BeaconGuide::Tip::None,TEXT("No automatic reminders in range"));
 Key(11.49f,EKeys::O);Key(11.70f,Y);Key(11.70f,EKeys::L);
 if(At(11.89f)){
  Check(F.Settings&&F.Proof.Active&&!Book.Active(),TEXT("Proofroom settings untouched"));
  Finish(!Shots||Views==7);
 }
}
#endif
