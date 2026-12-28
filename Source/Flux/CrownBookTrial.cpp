#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Resonance.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxCrownBook(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Done=false;Views=0;}
 if(Done)return;
 const float T=F.Clock;
 const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("CrownBook complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("CrownBook complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>13||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxCrownBook"))||
    (Pictures&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto* P=F.P.Get();
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.071f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("CrownBook OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("CrownBook FAILED %s t=%.2f school=%d node=%d slot=%d/%d"),
     Label,T,F.School,F.Node,P->SpellSlot(0),P->SpellSlot(1));
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Pictures)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("No pending shot"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,Y=EKeys::Gamepad_FaceButton_Top;
 const auto View=EKeys::Gamepad_Special_Left,Up=EKeys::Gamepad_DPad_Up;
 if(At(.11f)){
  F.Ready=true;P->CampaignSeed=F.Seed=757;P->Level=35;P->Spec=2;
  F.Sector();F.Spawn=999;F.Evade=90;F.Tune[5]=0;
  Check(P->SpellSlot(0)==0&&P->SpellSlot(1)==1,TEXT("Two starter slots"));
  for(int K:{4,5}){
   P->AwardSpellXP(K,1540);
   for(int I:{0,1,2,3,4,5,4})Check(P->SpellLearn(K,I),TEXT("Seven pre-capstone ranks"));
  }
  // A Legendary is guaranteed on every fourth Elite award. Give every
  // school a guaranteed slot before this controller test starts spending.
  for(int I=0;I<4*UFluxSave::SchoolCount;I++)P->RollTome(true);
  for(int K=0;K<UFluxSave::SchoolCount;K++)Check(P->TomeGrade(K)==3,TEXT("Full legendary deck"));
  Check(P->TomeGrade(4)==3&&P->TomeGrade(5)==3,TEXT("Both legendary tomes"));
 }
 Key(.31f,EKeys::G);
 for(int I=0;I<4;++I)Key(.54f+.18f*I,Y);
 Key(1.29f,EKeys::Gamepad_LeftTrigger);
 Key(1.49f,Up);Key(1.68f,A);
 if(At(1.85f)){
  Check(F.Menu&&F.Tree&&F.School==4&&F.Node==66&&P->SpellSlot(0)==4&&P->Spell(4).Mode==1,TEXT("Ebb and left slot"));
  Snap(TEXT("CrownUndertide"));
 }
 Key(2.12f,View);Key(2.31f,A);
 if(At(2.48f)){
  Check(F.Rituals.Open&&P->RitualTarget==4&&P->RitualSlot<0,TEXT("Track Conch and keep target locked"));
  Snap(TEXT("CrownHunt"));
 }
 if(At(2.72f)){
  for(int I=0;I<2;++I){
   Check(P->RitualCredit(16,false,false)==4&&P->RitualCredit(16,false,false)<0,TEXT("One natural seal per sector"));
   ++P->Wave;
  }
 }
 Key(2.91f,A);
 if(At(3.09f))Check(P->Spell(4).Focused&&P->Spell(4).Pull>300,TEXT("Conch Seal"));
 Key(3.21f,B);Key(3.41f,Y);Key(3.61f,EKeys::Gamepad_RightTrigger);
 Key(3.81f,Up);Key(4.01f,EKeys::Gamepad_DPad_Right);Key(4.21f,A);
 if(At(4.39f)){
  Check(F.Menu&&F.Tree&&F.School==5&&P->SpellSlot(1)==5&&P->Spell(5).Mode==2&&P->Spell(5).Budget==12&&
        ArcPair::Rule(4,5)!=nullptr,TEXT("Two spell binds with Spring tide"));
  Snap(TEXT("CrownMoonWard"));
 }
 Key(4.65f,EKeys::R);Key(4.85f,EKeys::Left);Key(5.05f,A);
 if(At(5.23f))Check(P->Spell(5).Mode==1&&P->Spell(4).Mode==1,TEXT("Refund and replace one capstone"));
 Key(5.4f,View);Key(5.6f,A);
 if(At(5.79f)){
  Check(P->RitualTarget==5&&P->RitualSlot==4,TEXT("Separate equipped and tracked"));
  for(int I=0;I<2;++I){P->RitualCredit(8,false,false);++P->Wave;}
 }
 Key(6.f,A);
 if(At(6.16f)){
  Check(!P->Spell(4).Focused&&P->Spell(5).Focused&&P->Spell(5).Interval<.55f,TEXT("Halo Pearl replaces Conch"));
  Snap(TEXT("CrownHalo"));
 }
 Key(6.4f,Y);
 if(At(6.55f))Check(F.Insignia.Open&&F.Insignia.School==5,TEXT("Vanguard at sixth school"));
 Key(6.68f,EKeys::Right);
 if(At(6.84f))Check(F.Insignia.School==6,TEXT("Thornwake tab"));
 Key(7.f,EKeys::Right);Key(7.22f,EKeys::Right);
 if(At(7.38f))Check(!F.Insignia.School,TEXT("Eight sigil tabs wrap"));
 Key(7.55f,B);Key(7.75f,B);Key(7.95f,Y);Key(8.15f,Y);Key(8.35f,Y);
 if(At(8.51f))Check(!F.School&&F.Tree&&F.Node==60,TEXT("Spellbook wraps to lightning"));
 Key(8.68f,EKeys::G);
 if(At(9.03f)){
  Check(!F.Menu&&P->SpellSlot(0)==4&&P->SpellSlot(1)==5&&F.Magic.Mana==100,TEXT("Exit does not spend mana"));
  Stop(!F.TrialFail&&(!Pictures||Views==4));
 }
}
#endif
