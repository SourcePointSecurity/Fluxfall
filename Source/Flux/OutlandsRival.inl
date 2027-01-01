// Included inside Outland::Director. Crews approach a restored work site.
// Staying by the red signal accepts the job. The dock remains a safe stop.
static void RaiseClaim(AField& F,FState& S)
{
    SignalClaim(F,S);
    if(S.Claim<0)return;
    if(auto* M=S.Marker[S.Claim].Halo.Get();M&&F.Paints.IsValidIndex(2))
        M->SetMaterial(0,F.Paints[2]);
}

static void Disperse(AField& F,FState& S)
{
    for(int32 I=F.Bots.Num()-1;I>=0;--I)
    {
        auto& Unit=F.Bots[I];
        bool Member=false;
        for(const auto& MemberActor:S.Rivals)
            if(MemberActor.IsValid()&&MemberActor.Get()==Unit.Actor){Member=true;break;}
        if(!Member)continue;
        F.Flare(Unit.At(95),FLinearColor(1.f,.4f,.1f),112,.38f,1,1.9f);
        if(Unit.Actor)Unit.Actor->Destroy();
        F.Bots.RemoveAtSwap(I);
    }
    for(auto& Actor:S.Rivals)Actor.Reset();
}

static void LaunchCrew(AField& F,FState& S)
{
    constexpr int32 Types[][4]={
        {7,1,17,9},{15,4,3,19},{16,8,1,18},
        {2,3,9,1},{19,10,1,4},{9,17,7,3}};
    static_assert(UE_ARRAY_COUNT(Types)==Fleets);
    const int32 Danger=Risk(S.Site);
    const int32 Allies=Neighbors(S.Site,F.P->OutlandsTaken);
    const int32 Team=FMath::Clamp(2+int32(Danger>=2)+int32(Danger>=4)-int32(Allies>=3),2,4);
    const FVector HomePoint=S.Marker[S.Claim].Pos;
    const FVector Away=(HomePoint-F.GetActorLocation()).GetSafeNormal2D();
    const FVector Facing=Away.IsNearlyZero()?FVector::ForwardVector:Away;
    for(int32 I=0;I<Team;++I)
    {
        auto& Unit=Spawn(F,S,Types[S.Flotilla][I],I==0?2.65f:1.f);
        S.Rivals[I]=Unit.Actor;
        if(!I)S.Leader=Unit.Actor;
        // Keep new actors on the connected street network. Spare escorts
        // can enter from their original validated spawn when space is tight.
        for(int32 Trial=0;Trial<12;++Trial)
        {
            const FVector Goal=HomePoint+Facing.RotateAngleAxis(Trial*31.+I*86.,FVector::UpVector)*(I?1080.:620.);
            if(!F.Nav.Connected(Goal)||!F.Nav.Walkable(Goal)||
                FVector::DistSquared2D(Goal,F.GetActorLocation())<460.*460.)continue;
            bool Open=true;
            for(const auto& Other:F.Bots)
                if(Other.Actor!=Unit.Actor&&FVector::DistSquared2D(Other.Pos,Goal)<210.*210.){Open=false;break;}
            if(!Open)continue;
            Unit.Pos=Unit.Prev=F.Nav.OnFloor(Goal);
            if(Unit.Actor)Unit.Actor->SetActorLocation(Unit.At(85));
            break;
        }
        F.Flare(Unit.At(95),FLinearColor(2.f,.37f,.14f),126,.47f,1,2.4f);
    }
    S.Rival.Start(Danger,Allies);
    S.Hunted=S.Claim;
    S.Hold=0;
    S.LastGoal=INDEX_NONE;
    FluxWorldSound(F.GetWorld(),FarSound::Intercept,HomePoint,.60f,4000);
    Announce(S,FString::Printf(TEXT("%s   /   Stop the captain before cargo lifts"),FleetName(S.Flotilla)),3.f);
}

