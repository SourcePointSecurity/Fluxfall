#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "FluxGlass.h"
#include "Finish.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

void FluxBenchTrial(AField& F,APlayerController& PC,float Before)
{
 struct FReplay {
  TWeakObjectPtr<UFluxSave> Parked;
  TArray<uint8> Original;
  int Checks=0,Views=0,Mark=0,Mag=0;
  int64 Code=0;
  float Rate=0;
  bool Ended=false;
 };
 static FReplay R;
 if(R.Ended)return;
 const float Now=F.Clock;
 const auto* Args=FCommandLine::Get();
 auto& D=F.BenchDesk;
 auto Stop=[&](bool Good){
  R.Ended=true;F.TrialFail|=!Good;
  UE_LOG(LogTemp,Display,TEXT("BenchTrial complete %s checks=%d views=%d"),Good?TEXT("PASS"):TEXT("FAIL"),R.Checks,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Test=[&](bool Good,const TCHAR* Desc){
  R.Checks++;
  if(!Good){
   UE_LOG(LogTemp,Error,TEXT("BenchTrial card active=%d confirm=%d code=%lld cursor=%d pin=%d prompt=%s"),D.Card.Active,D.Card.Confirm,D.Card.Code,D.Card.Cursor,F.P->Bench.Tracked,*D.Card.Notice);
   UE_LOG(LogTemp,Error,TEXT("BenchTrial details plans=%d ideas=%d role=%d preview=%lld draft=%lld installed=%lld"),D.Plans,D.Ideas,D.Idea,D.Proposal,D.Draft,F.P->Bench.Get(D.Gun));
   UE_LOG(LogTemp,Error,TEXT("BenchTrial room coat=%d dragging=%d yaw=%.1f roll=%.1f pointer=%.1f,%.1f displayed=%lld"),
    D.Showroom.Coat,D.Showroom.Dragging,D.Showroom.Yaw,D.Showroom.Roll,F.Pointer.X,F.Pointer.Y,D.Showroom.Stage.Showing);
   UE_LOG(LogTemp,Error,TEXT("BenchTrial FAIL %s time=%.3f ready=%d title=%d menu=%d proof=%d console=%d pending=%d desk=%d socket=%d item=%d prompt=%d used=%d gun=%d age=%.2f notice=%s"),
    Desc,Now,F.Ready,F.GateEnabled,F.Menu,F.Proof.Active,F.Proof.Console,F.Proof.Pending,D.Active,D.Slot,D.Item,int(D.Prompt),
    BenchRules::Spend(D.Draft),F.P->Equipped,F.Age,*D.Notice);
   Stop(false);
  }
  return Good;
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.TrialFail||F.SaveFail||F.P->SaveRevision()!=0||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){Stop(false);return;}
 auto At=[&](float T){return Before<T&&Now>=T;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](FKey K,bool Down){PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 auto Tap=[&](FKey K,float T){if(At(T)||At(T+.074f))Key(K,At(T));};
 auto Axis=[&](FKey K,float V){PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,V,Now-Before,1,FPlatformTime::Cycles64()));};
 auto Click=[&](float T,float X,float Y){
  if(!At(T))return;
  F.Pointer.Synthetic=true;F.Pointer.Px=X;F.Pointer.Py=Y;F.Pointer.Inject=true;
 };
 auto Bytes=[](UFluxSave* Profile){TArray<uint8> Data;if(Profile)UGameplayStatics::SaveGameToMemory(Profile,Data);return Data;};
 auto Image=[&](const TCHAR* Name){
  if(!FParse::Param(Args,TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Bench%s.png"),Name),false,false);
  ++R.Views;
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left;
 const auto Right=EKeys::Gamepad_DPad_Right,Left=EKeys::Gamepad_DPad_Left,Up=EKeys::Gamepad_DPad_Up;
 const auto LB=EKeys::Gamepad_LeftShoulder,L3=EKeys::Gamepad_LeftThumbstick;
 auto& P=*F.P;
 auto& B=P.Bench;
 if(At(.14f)){
  R.Parked=&P;R.Original=Bytes(&P);
  if(!Test(F.GateEnabled&&!F.Ready&&B.Total()==20&&!B.Loan,TEXT("clean profile")))return;
 }
 Tap(X,.68f);
 if(At(.98f)){
  if(!Test(F.Proof.Active&&F.Menu&&F.Proof.Console&&F.Practice&&B.Total()==120&&B.Loan&&P.Edges.Total()==EdgeLaw::Count&&
    P.Owned.Num()==P.GunCount()&&!B.Get(P.Equipped),TEXT("home kit")))return;
  R.Mag=P.Magazine();R.Rate=P.ReloadTime();
 }
 Tap(A,1.16f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,(Now>=1.48f&&Now<1.88f)||(Now>=8.9f&&Now<10.04f)||(Now>=35.8f&&Now<36.12f)?1.f:0.f);
 Tap(Right,1.62f);
 if(At(1.98f)){
  if(!Test(D.Active&&F.Menu&&!F.Proof.Console&&!F.Chart&&D.Slot==6&&D.Trial.IsValid()&&D.Atlas.IsValid()&&D.Tokens.IsValid()&&
      D.Mechanisms.IsValid()&&D.Showroom.Stage.Active&&D.Showroom.Stage.Showing==D.Proposal&&D.Showroom.Gun==0&&
      !D.Showroom.Palette&&F.DisplayGun->IsVisible()&&!F.Weapon->IsVisible(),TEXT("controller Gunsmith chord with docked weapon")))return;
  if(!Test(D.Trial->Bench.Loan&&D.Trial->ClassRank()==P.ClassRank()&&
      D.Trial->DamageFor(0)==P.DamageFor(0)&&D.Trial->DPSFor(0)==P.DPSFor(0),
      TEXT("equal empty assemblies retain exact class affinity and DPS")))return;
  Image(TEXT("Home"));
 }
 Tap(Left,2.15f);
 if(At(2.33f)){
  if(!Test(D.Item==8&&FluxGlass::Selected(*D.Trial.Get(),0)==8&&!B.Get(0),TEXT("sniper preview")))return;
  Image(TEXT("Scope"));
 }
 Tap(A,2.49f);
 Tap(LB,2.69f);Tap(Right,2.91f);Tap(Right,3.12f);
 if(At(3.29f)){
  if(!Test(D.Slot==3&&D.Item==2&&D.Trial->Magazine()>R.Mag&&D.Trial->ReloadTime()>R.Rate&&P.Magazine()==R.Mag,TEXT("live mag preview and tradeoff")))return;
  Image(TEXT("Magazine"));
 }
 Tap(A,3.4f);Tap(LB,3.59f);Tap(Right,3.79f);Tap(Right,3.99f);Tap(A,4.18f);
 Tap(Up,4.31f);Tap(Up,4.46f);Tap(Right,4.55f);Tap(A,4.77f);
 Tap(Up,4.98f);Tap(Left,5.21f);Tap(A,5.4f);
 if(At(5.55f)){
  R.Code=D.Draft;
  if(!Test(D.Slot==BenchRules::Reticle&&D.Item==8&&BenchRules::Spend(D.Draft)==5&&
     BenchRules::Read(R.Code,BenchRules::Tint)==1&&!B.Get(0),TEXT("mix optic, suppressor, reticle and tint")))return;
  Image(TEXT("Grid"));
 }
 Tap(L3,5.72f);Tap(X,5.96f);
 if(At(6.19f)){
  if(!Test(D.Plans&&B.Pattern(0,0)==R.Code&&B.Get(0)==0,TEXT("save a design without installing")))return;
  Image(TEXT("Design"));
 }
 Tap(L3,6.37f);Tap(Back,6.58f);
 if(At(6.77f)&&!Test(D.Prompt==FBenchDesk::EPrompt::Discard,TEXT("discard confirmation")))return;
 Tap(Back,6.92f);Tap(X,7.14f);
 if(At(7.34f)){
  if(!Test(B.Get(0)==R.Code&&P.Magazine()>R.Mag&&F.Ammo==R.Mag&&D.Active&&F.Proof.Pending,TEXT("install, no free ammunition")))return;
  Image(TEXT("Installed"));
 }
 Tap(Back,7.53f);
 if(At(7.88f)){
  if(!Test(!D.Active&&F.Proof.Active&&!F.Menu&&!F.Proof.Console&&!F.Proof.Pending&&P.Magazine()==F.Ammo,TEXT("safe restart after edit")))return;
  if(!Test(F.WorkshopRig.VariantAt(0)==2&&F.WorkshopRig.VariantAt(3)==2&&F.WorkshopRig.VisibleCount()>=2,TEXT("actual physical attachments")))return;
  Image(TEXT("Kit"));
 }
 Axis(EKeys::Gamepad_RightTriggerAxis,Now>=8.24f&&Now<8.58f?1.f:0.f);
 if(At(8.76f)&&!Test(F.Proof.Current.Shots>0&&F.Proof.Current.Started&&F.BenchFX.Shots>0&&F.Ammo<P.Magazine(),TEXT("real rounds and report")))return;
 if(At(9.82f)){
  if(!Test(F.Aim>.75f&&F.Eye->FieldOfView<42&&FluxGlass::Color(P,0)==1&&FluxGlass::Pattern(P,0)==8,TEXT("live sniper and grid")))return;
  Image(TEXT("LiveScope"));
 }
 Tap(EKeys::N,10.25f);Click(10.5f,155,173);Click(10.79f,810,542);
 if(At(11.f)){
  if(!Test(D.Active&&D.Slot==1&&D.Item==8&&D.Draft==R.Code,TEXT("mouse selects, never installs")))return;
  Image(TEXT("Barrel"));
 }
 Click(11.15f,886,652);Click(11.29f,621+110,649);Click(11.43f,1090,650);
 if(At(11.58f)&&!Test(D.Prompt==FBenchDesk::EPrompt::Clear&&B.Get(0)==R.Code,TEXT("mouse clear guard")))return;
 Tap(A,11.76f);
 if(At(11.95f)&&!Test(D.Draft==0&&B.Get(0)==R.Code&&B.Pattern(0,0)==R.Code,TEXT("clear draft only")))return;
 Tap(L3,12.16f);Tap(A,12.4f);Tap(A,12.62f);
 if(At(12.8f)&&!Test(!D.Plans&&D.Draft==R.Code&&B.Get(0)==R.Code,TEXT("restore design")))return;
 Tap(Back,13.02f);Tap(Right,13.28f);Tap(EKeys::Gamepad_Special_Left,13.55f);
 if(At(13.96f)){
  if(!Test(F.GateEnabled&&!F.Ready&&!F.Practice&&!F.Proof.Active&&F.P==R.Parked.Get()&&Bytes(F.P.Get())==R.Original,TEXT("byte-exact title state")))return;
  F.GateEnabled=false;F.Ready=true;P.CampaignSeed=F.Seed=757;P.PetSlot=0;P.Level=24;P.Wave=1;P.QuickEnabled=false;
  F.Sector();F.Spawn=999;F.Swap=0;for(auto& Unit:F.Bots)Unit.Stun=99;
  B.Spares=100;R.Mag=F.Ammo;R.Mark=P.GunXP[0];
 }
 Tap(EKeys::N,14.31f);Tap(Left,14.58f);Tap(A,14.82f);
 if(At(15.04f)&&!Test(!D.Draft&&!B.Tier(6,8)&&B.Spares==100,TEXT("locked item")))return;
 Tap(EKeys::Gamepad_RightThumbstick,15.21f);
 if(At(15.39f)){
  if(!Test(D.Prompt==FBenchDesk::EPrompt::Purchase&&B.Spares==100,TEXT("confirm spring spending")))return;
  Image(TEXT("Craft"));
 }
 Tap(A,15.62f);Tap(A,15.89f);
 if(At(16.08f)&&!Test(B.Spares==67&&B.Tier(6,8)==4&&!D.Draft&&D.Notice.Contains(TEXT("point")),TEXT("craft and reject over-budget")))return;
 Tap(Back,16.23f);
 if(At(16.57f)){
  if(!Test(!D.Active&&P.GunXP[0]==R.Mark&&F.Ammo==R.Mag&&B.Get(0)==0,TEXT("free choices preserve ammunition and XP")))return;
  P.AwardMastery(80);
 }
 Tap(EKeys::N,16.82f);Tap(Left,17.06f);Tap(A,17.29f);Tap(X,17.47f);Tap(Back,17.7f);
 if(At(18.06f)){
  if(!Test(!F.Menu&&B.Get(0)==BenchRules::Set(0,6,8)&&P.GunLevel(0)==2&&B.Capacity(P,0)==3,TEXT("MK2 unlock and equip")))return;
  if(!Test(F.P->SaveRevision()==0&&P.Kills==0&&F.SaveFail==false,TEXT("no player save")))return;
 }
 Tap(EKeys::N,18.25f);Tap(EKeys::Gamepad_Special_Left,18.52f);
 Tap(EKeys::Gamepad_DPad_Up,18.77f);
 if(At(19.f)){
  if(!Test(D.Active&&D.Ideas&&D.Idea==7&&B.CanFit(P,0,D.Proposal)&&D.Proposal!=D.Draft&&B.Get(0)==D.Draft,TEXT("controller role previews proposal only")))return;
  Image(TEXT("Advice"));R.Code=D.Proposal;
 }
 Tap(A,19.16f);
 if(At(19.36f)&&!Test(!D.Ideas&&D.Draft==R.Code&&B.Get(0)!=R.Code,TEXT("accept advice to draft")))return;
 Tap(EKeys::V,19.53f);Click(19.78f,490,490);Tap(A,19.95f);
 if(At(20.12f)&&!Test(D.Prompt==FBenchDesk::EPrompt::Replace&&D.Idea==6&&D.Draft==R.Code,TEXT("destructive draft guard")))return;
 Tap(Back,20.3f);Tap(Back,20.49f);Tap(X,20.7f);
 if(At(20.9f)&&!Test(B.Get(0)==R.Code&&!D.Ideas,TEXT("install proposed kit")))return;
 Click(21.05f,131,197);Click(21.3f,810,542);
 Tap(EKeys::Gamepad_RightTrigger,21.53f);
 if(At(21.73f)){
  if(!Test(B.Tracked==BenchRules::Index(2,8)&&B.Get(0)==R.Code&&B.Spares==67,TEXT("track without spending")))return;
  Image(TEXT("Track"));
 }
 Click(21.9f,1148,345);
 if(At(22.12f)&&!Test(B.Tracked==INDEX_NONE,TEXT("mouse untrack")))return;
 Tap(EKeys::T,22.27f);Tap(Back,22.49f);
 if(At(22.75f)){
  if(!Test(B.Tracked==BenchRules::Index(2,8)&&!F.Menu&&P.Kills==0&&!F.SaveFail&&!P.SaveRevision(),TEXT("track exits with no player save")))return;
  R.Code=B.Get(0);
 }
 Tap(EKeys::N,22.96f);Tap(L3,23.15f);Tap(EKeys::Gamepad_RightThumbstick,23.33f);
 if(At(23.55f)&&!Test(D.Card.Active&&D.Card.Code==R.Code&&D.Draft==R.Code,TEXT("design card opens on draft")))return;
 Tap(EKeys::Gamepad_Special_Left,23.73f);Tap(Left,23.91f);Tap(EKeys::Gamepad_DPad_Down,24.12f);
 Tap(EKeys::One,24.31f);Click(24.52f,325,220);Click(24.73f,810,306);
 if(At(24.86f)&&!Test(D.Card.Code==0x2018&&D.Card.Cursor==4,TEXT("pointer adds magazine and advances to stock")))return;
 Tap(EKeys::T,24.93f);
 if(At(25.15f)){
  if(!Test(D.Card.Active&&D.Card.Code==0x2018&&D.Card.Cursor==0&&B.Tracked==BenchRules::Index(0,8)&&B.Get(0)==R.Code&&B.Spares==67,TEXT("editor pad keyboard pointer and pin")))return;
  Image(TEXT("Card"));
 }
 Tap(A,25.32f);
 if(At(25.52f)&&!Test(D.Card.Confirm&&D.Draft==R.Code,TEXT("partial code confirmation")))return;
 Tap(Back,25.72f);Tap(A,25.91f);Tap(A,26.12f);
 if(At(26.34f)&&!Test(!D.Card.Active&&!D.Plans&&D.Draft==0x2010&&B.Get(0)==R.Code&&B.Spares==67,TEXT("partial load only updates draft")))return;
 Tap(L3,26.54f);Click(26.75f,534,654);Tap(EKeys::V,26.95f);
 if(At(27.15f)&&!Test(D.Card.Active&&D.Card.Code==0x2010&&D.Card.Notice.Contains(TEXT("FF1")),TEXT("bad paste leaves card untouched")))return;
 Tap(Back,27.35f);Tap(Back,27.55f);Tap(Back,27.75f);Tap(A,27.96f);
 if(At(28.17f)){
  if(!Test(!D.Active&&!F.Menu&&!P.SaveRevision()&&B.Spares==67&&B.Get(0)==R.Code,TEXT("discard exits with no save or weapon change")))return;
  // An isolated MK 18 profile exercises the five new categories with real
  // gamepad edges. No purchase, loadout grant or profile write.
  P.GunXP[0]=4080;R.Mag=F.Ammo;
  for(int K=BenchRules::OldCount;K<BenchRules::Inventory;++K)B.Collection[K]=BenchRules::Tiers;
  if(!Test(B.Capacity(P,0)==12&&B.Fit(P,0,0),TEXT("MK 18 budget")))return;
 }
 const auto Down=EKeys::Gamepad_DPad_Down,RB=EKeys::Gamepad_RightShoulder;
 Tap(EKeys::N,28.32f);Tap(RB,28.49f);Tap(RB,28.66f);Tap(Up,28.83f);Tap(Up,29.f);
 Tap(Right,29.17f);Tap(A,29.34f);
 Tap(Down,29.51f);Tap(Right,29.68f);Tap(A,29.85f);
 Tap(Down,30.02f);Tap(Left,30.19f);Tap(A,30.36f);
 Tap(Down,30.53f);Tap(Left,30.70f);Tap(A,30.87f);
 if(At(31.f)){
  if(!Test(D.Slot==BenchRules::Sensor&&D.Item==8&&!B.Get(0)&&BenchRules::Spend(D.Draft)==8,TEXT("trigger sling buffer sensor draft")))return;
  Image(TEXT("Sensor"));
 }
 Tap(Down,31.06f);Tap(Left,31.23f);Tap(A,31.40f);
 Tap(L3,31.57f);Tap(X,31.74f);Tap(EKeys::Gamepad_RightThumbstick,31.91f);
 if(At(32.06f)){
  R.Code=B.Pattern(0,0);
  if(!Test(D.Card.Active&&D.Card.Code==R.Code&&R.Code==D.Draft&&BenchRules::Spend(R.Code)==11&&
      BenchRules::Read(R.Code,BenchRules::ThrowLever)==8&&R.Code>=BenchRules::Extension,TEXT("mixed design with all five mounted")))return;
  Image(TEXT("ExpandedCard"));
 }
 Tap(Back,32.16f);Tap(L3,32.33f);Tap(EKeys::Gamepad_Special_Right,32.5f);Tap(X,32.67f);
 Tap(EKeys::Gamepad_RightTrigger,32.87f);
 if(At(33.34f)){
  if(!Test(D.Studio.Active&&D.Studio.Showing==R.Code&&D.Studio.Zoom>.93f&&D.Studio.Yaw<0&&!B.Get(0),
       TEXT("zoom into the new receiver hardware without installing")))return;
  if(!Test(D.Studio.Demonstrating&&D.Studio.Travel>.9f&&D.Studio.Parts[12].IsValid()&&
       D.Studio.Parts[12]->GetRelativeRotation().Pitch>21&&D.Studio.Parts[8].IsValid()&&
       D.Studio.Parts[8]->GetRelativeRotation().Pitch<-6&&D.Studio.Parts[10].IsValid()&&
       D.Studio.Parts[10]->GetRelativeScale3D().X<D.Studio.Parts[10]->GetRelativeScale3D().Y*.86,
       TEXT("inspection cycles the trigger, spring and lever on the display only")))return;
  Image(TEXT("ExpandedInspect"));
 }
 Tap(Back,33.54f);Tap(X,33.73f);Tap(Back,33.92f);
 if(At(34.15f)){
  if(!Test(!D.Active&&!F.Menu&&!P.SaveRevision()&&B.Spares==67&&B.Get(0)==R.Code&&F.Ammo<=R.Mag,
     TEXT("controller install without ammo grant")))return;
  Image(TEXT("ExpandedInstall"));
  R.Mag=F.Ammo;R.Mark=P.GunXP[0];
 }
 // Paint a weapon while an unrelated, unsaved scope is in the draft.
 // Previewing and comparing must leave the profile byte-exact. Applying
 // paint must not also install the scope, spend springs or award ammo.
 auto& Room=D.Showroom;
 auto MaterialIs=[](UProceduralMeshComponent* Part,int Style){
  if(!Part||!Style)return false;
  for(int I=0;I<Part->GetNumSections();++I){
   auto* Mat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I));
   if(Mat&&Mat->K2_GetScalarParameterValue(TEXT("Finish"))==float(Style))return true;
  }
  return false;
 };
 const auto Y=EKeys::Gamepad_FaceButton_Top;
 const int64 Pending=BenchRules::Set(R.Code,BenchRules::Optic,1);
 Tap(EKeys::N,34.34f);
 if(At(34.55f)){
  if(!Test(D.Active&&Room.Stage.Active&&!Room.Palette&&Room.Coat==0&&Room.Stage.Showing==R.Code&&
      !Enamel::Owned(&P,3)&&Enamel::Owned(&P,2),TEXT("docked campaign gun and finish gates")))return;
  R.Original=Bytes(&P);Image(TEXT("Campaign"));
 }
 Tap(Right,34.62f);Tap(A,34.8f);
 if(Now>=34.95f&&Now<35.46f)Axis(EKeys::Gamepad_RightX,Now<35.32f?.76f:0.f);
 if(At(35.57f)){
  if(!Test(Room.Yaw>-70&&Room.Stage.Showing==Pending&&D.Draft==Pending&&Bytes(&P)==R.Original,
      TEXT("rotate the docked gun and preview a scope")))return;
  Image(TEXT("DockTurn"));
 }
 Tap(Right,36.18f);
 if(At(36.38f)){
  if(!Test(Room.Palette&&Room.Pick==1&&Room.Coat==1&&Room.Stage.Showing==Pending&&Bytes(&P)==R.Original&&
      MaterialIs(F.DisplayGun.Get(),1)&&!MaterialIs(F.Weapon.Get(),1),
      TEXT("LT opens skins and preview preserves the profile")))return;
  Image(TEXT("Coat"));
 }
 Tap(Y,36.47f);Tap(X,36.64f);
 if(At(36.97f)){
  if(!Test(Room.Compare&&Room.Coat==0&&Room.Zoom>.9f&&Room.Stage.Showing==R.Code&&D.Draft==Pending&&Bytes(&P)==R.Original,
      TEXT("zoom and compare the installed weapon and finish")))return;
  Image(TEXT("CoatCompare"));
 }
 Tap(Y,37.06f);Tap(A,37.27f);
 if(At(37.52f)){
  const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes(&P)));
  if(!Test(Copy&&Enamel::Index(Copy,0)==1&&Enamel::Index(Copy,1)==0&&Copy->Bench.Get(0)==R.Code&&
      Room.Palette&&!Room.Compare&&Room.Coat==1&&D.Draft==Pending&&Room.Stage.Showing==Pending&&
      F.Ammo==R.Mag&&P.GunXP[0]==R.Mark&&B.Spares==67,TEXT("independent per-weapon skin round trip")))return;
  R.Original=Bytes(&P);
 }
 Tap(EKeys::Gamepad_RightThumbstick,37.62f);Click(37.8f,148,222);Click(37.98f,1120,655);
 if(At(38.17f)){
  if(!Test(Room.Pick==3&&Room.Coat==3&&Room.Zoom<.04f&&Room.Yaw==-82.f&&
       Bytes(&P)==R.Original&&Enamel::Index(&P,0)==1&&MaterialIs(F.DisplayGun.Get(),3)&&MaterialIs(F.Weapon.Get(),1),
       TEXT("locked finish previews but cannot be applied")))return;
  Image(TEXT("CoatLocked"));
 }
 Tap(LB,38.25f);Click(38.46f,1120,655);
 if(At(38.66f)&&!Test(Room.Pick==2&&Room.Coat==2&&Enamel::Index(&P,0)==2&&D.Draft==Pending,
     TEXT("owned-only shoulder navigation and click to apply")))return;
 // Synthetic pointer clicks are injected this frame. InputKey is polled
 // next frame, so start the held button before the first cursor sample.
 if(At(38.71f))Key(EKeys::LeftMouseButton,true);
 Click(38.76f,600,247);
 if(Now>38.76f&&Now<39.08f){F.Pointer.Px=600+(Now-38.76f)*420;F.Pointer.Py=247-(Now-38.76f)*210;}
 if(At(39.08f))Key(EKeys::LeftMouseButton,false);
 if(At(39.24f)){
  if(!Test(Room.Yaw>-45&&Room.Roll>0&&!Room.Dragging&&!Room.Close&&Room.Stage.Showing==Pending,
      TEXT("dragging the preview changes both angles")))return;
  Image(TEXT("CoatDrag"));
 }
 Tap(Back,39.35f);
 if(At(39.55f)&&!Test(D.Active&&!Room.Palette&&Room.Coat==2&&D.Draft==Pending&&B.Get(0)==R.Code,
    TEXT("back returns to the pending attachments")))return;
 Tap(Back,39.66f);Tap(A,39.85f);
 if(At(40.21f)){
  if(!Test(!D.Active&&!F.Menu&&!Room.Stage.Active&&!F.DisplayGun->IsVisible()&&F.Weapon->IsVisible()&&
     Enamel::Index(&P,0)==2&&MaterialIs(F.Weapon.Get(),2)&&B.Get(0)==R.Code&&F.Ammo==R.Mag&&P.GunXP[0]==R.Mark&&!F.SaveFail&&!P.SaveRevision(),
     TEXT("discard draft only, restore the newly painted in-world weapon")))return;
  Image(TEXT("CoatLive"));
 }
 if(At(40.38f)){
  Stop(true);
 }
}
#endif
