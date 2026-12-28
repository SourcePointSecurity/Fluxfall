#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxPairings -NoGamepad -RenderOffscreen [-FluxShots]
void FluxPairingsTrial(AField& F,float Previous)
{
 using CrewPairings::EView;
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Trip;
  int Tests=0,Views=0,Start=-1,First=-1,Second=-1,Target=-1,Ammo=0;
  float Mana=0;
  bool Done=false;
 };
 static FRun Run;
 if(Run.Owner.Get()!=&F||Previous<=0){Run={};Run.Owner=&F;}
 if(Run.Done)return;
 const float T=F.Clock;
 auto Stop=[&](bool OK){
  Run.Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Pairings complete FAIL t=%.2f tests=%d views=%d"),T,Run.Tests,Run.Views);}
  else{UE_LOG(LogTemp,Display,TEXT("Pairings complete PASS tests=%d views=%d"),Run.Tests,Run.Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Proof.Active||!PC||!F.P||
    F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.SaveFail||F.TrialFail||T>18||
    !FParse::Param(Args,TEXT("FluxTrial"))||!FParse::Param(Args,TEXT("FluxPairings"))||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){Stop(false);return;}
 auto At=[&](float When){return Previous<When&&T>=When;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float When,FKey K,float Hold=.075f){
  if(At(When)||At(When+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,
    At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  ++Run.Tests;
  if(OK){UE_LOG(LogTemp,Display,TEXT("Pairings OK %s"),Label);return true;}
  UE_LOG(LogTemp,Error,TEXT("Pairings FAILED %s sector=%d clock=%.2f"),Label,F.P->Wave,T);
  F.TrialFail=true;return false;
 };
 auto Capture=[&](const TCHAR* Label){
  ++Run.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Pairings"))+Label+TEXT(".png")),false,false);
 };
 const auto Up=EKeys::Gamepad_DPad_Up,Down=EKeys::Gamepad_DPad_Down;
 const auto Left=EKeys::Gamepad_DPad_Left,Right=EKeys::Gamepad_DPad_Right;
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left;
 const auto L3=EKeys::Gamepad_LeftThumbstick,R3=EKeys::Gamepad_RightThumbstick;
 auto& Menu=F.Builds;
 auto& P=*F.P;
 auto& Atlas=F.Trek.Routes;
 auto& Hub=Atlas.Hub;
 if(At(.2f)&&!Check(!F.Ready&&!F.Menu&&P.JourneyId==FluxJourney::Campaign&&P.CampaignSeed==757,
    TEXT("Disposable start"))){Stop(false);return;}
 Key(.44f,Up);Key(.72f,Right);Key(1.f,A);
 if(At(1.4f)){
  if(!Check(!F.Ready&&F.Deck.Visible&&F.Trek.Mode(F)&&P.Wave==1&&P.CampaignSeed==758,
     TEXT("Transient Expedition"))){Stop(false);return;}
  Run.Trip=F.P.Get();
  // A first paid keep gives three sockets in a specific partial collection.
  P.Wave=5;P.TrekPaid=1;P.Level=60;P.TrekHall=P.TrekLane=0;P.TrekGun=-1;
  P.Hero=F.Deck.Selected=0;P.Spec=0;P.Equipped=0;
  P.InlayBag=Filigree::Bit(4)|Filigree::Bit(5)|Filigree::Bit(22);
  P.InlayPin=8;P.InlayRecent=22;F.Sector();F.Spawn=999;
 }
 if(T>=1.4f&&Run.Trip.Get()!=F.P.Get()){Stop(false);return;}
 Key(1.66f,A);
 if(At(2.03f)){
  if(!Check(F.Trek.Choosing(F)&&F.Trek.Neutral&&P.Presets.Num()==4&&P.Hero==0&&P.CanFind(2)&&
    !P.Owned.Contains(2)&&P.InlayPin==8,TEXT("Unsigned board and existing Atelier focus"))){Stop(false);return;}
  F.Trek.Find=2; // A valid non-volley offer, independent of the current Scout seed.
 }
 Key(2.22f,EKeys::Gamepad_Special_Right);Key(2.57f,EKeys::Gamepad_LeftTrigger);
 if(At(2.92f)){
  Check(Atlas.Open&&Hub.Nav.Open&&Hub.Nav.Neutral,TEXT("Departures from route atlas"));
  Run.Start=Hub.Nav.Place;
 }
 if(Run.Start>=0&&Run.Start%3!=2)Key(3.12f,Run.Start%3==0?Left:Right);
 if(Run.Start>=0&&Run.Start/3!=2)Key(3.40f,Run.Start/3==0?Up:Down);
 Key(3.72f,A);
 if(At(4.05f)){
  Check(Hub.Dressing&&Menu.Active&&Menu.Row==0,TEXT("Loadouts from unsigned keep"));
  Run.Ammo=F.Ammo;Run.Mana=F.Magic.Mana;
 }
 Key(4.22f,L3);Key(4.56f,Down);
 if(At(4.95f)){
  const auto& Fit=Menu.PairOffer.Fit;
  Run.First=Fit.After;
  Check(Menu.PairMode&&!Menu.BossPlan&&F.LoadoutPreview&&Filigree::Kit(*F.LoadoutPreview)==Fit.After&&
   !Filigree::Kit(P)&&Fit.Have==3&&Fit.Missing==23&&Filigree::Tier(Fit.After,Filigree::Kiln)==2,
    TEXT("Owned pair preview leaves all sockets alone"));
  Capture(TEXT("Partial"));
 }
 Key(5.14f,A,.35f);
 if(At(5.42f))Check(Menu.Armed&&!Filigree::Kit(P),TEXT("Held A cannot equip"));
 Key(5.68f,B);Key(5.95f,R3);
 if(At(6.24f)){
  Check(Menu.PairPage==EView::Piece&&P.InlayPin==8&&!Menu.Armed,TEXT("Review pin replacement separately"));
  Capture(TEXT("Pin"));
 }
 Key(6.42f,A);
 if(At(6.71f))Check(P.InlayPin==23&&!Filigree::Kit(P)&&!P.Presets[0].Version,TEXT("Pin only, no fit or slot change"));
 Key(6.89f,R3);
 if(At(7.16f)){
  Run.Target=Menu.PairOffer.Guns.Target;
  Check(Menu.PairPage==EView::Gun&&Menu.PairOffer.CanOffer()&&F.Trek.Find==2,TEXT("Discovery preview only"));
  Capture(TEXT("Offer"));
 }
 Key(7.35f,A);
 if(At(7.64f))Check(F.Trek.Find==Run.Target&&!Driftbound::Signed(P)&&P.InlayPin==23&&
  !P.Owned.Contains(Run.Target)&&!Filigree::Kit(P),TEXT("Unsigned offer is neither an award nor an equip"));
 Key(7.86f,A);Key(8.18f,A);
 if(At(8.47f))Check(!Menu.Armed&&Filigree::Kit(P)==Run.First&&F.Inlay.Beat.Code==Run.First&&F.Ammo==Run.Ammo&&
  F.Magic.Mana==Run.Mana&&P.Equipped==0&&P.InlayPin==23&&!P.Presets[0].Version,TEXT("Confirmed partial fit only"));
 Key(8.65f,B);Key(8.96f,X);
 if(At(9.26f)){
  Check(P.Presets[0].InlayCode==Run.First,TEXT("Save pack fit in slot one"));
  // Supply a second synthetic milestone after saving the partial kit.
  P.DungeonReceipts.Init(0,3);P.DungeonReceipts[0]=21;
  F.Inlay.Settle(F);
  Check(P.InlayBag==Filigree::Full&&P.InlayPin<0,TEXT("Atelier completes and consumes its pin"));
 }
 Key(9.45f,L3);Key(9.74f,Up);Key(10.04f,Right);
 if(At(10.37f)){
  Run.Second=Menu.PairOffer.Fit.After;
  Check(Menu.PairMode&&Menu.BossPlan&&Run.Second!=Run.First&&Filigree::Kit(P)==Run.First&&
   CrewPairings::Tiers(Run.Second)==2,TEXT("Distinct boss plan for same operator"));
  Capture(TEXT("Boss"));
 }
 Key(10.56f,A);Key(10.88f,A);
 if(At(11.15f))Check(Filigree::Kit(P)==Run.Second&&P.Presets[0].InlayCode==Run.First,TEXT("Saved pack fit survives switch"));
 Key(11.36f,B);Key(11.67f,Down);Key(11.98f,X);Key(12.29f,Up);
 if(At(12.60f)){
  Check(Menu.Active&&!Menu.Guided&&Menu.Row==0&&P.Presets[1].InlayCode==Run.Second&&
   F.LoadoutPreview&&Filigree::Kit(*F.LoadoutPreview)==Run.First&&Menu.Changes.Num()>0,
   TEXT("Both authored fits remain visible for review"));
  Capture(TEXT("Recall"));
 }
 Key(12.82f,A);
 if(At(13.16f))Check(!Menu.Active&&Hub.Nav.Open&&Atlas.Open&&F.Inlay.Beat.Code==Run.First&&
  Filigree::Kit(P)==Run.First&&P.Presets[1].InlayCode==Run.Second&&F.Trek.Find==Run.Target,TEXT("Recall and return to Departures"));
 Key(13.36f,B);Key(13.72f,B);
 if(At(14.08f)){
  Check(F.Trek.Choosing(F)&&F.Trek.Find==Run.Target&&!Driftbound::Signed(P),TEXT("Unsigned offer still on board"));
  Capture(TEXT("Board"));
 }
 Key(14.32f,Left);Key(14.65f,A);
 if(At(15.f)){
  Check(Driftbound::Signed(P)&&P.TrekLane==Driftbound::Collection&&P.TrekGun==Run.Target&&
   !P.Owned.Contains(Run.Target)&&Run.Views==6,TEXT("Ordinary signature required, no free reward"));
  Stop(!F.TrialFail);
 }
}
#endif
