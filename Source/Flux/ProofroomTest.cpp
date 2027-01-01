#include "Field.h"
#include "ProofroomArena.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxProofWindow,"Flux.Proofroom.Score",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FFluxProofWindow::RunTest(const FString& Parameters)
{
 for(int32 Hz:{20,30,60,120,144}){
  FProofScore S;S.Hit(50,true);S.Round();S.Step(1);
  TestTrue(TEXT("No pre-roll"),S.Damage==0&&S.Elapsed==0&&S.Shots==0);
  S.Started=true;
  S.Round();S.Contact(true);S.Contact(false);S.Round();
  S.Hit(10,false);S.Hit(12,true);
  for(int32 I=0;I<Hz*10;++I){
   S.Step(1.f/Hz);
   if(I+1==Hz){S.Hit(4,false);S.Hit(8,true);}
   if(I+1==Hz*10-1)S.Hit(6,false);
  }
  S.Hit(100,true);S.Round();S.Contact(true);
  TestTrue(TEXT("Exact half-open windows"),S.Elapsed==10.&&S.Burst==22&&S.Damage==40&&S.Rate()==4&&S.Spells==20);
  TestTrue(TEXT("Only one direct per round"),S.Hits==1&&S.Crits==1&&S.Shots==2&&S.Accuracy()==50.);
 }
 FProofScore Low,High;
 Low.Damage=90.3;High.Damage=91.7;
 TestTrue(TEXT("Distinct fractional results match the comparison"),
  Low.RateLabel()==TEXT("9.0")&&High.RateLabel()==TEXT("9.2")&&
  FMath::IsNearlyEqual(High.DisplayRate()-Low.DisplayRate(),.2)&&FMath::IsNearlyEqual(Low.Rate(),9.03));
 FProofScore C;C.Started=C.Interrupted=true;C.Step(.05f);C.Hit(1000,true);C.Round();
 TestTrue(TEXT("Abort is terminal"),C.Elapsed==0&&C.Damage==0&&C.Shots==0);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxProofLanes,"Flux.Proofroom.Lanes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FFluxProofLanes::RunTest(const FString& Parameters)
{
 FProofSetup S;
 for(int32 I=0;I<4;++I)for(int32 J=0;J<3;++J){
  S.Lane=I;S.Distance=J;
  TestTrue(TEXT("Lane target count"),S.Count()==(I>=2?3:1));
  TestTrue(TEXT("Stationary reference at start"),S.Location(S.Count()/2,0).Equals(FVector(S.Meters()*100.,0,0)));
  for(int32 N=0;N<S.Count();++N)for(int32 K=0;K<100;++K){
   const auto V=S.Location(N,K*.1);
   if(V.X<200||V.X>3450||FMath::Abs(V.Y)>450||V.Z!=0)return false;
   if(I==2&&V.Y!=0)return false;
  }
  TestTrue(TEXT("Only strafe changes over time"),S.Location(0,0).Equals(S.Location(0,1))==(I!=1));
 }
 return true;
}
#endif

// -FluxTrial -FluxProofroom. The driver is reachable only via a synthetic profile.
// Observe the prior frame before AField consumes the controller events below.
void AField::ProofroomTest(float Previous)
{
#if !UE_BUILD_SHIPPING
 if(!Test||!TrialMode)return;
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxClassLab"))){
  extern void FluxClassLabTrial(AField&,float);
  FluxClassLabTrial(*this,Previous);return;
 }
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto Check=[&](bool Good,const TCHAR* Name){
  if(Good){UE_LOG(LogTemp,Display,TEXT("Proofroom OK %s"),Name);}
  else{TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Proofroom FAILED %s at %.2f elapsed %.4f slot=%d shots=%d hits=%d dmg=%.1f"),
    Name,Clock,Proof.Current.Elapsed,Proof.Slot,Proof.Current.Shots,Proof.Current.Hits,Proof.Current.Damage);}
 };
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 auto Button=[&](float At,FKey Key){
  if(Tap(At)||Tap(At+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Key,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,V,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto Bytes=[](UFluxSave* Data){TArray<uint8> Result;if(Data)UGameplayStatics::SaveGameToMemory(Data,Result);return Result;};
 static TArray<uint8> Original;
 static TWeakObjectPtr<UFluxSave> Profile;
 if(Tap(.10f)){
  Profile=P.Get();Original=Bytes(P.Get());Check(!Original.IsEmpty()&&!Ready&&!Practice,TEXT("synthetic title profile"));
 }
 Button(.25f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(.48f)){Check(Proof.Picker&&Proof.Loan,TEXT("title X opens loan selector"));Shot(TEXT("ProofEntry"));}
 Button(.70f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(.96f)){
  Check(Proof.Active&&Proof.Console&&Menu&&Practice&&Story.Get()==Profile.Get()&&P.Get()!=Profile.Get(),TEXT("isolated loan object"));
  Check(P->Owned.Num()==1400&&P->GunLevel(1399)==3&&P->Rarity(1399)==2&&P->GunLevel(1119)==3&&P->Rarity(1119)==2&&P->GunLevel(559)==3&&P->Rarity(559)==2&&P->GunLevel(183)==3&&P->Rarity(183)==2&&P->GunLevel(223)==3&&P->Rarity(223)==2&&P->GunLevel(271)==3&&P->Rarity(271)==2&&P->GunLevel(335)==3&&P->Rarity(335)==2&&P->GunLevel(447)==3&&P->Rarity(447)==2&&P->GunLevel(399)==3&&P->Rarity(399)==2&&P->SpellMK(0)==12&&P->RitualOwned(3)&&P->RitualOwned(4)&&P->RitualOwned(5),TEXT("uniform kit and all foci"));
  FString Error;const bool Valid=ProofroomOwner(GetWorld())&&VerifyProofroom(GetWorld(),Error);
  Check(Valid,TEXT("real deck, bank and target sightlines"));
  if(!Valid){UE_LOG(LogTemp,Error,TEXT("Proofroom world error %s"),*Error);}
  Shot(TEXT("ProofDesk"));
 }
 Axis(EKeys::Gamepad_RightTriggerAxis,(Clock>=1.14f&&Clock<1.66f)||(Clock>=1.90f&&Clock<12.10f)||(Clock>=13.35f&&Clock<23.58f)||(Clock>=26.20f&&Clock<26.58f));
 Axis(EKeys::Gamepad_LeftTriggerAxis,(Clock>=1.74f&&Clock<12.10f)||(Clock>=13.20f&&Clock<23.58f));
 Button(1.34f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(1.57f))Check(!Menu&&!Proof.Current.Started&&Proof.Current.Shots==0,TEXT("held trigger blocked through desk transition"));
 Button(2.19f,EKeys::Gamepad_LeftShoulder);
 if(Tap(2.37f))Shot(TEXT("ProofRange"));
 if(Tap(3.10f)){
  Check(Proof.Current.Shots>0&&Proof.Current.Hits>0&&Proof.Current.Spells>0&&Proof.Current.Casts==1&&Magic.Cooldown[0]>0,TEXT("gun, spell and cooldown live"));
  Check(P->SpellProgress(0)==0&&P->GunXP[0]==180&&P->Kills==0&&P->Roll(0).PrecisionXP==0,TEXT("no rank or progression drift"));
 }
 if(Tap(12.25f)){
  Check(Proof.Current.Done&&Proof.Current.Elapsed==10&&Proof.Current.Damage>Proof.Current.Burst&&Proof.Current.Burst>0,TEXT("ten-second result includes reload"));
  Check(ProofKits.Num()==2&&ProofKits[0]&&ProofKits[0]!=P&&Proof.Runs[0].Score.Damage==Proof.Current.Damage,TEXT("slot A snapshot and totals"));
  const double Old=Proof.Current.Damage;
  if(Bots.Num())Damage(0,12345678);
  Check(Proof.Current.Damage==Old&&Bots.Num()==1&&Bots[0].HP==Bots[0].Max&&P->Kills==0,TEXT("post-limit overkill cannot kill or score"));
 }
 Button(12.42f,EKeys::Gamepad_DPad_Right);
 Button(12.65f,EKeys::Gamepad_FaceButton_Left);
 Button(12.85f,EKeys::Gamepad_RightShoulder);
 Button(13.05f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(13.23f))Check(Proof.Slot==1&&P->Gun().Model==1&&!Menu&&Magic.Cooldown[0]<=0&&Ammo==P->Magazine(),TEXT("fresh B kit changes weapon and resets resources"));
 Button(13.71f,EKeys::Gamepad_LeftShoulder);
 Button(23.76f,EKeys::Gamepad_DPad_Right);
 if(Tap(24.00f)){
  Check(Proof.Console&&Proof.Runs[0].Score.Done&&Proof.Runs[1].Score.Done&&Proof.Runs[1].Gun!=Proof.Runs[0].Gun&&
      Proof.Runs[1].Setup.Same(Proof.Runs[0].Setup)&&Proof.Runs[1].Score.Hits>0,TEXT("paired controller comparison"));
  Shot(TEXT("ProofCompare"));
 }
 Button(24.20f,EKeys::Gamepad_FaceButton_Left);
 Button(24.41f,EKeys::Gamepad_FaceButton_Top);
 if(Tap(24.62f)&&Proof.Active){
  Check(!Menu&&Proof.Slot==0&&!Proof.Current.Started&&ProofKits.Num()==2&&ProofKits[0]&&Bytes(P.Get())==Bytes(ProofKits[0].Get()),TEXT("recall restores exact A profile"));
  const double Old=Proof.Runs[0].Score.Damage;
  Shoot();P->CycleCatalyst(0);Store();
  Check(!ProofPending&&Proof.Pending&&Proof.Current.Interrupted&&Proof.Runs[0].Score.Damage==Old,TEXT("edits cancel unfinished run only"));
 }
 Button(24.84f,EKeys::Gamepad_DPad_Right);
 Button(25.02f,EKeys::Gamepad_DPad_Down);
 Button(25.19f,EKeys::Gamepad_DPad_Left);
 Button(25.35f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(25.56f)&&Proof.Active){
  Check(Proof.Setup.Lane==1&&Proof.Setup.Meters()==6&&!Menu,TEXT("controller selects strafe at six metres"));
  Shoot();Simulate(.045f);
  Check(Bots.Num()==1&&Bots[0].Pos.Y>10,TEXT("moving target follows measured time"));
  auto Lane=[&](int GunId,int Pattern,int Range){
   P->Equip(GunId);Proof.Setup.Lane=Pattern;Proof.Setup.Distance=Range;Proof.Restart(*this);Aim=1;
  };
  auto Advance=[&](int Frames){for(int I=0;I<Frames;++I)Simulate(1.f/60);};
  Lane(2,0,0);Shoot();
  Check(P->Gun().Pellets>1&&Proof.Current.Hits==1&&Proof.Current.Shots==1&&Proof.Current.Damage>P->Damage()*2,TEXT("pellets pool damage and only one contact"));
  Lane(152,2,1);
  const int PriorBoltHits=Vector.Hits[0];
  Shoot();Advance(23);
  Check(Vector.Hits[0]==PriorBoltHits+3&&Proof.Current.Shots==1&&Proof.Current.Hits==1&&Proof.Current.Accuracy()==100.,TEXT("one bolt through three targets"));
  Lane(129,3,1);
  const int Blasts=LineOps.Splash;
  Shoot();Advance(35);
  Check(LineOps.Splash==Blasts+2&&Proof.Current.Hits==1&&Proof.Current.Shots==1&&Proof.Current.Damage>P->Damage()*1.8,TEXT("grenade damage includes two splash targets"));
  Lane(129,0,2);Shoot();Proof.Current.Elapsed=9.99;Advance(60);
  Check(Proof.Current.Done&&Proof.Current.Damage==0&&Proof.Current.Shots==1&&Proof.Current.Hits==0&&LineOps.Grenades.IsEmpty(),TEXT("late grenade does not backdate its impact"));
  Lane(152,3,1);Shoot();Proof.Restart(*this);
  Check(Vector.Rounds.IsEmpty()&&!ProofPending&&!Proof.Current.Started&&Bots.Num()==3,TEXT("reset clears pending projectiles"));
 }
 if(Tap(25.93f))Shot(TEXT("ProofCluster"));
 Button(26.12f,EKeys::Gamepad_DPad_Right);
 Button(26.32f,EKeys::Gamepad_Special_Left);
 auto Home=[&](){return !Proof.Active&&!Ready&&!Practice&&!Story&&!ProofPending&&ProofKits.IsEmpty()&&P.Get()==Profile.Get()&&Bytes(P.Get())==Original&&!ProofroomOwner(GetWorld());};
 if(Tap(26.56f))Check(Home(),TEXT("loan exit leaves campaign bytes intact"));
 Button(26.78f,EKeys::Gamepad_FaceButton_Left);
 Button(26.98f,EKeys::Gamepad_DPad_Right);
 Button(27.20f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(27.40f)){
  Check(Proof.Active&&!Proof.Loan&&Proof.Console&&P.Get()!=Profile.Get()&&Story.Get()==Profile.Get()&&P->Owned.Num()==3&&P->SpellMK(0)==1,TEXT("my kit retains player ranks and ownership"));
  if(Proof.Active&&P.Get()!=Profile.Get()){
   P->GunXP[0]+=300;P->AwardSpellXP(1,100);P->Shards=8;P->Owned.AddUnique(182);Store();
   Check(Bytes(Story.Get())==Original&&Bytes(P.Get())!=Original,TEXT("nested equipment and spell edits cannot alias campaign"));
  }
 }
 Button(27.65f,EKeys::Gamepad_Special_Left);
 if(Tap(28.f)){
  Check(Home(),TEXT("my kit exit restores original pointer, bytes and world"));
  Original.Reset();Profile.Reset();
  UE_LOG(LogTemp,Display,TEXT("Proofroom complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