static void FinishCrew(AField& F,FState& S,bool Won)
{
    const int32 Id=S.Claim;
    if(!S.Rival.Running||Id<0)return;
    const int32 Blocks=S.Rival.Blocks;
    S.Rival.Stop(Won);
    S.Hunted=INDEX_NONE;
    S.Leader.Reset();
    S.LastGoal=INDEX_NONE;
    S.Hold=0.f;
    if(!Won)
    {
        Disperse(F,S);
        FluxSoundAtGain(F.GetWorld(),FarSound::CargoLost,.56f);
        Announce(S,TEXT("Cargo lifted   /   Leave the red site and return to retry"),4.f);
        return;
    }
    // Any surviving escorts are ordinary opponents. Their captain owns the
    // cargo and the only durable reward. Do not touch unrelated patrols.
    for(auto& Actor:S.Rivals)Actor.Reset();
    if(S.Marked==Id)S.Marked=INDEX_NONE;
    S.Claim=INDEX_NONE;
    if(S.Paid(F.P->OutlandsRivals))return;
    F.P->OutlandsRivals|=Bit(S.Site);
    const int32 XP=76+14*Risk(S.Site),Alloy=30+10*Blocks;
    Award(F,XP,Alloy);
    const int32 Drop=F.P->RollLoot(true,VaultTrail::ESource::Cache);
    if(Drop>=0)F.Prize(Drop,F.GetActorLocation());
    Glow(F,S,Id);
    Announce(S,FString::Printf(TEXT("Cargo won   /   +%d XP   +%d Alloy   /   Nearby docks reinforced"),XP,Alloy),6.f);
    FluxSoundAtGain(F.GetWorld(),FarSound::Secured,.53f);
    F.Store();
    F.SavePending=false;
}

static void RivalWatch(AField& F,FState& S,float Dt,const FVector& Feet)
{
    if(S.Claim<0)return;
    auto& Clock=S.Rival;
    if(!Clock.Running)
    {
        const bool Present=Close(S.Marker[S.Claim].Pos,Feet,550.);
        // An expired attempt must be left before it can rearm.
        if(!Present||Clock.Cool>Dt)Clock.Tick(Dt);
        if(!Present||Clock.Cool>0.f||S.GuardTime>0.f||S.Vault.Active())
        {
            S.Hold=0.f;
            return;
        }
        S.Hold+=Dt;
        if(S.Hold>=1.35f)LaunchCrew(F,S);
        return;
    }
    auto* Captain=Find(F,S);
    if(!Captain){FinishCrew(F,S,true);return;}
    if(Clock.Interrupt())
    {
        const bool First=Clock.Blocks==1;
        // The first intercept overloads the shield. Preserve the last hit
        // and all normal kill credit for the player's weapon or ability.
        if(First&&Captain->HP>1.f)Captain->HP=FMath::Max(1.f,Captain->HP-.25f*Captain->Max);
        Captain->Stun=FMath::Max(Captain->Stun,1.6f);
        Captain->Wind=Captain->Dash=0.f;
        Captain->Flash=.24f;
        F.Flare(Captain->At(102),FLinearColor(.13f,1.6f,2.f),141,.6f,1,2.8f);
        FluxSoundAtGain(F.GetWorld(),FarSound::Deflect,.47f);
        Announce(S,First?TEXT("Signal jammed   /   Captain shield broken   +10 Alloy at capture"):
            TEXT("Signal jammed   /   Cargo held   +10 Alloy at capture"),2.75f);
    }
    if(Clock.Tick(Dt)){FinishCrew(F,S,false);return;}
    if(Clock.Jammed>0.f||Clock.Blocks>=3)return;
    const FVector Source=Captain->At(128);
    if(Clock.Scan<=2.2f&&!Clock.Warning)
    {
        Clock.Warning=true;
        F.Flare(Source,FLinearColor(2.f,.4f,.17f),94,2.2f,1,.36f);
        FluxWorldSound(F.GetWorld(),FarSound::StormTell,Source,.45f,4200);
    }
    if(Clock.Scan>0.f)return;
    // A directional scan works even when the physical wall catches every
    // enemy projectile before it reaches the player capsule. No trace deals
    // damage through scenery. The same frontal cover test handles both.
    Clock.Scan=6.25f;
    Clock.Warning=false;
    const FVector Here=F.GetActorLocation();
    if(F.Outlands.Protected(F,{ImpactCue::EKind::Beam,Source-Here}))return;
    // Missed scans yield one class-specific follow-up telegraph.
    const FVector Side=FVector::CrossProduct(FVector::UpVector,(Source-Here).GetSafeNormal2D());
    switch(S.Flotilla)
    {
        case 0:
            for(int32 I=-1;I<=1;++I)F.Bolt(Source,Here+Side*(I*168.),960,8.f);
            break;
        case 1:F.Zone(Here,210.f,13.f,1.63f);break;
        case 2:
            F.Zone(Here-Side*235.,168.f,12.f,1.41f);
            F.Zone(Here+Side*235.,168.f,12.f,1.41f);
            break;
        case 3:F.Bolt(Source,Here+F.GetVelocity().GetClampedToMaxSize2D(440.)*.48,1170.f,13.f);break;
        case 4:
            for(int32 I=0;I<4;++I)F.Zone(Here+Side.RotateAngleAxis(I*90.,FVector::UpVector)*396.,148.f,9.f,1.52f);
            break;
        default:F.Zone(Here+F.GetVelocity().GetClampedToMaxSize2D(460.)*.86,235.f,11.f,1.36f);break;
    }
}
