#include "Field.h"
#include "Campaign.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// Offscreen controls and encounter checks use the disposable -FluxTrial profile.
void AField::TempestTest(float Previous){
#if !UE_BUILD_SHIPPING
 auto* PC=CastChecked<APlayerController>(Controller);
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Tap=[&](float When){return Previous<When&&Clock>=When;};
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Tempest FAILED %s at %.2f"),What,Clock);}
  else UE_LOG(LogTemp,Display,TEXT("Tempest OK %s"),What);
 };
 auto Shot=[&](const TCHAR* Name){
  if(Gallery)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Button=[&](float At,FKey Key){
  if(Tap(At)||Tap(At+.07f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Key,float Value){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto ResetFight=[&](){
  for(auto& E:Bots){StormWarden::Silence(E);E.Actor->Destroy();}
  Bots.Reset();Left=3;Spawn=999;BossPending=false;ResetFX();
 };
 auto Place=[&](int Model,float Dist){
  ResetFight();AddBot(Model);
  auto& E=Bots.Last();
  E.Pos=E.Prev=FVector(Dist,0,0);E.Variant=0;E.Attack=.28f;E.HP=E.Max=50000;
  E.Actor->SetActorLocation(E.At(85));
  bool Mesh=true;
  for(auto* Part:E.Limb){
   auto* Body=::Cast<UProceduralMeshComponent>(Part);
   Mesh&=Body&&Body->GetNumSections()>0;
  }
  Check(Mesh&&E.Core&&E.Boss(),TEXT("articulated warden loaded"));
  PC->SetControlRotation((E.At(97)-Eye->GetComponentLocation()).Rotation());
 };
 auto SetupGun=[&](){
  P->Equip(0);P->Rolls.SetNum(P->GunCount());
  auto& R=P->Rolls[0];R.Quality=4;R.Primary=1;R.Secondary=3;R.FirstValue=12;R.SecondValue=15;
  R.LearnedTraits=0;R.ActiveTrait=INDEX_NONE;
  Equip();Swap=0;FillMag();
 };
 Ready=true;Spawn=999;BossPending=false;HP=P->MaxHP();
 Axis(EKeys::Gamepad_RightTriggerAxis,(Clock>=.38f&&Clock<.50f)||(Clock>2.35f&&Clock<2.49f)?1.f:0.f);
 Axis(EKeys::Gamepad_LeftY,0);
 Axis(EKeys::Gamepad_LeftX,Clock>6.07f&&Clock<6.72f?1.f:0.f);
 if(Tap(.1f)){
  P->Level=300;SetupGun();
  Check(ChallengeTier==0&&P->TempestDraft().ActiveWave==1,TEXT("standard on new campaign"));
 }
 Button(.2f,EKeys::Gamepad_Special_Right);
 // A simultaneous specialization press must not leak past the modal transition.
 if(Tap(.31f))TrialGate=P->Spec;
 Button(.38f,EKeys::Gamepad_FaceButton_Top);
 Button(.60f,EKeys::Gamepad_DPad_Up);
 if(Tap(.75f)){
  Check(P->Spec==TrialGate,TEXT("opening Workshop consumes simultaneous specialization press"));
  Check(Workshop.Active&&Menu&&!Workshop.Research&&Workshop.Tier==5&&Workshop.GunId==0,TEXT("controller opens workshop and wraps tiers"));
  Shot(TEXT("TempestSchedule"));
 }
 Button(.82f,EKeys::Gamepad_FaceButton_Bottom);
 Button(1.02f,EKeys::Gamepad_FaceButton_Right);
 Button(1.21f,EKeys::Gamepad_Special_Right);
 if(Tap(1.4f)){
  Check(!Menu&&P->TempestDraft().SelectedTier==5&&ChallengeTier==0,TEXT("scheduling does not multiply live opponents"));
  P->Advance();P->CloseTempest(false);Sector();Spawn=999;
  Check(ChallengeTier==5&&P->Wave==2,TEXT("next sector applies challenge"));
  ResetFight();HasBoss=false;AddBot(5);auto& E=Bots[0];
  Check(FMath::IsNearlyEqual(E.Max,1060.f*1.088f*.48f*1.34f*10,.1f),TEXT("tier 5 district health"));
  HP=P->MaxHP();SinceHit=1;Shield=0;
  const float BeforeHit=HP;TakeHit(10);
  Check(FMath::IsNearlyEqual(BeforeHit-HP,10.f*P->Skills().Incoming*1.082f*1.35f,.02f),TEXT("incoming scaling before absorption"));
  Check(P->GrantRouteReward(false)&&!P->GrantRouteReward(false),TEXT("single route credit"));
  Left=0;BossPending=false;Damage(0,100000);
 }
 if(Tap(1.79f)){
  Check(Clear&&P->Wave==3&&FinalBounty==11&&P->TempestDraft().Sparks>=13,TEXT("clear pays challenge after sector roll"));
  Shot(TEXT("TempestBounty"));
 }
 if(Tap(2.01f)){
  Sector();Spawn=999;SetupGun();
  Check(ChallengeTier==5,TEXT("tier carries over"));
  ResetFight();AddBot(0);Bots[0].HP=Bots[0].Max*.64f;Bots[0].Attack=7;
  TrialStep=P->TempestDraft().Sparks;
 }
 Button(2.16f,EKeys::Gamepad_Special_Right);
 Button(2.62f,EKeys::Gamepad_DPad_Down);
 Button(2.78f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(2.91f)){
  Check(Workshop.Active&&Workshop.Confirm&&ChallengeTier==5,TEXT("lowering tier needs confirmation"));Shot(TEXT("TempestLower"));
 }
 Button(3.04f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(3.15f)){
  Check(!ChallengeTier&&P->TempestDraft().Suspended&&FMath::IsNearlyEqual(Bots[0].HP/Bots[0].Max,.64f,.001f)&&
   FMath::IsNearlyEqual(Bots[0].Max,80.f*1.176f,.01f),TEXT("downshift preserves remaining health and forfeits bounty"));
 }
 Button(3.2f,EKeys::Gamepad_DPad_Right);
 Button(3.36f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(3.48f)){
  Check(Workshop.Confirm&&Workshop.Research&&P->TempestDraft().Sparks==TrialStep,TEXT("research cost preview"));Shot(TEXT("TempestResearch"));
  TrialGate=Ammo;
 }
 Button(3.65f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(3.82f)){
  Check(P->TempestDraft().Sparks==TrialStep-12&&P->Roll(0).EffectiveSecondary()==0&&P->Roll(0).Secondary==3&&Ammo<=TrialGate,TEXT("one funded trait and safe capacity"));
  Shot(TEXT("TempestWorkshop"));
 }
 Button(3.97f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(4.09f))Check(P->Roll(0).EffectiveSecondary()==3&&P->TempestDraft().Sparks==TrialStep-12,TEXT("restore natural secondary"));
 Button(4.17f,EKeys::Gamepad_FaceButton_Bottom);
 Button(4.36f,EKeys::Gamepad_FaceButton_Right);
 Button(4.55f,EKeys::Gamepad_Special_Right);
 if(Tap(4.71f)){
  Check(!Menu&&!Workshop.Active&&P->Roll(0).EffectiveSecondary()==0&&P->TempestDraft().Sparks==TrialStep-12,TEXT("learned alternate reequips free"));
  P->Wave=8;Sector();Spawn=999;Place(25,1370);
 }
 if(Tap(5.76f)){
  Check(Bots.Num()&&Bots[0].Wind>0&&Bots[0].Pattern==0,TEXT("carapace commits ram to a lane"));
  if(Bots.Num()){
   auto& Ram=Bots[0];
   const FVector Facing=FRotator(0,Ram.Turn,0).Vector();
   bool Used=false;
   Check(StormWarden::Impact(*this,Ram,false,Used,-Facing)<.7f&&StormWarden::Impact(*this,Ram,false,Used,Facing)==1,
    TEXT("inbound shell bearing decides armor even after shooter moves"));
  }
  Shot(TEXT("TempestCarapace"));
 }
 if(Tap(6.49f)){
  Check(Bots.Num()&&Bots[0].Dash>0&&FMath::Abs(Bots[0].Wheel)>1,TEXT("axle follows actual dash distance"));Shot(TEXT("TempestRam"));
 }
 if(Tap(7.23f)&&Bots.Num()){
  auto& E=Bots[0];
  Check(E.Exposure>0&&E.Panel>.6f&&E.Dash<=0&&FMath::Abs(GetActorLocation().Y)>150,TEXT("lateral movement beats actual ram"));
  const float BeforeHealth=E.HP;
  bool Spent=false;Check(StormWarden::Impact(*this,E,false,Spent)>1.39f&&BeforeHealth==E.HP,TEXT("open shell rewards gunfire"));
  SetActorLocation(E.Pos+FVector(-980,30,98),false,nullptr,ETeleportType::TeleportPhysics);
  GetCharacterMovement()->StopMovementImmediately();
  PC->SetControlRotation((E.At(111)-Eye->GetComponentLocation()).Rotation());
 }
 if(Tap(7.88f)&&Bots.Num()){
  PC->SetControlRotation((Bots[0].At(111)-Eye->GetComponentLocation()).Rotation());
  Shot(TEXT("TempestCore"));
 }
 if(Tap(8.04f)&&Bots.Num()){
  auto& E=Bots[0];E.Lock=GetActorLocation();E.Pattern=1;E.Enraged=false;
  const int BeforeCount=Zones.Num();EnemyAttack(E);
  Check(Zones.Num()==BeforeCount+6,TEXT("carapace leaves a line through both salvos"));
  PC->SetControlRotation(FRotator(-24,0,0));
 }
 if(Tap(8.41f))Shot(TEXT("TempestCrosscut"));
 if(Tap(8.56f)&&Bots.Num()){
  ResetFX();
  auto& E=Bots[0];E.Pattern=2;E.Enraged=true;EnemyAttack(E);
  Check(Zones.FilterByPredicate([](const FZone& Z){return Z.Wave;}).Num()==2,TEXT("enraged double quake"));
  // Stand inside the initial warning band in this disposable fight. Check
  // collision consumption directly so damage immunity cannot hide a bad hit.
  if(Zones.Num()==2){
   const FVector Old=GetActorLocation();
   SetActorLocation(FVector(Zones[0].Pos.X+150.,Zones[0].Pos.Y,Old.Z),false,nullptr,ETeleportType::TeleportPhysics);
   const float SavedEvade=Evade;
   Evade=1;
   auto SpentCount=[&](){return Zones.FilterByPredicate([](const FZone& Z){return Z.Wave&&Z.Spent;}).Num();};
   for(int I=0;I<10;++I)UpdateFX(.05f);
   Check(SpentCount()==0,TEXT("close quake warning leaves both rings live"));
   for(int I=0;I<3;++I)UpdateFX(.05f);
   Check(SpentCount()==1,TEXT("close quake releases first ring on its own"));
   for(int I=0;I<19;++I)UpdateFX(.05f);
   Check(SpentCount()==2,TEXT("close quake second ring waits for its beat"));
   Evade=SavedEvade;
   SetActorLocation(Old,false,nullptr,ETeleportType::TeleportPhysics);
  }
 }
 if(Tap(8.8f)){
  Sector();Spawn=999;Place(26,1550);
 }
 if(Tap(9.74f)&&Bots.Num()){
  auto& E=Bots[0];PC->SetControlRotation((E.At(118)-Eye->GetComponentLocation()).Rotation());
  Check(E.Flying()&&E.Wind>0&&E.Lift>30&&FMath::Abs(E.Turbine)>5,TEXT("nimbus orbit and interrupt windup"));
  Shot(TEXT("TempestNimbus"));
 }
 auto CritShot=[&](){
  if(Bots.IsEmpty()){Check(false,TEXT("nimbus target present"));return;}
  PC->SetControlRotation((Bots[0].At(174)-Eye->GetComponentLocation()).Rotation());
  Aim=1;Fire=0;Swap=0;Reload=0;Shoot();
 };
 if(Tap(9.93f)){
  CritShot();Check(Bots.Num()&&Bots[0].Discharges==1&&Bots[0].Wind>0,TEXT("one critical strike registered"));
 }
 if(Tap(10.14f)){
  CritShot();Check(Bots.Num()&&Bots[0].Stun>0&&Bots[0].Exposure>0&&Bots[0].Wind<=0&&Bots[0].Pattern==1,TEXT("second critical shot interrupts lightning"));
 }
 if(Tap(10.29f))Shot(TEXT("TempestInterrupt"));
 if(Tap(10.68f)&&Bots.Num()){
  auto& E=Bots[0];Check(Bolts.IsEmpty()&&Zones.IsEmpty(),TEXT("cancelled attack never lands"));
  E.Pattern=0;E.Lock=GetActorLocation();EnemyAttack(E);
  Check(Bolts.Num()==6,TEXT("converging bolt pair from three emitters"));
  PC->SetControlRotation((E.At(92)-Eye->GetComponentLocation()).Rotation());
 }
 if(Tap(11.18f))Shot(TEXT("TempestBolts"));
 if(Tap(11.35f)&&Bots.Num()){
  auto& E=Bots[0];E.Lock=GetActorLocation();E.Pattern=1;E.Stun=0;EnemyAttack(E);
  Check(Zones.Num()==7,TEXT("storm eye has a double exit"));
  PC->SetControlRotation(FRotator(-24,0,0));
 }
 if(Tap(11.72f))Shot(TEXT("TempestCrown"));
 if(Tap(11.92f)&&Bots.Num()){
  ResetFX();auto& E=Bots[0];E.Pattern=2;E.Enraged=true;E.Lock=GetActorLocation();EnemyAttack(E);
  Check(Zones.Num()==16,TEXT("enraged four-row storm"));
 }
 if(Tap(12.27f))Shot(TEXT("TempestFront"));
 if(Tap(12.62f)){
  P->Wave=P->CacheWave=P->DistrictWave=41;P->StormRosterWave=0;
  Sector();Check(BossType==FluxRun::LegacyEncounter(Seed,41)&&P->StormRosterWave==0,TEXT("existing encounter keeps its old rotation"));
  P->Wave=42;Sector();Check(BossType==FluxRun::Encounter(Seed,42)&&P->StormRosterWave==42,TEXT("new deck after advancing"));
  P->Wave=1;P->BeaconWave=1;P->RouteRewardWave=0;P->CacheWave=0;P->StormRosterWave=0;
  // The workshop checks used a high level. Start a fresh profile for the route tour.
  P=NewObject<UFluxSave>();P->CampaignSeed=Seed;P->Owned={0,1,2};P->GunXP.SetNumZeroed(P->GunCount());
  P->BeaconWave=1;Sector();Spawn=999;ResetFight();
  Check(Courier.Visible()&&Courier.Path.Valid()&&Courier.Path.Alternate>=0,TEXT("secured relay offers fork on redeploy"));
  if(Courier.Path.Valid()){
   SetActorLocation(Courier.Stops[Courier.Path.Start]+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
   PC->SetControlRotation((Courier.Stops[Courier.Path.Via]-GetActorLocation()).Rotation());
  }
 }
 Button(12.92f,EKeys::Gamepad_DPad_Right);
 if(Tap(13.13f)){Check(Chart&&Courier.Inside(*this,Courier.Path.Start),TEXT("starting the run needs the hexagon"));Shot(TEXT("TempestMap"));}
 Button(13.32f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(13.6f)){
  Check(Courier.Running()&&Courier.Pads.Num()==2,TEXT("two simultaneous gates"));
  Shot(TEXT("TempestFork"));
 }
 if(Tap(13.78f)&&Courier.Stops.IsValidIndex(Courier.Path.Via)){
  const FVector Gate=Courier.Stops[Courier.Path.Via];
  for(int I=0;I<12;I++){
   const FVector At=Gate+FRotator(0,I*30,0).Vector()*657;
   if(!Nav.Walkable(At)||GetWorld()->LineTraceTestByChannel(At+FVector(0,0,98),Gate+FVector(0,0,82),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
   SetActorLocation(At+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
   PC->SetControlRotation((Gate-GetActorLocation()).Rotation());break;
  }
 }
 if(Tap(14.03f))Shot(TEXT("TempestPad"));
 Button(14.12f,EKeys::Gamepad_DPad_Right);
 Button(14.35f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(14.57f)){
  Check(!Courier.Running()&&Courier.Visible()&&P->RoutesWon==0,TEXT("abandon restores starting gate"));
  const auto* BeforeProfile=P.Get();
  EnterGauntlet();
  Check(Practice&&BossType==25&&P.Get()!=BeforeProfile,TEXT("gauntlet starts with carapace"));
  P->BossKills=7;Sector();Check(BossType==26,TEXT("nimbus follows in practice"));
  ReturnHome();Check(P.Get()==BeforeProfile&&!Practice&&!P->RoutesWon,TEXT("practice preserves profile"));
  UE_LOG(LogTemp,Display,TEXT("Tempest complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}

