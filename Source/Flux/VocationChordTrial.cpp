#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

void FluxChordTrial(AField& F,APlayerController& PC,float Before)
{
 struct FRun{
  int Checks=0,Weapon=-1,Blade=-1,InitialCasts=0;
  TArray<uint8> Record;
  bool Done=false;
 };
 static FRun R;
 if(R.Done)return;
 const auto Args=FCommandLine::Get();
 auto& Art=F.Arts;
 auto& Room=F.Proof;
 auto& P=*F.P;
 auto Count=[&](){return Art.Slots[0].Starts+Art.Slots[1].Starts+Art.Slots[2].Starts;};
 auto Stop=[&](bool OK){
  F.TrialFail|=!OK;R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("ChordTest complete %s checks=%d"),OK?TEXT("PASS"):TEXT("FAIL"),R.Checks);
  FPlatformMisc::RequestExit(false);
 };
 auto Test=[&](bool OK,const TCHAR* Phase){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("ChordTest FAIL %s t=%.3f armed=%d open=%d casts=%d sig=%d shot=%d melee=%d reload=%.1f heal=%.1f nova=%.1f gun=%d menu=%d ready=%d press=%d lock=%d"),
    Phase,F.Clock,Art.Grip.Armed,Art.Grip.Open(),Count(),F.Calling.Starts,F.Magic.Casts[0],F.Blades.Serial,
    F.Reload,F.Heal,F.Pulse,P.Equipped,F.Menu,F.Ready,F.SpellAim,F.PadFeel.BlockLeft);
   Stop(false);
  }
  return OK;
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.TrialFail||F.SaveFail||P.SaveRevision()||F.Clock>13||
    !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("NoGamepad"))){Stop(false);return;}
 auto At=[&](float Time){return Before<Time&&F.Clock>=Time;};
 auto Hold=[&](FKey Key,float Begin,float End){
  if(At(Begin)||At(End))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
    At(Begin)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Snapshot=[&](){TArray<uint8> V;UGameplayStatics::SaveGameToMemory(&P,V);return V;};
 const auto Y=EKeys::Gamepad_FaceButton_Top,X=EKeys::Gamepad_FaceButton_Left,B=EKeys::Gamepad_FaceButton_Right;
 const auto LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder,LT=EKeys::Gamepad_LeftTrigger;
 if(At(.24f)){
  if(!Test(!F.Ready&&!F.Practice&&P.GetOuter()==GetTransientPackage(),TEXT("initial title")))return;
  R.Record=Snapshot();Room.Enter(F,true);
 }
 if(At(.52f)){
  if(!Test(Room.Active&&Room.Console&&Room.Loan&&F.P!=F.Story,TEXT("live copy")))return;
  Room.Setup={3,0};Room.Restart(F);F.Menu=Room.Console=false;
  P.Edges.Layout=2;
  P.ChooseCalling(FluxClasses::Gunner,FluxClasses::Plan(1,20));
  Art.Reset();F.Calling.Reset(F);
  F.Calling.Bind(F);Art.Bind(F);
  R.Weapon=P.Equipped;R.Blade=F.Blades.Serial;
  F.Ammo=P.Magazine()-3;F.HP=P.MaxHP()*.53f;
  Room.Current={};Room.Current.Limit=25;
 }
 Hold(Y,.96f,2.09f);Hold(LB,1.05f,1.15f);Hold(X,1.31f,1.43f);Hold(RB,1.62f,2.29f);
 if(At(1.86f)){
  if(!Test(Art.Grip.Open()&&Count()==3&&Art.Slots[0].Up&&Art.Slots[1].Up&&Art.Slots[2].Up&&
    Art.Slots[0].Starts==1&&Art.Slots[1].Starts==1&&Art.Slots[2].Starts==1,TEXT("three independent casts on one hold")))return;
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/Chord.png"),false,false);
 }
 if(At(2.44f)){
  if(!Test(!Art.Grip.Armed&&P.Equipped==R.Weapon&&F.Heal<=0&&F.Pulse<=0&&F.Reload<=0&&
   !F.Calling.Starts&&F.Blades.Serial==R.Blade,TEXT("late bumper release never bleeds into melee")))return;
  P.Edges.Layout=0;
 }
 // Switching loadouts while testing must reset the range's score and live casts.
 Hold(Y,2.53f,2.62f);
 if(At(2.87f)){
  if(!Test(P.Equipped==P.Owned[1]&&P.Equipped!=R.Weapon&&Count()==0&&!Room.Pending&&!Room.Current.Started,TEXT("tap advances one weapon and resets the comparison")))return;
  R.Weapon=P.Equipped;
 }
 Hold(Y,3.11f,3.58f);
 if(At(3.77f)&&!Test(!Art.Grip.Armed&&P.Equipped==R.Weapon&&!F.Calling.Starts,TEXT("inspection hold")))return;
 Hold(Y,3.95f,4.21f);Hold(RB,3.95f,4.06f);Hold(LB,3.95f,4.06f);
 if(At(4.41f)&&!Test(P.Equipped==R.Weapon&&F.Heal<=0&&F.Pulse<=0&&F.Reload<=0&&Count()==0,TEXT("ambiguous simultaneous shoulders")))return;
 Hold(LT,4.55f,5.15f);Hold(Y,4.78f,4.95f);
 if(At(5.33f)){
  if(!Test(F.Calling.Starts==1&&Count()==0&&P.Equipped==R.Weapon,TEXT("LT and Y stays signature")))return;
  R.InitialCasts=F.Magic.Casts[P.SpellSlot(0)];
  F.Magic.Mana=F.Magic.MaxMana;
  for(float& T:F.Magic.Cooldown)T=0;
 }
 Hold(LT,5.52f,6.15f);Hold(LB,5.74f,5.87f);
 if(At(6.33f)&&!Test(F.Magic.Casts[P.SpellSlot(0)]==R.InitialCasts+1&&F.Heal<=0&&Count()==0,TEXT("LT and LB stays spell")))return;
 Hold(LB,6.46f,6.58f);Hold(RB,6.81f,6.92f);
 if(At(7.12f)){
  if(!Test(F.Heal>0&&F.Pulse>0&&F.Blades.Serial==R.Blade,TEXT("plain bumpers heal and nova")))return;
  F.Ammo=FMath::Max(1,P.Magazine()-7);F.Reload=0;
 }
 Hold(X,7.32f,7.43f);
 if(At(7.6f)&&!Test(F.Reload>0&&Count()==0,TEXT("plain reload")))return;
 Hold(Y,7.9f,8.38f);Hold(EKeys::Gamepad_Special_Right,8.04f,8.16f);
 if(At(8.54f)&&!Test(F.Menu&&!Art.Grip.Armed&&P.Equipped==R.Weapon,TEXT("interrupting menu cancels grip")))return;
 Hold(B,8.71f,8.85f);
 if(At(9.18f)){
  if(!Test(!F.Menu&&F.Ready&&P.Equipped==R.Weapon&&!Art.Grip.Armed,TEXT("resume without ghost swap")))return;
  Room.Leave(F);
 }
 if(At(9.58f)){
  if(!Test(!Room.Active&&!F.Practice&&!F.Story&&R.Record==Snapshot(),TEXT("save untouched")))return;
  Stop(true);
 }
}
#endif
