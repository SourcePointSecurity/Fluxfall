// Lantern Lines. Include inside Outland::Director to share ordinary enemy
// spawning, mastery, leveling, sound settings and the existing save queue.
static FVector SignalPlace(AField& F,const FState& S,int32 Offset,bool Nearby)
{
    const FVector Dock=S.Marker[Depot].Pos;
    const double Far=Nearby?1470.:2320.;
    const auto Eye=F.Eye->GetComponentLocation();
    const FCollisionQueryParams Probe(NAME_None,false,&F);
    for(int32 I=0;I<48;++I)
    {
        const double Yaw=37.*S.Site+Offset*144.+I*105.;
        const auto At=F.Nav.OnFloor(Dock+FRotator(0,Yaw,0).Vector()*(Far-(I/24)*(Nearby?585.:750.)));
        if(!F.Nav.Connected(At)||FMath::Abs(At.Z-Dock.Z)>80.||
            !FBreadcrumbPath::Straight(F.Nav,Dock,At)||
            FVector::DistSquared2D(At,F.GetActorLocation())<675.*675.)continue;
        if(F.GetWorld()->LineTraceTestByChannel(Eye,At+FVector(0,0,131.),ECC_Visibility,Probe))continue;
        if(F.Bots.ContainsByPredicate([&](const FHostile& Unit){return FVector::DistSquared2D(At,Unit.Pos)<292.*292.;}))continue;
        return At;
    }
    // A sealed yard still has all three surveyed order posts.
    return S.Marker[(Offset+S.Site)%3].Pos;
}

static void LineHostile(AField& F,FState& S,int32 Offset,int32 Type,bool Chief=false)
{
    if(!Chief&&F.Bots.Num()>=10)return;
    const FVector At=SignalPlace(F,S,Offset,false);
    auto& Unit=Spawn(F,S,Type,Chief?4.25f:1.f);
    Unit.Pos=Unit.Prev=At;
    Unit.Attack=FMath::Max(Unit.Attack,1.95f);
    if(Unit.Actor)Unit.Actor->SetActorLocation(Unit.At(85));
    if(Chief)
    {
        S.Dispatch.Warden=Unit.Actor;
        S.Dispatch.Signal=Unit.Pos;
    }
    F.Flare(Unit.At(95),FLinearColor(1.6f,.43f,.15f),111,.63f,1,1.57f);
}

static void LinePulse(AField& F,FState& S,float Dt)
{
    auto& D=S.Dispatch;
    D.Flash-=Dt;
    if(D.Flash>0.f)return;
    D.Flash=1.1f;
    const bool Aerial=D.Phase==EDispatch::Storm;
    const FVector Origin=D.Signal+FVector(0,0,Aerial?155.:84.);
    const FLinearColor Color=Aerial?FLinearColor(.18f,.85f,1.35f):FLinearColor(1.3f,.65f,.16f);
    F.Flare(Origin,Color,Aerial?79:98,1.22f,3,.60f);
    if(F.OutputCab.Applied.Compact||F.OutputCab.Applied.Flash<75)return;
    F.Flare(Origin-FVector(0,0,36),Color,36,1.28f,2,.34f);
}

static void FinishStop(AField& F,FState& S)
{
    auto& P=*F.P;
    const int32 Stage=Lines::Stage(S.Site),From=Lines::Back(S.Site);
    const bool Starting=S.Dispatch.Phase==EDispatch::Collect;
    const bool ValidLeg=Starting?Lines::CanCollect(S.Site,P.OutlandsLines,P.OutlandsTaken):
        Lines::CanArrive(From,S.Site,S.EnteredFrom,P.OutlandsLines,P.OutlandsTaken);
    if(!ValidLeg){PauseShipment(S);return;}
    if(!S.Paid(P.OutlandsLines))
    {
        // Set the bit before the award. A checkpoint reload cannot mint
        // an extra case or pay twice for an already serviced pier.
        P.OutlandsLines|=Bit(S.Site);
        if(!Starting)Award(F,Lines::XP(Stage),Lines::Alloy(Stage));
        F.HP=FMath::Min(P.MaxHP(),F.HP+.20f*P.MaxHP());
        F.Shield=FMath::Max(F.Shield,.12f*P.MaxHP());
        F.SavePending=true;
    }
    S.Dispatch={};
    S.GuardTime=5.f;
    S.Breath=6.f;
    S.LastGoal=S.Marked=INDEX_NONE;
    S.Hold=0.f;
    const auto* Title=LineName(Lines::Route(S.Site));
    FluxWorldSound(F.GetWorld(),FarSound::Hidden,S.Marker[Depot].Pos,.51f,5100);
    const int32 Next=Lines::Advance(S.Site);
    if(Next>=0)
    {
        S.Dispatch.Phase=EDispatch::Transit;
        S.Focus=Next;
        const bool Boat=Ferry(S.Site,Toward(S.Site,Next));
        Announce(S,Starting?FString::Printf(TEXT("%s   /   Case aboard   /   %s"),Title,AreaName(Next,S.Reach)):
            FString::Printf(TEXT("+%d XP   +%d Alloy   /   %s to %s"),Lines::XP(Stage),Lines::Alloy(Stage),
                Boat?TEXT("Ferry"):TEXT("Gate"),AreaName(Next,S.Reach)),4.1f);
    }
    else
    {
        S.Focus=S.Site;
        Announce(S,FString::Printf(TEXT("%s complete   /   +%d XP   +%d Alloy   /   +12%% shield"),Title,
            Lines::XP(Stage),Lines::Alloy(Stage)),6.5f);
    }
}

