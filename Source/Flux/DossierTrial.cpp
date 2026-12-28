#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"

void FluxDossierTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views,Alloy;
 static float Paused;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Done=false;Views=0;}
 if(Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Dossier complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Dossier complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>10.f||
   !FParse::Param(FCommandLine::Get(),TEXT("FluxDossier"))||
   (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;
 auto& D=F.Dossier;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Dossier OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Dossier FAILED %s t=%.2f menu=%d map=%d book=%d cursor=%d pin=%d seen=%d"),
    Label,T,int(F.Menu),int(F.Chart),int(D.Active),D.Page.Cursor,P.DossierPin,D.Observed);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
 };
 const auto Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right,A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 constexpr int Front=BattalionBook::Index(7),Rear=BattalionBook::Index(29),First=1<<Front,Second=1<<Rear;
 if(At(.14f)){
  F.Ready=true;F.Anomaly=0;F.Spawn=999;F.Left=12;F.BossPending=false;F.ToastTime=0;
  for(auto& Bot:F.Bots)if(Bot.Actor)Bot.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();D.Reset();F.HP=P.MaxHP();F.Evade=60;
  PC->SetControlRotation(FRotator::ZeroRotator);
  F.AddBot(7);F.AddBot(29);
  if(F.Bots.Num()!=2){Stop(false);return;}
  F.Bots[0].Pos=FVector(880,0,0);F.Bots[1].Pos=FVector(-340,0,0);
  for(auto& Bot:F.Bots){Bot.Stun=30;Bot.Attack=30;Bot.Variant=0;}
 }
 if(At(.57f)){
  Check((D.Observed&First)&&!(D.Observed&Second)&&!P.DossierSeen,TEXT("Front sight only. Synthetic sight never persists"));
  P.DossierSeen=P.DossierFirst=P.DossierSecond=First;
 }
 Key(.67f,Right);
 if(At(.90f)){
  Check(F.Menu&&F.Chart&&D.Available(F),TEXT("Dossier available on plain map"));
  Paused=F.Age;Snap(TEXT("DossierMap"));
 }
 Key(1.15f,Down);Key(1.15f,A);
 if(At(1.42f)){
  Check(D.Active&&D.Page.Pick()==Front&&!P.DossierPin&&!F.Lighthouse.Book.Active()&&!F.HeroPage,TEXT("Map chord opens only the dossier"));
  Snap(TEXT("DossierSentinel"));
 }
 Key(1.63f,A);
 Key(1.88f,Down);Key(1.88f,A);
 if(At(2.14f)){
  Check(D.Active&&D.Page.Pick()==Rear&&P.DossierPin==Front+1,TEXT("Directional input beats pin, both live enemies first"));
  Snap(TEXT("DossierSentry"));
 }
 Key(2.36f,EKeys::Gamepad_RightShoulder);Key(2.36f,Right);
 if(At(2.54f))Check(D.Page.Cursor==7&&!F.Tree&&F.Age==Paused,TEXT("One page per chord. No timer drift"));
 Key(2.69f,EKeys::Left);
 Key(2.88f,B);Key(2.88f,A);
 if(At(3.15f))Check(!D.Active&&F.Chart&&P.DossierPin==Front+1,TEXT("Back wins and returns to map"));
 Key(3.31f,EKeys::L);
 if(At(3.5f))Check(D.Active&&D.Page.Pick()==Front,TEXT("Keyboard entry without opening Guide"));
 Key(3.63f,EKeys::Enter);
 if(At(3.81f))Check(D.Active&&!P.DossierPin,TEXT("Keyboard pin can be reversed"));
 Key(3.92f,A);
 Key(4.11f,EKeys::Gamepad_Special_Right);
 if(At(4.33f)){
  Check(!F.Menu&&!F.Chart&&!D.Active&&P.DossierPin==Front+1&&F.Bots.Num()==2,TEXT("Menu exits both pages"));
  if(F.TrialFail)return;
  F.Damage(0,99999.f,true);
 }
 if(At(4.60f)){
  Check(D.Defeated==First&&P.DossierStudied==0&&P.DossierThrough==0,TEXT("Kill alone never pays"));
  if(F.Bots.Num()!=1){Stop(false);return;}
  F.Damage(0,99999.f,true);
 }
 Key(4.83f,Right);Key(5.06f,Down);
 if(At(5.32f)){
  Check(D.Active&&D.Page.Pick()==Front&&D.Defeated==(First|Second),TEXT("Pinned target and pending marks survive reopening"));
  Snap(TEXT("DossierStudy"));
  if(Gallery)for(int Type:BattalionBook::Types){
   const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Battalion%d.png"),Type);
   Check(FPaths::FileExists(Path),TEXT("Portrait present"));
  }
 }
 Key(5.57f,EKeys::Tab);
 if(At(5.83f)){
  Check(!F.Menu&&!D.Active,TEXT("Tab restores action"));
  Alloy=P.Alloy;F.Left=0;
 }
 if(At(6.18f)){
  Check(F.Clear&&F.Wait>0&&!P.DossierThrough&&!P.DossierStudied&&D.Receipt.IsEmpty()&&
    P.DossierPin==Front+1&&P.Alloy>=Alloy+10,TEXT("Campaign advance remains active without a synthetic study reward"));
  Stop(!Gallery||Views==4);
 }
}
#endif
