#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Components/BoxComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FluxEdgeTrial(AField& F,APlayerController& PC,float Previous)
{
 struct FProof {
  TWeakObjectPtr<AActor> Wall;
  int Checks=0,Before=0,Shots=0,Recorded=0,Training=0,Ammo=0,Hold=0,Rank=0;
  bool Ended=false;
 };
 static FProof Run;
 if(Run.Ended)return;
 const float T=F.Clock;
 auto& P=*F.P;
 auto& B=P.Edges;
 auto& E=F.Blades;
 const TCHAR* Args=FCommandLine::Get();
 auto Finish=[&](bool OK){
  Run.Ended=true;
  if(Run.Wall.IsValid())Run.Wall->Destroy();
  F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("EdgeTrial complete %s checks=%d captures=%d hits=%d kill=%d"),OK?TEXT("PASS"):TEXT("FAIL"),Run.Checks,Run.Shots,E.Hits,E.Downs);
  FPlatformMisc::RequestExit(false);
 };
 auto Test=[&](bool OK,const TCHAR* Why){
  ++Run.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("EdgeTrial FAIL %s t=%.3f menu=%d open=%d item=%d family=%d layout=%d serial=%d time=%.2f hits=%d kills=%d ammo=%d first=%.2f aim=%.2f ready=%d"),
    Why,T,int(F.Menu),int(E.Open),B.Worn(),E.Family,B.Layout,E.Serial,E.Playback,E.Hits,P.Kills,F.Ammo,F.Bots.Num()?F.Bots[0].HP:-1.f,F.Aim,int(F.Ready));
   Finish(false);
  }
  return OK;
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.TrialFail||F.SaveFail||F.Practice||F.Proof.Active||P.SaveRevision()||
   !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){Finish(false);return;}
 auto At=[&](float X){return Previous<X&&T>=X;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](FKey K,bool Down){PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 auto Tap=[&](FKey K,float X){if(At(X)||At(X+.073f))Key(K,At(X));};
 auto Shot=[&](const TCHAR* Label){
  if(!FParse::Param(Args,TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Edge%s.png"),Label),false,false);
  Run.Shots++;
 };
 const auto RS=EKeys::Gamepad_RightThumbstick,OK=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
 const auto Left=EKeys::Gamepad_DPad_Left,LB=EKeys::Gamepad_LeftTrigger;
 const auto Up=EKeys::Gamepad_FaceButton_Top,Next=EKeys::Gamepad_RightShoulder;
 if(At(.15f)){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=5;P.Wave=1;P.Hero=0;P.Spec=0;P.PetSlot=0;P.Alloy=89;P.QuickEnabled=false;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Aim=0;F.Swap=0;
  PC.SetControlRotation(FRotator::ZeroRotator);
  if(!Test(F.Bots.Num()>0&&B.Total()==EdgeLaw::Families&&B.Worn()==0&&B.Repeat&&!E.Open,TEXT("new slot")))return;
  for(auto& Bot:F.Bots){Bot.Stun=999;Bot.Attack=999;}
  auto& V=F.Bots[0];
  V.Pos=V.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(183,0,0));
  V.HP=V.Max=500000;V.Turn=180;F.Anim(V,.016f,0);
  Run.Ammo=F.Ammo;
 }
 if(At(.44f))Shot(TEXT("Hint"));
 Tap(RS,.63f);
 if(At(.76f)){
  if(!Test(E.Active()&&F.BladeView.Visible()&&E.Id==0&&!F.HeroPage,TEXT("R3 begins a light strike")))return;
  Shot(TEXT("Cutlass"));
 }
 if(At(1.07f)&&!Test(E.Hits==1&&!E.Active()&&B.Marks(0)==1&&F.Ammo==Run.Ammo,TEXT("one press, one hit, no bullet")))return;
 Tap(RS,1.15f);Tap(RS,1.62f);
 if(At(1.955f)){
  if(!Test(E.Active()&&E.Heavy&&E.Combo==2&&E.Hits==3&&B.Marks(0)==5,TEXT("heavy combo")))return;
  Shot(TEXT("Combo"));
 }
 if(At(2.24f)){
  if(!Test(!E.Active()&&!F.BladeView.Visible(),TEXT("view restores")))return;
  AActor* W=F.GetWorld()->SpawnActor<AActor>();Run.Wall=W;
  auto* Box=NewObject<UBoxComponent>(W);W->SetRootComponent(Box);Box->SetBoxExtent(FVector(9,150,380));
  Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
  Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();
  W->SetActorLocation(F.Eye->GetComponentLocation()+FVector(95,0,0));
 }
 Tap(EKeys::X,2.41f);
 if(At(2.94f)){
  if(!Test(E.Serial==4&&E.Hits==3&&B.Marks(0)==5,TEXT("cover prevents contact and XP")))return;
  if(Run.Wall.IsValid())Run.Wall->Destroy();
  Key(LB,true);
 }
 Tap(Left,3.15f);
 if(At(3.39f)){
  Key(LB,false);
  if(!Test(E.Open&&F.Menu&&E.Portrait.IsValid()&&!F.HeroPage,TEXT("aim left opens melee")))return;
  Shot(TEXT("Locker"));
 }
 Tap(Next,3.62f);
 Tap(OK,3.95f);
 if(At(4.18f)){
  if(!Test(B.Worn()==12&&E.Family==1&&E.Choice==12,TEXT("free maul")))return;
  Shot(TEXT("Maul"));
 }
 Tap(EKeys::Gamepad_FaceButton_Left,4.32f);
 if(At(4.56f)&&!Test(E.Confirm==1&&P.Alloy==89&&!B.Temper(12),TEXT("upgrade requires confirmation")))return;
 Tap(Back,4.65f);
 Tap(EKeys::Gamepad_FaceButton_Left,4.86f);
 Tap(OK,5.1f);
 if(At(5.3f)&&!Test(P.Alloy==71&&B.Temper(12)==1&&!E.Confirm,TEXT("one tune debit")))return;
 Tap(Up,5.44f);Tap(OK,5.72f);
 if(At(5.96f)){
  if(!Test(E.SkillPage&&B.Skill(1)==1,TEXT("first point trains")))return;
  Shot(TEXT("Skills"));
 }
 Tap(EKeys::Gamepad_FaceButton_Left,6.07f);Tap(OK,6.32f);
 if(At(6.49f)&&!Test(B.Skill(1)==0,TEXT("free reset")))return;
 Tap(Back,6.6f);Tap(RS,6.84f);Tap(Back,7.13f);
 if(At(7.39f)&&!Test(!E.Open&&!F.Menu&&B.Layout==1,TEXT("bind and exit")))return;
 Tap(Left,7.6f);
 if(At(7.96f)){
  if(!Test(E.Active()&&E.Id==12&&F.BladeView.Visible()&&E.Hits==4,TEXT("D-pad swing")))return;
  Shot(TEXT("Crush"));
 }
 if(At(9.15f)){B.Layout=2;Run.Hold=E.Serial;Key(Next,true);}
 if(At(10.88f)){
  Key(Next,false);
  if(!Test(E.Serial==Run.Hold+3&&E.Heavy&&F.Pulse<=0,TEXT("held RB chains without nova")))return;
 }
 if(At(11.57f)){
  if(!Test(!E.Active()&&E.Hits==7&&B.Marks(1)>0,TEXT("hold release ends combo")))return;
  B.Layout=0;B.Equip(0);P.QuickEnabled=true;
  Key(LB,true);
 }
 Tap(RS,11.83f);
 // A missed cutlass technique keeps its charge while the maul is worn.
 // Aimed R3 must start the swing without a wheel at the original input
 // deadline. Wake weave's contact frame falls just outside that window.
 if(At(12.08f)&&!Test(E.Active()&&!F.Quick.Active&&E.Serial==9&&E.Id==0,
     TEXT("quickdraw aimed click starts one swing")))return;
 if(At(12.13f)){
  if(!Test(E.Active()&&!F.Quick.Active&&E.Hits==8&&E.Contacted&&E.Serial==9,
      TEXT("quickdraw aimed click")))return;
  Key(LB,false);
 }
 if(At(12.58f)){
  P.QuickEnabled=false;Run.Training=P.GunXP[P.Equipped];Run.Before=P.Kills;
  if(!Test(F.Bots.Num()>0,TEXT("target still alive")))return;
  F.Bots[0].HP=1;F.Bots[0].Armor=0;
 }
 Tap(RS,12.8f);
 if(At(13.36f)){
  if(!Test(E.Downs==1&&P.Kills==Run.Before+1&&P.GunXP[P.Equipped]==Run.Training,TEXT("melee takes credit")))return;
  if(!Test(P.Edges.Marks(0)>5&&!F.BladeView.Visible()&&F.Ammo==Run.Ammo,TEXT("no free shot or hidden gun")))return;
 }
 Tap(EKeys::Tab,13.65f);Tap(EKeys::B,13.92f);
 if(At(14.15f)&&!Test(E.Open&&E.ReturnToArmory,TEXT("armory opens melee")))return;
 Tap(Back,14.28f);
 if(At(14.62f)){
  if(!Test(F.Menu&&!E.Open&&!F.Tree&&!F.HeroPage,TEXT("returns to armory")))return;
  Shot(TEXT("Armory"));
 }
 if(At(15.01f))Finish(true);
}
#endif
