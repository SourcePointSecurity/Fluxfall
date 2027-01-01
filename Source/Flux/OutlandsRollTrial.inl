// Isolated -FluxCoverRoll exercise. The first street is clear along +X.
// Use two separate low rails so the ordinary attach, control and capsule
// paths are exercised in both directions. Do not move the pawn after setup.
auto& Review=Run.Transfer;
const FVector Here=F.GetActorLocation();
const double Standoff=F.GetCapsuleComponent()->GetScaledCapsuleRadius()+9.;
const FVector FirstRail(740.,41.+Standoff,53.);
const FVector SecondRail=FirstRail+FVector(580.,0.,0.);
const FRotator Bearing(0.,90.,0.);
if(Tap(.69f))
{
    S.Breath=18.f;
    Run.Barricade=Replay::Rail(F);
    Run.Bulkhead=Replay::Rail(F);
    Run.Barricade->SetActorLocationAndRotation(FirstRail,Bearing);
    Run.Bulkhead->SetActorLocationAndRotation(SecondRail,Bearing);
    Replay::Place(F,FVector(FirstRail.X,0.,0.));
    PC.SetControlRotation(Bearing);
    if(!Check(!TryRoll(F,FVector::ForwardVector)&&!Rolling(),TEXT("open ground never starts a cover roll")))return;
}
Press(.96f,EKeys::Gamepad_FaceButton_Bottom);
if(Tap(1.24f))
{
    Review.First=Here;
    if(!Check(S.InCover&&S.Wall.Low()&&!Rolling()&&F.DashCD<=0.f&&S.Peek<=0.f,
              TEXT("Xbox A tucks against first transfer rail")))return;
    if(!Check(!TryRoll(F,FVector::ZeroVector)&&!TryRoll(F,FVector(.12,0,0))&&
              (Dodge(F,FVector::RightVector)|S.Wall.Normal)>.99,TEXT("neutral and stick drift preserve cover retreat")))return;
    {
        TGuardValue<float> Watching(S.Peek,.15f);
        if(!Check(!TryRoll(F,FVector::ForwardVector),TEXT("exposed shoulder retains ordinary dodge")))return;
    }
    {
        TGuardValue<bool> BlockedInput(S.Release.Fenced,true);
        if(!Check(!TryRoll(F,FVector::ForwardVector),TEXT("controller fence rejects a cover transfer")))return;
    }
    Run.Barricade->SetActorScale3D(FVector(.82,16.,1.06));
    if(!Check(!TryRoll(F,FVector::ForwardVector),TEXT("unbroken wall never becomes its own roll destination")))return;
    Run.Barricade->SetActorScale3D(FVector(.82,4.,1.06));
    // A low beam clears the belt-height ray but fails the capsule sweep.
    auto* Beam=Replay::Rail(F);
    Beam->SetActorScale3D(FVector(.5,4.,.18));
    Beam->SetActorLocation(FVector(FirstRail.X+287.,0.,151.));
    const bool Refused=!TryRoll(F,FVector::ForwardVector);
    Beam->Destroy();
    if(!Check(Refused&&S.InCover&&F.DashCD<=0.f&&F.GetActorLocation().Equals(Here,.01),
              TEXT("low ceiling rejects roll without movement or cooldown")))return;
}
if(Tap(1.48f))Shot(TEXT("27RollReady"));
if(Now>=1.75f&&Now<2.19f)Axis(EKeys::Gamepad_LeftX,Now<1.97f?-.98f:0.f);
Press(1.83f,EKeys::Gamepad_FaceButton_Right);
if(Tap(2.01f))
{
    if(!Check(Rolling()&&!S.InCover&&!S.Vault.Active()&&S.Third&&F.DashCD>0.f&&F.Evade>0.f&&
              F.GetCharacterMovement()->MovementMode==MOVE_Flying&&!Protected(F,{ImpactCue::EKind::Bolt,FVector::RightVector}),
              TEXT("Xbox B plus stick starts one dash without cover protection")))return;
}
if(Rolling())
{
    const auto& Route=S.Roll;
    const double Jump=FVector::Dist(Here,Review.Previous);
    Review.LargestStep=FMath::Max(Review.LargestStep,Jump);
    ++Review.Frames;
    if(Jump>FMath::Max(22.,2200.*(Now-Before)+3.)||!Here.Equals(Route.At(Route.Fraction()),2.)||
       Route.Steps<2||Route.Steps>=FCoverRoll::Capacity||GateHere(F,S)!=INDEX_NONE)
    {
        Check(false,TEXT("bounded swept capsule progress through every roll frame"));return;
    }
    if(Now<3.f)
    {
        if(!S.Rig.RollPose(Review.Inversion,Review.LegError))
        {
            Check(false,TEXT("articulated roll preserves both leg lengths"));return;
        }
        bool Both=false;
        if(FApp::CanEverRender()&&(!S.Rig.Gloves(Review.ArmGap,Both)||!Both))
        {
            Check(false,TEXT("rolling hands stay on the physical receiver"));return;
        }
        ++Review.Poses;
        if(!Review.Inverted&&Route.Fraction()>=.41)
        {
            Review.Inverted=true;
            Shot(TEXT("28RollTurn"));
        }
    }
    if(Now>8.f&&!Review.Prop&&Route.Fraction()>.16)
    {
        Review.Prop=true;
        Review.Obstruction=Route.At(.59);
        Review.Blocker=Replay::Rail(F);
        Review.Blocker->SetActorScale3D(FVector(.80,4.,2.5));
        Review.Blocker->SetActorLocation(Review.Obstruction);
    }
}
Review.Previous=Here;
if(Tap(2.86f))
{
    if(!Check(!Rolling()&&S.InCover&&S.Wall.Low()&&Here.X>SecondRail.X-192.&&
        F.GetCharacterMovement()->IsMovingOnGround()&&S.Roll.Settle<=0.f&&
        Protected(F,{ImpactCue::EKind::Bolt,FVector::RightVector})&&
        FMath::Abs(FRotator::NormalizeAxis(F.GetControlRotation().Yaw-Bearing.Yaw))<.2,
        TEXT("roll attaches at second rail with stable camera and restored protection")))return;
    if(!Check(Review.Inverted&&Review.Inversion>.7&&Review.Poses>=8&&Review.LegError<.01&&Review.ArmGap<=.05,
        TEXT("operator rotates through a full shoulder roll with intact joints")))return;
    Shot(TEXT("29RollLand"));
}
Press(3.02f,EKeys::Gamepad_FaceButton_Right);
if(Tap(3.24f)&&!Check(S.InCover&&!Rolling()&&F.DashCD>0.f,TEXT("dash recovery prevents chained transfers")))return;
Press(3.31f,EKeys::Gamepad_FaceButton_Bottom);
if(Tap(3.56f)&&!Check(!S.InCover&&!Rolling()&&!S.Vault.Active(),TEXT("ordinary A exit after landing")))return;
Press(3.74f,EKeys::C);
Press(4.18f,EKeys::F6);
if(Tap(5.54f))
{
    if(!Check(S.InCover&&!S.Third&&FirstPerson&&F.DashCD<=0.f,TEXT("keyboard C and FPS ready at second rail")))return;
    RollTest=F.Quick.TrialModifiers=true;
}
Press(5.71f,EKeys::D);
Press(5.71f,EKeys::LeftControl);
if(Tap(5.97f))
{
    RollTest=F.Quick.TrialModifiers=false;
    if(!Check(Rolling()&&!S.Third&&!S.InCover&&F.DashCD>0.f,TEXT("keyboard Ctrl and movement transfer in first person")))return;
}
if(Tap(6.72f)&&!Check(S.InCover&&!Rolling()&&!S.Third&&FMath::Abs(Here.X-Review.First.X)<195.,
    TEXT("keyboard returns to the original cover without a perspective switch")))return;
