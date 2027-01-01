// Fresh-slot C3 -> C4 playthrough. This pilot gets the same chart, guide,
// buttons and sightlines as the player. The short regression trial below
// can build fixtures. This slower survey never calls those helpers.
namespace Outland::Pilot
{
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    FVector Anchor=FVector::ZeroVector;
    float Action=0,Menu=0,Sample=0,Detour=0,Notice=0,Leap=0;
    FFiringLane Station;
    TWeakObjectPtr<AActor> Contact;
    float Probe=0,Approach=0,Brace=0,Seconds=0,PreviousGuard=0;
    int32 Tries=0,Latches=0,Fights=0,Rounds=0,BracedKills=0,Blocks=0,PreviousKills=0;
    int32 LastPost=-1,Legs=0,Boards=0,Handovers=0,Stamps=0,PriorPhase=-1;
    double Walk=0.;
    FVector Footstep=FVector::ZeroVector;
    bool Fought=false,UseWall=false;
    int32 Signatures=0,Casts=0,LastSignature=0,LastCast=0;
    int32 Deaths=0,LastAmmo=-1,Shots=0,Map=0,Cover=0,Blocked=0,Mask=0;
    int32 Trips=0,PilotXP=0,Wards=0,Maps[2]={},Raids[2]={},Cleared[2]={};
    bool Closed=false,Down=false,Boss=false,Consent=false,Braced=false;
};
struct FPad
{
    FVector Move=FVector::ZeroVector;
    bool A=false,B=false,X=false,Y=false,LB=false,RB=false,Right=false,Down=false,LT=false,RT=false;
    bool Study=false,Passage=false;
    void Write(APlayerController& PC,float Dt)const
    {
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        auto Key=[&](FKey K,bool Pressed){
            if(PC.IsInputKeyDown(K)!=Pressed)
                PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Pressed?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        auto Axis=[&](FKey K,float Value){
            PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Value,Dt,1,FPlatformTime::Cycles64()));
        };
        Axis(EKeys::Gamepad_LeftY,float(Move.X));Axis(EKeys::Gamepad_LeftX,float(Move.Y));
        Axis(EKeys::Gamepad_LeftTriggerAxis,LT?1.f:0.f);Axis(EKeys::Gamepad_RightTriggerAxis,RT?1.f:0.f);
        Key(EKeys::Gamepad_FaceButton_Bottom,A);Key(EKeys::Gamepad_FaceButton_Right,B);
        Key(EKeys::Gamepad_FaceButton_Left,X);Key(EKeys::Gamepad_FaceButton_Top,Y);
        Key(EKeys::Gamepad_LeftShoulder,LB);Key(EKeys::Gamepad_RightShoulder,RB);
        Key(EKeys::Gamepad_DPad_Right,Right);Key(EKeys::Gamepad_DPad_Down,Down);
        Key(EKeys::Gamepad_Special_Left,Study);Key(EKeys::Gamepad_LeftThumbstick,Passage);
    }
};
static void Tick(AField& F,APlayerController& PC,float Before,const FState* District)
{
    static FRun Run;
    if(Run.Owner.Get()!=&F){Run={};Run.Owner=&F;}
    if(Run.Closed)return;
    const float T=F.Clock,Dt=T-Before;
    FPad Pad;
    const auto& P=*F.P;
    auto Fail=[&](const TCHAR* Reason){
        Run.Closed=true;F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("HarborRun journey FAIL %s route=4 hero=%d seed=%d time=%.2f site=%d mask=%d deaths=%d hp=%.1f chart=%d map=%d"),
            Reason,P.Hero,P.CampaignSeed,T-16.f,District?District->Site:-1,Run.Mask,Run.Deaths,F.HP,int(F.Chart),Run.Map);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Automation||P.ProfileSlot!=1||P.JourneyId!=FluxJourney::Outlands||
       P.SaveRevision()||P.Calling()!=60+P.Hero||P.OutlandsJobs.Num()!=Sites||T>1200.f)
    {Fail(TEXT("isolated journey or timing"));return;}
    if(F.Dead||F.Wait>0)
    {
        if(!Run.Down)
        {
            Run.Down=true;Run.Map=0;Run.LastAmmo=-1;Run.LastSignature=Run.LastCast=0;
            Run.Station={};Run.Contact.Reset();Run.Braced=Run.UseWall=false;
            Run.PreviousKills=P.Kills;Run.PreviousGuard=0;
            UE_LOG(LogTemp,Display,TEXT("HarborRun down %.2fs kills=%d"),T-16.f,P.Kills);
            if(++Run.Deaths>2){Fail(TEXT("retries"));return;}
        }
        Pad.Write(PC,Dt);return;
    }
    Run.Down=false;
    if(!District||!F.Ready||!District->Active||(F.Menu&&!F.Chart)){Fail(TEXT("district unavailable"));return;}
    const auto& S=*District;
    const FVector Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
    const bool Won=Has(P.OutlandsTaken,Home);
    Run.Boss|=S.BossUp;
    const int32 Spent=FMath::Max(0,Run.LastAmmo-F.Ammo);
    Run.Shots+=Spent;
    if(S.InCover&&!Run.Braced)
    {
        ++Run.Cover;Run.Brace=T;Run.Fought=false;
        Run.UseWall=Run.Station.Found()&&T<=Run.Approach+.15f;
        Run.Station={};Run.Contact.Reset();
    }
    if(S.InCover&&!F.Chart)
    {
        Run.Seconds+=Dt;
        if(Spent>0&&!Run.Fought){Run.Fought=true;++Run.Fights;}
        Run.Rounds+=Spent;
        // Include companion kills that occur during the same stance.
        // This measures events during cover, not damage attribution.
        Run.BracedKills+=FMath::Max(0,P.Kills-Run.PreviousKills);
        if(S.Guard>Run.PreviousGuard+.01f)++Run.Blocks;
    }
    Run.Braced=S.InCover;
    Run.PreviousKills=P.Kills;Run.PreviousGuard=S.Guard;
    Run.LastAmmo=F.Ammo;
    // District changes reset class counters. Read them before the crossing.
    const int32 Lane=P.Calling()%3;
    const auto& Skill=F.Arts.Slots[Lane];
    if(S.Site==Home)
    {
        Run.Signatures+=FMath::Max(0,F.Calling.Starts-Run.LastSignature);
        Run.Casts+=FMath::Max(0,Skill.Starts-Run.LastCast);
        Run.LastSignature=F.Calling.Starts;Run.LastCast=Skill.Starts;
    }
    const bool TidePlay=FParse::Param(FCommandLine::Get(),TEXT("FluxTidePlay"));
