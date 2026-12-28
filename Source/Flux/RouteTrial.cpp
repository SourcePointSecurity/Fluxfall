#include "Field.h"
#include "PolarGallery.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

#if !UE_BUILD_SHIPPING
namespace FluxRouteProbe
{
enum class EPhase : uint8 {
 Begin,Relay,RemoteMap,RemoteAccept,RemoteClose,Approach,LocalMap,Start,
 Expire,Windup,Branch,Finish,WaitClear,Complete,
 ToFoot,Foot,Ascend,Deck,Focus,Frost,Pack,Warning,Descend,Beyond
};

// Owned by one disposable -FluxTrial pawn. No retained world references.
struct FProbe {
 TWeakObjectPtr<AField> Owner;
 FFluxNav Guide;
 EPhase Phase=EPhase::Begin;
 FVector Last=FVector::ZeroVector,Anchor=FVector::ZeroVector;
 double Travel=0,LegStart=0;
 float Entered=0,ReleaseAt=0,AnchorTime=0,SideUntil=0;
 int32 Wave=1,PaidBefore=0,Target=INDEX_NONE,Stalls=0;
 bool Retried=false,SawImpact=false,SawCountdown=false;
 int32 UpMask=0,DownMask=0;
 FKey Held;
};
}
#endif

void AField::RouteTrial(float Previous)
{
#if !UE_BUILD_SHIPPING
 using EPhase=FluxRouteProbe::EPhase;
 using EStep=FRelayRun::EStep;
 static FluxRouteProbe::FProbe Run;
 const bool RampMode=FParse::Param(FCommandLine::Get(),TEXT("FluxRampTrial"));
 const TCHAR* Label=RampMode?TEXT("RampTrial"):TEXT("RouteTrial");
 if(!Test||!TrialMode||Practice||!P||P->CampaignSeed!=757||!Controller){
  UE_LOG(LogTemp,Error,TEXT("%s refused outside the disposable test campaign"),Label);
  FPlatformMisc::RequestExit(false);return;
 }
 auto* PC=CastChecked<APlayerController>(Controller);
 const FVector Here=GetActorLocation();
 if(Run.Owner.Get()!=this||Previous<=0){
  Run=FluxRouteProbe::FProbe{};
  Run.Owner=this;Run.Last=Run.Anchor=Here;
 }
 if(Run.Phase==EPhase::Complete)return;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto KeyEvent=[&](FKey Key,EInputEvent Event){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Event,FPlatformTime::Cycles64()));
 };
 if(Run.Held.IsValid()&&Clock>=Run.ReleaseAt){
  KeyEvent(Run.Held,IE_Released);Run.Held=FKey();
 }
 auto AxisEvent=[&](FKey Key,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,Clock-Previous,1,FPlatformTime::Cycles64()));
 };
 FVector Motion=FVector::ZeroVector;
 float LeftTrigger=0;
 auto Stop=[&](bool Success,const TCHAR* Why){
  if(Run.Phase==EPhase::Complete)return;
  if(Run.Held.IsValid())KeyEvent(Run.Held,IE_Released);
  Run.Held=FKey();Motion=FVector::ZeroVector;LeftTrigger=0;
  if(!Success||TrialFail){
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("%s complete FAIL %s phase=%d wave=%d t=%.2f at=%s speed=%.0f courier=%d remaining=%.2f"),
    Label,Why,int(Run.Phase),P->Wave,Clock,*Here.ToString(),GetVelocity().Size2D(),int(Courier.Step),Courier.Clock);
  }else{
   UE_LOG(LogTemp,Display,TEXT("%s complete PASS %s t=%.2f walked=%.1fm"),Label,Why,Clock,Run.Travel*.01);
  }
  Run.Phase=EPhase::Complete;
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Ok,const TCHAR* What){
  if(!Ok)Stop(false,What);
  else UE_LOG(LogTemp,Display,TEXT("%s OK %s t=%.2f"),Label,What,Clock);
  return Ok;
 };
 auto Tap=[&](FKey Key){
  if(Run.Held.IsValid()){Stop(false,TEXT("overlapping control edges"));return;}
  KeyEvent(Key,IE_Pressed);Run.Held=Key;Run.ReleaseAt=Clock+.067f;
 };
 auto Go=[&](EPhase Phase){
  if(Run.Phase==EPhase::Complete)return;
  Run.Phase=Phase;Run.Entered=Run.AnchorTime=Clock;Run.Stalls=0;
  Run.SideUntil=0;Run.Anchor=GetActorLocation();Run.LegStart=Run.Travel;
 };
 auto Prepare=[&](){
  // Hold one future spawn in reserve. Keep real movement, warnings, damage,
  // relay, map, timer, pickups and the actual sector completion path active.
  for(auto& B:Bots)if(B.Actor)B.Actor->Destroy();
  Bots.Reset();Spawn=999;Left=1;BossPending=false;
  Run.Guide=Nav;Run.Last=Run.Anchor=GetActorLocation();
  UE_LOG(LogTemp,Display,TEXT("%s district=%s wave=%d layout=%d"),Label,*District,P->Wave,LayoutSeed);
 };
 // World-space steering is expressed only through the left stick, in the
 // controller's current heading. No movement API or actor transform writes.
 auto Drive=[&](FVector Destination,double Radius){
  const double Gap=FVector::Dist2D(Here,Destination);
  if(Gap<Radius)return true;
  Run.Guide.Update(Destination);
  FVector Heading=Run.Guide.Direction(Here);
  if(Heading.IsNearlyZero()&&Gap<150.)Heading=(Destination-Here).GetSafeNormal2D();
  const FVector Side(-Heading.Y,Heading.X,0.);
  // Leave a few extra centimetres at door frames for capsule momentum.
  // Bias only if there is a free shoulder in the opposite direction.
  const FVector Ahead=Here+Heading*76.;
  const bool OpenR=Run.Guide.Walkable(Ahead+Side*61.);
  const bool OpenL=Run.Guide.Walkable(Ahead-Side*61.);
  if(OpenR!=OpenL)Heading=(Heading+Side*(OpenR?.32:-.32)).GetSafeNormal2D();
  if(FVector::DistSquared2D(Run.Anchor,Here)>85.*85.){
   Run.Anchor=Here;Run.AnchorTime=Clock;Run.Stalls=0;
  }
  if(Clock-Run.AnchorTime>.71f){
   Run.Anchor=Here;Run.AnchorTime=Clock;Run.SideUntil=Clock+.25f;
   ++Run.Stalls;
   UE_LOG(LogTemp,Display,TEXT("%s corner recovery %d at %s goal %s"),Label,Run.Stalls,*Here.ToString(),*Destination.ToString());
  }
  if(Clock<Run.SideUntil){
   const bool Right=OpenR!=OpenL?OpenR:(Run.Stalls&1)!=0;
   Heading=Side*(Right?1.:-1.);
  }
  const double Scale=Gap<250.?.51:(!OpenL||!OpenR)?.72:1.;
  Motion=Heading*Scale;
  return false;
 };
 const float Elapsed=Clock-Run.Entered;
 const bool Settled=Elapsed>=.18f&&!Run.Held.IsValid();
 Ready=true;
 Run.Travel+=FVector::Dist2D(Here,Run.Last);Run.Last=Here;
 auto Step=[&](){
  if(Dead||HP<=0||Clock>190.f||Elapsed>39.f){Stop(false,TEXT("dead or timeout"));return;}
  if(RampMode){
   if(Run.Phase==EPhase::Begin){
    if(Clock<.22f)return;
    // Choose deterministic districts through Sector(), never move the pawn to
    // a fixture. From each insertion traverse the streets on the controller.
    P->Wave=Run.Wave==1?30:35;
    PolarGallery::Restore44(*P);
    Sector();Prepare();Anomaly=0;
    if(!Check(Nav.Spans.Num()==2&&District==(Run.Wave==1?TEXT("Kestrel Dam"):TEXT("Saffron Viaduct"))&&
       Nav.Spans[0].Stretch==(Run.Wave==1?0.:1000.),TEXT("seeded terrain and district")))return;
    P->EquipSpell(0,2);P->EquipSpell(1,3);
    if(!Check(P->SpellSlot(0)==2&&P->SpellSlot(1)==3,TEXT("ice and wolf equipped")))return;
    Run.UpMask=Run.DownMask=0;
    Go(EPhase::ToFoot);return;
   }
   if(Nav.Spans.IsEmpty()){Stop(false,TEXT("missing deck"));return;}
   const auto& Span=Nav.Spans[0];
   const FVector Along=Span.Local(Here);
   const double Height=Highline::Floor(Nav.Spans,Here);
   const double Feet=Here.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
   const bool Grounded=GetCharacterMovement()->IsMovingOnGround();
   auto ProbeSurface=[&](double X){
    const FVector At=Span.At(X,0,0);
    FHitResult Contact;
    return GetWorld()->LineTraceSingleByChannel(Contact,At+FVector(0,0,642),At-FVector(0,0,40),
     ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&!Contact.bStartPenetrating&&
     Contact.ImpactNormal.Z>.93&&FMath::Abs(Contact.ImpactPoint.Z-Highline::Floor(Nav.Spans,At))<1.;
   };
   auto Rail=[&](double X){
    return GetWorld()->LineTraceTestByChannel(Span.At(X,0,510),Span.At(X,741,510),
     ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
   };
   // Include the physics floor and the controller-driven capsule in the
   // observations. A valid mathematical height alone cannot satisfy a bit.
   if(Run.Phase==EPhase::Ascend||Run.Phase==EPhase::Descend){
    const bool GoingUp=Run.Phase==EPhase::Ascend;
    if(FMath::Abs(Along.Y)>370.||FMath::Abs(Feet-Height)>38.){
     Stop(false,TEXT("capsule left the climb lane or penetrated terrain"));return;
    }
    if(Grounded&&Height>36.&&Height<324.&&FMath::Abs(Feet-Height)<14.){
     int32& Mask=GoingUp?Run.UpMask:Run.DownMask;
     Mask|=Height<130.?1:Height<235.?2:4;
    }
   }
   switch(Run.Phase){
   case EPhase::ToFoot:
    if(Drive(Span.At(-Span.Outer()-133.,0,0),62.))Go(EPhase::Foot);
    return;
   case EPhase::Foot:
    if(!Settled)return;
    if(!Check(Grounded&&Along.X<-Span.Outer()&&FMath::Abs(Feet)<12.&&Run.Travel>2600.,
      TEXT("walked from insertion to flat ramp foot")))return;
    if(!Check(ProbeSurface(0.)&&ProbeSurface(-Span.HalfDeck()-600.)&&ProbeSurface(Span.HalfDeck()+600.)&&
       Rail(270.)&&!Rail(-270.),TEXT("world traces match both inclines, deck and opposite firing shoulders")))return;
    Go(EPhase::Ascend);return;
   case EPhase::Ascend:
    if(Drive(Span.At(0,0,Highline::Rise),58.))Go(EPhase::Deck);
    return;
   case EPhase::Deck:
    if(!Settled)return;
    if(!Check(Run.UpMask==7&&Grounded&&FMath::Abs(Feet-Highline::Rise)<11.&&FMath::Abs(Along.X)<162.,
       TEXT("three grounded ascent bands and settled on deck")))return;
    {
     // One stationary hostile fixture on the crest. Retain ability targeting,
     // line tests, mana, wolf pursuit, hit accounting and floor projection.
     AddBot(0);
     auto& Dummy=Bots.Last();
     Dummy.Pos=Dummy.Prev=Span.At(368.,0,Highline::Rise);Dummy.Stun=30;Dummy.HP=Dummy.Max=30000;
     Dummy.Actor->SetActorLocation(Dummy.At(85));
     PC->SetControlRotation((Dummy.At(105)-Eye->GetComponentLocation()).Rotation());
     LeftTrigger=1;Go(EPhase::Focus);return;
    }
   case EPhase::Focus:
    LeftTrigger=1;
    if(!Settled)return;
    if(!Check(SpellAim,TEXT("controller spell modifier")))return;
    Tap(EKeys::Gamepad_LeftShoulder);Go(EPhase::Frost);return;
   case EPhase::Frost:
    LeftTrigger=1;
    if(Elapsed<.42f)return;
    if(!Check(Magic.Casts[2]==1&&Magic.Hits[2]>0&&Magic.DamageDone[2]>0&&Magic.StormTime>0&&
       FMath::Abs(Magic.StormAt.Z-(Highline::Rise+8.))<2.,TEXT("LT + LB landed storm and damaged raised target")))return;
    Tap(EKeys::Gamepad_RightShoulder);Go(EPhase::Pack);return;
   case EPhase::Pack:
    LeftTrigger=Elapsed<.22f?1.f:0.f;
    if(Elapsed<1.32f)return;
    if(!Check(Magic.Casts[3]==1&&Magic.ActiveWolves()>0&&Magic.Hits[3]>0&&Magic.DamageDone[3]>0&&
       FMath::Abs(Magic.WolfAt.Z-Highline::Rise)<2.,TEXT("LT + RB summoned and bit on raised floor")))return;
    Zone(Here,218,4,.43f);
    if(!Check(!Zones.IsEmpty()&&FMath::Abs(Zones.Last().Pos.Z-(Highline::Rise+6.))<2.,
       TEXT("warning projected onto elevated deck")))return;
    Go(EPhase::Warning);return;
   case EPhase::Warning:
    if(Elapsed<.61f)return;
    if(!Check(SinceHit<.35f&&Zones.IsEmpty(),TEXT("elevated warning damaged at expiry")))return;
    Go(EPhase::Descend);return;
   case EPhase::Descend:
    if(Drive(Span.At(Span.Outer()+132.,0,0),60.))Go(EPhase::Beyond);
    return;
   case EPhase::Beyond:
    if(!Settled)return;
    if(!Check(Run.DownMask==7&&Grounded&&Along.X>Span.Outer()&&FMath::Abs(Feet)<12.,
       TEXT("descended all three bands to opposite ground exit")))return;
    if(Run.Wave==1){Run.Wave=2;Go(EPhase::Begin);return;}
    Stop(true,TEXT("short and long crossings, deck traces, raised combat"));return;
   default:Stop(false,TEXT("invalid ramp phase"));return;
   }
  }
  switch(Run.Phase){
  case EPhase::Begin:
   if(Clock<.22f)return;
   if(!Check(P->Wave==Run.Wave&&!HasBoss&&LineOps.Present&&P->BeaconWave!=Run.Wave&&P->RoutesWon==Run.Wave-1,
     TEXT("ordinary sector with fresh relay")))return;
   Prepare();
   Courier.Offer(*this);
   if(!Check(Courier.Step==EStep::Hidden&&Courier.Pads.IsEmpty(),TEXT("no offer before the relay")))return;
   Go(EPhase::Relay);return;
  case EPhase::Relay:
   if(Courier.Step==EStep::Hidden){Drive(LineOps.Site,125.);return;}
   if(!Check(Courier.Step==EStep::Offer&&P->BeaconWave==Run.Wave&&!LineOps.Present&&
      Courier.Path.Valid()&&Courier.Path.Alternate>=0&&Courier.Path.Alternate!=Courier.Path.Via&&
      Courier.Stops.IsValidIndex(Courier.Path.Start)&&Courier.Stops.IsValidIndex(Courier.Path.Via)&&
      Courier.Stops.IsValidIndex(Courier.Path.Alternate)&&Courier.Stops.IsValidIndex(Courier.Path.Finish)&&
      !Courier.Inside(*this,Courier.Path.Start)&&Courier.Pads.Num()==1&&Run.Travel-Run.LegStart>1500.,
      TEXT("walked to relay and earned a two-branch offer")))return;
   Run.PaidBefore=P->TempestDraft().Sparks;
   Tap(EKeys::Gamepad_DPad_Right);Go(EPhase::RemoteMap);return;
  case EPhase::RemoteMap:
   if(!Settled)return;
   if(!Check(Chart&&Menu,TEXT("D-pad opens map")))return;
   Tap(EKeys::Gamepad_FaceButton_Bottom);Go(EPhase::RemoteAccept);return;
  case EPhase::RemoteAccept:
   if(!Settled)return;
   if(!Check(Chart&&Menu&&Courier.Step==EStep::Offer&&!Courier.Running(),TEXT("remote acceptance rejected")))return;
   Tap(EKeys::Gamepad_FaceButton_Right);Go(EPhase::RemoteClose);return;
  case EPhase::RemoteClose:
   if(!Settled)return;
   if(!Check(!Chart&&!Menu,TEXT("return to live movement")))return;
   Go(EPhase::Approach);return;
  case EPhase::Approach:
   if(!Drive(Courier.Stops[Courier.Path.Start],105.))return;
   if(!Check(Courier.Step==EStep::Offer&&Courier.Inside(*this,Courier.Path.Start),TEXT("walking onto pad alone is untimed")))return;
   Tap(EKeys::Gamepad_DPad_Right);Go(EPhase::LocalMap);return;
  case EPhase::LocalMap:
   if(!Settled)return;
   if(!Check(Chart&&Menu&&Courier.Inside(*this,Courier.Path.Start),TEXT("local map at start")))return;
   Tap(EKeys::Gamepad_FaceButton_Bottom);Go(EPhase::Start);return;
  case EPhase::Start:
   if(!Settled)return;
   if(!Check(!Menu&&!Chart&&Courier.Step==EStep::Fork&&Courier.Pads.Num()==2&&
      Courier.Clock>Courier.Limit-1&&Courier.Clock<Courier.Limit,TEXT("explicit start arms timer and both gates")))return;
   if(Run.Wave==1&&!Run.Retried){
    // Shorten just this one countdown. Tick and offer recovery stay real.
    Courier.Clock=.63f;Go(EPhase::Expire);return;
   }
   Run.Target=Run.Wave==1?Courier.Path.Via:Courier.Path.Alternate;
   Run.SawImpact=false;
   Zone(Here,232,4,.36f);
   Go(EPhase::Windup);return;
  case EPhase::Expire:
   if(Courier.Running()){
    Run.SawCountdown|=Courier.Clock<.36f;
    if(Elapsed>1.5f)Stop(false,TEXT("timer failed to expire"));
    return;
   }
   if(!Check(Run.SawCountdown&&Courier.Step==EStep::Offer&&Courier.Clock==0&&Courier.Branch==INDEX_NONE&&
      Courier.Hold==0&&Courier.Pads.Num()==1&&P->RouteRewardWave!=1&&P->RoutesWon==0&&
      P->TempestDraft().Sparks==Run.PaidBefore,TEXT("timeout restored start without payment")))return;
   Run.Retried=true;Go(EPhase::Approach);return;
  case EPhase::Windup:
   Run.SawImpact|=SinceHit<.19f;
   if(Elapsed<.61f)return;
   if(!Check(Run.SawImpact&&Zones.IsEmpty()&&Courier.Running()&&HP>0,TEXT("warning resolved during active run")))return;
   // Leave a second timed strike behind by moving off the start under power.
   Zone(Here,198,4,1.38f);Go(EPhase::Branch);return;
  case EPhase::Branch:
   if(Courier.Step==EStep::Fork){Drive(Courier.Stops[Run.Target],104.);return;}
   if(!Check(Courier.Step==EStep::Finish&&Courier.Branch==Run.Target&&Courier.Pads.Num()==1&&
      Run.Travel-Run.LegStart>2700.&&Zones.IsEmpty()&&SinceHit>Elapsed,
      Run.Wave==1?TEXT("primary linked after evading strike"):TEXT("alternate linked after evading strike")))return;
   // Empty the second arena while the last leg is live. Simulate() must
   // defer its clear until the character actually claims the finish.
   if(Run.Wave==2)Left=0;
   Run.PaidBefore=P->TempestDraft().Sparks;
   Go(EPhase::Finish);return;
  case EPhase::Finish:
   if(Courier.Step==EStep::Finish){
    if(Clear||Wait>0||P->Wave!=Run.Wave){Stop(false,TEXT("premature district clear"));return;}
    Drive(Courier.Stops[Courier.Path.Finish],103.);return;
   }
   if(!Check(Courier.Step==EStep::Won&&Courier.Pads.IsEmpty()&&P->RouteRewardWave==Run.Wave&&
      P->RoutesWon==Run.Wave&&P->TempestDraft().Sparks==Run.PaidBefore+2&&Run.Travel-Run.LegStart>2700.,
      TEXT("finish paid two sparks exactly once")))return;
   if(Run.Wave==2){
    if(!Check(Clear&&Wait>0&&P->Wave==3&&P->TempestDraft().PaidWave==2,TEXT("last dwell released clear and advanced sector")))return;
    Stop(true,TEXT("both controller branches, expiry, redeploy and clear"));return;
   }
   Sector();Prepare();
   Courier.Offer(*this);
   if(!Check(!LineOps.Present&&Courier.Step==EStep::Hidden&&!P->GrantRouteReward(false)&&
      P->RouteRewardWave==1&&P->RoutesWon==1&&P->TempestDraft().Sparks==Run.PaidBefore+2,
      TEXT("paid stamp survives redeploy and denies duplicate grant")))return;
   Left=0;Go(EPhase::WaitClear);return;
  case EPhase::WaitClear:
   if(Wait>0||Clear)return;
   Run.Wave=2;Run.Last=GetActorLocation();
   if(!Check(P->Wave==2&&P->RouteRewardWave==1,TEXT("second district retained first stamp")))return;
   Go(EPhase::Begin);return;
  default:Stop(false,TEXT("invalid test phase"));return;
  }
 };
 Step();
 const FVector Local=FRotator(0,PC->GetControlRotation().Yaw,0).UnrotateVector(Motion);
 auto Raw=[&](double V){
  if(FMath::Abs(V)<.002)return 0.f;
  return FMath::Sign(float(V))*(Tune[3]+float(FMath::Abs(V))*(1.f-Tune[3]));
 };
 AxisEvent(EKeys::Gamepad_LeftY,Raw(Local.X));
 AxisEvent(EKeys::Gamepad_LeftX,Raw(Local.Y));
 AxisEvent(EKeys::Gamepad_LeftTriggerAxis,LeftTrigger);
#endif
}
