#include "Field.h"
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Disposable -FluxTrial profile. Keep the real movement tick, collision and controller dispatch.
// Synthetic target placement avoids RNG and keeps launch/landing checks independent of AI pathing.
void AField::HighlineTest(float Previous){
#if !UE_BUILD_SHIPPING
 auto* PC=CastChecked<APlayerController>(Controller);
 auto* Movement=GetCharacterMovement();
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Tap=[&](float T){return Previous<T&&Clock>=T;};
 auto Check=[&](bool OK,const TCHAR* What){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Highline OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Highline FAILED %s t=%.3f H=%d CD=%.2f actor=%s landings=%d pulses=%d received=%d mana=%.2f shield=%.2f"),
    What,Clock,P->Hero,HeroCD,*GetActorLocation().ToString(),Mobility.Landings,Mobility.Pulses,Mobility.Received,Magic.Mana,Shield);
  }
 };
 auto Shot=[&](const TCHAR* Name){
  if(Gallery)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Button=[&](float T,FKey Key){
  if(Tap(T)||Tap(T+.062f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 const auto Confirm=EKeys::Gamepad_FaceButton_Bottom,Leave=EKeys::Gamepad_FaceButton_Right;
 const auto Next=EKeys::Gamepad_FaceButton_Top,Prev=EKeys::Gamepad_LeftShoulder;
 const auto Page=EKeys::Gamepad_RightShoulder,Down=EKeys::Gamepad_DPad_Down;
 // All three entries start in combat, where R3 is a melee strike.
 const auto CrewKey=EKeys::Gamepad_DPad_Left;
 auto ClearLane=[&](){
  for(auto& E:Bots)E.Actor->Destroy();
  Bots.Reset();Left=8;Spawn=999;BossPending=false;
 };
 auto Home=[&](float Pitch){
  SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  Movement->StopMovementImmediately();
  PC->SetControlRotation(FRotator(Pitch,0,0));
 };
 auto Place=[&](int Index,int Model,FVector At){
  if(Index==Bots.Num())AddBot(Model);
  if(!Bots.IsValidIndex(Index))return;
  auto& E=Bots[Index];
  E.Pos=E.Prev=Nav.OnFloor(At);E.Actor->SetActorLocation(E.At(85));
  E.Variant=0;E.Attack=90;E.HP=E.Max=30000;E.Wind=E.Dash=E.Stun=0;
 };
 // An artificial obstruction tests the actual sphere sweeps. Only visibility is blocked.
 auto Obstruct=[&](FVector Center,FVector Half){
  auto* Block=NewObject<UBoxComponent>(GetWorld()->GetWorldSettings());
  Block->SetBoxExtent(Half);Block->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Block->SetCollisionResponseToAllChannels(ECR_Ignore);
  Block->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Block->SetWorldLocation(Center);Block->RegisterComponent();
  HeroCast();
  Block->DestroyComponent();
 };
 auto NoKite=[&](){
  for(const auto& Piece:Mobility.Kite)if(Piece.IsValid())return false;
  return !Mobility.Linked;
 };
 Ready=true;HP=P->MaxHP();Spawn=999;BossPending=false;
 if(Tap(.1f)){
  ClearLane();P->Hero=Crew::Lyra;P->Shards=2;HeroCD=0;
  P->HeroRanks.Init(0,Crew::RankSlots);P->HeroChoices.Init(0,Crew::ChoiceSlots);
  Home(-7);
 }
 // Step back through Briar from Lyra. Buy a base rank and try a locked choice.
 Button(.25f,CrewKey);
 Button(.41f,Prev);Button(.57f,Prev);
 if(Tap(.72f)){
  Check(HeroPage&&P->Hero==Crew::Tern&&!CrewMenu.Advanced&&HeroNode==0,TEXT("LB moves through Briar to Tern"));
  Shot(TEXT("HighlineTern"));
 }
 Button(.85f,Confirm);Button(1.01f,Page);Button(1.17f,Confirm);
 if(Tap(1.30f)){
  Check(Crew::Rank(P,0)==1&&CrewMenu.Advanced&&!Crew::Choice(P,0),TEXT("base training and locked utility"));
  P->Shards=9;
  Check(Crew::Build(P).Resource==0,TEXT("unlock does not resurrect a rejected pick"));
 }
 Button(1.43f,Confirm);Button(1.59f,Down);Button(1.75f,Down);
 Button(1.91f,EKeys::Gamepad_DPad_Right);Button(2.07f,Confirm);
 if(Tap(2.22f)){
  Check(HeroNode==5&&Crew::Choice(P,0)==1&&Crew::Choice(P,2)==2,TEXT("Tern mana and Thunderhead"));
  Shot(TEXT("HighlineTernBuild"));
 }
 Button(2.43f,Leave);Button(2.60f,Leave);
 if(Tap(2.85f)){
  Check(!Menu&&Movement->IsMovingOnGround(),TEXT("start on actual arena floor"));
  Magic.Mana=0;HeroCD=0;
  Obstruct(GetActorLocation()+FVector(0,0,184),FVector(145,145,11));
  Check(HeroCD<=0&&Magic.Mana==0&&ActiveCrew.Hero<0&&!Mobility.Launch,TEXT("ceiling denies launch before spending or utility"));
  TrialStep=0;
 }
 Button(3.10f,Down);
 if(Tap(3.36f)){
  Check(Mobility.Launch&&Mobility.Airborne&&Movement->IsFalling()&&GetVelocity().Z>0&&
        HeroCD>19&&HeroCD<20&&ActiveCrew.Mode==2&&Magic.Mana>15&&Magic.Mana<24,TEXT("grounded cast grants mana exactly once"));
  Check(ToastTime<=0||!Toast.StartsWith(TEXT("UPDRAFT")),TEXT("successful launch clears obstruction guidance"));
  const float SavedCD=HeroCD,BeforeMana=Magic.Mana,Stamp=ActiveCrew.Stamp;
  HeroCD=0;HeroCast();
  Check(ActiveCrew.Stamp==Stamp&&HeroCD==0&&Magic.Mana==BeforeMana,TEXT("cannot launch a second time in flight even if timer cleared"));
  HeroCD=SavedCD;
  PC->SetControlRotation(FRotator(-31,0,0));
 }
 if(Tap(3.82f)){
  Check(Mobility.Airborne&&GetActorLocation().Z>245&&GetActorLocation().X>130,TEXT("physical lift and forward traversal"));
  Shot(TEXT("HighlineLift"));
 }
 // Follow the descent with two visible targets. Never teleport the flying character.
 if(Clock>3.90f&&Clock<5.20f&&Mobility.Airborne&&!Mobility.Landings){
  const FVector At=GetActorLocation();
  PC->SetControlRotation(FRotator(-9,0,0));
  Place(0,0,At+FVector(352,-139,0));Place(1,5,At+FVector(403,166,0));
 }
 if(Clock>3.9f&&Clock<5.3f&&Mobility.Landings==1&&!TrialStep){
  TrialStep=1;
  Check(!Mobility.Launch&&!Mobility.Airborne&&Movement->IsMovingOnGround()&&
        FMath::IsNearlyEqual(Movement->AirControl,.55f)&&GetActorLocation().X>300,TEXT("terrain landing restores movement"));
  Check(Bots.Num()==2&&Bots[0].Stun>.96f&&Bots[1].Stun>0&&Bots[1].Stun<.27f,TEXT("Thunderhead stun and reduced boss duration"));
  Shot(TEXT("HighlineLanding"));
 }
 if(Tap(5.36f)){
  Check(TrialStep==1&&Mobility.Landings==1,TEXT("one landing per launch"));
  ClearLane();
  P->Wave=2;Sector();ClearLane();Home(-12);
  Check(!Mobility.Landings&&!Mobility.Launch&&ActiveCrew.Hero<0&&HeroCD==0&&Crew::Choice(P,2)==2,
        TEXT("sector clears active cast while keeping build"));
  Check(Crew::Select(P,4),TEXT("resupply replaces Thunderhead"));
  Ammo=1;Mags.Add(P->Equipped,Ammo);Magic.Mana=0;
 }
 Button(5.84f,Down);
 if(Tap(6.25f)){
  Check(Mobility.Airborne&&ActiveCrew.Mode==1&&Ammo==1&&Magic.Mana<28,TEXT("resupply held until touchdown"));
 }
 if(Tap(7.89f)){
  const int Expected=FMath::Min(1+FMath::CeilToInt(.30f*P->Magazine()),P->Magazine());
  Check(Mobility.Landings==1&&Ammo==Expected&&Mags.FindRef(P->Equipped)==Expected&&Magic.Mana>46&&Magic.Mana<54,
        TEXT("landing pays rounds and mana once"));
 }
 Button(8.06f,CrewKey);
 if(Tap(8.17f))Check(Menu&&HeroPage&&P->Hero==Crew::Tern&&!CrewMenu.Advanced&&!Blades.Active(),
        TEXT("D-pad left reopens Crew on Tern without a melee strike"));
 Button(8.22f,Next);
 if(Tap(8.39f)){
  Check(HeroPage&&P->Hero==Crew::Briar&&HeroCD>18&&HeroCD<21&&Crew::Choice(P,0)==0&&
        !Mobility.Landings&&ActiveCrew.Hero<0,TEXT("new operator keeps cooldown fraction and own build"));
  Shot(TEXT("HighlineBriar"));
 }
 Button(8.57f,Page);Button(8.73f,EKeys::Gamepad_DPad_Up);Button(8.89f,EKeys::Gamepad_DPad_Right);Button(9.05f,Confirm);
 if(Tap(9.21f)){
  Check(CrewMenu.Advanced&&HeroNode==5&&Crew::Choice(P,2)==2,TEXT("Briar Shock line selected"));
  Shot(TEXT("HighlineBriarBuild"));
 }
 Button(9.44f,Leave);Button(9.60f,Leave);
 if(Tap(9.82f)){Home(-26);HeroCD=0;Magic.Mana=0;Shield=0;}
 if(Tap(10.10f)){
  Check(!Menu&&P->Hero==Crew::Briar,TEXT("return from advanced choices"));
  const float BeforeMana=Magic.Mana;
  Obstruct(Eye->GetComponentLocation()+FVector(103,0,0),FVector(13,163,165));
  Check(NoKite()&&PowerTime<=0&&HeroCD<=0&&Magic.Mana==BeforeMana,TEXT("blocked kite keeps cast available"));
 }
 Button(10.40f,Down);
 if(Tap(10.64f)){
  bool Renderable=true;
  for(const auto& Piece:Mobility.Kite)Renderable&=Piece.IsValid()&&Piece->GetNumSections()>0;
  Check(ToastTime<=0||!Toast.StartsWith(TEXT("FIELD KITE")),TEXT("successful deployment clears placement guidance"));
  Check(Renderable&&Mobility.Linked&&PowerTime>7&&ActiveCrew.Mode==2&&HeroCD>21,TEXT("four kite parts deployed within link"));
  PC->SetControlRotation(FRotator(2,0,0));
 }
 if(Tap(11.04f))Shot(TEXT("HighlineKite"));
 if(Clock>11.93f&&Clock<12.45f&&Mobility.Pulses==0){
  Place(0,0,Mobility.Ground+FVector(105,-159,0));Place(1,5,Mobility.Ground+FVector(202,186,0));
 }
 if(Tap(12.50f)){
  Check(Mobility.Pulses==1&&Mobility.Received==1&&Magic.Mana>31&&Magic.Mana<36&&Shield==0,
        TEXT("linked shock pulse grants mana instead of shield"));
  Check(Bots.Num()==2&&Bots[0].Stun>.20f&&Bots[1].Stun<=0,TEXT("Shock line affects regular attackers only"));
  Shot(TEXT("HighlineShock"));
 }
 if(Tap(12.84f)){
  ClearLane();
  SetActorLocation(FVector(-725,0,98),false,nullptr,ETeleportType::TeleportPhysics);
 }
 if(Tap(14.58f)){
  Check(Mobility.Deployed()&&!Mobility.Linked&&Mobility.Pulses==2&&Mobility.Received==1,TEXT("out-of-link pulse is consumed without refund"));
 }
 Button(14.76f,CrewKey);
 if(Tap(14.87f))Check(Menu&&HeroPage&&P->Hero==Crew::Briar&&Mobility.Deployed()&&!CrewMenu.Advanced&&!Blades.Active(),
        TEXT("D-pad left reopens Crew without interrupting the active kite"));
 Button(14.92f,Page);Button(15.08f,EKeys::Gamepad_DPad_Up);
 Button(15.24f,Confirm);
 if(Tap(15.37f)){
  Check(Crew::Choice(P,2)==1&&ActiveCrew.Mode==2&&Mobility.Deployed()&&Mobility.Pulses==2,
        TEXT("retraining changes the next cast only"));
 }
 Button(15.53f,Next);
 if(Tap(15.68f)){
  Check(P->Hero==Crew::Lyra&&NoKite()&&PowerTime<=0&&ActiveCrew.Hero<0&&HeroCD>15&&HeroCD<19,
        TEXT("switch to Lyra removes kite and preserves cooldown"));
 }
 Button(15.82f,Prev);Button(15.98f,Leave);Button(16.14f,Leave);
 if(Tap(16.38f)){
  Check(P->Hero==Crew::Briar&&Crew::Choice(P,2)==1&&!Menu,TEXT("Briar keeps the chosen shield build"));
  P->Wave=1;Sector();ClearLane();Home(-26);
  const bool Trained=Crew::Learn(P,0)&&Crew::Learn(P,2)&&Crew::Learn(P,4)&&Crew::Learn(P,4);
  Check(Trained&&Crew::Build(P).Pulses()==5,TEXT("duration rank two unlocks pulse five"));
  Magic.Mana=0;Shield=0;
 }
 Button(16.82f,Down);
 if(Tap(17.19f)){
  Check(ActiveCrew.Mode==1&&ActiveCrew.Duration==10&&Mobility.Deployed()&&Mobility.Linked,TEXT("shield kite has ten-second lifetime"));
  PC->SetControlRotation(FRotator(-6,0,0));
 }
 if(Tap(18.95f)){
  Check(Mobility.Received==1&&FMath::IsNearlyEqual(Shield,.09f*P->MaxHP(),.01f)&&Magic.Mana<28,TEXT("barrier pulse trades away mana"));
  Shot(TEXT("HighlineShell"));
 }
 if(Tap(27.12f)){
  Check(Mobility.Pulses==5&&Mobility.Received==5&&NoKite()&&PowerTime==0&&
        FMath::IsNearlyEqual(Shield,.25f*P->MaxHP(),.01f),TEXT("inclusive last pulse, shield cap and automatic cleanup"));
  UE_LOG(LogTemp,Display,TEXT("Highline complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
