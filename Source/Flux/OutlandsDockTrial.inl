// Isolated in-engine QA. Never opened by a normal save or title-screen game.
if(Now<.65f)return;
auto& Profile=*F.P;
if(YardSweep)
{
    struct FLayoutBatch
    {
        int32 Index=-1,Ticks=0,Waves=0,Doors=0,Valves=0,Models=0,Water=0;
        TSet<int32> Layouts;
        TSet<FString> Names;
        FVector Saved[Beacons]{};
    };
    static FLayoutBatch Batch;
    if(Batch.Index<0)
    {
        if(!Check(ExerciseDockcraft(F,S),TEXT("all 18 Dockcraft steps and shared recovery")))return;
        Batch.Index=0;
        Profile.OutlandsTaken=Profile.OutlandsSeen=Profile.OutlandsSalvage=Profile.OutlandsRivals=0;
        Profile.OutlandsJobs.Init(0,Sites);
        Profile.OutlandsReach=0;
        Profile.OutlandsSite=0;
        F.Sector();
        return;
    }
    const int32 Id=Batch.Index%Sites;
    const int32 Reach=Batch.Index/Sites;
    const bool Center=Reach==1&&Id%Width==2;
    const bool Picture=Center&&FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    if(++Batch.Ticks==1)
    {
        if(!Check(F.Ready&&S.Reach==Reach&&S.Site==Id&&Replay::Placed(F,S)&&
            S.Kind==JobAt(Profile,Id)&&Profile.SaveRevision()==0,TEXT("yard markers connected")))return;
        const FString Label=AreaName(Id,Reach);
        if(!Check(!Batch.Layouts.Contains(F.LayoutSeed)&&!Batch.Names.Contains(Label),TEXT("unique reachable district")))return;
        Batch.Layouts.Add(F.LayoutSeed);
        Batch.Names.Add(Label);
        Batch.Water+=int32(WaterAt(Profile,Id)!=0);
        if(Reach)
        {
            TInlineComponentArray<UProceduralMeshComponent*> Parts(S.Marker[Depot].Actor.Get());
            int32 Found=0;
            for(auto* Part:Parts)if(Part&&Part->ComponentHasTag(FName(TEXT("OutlandsYard"))))
            {
                if(!Check(Part->IsRegistered()&&Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
                    Part->GetNumSections()>=1&&Part->GetNumSections()<=2,TEXT("bounded yard geometry")))return;
                ++Found;
            }
            if(!Check(Found==1,TEXT("one district yard batch")))return;
            Batch.Models+=Found;
        }
        Replay::Place(F,S.Marker[Depot].Pos);
        const int32 BeforeWaves=Batch.Waves,BeforeDoors=Batch.Doors;
        if(!Check(InspectWard(F,S,Batch.Waves,Batch.Doors,Batch.Valves),TEXT("dock entry and escape clearance")))return;
        UE_LOG(LogTemp,Display,TEXT("FluxYard site=%d reach=%d tile=%d label=%s layout=%d waves=%d doors=%d coast=%d"),
            Batch.Index,Reach,Id,*Label,F.LayoutSeed,Batch.Waves-BeforeWaves,Batch.Doors-BeforeDoors,WaterAt(Profile,Id));
    }
    if(Picture&&Batch.Ticks==4)
    {
        FVector Look=FVector::ZeroVector,Spot=FVector::ZeroVector;
        if(!Check(Yard::Vantage(F,S,Look,Spot)&&F.Nav.Connected(Spot),TEXT("reachable view of the landmark")))return;
        Replay::Place(F,Spot);
        PC.SetControlRotation((Look-Spot-FVector(0,0,174)).Rotation());
    }
    if(Picture&&Batch.Ticks==24)Shot(*FString::Printf(TEXT("Yard%02d"),Id));
    if(Batch.Ticks<(Picture?30:3))return;
    if(++Batch.Index==Reaches::Districts)
    {
        if(!Check(Batch.Layouts.Num()==100&&Batch.Names.Num()==100&&Batch.Models==Sites&&
            Batch.Valves>=100&&Batch.Water>=6&&Profile.SaveRevision()==0,
            TEXT("two complete charts with coast, cooling and safe entrances")))return;
        UE_LOG(LogTemp,Display,TEXT("FluxYard complete PASS sites=100 models=50 skills=18 waves=%d entrances=%d valves=%d coasts=%d writes=0"),
            Batch.Waves,Batch.Doors,Batch.Valves,Batch.Water);
        Run.Closed=true;FPlatformMisc::RequestExit(false);return;
    }
    Batch.Ticks=0;
    if(Batch.Index%4==0&&GEngine)GEngine->ForceGarbageCollection(true);
    Profile.OutlandsReach=Batch.Index/Sites;
    Profile.OutlandsSite=Batch.Index%Sites;
    Profile.OutlandsJobs.Init(0,Sites);
    F.Sector();
    return;
}

