// Outland::Director. Use the district navigation and hostile rig factory for
// the whole assault. Only the raiders enrolled here can hold up a new wave.
static bool DoorRange(const FVector& Feet,const FVector& P,double Far)
{
    const double Gap=FVector::DistSquared2D(Feet,P);
    return Gap>=1210.*1210.&&Gap<=Far*Far;
}

static bool ValidDoor(const AField& F,const FState& S,const FVector& P,double Far=4450.)
{
    if(!DoorRange(F.GetActorLocation(),P,Far)||
       FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))>FluxWorldHalf-340.||
       !F.Nav.Connected(P)||Highline::Reserved(F.Nav.Spans,P,75.))return false;
    for(const auto& Mark:S.Marker)
        if(Mark.Actor.IsValid()&&FVector::DistSquared2D(Mark.Pos,P)<235.*235.)return false;
    for(const auto& B:F.Bots)
        if(B.Actor&&B.HP>0.f&&FVector::DistSquared2D(B.Pos,P)<170.*170.)return false;
    return true;
}

static void FaceDoors(FDockSwarm& Wave,const FVector& Here)
{
    Wave.Approach=Wave.Doors[0];
    const double Azimuth=(Wave.Approach-Here).Rotation().Yaw;
    Wave.Side=(FMath::RoundToInt((Azimuth+360.)/90.))%4;
}

static bool SelectDoors(AField& F,const FState& S,FDockSwarm& Wave)
{
    const FVector Here=F.Nav.OnFloor(F.GetActorLocation());
    F.Nav.Update(Here);
    FRandomStream Pattern(int32(uint32(F.LayoutSeed)^uint32(Wave.Wave)*1597334677u));
    const double Base=90.*Wave.Side+Pattern.FRandRange(-17.f,17.f);
    TArray<FVector> Doors;
    Doors.Reserve(Wave.Initial);
    // Try the indicated ingress first. A constricted inlet may require
    // another approach. Commit and telegraph the actual, validated lane.
    for(int32 I=0;I<640&&Doors.Num()<Wave.Initial;++I)
    {
        const double Arc=I<56?31.:I<156?84.:179.;
        const double Yaw=Base+Pattern.FRandRange(float(-Arc),float(Arc));
        const double Depth=Pattern.FRandRange(I<200?1610.f:1320.f,I<200?2670.f:3820.f);
        const auto P=F.Nav.OnFloor(Here+FRotator(0,Yaw,0).Vector()*Depth);
        if(!ValidDoor(F,S,P))continue;
        if(Doors.IsEmpty()&&I<48&&!DockVisible(F,Here+FVector(0,0,140.),P+FVector(0,0,135.)))continue;
        if(Doors.ContainsByPredicate([&](const FVector& Other){return FVector::DistSquared2D(P,Other)<249.*249.;}))continue;
        Doors.Add(P);
    }
    if(Doors.Num()<Wave.Initial)return false;
    Wave.Doors=MoveTemp(Doors);
    FaceDoors(Wave,Here);
    return true;
}

static void MarkDoors(AField& F,const FDockSwarm& Wave)
{
    for(const auto& Point:Wave.Doors)
        F.Flare(Point+FVector(0,0,12.),FLinearColor(1.93f,.49f,.08f),112.f,.81f,2,1.46f,true);
}

static void PrimeValve(AField& F,FDockSwarm& Wave)
{
    Wave.ValveReady=false;
    Wave.UsedValve=false;
    const FVector Here=F.Nav.OnFloor(F.GetActorLocation());
    for(int32 J=0;J<88;++J)
    {
        const double Depth=J<40?765.:J<70?525.:360.;
        const double Yaw=Wave.Side*90.+(Wave.Wave%2?69.:-69.)+137.50776*J;
        const FVector P=F.Nav.OnFloor(Here+FRotator(0,Yaw,0).Vector()*Depth);
        if(!F.Nav.Connected(P)||Highline::Reserved(F.Nav.Spans,P,85.)||FMath::Abs(Here.Z-P.Z)>50.||
            !FBreadcrumbPath::Straight(F.Nav,Here,P))continue;
        Wave.Valve=P;
        Wave.ValveReady=true;
        return;
    }
}

static void ValveStep(AField& F,FState& S,const FVector& Feet)
{
    auto& Wave=S.Swarm;
    if(!Wave.ValveReady)return;
    if(Close(Wave.Valve,Feet,173.))
    {
        Wave.ValveReady=false;
        Wave.UsedValve=true;
        F.Shield=FMath::Max(F.Shield,FMath::Min(F.P->MaxHP()*.55f,F.Shield+.19f*F.P->MaxHP()));
        F.DashCD=0.f;
        Disorient(F,Wave.Valve+FVector(0,0,99.),960.f,1.37f);
        F.Flare(Wave.Valve+FVector(0,0,15.),FLinearColor(.04f,1.82f,2.34f),188.f,.56f,2,7.f,true);
        F.Burst(Wave.Valve+FVector(0,0,66.),11,true);
        FluxSoundAtGain(F.GetWorld(),FarSound::Deflect,.54f);
        Announce(S,TEXT("Coolant released   /   Dodge ready   /   Shield restored"),1.75f);
    }
    else if(Wave.Pulse<=0.f)
    {
        F.Flare(Wave.Valve+FVector(0,0,8.),FLinearColor(.04f,1.7f,1.86f),292.f,.71f,2,1.19f,true);
        F.Flare(Wave.Valve+FVector(0,0,54.),FLinearColor(.05f,1.48f,2.31f),58.f,.68f,1,1.32f);
    }
}

