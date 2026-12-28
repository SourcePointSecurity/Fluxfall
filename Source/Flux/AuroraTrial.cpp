#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// Use the normal player input and trace path from a controlled campaign lane.
// No fixture is loaded from disk. The only writes are optional screenshots.
void FluxAuroraTrial(AField& F,float Previous)
{
 using namespace AuroraBook;
 struct FSession{
  TWeakObjectPtr<AField> Owner;
  int Phase=0,Checks=0,Views=0,Stock=0;
  float Start=0,HitAt=-1;
  bool Done=false;
 };
 static FSession S;
 if(Previous<=0||S.Owner.Get()!=&F){S=FSession{};S.Owner=&F;}
 if(S.Done)return;
 auto Stop=[&](bool OK){
  F.TrialFail|=!OK;S.Done=true;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("AuroraArms complete FAIL stage=%d t=%.3f"),S.Phase,F.Clock);}
  else{UE_LOG(LogTemp,Display,TEXT("AuroraArms complete PASS checks=%d shots=%d"),S.Checks,S.Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||F.Story||F.Practice||F.Proof.Active||F.Dead||F.Clock>28.f||F.TrialFail||
   !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxAuroraArms"))){
  Stop(false);return;
 }
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto& Gun=F.Aurora;
 auto& P=*F.P;
 const float T=F.Clock-S.Start;
 auto At=[&](float When){return Previous<S.Start+When&&T>=When;};
 auto Axis=[&](FKey Key,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Press=[&](float AtTime,FKey Key,float Length=.072f){
  if(At(AtTime)||At(AtTime+Length))
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(AtTime)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool Good,const TCHAR* What){
  ++S.Checks;
  if(Good){UE_LOG(LogTemp,Display,TEXT("AuroraArms OK %s"),What);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("AuroraArms FAILED %s phase=%d t=%.3f gun=%d ammo=%d held=%d menu=%d"),
     What,S.Phase,T,P.Equipped,F.Ammo,int(Gun.Held),int(F.Menu));
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++S.Views;
 };
 auto Move=[&](int Next){
  S.Phase=Next;S.Start=F.Clock;S.HitAt=-1;
 };
 auto Arm=[&](int Id,int Phase){
  Check(P.Equip(Id),TEXT("equip owned"));
  F.Equip();S.Stock=F.Ammo;
  Move(Phase);
 };
 if(!S.Phase){
  if(F.Clock<.14f)return;
  P.JourneyId=1;P.Level=20;P.Wave=1;P.CampaignSeed=F.Seed=757;
  for(int Z=0;Z<3;++Z){
   Check(!P.CanFind(Weapon(Z))&&P.DungeonPay(Z,1,true)==Weapon(Z)&&P.DungeonStage(Z)==1,TEXT("first award"));
   Check(P.DungeonPay(Z,2,true)==Weapon(Z)&&P.DungeonStage(Z)==2&&P.DungeonPay(Z,2,true)<0,TEXT("repeat mastery"));
   P.GunXP[Weapon(Z)]=110000;
  }
  // Leave the route UI out of this weapon test. Equivalent MK unlocks
  // in a test campaign exercise the very same six dungeon perk branches.
  P.JourneyId=0;
  for(int Id=400;Id<448;++Id)P.Owned.AddUnique(Id);
  P.Equip(Sunspoke);F.Ready=true;F.Menu=false;
  F.Sector();F.Spawn=999;F.Left=2;F.BossPending=false;F.Evade=60;
  for(auto& Part:F.Supplies)if(Part.Actor)Part.Actor->Destroy();
  F.Supplies.Reset();
  for(int I=0;I<2;++I)if(!F.Bots.IsValidIndex(I))F.AddBot(0);
  if(F.Bots.Num()<2){Stop(false);return;}
  for(int I=0;I<F.Bots.Num();++I){
   auto& B=F.Bots[I];
   B.Stun=90;B.Attack=85;B.HP=B.Max=3000000;
   if(I<2)B.Pos=B.Prev=I?FVector(834,245,0):FVector(680,0,0);
   F.Anim(B,1.f/60.f,0);
  }
  S.Stock=F.Ammo;
  Move(1);return;
 }
 if(F.Bots.Num()<2){Stop(false);return;}
 float RT=0,LT=S.Phase<=6?1.f:0.f;
 if(S.Phase<=6){
  const auto Target=F.Bots[0].At(S.Phase==1?164:100);
  PC->SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
 }
 switch(S.Phase){
 case 1:
  if(T>.97f&&!Gun.Fired[0])RT=1;
  if(Gun.Fired[0]&&S.HitAt<0){
   S.HitAt=T;
   Check(Gun.Tech[0]==1&&Gun.Perks[0]==1&&Gun.Splits.Num()==2&&F.Ammo==S.Stock-1,TEXT("critical split and Afterglow"));
  }
  if(Gun.Secondary[0]&&!S.Views&&T-S.HitAt<.5f)Snap(TEXT("AuroraSunspoke"));
  if(S.HitAt>=0&&T-S.HitAt>.55f){
   Check(Gun.Secondary[0]>=3&&!Gun.InFlight(),TEXT("Solar Lens includes original victim"));
   Arm(408,2);
  }
  break;
 case 2:
  if(T>.63f&&!Gun.Fired[1])RT=1;
  if(Gun.Fired[1]&&S.HitAt<0)S.HitAt=T;
  if(S.HitAt>=0&&T-S.HitAt>.16f&&Gun.Fired[1]<2)RT=1;
  if(Gun.Fired[1]>=2){
   Check(Gun.Tech[1]==1&&P.Roll(408).TemperHits==1&&F.Ammo==S.Stock-2,TEXT("one pressure credit for eight pellets"));
   Snap(TEXT("AuroraTapper"));
   Move(20);
  }
  break;
 case 20:
  if(T>.28f)Arm(Counterflow,3);
  break;
 case 3:
  if(T>.68f&&Gun.Fired[2]<8)RT=1;
  if(Gun.Pulses==2&&S.HitAt<0){
   S.HitAt=T;
   F.Magic.Mana=5;
   Snap(TEXT("AuroraHeat"));
  }
  if(S.HitAt>=0&&T-S.HitAt>.38f&&Gun.Tech[2]<2)RT=1;
  if(Gun.Tech[2]>=2){
   Check(Gun.Perks[1]==2&&!Gun.Pulses&&F.Magic.Mana>=21&&Gun.Secondary[2]>=2,TEXT("Reverse Coil and Recuperator"));
   Arm(424,4);
  }
  break;
 case 4:
  if(T>.62f&&Gun.Fired[3]<2)RT=1;
  if(Gun.Fired[3]>=2){
   Check(Gun.Tech[3]==1&&F.Ammo==S.Stock-2,TEXT("lever return"));
   F.Shield=0;Arm(Lockwing,5);
  }
  break;
 case 5:
  if(T>.64f&&Gun.Fired[4]<4)RT=1;
  if(Gun.Fired[4]>=4){
   Check(Gun.Tech[4]==1&&Gun.Perks[2]==1&&Gun.Secondary[4]>=1&&F.Shield>0,TEXT("Airburst and Escort"));
   Snap(TEXT("AuroraLockwing"));Move(50);
  }
  break;
 case 50:
  if(T>.25f)Arm(440,6);
  break;
 case 6:
  if(T>.64f&&!Gun.Fired[5])RT=1;
  if(Gun.Fired[5]>=2){
   Check(!Gun.Pending&&Gun.Landed[5]==2&&Gun.Tech[5]==1&&F.Ammo==S.Stock-2&&Gun.Secondary[5]==1,TEXT("committed fork and visible chain"));
   F.ToastTime=0;Move(7);
  }
  break;
 case 7:
  Press(.5f,EKeys::Gamepad_Special_Right);
  if(At(.84f))Check(F.Menu&&Gun.Fired[5]==2,TEXT("tap releases before pause"));
  Press(1.f,EKeys::Gamepad_DPad_Right,.66f);
  // The last column wraps onto the Afterstorm row before Dungeon arms.
  Press(1.84f,EKeys::Gamepad_DPad_Left);
  if(At(2.f))Check(F.ArmoryDesk.Active&&F.ArmoryDesk.Cell==39,TEXT("Aurora column from All"));
  Press(2.08f,EKeys::Gamepad_DPad_Up);
  if(At(2.24f))Check(F.ArmoryDesk.Active&&F.ArmoryDesk.Cell==52,TEXT("Branded on bottom row"));
  Press(2.34f,EKeys::Gamepad_DPad_Up);
  if(At(2.53f)){
   Check(F.ArmoryDesk.Active&&F.ArmoryDesk.Cell==46,TEXT("sixth column dungeon filter"));
   Snap(TEXT("AuroraVault"));
  }
  Press(2.76f,EKeys::Gamepad_FaceButton_Bottom);
  if(At(3.f)){
   Check(!F.ArmoryDesk.Active&&F.LootFilter==46&&P.Owned.IsValidIndex(F.Cursor)&&Zone(P.Owned[F.Cursor])>=0,
     TEXT("filter only owned rewards"));
   Snap(TEXT("AuroraArms"));
  }
  Press(3.4f,EKeys::Gamepad_LeftThumbstick);
  if(At(3.73f)){
   Check(F.ForgeRow>=0&&P.Equipped==440,TEXT("inspect without equipping"));Snap(TEXT("AuroraPerks"));
  }
  if(T>4.1f){
   if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))Check(S.Views==7,TEXT("seven gallery views"));
   Stop(!F.TrialFail);return;
  }
  break;
 default:Stop(false);return;
 }
 Axis(EKeys::Gamepad_LeftTriggerAxis,LT);Axis(EKeys::Gamepad_RightTriggerAxis,RT);
}
#endif
