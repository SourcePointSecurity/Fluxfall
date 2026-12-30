#include "Field.h"
#include "Hero.h"
#include "Campaign.h"
#include "Arena.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void AField::EclipseTest(float Previous){
#if !UE_BUILD_SHIPPING
 auto Tap=[&](float T){return Previous<T&&Clock>=T;};
 auto* PC=CastChecked<APlayerController>(Controller);
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Eclipse FAILED %s"),What);}
  else UE_LOG(LogTemp,Display,TEXT("Eclipse OK %s"),What);
 };
 auto Button=[&](float T,FKey K){
  if(Tap(T)||Tap(T+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Tap(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Shot=[&](FString Id){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Id+TEXT(".png")),false,false);
 };
 auto Scenario=[&](int Type,int Gun){
  Sector();Spawn=999;Left=8;BossPending=false;
  for(auto& E:Bots)E.Actor->Destroy();
  Bots.Reset();AddBot(Type);
  FHostile& Target=Bots[0];Target.Pos=FVector(Type>22?1080:715,0,0);
  Target.Attack=99;Target.HP=Target.Max=200000;Target.Lock=GetActorLocation();
  P->Equip(Gun);Equip();Swap=0;
  PC->SetControlRotation(FRotator(Type>=23?5:0,0,0));
 };
 Ready=true;Spawn=999;HP=P->MaxHP();
 if(Tap(.1f)){
  P->Level=300;P->Alloy=9000;P->Shards=9;P->StyleBits=4095;
  for(int I=0;I<P->GunCount();I++)P->Owned.AddUnique(I);
  P->Equip(80);P->AwardMastery(200000);
  Check(P->GunLevel(80)>=128&&P->SignatureTier(80)==10,TEXT("MK 128 signature"));
  P->Hero=6;P->Wave=4;Scenario(0,80);
  Check(Badge->GetNumSections()>0,TEXT("Rook badge"));
  for(int I=0;I<6;I++)Crew::Learn(P,I);
 }
 const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,L=EKeys::Gamepad_LeftThumbstick;
 Button(.28f,EKeys::Gamepad_DPad_Left);
 if(Tap(.44f)){Check(HeroPage&&P->Hero==6,TEXT("Rook page"));Shot(TEXT("Rook"));}
 Button(.57f,B);Button(.74f,B);
 Button(.92f,EKeys::Gamepad_DPad_Down);
 if(Tap(1.1f)){Check(PowerTime>6&&Shield>=55,TEXT("Aegis activation"));Bolt(GetActorLocation()+FVector(320,0,0),GetActorLocation(),780,21);}
 if(Tap(1.17f)){Check(Bolts.IsEmpty()&&Shield>=60&&Bots[0].HP<Bots[0].Max,TEXT("returned projectile"));Shot(TEXT("Aegis"));}
 if(Tap(1.43f)){P->Hero=7;Scenario(0,81);for(int I=0;I<6;I++)Crew::Learn(P,I);}
 Button(1.6f,EKeys::Gamepad_DPad_Left);
 if(Tap(1.76f)){Check(HeroPage&&Badge->GetNumSections()>0,TEXT("Iris page"));Shot(TEXT("Iris"));}
 Button(1.91f,B);Button(2.07f,B);Button(2.22f,EKeys::Gamepad_DPad_Down);
 if(Tap(2.35f)){Check(Bots[0].Disrupt>0&&Bots[0].HP<Bots[0].Max,TEXT("well damage"));Shot(TEXT("Tidal"));}
 if(Tap(2.52f)){PowerTime=.005f;}
 if(Tap(2.61f))Check(Bots[0].Stun>0,TEXT("well collapse stun"));
 for(int K=0;K<2;K++){
  float T=2.8f+K*1.48f;
  if(Tap(T)){
   P->Wave=K?7:2;P->Skins[82+K]=K?7:3;Scenario(23+K,82+K);
   Check(Bots[0].Boss()&&Bots[0].Flying()==(K==0)&&CastChecked<UProceduralMeshComponent>(Bots[0].Core)->GetNumSections()>0,TEXT("new boss mesh"));
  }
  if(Tap(T+.49f)){
   Shot(K?TEXT("Citadel"):TEXT("Eclipse"));
   EnemyAttack(Bots[0]);
   Check(K?(Zones.Num()==9&&Zones.Last().Wave):(Zones.Num()==7&&Bolts.Num()==7),TEXT("boss first signature"));
  }
  if(Tap(T+.75f)){Shoot();Shot(K?TEXT("Fault"):TEXT("Umbra"));}
  if(Tap(T+.92f)){
   const int Before=Zones.Num();
   Damage(0,110000);
   if(!K){
    Check(Bots[0].Enraged&&Zones.Num()==Before&&Before==7&&Zones.Last().Umbra&&
          Bots[0].Attack>=.28f&&Bots[0].Pattern%3==0,TEXT("enrage queues a telegraphed volley"));
    ClearHazards();EnemyAttack(Bots[0]);
    Check(Zones.Num()==10&&Zones.Last().Umbra&&Bolts.Num()==7,TEXT("enraged fan and complete spiral"));
   }else Check(Bots[0].Enraged&&Zones.Num()>15,TEXT("enraged fault line"));
   int OldCount=Bolts.Num();EnemyAttack(Bots[0]);Check(K?Bots[0].Dash>0:Bolts.Num()>OldCount,TEXT("alternate attack"));
  }
 }
 if(Tap(5.85f)){P->Wave=8;Scenario(0,80);P->Hero=6;BadgeSwap();}
 Button(6.05f,EKeys::Gamepad_Special_Right);Button(6.22f,L);Button(6.4f,EKeys::Gamepad_LeftShoulder);Button(6.58f,EKeys::Gamepad_LeftShoulder);Button(6.76f,A);
 if(Tap(6.9f)){
  Check(ForgeRow==18&&P->Roll(80).Engraving==1,TEXT("gamepad engraving"));
  Shot(TEXT("Engraving"));
 }
 Button(7.03f,B);Button(7.18f,EKeys::Gamepad_RightShoulder);
 Button(7.36f,L);Button(7.53f,L);Button(7.7f,L);Button(7.87f,A);
 if(Tap(8.03f)){
  Check(Tree&&Node==45&&P->ArtRank(80,0)==1,TEXT("weapon skill controller purchase"));Shot(TEXT("WeaponArts"));
 }
 Button(8.2f,B);Button(8.38f,B);
 for(int J=0;J<4;J++){
  const float T=8.6f+J*.96f;
  if(Tap(T)){
   // A pool crest can create a valid new flare between the load and the
   // first gunshot. Prove retirement by component identity on every switch.
   Flare(GetActorLocation(),FLinearColor::White,12.f,1.f);
   TArray<TWeakObjectPtr<UStaticMeshComponent>,TInlineAllocator<56>> Old;
   for(const auto& FX:Flares)Old.Add(FX.Component);
   P->Wave=11+J;P->Skins[80+J]=J+4;Scenario(0,80+J);
   bool Retired=!Old.IsEmpty();
   for(const auto& PreviousSurface:Old){
    if(PreviousSurface.IsValid()&&PreviousSurface->IsRegistered())Retired=false;
    for(const auto& Active:Flares)if(PreviousSurface==Active.Component)Retired=false;
   }
   Check(Retired,TEXT("effect teardown"));
   AddBot(2);Bots[1].Pos=FVector(1120,J==0?160:0,0);Bots[1].Attack=50;Bots[1].HP=Bots[1].Max=200000;
   for(auto& Enemy:Bots)Enemy.Stun=1;
   Check(P->Gun().Model==18+J&&Weapon->GetNumSections()>0&&ReloadMag->GetNumSections()>0,TEXT("weapon parts"));
  }
  if(Tap(T+.43f)){
   auto LiveSurfaces=[&](){
    int Count=0;
    for(const FCorona& FX:Flares)if(FX.Age<FX.Duration&&IsValid(FX.Component)&&FX.Component->IsRegistered())++Count;
    return Count;
   };
   const int BeforeShot=LiveSurfaces();
   const FVector From=Bots[0].At(120);
   if(J==1)Bots[0].Disrupt=.12f;
   if(J<=2)EclipseWeapon(18+J,FVector(0,0,102),FVector::ForwardVector,715,2000,From);
   if(J==1)Check(Bots[0].Pos.X>765&&Bots[0].Disrupt==.12f&&Bots[0].PushCD>0,TEXT("pressure independent of gravity well"));
   if(J!=1&&J!=3)Check(Bots[1].HP<Bots[1].Max,TEXT("secondary weapon damage"));
   if(J==2){
    float OldHP=Bots[1].HP;
    EclipseWeapon(20,FVector(0,0,102),FVector::ForwardVector,715,850,From);
    Check(Bots[1].HP==OldHP,TEXT("piercing cannot pass wall"));
   }
   Shoot();Check(LiveSurfaces()>BeforeShot,TEXT("energy surface spawned"));
   Shot(FString::Printf(TEXT("Arms%d"),18+J));
  }
  if(J==3&&Clock>=T+.47f&&Clock<T+.81f)Firing=true;
  if(J==3&&Tap(T+.86f))Check(BarrelAngle>0&&Heat>0,TEXT("rotary inertia"));
 }
 if(Tap(12.54f)){
  for(int K=0;K<70;K++)Flare(GetActorLocation()+FVector(390,100,0),FLinearColor::White,1,.07f);
  Check(Flares.Num()==56,TEXT("optics cap"));
 }
 if(Tap(12.86f)){
  Check(!Flares.ContainsByPredicate([](const FCorona& Entry){return Entry.Age<Entry.Duration;}),TEXT("optics lifetime"));
  P->Wave=30;Scenario(24,82);HasBoss=true;
  Damage(0,400000);
  Check(Bots.Num()==1&&Bots[0].Enraged&&Bots[0].HP==Bots[0].Max*.5f,TEXT("late warden phase survives overkill"));
 }
 if(Tap(13.04f)){
  P->Wave=30;Scenario(0,81);Anomaly=5;BossPending=false;Left=0;
  const int Old=P->GunXP[81];Damage(0,400000,true);
  Check(P->GunXP[81]>=Old+60,TEXT("precision district bounty"));
 }
 if(Tap(13.15f)){
  Check(Clear&&P->Wave==31&&P->GunXP[81]>=360,TEXT("chapter rewards on clear"));
  P->Wave=31;Scenario(0,81);Anomaly=7;AddBot(1);
  Bots[1].Pos=FVector(805,0,0);Bots[0].Stun=1;Damage(0,400000);
  Check(Bots[0].Stun>1,TEXT("frost propagation"));
 }
 for(int Index=0;Index<8;Index++){
  const float T=13.4f+Index*.89f;
  const TCHAR* Plans[]={TEXT("Aster Yard"),TEXT("Railhead"),TEXT("Aqueduct"),TEXT("Reliquary"),TEXT("Windfarm"),TEXT("Sunken Court"),TEXT("Signal Hill"),TEXT("Halo")};
  if(Tap(T)){
   // A Summit encounter can replace the first appearance of this district.
   constexpr int Limit=3*FluxDistrictCount;
   for(P->Wave=1;P->Wave<=Limit;P->Wave++)
    if(FluxRun::SummitSlot(Seed,P->Wave)==INDEX_NONE&&FluxFreshDistrictName(Seed,P->Wave)==Plans[Index])break;
   Sector();Spawn=999;
   Check(P->Wave<=Limit&&District==Plans[Index],Plans[Index]);
   for(auto& Unit:Bots){Unit.Stun=9;Unit.Attack=99;}
   GetCharacterMovement()->DisableMovement();
   SetActorLocation(FVector(-2450,-1850,1870),false,nullptr,ETeleportType::TeleportPhysics);
   PC->SetControlRotation(FRotator(-21,32,0));
   Weapon->SetHiddenInGame(true,true);
   if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
   Toast=District.ToUpper();ToastTime=2;
  }
  if(Tap(T+.67f))Shot(FString::Printf(TEXT("Vista%d"),Index+1));
 }
 if(Tap(20.72f)){
  UE_LOG(LogTemp,Display,TEXT("Eclipse complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));FPlatformMisc::RequestExit(false);
 }
#endif
}
