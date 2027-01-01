// A marked high-risk cache comes with an optional moving bonus. The base
// cache stays in the district after a miss. Its one salvage bit pays both.
static void StartFreight(AField& F,FState& S)
{
    auto& Load=S.Freight;
    if(!Load.Offered()||S.Marked!=Cache||S.Rival.Running||S.Hunted>=0||S.Loaded||
        S.Swarm.Active()||S.BossUp||S.Paid(F.P->OutlandsSalvage)||F.Bots.Num()>9)return;
    const FVector Origin=S.Marker[Cache].Pos;
    // Never materialize a patrol at the player's feet. The ordinary cache
    // can still be collected directly without queuing the side job.
    if(FVector::DistSquared2D(F.GetActorLocation(),Origin)<1640.*1640.)return;
    FVector EscortPoint=Origin;
    bool Placed=false;
    for(int32 I=0;I<24;++I)
    {
        const auto At=F.Nav.OnFloor(Origin+FRotator(0,30.*I,0).Vector()*(I<12?540.:265.));
        if(!F.Nav.Connected(At)||FMath::Abs(At.Z-Origin.Z)>65.||!FBreadcrumbPath::Straight(F.Nav,Origin,At)||
            FVector::DistSquared2D(At,F.GetActorLocation())<1150.*1150.)continue;
        EscortPoint=At;
        Placed=true;
        break;
    }
    for(int32 I=0;I<2;++I)
    {
        auto& Unit=Spawn(F,S,I==0?1:((S.Site+F.P->OutlandsCycle)%2?4:0),I==0?1.7f:1.f);
        if(!I)Load.Carrier=Unit.Actor;else Load.Escort=Unit.Actor;
        if(!I||Placed)
        {
            Unit.Pos=Unit.Prev=I?EscortPoint:Origin;
            if(Unit.Actor)Unit.Actor->SetActorLocation(Unit.At(85));
        }
        Unit.Attack=FMath::Max(Unit.Attack,1.6f);
    }
    Load.Phase=FFreight::EPhase::Watch;
    Load.Signal=Origin;
    Load.Delay=2.25f;
    Load.Clock=Load.Total;
    Announce(S,TEXT("Guarded cache   /   Intercept the carrier for bonus cargo"));
    FluxWorldSound(F.GetWorld(),FarSound::Hidden,Load.Signal,.54f,7200);
}

static void FreightWatch(AField& F,FState& S,float Dt)
{
    auto& Load=S.Freight;
    if(!Load.Active()){StartFreight(F,S);return;}
    auto Finish=[&](bool Won)
    {
        Load.Phase=Won?FFreight::EPhase::Recovered:FFreight::EPhase::Missed;
        Load.Carrier.Reset();
        Load.Escort.Reset();
        S.LastGoal=INDEX_NONE;
        if(!S.BossUp&&!S.Rival.Running)
            Announce(S,Won?TEXT("Cargo recovered   /   Return to the cache for bonus XP and Alloy"):
                TEXT("Cargo lost   /   The regular cache is still available"));
    };
    if(S.BossUp||S.Hunted>=0||S.Loaded||S.Marked!=Cache){Finish(false);return;}
    auto* Runner=F.Bots.FindByPredicate([&](const FHostile& Unit)
        {return Unit.Actor&&Unit.Actor==Load.Carrier.Get()&&Unit.HP>0.f;});
    if(!Runner){Finish(true);return;}
    Load.Signal=Runner->Pos;
    // The escort provides covering fire. A fleeing carrier keeps moving
    // between corners and remains susceptible to every normal stagger.
    if(Load.Chasing())Runner->Attack=FMath::Max(Runner->Attack,.65f);
    const double Radius=Load.Chasing()?98.:FMath::Min(130.,FVector::Dist2D(Load.Street[0],Load.Street[1])*.35);
    const bool Reached=FVector::DistSquared(Load.Signal,Load.Street[Load.Next])<Radius*Radius;
    if(!Load.Chasing())
    {
        Load.Delay-=Dt;
        if(Reached)
        {
            Load.Returning=!Load.Returning;
            Load.Next=Load.Returning?0:1;
        }
        if(Load.Delay>0.f||(FVector::DistSquared2D(F.GetActorLocation(),Load.Signal)>2760.*2760.&&Runner->HP>=Runner->Max))return;
        Load.Phase=FFreight::EPhase::Run;
        Load.Next=1;
        Announce(S,TEXT("Optional cargo   /   +85 XP   +45 Alloy"),2.7f);
        FluxWorldSound(F.GetWorld(),FarSound::Awaken,Load.Signal,.56f,6200);
        return;
    }
    Load.Clock=FMath::Max(0.f,Load.Clock-Dt);
    if(Load.Clock<=0.f){Finish(false);return;}
    if(Reached)
    {
        if(Load.Next+1==Load.Street.Num())
        {
            // The carrier actually leaves by the marked gate. Do not count
            // the escape as a kill or award the escort's regular loot.
            const int32 Index=F.Bots.IndexOfByPredicate([&](const FHostile& Unit){return &Unit==Runner;});
            if(Index!=INDEX_NONE)
            {
                F.Flare(Runner->At(85),FLinearColor(.58f,.32f,1.f),112,.38f,1,1.9f);
                if(Runner->Actor)Runner->Actor->Destroy();
                F.Bots.RemoveAtSwap(Index);
            }
            Finish(false);
            return;
        }
        ++Load.Next;
    }
}