static void WarnWave(AField& F,FState& S)
{
    auto& Wave=S.Swarm;
    ++Wave.Wave;
    Wave.Mode=FDockSwarm::EMode::Warning;
    Wave.Delay=Wave.Countdown=Assault::Lead(S.Site,S.Reach,Wave.Last);
    Wave.Initial=Assault::Strength(S.Site,F.P->OutlandsCycle,S.Reach,Wave.Last,Wave.Wave);
    Wave.Group=Assault::Detachment(uint32(F.P->CampaignSeed),S.Site,F.P->OutlandsCycle,S.Reach,Wave.Wave);
    Wave.Side=Assault::Bearing(uint32(F.P->CampaignSeed),S.Site,F.P->OutlandsCycle,S.Reach,Wave.Wave);
    Wave.Doors.Reset();
    Wave.Units.Reset();
    Wave.Alive=0;
    Wave.Pulse=Wave.Age=Wave.Track=0.f;
    Wave.BlockedPlans=0;
    Wave.Approach=S.Marker[Depot].Pos;
    SelectDoors(F,S,Wave);
    S.LastGoal=INDEX_NONE;
    FluxWorldSound(F.GetWorld(),FarSound::StormTell,Wave.Approach,.55f,6000);
}
static void FirstWave(AField& F,FState& S)
{
    S.Swarm={};
    S.Swarm.Last=S.Site==Home&&Stronghold(*F.P);
    S.Swarm.Total=Assault::Waves(S.Site,F.P->OutlandsCycle,S.Reach,S.Swarm.Last);
    S.Hold=0.f;
    S.GuardTime=0.f;
    S.Marked=S.LastGoal=INDEX_NONE;
    S.Focus=S.Site;
    S.Notice=0.f;
    S.RailDuty=S.RailHint=0.f;
    S.SideMove={};
    S.Link=ELink::Off;
    WarnWave(F,S);
}

// Keep every safe door. If the operator pushed through the line, repair
// the affected entrances and point the HUD at the actual lead contact.
static bool RefreshDoors(AField& F,const FState& S,FDockSwarm& Wave,bool& PlayerBlocked)
{
    if(Wave.Doors.Num()!=Wave.Initial)return false;
    const FVector Here=F.Nav.OnFloor(F.GetActorLocation());
    bool Shifted=false;
    for(int32 K=0;K<Wave.Doors.Num();++K)
    {
        FVector& Entry=Wave.Doors[K];
        if(ValidDoor(F,S,Entry,6100.))continue;
        if(!DoorRange(F.GetActorLocation(),Entry,6100.))PlayerBlocked=true;
        auto Out=(Entry-Here).GetSafeNormal2D();
        if(Out.IsNearlyZero())Out=FRotator(0,Wave.Side*90.,0).Vector();
        bool Found=false;
        for(int32 J=0;J<120;++J)
        {
            const double Arc=(J%2?1.:-1.)*((J/2)%20)*6.;
            const FVector Next=F.Nav.OnFloor(Here+Out.RotateAngleAxis(Arc,FVector::UpVector)*(1350.+313.*(J%7)));
            if(!ValidDoor(F,S,Next))continue;
            if(Wave.Doors.ContainsByPredicate([&](const FVector& Other){return FVector::DistSquared2D(Next,Other)<220.*220.;}))continue;
            Entry=Next;
            Shifted=true;
            Found=true;
            break;
        }
        if(!Found)return false;
    }
    if(Shifted)FaceDoors(Wave,Here);
    return true;
}

static bool ReadyDoors(AField& F,const FState& S,FDockSwarm& Wave)
{
    bool PlayerBlocked=false;
    if(!RefreshDoors(F,S,Wave,PlayerBlocked))
    {
        ++Wave.BlockedPlans;
        Wave.Side=(Wave.Side+1)%4;
        Wave.Countdown=Wave.Delay=1.5f;
        SelectDoors(F,S,Wave);
        return false;
    }
    // A blocked original plan gets one short replacement tell. If the
    // player chases the second line, repair again but do not stall combat.
    if(!PlayerBlocked||Wave.BlockedPlans>0)return true;
    ++Wave.BlockedPlans;
    Wave.Countdown=Wave.Delay=.9f;
    return false;
}

