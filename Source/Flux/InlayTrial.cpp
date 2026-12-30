#include "Inlay.h"
#include "Field.h"
#include "CrewRules.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
// This test runs only on the disposable test profile. Each combat fixture
// freezes positions in the same clear lane. Real input supplies the dashes,
// reloads and shots. No direct call to an inlay effect or enemy damage.
void FluxInlayTrial(AField& F,float Previous)
{
 using namespace Filigree;
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Shots=0,First=0,Plate=-1,Lining=0;
  int PairLocks=0,Returned=0,FullLocks=0,PairHits=0,FullHits=0;
  float PairHeat=0,FullHeat=0,Yaw=0,Fov=0;
  bool Done=false;
 };
 static FRun Run;
 if(Previous<=0||Run.Owner.Get()!=&F){Run=FRun{};Run.Owner=&F;Run.Profile=F.P.Get();}
 if(Run.Done)return;
 const float T=F.Clock;
 auto End=[&](bool OK){
  Run.Done=true;F.Rejoin.Sim={};
  if(OK&&!F.TrialFail){
   UE_LOG(LogTemp,Display,TEXT("FiligreeTrial complete PASS checks=%d shots=%d locks=%d/%d ammo=%d cinders=%d/%d raw=%.1f/%.1f"),
    Run.Checks,Run.Shots,Run.PairLocks,Run.FullLocks,Run.Returned,Run.PairHits,Run.FullHits,Run.PairHeat,Run.FullHeat);
  }else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("FiligreeTrial complete FAIL t=%.2f checks=%d shots=%d"),T,Run.Checks,Run.Shots);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||F.P.Get()!=Run.Profile.Get()||F.Story||
    F.Practice||F.Proof.Active||T>32||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxFiligree"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;auto& A=F.Inlay;
 auto At=[&](float Time){return Previous<Time&&Time<=T;};
 auto During=[&](float Start,float Finish){return T>=Start&&T<Finish;};
 auto Check=[&](bool OK,const TCHAR* Label){
  ++Run.Checks;
  if(OK){
   UE_LOG(LogTemp,Display,TEXT("FiligreeTrial OK %s"),Label);
  }else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("FiligreeTrial FAIL %s t=%.2f sector=%d armor=%d atelier=%d view=%d id=%d kit=%d expected=%d aim=%.2f shots=%d ready=%.2f crew=%d reel=%d lt=%.2f"),
    Label,T,P.Wave,int(F.Ward.Active),int(A.Active),int(A.Viewer.Viewing),A.Cursor.AtId,Kit(P),A.Beat.Code,F.Aim,F.Ammo,A.Beat.Still,
    int(F.HeroPage),int(F.Reel.Active),PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis));
  }
 };
 auto Snap=[&](const TCHAR* Tag){
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("overlapping captures"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   FString::Printf(TEXT("Filigree%s.png"),Tag),false,false);++Run.Shots;
 };
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Time,FKey Button,float Held=.076f){
  if(At(Time)||At(Time+Held))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Button,
    At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Button,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Button,Value,T-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Begin=[&](int Sector,int FirstFit){
  F.Menu=false;F.Ready=true;P.JourneyId=1;P.Wave=Sector;P.TrekPaid=(Sector-1)/4;
  P.TrekHall=P.TrekPaid+1;P.TrekLane=2;P.TrekGun=0;P.TrekSeals=0;
  P.CampaignSeed=F.Seed=757;P.CacheWave=0;P.Level=60;P.Hero=0;P.Spec=0;P.Equipped=0;
  Repair(P,Crew::Count);P.InlayFits[0]=FirstFit;
  F.Sector();F.Spawn=120;
  Check(!F.Trek.Pending&&F.Ready&&!F.Menu&&F.Bots.Num()==1&&Kit(P)==FirstFit,TEXT("signed sector with fixed starting loadout"));
 };
 auto Fill=[](int First,int Other,int PiecesWorn){
  int Fit=0;
  for(int I=0;I<PiecesWorn;I++)Fit=Put(Fit,I,(I<2?First:Other)*4+I);
  return Fit;
 };
 auto Place=[&](bool Head){
  // Freeze only the spatial fixture. Attack clocks, reload, magazine
  // accounting, trigger fences and cooldowns continue in AField.
  F.GetCharacterMovement()->StopMovementImmediately();
  F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  static const FVector Spots[]={{630,0,0},{750,153,0},{683,-158,0},{865,-60,0}};
  for(int I=0;I<F.Bots.Num()&&I<4;++I){
   auto& B=F.Bots[I];
   B.Pos=B.Prev=F.Nav.OnFloor(Spots[I]);B.Attack=120;B.Wind=B.Dash=0;
   F.Anim(B,1.f/60.f,0);
  }
  if(!F.Bots.IsEmpty()){
   const FVector AimPoint=F.Bots[0].At(Head?174:105);
   PC->SetControlRotation((AimPoint-F.Eye->GetComponentLocation()).Rotation());
  }
 };
 auto Line=[&](){
  for(int I=1;I<4;++I)F.AddBot(0);
  Check(F.Bots.Num()==4,TEXT("four stationary ordinary enemies"));
  for(auto& B:F.Bots){B.HP=B.Max=99999;B.Stun=0;}
  F.Ammo=10;F.Mags.Add(0,F.Ammo);F.HeroCD=20;F.DashCD=0;F.Aim=0;F.Fire=0;
 };
 if(At(.10f)){
  Begin(1,0);Run.Plate=P.Plate;Run.Lining=P.Lining;
  Run.First=Next(P.InlayBag,-1,P.CampaignSeed);
 }
 F.Spawn=120;
 for(auto& B:F.Bots)B.Attack=120;
 // LT alone in Crew now plays the operator reel. Squeeze on the same
 // sample as L3 so Armor inherits a held trigger on its first input frame.
 constexpr float Rack=.60f;
 const bool Zoom=During(Rack,1.05f)||During(1.28f,1.45f)||During(13.28f,13.46f)||
   During(10.48f,12.05f)||During(15.44f,17.11f)||During(26.96f,28.16f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,Zoom?.95f:0.f);
 Axis(EKeys::Gamepad_RightX,During(2.13f,2.64f)||During(2.85f,3.52f)?.76f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,During(5.06f,5.34f)||During(11.66f,11.94f)||During(16.66f,16.94f)||During(24.64f,25.11f)?.93f:0.f);
 // Controller on an empty collection. A carried trigger cannot enter.
 Key(.29f,EKeys::Gamepad_DPad_Left);Key(Rack,EKeys::Gamepad_LeftThumbstick);
 if(At(.48f))Check(F.Menu&&F.HeroPage&&!F.Ward.Active&&!F.Reel.Active,TEXT("Crew opens before armor"));
 if(At(.88f)){
  Check(F.Ward.Active&&!A.Active&&F.HeroPage&&!P.InlayBag&&!F.Reel.Active&&
    PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.8f,TEXT("held LT stays on armor"));
  Snap(TEXT("Entry"));
 }
 if(At(1.18f))Check(F.Ward.Active&&!A.Active&&A.Entry.Ready,TEXT("neutral LT rearms the Atelier"));
 if(At(1.57f))Check(F.Ward.Active&&A.Active&&!F.Reel.Active,TEXT("a fresh LT enters the Atelier"));
 Key(1.68f,EKeys::Gamepad_FaceButton_Left);
 Key(1.94f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.08f)){
  Check(A.Active&&P.InlayPin==Run.First&&!Kit(P)&&!P.InlayBag,TEXT("pinning is free and locked gear cannot be worn"));
  Run.Fov=F.Eye->FieldOfView;Snap(TEXT("Find"));
 }
 Key(2.31f,EKeys::Gamepad_RightThumbstick);
 if(At(2.57f)){
  Check(A.Viewer.Viewing&&A.Viewer.Id==Run.First&&A.Viewer.Piece.IsValid()&&
   A.Viewer.Piece->GetNumSections()>0&&A.Viewer.Piece->IsVisible()&&
   FMath::IsNearlyEqual(A.Viewer.Yaw,-21.f)&&!A.Viewer.Turned,TEXT("locked 3D model ignores a held stick"));
 }
 if(At(3.33f)){
  Check(A.Viewer.Turned&&A.Viewer.Yaw>-5&&F.Weapon->bHiddenInGame&&F.Bench->Intensity>0,TEXT("fresh stick rotates the model"));
  Snap(TEXT("Study"));
 }
 const FKey Back=EKeys::Gamepad_FaceButton_Right;
 Key(3.72f,Back);
 if(At(3.91f)){
  Check(!A.Viewer.Viewing&&A.Active&&A.Viewer.Piece.IsValid()&&!A.Viewer.Piece->IsVisible()&&
    FMath::IsNearlyEqual(Run.Fov,F.Eye->FieldOfView)&&P.Plate==Run.Plate&&P.Lining==Run.Lining,TEXT("viewer restores the camera and leaves plate intact"));
 }
 Key(3.97f,Back);Key(4.19f,Back);Key(4.41f,Back);Key(4.63f,Back);
 if(At(4.88f)){
  Check(!F.Menu&&!A.Active&&!F.Ward.Active&&F.Bots.Num()==1&&F.Ammo==P.Magazine(),TEXT("return through Crew without firing"));
  F.Left=0;F.BossPending=false;
  if(F.Bots.Num())F.Bots[0].HP=1;
 }
 if(During(4.87f,5.40f)&&!F.Clear)Place(false);
 if(At(5.79f)){
  const int Before=P.InlayBag;const int Again=A.Settle(F);
  Check(F.Clear&&P.Wave==2&&P.InlayBag==Bit(Run.First)&&P.InlayPin==Run.First+1&&
    !A.Reward.IsEmpty()&&Before==P.InlayBag&&Again==INDEX_NONE,TEXT("controller shot clears room one and the pin pays exactly once"));
  Snap(TEXT("Reward"));
 }
 // Keyboard route from the same profile at a full collection checkpoint.
 // Three live pieces are already worn. Navigation must never also equip.
 if(At(6.31f))Begin(33,Fill(Quay,Gale,3));
 Key(6.55f,EKeys::J);Key(6.78f,EKeys::O);Key(7.01f,EKeys::L);
 Key(7.24f,EKeys::Left);Key(7.24f,EKeys::Enter);
 Key(7.47f,EKeys::Up);
 if(At(7.63f))Check(A.Active&&A.Cursor.AtId==23&&Kit(P)==Fill(Quay,Gale,3),TEXT("keyboard preview, navigation has priority"));
 Key(7.69f,EKeys::Enter);
 if(At(7.84f))Check(Tier(Kit(P),Gale)==2&&Tier(Kit(P),Quay)==2,TEXT("equip with Enter"));
 Key(7.91f,EKeys::C);
 if(At(8.06f))Check(Kit(P)==Fill(Quay,Gale,3),TEXT("undo with C"));
 Key(8.14f,EKeys::C);
 if(At(8.30f)){Check(Kit(P)==Fill(Quay,Gale,4),TEXT("redo restores the same two pairs"));Snap(TEXT("Pairs"));}
 Key(8.45f,EKeys::I);
 Key(8.72f,EKeys::Right,.29f);
 if(At(9.13f)){
  Check(A.Viewer.Viewing&&A.Viewer.Id==23&&A.Viewer.Turned&&A.Viewer.Yaw>-10,TEXT("keyboard study of fitted greave"));
  Snap(TEXT("Greave"));
 }
 Key(9.29f,EKeys::Escape);Key(9.52f,EKeys::Escape);Key(9.75f,EKeys::Escape);
 Key(9.98f,EKeys::Escape);Key(10.21f,EKeys::Escape);
 if(At(10.40f)){Check(!F.Menu&&!F.Ward.Active&&!A.Active,TEXT("keyboard backs out of all layers"));Line();}
 if(During(10.4f,12.3f))Place(false);
 Key(10.77f,EKeys::LeftControl);
 if(At(12.17f)){
  Run.PairLocks=A.Trace.Locked;Run.Returned=A.Trace.Rounds;
  Check(A.Trace.Fired[Quay]==1&&A.Trace.Fired[Gale]==1&&Run.PairLocks==1&&Run.Returned==WindRounds(P.Magazine()),
   TEXT("aimed shot after keyboard dash staggers one and returns ammo once"));
 }
 if(At(12.54f))Begin(33,Fill(Quay,Quay,3));
 Key(12.77f,EKeys::Gamepad_DPad_Left);Key(13.01f,EKeys::Gamepad_LeftThumbstick);
 Key(13.67f,EKeys::Gamepad_DPad_Left);Key(13.93f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(14.19f)){
  Check(A.Active&&Tier(Kit(P),Quay)==4&&!Tier(Kit(P),Gale),TEXT("controller equips a fourth piece instead"));
  Snap(TEXT("Full"));
 }
 Key(14.36f,Back);Key(14.59f,Back);Key(14.82f,Back);Key(15.05f,Back);
 if(At(15.30f)){Check(!F.Menu&&P.Plate==Run.Plate&&P.Lining==Run.Lining,TEXT("other gear remains unchanged"));Line();}
 if(During(15.30f,17.3f))Place(false);
 Key(15.79f,Back);
 if(At(16.83f))Snap(TEXT("Lock"));
 if(At(17.15f)){
  Run.FullLocks=A.Trace.Locked;
  Check(A.Trace.Fired[Quay]==1&&A.Trace.Fired[Gale]==0&&Run.FullLocks==4&&A.Trace.Rounds==0,TEXT("same formation, full Quay holds four, no free rounds"));
 }
 // The second A/B uses the same fresh magazine state for both volleys.
 // The test harness ignores hardware mouse polling. Exercise its existing
 // Rejoin mouse seam for one run, then the unmodified gamepad axis.
 for(int Round=0;Round<2;Round++){
  const float Start=17.55f+Round*4.5f;
  if(At(Start)){Begin(33,Fill(Kiln,Round?Kiln:Choir,4));Line();}
  if(During(Start,Start+4.38f))Place(true);
  Key(Start+.25f,Round?EKeys::Gamepad_FaceButton_Left:EKeys::R);
  if(At(Start+.86f))Check(F.Reload>0&&A.Beat.Forge<=0,TEXT("pressing reload alone gives no burn"));
  if(At(Start+2.37f))Check(F.Reload<=0&&A.Beat.Forge>0&&F.Ammo==P.Magazine(),TEXT("completed half reload primes the next landed shot"));
  if(!Round&&During(Start+2.40f,Start+3.70f)){
   F.Rejoin.Sim.Enabled=true;F.Rejoin.Sim.Focus=true;
   F.Rejoin.Sim.Click=During(Start+2.59f,Start+3.06f);
  }
  if(!Round&&At(Start+3.78f))F.Rejoin.Sim={};
  if(Round&&At(Start+2.92f))Snap(TEXT("Ignition"));
  if(At(Start+4.05f)){
   Check(A.Trace.Fired[Kiln]==1&&A.Trace.Pulses==2,TEXT("one fire cycle despite multiple trigger contacts"));
   if(!Round){
    Run.PairHits=A.Trace.Hits;Run.PairHeat=A.Trace.Heat;
    Check(Run.PairHits==2&&A.Trace.Fired[Choir]==1,TEXT("keyboard reload and mouse volley trigger Kiln plus Choir"));
   }else{
    Run.FullHits=A.Trace.Hits;Run.FullHeat=A.Trace.Heat;
    Check(Run.FullHits==8&&A.Trace.Fired[Choir]==0&&FMath::IsNearlyEqual(Run.FullHeat,4*Run.PairHeat),
     TEXT("gamepad reload and full Kiln field hit four foes per pulse"));
   }
  }
 }
 if(At(26.66f)){
  Begin(33,Fill(Loom,Reef,4));
  F.Magic.Mana=F.Magic.MaxMana;P.EquipSpell(0,0);P.EquipSpell(1,1);
  for(auto& B:F.Bots){B.HP=B.Max=99999;B.Attack=120;}
 }
 if(During(26.66f,28.30f))Place(false);
 Key(27.23f,EKeys::Gamepad_LeftShoulder);Key(27.88f,EKeys::Gamepad_RightShoulder);
 if(At(28.54f)){
  Check(F.Magic.Casts[0]>0&&F.Magic.Casts[1]>0&&A.Trace.Fired[Loom]==1&&A.Beat.Delay[Loom]>5,
   TEXT("controller spell chord pays for two different casts and earns one mana return"));
  Check(P.InlayBag==Full&&P.Plate==Run.Plate&&P.Lining==Run.Lining,TEXT("all earned pieces persist through retries"));
  End(!F.TrialFail);
 }
}
#endif
