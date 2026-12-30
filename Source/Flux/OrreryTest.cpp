#include "Field.h"
#include "Campaign.h"
#include "HighcourtRules.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// -FluxTrial -FluxOrrery [-FluxShots]. Use a fixed 60 Hz for reproducible framing.
// Attacks become eligible on the specified beats. The normal sight, readiness,
// attack budget, rig, physics, HUD and damage pipelines handle their execution.
void AField::OrreryTest(float Previous)
{
#if !UE_BUILD_SHIPPING
 if(!Test||!TrialMode)return;
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Tap=[&](float T){return Previous<T&&Clock>=T;};
 auto In=[&](float First,float End){return Clock>=First&&Clock<End;};
 auto Check=[&](bool Pass,const TCHAR* What){
  if(Pass){UE_LOG(LogTemp,Display,TEXT("Orrery OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Orrery FAILED %s t=%.3f wave=%d boss=%d bots=%d phase=%d wind=%.3f airtimeZ=%.2f"),
    What,Clock,P->Wave,BossType,Bots.Num(),int32(Meridian.Phase),Bots.Num()?Bots[0].Wind:0.f,double(GetActorLocation().Z));
  }
 };
 auto Shot=[&](const TCHAR* Name){
  if(Gallery){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);}
 };
 auto Pad=[&](float At,FKey Key){
  if(Tap(At)||Tap(At+.072f)){
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
 };
 auto Axis=[&](FKey Key,float V){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,V,Clock-Previous,1,FPlatformTime::Cycles64()));
 };
 constexpr int32 Dial=DriftOrrery::Type;
 using PhaseType=FMeridian::EPhase;
 struct FProbe {
  FVector Base=FVector(800,0,0),Forward=FVector::ForwardVector;
  float StartHP=0,Early=0,Counter=0,PlayerHP=0;
  int32 Original=0;
  bool Setup=false;
 };
 static FProbe Probe;
 if(Tap(.08f)){Probe=FProbe{};Probe.Original=P->Wave;}
 // Walk the first two real Gauntlet transitions, shortening the victory screens.
 Pad(.22f,EKeys::Gamepad_FaceButton_Top);
 auto ClearPractice=[&](int Type,int Kills){
  Check(Practice&&HasBoss&&BossType==Type&&P->BossKills==Kills&&Bots.Num()==1&&Bots[0].Type==Type,TEXT("gauntlet order"));
  if(!Practice||Bots.Num()!=1)return;
  Tree=Menu=false;Left=0;BossPending=false;
  Damage(0,1.e8f);
  Check(P->BossKills==Kills+1&&Bots.IsEmpty(),TEXT("gauntlet kill advances only disposable tally"));
 };
 if(Tap(.45f))ClearPractice(25,6);
 if(Tap(.66f)||Tap(1.15f)){
  Check(Practice&&Clear&&Wait>0,TEXT("practice clear entered next wave"));
  if(Wait>0)Wait=.001f;
 }
 if(Tap(.95f))ClearPractice(26,7);
 if(Tap(1.40f)){
  Check(Practice&&HasBoss&&BossType==Dial&&P->BossKills==8&&Bots.Num()==1&&Bots[0].Type==Dial,TEXT("Orrery is third practice warden"));
  ReturnHome();
  Check(!Practice&&!Story&&P->Wave==Probe.Original,TEXT("practice exit restores synthetic campaign"));
 }
 if(Tap(1.72f)){
  // A premature upgrade to any later deck must change the pinned Tempest card.
  // Draw the base Orrery naturally on the next wave. Highcourt forms have an
  // additional attack that deliberately defers the native sweep and glint.
  constexpr int32 W=7;
  static_assert(Highcourt::HostIndex(Dial)>=0,"Orrery must be a registered Highcourt host");
  int32 Witness=0;
  for(int32 Candidate=757;Candidate<5000;++Candidate){
   const int32 Pinned=FluxRun::TempestEncounter(Candidate,W);
   if(FluxRun::Encounter(Candidate,W+1)==Dial&&Highcourt::Identity(Dial,Candidate,W+1)==INDEX_NONE&&
      FluxRun::Encounter(Candidate,W)!=Pinned&&FluxRun::DriftEncounter(Candidate,W)!=Pinned&&
      FluxRun::CarillonEncounter(Candidate,W)!=Pinned){
    Witness=Candidate;break;
   }
  }
  Check(Witness!=0,TEXT("migration witness found"));
  if(!Witness)return;
  Seed=P->CampaignSeed=Witness;P->Wave=P->CacheWave=P->StormRosterWave=W;
  P->DistrictWave=P->HighlineWave=W;P->DriftWave=0;
  Sector();
  Check(BossType==FluxRun::TempestEncounter(Seed,W)&&BossType!=FluxRun::Encounter(Seed,W)&&P->DriftWave!=W,TEXT("in-flight Tempest card survives migration"));
  P->Advance();Ready=true;Sector();
  Check(P->Wave==W+1&&HasBoss&&P->DriftWave==W+1&&BossType==Dial&&Bots.Num()==1&&Bots[0].Type==Dial,TEXT("advance deals new warden and stamps fresh sector"));
  const bool NativeOrrery=Seed==Witness&&P->CampaignSeed==Witness&&P->Wave==W+1&&P->RainfrontWave==W+1&&
   Highcourt::Identity(Dial,Seed,P->Wave)==INDEX_NONE&&Bots.Num()==1&&Bots[0].Type==Dial&&!Bots[0].Diadem.IsValid();
  Check(NativeOrrery,TEXT("fresh campaign draws the base Orrery without a Highcourt attack"));
  if(NativeOrrery){
   Probe.Setup=true;
   Left=0;Spawn=999;BossPending=false;
   for(auto& Drop:Supplies){Drop.Actor->Destroy();}
   Supplies.Reset();
   P->Owned.AddUnique(6);P->GunXP[6]=0;P->Rolls[6]=FFluxRoll{};P->Equip(6);Equip();Swap=Kick=0;
   // Find a broad real ground pad for all 11 projected clock markers. Prefer
   // the reserved deployment corridor and keep the same lighting for each take.
   const FCollisionQueryParams Params(NAME_None,false,this);
   auto Open=[&](FVector Origin,FVector Direction){
    const FVector End=Origin+Direction*1100;
    if(!Nav.Walkable(Origin)||!Nav.Walkable(End)||Nav.OnFloor(Origin).Z>1||Nav.OnFloor(End).Z>1)return false;
    if(GetWorld()->OverlapBlockingTestByChannel(Origin+FVector(0,0,212),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(FVector(740,740,200)),Params))return false;
    return !GetWorld()->SweepTestByChannel(Origin+FVector(0,0,202),End+FVector(0,0,202),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(196.f),Params);
   };
   bool Found=Open(Probe.Base,Probe.Forward);
   for(int32 I=0;!Found&&I<196;++I){
    FVector PadCenter(1200*((I%14)-7),1200*((I/14)-7),0);
    for(int32 J=0;J<4&&!Found;++J){
     const FVector Face=FRotator(0,90*J,0).Vector();
     if(Open(PadCenter,Face)){Probe.Base=PadCenter;Probe.Forward=Face;Found=true;}
    }
   }
   Check(Found,TEXT("real unobstructed combat pad"));
   SetActorLocation(Probe.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
   GetCharacterMovement()->StopMovementImmediately();
   auto& B=Bots[0];
   B.Pos=B.Prev=Probe.Base+Probe.Forward*1100;B.Turn=float((-Probe.Forward).Rotation().Yaw);
   B.Attack=50;B.Strike=0;B.Pattern=0;B.Wind=B.Stun=0;
   Anim(B,1.f/60,0);
   Check(B.Boss()&&!B.Flying()&&B.Core&&B.Orrery.Hull&&B.Orrery.Dial[2]&&B.Orrery.Lance[0]&&B.Orrery.Lance[1],TEXT("articulated eye and twin mounted launchers"));
   Check(DriftOrrery::Sample(B,3).Critical&&DriftOrrery::Sample(B,3).Center.Equals(DriftOrrery::Eye(B),.1)&&
     FVector::Dist(DriftOrrery::Satellite(B,0),DriftOrrery::Satellite(B,1))>170,TEXT("critical target tracks real pupil and orbit sockets"));
   Probe.StartHP=B.HP;Probe.PlayerHP=HP;
  }
 }
 if(Tap(17.35f)){
  UE_LOG(LogTemp,Display,TEXT("Orrery complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);return;
 }
 if(!Probe.Setup||Clock<1.72f)return;
 if(Bots.Num()!=1||Bots[0].Type!=Dial){
  Check(false,TEXT("solo battle fixture survived"));Probe.Setup=false;return;
 }
 auto& B=Bots[0];
 auto Arm=[&](int32 Card){
  Check(B.Wind<=0&&B.Stun<=0&&Meridian.Phase==PhaseType::Rest,TEXT("prior sequence resolved"));
  B.Pos=B.Prev=Probe.Base+Probe.Forward*1100;
  B.Attack=B.Strike=B.Readiness=0;B.Pattern=Card;
  ToastTime=0;Anim(B,1.f/60,0);
 };
 auto Watch=[&](FVector Point){PC->SetControlRotation((Point-Eye->GetComponentLocation()).Rotation());};
 const FVector Side=FVector::CrossProduct(FVector::UpVector,Probe.Forward);
 if(Clock<2.62f)Watch(B.At(117)-Side*155);
 else if(In(4.65f,9.78f))Watch(B.Pos+FVector(0,0,81));
 else if(In(11.32f,12.04f))Watch(Probe.Base+Probe.Forward*133+FVector(0,0,28));
 else Watch(DriftOrrery::Eye(B));
 if(Tap(2.25f)){Shot(TEXT("OrreryApproach"));}
 if(Tap(2.59f))Arm(0);
 if(Tap(2.86f)){
  Check(B.Readiness<=0&&B.Wind>0&&FMath::Abs(B.WindMax-1.32f)<.001f&&Meridian.Phase==PhaseType::Ranging&&Meridian.Pilot.Get()==B.Actor,TEXT("automatic sight and readiness wind starts"));
 }
 if(Tap(3.30f)){Shot(TEXT("OrreryCrossfire"));}
 if(Tap(4.09f)){
  int Port=0,Starboard=0;
  for(const auto& V:Bolts){
   // Bolt sockets recoil after emission. Recover the launch point from velocity
   // and age, allowing for the new post-fire angle of the animated lance.
   const FVector Start=V.Pos-V.Velocity*(5.f-V.Life);
   if(FVector::Dist(Start,DriftOrrery::Muzzle(B,-1))<130)++Port;
   if(FVector::Dist(Start,DriftOrrery::Muzzle(B,1))<130)++Starboard;
  }
  Check(B.Pattern==1&&Bolts.Num()==8&&Port==4&&Starboard==4,TEXT("crossfire emitted four bolts per real lance"));
 }
 if(Tap(4.32f)){Shot(TEXT("OrreryFan"));}
 if(Tap(4.62f)){ResetFX();Arm(1);}
 if(Tap(5.23f)){
  Check(B.Wind>0&&B.Pattern==1&&Meridian.Bearing==-1&&Meridian.Origin.Z<60&&HuntLines.Num()>8,TEXT("visible low sweep fan and directional lead"));
  Shot(TEXT("OrreryTell"));
 }
 // Face button A goes through the real CharacterMovement jump, no teleport or
 // synthetic upward velocity. Sweep crosses the initial bearing 465 ms after fire.
 Pad(6.04f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(6.34f)){
  Check(Meridian.Sweeping(B)&&GetCharacterMovement()->IsFalling()&&GetActorLocation().Z>166,TEXT("physical controller jump above active sweep"));
  Shot(TEXT("OrreryHorizon"));
 }
 if(Tap(7.22f)){
  Check(Meridian.Dodged==1&&Meridian.Caught==0&&HP==Probe.PlayerHP&&GetCharacterMovement()->IsMovingOnGround(),TEXT("jump clears beam and lands on arena floor"));
  Arm(4);
 }
 if(Tap(8.81f)){Check(Meridian.Sweeping(B)&&Meridian.Bearing==1,TEXT("reverse sweep after second rotation"));}
 if(Tap(9.66f)){
  Check(Meridian.Caught==1&&Meridian.Dodged==1&&HP<Probe.PlayerHP&&Meridian.Phase==PhaseType::Rest,TEXT("grounded control takes one beam hit"));
 }
 if(Tap(9.90f))Arm(2);
 if(Tap(11.36f)){
  int Center=0,Inner=0,Outer=0;
  for(const auto& Z:Zones){
   const double Dist=FVector::Dist2D(Z.Pos,B.Lock);
   if(!Z.Ring||Z.Life<=0)continue;
   if(Dist<1&&Z.Radius==191)++Center;
   if(FMath::Abs(Dist-348)<1&&Z.Radius==146)++Inner;
   if(FMath::Abs(Dist-692)<1&&Z.Radius==183)++Outer;
  }
  Check(Center==1&&Inner==6&&Outer==4,TEXT("two registered clock pulses with escape gaps"));
  SetActorLocation(Probe.Base-Probe.Forward*615+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
 }
 Pad(11.40f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(11.82f)){Shot(TEXT("OrreryOrbit"));}
 if(Tap(12.08f)){
  ResetFX();GetCharacterMovement()->StopMovementImmediately();
  SetActorLocation(Probe.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
 }
 if(Tap(12.26f))Arm(0);
 Axis(EKeys::Gamepad_LeftTriggerAxis,In(12.12f,14.92f)?1.f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,(In(12.55f,12.64f)||In(13.39f,13.48f)||In(14.05f,14.14f))?1.f:0.f);
 if(Tap(12.80f)){
  Probe.Early=Probe.StartHP-B.HP;
  Check(Probe.Early>1.5f*P->Damage()&&B.Wind>.39f&&B.Exposure<=0&&Meridian.Collapses==0,TEXT("ordinary early eye crit leaves tell running"));
 }
 if(Tap(13.27f)){
  Check(FMeridian::Glint(B)&&B.Wind>0&&HuntLines.Num()>=4,TEXT("glint window and eye brackets"));
  Shot(TEXT("OrreryGlint"));
 }
 if(Tap(13.57f)){
  Probe.Counter=Probe.StartHP-B.HP-Probe.Early;
  Check(Meridian.Collapses==1&&B.Wind<=0&&B.Exposure>1.95f&&B.Stun>.8f&&B.Pattern==1&&Meridian.Phase==PhaseType::Rest&&Bolts.IsEmpty(),TEXT("timed eye shot interrupts and consumes one card"));
  Check(FMath::Abs(Probe.Counter-1.38f*Probe.Early)<.02f*Probe.Early,TEXT("interrupting round already receives 38 percent opening"));
  Shot(TEXT("OrreryBroken"));
 }
 if(Tap(14.27f)){
  const float Again=Probe.StartHP-B.HP-Probe.Early-Probe.Counter;
  Check(FMath::Abs(Again-Probe.Counter)<.02f*Probe.Early&&Meridian.Collapses==1&&B.Exposure>0,TEXT("ordinary follow-up benefits without a second interrupt"));
 }
 Pad(14.66f,EKeys::Gamepad_LeftShoulder);
 if(Tap(14.89f)){
  Check(Magic.Casts[0]==1&&Magic.DamageDone[0]>0&&Magic.Cooldown[0]>0,TEXT("controller casts lightning on articulated boss"));
 }
 if(Tap(15.95f)){
  Check(B.Exposure<=0&&B.Stun<=0&&Meridian.Collapses==1,TEXT("exposure expires independently of cast"));
  // Place a temporary blocker at half distance. Test all samples with the
  // same collision channels used by the active beam and its HUD drawing.
  B.Lock=GetActorLocation();B.Pattern=1;B.Wind=0;
  Meridian.Wind(*this,B);Meridian.Fire(*this,B);
  auto* Cover=NewObject<UBoxComponent>(GetWorld()->GetWorldSettings());
  Cover->SetBoxExtent(FVector(105,105,150));Cover->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Cover->SetCollisionResponseToAllChannels(ECR_Ignore);Cover->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Cover->SetWorldLocation((Meridian.Origin+B.Lock)*.5);Cover->RegisterComponent();
  const auto Span=FVector::Dist(Meridian.Origin,Meridian.Edge(*this,0));
  const float BeforeHP=HP;
  for(int32 I=0;I<20;++I)Meridian.Update(*this,.05f);
  Check(Span<650&&Meridian.Dodged==2&&Meridian.Caught==1&&HP==BeforeHP,TEXT("solid cover clips visible and damaging horizon at 20 Hz"));
  Cover->DestroyComponent();
  B.Attack=50;B.Strike=50;
 }
 if(Tap(16.26f)){
  B.Pattern=1;B.Lock=GetActorLocation();Meridian.Wind(*this,B);Meridian.Fire(*this,B);
  B.Stun=.1f;Meridian.Update(*this,.016f);
  Check(!Meridian.Pilot.IsValid()&&Meridian.Phase==PhaseType::Rest&&Meridian.Remaining==0,TEXT("stun cancels an active sweep"));
  B.Stun=0;B.Attack=50;B.Pattern=2;B.Lock=GetActorLocation();
  if(B.HP>B.Max*.49f)Damage(0,B.HP-B.Max*.49f);
  Check(B.Enraged,TEXT("half health transitions to enrage"));
  // A still-active Pact can share the same floor. It is not a clock ring.
  const int32 Existing=Zones.Num();
  bool PriorIntact=true;
  for(const auto& Z:Zones)PriorIntact&=Z.PactId>0&&BossPact.Live(Z.PactId);
  Meridian.Wind(*this,B);Meridian.Fire(*this,B);
  int32 Center=0,Inner=0,Outer=0;
  for(int32 J=Existing;J<Zones.Num();++J){
   const auto& Z=Zones[J];
   if(!Z.Ring||Z.PactId||Z.Life<=0)continue;
   const double Radius=FVector::Dist2D(Z.Pos,B.Lock);
   if(Radius<1&&Z.Radius==191)++Center;
   if(FMath::Abs(Radius-348)<1&&Z.Radius==146)++Inner;
   if(FMath::Abs(Radius-692)<1&&Z.Radius==183)++Outer;
  }
  UE_LOG(LogTemp,Display,TEXT("Orrery orbit prior=%d total=%d center=%d inner=%d outer=%d active=%d"),
   Existing,Zones.Num(),Center,Inner,Outer,int32(PriorIntact));
  Check(PriorIntact&&Zones.Num()==Existing+13&&Center==1&&Inner==6&&Outer==6,TEXT("enraged orbit adds two outer zones"));
  ResetFX();
  B.WindMax=1.32f;B.Wind=.39f;B.Stun=.13f;
  Meridian.Wind(*this,B);
  Check(!FMeridian::Glint(B),TEXT("stun suspends the counter window"));
 }
 if(Tap(16.34f)){
  Check(Meridian.Phase==PhaseType::Ranging&&FMath::Abs(B.Wind-.39f)<.001f,TEXT("stun during ranging preserves remaining wind"));
 }
 if(Tap(16.53f)){
  Check(FMeridian::Glint(B)&&B.Wind<.39f,TEXT("counter window resumes on recovery"));
 }
 if(Tap(16.69f)){
  Probe.Setup=false;
  B.Pattern=1;B.Wind=0;B.Lock=GetActorLocation();Meridian.Wind(*this,B);Meridian.Fire(*this,B);
  const int32 Kills=P->BossKills;
  Damage(0,B.HP+100.f);
  Check(Bots.IsEmpty()&&!Meridian.Pilot.IsValid()&&Meridian.Phase==PhaseType::Rest&&P->BossKills==Kills+1&&P->LastRewardedBossWave==P->Wave,TEXT("death releases pilot and grants one warden reward"));
  Check(!Wrecks.IsEmpty(),TEXT("rig remains available for wreck animation"));
 }
#endif
}
