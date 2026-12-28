#include "Field.h"
#include "Mentor.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxMentorTrial(AField& F,float Previous)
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
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Mentor complete FAIL at %.3f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Mentor complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||T>13||F.TrialFail||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxMentor"))||
    (Shots&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Finish(false);return;}
 auto& P=*F.P;
 auto At=[&](float S){return Previous<S&&S<=T;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float S,FKey K){
  if(At(S)||At(S+.077f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(S)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Msg){
  if(!OK){F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Mentor FAILED %s t=%.3f menu=%d tree=%d node=%d lv=%d"),Msg,T,int(F.Menu),int(F.Tree),F.Node,P.Level);}
  else{UE_LOG(LogTemp,Display,TEXT("Mentor OK %s"),Msg);}
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Shots)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture pending"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto L3=EKeys::Gamepad_LeftThumbstick,Up=EKeys::Gamepad_DPad_Up;
 if(At(.18f)){
  Check(!F.Ready&&F.Lighthouse.Book.Teaching(1)&&P.Points()==1,TEXT("Synthetic new game"));
  F.Spawn=999;F.Evade=60;
  for(auto& Target:F.Bots)Target.Stun=60;
 }
 Tap(.31f,A);Tap(.67f,Up);Tap(.96f,A);
 if(At(1.23f)){
  Check(F.Ready&&F.Menu&&F.Tree&&F.Node==0&&P.Rank(0)==1&&!P.Points(),TEXT("First core point spent"));
  for(int I=0;I<4;++I)P.Kill();
  Check(P.GunLevel(P.Equipped)==2&&FluxMentor::Route(P,0).Presses==3,TEXT("First promotion leads to Weapon Arts"));
 }
 if(At(1.55f))Snap(TEXT("MentorPromotion"));
 Tap(1.86f,L3);
 if(At(2.07f))Check(F.Node==15&&FluxMentor::Route(P,1).Presses==2,TEXT("Locked Ascension"));
 Tap(2.25f,EKeys::T);
 if(At(2.47f)){
  Check(F.Node==30&&FluxMentor::Route(P,2).Presses==1,TEXT("Locked Doctrines"));
  Snap(TEXT("MentorLastStep"));
 }
 Tap(2.81f,L3);Tap(2.81f,A);
 if(At(3.12f)){
  Check(F.Tree&&F.Node==45&&P.Points(45)==1&&!P.Rank(45)&&F.ForgeRow<0,TEXT("No purchase on simultaneous navigation"));
  Snap(TEXT("MentorArts"));
 }
 Tap(3.38f,EKeys::Enter);
 if(At(3.66f))Check(P.Rank(45)==1&&!P.Points(45)&&FluxMentor::Route(P,3).Board==4,TEXT("Arts now spent, entering book is next"));
 Tap(3.83f,L3);Tap(3.83f,A);
 if(At(4.13f)){
  Check(F.Node==60&&F.School==P.SpellSlot(0)&&P.SpellPoints(F.School)==1,TEXT("Book selected without buying"));
  Snap(TEXT("MentorBook"));
 }
 Tap(4.41f,A);Tap(4.69f,EKeys::T);
 if(At(4.93f))Check(F.Tree&&F.Node==0&&!P.SpellPoints(P.SpellSlot(0))&&!FluxMentor::Route(P,0).Available(),TEXT("Spent slot one and returned to core"));
 Tap(5.07f,B);Tap(5.33f,L3);
 if(At(5.53f))Check(F.Menu&&!F.Tree&&F.ForgeRow==0,TEXT("Armory L3 still opens Forge"));
 Tap(5.75f,B);Tap(6.01f,B);Tap(6.29f,EKeys::Gamepad_DPad_Left);Tap(6.51f,L3);
 if(At(6.76f))Check(F.Menu&&F.HeroPage&&F.Ward.Active&&!F.Tree,TEXT("Crew L3 still opens armor"));
 Tap(6.94f,B);Tap(7.11f,B);
 if(At(7.24f))Check(F.Menu&&!F.HeroPage&&!F.Ward.Active,TEXT("Armor and crew return to armory"));
 Tap(7.30f,B);
 if(At(7.44f))Check(!F.Menu&&!F.Settings,TEXT("Exit armory before opening settings"));
 Tap(7.52f,EKeys::O);Tap(7.83f,EKeys::L);
 Tap(8.11f,EKeys::Right);Tap(8.16f,L3);
 if(At(8.45f)){
  Check(F.Settings&&F.Lighthouse.Book.Page==1&&!F.Tree,TEXT("Guide absorbs L3 and reports next school"));
  Snap(TEXT("MentorSpells"));
 }
 Tap(8.76f,EKeys::Right);
 if(At(9.06f)){
  Check(F.Lighthouse.Book.Page==2&&P.GunLevel(P.Equipped)==2,TEXT("Guide reports current weapon mark"));
  Snap(TEXT("MentorGrowth"));
 }
 Tap(9.39f,EKeys::R);Tap(9.68f,B);Tap(10.f,B);Tap(10.34f,EKeys::K);
 if(At(10.65f))Check(F.Menu&&F.Tree&&F.Node==0&&!F.Settings&&!F.Lighthouse.Book.Teaching(1)&&P.Rank(45)==1,TEXT("Mute and reopen with keyboard preserves build"));
 if(T>11.05f)Finish(!Shots||Views==6);
}
#endif
