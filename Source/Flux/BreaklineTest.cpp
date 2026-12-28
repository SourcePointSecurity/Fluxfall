#include "Field.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void AField::BreaklineTest(float Previous){
#if !UE_BUILD_SHIPPING
 auto* PC=CastChecked<APlayerController>(Controller);
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Tap=[&](float T){return Previous<T&&Clock>=T;};
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Breakline FAILED %s t=%.2f"),What,Clock);}
  else UE_LOG(LogTemp,Display,TEXT("Breakline OK %s"),What);
 };
 auto Shot=[&](FString Name){
  if(Gallery)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Button=[&](float At,FKey Key){
  if(Tap(At)||Tap(At+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Key,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?1.f:0.f,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto ClearTargets=[&](){
  for(auto& E:Bots)E.Actor->Destroy();
  Bots.Reset();Left=24;
 };
 auto Target=[&](int Model,FVector Where,float Health=30000.f){
  AddBot(Model);auto& E=Bots.Last();E.Pos=E.Prev=Where;E.Variant=0;
  E.Stun=35;E.Attack=50;E.HP=E.Max=Health;E.Actor->SetActorLocation(E.At(85));
 };
 auto Switch=[&](int Id){
  P->Equip(Id);Equip();Swap=Fire=Kick=0;FillMag();
  Check(Weapon->GetNumSections()>0&&ReloadMag->GetNumSections()>0&&P->Equipped==Id,TEXT("weapon, magazine and ID"));
  PC->SetControlRotation(FRotator(-2.7f,0,0));
 };
 auto Lane=[&](int Id){
  ClearTargets();Target(0,FVector(1050,0,0));Target(1,FVector(1080,221,0));Target(2,FVector(1260,-260,0));
  Switch(Id);
 };
 Ready=true;HP=P->MaxHP();Spawn=999;BossPending=false;
 Axis(EKeys::Gamepad_RightTriggerAxis,(Clock>.38f&&Clock<.435f)||(Clock>1.f&&Clock<1.09f)||
     (Clock>2.04f&&Clock<3.22f)||(Clock>3.77f&&Clock<3.89f));
 Axis(EKeys::Gamepad_LeftTriggerAxis,Clock>1.92f&&Clock<3.22f);
 if(Tap(.1f)){
  UE_LOG(LogTemp,Display,TEXT("Breakline sector %d relay=%d count=%d stamp=%d at %s sites=%d"),P->Wave,LineOps.Present,P->BeaconCount,P->BeaconWave,*LineOps.Site.ToString(),FluxObjectiveSites(GetWorld()).Num());
  Check(LineOps.Present&&P->BeaconCount==0&&LineOps.Site.Size2D()<2500,TEXT("optional first relay"));
  for(int Id=128;Id<152;Id++)P->Owned.AddUnique(Id);
  for(int Id=128;Id<152;Id++){
   P->Equip(Id);Check(P->Gun().Model==22+(Id-128)%4&&P->Damage()>0,TEXT("catalog entries playable"));
  }
  Lane(128);TrialStep=Ammo;
 }
 if(Tap(.49f))Shot(TEXT("LineBurst"));
 if(Tap(.79f)){
  Check(LineOps.Fired[0]==3&&LineOps.Hits[0]==3&&Ammo==TrialStep-3&&LineOps.Burst==0,TEXT("RT tap completes exactly three shots"));
  Lane(129);
 }
 if(Tap(1.125f)){Check(LineOps.Grenades.Num()==1&&LineOps.Hits[1]==0,TEXT("breach grenade travels before impact"));Shot(TEXT("LineBreach"));}
 if(Tap(1.29f)){Check(LineOps.Hits[1]==1&&LineOps.Splash==2&&LineOps.Grenades.IsEmpty(),TEXT("direct hit plus two neighbors"));Shot(TEXT("LineImpact"));}
 if(Tap(1.42f)){
  ClearTargets();Target(0,FVector(1300,0,0),1.f);
  TrialStep=P->GunXP[129];LineOps.Launch(*this,Eye->GetComponentLocation(),FRotator(-2,0,0).Vector(),Eye->GetComponentLocation());
  Switch(130);
 }
 if(Tap(1.86f)){
  Check(P->GunXP[129]>=TrialStep+20&&P->Equipped==130&&Bots.IsEmpty(),TEXT("launcher earns mastery on post-swap kill"));
  Lane(130);
 }
 if(Tap(2.34f))Check(LineOps.Charge>.08&&LineOps.Charge<.55f,TEXT("ion beam ramps with contact"));
 if(Tap(3.14f)){
  Check(LineOps.Charge>.94f&&LineOps.Hits[2]>=14,TEXT("beam reaches sustained bonus"));Shot(TEXT("LineIon"));
  Check(Numbers.Num()==1&&Numbers[0].Recipient.Get()==Bots[0].Actor&&Numbers[0].Amount>150,TEXT("one running damage readout per target"));
 }
 if(Tap(3.18f))Check(LineOps.Link(*this,Bots[1].Actor)==1.f,TEXT("new target clears ramp"));
 if(Tap(3.43f)){
  Check(LineOps.Charge==0,TEXT("trigger release clears charge"));Lane(131);
 }
 if(Tap(3.96f)){
  Check(LineOps.Pulls==1&&LineOps.Hits[3]==1&&Bots[0].Pos.X<935&&LineOps.Cables.Num()==1,TEXT("harpoon pulls light enemy"));Shot(TEXT("LineHook"));
 }
 if(Tap(4.27f)){
  Check(LineOps.Cables.IsEmpty()&&Bots[0].Pos.X>=570,TEXT("tether expires and pull has a limit"));
  const int Before=LineOps.Pulls;LineOps.Cable(*this,Bots[2],Eye->GetComponentLocation());
  Check(LineOps.Pulls==Before,TEXT("heavy resists cable"));
  ClearTargets();Target(0,FVector(650,0,0));
  auto* Wall=NewObject<UBoxComponent>(GetWorld()->GetWorldSettings());
  Wall->SetBoxExtent(FVector(19,850,300));Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Wall->SetCollisionResponseToAllChannels(ECR_Ignore);Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Wall->SetWorldLocation(FVector(416,0,160));Wall->RegisterComponent();
  const FVector View=Eye->GetComponentLocation();
  Switch(129);
  LineOps.Launch(*this,View,FVector::ForwardVector,View);
  for(int I=0;I<6;I++)LineOps.Tick(*this,1.f/45);
  Check(LineOps.Grenades.IsEmpty()&&Bots[0].HP==Bots[0].Max,TEXT("collision stops shell and cover prevents splash"));
  Wall->DestroyComponent();
  ClearTargets();SetActorLocation(LineOps.Site+FVector(-616,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  PC->SetControlRotation(FRotator(-9,0,0));
 }
 if(Tap(4.56f))Shot(TEXT("LineRelay"));
 Button(4.72f,EKeys::Gamepad_DPad_Right);
 if(Tap(4.85f)){Check(Chart&&Menu,TEXT("relay marker map"));Shot(TEXT("LineMap"));}
 Button(4.94f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(5.1f)){
  SetActorLocation(LineOps.Site+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  TrialStep=P->Alloy;
 }
 if(Tap(6.05f)){
  Check(LineOps.Claim>.24f&&LineOps.Claim<.4f,TEXT("capture advances in zone"));
  SetActorLocation(LineOps.Site+FVector(-620,0,98),false,nullptr,ETeleportType::TeleportPhysics);
 }
 if(Tap(7.2f)){
  Check(LineOps.Claim<.24f&&LineOps.Claim>0,TEXT("leaving a relay decays progress"));
  SetActorLocation(LineOps.Site+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
 }
 if(Tap(10.3f)){
  Check(P->BeaconCount==1&&P->BeaconWave==P->Wave&&!LineOps.Present&&P->Alloy>=TrialStep+25&&LineOps.Rewards>0&&Relay>0,TEXT("sector relay rewards and closes"));
  Shot(TEXT("LineReward"));
 }
 if(Tap(10.55f)){
  Sector();Check(!LineOps.Present&&P->BeaconCount==1&&LineOps.Grenades.IsEmpty()&&LineOps.Cables.IsEmpty(),TEXT("retry forbids repeat relay"));
  ClearTargets();HasBoss=false;Target(5,FVector(1200,0,0),20);
  Damage(0,100);Check(P->EliteRewardWave==P->Wave,TEXT("first district elite claim"));
  const int Prior=P->Kills,Old=P->GunXP[P->Equipped];
  auto* Normal=DuplicateObject<UFluxSave>(P.Get(),GetTransientPackage());
  Normal->Kill();Normal->RollTome(false);
  Target(5,FVector(1130,0,0),20);Damage(0,100);
  bool SameLoot=Normal->Owned==P->Owned&&Normal->Rolls.Num()==P->Rolls.Num();
  for(int I=0;SameLoot&&I<P->Rolls.Num();I++)SameLoot=P->Rolls[I].Serial==Normal->Rolls[I].Serial;
  Check(SameLoot&&P->LastTomeSchool==Normal->LastTomeSchool&&P->LastTomeGrade==Normal->LastTomeGrade,TEXT("repeat district boss matches ordinary kill and tome rolls"));
  Check(P->Kills==Prior+1&&P->GunXP[P->Equipped]>=Old+20&&P->EliteRewardWave==P->Wave,TEXT("repeat boss retains standard kill rewards"));
 }
 Button(10.74f,EKeys::Gamepad_Special_Left);
 Button(10.88f,EKeys::Gamepad_DPad_Up);
 Button(11.04f,EKeys::Gamepad_DPad_Right);
 if(Tap(11.15f)){
  Check(Settings&&SettingsRow==7&&FMath::IsNearlyEqual(Tune[7],.50f),TEXT("controller vibration slider"));
  Shot(TEXT("LineRumble"));
 }
 Button(11.23f,EKeys::Gamepad_FaceButton_Right);
 for(int M=0;M<4;M++){
  const float At=11.46f+.59f*M;
  if(Tap(At)){
   Menu=true;Tree=false;Cursor=P->Owned.IndexOfByKey(128+M);StyleView=M==0?2:M==1?1:M==2?4:6;
   InspectYaw=-7;DisplayStyle(128+M);
   Check(DisplayGun->GetNumSections()>0,TEXT("finish studio mesh"));
  }
  if(Tap(At+.35f))Shot(FString::Printf(TEXT("LineStudio%d"),22+M));
  if(Tap(At+.49f)){HideStyle();Menu=false;}
 }
 const TCHAR* Districts[]={TEXT("Lantern Court"),TEXT("Floodgate"),TEXT("Dry Dock"),TEXT("Helix Station"),TEXT("Archive"),TEXT("Furnace Mile"),TEXT("Sky Garden"),TEXT("Relay Keep")};
 for(int I=0;I<8;I++){
  const float At=14.f+1.36f*I;
  if(Tap(At)){
   P->CacheWave=P->DistrictWave=0;
   for(P->Wave=1;P->Wave<=900;P->Wave++)
    if(FluxRun::SummitSlot(Seed,P->Wave)==INDEX_NONE&&FluxFreshDistrictName(Seed,P->Wave)==Districts[I])break;
   Sector();Spawn=999;ClearTargets();BossPending=false;
   Check(District==Districts[I]&&P->Wave<=900&&FluxObjectiveSites(GetWorld()).Num()==5,Districts[I]);
   GetCharacterMovement()->DisableMovement();
   SetActorLocation(FVector(-2330,-2010,1780),false,nullptr,ETeleportType::TeleportPhysics);
   PC->SetControlRotation(FRotator(-22,37,0));
   Weapon->SetHiddenInGame(true,true);
   if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
  }
  if(Tap(At+.51f))Shot(FString::Printf(TEXT("LineDistrict%d"),24+I));
  if(Tap(At+.57f)||Tap(At+1.06f)){
   const bool Before=Tap(At+.57f);
   const auto* Atrium=FluxMap(GetWorld()).FindByPredicate([](const FFluxMapRect& R){
    return R.Kind==2&&R.Half.X>1730&&R.Half.Y>1730;
   });
   Check(Atrium!=nullptr,TEXT("large courtyard interior exists"));
   if(Atrium){
    const FVector Center=Atrium->Center;
    int Sight=0,Sill=0,PawnBlockers=0;
    for(int N=0;N<4;N++){
     const FVector Dir=FRotator(0,90*N,0).Vector();
     const auto Blocked=[&](float Z,ECollisionChannel Channel){
      return GetWorld()->LineTraceTestByChannel(Center+Dir*1490+FVector(0,0,Z),Center+Dir*1860+FVector(0,0,Z),
       Channel,FCollisionQueryParams(NAME_None,false,this));
     };
     if(Blocked(183,ECC_Visibility))Sight|=1<<N;
     if(Blocked(83,ECC_Pawn))Sill|=1<<N;
     if(Blocked(183,ECC_Pawn))PawnBlockers|=1<<N;
    }
    Check(FPlatformMath::CountBits64(uint64(Sight))==1&&FPlatformMath::CountBits64(uint64(Sill))==2&&PawnBlockers==0,
     TEXT("one firing blind closed, no moving pawn blocker"));
    if(Before){
     TrialStep=Sight;
     const int Orientation=(Sill&1)?90:0;
     const FVector LaneAxis=FRotator(0,Orientation,0).Vector();
     const FVector Across=LaneAxis.RotateAngleAxis(90,FVector::UpVector);
     SetActorLocation(Center-LaneAxis*1070+Across*52+FVector(0,0,133),false,nullptr,ETeleportType::TeleportPhysics);
     PC->SetControlRotation(FRotator(4,Orientation+(I%2?29:-23),0));
     TickArena(GetWorld(),4.63f);
    }else{
     Check(Sight!=TrialStep&&TrialStep!=0&&((Sight|TrialStep)==Sill),TEXT("live sight trace reverses behind the other shutter"));
     Shot(FString::Printf(TEXT("LineAtrium%d"),24+I));
    }
   }
  }
 }
 if(Tap(25.12f)){
  const FString Original=FluxDistrictName(LayoutSeed,true);
  P->CacheWave=P->Wave;P->DistrictWave=0;P->CacheMask=3;
  Sector();
  Check(District==Original&&P->CacheMask==3&&P->DistrictWave==0,TEXT("legacy district preserves map and caches"));
  const int Old=P->Wave;P->Wave++;Sector();
  Check(P->DistrictWave==Old+1&&P->CacheWave==P->Wave&&P->CacheMask==0,TEXT("next sector allows new layouts"));
  // End-of-trial only, after the district gallery. No map geometry in this high lane.
  {
   TGuardValue<TObjectPtr<UFluxSave>> KeepProfile(P,P);
   TGuardValue<bool> KeepPending(SavePending,SavePending);
   TGuardValue<bool> KeepPractice(Practice,false);
   LineOps.Present=false;
   auto CreditCase=[&](int32 SupplyType,bool Warden,bool Head,int32 Expected,const TCHAR* Label){
    ClearTargets();
    P=NewObject<UFluxSave>(GetTransientPackage());
    P->Owned.AddUnique(129);P->Owned.AddUnique(130);P->GunXP.SetNumZeroed(P->GunCount());
    // LV1 avoids the unrelated duplicate-drop mastery bonus. Simulate the seventh warden.
    P->Wave=Warden?32:3;P->BossKills=Warden?6:0;P->BountyWave=P->Wave;
    HasBoss=Warden;Anomaly=Head?5:0;
    const bool Barrel=SupplyType>=0;
    const FVector Site(0,0,8200);
    Target(Warden?5:0,Site+FVector(0,Barrel?610:0,0),1.f);
    auto& Enemy=Bots.Last();
    Enemy.Scale=1;Enemy.Lift=0;Enemy.Enraged=Warden;
    const int32 SupplyCount=Supplies.Num();
    if(Barrel)Supplies.Add({GetWorld()->SpawnActor<AActor>(),Site,SupplyType,0});
    // Barrel victim is outside the shell's 450 cm splash but within 760 cm of the barrel.
    const FVector Origin=Site+FVector(-650,0,Barrel?57:Head?180:84);
    P->Equip(129);Ammo=P->Magazine()-1;
    LineOps.Launch(*this,Origin,FVector::ForwardVector,Origin);
    P->Equip(130);Ammo=P->Magazine();
    for(int Step=0;Step<10&&!LineOps.Grenades.IsEmpty();++Step)LineOps.Tick(*this,1.f/45);
    if(Warden){
     UE_LOG(LogTemp,Display,TEXT("Breakline delayed Warden launcher=%d equipped=%d paid=%d grade=%d"),
      P->GunXP[129],P->GunXP[130],int32(BossPact.Paid),BossPact.Grade);
     Check(BossPact.Paid&&BossPact.Defeated&&!BossPact.Score.Clean()&&BossPact.Grade==3&&
       BossPact.Report.Contains(TEXT("+120 mastery")),TEXT("separate Warden pact credited to the launcher"));
    }
    Check(LineOps.Grenades.IsEmpty()&&Supplies.Num()==SupplyCount&&Bots.IsEmpty()&&P->Kills==1&&
          P->Equipped==130&&P->GunXP[129]==Expected&&P->GunXP[130]==0&&
          (!Warden||(P->BossKills==7&&P->LastRewardedBossWave==32&&P->EliteRewardWave==32)),Label);
   };
   CreditCase(0,false,false,20,TEXT("post-swap explosive crate pays launcher"));
   CreditCase(1,false,false,20,TEXT("post-swap stun crate pays launcher"));
   CreditCase(-1,false,true,60,TEXT("post-swap anomaly headshot pays launcher 20 + 40"));
   CreditCase(-1,true,false,260,TEXT("post-swap launcher receives kill 20 + seventh Warden 120 + pact 120"));
   ClearTargets();Target(5,FVector(0,0,8200));
   auto& BossTarget=Bots[0];BossTarget.Enraged=true;BossTarget.Scale=1;BossTarget.Lift=0;
   P->Equip(129);P->Rolls.SetNum(P->GunCount());
   auto& R=P->Rolls[129];R.Quality=5;R.Primary=1;R.FirstValue=10;R.Secondary=0;R.SecondValue=18;
   Ammo=P->Magazine()-1;Aim=0;
   const FVector High(-750,0,8285);
   LineOps.Launch(*this,High,FVector::ForwardVector,High);
   if(LineOps.Grenades.Num()==1){
    const auto FiredShot=LineOps.Grenades[0];
    const float Expected=FiredShot.Power*FiredShot.Shot.S.Stunned*P->HitBonus(false,true,true,1.f,0.f,703,Ammo);
    R.Secondary=6;
    Check(P->HitBonus(false,true,true,1.f,0.f,703,Ammo)>FiredShot.Shot.HitBonus(false,true,true,1.f,0.f,703,Ammo),
     TEXT("substituting a boss affix changes future shots"));
    P->Equip(130);Ammo=P->Magazine();
    for(int Step=0;Step<10&&!LineOps.Grenades.IsEmpty();++Step)LineOps.Tick(*this,1.f/45);
    Check(LineOps.Grenades.IsEmpty()&&Bots.Num()==1&&FMath::Abs(Bots[0].Max-Bots[0].HP-Expected)<.05f,
     TEXT("airborne round keeps original offensive stats instead of stacking a second affix"));
   }else Check(false,TEXT("delayed shot spawned"));
  }
  UE_LOG(LogTemp,Display,TEXT("Breakline complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
