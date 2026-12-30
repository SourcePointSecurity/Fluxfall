#include "Field.h"
#include "BondRules.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxMoonBondTrial(AField& F,float Previous)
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
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Bond complete FAIL at %.3f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Bond complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||T>16||F.TrialFail||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxBond"))||
    (Shots&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Finish(false);return;}
 auto& P=*F.P;
 auto At=[&](float S){return Previous<S&&S<=T;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float S,FKey K){
  if(At(S)||At(S+.077f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(S)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Msg){
  if(!OK){F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Bond FAILED %s t=%.3f menu=%d tree=%d node=%d lv=%d"),Msg,T,int(F.Menu),int(F.Tree),F.Node,P.Level);}
  else{UE_LOG(LogTemp,Display,TEXT("Bond OK %s"),Msg);}
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Shots)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture pending"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
 };

 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto R3=EKeys::Gamepad_RightThumbstick,Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right;
 const auto Y=EKeys::Gamepad_FaceButton_Top;
 static float Remaining,Mana;
 auto& M=F.Bonds;
 if(At(.17f)){
  Check(!F.Ready&&P.Wave==1&&!P.WolfForm()&&!P.WolfGift(),TEXT("Classic starter"));
  F.Anomaly=0;F.Spawn=900;F.Evade=90;F.Left=12;F.BossPending=false;
  for(auto& Enemy:F.Bots)Enemy.Stun=90;
 }
 Tap(.34f,A);Tap(.73f,EKeys::G);Tap(1.07f,R3);Tap(1.07f,A);
 if(At(1.36f)){
  Check(F.Menu&&F.Tree&&F.Node==60&&M.Open&&!M.Row&&!F.HeroPage&&!P.MoonTarget&&P.SpellPoints(0)==1,TEXT("R3 opens forms without buying a skill"));
  Snap(TEXT("MoonwellWolf"));
 }
 Tap(1.63f,Down);Tap(1.63f,A);
 if(At(1.85f))Check(M.Row==1&&!P.MoonTarget,TEXT("Move beats confirm"));
 Tap(2.04f,A);
 if(At(2.31f)){
  Check(P.MoonTarget==1&&!P.WolfForm(),TEXT("Locked form tracked without equipping"));
  Snap(TEXT("MoonwellTrack"));
 }
 Tap(2.57f,B);Tap(2.87f,EKeys::G);
 auto Defeat=[&](int Role){
  F.AddBot(Role);
  const int I=F.Bots.Num()-1;
  if(I<0||F.Bots[I].Type!=Role){Check(false,TEXT("Could not create fixture"));return;}
  F.Bots[I].Variant=0;F.Bots[I].Stun=90;
  F.Damage(I,99999.f);
 };
 if(At(3.1f)){
  Check(!F.Menu&&!M.Open,TEXT("Close to combat"));
  Defeat(7);Defeat(15);
  Check(P.MoonShield==1&&M.Flash==1,TEXT("Real damage credits only once per sector"));
  P.Wave=2;
  Defeat(15);
  Check(P.MoonShield==2&&!P.WolfForm(),TEXT("Form earned without force equip"));
 }
 if(At(3.49f))Snap(TEXT("MoonwellFind"));
 Tap(3.72f,EKeys::G);Tap(3.96f,EKeys::N);Tap(4.19f,Down);Tap(4.45f,A);
 Tap(4.71f,Right);Tap(4.94f,A);
 if(At(5.19f)){
  Check(P.WolfForm()==1&&!P.WolfGift()&&M.Gift==1&&!M.Notice.IsEmpty(),TEXT("MK and track requirement enforced"));
  Snap(TEXT("MoonwellLockedGift"));
  // Advance only this disposable profile, keeping the current map fixed.
  for(int I=3;I<=6;++I){
   P.Wave=I;
   P.FindWolf(15,false,true);P.FindWolf(3,false,true);
   P.FindWolf(11,true,true);
  }
  P.AwardSpellXP(3,100);
 }
 Tap(5.49f,Right);Tap(5.76f,EKeys::Enter);
 if(At(6.01f)){
  Check(P.MoonChoice==5&&P.Spell(3).Form==1&&P.Spell(3).Gift==2&&P.MoonTarget==0,TEXT("Riposte selected and hunt completed"));
  Snap(TEXT("MoonwellRiposte"));
 }
 Tap(6.29f,B);Tap(6.56f,Y);Tap(6.79f,Y);Tap(7.02f,Y);Tap(7.25f,EKeys::U);
 if(At(7.5f)){
  Check(F.School==3&&P.SpellSlot(0)==3&&F.Tree,TEXT("Left slot bound"));
  Snap(TEXT("MoonwellSpellbook"));
 }
 Tap(7.77f,EKeys::G);Tap(8.09f,EKeys::One);
 if(At(8.47f))Check(F.Magic.WolfTime>0&&F.Magic.Form()==1&&F.Magic.Casts[3]==1,TEXT("Shield Hound summoned"));
 Tap(8.68f,EKeys::G);Tap(8.97f,R3);
 if(At(9.15f)){
  Remaining=F.Magic.Cooldown[3];Mana=F.Magic.Mana;
  Check(M.Open&&Remaining>0&&M.Row==1&&M.Gift==2,TEXT("Reopens on equipped gift"));
 }
 Tap(9.34f,Down);Tap(9.62f,EKeys::Left);Tap(9.91f,A);
 if(At(10.15f)){
  Check(P.MoonChoice==8&&P.Spell(3).Form==2&&F.Magic.Form()==1&&F.Magic.WolfTime>0&&
   F.Magic.Mana==Mana&&F.Magic.Cooldown[3]==Remaining,TEXT("Rend chosen without mutating active pack or resources"));
  Snap(TEXT("MoonwellHart"));
 }
 Tap(10.42f,EKeys::Tab);Tap(10.68f,EKeys::Gamepad_Special_Left);Tap(10.96f,R3);
 if(At(11.21f))Check(F.Rituals.Open&&!M.Open&&!F.HeroPage,TEXT("Existing Foci keeps priority"));
 Tap(11.46f,B);Tap(11.69f,EKeys::H);
 if(At(11.93f))Check(F.Menu&&F.HeroPage&&!M.Open&&!F.Tree,TEXT("H remains Crew from Spellbook"));
 if(T>12.22f)Finish(!Shots||Views==7);
}
#endif