#include "OutlandsDepth.inl"
    const bool LinePlay=Won&&!TidePlay&&FParse::Param(FCommandLine::Get(),TEXT("FluxLinePlay"));
    if(LinePlay)
    {
#include "OutlandsLinePilot.inl"
    }
    if(!LinePlay&&S.Site==Home+1)
    {
        if(!S.Started){Pad.Write(PC,Dt);return;}
        if(!Run.Boss||!Won||Run.Mask!=7||P.OutlandsJobs[Home]!=7||S.EnteredFrom!=3||
           !Run.Consent||!Has(P.OutlandsSeen,Home)||!Has(P.OutlandsSeen,S.Site)||F.Chart||
           P.OutlandsSite!=S.Site||P.Kills<=0||Run.Shots<=0)
        {Fail(TEXT("arrival receipt"));return;}
        Run.Closed=true;
        UE_LOG(LogTemp,Display,TEXT("HarborRun dock lamps=%d guardian=1 from=%d to=%d entry=%d chart=%d consent=1 shots=%d cover=%d signatures=%d casts=%d"),
            Run.Mask,Home,S.Site,S.EnteredFrom,Run.Map,Run.Shots,Run.Cover,Run.Signatures,Run.Casts);
        UE_LOG(LogTemp,Display,TEXT("HarborRun shelter tries=%d entries=%d seconds=%.3f fights=%d rounds=%d killsWhileInCover=%d blocks=%d"),
            Run.Tries,Run.Cover,Run.Seconds,Run.Fights,Run.Rounds,Run.BracedKills,Run.Blocks);
        UE_LOG(LogTemp,Display,TEXT("HarborRun journey PASS route=4 hero=%d class=%d branch=%d seed=%d time=%.2f kills=%d objectives=3 boarded=1 deaths=%d writes=0"),
            P.Hero,P.Calling(),P.Calling()%3,P.CampaignSeed,T-16.f,P.Kills,Run.Deaths);
        FPlatformMisc::RequestExit(false);return;
    }
    if(!LinePlay&&!TidePlay&&(S.Site!=Home||S.Kind!=EJob::Light)){Fail(TEXT("departure site"));return;}
    Run.Mask|=S.Task;
    if(T>=Run.Notice)
    {
        Run.Notice=T+15.f;
        UE_LOG(LogTemp,Display,TEXT("HarborRun dock split %.2fs lamps=%d pin=%d hold=%.2f guardian=%d paid=%d hp=%.1f kills=%d shots=%d stall=%d range=%.1f"),
            T-16.f,S.Task,S.Current,S.Hold,int(S.BossUp),int(Won),F.HP,P.Kills,Run.Shots,Run.Blocked,FVector::Dist2D(Here,S.RouteGoal));
    }
    // Choose an adjacent dock on the chart, then obtain a second, distinct
    // confirmation at the border. Every tap gets at least one neutral frame.
    if(F.Chart)
    {
        if(!Won){Fail(TEXT("unexpected chart"));return;}
        if(T>=Run.Menu)
        {
            Run.Menu=T+.26f;
            if(S.Extract&&S.Confirmed==Home+1){Pad.A=true;Run.Consent=true;}
            else if(S.Confirmed>=0||S.Panel){Fail(TEXT("unexpected crossing"));return;}
            else if(S.Cursor==Home){Pad.Right=true;Run.Map=1;}
            else if(S.Cursor==Home+1){Pad.A=true;Run.Map=2;}
            else {Fail(TEXT("chart cursor"));return;}
        }
        Pad.Write(PC,Dt);return;
    }
    if(!LinePlay&&!TidePlay&&Won&&S.Focus!=Home+1)
    {
        if(T>=Run.Menu){Pad.Right=true;Run.Menu=T+.26f;}
        Pad.Write(PC,Dt);return;
    }
    if(!LinePlay&&!TidePlay&&Won&&GateHere(F,S)==1)
    {
        if(T>=Run.Menu){Pad.A=true;Run.Menu=T+.26f;}
        Pad.Write(PC,Dt);return;
    }
    if(!S.Started||S.Current<0||S.Vault.Active()){Pad.Write(PC,Dt);return;}
    // Hold at the dock while the entry lane is still empty.
    const auto Goal=(S.Swarm.Warning()||(TidePlay&&Won))?S.Marker[Depot].Pos:Destination(F,S,S.Current);
    const double Range=FVector::Dist2D(Here,Goal);
    const bool StormLight=LinePlay&&S.Dispatch.Phase==EDispatch::Storm&&S.Dispatch.Started;
    const bool Holding=StormLight&&Range<2260.&&
        !F.GetWorld()->LineTraceTestByChannel(Eye,Goal+FVector(0,0,155.),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))?true:!S.BossUp&&Range<(Won&&!LinePlay?104.:S.Current==Depot?195.:148.)&&FMath::Abs(Here.Z-Goal.Z-92.)<98.;
    FVector Travel=FVector::ZeroVector;
    if(!Holding)
    {
        if(S.Guide&&Range>255.)Travel=S.Guide->Direction(Here);
        if(Travel.IsNearlyZero())Travel=(Goal-Here).GetSafeNormal2D();
    }
    double Priority=1.e9,Distance=1.e9;
    int32 Target=-1;
    FVector Aim=FVector::ZeroVector;
    for(int32 I=0;I<F.Bots.Num();++I)
    {
        const auto& Bot=F.Bots[I];
        const double Gap=FVector::Dist2D(Here,Bot.Pos);
        const double Score=Gap*(S.BossUp&&Bot.Actor==S.Leader.Get()?.72:1.);
        if(Bot.HP<=0||Score>=Priority||Gap>6800.)continue;
        for(int32 K:{3,2,1})
        {
            const FVector Point=K==3&&Bot.Boss()?Wildhunt::Aim(Bot):Wildhunt::Sample(Bot,K).Center;
            if(F.GetWorld()->LineTraceTestByChannel(Eye,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
            Priority=Score;Target=I;Distance=Gap;Aim=Point;break;
        }
    }
    // Marrow Kilns is a sabotage job. Resolve the live reactor the same
    // way as the reticle, stop for a short shot and defer to nearby danger.
    if(TidePlay&&S.Reach&&S.Kind==EJob::Break&&S.Current<3&&!Won&&
        S.Goods[S.Current].IsValid()&&!S.InCover&&!Run.Station.Found()&&
        Range<2170.&&Distance>540.)
    {
        const auto At=Goal+FVector(0,0,80.);
        if(!F.GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
        {
            const auto ToTank=(At-Eye).Rotation();
            auto View=F.GetControlRotation();
            View.Yaw=FMath::FixedTurn(View.Yaw,ToTank.Yaw,Dt*318.);
            View.Pitch=FMath::FixedTurn(View.Pitch,ToTank.Pitch,Dt*220.);
            View.Roll=0.f;
            PC.SetControlRotation(View);
            const bool Tight=(View.Vector()|ToTank.Vector())>.99994;
            if(!F.Ammo&&F.Reload<=0.f)Pad.X=true;
            else {Pad.LT=Range>970.;Pad.RT=Tight;}
            Run.Sample=T+.68f;Run.Anchor=Here;
            Pad.Write(PC,Dt);return;
        }
    }
    if(StormLight&&Holding)
    {
        const auto Fix=(Goal+FVector(0,0,155.)-Eye).Rotation();
        auto Sight=F.GetControlRotation();
        Sight.Yaw=FMath::FixedTurn(Sight.Yaw,Fix.Yaw,Dt*300.);
        Sight.Pitch=FMath::FixedTurn(Sight.Pitch,Fix.Pitch,Dt*215.);
        Sight.Roll=0;
        PC.SetControlRotation(Sight);
        Pad.LT=true;
        for(const auto& Marker:F.Zones)
        {
            if(Marker.Spent||Marker.Life<=0.f||FVector::Dist2D(Here,Marker.Pos)>Marker.Radius+80.f)continue;
            Pad.Move.Y=1.;break;
        }
        Run.Sample=T+.72f;Run.Anchor=Here;
        Pad.Write(PC,Dt);return;
    }
    const bool Visible=Target>=0;
    // The white-bar cue on the radar gives a public position and facing.
    // It can be used before the enemy comes into view. Otherwise use only
    // a currently visible opponent and a wall on the way to the next post.
    const bool Signal=S.RailHint>0.f&&!F.OutputCab.Applied.Compact&&S.RailPatrol.IsValid()&&
        FVector::Dist2D(S.RailSeat,Here)<3710.;
    auto EndApproach=[&](const TCHAR* Why)
    {
        const FVector Delta=Run.Station.Seat-Here;
        UE_LOG(LogTemp,Display,TEXT("HarborRun wall abandon reason=%s metres=%.2f side=%.1f forward=%.1f buttons=%d grounded=%d"),
            Why,float(Delta.Size2D()*.01),float(Delta|FVector::CrossProduct(FVector::UpVector,Run.Station.Facing)),
            float(Delta|Run.Station.Facing),Run.Latches,int(F.GetCharacterMovement()->IsMovingOnGround()));
        Run.Station={};Run.Contact.Reset();Run.Probe=T+.37f;
    };
    if(Run.Station.Found())
    {
        const bool Lost=!Run.Contact.IsValid()||!F.Bots.ContainsByPredicate([&](const FHostile& B)
            {return B.Actor==Run.Contact.Get()&&B.HP>0.f;});
        if(T>=Run.Approach)EndApproach(TEXT("time"));
        else if(Holding||S.BossUp||Won)EndApproach(TEXT("mission"));
        else if(Lost)EndApproach(TEXT("clear"));
        else if(F.HP<P.MaxHP()*.54f||Distance<405.)EndApproach(TEXT("danger"));
    }
    // A second approach is useful after a target dies en route. Bound the
    // detours to the same two attempts verified by CoastalTours.
    if(!Run.Station.Found()&&!Run.Cover&&Run.Tries<2&&(Signal||Visible)&&T>=Run.Probe&&
        S.Task>0&&S.Current<3&&!S.BossUp&&!Won&&!Holding&&F.HP>P.MaxHP()*.64f&&Distance>815.&&
        (Signal||!Skill.FollowReady())&&F.Slide<=0.f&&GateHere(F,S)<0)
    {
        Run.Probe=T+.36f;
        FFiringLane Option;
        AActor* Threat=nullptr;
        const FVector Feet=F.Nav.OnFloor(Here);
        if(Signal)
        {
            const bool Direct=FBreadcrumbPath::Straight(F.Nav,Feet,S.RailSeat);
            if(Direct||FBreadcrumbPath::Straight(F.Nav,Feet,S.RailApproach))
            {
                Option.Seat=S.RailSeat;
                Option.Facing=S.RailFacing;
                Option.Approach=Direct?S.RailSeat:S.RailApproach;
                Threat=S.RailPatrol.Get();
            }
        }
        if(!Option.Found()&&Visible)
        {
            Option=FiringLane(F,Goal,&F.Bots[Target].Pos);
            Threat=F.Bots[Target].Actor;
        }
        if(Option.Found()&&Threat)
        {
            Run.Station=Option;Run.Contact=Threat;
            const double Gap=FVector::Dist2D(Here,Option.Approach)+FVector::Dist2D(Option.Approach,Option.Seat);
            Run.Approach=T+FMath::Clamp(float(Gap/485.)+2.3f,2.5f,9.6f);
            Run.Latches=0;
            ++Run.Tries;
            UE_LOG(LogTemp,Display,TEXT("HarborRun wall approach hint=%d lamp=%d distance=%.1f bend=%d"),
                int(Signal),S.Task,Gap,int(FVector::Dist2D(Option.Approach,Option.Seat)>5.));
        }
    }
    auto Look=F.GetControlRotation();
    // Stop inside the reach of the action even if braking falls a little short.
    const auto SeatCentre=Run.Station.Seat+Run.Station.Facing*29.;
    const double SeatDistance=FVector::Dist2D(SeatCentre,Here);
    const FRotator Desired=Run.Station.Found()&&SeatDistance<300.?Run.Station.Facing.Rotation():
        Visible?(Aim-Eye).Rotation():Travel.IsNearlyZero()?FRotator(0,Look.Yaw,0):Travel.Rotation();
    Look.Yaw=FMath::FixedTurn(Look.Yaw,Desired.Yaw,Dt*320.);
    Look.Pitch=FMath::FixedTurn(Look.Pitch,Desired.Pitch,Dt*215.);
    Look.Roll=0;
    PC.SetControlRotation(Look);
    const FRotator Facing(0,Look.Yaw,0);
    const bool Aligned=Visible&&(Look.Vector()|Desired.Vector())>.998;
    bool Evade=false;
    if(Visible&&(S.BossUp||S.Swarm.Fighting()))
    {
        Travel=Facing.RotateVector(FVector(Distance<860.?-.66:Distance>1780.?.76:.04,int(T/1.55f)%2?.85:-.85,0));
        Evade=Distance<440.||F.Bots[Target].Dash>0;
    }
    for(const auto& Z:F.Zones)
    {
        if(Z.Spent||Z.Life<=0.f||Z.Life>.7f||FVector::Dist2D(Here,Z.Pos)>Z.Radius+104.)continue;
        Travel=(Here-Z.Pos).GetSafeNormal2D();Evade=true;break;
    }
    if(S.InCover&&Run.UseWall)
    {
        const float Elapsed=T-Run.Brace;
        const bool Projectile=F.Bolts.ContainsByPredicate([&](const FVolley& Shot)
        {
            const auto Gap=Here-Shot.Pos;
            return Gap.SizeSquared()<2700.*2700.&&(Gap.GetSafeNormal2D()|Shot.Velocity.GetSafeNormal2D())>.91;
        });
        const bool Telegraph=Visible&&F.Bots[Target].Wind>0.f;
        const bool Incoming=Projectile||Telegraph;
        const bool Ready=Elapsed>.51f&&!Incoming&&F.Reload<=0.f&&F.Ammo>0;
        const bool Flanked=S.SideMove.Runner.IsValid()&&S.SideMove.Alert<.65f;
        const bool Leave=Evade||Flanked||Distance<365.||F.HP<P.MaxHP()*.42f||Elapsed>6.0f||
            (!Visible&&!Incoming&&Elapsed>(Run.Fought?1.8f:3.15f));
        if(Leave&&T>=Run.Leap)
        {
            if(F.DashCD<=0.f)Pad.B=true;
            else Pad.A=true;
            Run.Leap=T+.43f;
            UE_LOG(LogTemp,Display,TEXT("HarborRun wall release input=%s seconds=%.2f fired=%d blocks=%d flank=%d"),
                Pad.B?TEXT("B"):TEXT("A"),Elapsed,int(Run.Fought),Run.Blocks,int(Flanked));
        }
        if(!Leave&&!F.Ammo&&F.Reload<=0.f)Pad.X=true;
        // Expose briefly to draw the first warning. Duck until the bolt
        // passes. Take the next clear firing window, then disengage.
        Pad.LT=!Leave&&Ready;
        Pad.RT=Pad.LT&&F.Aim>.53f&&Aligned&&
            (Elapsed>2.3f||S.Guard>0.f||Run.Blocks>0||Distance<715.);
        Run.Sample=T+.72f;Run.Anchor=Here;
        Pad.Write(PC,Dt);return;
    }
    if(Evade&&Run.Station.Found())EndApproach(TEXT("blast"));
    if(Run.Station.Found()&&!S.InCover)
    {
        auto& Place=Run.Station;
        if(FVector::Dist2D(Here,Place.Approach)<90.||FBreadcrumbPath::Straight(F.Nav,F.Nav.OnFloor(Here),Place.Seat))
            Place.Approach=Place.Seat;
        const bool Turning=FVector::Dist2D(Place.Approach,Place.Seat)>1.;
        const FVector AimStep=(Turning?Place.Approach:SeatCentre)-Here;
        const double Walk=AimStep.Size2D();
        const double Alignment=Facing.Vector()|Place.Facing;
        Travel=AimStep.GetSafeNormal2D();
        if(Walk<285.)Travel*=Walk<102.?.40:.63;
        // Release the movement stick before pressing A. With a skimming
        // approach, centre on the rail first, then close the final metre.
        if(!Turning&&Walk<138.)
        {
            const auto Edge=FVector::CrossProduct(FVector::UpVector,Place.Facing);
            const double Off=AimStep|Edge;
            const bool Braked=F.GetVelocity().Size2D()<226.;
            if(FMath::Abs(Off)>44.)Travel=Edge*(Off>0.?.52:-.52);
            else if(Alignment<.988)Travel=FVector::ZeroVector;
            else if(!CheckFace(F,Facing.Vector()).Low())Travel=Place.Facing*.45;
            else
            {
                Travel=FVector::ZeroVector;
                if(T>=Run.Leap&&Braked&&F.GetCharacterMovement()->IsMovingOnGround()&&
                    S.Free<=0.f&&F.Slide<=0.f&&!F.Blades.Active())
                {
                    Pad.A=true;Run.Leap=T+.37f;
                    ++Run.Latches;
                    UE_LOG(LogTemp,Display,TEXT("HarborRun wall A gap=%.1f offset=%.1f speed=%.1f"),
                        Walk,Off,F.GetVelocity().Size2D());
                }
            }
        }
        Pad.Move=Facing.UnrotateVector(Travel);
        Run.Sample=T+.72f;Run.Anchor=Here;
        Pad.Write(PC,Dt);return;
    }
    if(T>=Run.Sample)
    {
        Run.Sample=T+.65f;
        if(!Holding&&!Travel.IsNearlyZero()&&FVector::Dist2D(Here,Run.Anchor)<81.&&(!Visible||!S.BossUp))
        {
            ++Run.Blocked;Run.Detour=T+.40f;
            if(T>=Run.Leap&&GateHere(F,S)<0){Pad.A=true;Run.Leap=T+1.1f;}
        }
        Run.Anchor=Here;
    }


    if(S.InCover)
    {
        if(T>Run.Leap-.7f){Pad.A=true;Run.Leap=T+1.1f;}
        if(S.Wall.Low())Travel=-S.Wall.Normal;
        else Travel=FVector::ZeroVector;
    }
    else if(T<Run.Detour&&!Holding)
        Travel=Travel.RotateAngleAxis(Run.Blocked%4<2?76.:-76.,FVector::UpVector);
    Pad.Move=Facing.UnrotateVector(Travel.GetClampedToMaxSize(1.));
    Pad.RT=Aligned;
    Pad.B=Evade&&F.DashCD<=0&&!Pad.A;

    if(T>=Run.Action&&!Pad.A&&!Pad.B)
    {
        if(F.Heal<=0&&F.HP<.73f*P.MaxHP())Pad.LB=true;
        else if(F.Pulse<=0&&Distance<560.)Pad.RB=true;
        else if(!Skill.FollowReady()&&Aligned&&F.Calling.CD<=0&&!F.Calling.Active())Pad.LT=Pad.Y=true;
        else if(Skill.FollowReady()||(Aligned&&!Skill.Up&&Skill.CD<=0))
        {
            Pad.Y=true;Pad.LB=Lane==0;Pad.X=Lane==1;Pad.RB=Lane==2;
        }
        else if(Aligned&&F.HeroCD<=0)Pad.Down=true;
        else if(!Visible&&F.Ammo<P.Magazine()/2&&F.Reload<=0)Pad.X=true;
        if(Pad.LB||Pad.RB||Pad.Y||Pad.Down||Pad.X)Run.Action=T+.34f;
    }
    if(!Pad.Y&&!Pad.LB&&!Pad.RB&&!Pad.X&&!Pad.B&&Aligned&&Distance>835.&&(!Won||LinePlay))Pad.LT=true;
    Pad.Write(PC,Dt);
}
}
