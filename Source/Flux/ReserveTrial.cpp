#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxReserve -RenderOffscreen -NoGamepad [-FluxShots]
// Only the disposable test journey is eligible. Jump between checkpoints
// to isolate desk input and the real warden clear from district timing.
void FluxReserveTrial(AField& F,float Previous)
{
 struct FVisit{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Journey;
  bool Done=false,ChangePin=false;
  int First=-1,Checks=0,Views=0;
 };
 static FVisit V;
 if(V.Owner.Get()!=&F||Previous<=0){V={};V.Owner=&F;}
 if(V.Done)return;
 const float T=F.Clock;
 auto End=[&](bool OK){
  V.Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Reserve complete FAIL t=%.2f checks=%d views=%d"),T,V.Checks,V.Views);}
  else{UE_LOG(LogTemp,Display,TEXT("Reserve complete PASS checks=%d views=%d"),V.Checks,V.Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Proof.Active||!PC||!F.P||
    F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.SaveFail||F.TrialFail||T>14||
    !FParse::Param(Args,TEXT("FluxTrial"))||!FParse::Param(Args,TEXT("FluxReserve"))||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
    FParse::Param(Args,TEXT("FluxResume"))){End(false);return;}
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
    K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Name){
  ++V.Checks;
  if(OK)return true;
  UE_LOG(LogTemp,Error,TEXT("Reserve FAILED %s t=%.2f wave=%d lane=%d hand=%d pick=%d signed=%d"),
   Name,T,F.P->Wave,F.Trek.Lane,F.Trek.Reserve.Count,F.Trek.Reserve.Pick(),F.P->TrekReserve);
  F.TrialFail=true;return false;
 };
 auto Snap=[&](const TCHAR* Name){
  ++V.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Reserve"))+Name+TEXT(".png")),false,false);
 };
 const auto Up=EKeys::Gamepad_DPad_Up,Right=EKeys::Gamepad_DPad_Right,Left=EKeys::Gamepad_DPad_Left;
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,Y=EKeys::Gamepad_FaceButton_Top;
 const auto LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
 auto& P=*F.P;
 auto& H=F.Trek.Reserve;
 constexpr int Pin=AfterstormBook::First;
 const int Drop=P.GunCount()-1;
 if(At(.2f)&&!Check(!F.Ready&&!F.Menu&&!P.JourneyId&&P.CampaignSeed==757,TEXT("Disposable campaign title"))){End(false);return;}
 Key(.44f,Up);Key(.72f,Right);Key(1.f,A);
 if(At(1.4f)){
  if(!Check(!F.Ready&&!F.Journey.Screen.Open&&F.Trek.Mode(F)&&P.Wave==1&&P.CampaignSeed==758&&
     P.Owned.Num()==2&&!P.Kills&&P.SaveRevision()==0,TEXT("Blank transient Expedition"))){End(false);return;}
  V.Journey=F.P.Get();
  // Discovery must offer the very last weapon at its unlock threshold.
  // Check the boundary on both sides before dealing a Reserve hand.
  P.Level=P.Gun(Drop).Unlock-1;
  if(!Check(!P.CanFind(Drop),TEXT("Final firearm stays locked before its threshold"))){End(false);return;}
  ++P.Level;
  if(!Check(P.CanFind(Drop),TEXT("Final firearm is eligible at its threshold"))){End(false);return;}
  P.Wave=321;P.TrekPaid=80;P.TrekHall=P.TrekLane=P.TrekReserve=0;P.TrekGun=-1;
  P.Equipped=0;P.Owned.Reset();P.BossKills=80;P.Shards=20;
  for(int I=0;I<Drop;++I)if(P.CanFind(I))P.Owned.Add(I);
  P.Rolls[1].Favorite=P.Rolls[Pin].Favorite=true;
  P.GunXP[1]=15320;P.GunXP[Pin]=0;
  F.Sector();
 }
 if(T>=1.4f&&V.Journey.Get()!=F.P.Get()){End(false);return;}
 F.Evade=30;F.Spawn=99;
 Key(1.66f,A);
 if(At(2.01f))Check(F.Trek.Choosing(F)&&F.Trek.Neutral&&F.Trek.Find==Drop&&!H.Count,TEXT("A normal find takes priority"));
 Key(2.15f,Left);
 if(At(2.38f)){
  Check(!H.Open&&F.Trek.Find==Drop&&!P.TrekReserve,TEXT("No hidden option over a live find"));
  P.Owned.Add(Drop);F.Sector();
 }
 if(At(2.70f)){
  Check(F.Trek.Choosing(F)&&F.Trek.Find<0&&F.Trek.Neutral&&H.Count==3&&H.PinCount==2&&!H.Open,
   TEXT("Three explicit choices and plain study default"));
  Snap(TEXT("Offer"));
 }
 Key(2.90f,Left);
 if(At(3.13f)){
  V.First=H.Pick();
  Check((V.First==1||V.First==Pin)&&!P.TrekReserve,TEXT("Preview starts on a pin without signing"));
  Snap(TEXT("Choice"));
 }
 Key(3.32f,RB);
 if(At(3.52f))Check(H.Pick()>=0&&H.Pick()!=V.First&&!P.TrekLane,TEXT("Shoulder browses freely"));
 Key(3.66f,LB);Key(3.87f,Y);
 if(At(4.07f))Check(H.Pick()==(V.First==1?Pin:1)&&P.Equipped==0,TEXT("Visit the other pin"));
 Key(4.23f,B);
 if(At(4.48f))Check(F.Trek.Choosing(F)&&!H.Open&&!P.TrekReserve&&!P.TrekLane,TEXT("Decline returns to the ordinary card"));
 Key(4.64f,Right);Key(4.86f,Y);
 if(At(5.08f))Check(F.Trek.Lane==Driftbound::Temper&&P.Roll(F.Trek.Target(P,2)).Favorite&&!H.Open,
  TEXT("Mastery still cycles pins"));
 Key(5.23f,Left);Key(5.47f,Left);
 if(At(5.70f)){
  Check(H.Open&&H.Pick()>=0,TEXT("Left to Discovery, Left again to Reserve"));
  V.ChangePin=H.Pick()!=Pin;
 }
 if(V.ChangePin)Key(5.89f,Y);
 if(At(6.13f)){
  Check(H.Pick()==Pin&&!P.TrekHall&&!P.GunXP[Pin]&&P.Equipped==0,TEXT("Final pin is still only a preview"));
  Snap(TEXT("Pin"));
 }
 Key(6.36f,A);
 if(At(6.65f)){
  if(!Check(!F.Trek.Pending&&Driftbound::Signed(P)&&ReserveStudy::Read(P)==Pin&&P.TrekGun==0&&
     P.Equipped==0&&!P.GunXP[Pin],TEXT("Original card and reserve share one signature"))){End(false);return;}
  P.Wave=322;P.TrekSeals=1;F.Sector();
 }
 Key(6.93f,Right);
 if(At(7.21f)){
  Check(F.Chart&&ReserveStudy::Read(P)==Pin&&F.Trek.Hint(F).Contains(P.Gun(Pin).Name),TEXT("Map shows the resumed reserve"));
  Snap(TEXT("Map"));
 }
 Key(7.38f,B);
 if(At(7.65f)){
  Check(!F.Chart&&!F.Menu&&P.TrekPaid==80&&!P.GunXP[Pin],TEXT("No early payout"));
  P.Wave=324;P.MoonsailWave=P.Wave;P.TrekSeals=7;F.Sector();
 }
 if(At(8.04f)){
  if(!Check(F.HasBoss&&!F.Trek.Pending&&F.Bots.Num()>0&&ReserveStudy::Read(P)==Pin&&P.TrekSeals==7,
     TEXT("Signed warden room"))){End(false);return;}
  F.Left=0;
  for(int J=0;J<42&&F.Bots.Num();++J)F.Damage(0,100000000.f,true);
 }
 if(At(8.5f)){
  int Grants=0;
  for(int I=0;I<P.Findings.Count;++I){
   const auto* E=P.Findings.At(I);
   if(E&&E->Id==Pin&&E->Source==VaultTrail::ESource::Keep&&E->XP==780)++Grants;
  }
  Check(F.Clear&&P.Wave==325&&P.TrekPaid==81&&!P.TrekReserve&&P.Equipped==0&&Grants==1&&P.GunXP[Pin]>=780&&
    P.GunXP[0]>=340&&!F.Trek.ReserveReceipt.IsEmpty()&&P.Roll(Pin).Favorite,TEXT("One grant, intact gun and separate receipt"));
  Snap(TEXT("Award"));
 }
 if(At(8.87f)){
  const int Had=P.GunXP[Pin];
  F.Trek.Finish(F);
  Check(P.GunXP[Pin]==Had&&P.SaveRevision()==0,TEXT("No repeat while results are visible"));
  for(int I:P.Owned)P.GunXP[I]=FMath::Max(P.GunXP[I],ReserveStudy::Needed(ReserveStudy::Limit));
  F.Wait=.035f;
 }
 if(At(9.42f)){
  Check(F.Trek.Choosing(F)&&F.Trek.Find<0&&!H.Count&&!H.Open,TEXT("Completed training returns to spell study"));
  Snap(TEXT("Full"));
 }
 Key(9.62f,Left);Key(9.91f,A);
 if(At(10.21f)){
  Check(P.TrekGun==0&&P.TrekLane==Driftbound::Collection&&!P.TrekReserve&&P.Equipped==0&&V.Views==6,
   TEXT("Plain study can still sign"));
  End(!F.TrialFail);
 }
}
#endif
