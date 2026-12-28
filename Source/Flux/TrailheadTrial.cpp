#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

namespace Trailhead
{
 // Build a late unsigned junction on the disposable journey. Pay a real
 // first Confluence stamp, then switch weapons before inspecting rewards.
 static bool Prepare(UFluxSave& P){
  P.Wave=37;P.Level=220;P.TrekPaid=9;P.CacheWave=0;P.Kills=1400;
  P.PeakWins.Init(2,3);P.PeakStars={1,5,0};
  P.DungeonReceipts.Init(0,3);P.DungeonStops.Init(FDungeonRecord{},3);
  for(int Win=1;Win<=5;++Win)if(P.DungeonPay(2,Win,true)!=AuroraBook::Weapon(2))return false;
  P.ZenithPaid=0;P.ConfluenceBook.Reset();P.Equipped=0;
  Confluence::Repair(P);BeaconBook::Repair(P);
  const auto Slip=Confluence::Observe(P,Confluence::Beacon);
  BeaconBook::FTicket Voyage;BeaconBook::FReceipt Receipt;
  if(!BeaconBook::Reserve(P,0,0,Voyage))return false;
  for(int I=0;I<3;++I)if(!BeaconBook::Advance(P,Voyage))return false;
  if(!FLightkeeper::Pay(P,Voyage,Receipt)||Slip.Finish(P)!=Confluence::EChange::Mark)return false;
  P.Equipped=1;
  EstuaryBook::Repair(P);PassageBook::Repair(P);RedoubtBank::Repair(P);
  if(!EstuaryBook::Lock(P,EstuaryBook::Enter(P,1),false))return false;
  if(!PassageBook::Sign(P,1,PassageBook::Seek(PassageBook::Bag(P),8,1),1))return false;
  auto Chest=PassageBook::Read(P);
  RedoubtBank::FPass Watch;
  return PassageBook::Stamp(P,Chest,6200,false,false)&&PassageBook::Stamp(P,Chest,8100,false,false)&&
   RedoubtBank::Sign(P,0,6,0,Watch);
 }
 static bool OnDesk(const AField& F,const FTrip& R){
  switch(R.Route){
   case Confluence::Vault:return F.Dungeon.Open&&F.Dungeon.Row==R.Site;
   case Confluence::Peak:return F.Summit.Open&&F.Summit.Row==R.Site;
   case Confluence::Basin:return F.Estuary.Board&&F.Estuary.Select==F.P->EstuaryParcel-1;
   case Confluence::Opera:return F.Opera.Board;
   case Confluence::Wardrobe:return F.Passage.Board;
   case Confluence::Beacon:return F.Lantern.Reading;
   case Confluence::Battery:return F.Redoubt.Board;
   case Parcel:return F.Zenith.Open;
   case Score:return F.Vigil.Open;
   default:return false;
  }
 }
}