Press(6.87f,EKeys::F6);
if(Now>=9.39f&&Now<9.93f)Axis(EKeys::Gamepad_LeftX,Now<9.63f?-.98f:0.f);
Press(9.47f,EKeys::Gamepad_FaceButton_Right);
if(Tap(10.59f))
{
    if(!Check(Review.Prop&&Review.Blocker.IsValid()&&!Rolling()&&!S.InCover&&
        Here.X<Review.Obstruction.X-40.&&F.GetCharacterMovement()->IsMovingOnGround()&&
        !S.Roll.Active()&&!S.Vault.Active()&&F.DashCD>0.f,
        TEXT("new obstacle stops the real capsule and restores normal movement")))return;
    if(!Check(F.Ready&&!F.Menu&&!F.Dead&&F.HP>0.f&&S.Task==0&&!S.Swarm.Active()&&
              S.Site==Home&&!S.Paid(F.P->OutlandsTaken),TEXT("cover lane leaves all pickups and orders untouched")))return;
    Review.Blocker->Destroy();
    Run.Barricade->Destroy();
    Run.Bulkhead->Destroy();
    Run.Closed=true;
    UE_LOG(LogTemp,Display,TEXT("FluxCoverRoll complete PASS pad=1 keyboard=1 transfers=2 late=1 poses=%d frames=%d turn=%.3f leg=%.5f grip=%.5f step=%.2f checks=%d"),
        Review.Poses,Review.Frames,Review.Inversion,Review.LegError,Review.ArmGap,Review.LargestStep,Run.Passing);
    FPlatformMisc::RequestExit(false);
}