static void DeployWave(AField& F,FState& S)
{
    auto& Wave=S.Swarm;
    if(!ReadyDoors(F,S,Wave))
    {
        S.LastGoal=INDEX_NONE;
        MarkDoors(F,Wave);
        Wave.Pulse=.66f;
        FluxWorldSound(F.GetWorld(),FarSound::StormTell,Wave.Approach,.55f,6000);
        return;
    }
    const auto Here=F.GetActorLocation();
    const bool First=!S.Reach&&S.Site==Home&&F.P->OutlandsCycle==0&&!Wave.Last;
    for(int32 K=0;K<Wave.Initial;++K)
    {
        const int32 Type=Assault::ClassAt(Wave.Group,K);
        const float Weight=First?.86f:S.Reach?1.075f:1.f;
        auto& B=Spawn(F,S,Type,Weight);
        B.Pos=B.Prev=Wave.Doors[K];
        B.Turn=float((Here-B.Pos).Rotation().Yaw);
        B.Attack=FMath::Max(B.Attack,(First?1.64f:1.25f)+.135f*K);
        if(B.Actor)
        {
            B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
            Wave.Units.Add(TWeakObjectPtr<AActor>(B.Actor));
        }
        F.Flare(B.At(66),FLinearColor(1.73f,.34f,.075f),135.f,.42f,1,1.36f);
        F.Burst(B.At(45),3,false);
    }
    Wave.Mode=FDockSwarm::EMode::Fighting;
    Wave.Contact=Wave.Doors[0];
    Wave.Alive=Wave.Units.Num();
    Wave.Age=Wave.Pulse=Wave.Track=0.f;
    Wave.Countdown=0.f;
    if(S.Reach)PrimeValve(F,Wave);
    S.LastGoal=INDEX_NONE;
    FluxWorldSound(F.GetWorld(),FarSound::Awaken,Wave.Contact,.52f,6300);
}

static FString WaveCredit(AField& F,const FDockSwarm& Wave)
{
    const int32 Path=F.P->DockPath;
    const int32 Before=F.P->DockXP[Path];
    if(Before>=Dockcraft::Threshold(Dockcraft::Levels))
        return FString::Printf(TEXT("%s    /    Mastered"),DockName(Path));
    TrainDock(F,45+Wave.Initial*6+(Wave.UsedValve?22:0));
    const int32 After=F.P->DockXP[Path];
    return FString::Printf(TEXT("%s    +%d XP    /    Rank %d"),DockName(Path),After-Before,Dockcraft::Rank(After));
}

static void FightWave(AField& F,FState& S,float Dt,const FVector& Feet)
{
    auto& Wave=S.Swarm;
    Wave.Pulse-=Dt;
    Wave.Countdown=FMath::Max(0.f,Wave.Countdown-Dt);
    if(Wave.Warning())
    {
        if(Wave.Countdown<=0.f)DeployWave(F,S);
        else if(Wave.Pulse<=0.f){MarkDoors(F,Wave);Wave.Pulse=.66f;}
        return;
    }
    if(Wave.Clear())
    {
        if(Wave.Countdown>0.f)return;
        if(Wave.Wave<Wave.Total){WarnWave(F,S);return;}
        Wave={};
        S.SideMove={};
        S.LastGoal=INDEX_NONE;
        StartGuardian(F,S);
        return;
    }
    Wave.Age+=Dt;
    ValveStep(F,S,Feet);
    if(Wave.Pulse<=0.f)Wave.Pulse=.53f;
    double Best=MAX_dbl;
    FVector NewPoint=Wave.Contact;
    Wave.Units.RemoveAllSwap([&](const TWeakObjectPtr<AActor>& Member)
    {
        if(!Member.IsValid())return true;
        auto* B=F.Bots.FindByPredicate([&](const FHostile& Other){return Other.Actor==Member.Get()&&Other.HP>0.f;});
        if(!B)return true;
        const double Gap=FVector::DistSquared2D(Feet,B->Pos);
        if(Gap<Best){Best=Gap;NewPoint=B->Pos;}
        return false;
    });
    Wave.Alive=Wave.Units.Num();
    if(Wave.Alive>0)
    {
        // Keep the pinned objective in sync with the remaining contacts.
        Wave.Track-=Dt;
        if(Wave.Track<=0.f||FVector::DistSquared2D(NewPoint,Wave.Contact)>495.*495.)
        {
            Wave.Track=.18f;
            Wave.Contact=NewPoint;
        }
        return;
    }
    Wave.ValveReady=false;
    Wave.Mode=FDockSwarm::EMode::Clear;
    Wave.Countdown=Wave.Delay=Assault::Breather;
    S.SideMove={};
    S.LastGoal=INDEX_NONE;
    F.HP=FMath::Min(F.P->MaxHP(),F.HP+F.P->MaxHP()*.13f);
    if(F.Reload<=0.f)F.FillMag();
    Announce(S,WaveCredit(F,Wave),1.95f);
    FluxSoundAtGain(F.GetWorld(),FarSound::Site(int(S.Kind)),.41f);
}