static void LineStep(AField& F,FState& S,float Dt,const FVector& Feet)
{
    auto& D=S.Dispatch;
    const FVector Dock=S.Marker[Depot].Pos;
    const bool Inside=Close(Dock,Feet,347.);
    const int32 Line=Lines::Route(S.Site);
    if(D.Carrying())return;
    if(D.Phase==EDispatch::Collect||D.Phase==EDispatch::Return)
    {
        D.Hold=Inside?D.Hold+Dt:FMath::Max(0.f,D.Hold-1.4f*Dt);
        if(D.Hold>=1.2f)FinishStop(F,S);
        return;
    }
    if(!D.Started)
    {
        if(!Inside)return;
        D.Started=true;
        S.LastGoal=INDEX_NONE;
        D.Strike=.8f;
        if(D.Phase==EDispatch::Recover||D.Phase==EDispatch::Storm)
        {
            D.Signal=SignalPlace(F,S,1,D.Phase==EDispatch::Storm);
            FluxWorldSound(F.GetWorld(),FarSound::StormTell,D.Signal,.43f,4100);
            if(D.Phase==EDispatch::Recover)LineHostile(F,S,2,Line%2?3:1);
        }
        if(D.Phase==EDispatch::Relay)
        {
            LineHostile(F,S,1,1);
            LineHostile(F,S,2,Line%2?1:3);
            D.Strike=4.f;
        }
        if(D.Phase==EDispatch::Final)
        {
            constexpr int32 Leaders[]={15,2,17,7,4,16,8,19,1,9};
            static_assert(UE_ARRAY_COUNT(Leaders)==Lines::Count);
            LineHostile(F,S,1,Leaders[Line],true);
            LineHostile(F,S,2,Line%2?1:3);
            D.Strike=4.3f;
            FluxSoundAtGain(F.GetWorld(),FarSound::Awaken,.48f);
        }
        // The order card changes immediately. Dismiss the arrival banner
        // instead of printing the same instruction in two places.
        S.Notice=0.f;
        return;
    }
    if(D.Phase==EDispatch::Recover)
    {
        LinePulse(F,S,Dt);
        if(!Close(D.Signal,Feet,265.))return;
    }
    else if(D.Phase==EDispatch::Relay)
    {
        D.SinceBlock=FMath::Max(0.f,D.SinceBlock-Dt);
        if(!Close(Dock,Feet,800.))return;
        D.Hold+=Dt;
        if(D.Strike>0.f)
        {
            D.Strike-=Dt;
            if(D.Strike<=0.f)LineHostile(F,S,3,Line%2?4:0);
        }
        if(D.Hold<8.f)return;
        FinishStop(F,S);
        return;
    }
    else if(D.Phase==EDispatch::Storm)
    {
        LinePulse(F,S,Dt);
        D.Strike-=Dt;
        if(D.Strike<=0.f&&Close(D.Signal,Feet,2900.))
        {
            F.Zone(Feet,235.f,12.f,1.28f);
            D.Strike=3.7f;
        }
        const auto Eye=F.Eye->GetComponentLocation(),Goal=D.Signal+FVector(0,0,155.);
        if(F.Aim>.50f&&(F.GetControlRotation().Vector()|(Goal-Eye).GetSafeNormal())>.976&&
            FVector::DistSquared(Eye,Goal)<2900.*2900.&&
            !F.GetWorld()->LineTraceTestByChannel(Eye,Goal,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
            D.Hold+=Dt;
        if(D.Hold<2.4f)return;
        FluxWorldSound(F.GetWorld(),FarSound::StormHit,D.Signal,.49f,4900);
    }
    else if(D.Phase==EDispatch::Final)
    {
        const auto* Chief=F.Bots.FindByPredicate([&](const FHostile& H)
            {return H.Actor&&H.Actor==D.Warden.Get()&&H.HP>0.f;});
        if(Chief)
        {
            D.Signal=Chief->Pos;
            D.Hold=1.2f*(1.f-Chief->HP/FMath::Max(1.f,Chief->Max));
            D.Strike-=Dt;
            if(D.Strike<=0.f)
            {
                F.Zone(Feet,255.f,15.f,1.33f);
                if(Line%2)F.Zone(Feet+F.GetVelocity().GetClampedToMaxSize2D(390.),203.f,12.f,1.67f);
                D.Strike=Chief->HP>Chief->Max*.5f?5.7f:3.8f;
            }
            return;
        }
    }
    else return;
    D={};
    D.Phase=EDispatch::Return;
    S.LastGoal=INDEX_NONE;
    Announce(S,TEXT("Case ready   /   Bring it to the dock mast"));
    FluxWorldSound(F.GetWorld(),FarSound::Hidden,Dock,.49f,5400);
}