// -FluxTrial -FluxTrailhead -RenderOffscreen -NoGamepad [-FluxShots]
void FluxTrailheadTrial(AField& F,float Previous)
{
 struct FVisit{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  bool Done=false;
  int Checks=0,Views=0,Funds=0,XP=0;
  Trailhead::FList Saved;
 };
 static FVisit V;
 if(V.Owner.Get()!=&F||Previous<=0){V={};V.Owner=&F;}
 if(V.Done)return;
 const float T=F.Clock;
 auto End=[&](bool OK){
  V.Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Trailhead complete FAIL t=%.2f checks=%d views=%d"),T,V.Checks,V.Views);}
  else{UE_LOG(LogTemp,Display,TEXT("Trailhead complete PASS checks=%d views=%d"),V.Checks,V.Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Args=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Proof.Active||!PC||!F.P||
    F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.SaveFail||F.TrialFail||T>26||
    !FParse::Param(Args,TEXT("FluxTrial"))||!FParse::Param(Args,TEXT("FluxTrailhead"))||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
    FParse::Param(Args,TEXT("FluxResume"))){End(false);return;}
 auto& P=*F.P;auto& W=F.Trek.Routes;auto& H=W.Finder;
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K,float Hold=.075f){
  if(At(When)||At(When+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,
   At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,bool Pull){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Pull?.97f:0.f,T-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool OK,const TCHAR* Name){
  ++V.Checks;
  if(OK)return true;
  UE_LOG(LogTemp,Error,TEXT("Trailhead FAILED %s t=%.2f sector=%d atlas=%d finder=%d waiting=%d row=%d count=%d"),
   Name,T,P.Wave,int(W.Open),int(H.Open),int(H.Waiting),H.Cursor.Row,H.List.Count);
  F.TrialFail=true;return false;
 };
 auto Snap=[&](const TCHAR* Name){
  ++V.Views;
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Trailhead"))+Name+TEXT(".png")),false,false);
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto Up=EKeys::Gamepad_DPad_Up,Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right;
 const auto Menu=EKeys::Gamepad_Special_Right;
 if(At(.2f)&&!Check(!F.Ready&&!F.Menu&&!P.JourneyId&&P.CampaignSeed==757,TEXT("Isolated title"))){End(false);return;}
 Key(.44f,Up);Key(.72f,Right);Key(1.f,A);
 if(At(1.4f)){
  if(!Check(!F.Ready&&!F.Journey.Screen.Open&&F.Trek.Mode(F)&&P.Wave==1&&P.CampaignSeed==758&&
    P.Owned.Num()==2&&!P.Kills&&P.SaveRevision()==0,TEXT("New transient Expedition"))){End(false);return;}
  V.Profile=F.P.Get();
  P.ConfluenceBook.Reset();P.DungeonStops.Reset();P.PeakStars.Reset();P.RedoubtRun.Reset();F.Sector();
 }
 if(T>=1.4f&&V.Profile.Get()!=F.P.Get()){End(false);return;}
 F.Evade=30;F.Spawn=99;
 Key(1.66f,A);
 if(At(2.01f))Check(F.Trek.Choosing(F)&&F.Trek.Neutral,TEXT("Unsigned contracts"));
 Axis(EKeys::Gamepad_RightTriggerAxis,(T>=2.14f&&T<2.56f)||(T>3.13f&&T<3.69f)||(T>7.77f&&T<7.97f));
 Axis(EKeys::Gamepad_LeftTriggerAxis,T>4.84f&&T<5.09f);
 Key(2.14f,Menu);
 if(At(2.44f))Check(W.Open&&!H.Open&&!F.Trek.Hunts.Open(),TEXT("Carried RT ignored on Atlas"));
 Key(2.77f,Down);
 if(At(2.99f)){
  Check(W.Focus.Row==RouteCompass::Mastery&&W.Tip.Row==RouteCompass::Discovery,TEXT("Manual highlight differs from suggestion"));
  Snap(TEXT("Atlas"));
 }
 Key(3.37f,A);
 if(At(3.59f))Check(H.Open&&!H.Waiting&&H.List.Count==3&&!P.TrekHall,TEXT("Held trigger cannot confirm"));
 Key(3.93f,A);Key(3.93f,Down);
 if(At(4.22f)){
  Check(H.Open&&H.Cursor.Row==0&&!F.Estuary.Board&&!F.Dungeon.Open&&!P.TrekHall,TEXT("A and Down ignored together"));
  Snap(TEXT("First"));
 }
 Key(4.43f,B);
 if(At(4.69f))Check(W.Open&&!H.Open&&!W.Hub.Nav.Open&&W.Focus.Row==RouteCompass::Mastery&&
   W.Tip.Row==RouteCompass::Discovery,TEXT("Back preserves Atlas highlight and default"));
 Key(5.31f,B);
 if(At(5.18f))Check(W.Open&&W.Hub.Nav.Open&&W.Hub.Nav.Slot[Departure::Keeps]==1,TEXT("LT still opens the highlighted option"));
 Key(5.59f,EKeys::H);
 if(At(5.87f))Check(H.Open&&H.List.Count==3,TEXT("Keyboard finder shortcut"));
 Key(6.f,Up);Key(6.26f,A);Key(6.52f,Right);Key(6.8f,A);
 if(At(7.13f)){
  if(!Check(F.Trek.Choosing(F)&&!W.Open&&!H.Waiting&&!F.Vigil.Open&&F.Vigil.SelectedTier()==1&&
    !P.TrekHall,TEXT("Apply Watch returns to unsigned contracts"))||
    !Check(Trailhead::Prepare(P),TEXT("Create real saves and a first stamp in memory"))){End(false);return;}
  F.Sector();V.Funds=P.Alloy;V.XP=P.GunXP[0];
 }
 Key(7.43f,Menu);
 auto Safe=[&](){
  return P.SaveRevision()==0&&P.Wave==37&&P.TrekPaid==9&&!P.TrekHall&&!P.PeakAt&&!P.ZenithPaid&&
   P.Equipped==1&&P.Alloy==V.Funds&&P.GunXP[0]==V.XP&&F.Trek.Choosing(F)&&
   EstuaryBook::Ready(P)&&PassageBook::Read(P).Room==3&&RedoubtBank::Read(P).Wave==1&&
   Confluence::Preview(P).Marked==Confluence::Beacon;
 };
 if(At(8.19f)){
  V.Saved=H.List;
  if(!Check(Safe()&&W.Open&&H.Open&&H.List.Count==Trailhead::Capacity&&H.Target==P.Gun(0).Name&&
    H.List.Row[0].Route==Trailhead::Parcel,TEXT("All desks available. Original training target retained"))){End(false);return;}
  Snap(TEXT("Ready"));
 }
 for(int I=0;I<V.Saved.Count;++I){
  const float Start=8.49f+1.02f*I;
  const auto& R=V.Saved.Row[I];
  Key(Start,A,.24f);
  if(At(Start+.18f))Check(H.Waiting&&!W.Open&&Safe()&&Trailhead::OnDesk(F,R),TEXT("Correct desk and site. Held A cannot depart"));
  Key(Start+.38f,B);
  if(At(Start+.64f)){
   Check(H.Open&&!H.Waiting&&W.Open&&!W.Hub.Nav.Open&&H.Cursor.Row==I&&H.List.Find(R)==I&&Safe(),
    TEXT("Back to the same finder entry with unchanged ticket and inventory"));
   if(R.Route==Confluence::Peak&&R.Site==1)Snap(TEXT("Polaris"));
   if(R.Route==Confluence::Vault&&R.Site==2)Snap(TEXT("Aurora"));
   if(R.Route==Confluence::Battery)Snap(TEXT("Saved"));
   if(R.Route==Trailhead::Score)Snap(TEXT("Watch"));
  }
  if(I<V.Saved.Count-1)Key(Start+.81f,Down);
 }
 Key(21.94f,B);Key(22.25f,B);
 if(At(22.57f)){
  Check(Safe()&&!W.Open&&!H.Open&&!H.Waiting&&!F.Trek.Hunts.Open()&&V.Views==7,TEXT("Clean exit to unchanged contracts"));
  End(!F.TrialFail);
 }
}
#endif
