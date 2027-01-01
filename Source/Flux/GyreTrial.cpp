#include "Field.h"
#include "BreakshoreRules.h"
#include "CausewayRules.h"
#include "GyreRules.h"
#include "ZephyrPlan.h"
#include "Kismet/GameplayStatics.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGyreCheck,"Flux.Zephyr.Receipts",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGyreCheck::RunTest(const FString&)
{
 using namespace Updraft;
 auto* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->Wave=22;
 for(int Mask=0;Mask<16;++Mask)
 {
  P->GyreSector=Mask?22:0;
  P->GyreMask=Mask;
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return TestTrue(TEXT("Transient write"),false);
  const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(!Copy||Read(Copy->Wave,Copy->GyreSector,Copy->GyreMask)!=Mask||
     Read(Copy->Wave+1,Copy->GyreSector,Copy->GyreMask)!=0)return TestTrue(TEXT("Sector receipt"),false);
  for(int I=0;I<=3;++I)
  {
   const auto Q=Offer(Mask,I);
   const int Next=Q.Bit|Mask;
   if((Q.Bit!=0)!=((Mask&(1<<I))==0)||Offer(Next,I).Bit||
      (Q.Complete!=(Count(Mask)==2&&Count(Next)==3)))
    return TestTrue(TEXT("A distinct payout per rooftop objective"),false);
  }
 }
 for(int X=0;X<165;++X)
 for(int Z=0;Z<208;++Z)
 {
  if(Touch(X,0,Z-70,Z+512,true)!=(X<=125&&Z>=38&&Z<=122)||Touch(X,0,Z-70,Z+512,false))
   return TestTrue(TEXT("Live airborne capsule contacts"),false);
 }
 TestFalse(TEXT("Step off the platform"),Touch(0,0,0,510,true));
 TestFalse(TEXT("Street under the target"),Touch(0,0,-580,0,true));
 TestFalse(TEXT("Corrupt field does not carry payment"),bool(Read(99,99,16)));
 return !HasAnyErrors();
}
#endif
#if !UE_BUILD_SHIPPING
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Set down an isolated pawn on a real upper floor. PlayerController drives
// every jump and the gap crossing. No teleport can contribute to a crossing.
void FluxGyreTrial(AField& F,float Previous)
{
 struct FTest
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Cases=0,Shots=0,Checks=0,XP=0,Alloy=0;
  float Takeoff=0;bool Flying=false;
  bool Closed=false;
 };
 static FTest R;
 if(Previous<=0||R.Owner.Get()!=&F){R=FTest{};R.Owner=&F;R.Profile=F.P.Get();}
 if(R.Closed)return;
 const float T=F.Clock;
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto* PC=Cast<APlayerController>(F.GetController());
 auto* Move=F.GetCharacterMovement();
 auto Finish=[&](bool OK){
  R.Closed=true;
  if(!OK||F.TrialFail)
  {
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Gyres complete FAIL t=%.2f cases=%d checks=%d shots=%d"),T,R.Cases,R.Checks,R.Shots);
  }
  else UE_LOG(LogTemp,Display,TEXT("Gyres complete PASS cases=%d checks=%d shots=%d"),R.Cases,R.Checks,R.Shots);
  FPlatformMisc::RequestExit(false);
 };
 if(!F.P||R.Profile.Get()!=F.P.Get()||F.TrialFail||!F.TrialMode||!F.Test||F.Practice||F.Proof.Active||F.Story||!PC||
    !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||T>160||
    (Capture&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Finish(false);return;}
 auto& P=*F.P;
 auto At=[&](float X){return Previous<X&&T>=X;};
 auto Key=[&](float X,FKey K,float Period=.08f)
 {
  if(At(X)||At(X+Period))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
    At(X)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](float Speed)
 {
  PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,
     Speed,T-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Why){
  ++R.Checks;
  if(OK)return true;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("Gyres FAIL %s t=%.3f plan=%d wave=%d mask=%d saved=%d flags=%d%d%d at=%s v=%s xp=%d alloy=%d"),Why,T,
   R.Cases,P.Wave,F.Roofline.Mask,P.GyreMask,int(F.Roofline.Line.Start),int(F.Roofline.Line.Left),int(F.Roofline.Line.Center),
   *F.GetActorLocation().ToCompactString(),*Move->Velocity.ToCompactString(),P.GunXP.IsValidIndex(0)?P.GunXP[0]-R.XP:-1,P.Alloy-R.Alloy);
  return false;
 };
 auto Snap=[&](const TCHAR* Tag)
 {
  if(!Capture||R.Cases%4)return;
  Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("previous shot"));
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   FString::Printf(TEXT("Gyres%d%s.png"),R.Cases/4,Tag),false,false);++R.Shots;
 };
 auto Settle=[&](){
  F.Spawn=225;F.Left=12;F.ToastTime=0;F.Firing=false;F.Swap=0;F.Ready=true;
  for(auto& B:F.Bots)B.Stun=90;
  F.HP=P.MaxHP();
 };
 auto Place=[&](const FVector& Feet,FVector Toward){
  Move->StopMovementImmediately();
  Move->SetMovementMode(MOVE_Walking);
  F.SetActorLocation(Feet+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),
   false,nullptr,ETeleportType::TeleportPhysics);
  FRotator Facing=(Toward-Feet).GetSafeNormal2D().Rotation();Facing.Pitch=-6;
  PC->SetControlRotation(Facing);
 };
 const FKey Jump=EKeys::Gamepad_FaceButton_Bottom;
 constexpr float Span=10.45f;
 if(T<.18f)return;
 if(R.Cases>=12){Finish(Check(R.Shots==(Capture?15:0),TEXT("complete capture")));return;}
 const int Card=R.Cases;
 const float Base=.18f+Card*Span;
 auto On=[&](float X){return At(X+Base);};
 const float S=T-Base;
 if(S<0)return;
 if(On(0))
 {
  int Seed=0,Wave=0;
  for(int D=762;D<1610&&!Seed;++D)
  for(int W=2;W<=119;++W)
  {
   if(W%4==0||Breakshore::Card(uint32(D)+uint32(W)*7919u,W)!=Zephyr::First+Card)continue;
   if(W>2&&FRandomStream(D^W^54321).RandRange(1,W>=17?7:4)==1)continue;
   Seed=D;Wave=W;break;
  }
  if(!Check(Seed>0,TEXT("find signed district")))return;
  F.Ready=true;
  P.Wave=Wave;F.Seed=P.CampaignSeed=Seed;P.JourneyId=1;
  P.Spec=Card%3;P.Hero=P.Equipped=0;P.Owned={0,1};
  P.CacheWave=P.TrekSeals=P.TrekGun=P.PeakAt=P.GyreSector=P.GyreMask=0;
  P.TrekHall=Driftbound::Hall(Wave);P.TrekPaid=P.TrekHall-1;P.TrekLane=Driftbound::Temper;
  F.Sector();Settle();
  if(!Check(F.Roofline.Visible()&&F.Roofline.Site==Card&&!F.Roofline.Mask&&P.GunXP.IsValidIndex(0)&&F.Trek.Mode(F)&&!F.Trek.Pending&&!F.Dead,TEXT("live rooftop")))return;
  R.XP=P.GunXP[0];R.Alloy=P.Alloy;
 }
 const auto* Site=FluxZephyr(F.GetWorld());
 if(!Site||Site->Id!=Card){Check(false,TEXT("district continuity"));return;}
 const int First=(Card+1)%3;
 Key(Base+.19f,EKeys::Gamepad_DPad_Right);
 Key(Base+.37f,EKeys::Gamepad_RightThumbstick);
 if(On(.51f)){Check(F.Chart,TEXT("map"));Snap(TEXT("Map"));}
 Key(Base+.67f,EKeys::Gamepad_FaceButton_Right);
 for(int J=0;J<3;++J)
 {
  const float A=.95f+1.84f*J;
  const int I=(First+J)%3;
  if(On(A))
  {
   if(!Check(!F.Chart&&F.Trek.Mode(F)&&!F.Trek.Pending&&!F.Dead,TEXT("back in play")))return;
   Place(Site->Seal[I]-FVector(0,0,166),Site->Seal[(I+1)%3]);
   F.Magic.Mana=0;
  }
  if(On(A+.23f))Check(Move->IsMovingOnGround()&&Updraft::Count(P.GyreMask)==J,TEXT("standing cannot pick up"));
  Key(Base+A+.34f,J==1?EKeys::SpaceBar:Jump);
  if(On(A+.73f))
  {
   if(!Check(Updraft::Count(P.GyreMask)==J+1&&(Site->CollectedMask&(1<<I))&&P.GyreMask==F.Roofline.Mask&&
      P.GyreSector==P.Wave&&F.Magic.Mana>=(J==2?49:19),TEXT("voluntary jump reaches ring and restores mana")))return;
   if(J!=1)Snap(J==0?TEXT("Lift"):TEXT("Set"));
  }
  if(On(A+1.44f))
  {
   Check(P.Alloy-R.Alloy==(J==2?56:(J+1)*8)&&P.GunXP[0]-R.XP==(J==2?180:(J+1)*20),TEXT("banked counters"));
   if(J==0)
   {
    const int Mask=P.GyreMask;
    F.Sector();Settle();
    const auto* Copy=FluxZephyr(F.GetWorld());
    if(!Check(Copy&&Copy->CollectedMask==Mask&&F.Roofline.Mask==Mask&&P.GyreMask==Mask,TEXT("build same district after retry")))return;
    F.Roofline.Pay(F,I,Copy->Seal[I]);
    Check(P.Alloy-R.Alloy==8&&P.GunXP[0]-R.XP==20,TEXT("reject duplicate after retry"));
    return;
   }
  }
 }
 if(On(6.65f)){
  const FVector Travel=(Site->Land-Site->Launch).GetSafeNormal2D();
  R.Takeoff=0;R.Flying=false;
  Place(Site->Launch-Travel*637.,Site->Land);
 }
 if(On(6.91f)){Check(Move->IsMovingOnGround(),TEXT("gap runway"));Snap(TEXT("Leap"));}
 // Drive to the runway marking. Acceleration depends on the build, so a
 // fixed time from a standing start is not a reliable jump trigger.
 const FVector Path=(Site->Land-Site->Launch).GetSafeNormal2D();
 const double Progress=FVector::DotProduct(F.GetActorLocation()-Site->Launch,Path);
 // Test mode suppresses held physical keyboard keys. Simulate the pad
 // sprint with the same thumbstick driving movement. The ring jumps above
 // also exercise the discrete Space key input.
 Key(Base+6.96f,EKeys::Gamepad_LeftThumbstick,2.02f);
 Axis(S>=7.f&&S<9.f&&Progress<915.?1.f:0.f);
 if(S>=7.f&&R.Takeoff==0&&Progress>=-28.){
  if(!Check(Move->IsMovingOnGround()&&Progress<=132.&&Move->Velocity.Size2D()>900.,TEXT("sprinting takeoff on marked runway")))return;
  R.Takeoff=T;
  UE_LOG(LogTemp,Display,TEXT("Gyres takeoff plan=%d time=%.3f progress=%.2f speed=%.2f"),Card,S,Progress,Move->Velocity.Size2D());
 }
 if(R.Takeoff>0){
  Key(R.Takeoff,Jump,.10f);
  if(Move->IsFalling()&&Progress>280.&&Progress<615.&&F.GetActorLocation().Z>630.)R.Flying=true;
 }
 if(On(9.31f))
 {
  UE_LOG(LogTemp,Display,TEXT("Gyres landing plan=%d flight=%d progress=%.2f height=%.2f"),Card,int(R.Flying),Progress,F.GetActorLocation().Z);
  if(!Check(R.Flying&&Move->IsMovingOnGround()&&Progress>=728.&&F.GetActorLocation().Z>=597.,TEXT("voluntary crossing reaches upper deck")))return;
  if(!Check(P.GyreMask==15&&F.Roofline.Mask==15&&P.Alloy-R.Alloy==68&&P.GunXP[0]-R.XP==225,TEXT("directed gap payout")))return;
  Snap(TEXT("Crossed"));
 }
 if(On(9.57f))
 {
  F.Sector();Settle();
  Check(F.Roofline.Mask==15&&P.GyreMask==15,TEXT("full retry receipt"));
  F.Roofline.Pay(F,3,F.GetActorLocation());
  Check(P.Alloy-R.Alloy==68&&P.GunXP[0]-R.XP==225,TEXT("one crossing per sector"));
 }
 if(On(10.23f))++R.Cases;
}
#endif
