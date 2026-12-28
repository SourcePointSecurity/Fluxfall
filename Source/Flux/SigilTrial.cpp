#include "Field.h"
#include "Camera/CameraComponent.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxSigilTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Done=false;Views=0;}
 if(Done)return;
 const float T=F.Clock;
 const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Finish=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Sigil complete FAIL at %.3f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Sigil complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||T>17||F.TrialFail||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxSigil"))||
    (Shots&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Finish(false);return;}
 auto& P=*F.P;
 auto At=[&](float S){return Previous<S&&S<=T;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float S,FKey K){
  if(At(S)||At(S+.077f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(S)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Msg){
  if(!OK){F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Sigil FAILED %s t=%.3f menu=%d tree=%d node=%d lv=%d"),Msg,T,int(F.Menu),int(F.Tree),F.Node,P.Level);}
  else{UE_LOG(LogTemp,Display,TEXT("Sigil OK %s"),Msg);}
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Shots)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture pending"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto Right=EKeys::Gamepad_DPad_Right,Down=EKeys::Gamepad_DPad_Down,Up=EKeys::Gamepad_DPad_Up;
 auto& Ink=F.Insignia;
 static float Frozen;
 static int Original[2];
 static VanguardInk::Mark Old;
 if(At(.15f)){
  Check(!F.Ready&&!P.SigilKnown&&P.Wave==1,TEXT("New trial"));
  F.Anomaly=0;F.Spawn=999;F.Left=20;F.BossPending=false;F.Evade=90;
  for(auto& Enemy:F.Bots)Enemy.Stun=99;
 }
 Tap(.31f,A);
 if(At(.68f)){
  Check(F.Ready,TEXT("Controller deploy"));
  P.Wave=6;F.AddBot(102);
  if(F.Bots.IsEmpty()||F.Bots.Last().Patrol.Kind!=2){Check(false,TEXT("Kilnback asset or spawn"));return;}
  F.Bots.Last().Variant=0;
  F.Damage(F.Bots.Num()-1,999999.f);
  Original[0]=P.Catalyst(0);Original[1]=P.Catalyst(1);
  Check(P.SigilKnown==2&&P.SigilWave==6&&Ink.Notice==2&&!P.SigilEtched,TEXT("Real defeat opens Furnace"));
  Ink.Credit(F,1,1);
  Check(P.SigilKnown==2,TEXT("No second reward"));
 }
 if(At(1.12f))Snap(TEXT("VanguardFind"));
 Tap(1.47f,EKeys::G);Tap(1.77f,EKeys::Gamepad_Special_Left);
 Tap(2.09f,EKeys::Gamepad_FaceButton_Top);Tap(2.09f,A);
 if(At(2.35f)){
  Check(F.Menu&&F.Tree&&F.Rituals.Open&&Ink.Open&&Ink.Row==1&&!Ink.School&&P.Catalyst(0)==Original[0],TEXT("Opening chord consumes confirm"));
  Snap(TEXT("VanguardFurnace"));
 }
 Tap(2.59f,Up);Tap(2.81f,A);
 if(At(3.05f)){
  Check(!Ink.Row&&!Ink.Status.IsEmpty()&&P.Catalyst(0)==Original[0],TEXT("Locked Loom"));
  Snap(TEXT("VanguardLoom"));
  P.Wave=10;P.EarnSigil(1,true,true);P.Wave=14;P.EarnSigil(3,true,true);
  P.Wave=17;P.EarnSigil(4,true,true);P.Wave=22;P.EarnSigil(2,false,true);
 }
 Tap(3.31f,Down);Tap(3.55f,Right);Tap(3.55f,A);
 if(At(3.79f))Check(Ink.School==1&&P.Catalyst(1)==Original[1]&&Ink.Row==1,TEXT("Browse wins chord"));
 Tap(4.02f,EKeys::Gamepad_DPad_Left);Tap(4.27f,A);
 if(At(4.51f)){
  Check(P.Catalyst(0)==6&&P.SigilEtched==15&&Ink.Open,TEXT("Furnace equipped"));
  Snap(TEXT("VanguardEquipped"));
 }
 Tap(4.81f,Down);
 if(At(5.11f))Snap(TEXT("VanguardHaven"));
 Tap(5.35f,Down);
 if(At(5.63f)){
  Check(Ink.Row==3&&P.Catalyst(0)==6,TEXT("Comparison preserves gear"));
  Snap(TEXT("VanguardZenith"));
 }
 Tap(5.9f,B);Tap(6.19f,B);Tap(6.49f,EKeys::G);
 if(At(6.8f)){
  Check(!Ink.Open&&!F.Rituals.Open&&!F.Menu,TEXT("Return to field"));
  for(auto& Unit:F.Bots)if(IsValid(Unit.Actor))Unit.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.Spawn=999;F.Left=36;F.AddBot(0);
  if(F.Bots.Num()!=1){Check(false,TEXT("Target spawn"));return;}
  auto& Enemy=F.Bots.Last();
  Enemy.Pos=Enemy.Prev=F.Nav.OnFloor(FVector(740,0,0));
  Enemy.Turn=180;Enemy.HP=Enemy.Max=50000;Enemy.Attack=Enemy.Stun=99;Enemy.Wind=0;
  Enemy.Actor->SetActorLocationAndRotation(Enemy.At(85),FRotator(0,180,0));
  F.Ammo=10;F.Mags.Add(P.Equipped,10);F.Reload=F.Fire=F.Swap=0;
  F.Magic.Cooldown[0]=0;F.Magic.Mana=F.Magic.MaxMana;
  PC->SetControlRotation((Enemy.At(125)-F.Eye->GetComponentLocation()).Rotation());
  Old=Ink.Release(F);
 }
 Tap(7.21f,EKeys::One);
 if(At(7.64f)){
  Check(Ink.Prime.Live(F.Age)&&Ink.Prime.Kind==2&&Ink.Prime.Span==6&&F.Magic.Cooldown[0]>0,TEXT("Paid lightning hit"));
  bool Used=false;
  if(F.Bots.IsEmpty()){Check(false,TEXT("Target vanished"));return;}
  Ink.Contact(F,F.Bots.Last(),Old,false,730,true,Used);
  Ink.Contact(F,F.Bots.Last(),Ink.Release(F),false,1001,true,Used);
  Check(!Used&&F.Ammo==10&&Ink.Prime.Live(F.Age),TEXT("Stale and out-of-range preserve timer"));
 }
 if(At(8.63f))Snap(TEXT("VanguardPrimed"));
 Tap(8.9f,EKeys::G);
 if(At(9.17f)){Check(F.Menu,TEXT("Pause"));Frozen=F.Age;}
 if(At(9.61f))Check(F.Age==Frozen&&Ink.Prime.Live(F.Age),TEXT("Pause freezes charge"));
 Tap(9.82f,EKeys::G);
 if(At(10.09f)&&F.Bots.Num())PC->SetControlRotation((F.Bots.Last().At(125)-F.Eye->GetComponentLocation()).Rotation());
 if(T>=10.11f&&T<=11.f)
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTriggerAxis,float(T>=10.41f&&T<10.49f),T-Previous,1,FPlatformTime::Cycles64()));
 if(At(10.86f)){
  Check(!F.Menu&&!Ink.Prime.Kind&&Ink.Flash>0&&F.Ammo>10&&F.Ammo<=P.Magazine(),TEXT("One primary refill on right trigger"));
  Snap(TEXT("VanguardProc"));
 }
 if(At(11.2f)){
  auto Ticket=Ink.Paid(F,0);Ink.Land(F,Ticket);
  Check(Ink.Prime.Live(F.Age),TEXT("Swap fixture"));
 }
 Tap(11.51f,EKeys::G);Tap(11.83f,EKeys::BackSpace);Tap(12.16f,EKeys::C);Tap(12.48f,EKeys::R);
 if(At(12.73f))Check(Ink.Open&&!P.Catalyst(0)&&!Ink.Prime.Kind&&P.CatalystOwned(0,6),TEXT("Keyboard removal cancels without losing inventory"));
 Tap(13.f,EKeys::SpaceBar);
 if(At(13.3f)){
  Check(P.Catalyst(0)==6&&!Ink.Prime.Kind,TEXT("Reequip never restores charge"));
  Finish(!Shots||Views==8);
 }
}
#endif
