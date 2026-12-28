#include "Field.h"
#include "LootUI.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"
#include "Components/BoxComponent.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// -FluxTrial -FluxVector. Input is injected before AField reads it, so each probe
// below observes the whole previous frame, including Simulate and projectile motion.
void AField::VectorTest(float Previous){
#if !UE_BUILD_SHIPPING
 auto* PC=CastChecked<APlayerController>(Controller);
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Tap=[&](float T){return Previous<T&&Clock>=T;};
 auto In=[&](float From,float Until){return Clock>=From&&Clock<Until;};
 auto Check=[&](bool OK,const TCHAR* What){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Vector OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Vector FAILED %s t=%.3f id=%d ammo=%d charge=%.3f fired=%d/%d/%d/%d hits=%d/%d/%d/%d filter=%d cursor=%d"),
    What,Clock,P->Equipped,Ammo,Vector.Charge,Vector.Launched[0],Vector.Launched[1],Vector.Launched[2],Vector.Launched[3],
    Vector.Hits[0],Vector.Hits[1],Vector.Hits[2],Vector.Hits[3],LootFilter,Cursor);
  }
 };
 auto Shot=[&](const TCHAR* Name){
  if(!Menu&&VectorView.ActiveModel()>=26){
   auto* CounterMesh=VectorParts[FFluxVectorRig::Counter].Get();
   Check(VectorView.CounterValue()==Ammo&&CounterMesh&&CounterMesh->GetNumSections()==2&&
    CounterMesh->IsVisible(),TEXT("physical readout follows live ammo"));
  }
  if(Gallery)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Button=[&](float T,FKey Key){
  if(Tap(T)||Tap(T+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Key,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,V,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto ClearLane=[&](){
  for(auto& E:Bots)E.Actor->Destroy();
  Bots.Reset();Left=24;
 };
 auto Target=[&](FVector At,float Health=30000.f){
  AddBot(0);auto& E=Bots.Last();E.Scale=1;E.Lift=0;E.Pos=E.Prev=At;
  E.Variant=0;E.Attack=90;E.Stun=40;E.HP=E.Max=Health;
  E.Actor->SetActorLocation(E.At(85));
  if(At.Z>8000)E.Core=nullptr; // Fixed body-only contacts in the elevated lane.
 };
 auto Switch=[&](int32 Id){
  P->Equip(Id);Equip();Swap=Fire=Kick=0;FillMag();
  PC->SetControlRotation(FRotator(-4,0,0));
  Check(P->Equipped==Id&&VectorView.ActiveModel()==P->Gun().Model&&VectorView.IsAssembled()&&
        Weapon->GetNumSections()>0,TEXT("assembled weapon and rig match equipped model"));
 };
 auto Lane=[&](int Id){
  ClearLane();Target(FVector(760,0,0));Target(FVector(1180,180,0));Target(FVector(1300,-240,0));Switch(Id);
 };
 Ready=true;Spawn=999;BossPending=false;HP=P->MaxHP();
 const bool Pull=In(.4f,.49f)||In(1.23f,1.32f)||In(1.75f,3.57f)||In(4.01f,4.075f)
                 ||In(4.57f,4.86f)||In(5.08f,5.36f)||In(5.74f,6.05f)||In(6.72f,6.81f);
 const float Depth=In(10.04f,10.79f)?.36f:(Pull||In(11.01f,11.10f))?1.f:0.f;
 Axis(EKeys::Gamepad_RightTriggerAxis,Depth);
 Axis(EKeys::Gamepad_LeftTriggerAxis,In(.90f,1.47f)?1.f:0.f);
 Axis(EKeys::Gamepad_RightX,In(7.84f,8.04f)||In(8.74f,8.93f)?1.f:0.f);
 Axis(EKeys::Gamepad_RightY,In(8.2f,8.32f)?-1.f:0.f);
 if(Tap(.1f)){
  Check(P->GunCount()>=184,TEXT("Vector catalog present"));
  if(P->GunCount()<184){FPlatformMisc::RequestExit(false);return;}
  P->Rolls.SetNum(P->GunCount());
  P->GunXP.SetNumZeroed(P->GunCount());
  for(int Id=152;Id<184;Id++){
   P->Owned.AddUnique(Id);P->Equip(Id);
   Check(P->Gun().Model==26+(Id-152)%4&&P->Damage()>0&&P->Gun().Pellets==1,TEXT("Vector family order and single projectile"));
  }
  LootSort=LootFilter=0;
  Lane(152);
 }
 if(Tap(.46f))Shot(TEXT("VectorRecurve"));
 if(Tap(.75f)){
  Check(Vector.Launched[0]==1&&Vector.Hits[0]==1&&Ammo==P->Magazine()-1,TEXT("RT releases one recurve bolt"));
  Lane(153);
 }
 if(Tap(1.30f)){
  Check(Aim>=.7f&&FMath::IsNearlyEqual(Vector.Instant(*this),1.2f),TEXT("slug ADS threshold and 20 percent bonus"));
  Shot(TEXT("VectorRampart"));
 }
 if(Tap(1.53f)){
  Check(Vector.Launched[1]==1&&Vector.Hits[1]==1&&Vector.Tricks[1]==1,TEXT("choked slug technique confirmed on hit"));
  Lane(154);
 }
 if(Tap(1.99f))Check(Vector.Charging&&Vector.Charge>.15f&&Vector.Charge<.55f&&Ammo==P->Magazine(),TEXT("charging reserves no ammo"));
 if(Tap(2.29f))Shot(TEXT("VectorCharge"));
 if(Tap(2.465f)){
  Check(!Vector.Charging&&Vector.Launched[2]==1&&Vector.LastCharge==1.f&&
        FMath::IsNearlyEqual(Vector.Instant(*this),2.8f),TEXT("full charge auto-releases 2.8x"));
  Shot(TEXT("VectorDynamo"));
 }
 if(Tap(3.17f))Check(Vector.Charging&&Vector.Launched[2]==1,TEXT("recharge after cooldown while held"));
 if(Tap(3.82f))Check(Vector.Launched[2]==2&&Vector.Tricks[2]==2&&Ammo==P->Magazine()-2,TEXT("two full contacts without extra release"));
 if(Tap(4.32f))Check(Vector.Launched[2]==3&&Vector.Tricks[2]==2&&Vector.LastCharge<.24f,TEXT("tap discharges without full technique"));
 Button(4.76f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(4.72f))Check(Vector.Charging,TEXT("reload fixture charging"));
 if(Tap(4.98f)){
  Check(Reload>0&&!Vector.Charging&&!Vector.Rotor.IsValid()&&Vector.Launched[2]==3,TEXT("X cancels charge and loop without discharge"));
  Switch(154);
 }
 Button(5.28f,EKeys::Gamepad_FaceButton_Top);
 if(Tap(5.24f))Check(Vector.Charging,TEXT("swap fixture charging"));
 if(Tap(5.54f)){
  Check(P->Equipped==155&&!Vector.Charging&&Vector.Launched[2]==3,TEXT("Y cancels charge"));
  Switch(154);
 }
 Button(5.95f,EKeys::Gamepad_Special_Right);
 if(Tap(5.9f))Check(Vector.Charging,TEXT("modal fixture charging"));
 if(Tap(6.16f))Check(Menu&&!Workshop.Active&&!Vector.Charging&&Vector.Launched[2]==3,TEXT("armory interrupts held charge without opening workshop"));
 Button(6.26f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(6.48f)){
  Check(!Menu&&!Vector.Charging&&Vector.Launched[2]==3,TEXT("no discharge on resuming play"));
  Lane(155);
 }
 if(Tap(6.81f))Shot(TEXT("VectorSkipper"));
 if(Tap(7.12f)){
  Check(Vector.Launched[3]==1&&Vector.Hits[3]==1&&!Vector.Tricks[3],TEXT("straight disc contact is not a bank"));
  Switch(152);
 }
 // No left-stick movement. The right flick has to re-arm at neutral and a page
 // gesture must not commit a pin or silently equip the new selection.
 auto Selected=[&](){return P->Owned.IsValidIndex(Cursor)?P->Owned[Cursor]:INDEX_NONE;};
 Button(7.28f,EKeys::Gamepad_Special_Right);
 Button(7.46f,EKeys::Gamepad_DPad_Left);
 Button(7.63f,EKeys::Gamepad_DPad_Left);
 if(Tap(7.77f))Check(Menu&&LootFilter==16&&Selected()==152,TEXT("Vector filter retains equipped row"));
 if(Tap(8.14f))Check(P->Roll(152).Favorite&&Menu,TEXT("sustained right flick toggles just once"));
 if(Tap(8.45f))Check(Selected()==161&&!P->Roll(161).Favorite,TEXT("right-stick page advances nine matching rows"));
 Button(8.52f,EKeys::F);Button(8.52f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(8.67f))Check(Menu&&P->Roll(161).Favorite&&P->Equipped==152,TEXT("pin beats simultaneous equip"));
 Button(8.74f,EKeys::Gamepad_DPad_Right);Button(8.74f,EKeys::F);
 if(Tap(9.03f)){
  Check(Menu&&LootFilter==17&&Selected()==161&&P->Roll(161).Favorite,TEXT("filter wins over simultaneous pin and held stick"));
  Shot(TEXT("VectorPins"));
 }
 Button(9.13f,EKeys::PageUp);Button(9.13f,EKeys::F);
 if(Tap(9.26f))Check(Selected()==152&&P->Roll(161).Favorite&&P->Roll(152).Favorite,TEXT("page priority and favorites near edge"));
 Button(9.33f,EKeys::PageUp);
 if(Tap(9.47f))Check(Selected()==161,TEXT("second page wraps"));
 Button(9.55f,EKeys::Gamepad_FaceButton_Right);
 Button(9.72f,EKeys::Gamepad_FaceButton_Top);
 if(Tap(9.91f)){
  Check(!Menu&&P->Equipped==161,TEXT("Y cycles only pinned weapons"));
  Switch(154);
 }
 // A half pull qualifies for combat but not Workshop. Settings returns before
 // the ordinary menu input branch. Both paths must consume RT until neutral.
 if(Tap(10.19f))Check(Vector.Charging,TEXT("partial trigger starts Dynamo in combat"));
 Button(10.25f,EKeys::Gamepad_Special_Left);
 if(Tap(10.41f))Check(Settings&&!Vector.Charging,TEXT("settings stops charging"));
 Button(10.49f,EKeys::Gamepad_Special_Left);
 if(Tap(10.68f))Check(!Menu&&BlockTrigger&&!Vector.Charging,TEXT("held half trigger cannot restart charge"));
 if(Tap(10.94f))Check(!BlockTrigger&&Vector.Launched[2]==3,TEXT("no accidental round after settings"));
 if(Tap(11.28f)){
  Check(Vector.Launched[2]==4,TEXT("fresh pull works after neutral"));
  Menu=true;Tree=false;LootSort=0;LootFilter=17;
  Cursor=P->Owned.IndexOfByKey(161);ForgeRow=15;TrialGate=0;
 }
 Button(11.37f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(11.51f))Check(!P->Roll(161).Favorite&&ForgeRow==15,TEXT("unpin in calibration"));
 Button(11.60f,EKeys::Gamepad_FaceButton_Right);
 if(Previous>=11.60f&&Previous<11.78f&&ForgeRow<0&&!TrialGate){
  TrialGate=1;Check(Selected()==152,TEXT("armory cursor matches the visible favorite on return"));
 }
 Button(11.8f,EKeys::P);
 if(Tap(11.94f))Check(TrialGate==1&&Workshop.Active&&Workshop.GunId==152,TEXT("research opens for the remaining favorite"));
 Button(12.02f,EKeys::Gamepad_FaceButton_Right);
 Button(12.19f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(12.37f)){
  Check(!Menu&&!Workshop.Active,TEXT("back out through both modals"));
  // With exact tick divisors of .65s the accumulated float can be just below one.
  // Exercise the same release branch without fabricating extra ammo or firing.
  Switch(154);
  for(int32 Rate:{60,120,160,220,240}){
   const int32 Ticks=Rate*65/100;
   Vector.Charging=true;Vector.Charge=0;
   int32 ReleaseTick=0;
   for(int32 I=1;I<=Ticks;I++)if(Vector.Request(*this,true,1.f/Rate)){ReleaseTick=I;break;}
   Check(ReleaseTick==Ticks&&Vector.LastCharge==1.f&&!Vector.Charging,TEXT("650 ms charge boundary is frame-rate stable"));
   Vector.Cancel();
  }
  // Elevated, flat test lane above generated terrain. All collisions below
  // are real visibility traces. AI and controller drift cannot move this fixture.
  ClearLane();
  Vector.Reset(*this);
  const FVector Site(0,0,8200),Origin=Site+FVector(0,0,78);
  const FVector Forward=FVector::ForwardVector;
  auto Wall=[&](double X){
   auto* Block=NewObject<UBoxComponent>(GetWorld()->GetWorldSettings());
   Block->SetBoxExtent(FVector(12,640,320));
   Block->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   Block->SetCollisionResponseToAllChannels(ECR_Ignore);
   Block->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
   Block->SetWorldLocation(Origin+FVector(X,0,0));Block->RegisterComponent();
   return Block;
  };
  auto Travel=[&](float Step){
   for(int I=0;I<100&&!Vector.Rounds.IsEmpty();++I)Vector.Tick(*this,Step);
   Check(Vector.Rounds.IsEmpty(),TEXT("round retires within lane"));
  };
  auto Launch=[&](FVector Dir){
   Vector.Launch(*this,Origin,Dir,Origin+FVector(94,14,-12));
   Check(Vector.Rounds.Num()==1&&Vector.Rounds[0].Part.IsValid()&&Vector.Rounds[0].Part->GetNumSections()>0,
         TEXT("loaded projectile mesh and single frozen record"));
  };
  P->Hero=0;P->Relic=0;Relay=PowerTime=Aim=0;
  for(int Id=152;Id<156;Id++){
   Switch(Id);
   const float Plain=P->HitBonus(false,false,true,1,0,360,Ammo,false);
   Check(P->HitBonus(false,false,true,1,0,360,Ammo,true)>Plain,TEXT("starter signature needs a confirmed technique"));
  }
  Switch(152);
  const int BeforeWalls=Vector.Walls;
  Target(Site+FVector(185,0,0));
  auto* NearWall=Wall(48);
  Launch(Forward);Travel(.05f);
  Check(Vector.Walls==BeforeWalls+1&&Bots[0].HP==Bots[0].Max,TEXT("thin wall between camera and visual muzzle stops bolt"));
  NearWall->DestroyComponent();
  ClearLane();
  for(float Step:{.05f,1.f/120}){
   for(int I=1;I<=4;++I)Target(Site+FVector(I*175,0,0));
   const int HitsBefore=Vector.Hits[0],TricksBefore=Vector.Tricks[0];
   Launch(Forward);
   if(Vector.Rounds.IsEmpty()){FPlatformMisc::RequestExit(false);return;}
   const auto Record=Vector.Rounds[0];
   const float Plain=Record.Power*Record.Shot.S.Stunned*Record.Shot.HitBonus(false,false,true,1,0,150,Ammo,false);
   const float Special=Record.Power*Record.Shot.S.Stunned*Record.Shot.HitBonus(false,false,true,1,0,360,Ammo,true);
   // Changing the active gun and activating relay after launch may not strengthen this shot.
   Switch(153);Relay=4;
   Travel(Step);Relay=0;
   Check(Vector.Hits[0]-HitsBefore==3&&Vector.Tricks[0]-TricksBefore==2&&Bots.Num()==4&&
    FMath::Abs(Bots[0].Max-Bots[0].HP-Plain)<.05f&&
    FMath::Abs(Bots[1].Max-Bots[1].HP-Special*.80f)<.05f&&
    FMath::Abs(Bots[2].Max-Bots[2].HP-Special*.64f)<.05f&&
    Bots[3].Max==Bots[3].HP,TEXT("three distinct pierces at 100/80/64 percent plus signature only on follow-ups"));
   ClearLane();Switch(152);
  }
  Switch(155);
  auto* BankWall=Wall(420);
  // Center reaches X=400 at Y=200, then reflects toward (0,400).
  const FVector Diagonal=FVector(2,1,0).GetSafeNormal();
  Target(Site+FVector(0,400,0));
  const int BanksBefore=Vector.Banks,TricksBefore=Vector.Tricks[3];
  Launch(Diagonal);
  if(Vector.Rounds.IsEmpty()){FPlatformMisc::RequestExit(false);return;}
  const auto Disc=Vector.Rounds[0];
  const float Expected=Disc.Power*Disc.Shot.S.Stunned*1.4f*Disc.Shot.HitBonus(false,false,true,1,0,850,Ammo,true);
  Vector.Tick(*this,.05f);Vector.Tick(*this,.05f);
  Check(Vector.Rounds.Num()==1&&Vector.Rounds[0].Banked&&Vector.Rounds[0].V.X<0&&Vector.Rounds[0].V.Y>0&&
        FMath::Abs(Vector.Rounds[0].V.Size()/Disc.V.Size()-.91)<.0001,TEXT("real sweep banks with 91 percent speed"));
  Travel(.05f);
  Check(Vector.Banks==BanksBefore+1&&Vector.Tricks[3]==TricksBefore+1&&
        FMath::Abs(Bots[0].Max-Bots[0].HP-Expected)<.05f,TEXT("banked disc delivers 140 percent and signature"));
  ClearLane();
  auto* ReturnWall=Wall(-250);
  const int Contacts=Vector.Walls;
  Launch(Forward);Travel(.05f);
  Check(Vector.Walls==Contacts+2&&Vector.Banks==BanksBefore+2,TEXT("one bank maximum even between opposing walls"));
  BankWall->DestroyComponent();ReturnWall->DestroyComponent();
  // The actor array changes under the projectile on every kill. Check credit
  // after RemoveAtSwap and ensure no XP leaks to the weapon now in hand.
  for(int I=1;I<=3;I++)Target(Site+FVector(210*I,0,0),1);
  Switch(152);
  const int SourceXP=P->GunXP[152],OtherXP=P->GunXP[154],OldKills=P->Kills;
  Launch(Forward);Switch(154);Travel(.05f);
  Check(Bots.IsEmpty()&&P->Kills==OldKills+3&&P->GunXP[152]==SourceXP+60&&P->GunXP[154]==OtherXP&&P->Equipped==154,
        TEXT("post-swap piercing kills pay original shooter through array swaps"));
  ClearLane();Switch(155);Launch(Forward);
  Vector.Reset(*this);
  Check(Vector.Rounds.IsEmpty()&&Vector.Spare.IsEmpty()&&!Vector.Charging,TEXT("sector reset removes flight and spare meshes"));
  UE_LOG(LogTemp,Display,TEXT("Vector complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
