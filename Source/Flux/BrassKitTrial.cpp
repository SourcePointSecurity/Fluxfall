#include "Field.h"
#include "ShotCredit.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxBrassKitTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Finished;
 static int Views;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Finished=false;Views=0;}
 if(Finished)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Finished=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("BrassKit complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("BrassKit complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>15.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxBrassKit"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("BrassKit OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("BrassKit FAILED %s t=%.2f equipped=%d cursor=%d forge=%d menu=%d request=%d filter=%d"),
     Label,T,P.Equipped,F.Cursor,F.ForgeRow,int(F.Menu),P.Requests.Pending,F.LootFilter);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 auto Focus=[&](int Id){return F.Menu&&P.Owned.IsValidIndex(F.Cursor)&&P.Owned[F.Cursor]==Id;};
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto Menu=EKeys::Gamepad_Special_Right,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Right=EKeys::Gamepad_DPad_Right,Forge=EKeys::Gamepad_LeftThumbstick;
 if(At(.14f)){
  P.CampaignSeed=F.Seed=757;P.Level=2;P.Wave=2;P.Spec=1;P.Owned={0,1,336};P.Equip(336);
  F.Sector();F.Ready=true;F.Spawn=999;F.Left=20;F.Evade=40;
  F.ToastTime=0;F.BossPending=false;F.Menu=false;
  for(auto& Bot:F.Bots)Bot.Stun=99;
  Check(!P.BrassBank&&!P.BrassPaid&&P.GunCount()==480,TEXT("New profile"));
 }
 auto Down=[&](bool Skill){
  F.AddBot(0);
  if(F.Bots.IsEmpty()){Check(false,TEXT("Spawn"));return;}
  const int Slot=F.Bots.Num()-1;
  auto& Target=F.Bots[Slot];Target.Stun=0;Target.Variant=0;
  FFluxShotCredit Round;
  Round.Multiplier(F,Target,336,!Skill,1,1500,10,P.Skills(),nullptr,Skill);
  Check(Target.DrillTag.Read(P.Equipped,F.Age)==336,TEXT("Contact stamp"));
  F.Damage(Slot,999999.f,!Skill,336);
 };
 if(At(.55f)){
  Down(true);Down(false);
  Check(P.Drill.Counts[0]==2&&!P.BrassPaid,TEXT("Two confirmed eliminations"));
 }
 Key(.86f,Menu);
 if(At(1.19f)){Check(Focus(336),TEXT("Armory"));Snap(TEXT("BrasslineDrill"));}
 Key(1.54f,B);
 if(At(1.9f)){
  Check(!F.Menu,TEXT("Unpause"));Down(true);
  Check(P.BrassBank==1&&P.BrassPaid==2&&P.BrassStatus==2,TEXT("Latched single bank"));
  F.ToastTime=0;
 }
 if(At(2.41f)){Check(!P.BrassStatus&&F.Toast.Contains(TEXT("BANKED")),TEXT("Deferred notice"));Snap(TEXT("BrasslineBank"));}
 if(At(2.81f)){
  P.Level=970;
  const int Claim=P.BrassNext(336);
  Check(Claim>336&&P.BrassDown(-1,true)==Claim&&!P.BrassBank&&P.Roll(Claim).Primary==5,TEXT("Level gate delivers exactly one rifle"));
  for(int I=336;I<400;++I)P.Owned.AddUnique(I);
  P.GunXP[336]=10*539*546;P.Rolls[336].TemperHits=359;
  P.Rolls[336].Quality=9;P.Rolls[336].ItemLevel=970;P.Rolls[336].Primary=5;
  P.Rolls[336].FirstValue=25;P.Rolls[336].Secondary=3;P.Rolls[336].SecondValue=23;
  P.Rolls[336].Refract=false;P.Alloy=888;
 }
 Key(3.12f,Menu);Key(3.42f,Forge);Key(3.73f,Y);
 if(At(4.01f)){
  Check(Focus(336)&&F.ForgeRow==0&&P.SignatureTier(336)==16&&!P.Roll(336).Refract,TEXT("No early conversion"));
  P.Rolls[336].TemperHits=360;
 }
 Key(4.32f,Y);Key(4.32f,Right);
 if(At(4.57f))Check(F.ForgeRow==0&&!P.Roll(336).Refract,TEXT("Conflicting chord blocked"));
 Key(4.82f,Y);
 if(At(5.15f)){Check(P.Offense().Refract&&P.Alloy==888&&P.Spec==1,TEXT("Ammo choice"));Snap(TEXT("BrasslineTemper"));}
 Key(5.47f,EKeys::C);
 if(At(5.7f))Check(!P.Offense().Refract&&P.Alloy==888,TEXT("Keyboard restore"));
 Key(5.99f,B);
 if(At(6.26f)){
  Check(Focus(336)&&F.ForgeRow<0,TEXT("Return to same row"));
  F.LootFilter=14;
 }
 // Use real taps between Bank discs and Bobbin. This profile has no weapons
 // in either expansion yet, so each empty group must keep the cursor on 336.
 // Backtrack from Branded to Afterstorm and return before entering Aurora.
 static constexpr int32 Expected[]={48,49,50,51,47,52,47,52,40,41,42,43,44,45,46,39};
 for(int32 I=0;I<int32(UE_ARRAY_COUNT(Expected));++I){
  const float Tap=6.49f+.29f*I;
  Key(Tap,I==6?EKeys::Gamepad_DPad_Left:Right);
  if(At(Tap+.17f)){
   const TCHAR* Step=I==6?TEXT("Branded back to Afterstorm"):
    I<8?TEXT("Afterstorm filter and empty-group fallback"):TEXT("Aurora filter and empty-group fallback");
   Check(F.LootFilter==Expected[I]&&Focus(336)&&P.Equipped==336,Step);
   if(F.TrialFail){Stop(false);return;}
  }
 }
 constexpr float Later=.29f*UE_ARRAY_COUNT(Expected);
 static_assert(Later+9.51f<15.f,"Filter walk must finish inside the original timeout");
 Key(Later+6.52f,Right);
 if(At(Later+6.82f)){Check(F.LootFilter==35&&Focus(336),TEXT("Bobbin group"));Snap(TEXT("BrasslineBobbin"));}
 Key(Later+7.15f,Right);
 if(At(Later+7.48f)){Check(F.LootFilter==36&&F.Menu&&P.Gun(P.Owned[F.Cursor]).Model==44,TEXT("Ratchet group"));Snap(TEXT("BrasslineRatchet"));}
 Key(Later+7.8f,Right);
 if(At(Later+8.12f)){Check(F.LootFilter==37&&F.Menu&&P.Gun(P.Owned[F.Cursor]).Model==45,TEXT("Accord group"));Snap(TEXT("BrasslineAccord"));}
 Key(Later+8.44f,Right);
 if(At(Later+8.77f)){Check(F.LootFilter==38&&F.Menu&&P.Gun(P.Owned[F.Cursor]).Model==46,TEXT("Shrike group"));Snap(TEXT("BrasslineShrike"));}
 Key(Later+9.1f,A);
 if(At(Later+9.51f)){
  Check(!F.Menu&&P.Gun().Model==46&&P.BrassPaid==2&&!P.BrassBank,TEXT("Equip and keep receipt"));
  Stop(!Gallery||Views==7);
 }
}
#endif