struct FPassageTrace
{
    int32 FirstLayout=0,SecondLayout=0,Warnings=0,Live=0,Clears=0,Size=0,Valves=0;
    int32 InitialKills=0,InitialXP=0,SecondMask=0,HomeMask=0;
    int32 Views=0;
    double ShortArm=1.;
    FVector Bowl=FVector::ZeroVector;
    FRotator Bearing=FRotator::ZeroRotator;
    float At=0.f,Won=0.f;
    bool Open=false,Cooling=false,Asked=false,Killed=false;
    FVector FirstDoor=FVector::ZeroVector,SecondDoor=FVector::ZeroVector;
};
static FPassageTrace Trace;
if(F.Dead||Profile.SaveRevision()){Check(false,TEXT("disposable atlas progress"));return;}
if(!Trace.Open)
{
    Trace.Open=true;
    Trace.FirstLayout=F.LayoutSeed;
    Trace.FirstDoor=S.Marker[2].Pos;
    if(!Check(!ReachOpen(Profile)&&!ReachReady(F,S)&&!S.Reach,TEXT("second map initially locked")))return;
    Profile.OutlandsTaken=Bit(Home);
    Profile.OutlandsJobs[Home]=S.Task=7;
    Profile.OutlandsJobs[4]=Trace.HomeMask=5;
    Profile.OutlandsRivals=Bit(Home);
    Profile.OutlandsSalvage=Bit(20);
    Profile.OutlandsLines=Bit(Home);
    Profile.DockXP={321,654,987};
    if(!Check(ReachReady(F,S),TEXT("secured dock unlocks Cinder Sound")))return;
}
const auto MapKey=EKeys::Gamepad_DPad_Right;
const auto ConfirmKey=EKeys::Gamepad_FaceButton_Bottom;
const auto BackKey=EKeys::Gamepad_FaceButton_Right;
const auto TransitKey=EKeys::Gamepad_LeftThumbstick;
Press(.83f,MapKey);
Press(1.16f,EKeys::Gamepad_Special_Left);
if(Tap(1.38f)&&!Check(F.Chart&&S.Training&&S.TrainingPick==0,TEXT("open training by controller")))return;
if(Tap(1.40f))Shot(TEXT("37Slipstream"));
Press(1.52f,EKeys::Gamepad_RightShoulder);
if(Tap(1.82f))
{
    if(!Check(S.TrainingPick==1&&!Profile.DockPath,TEXT("preview separate from equipped")))return;
    Shot(TEXT("30Dockcraft"));
}
Press(2.10f,ConfirmKey);
if(Tap(2.32f)&&!Check(!S.Training&&F.Chart&&Profile.DockPath==1,TEXT("equip Breakwater")))return;
Press(2.48f,TransitKey);
if(Tap(2.79f))
{
    if(!Check(S.Confirmed==Sites+1,TEXT("confirm region travel")))return;
    Shot(TEXT("31CinderPass"));
}
Press(2.94f,BackKey);
if(Tap(3.17f)&&!Check(F.Chart&&!S.Reach&&S.Confirmed<0,TEXT("cancel keeps current chart")))return;
Press(3.35f,TransitKey);
Press(3.67f,ConfirmKey);
if(Tap(4.04f))
{
    if(!Check(!F.Chart&&S.Reach==1&&S.Site==Home&&S.Kind==EJob::Break&&
        F.LayoutSeed!=Trace.FirstLayout&&Profile.OutlandsOtherTaken==Bit(Home)&&
        Profile.OutlandsOtherJobs[4]==Trace.HomeMask&&Profile.DockPath==1&&Profile.DockXP[1]==654&&
        !Profile.OutlandsTaken&&!Profile.OutlandsSalvage&&Replay::Placed(F,S),TEXT("first Cinder landing")))return;
    Trace.SecondLayout=F.LayoutSeed;
    Trace.SecondDoor=S.Marker[2].Pos;
    Shot(TEXT("32CinderArrival"));
}
Press(4.33f,EKeys::M);
if(Tap(4.60f))Shot(TEXT("33CinderChart"));
Press(4.76f,EKeys::H);
Press(5.02f,EKeys::Right);
if(Tap(5.22f))Shot(TEXT("38ArcLamp"));
Press(5.32f,EKeys::Escape);
if(Tap(5.59f)&&!Check(!S.Training&&Profile.DockPath==1&&F.Chart,TEXT("cancel path change with keyboard")))return;
Press(5.73f,EKeys::M);
if(Tap(6.06f))
{
    if(!Check(!F.Chart&&S.Reach==1,TEXT("resume field after map")))return;
    Profile.OutlandsJobs[13]=Trace.SecondMask=3;
    Profile.OutlandsJobs[Home]=S.Task=7;
    S.Hold=0.f;
    S.Breath=10.f;
    Trace.InitialKills=Profile.Kills;
    Trace.InitialXP=Profile.DockXP[1];
    Replay::Place(F,S.Marker[Depot].Pos);
}
if(Now<6.14f)return;
auto& Raid=S.Swarm;
if(Raid.Active())
{
    if(ReachReady(F,S)||JumpReady(F,S,Home+1)||S.BossUp||S.Dispatch.Active()||GateHere(F,S)!=INDEX_NONE||
        Raid.Total!=3||Raid.BlockedPlans>2||S.Current!=Depot)
    {Check(false,TEXT("dock waves exclude concurrent jobs and travel"));return;}
    if(Raid.Warning()&&Trace.Warnings<Raid.Wave)
    {
        if(!Check(Trace.Clears+1==Raid.Wave&&Raid.Doors.Num()==Raid.Initial&&Raid.Countdown>0.f,
            TEXT("Cinder entrance warning")))return;
        Trace.Warnings=Raid.Wave;
        Trace.At=Now;
        PC.SetControlRotation((Raid.Approach+FVector(0,0,130.)-F.Eye->GetComponentLocation()).Rotation());
    }
    if(Raid.Fighting())
    {
        if(Trace.Live<Raid.Wave)
        {
            if(!Check(Trace.Warnings==Raid.Wave&&Now-Trace.At>=2.15f&&Raid.Alive==Raid.Initial&&Raid.Units.Num()==Raid.Initial,
                TEXT("one contact per entry marker")))return;
            Trace.Size+=Raid.Initial;
            Trace.Live=Raid.Wave;
            Trace.At=Now;
            Trace.Cooling=false;
            Trace.Asked=false;
            F.OutputCab.Applied.Compact=Raid.Wave==2?1:0;
            if(Raid.ValveReady)
                PC.SetControlRotation((Raid.Valve+FVector(0,0,52.)-F.Eye->GetComponentLocation()).Rotation());
        }
        const float Age=Now-Trace.At;
        if(!Trace.Asked&&Age>.46f)
        {
            Trace.Asked=true;
            if(Raid.Wave==1)
            {
                // Read the same camera that will render this frame. Measure
                // the line to the valve independently of the cutaway logic.
                FMinimalViewInfo ValveView;
                F.CalcCamera(.016f,ValveView);
                const FVector Goal=Raid.Valve+FVector(0,0,52.);
                auto* Mast=S.Mast.Get();
                if(!Check(Raid.ValveReady&&Mast&&S.Third&&Replay::ClearView(F,S,ValveView)&&
                    (Mast->bHiddenInGame||!FMath::LineBoxIntersection(Mast->Bounds.GetBox(),
                    ValveView.Location,Goal,Goal-ValveView.Location)),
                    TEXT("first coolant sight clears the working mast")))return;
                for(const auto& Fixture:FluxBraziers(F.GetWorld()))
                {
                    const auto Base=Fixture.GetLocation();
                    FVector OnArm,OnFire;
                    FMath::SegmentDistToSegmentSafe(ValveView.Location,F.Eye->GetComponentLocation(),
                        Base+FVector(0,0,10.),Base+FVector(0,0,141.),OnArm,OnFire);
                    if(FVector::DistSquared(OnArm,OnFire)<57.*57.)
                    {Check(false,TEXT("coolant camera intersects a brazier"));return;}
                }
                ++Trace.Views;
                Shot(TEXT("34CinderValve"));
            }
            if(Raid.Wave==2)Shot(TEXT("35CompactWave"));
        }
        if(Raid.ValveReady&&Age>.79f&&!Trace.Cooling)
        {
            Trace.Cooling=true;
            F.DashCD=3.f;
            F.Shield=0.f;
            Replay::Place(F,Raid.Valve);
        }
        if(Trace.Cooling&&Age>.98f&&!Trace.Killed)
        {
            if(!Check(!Raid.ValveReady&&Raid.UsedValve&&F.DashCD<=0.f&&F.Shield>0,
                TEXT("one coolant valve recharges shield and dodge")))return;
            ++Trace.Valves;Trace.Killed=true;
        }
        if(Age>1.17f)
        {
            // Test scheduling at full speed, expedite only final blows.
            for(int32 I=F.Bots.Num()-1;I>=0;--I)
                if(F.Bots.IsValidIndex(I)&&F.Bots[I].HP>0.f)F.Damage(I,1000000.f);
        }
    }
    if(Raid.Clear()&&Trace.Clears<Raid.Wave)
    {
        Trace.Killed=false;
        F.OutputCab.Applied.Compact=0;
        Trace.Clears=Raid.Wave;
        if(!Check(Trace.Live==Raid.Wave&&Raid.Alive==0&&!Raid.ValveReady&&
            Profile.DockXP[1]>Trace.InitialXP&&Profile.DockXP[0]==321&&Profile.DockXP[2]==987,
            TEXT("only equipped path gains wave XP")))return;
        Trace.InitialXP=Profile.DockXP[1];
    }
    return;
}
if(S.BossUp)
{
    if(!Check(Trace.Warnings==3&&Trace.Live==3&&Trace.Clears==3&&Trace.Size==18&&Trace.Valves>=1&&
        Profile.Kills>=Trace.InitialKills+Trace.Size&&S.Leader.IsValid(),TEXT("Cinder boss follows 18 attackers")))return;
    for(int32 I=F.Bots.Num()-1;I>=0;--I)
        if(F.Bots.IsValidIndex(I)&&F.Bots[I].HP>0.f)F.Damage(I,1000000.f);
    return;
}
if(Trace.Won==0.f)
{
    if(!Has(Profile.OutlandsTaken,Home))return;
    if(!Check(S.Reach==1&&Profile.DockXP[1]>Trace.InitialXP&&S.Task==7&&!S.BossUp,
        TEXT("dock secured in second reach only")))return;
    Trace.Won=Now;
    Trace.InitialXP=Profile.DockXP[1];
    Replay::Place(F,S.Marker[Depot].Pos);
    PC.SetControlRotation(FRotator(0.,-90.,0.));
}
// Check actual input and world geometry during the normal travel cooldown.
// The deck, crew and district must stay visible when only the post retracts.
if(Now<Trace.Won+3.55f)
{
    auto PostView=[&](bool Third,bool Hidden)
    {
        FMinimalViewInfo DockView;
        F.CalcCamera(.016f,DockView);
        const auto& Mark=S.Marker[Depot];
        auto* Post=S.Mast.Get();
        if(!Post||!Mark.Actor.IsValid()||Mark.Actor->IsHidden()||!Mark.Halo.IsValid()||
           !S.SignalWheel.IsValid()||S.SignalWheel->GetAttachParent()!=Post||
           S.Third!=Third||Mark.CutAway!=Hidden||Post->bHiddenInGame!=Hidden||
           Mark.Halo->bHiddenInGame!=Hidden||Post->GetAttachChildren().Num()<7)return false;
        for(const USceneComponent* Part:Post->GetAttachChildren())if(!Part||Part->bHiddenInGame!=Hidden)return false;
        if(!Third&&!DockView.Location.Equals(F.Eye->GetComponentLocation(),.5))return false;
        ++Trace.Views;
        return true;
    };
    if(Now<Trace.Won+1.14f)Axis(EKeys::Gamepad_LeftTriggerAxis,Now<Trace.Won+.79f?1.f:0.f);
    if(Tap(Trace.Won+.29f)&&!Check(F.Aim>.3f&&PostView(true,true),TEXT("ADS clears mast and trim")))return;
    Press(Trace.Won+.39f,EKeys::F6);
    if(Tap(Trace.Won+.68f))
    {
        if(!Check(PostView(false,true),TEXT("first person keeps the eye fixed and clears the mast")))return;
        PC.SetControlRotation(FRotator::ZeroRotator);
    }
    if(Tap(Trace.Won+.92f)&&!Check(PostView(false,false),TEXT("turning away restores the mast in first person")))return;
    Press(Trace.Won+1.04f,EKeys::F6);
    if(Tap(Trace.Won+1.39f))
    {
        if(!Check(PostView(true,false),TEXT("shoulder returns with all mast lights restored")))return;
        const FVector WheelAt=S.SignalWheel->GetComponentLocation();
        bool TrimFollows=false;
        {
            TGuardValue<EDispatch> StormPhase(S.Dispatch.Phase,EDispatch::Storm);
            TGuardValue<bool> InProgress(S.Dispatch.Started,true);
            DockAerial(S,1.f);
            TrimFollows=S.SignalWheel->GetComponentLocation().Equals(WheelAt-FVector(0,0,312.),.2);
        }
        DockAerial(S,1.f);
        if(!Check(TrimFollows&&S.SignalWheel->GetComponentLocation().Equals(WheelAt,.2),
            TEXT("signal wheel follows the freight aerial down and up")))return;
        // Choose a clear, real pedestal. Check both headings first to
        // distinguish fixture occlusion from the existing physical sweep.
        bool Placed=false;
        const auto Query=FCollisionQueryParams(NAME_None,false,&F);
        for(const auto& Fixture:FluxBraziers(F.GetWorld()))
        {
            const FVector Base=Fixture.GetLocation();
            for(int32 J=0;J<24;++J)
            {
                const FRotator Heading(0.,15.*J,0.);
                const FVector Boom=Heading.RotateVector(FVector(-299.,S.Shoulder*79.,0.));
                const auto Stand=F.Nav.OnFloor(Base-Boom.GetSafeNormal2D()*241.);
                if(!F.Nav.Connected(Stand)||FMath::Abs(Base.Z-Stand.Z-111.)>8.)continue;
                const FVector Pivot=Stand+FVector(0,0,166.);
                if(F.GetWorld()->SweepTestByChannel(Pivot-Boom,Pivot+Boom,FQuat::Identity,ECC_Visibility,
                    FCollisionShape::MakeSphere(31.f),Query))continue;
                Trace.Bowl=Base;
                Trace.Bearing=Heading;
                Replay::Place(F,Stand);
                PC.SetControlRotation(Heading);
                Placed=true;
                break;
            }
            if(Placed)break;
        }
        if(!Check(Placed,TEXT("real brazier on a clear two-way shoulder line")))return;
    }
    if(Now>=Trace.Won+1.46f&&Now<Trace.Won+3.25f)
    {
        FMinimalViewInfo FireView;
        F.CalcCamera(.016f,FireView);
        if(Tap(Trace.Won+1.85f))
        {
            Trace.ShortArm=S.Arm;
            if(!Check(S.Third&&S.Arm>.3&&S.Arm<.7&&Replay::ClearView(F,S,FireView)&&
               FVector::Dist2D(FireView.Location,Trace.Bowl)>62.,
               TEXT("shoulder contracts ahead of nonblocking fire bowl")))return;
            ++Trace.Views;
            PC.SetControlRotation(Trace.Bearing+FRotator(0.,180.,0.));
        }
        if(Tap(Trace.Won+2.82f))
        {
            if(!Check(S.Third&&S.Arm>.95&&Replay::ClearView(F,S,FireView)&&Trace.Views==6,
                TEXT("camera returns to full reach away from decor")))return;
            UE_LOG(LogTemp,Display,TEXT("FluxDock decor PASS valve=1 mast=1 first=1 returned=1 trim=1 short=%.3f full=%.3f"),
                Trace.ShortArm,S.Arm);
        }
    }
}
const float ReturnTime=Trace.Won+4.3f;
Press(ReturnTime,MapKey);
Press(ReturnTime+.29f,EKeys::G);
if(Tap(ReturnTime+.47f))
{
    if(!Check(S.Confirmed==Sites+1,TEXT("keyboard passage home")))return;
    Shot(TEXT("36LanternPass"));
}
Press(ReturnTime+.65f,EKeys::Enter);
if(Tap(ReturnTime+1.01f))
{
    if(!Check(S.Reach==0&&Profile.OutlandsOtherTaken==Bit(Home)&&Profile.OutlandsJobs[4]==Trace.HomeMask&&
        Profile.OutlandsOtherJobs[13]==Trace.SecondMask&&Profile.OutlandsLines==Bit(Home)&&
        Profile.OutlandsSalvage==Bit(20)&&Profile.OutlandsRivals==Bit(Home)&&Trace.FirstLayout==F.LayoutSeed&&
        Trace.FirstDoor.Equals(S.Marker[2].Pos,.01)&&Profile.DockXP[1]==Trace.InitialXP,
        TEXT("Lantern Coast returns with saved jobs and unchanged geometry")))return;
}
Press(ReturnTime+1.29f,EKeys::M);
Press(ReturnTime+1.55f,TransitKey);
Press(ReturnTime+1.83f,ConfirmKey);
if(Tap(ReturnTime+2.24f))
{
    if(!Check(S.Reach==1&&S.Task==7&&S.Paid(Profile.OutlandsTaken)&&!S.Swarm.Active()&&
        Profile.OutlandsJobs[13]==Trace.SecondMask&&Trace.SecondLayout==F.LayoutSeed&&
        Trace.SecondDoor.Equals(S.Marker[2].Pos,.01)&&Profile.DockXP[1]==Trace.InitialXP&&
        !S.BossUp&&Profile.SaveRevision()==0,TEXT("secured district stays quiet after both transfers")))return;
    UE_LOG(LogTemp,Display,TEXT("FluxDock complete PASS reaches=2 transfers=3 waves=3 kills=18 valves=%d paths=3 profile=1 rollback=1 writes=0"),Trace.Valves);
    Run.Closed=true;FPlatformMisc::RequestExit(false);
}
