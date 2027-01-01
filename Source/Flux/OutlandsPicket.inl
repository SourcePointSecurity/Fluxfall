// Included inside Outland::Director. Keep the captain and escort by weak actor
// identity. Spawning, killing or reordering F.Bots must never invalidate them.
static bool OpenStreet(const AField& F,const FState& S)
{
    return !S.BossUp&&!S.Dispatch.Active()&&!S.Rival.Running&&!S.Freight.Active()&&
        S.Hunted==INDEX_NONE&&!S.Paid(F.P->OutlandsTaken)&&S.Task!=7;
}

static void PicketBlink(AField& F,FVector At,bool Urgent)
{
    const FLinearColor Amber=Urgent?FLinearColor(1.f,.14f,.05f):FLinearColor(1.f,.56f,.035f);
    F.Flare(At,Amber,76,.34f,1,2.5f);
    // Two converging blades identify the caller even with muted audio.
    for(int32 I:{-1,1})
    {
        const FVector Tip=At+FVector(0,0,34);
        const FVector Side=FVector::CrossProduct((At-F.GetActorLocation()).GetSafeNormal2D(),FVector::UpVector);
        F.TraceLight(Tip+Side*double(I*45)+FVector(0,0,39),Tip,1,4.f,.31f);
    }
}

static bool PicketStart(AField& F,FState& S)
{
    const int32 Danger=Risk(S.Site);
    const int32 Seats=Picket::Ranks(Danger);
    if(!S.Call.Available()||!OpenStreet(F,S)||F.Bots.Num()+Seats>Picket::Capacity(Danger))return false;
    if(S.Site==Home&&F.P->OutlandsCycle==0&&F.P->Wave==1&&
       (S.Ticket==INDEX_NONE||CountPins(S.Task)==0||(!S.TriedRail&&CountPins(S.Task)<2)||S.RailDuty>0.f))return false;
    if(!S.Call.Ring(uint32(F.P->CampaignSeed),S.Site,F.P->OutlandsCycle))return false;
    S.Blink=.54f;
    for(int32 I=0;I<Seats;++I)
    {
        const int32 Type=Picket::Seat(S.Call.Crew,I);
        auto& Unit=Spawn(F,S,Type,I==0?1.66f:.96f);
        Unit.Attack=FMath::Max(Unit.Attack,1.45f+.19f*I);
        S.Sentries[I]=Unit.Actor;
        if(!I)
        {
            PicketBlink(F,Unit.At(175),false);
            FluxWorldSound(F.GetWorld(),FarSound::StormTell,Unit.Pos,.48f,6400);
        }
        else F.Flare(Unit.At(54),FLinearColor(1.f,.36f,.055f),82,.29f,1,1.65f);
    }
    S.Ticket=F.P->Kills;
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxPlayMetrics"))||FParse::Param(FCommandLine::Get(),TEXT("FluxPicket")))
        UE_LOG(LogTemp,Display,TEXT("Picket start site=%d crew=%d seats=%d cap=%d peak=%d window=%.3f"),S.Site,S.Call.Crew,Seats,Picket::Capacity(Danger),F.Bots.Num(),S.Call.Limit);
#endif
    return true;
}

static void PicketStep(AField& F,FState& S,float Dt)
{
    using Picket::EAnswer;
    if(!S.Call.Live()){S.Call.Step(Dt,false,false);return;}
    const auto* Lead=S.Sentries[0].Get();
    const auto* Caller=Lead?F.Bots.FindByPredicate([Lead](const FHostile& H){return H.Actor==Lead&&H.HP>0.f;}):nullptr;
    const bool Alive=Caller!=nullptr;
    const auto Result=S.Call.Step(Dt,OpenStreet(F,S),Alive);
    if(Result==EAnswer::Quiet)
    {
        S.Blink-=Dt;
        if(Caller&&S.Blink<=0.f)
        {
            const bool Urgent=S.Call.Time<=2.f;
            S.Blink=Urgent?.31f:.61f;
            PicketBlink(F,Caller->At(175),Urgent);
        }
        return;
    }
    const int32 Danger=Risk(S.Site);
    const int32 Seats=Picket::Ranks(Danger);
    int32 Affected=0;
    if(Result==EAnswer::Kill||Result==EAnswer::Turn)
    {
        const bool Parry=Result==EAnswer::Turn;
        for(auto& B:F.Bots)
        {
            if(!B.Actor||B.HP<=0.f||B.Boss())continue;
            for(int32 I=0;I<Seats;++I)if(S.Sentries[I].Get()==B.Actor)
            {
                B.Stun=FMath::Max(B.Stun,Parry?2.15f:1.35f);
                B.Wind=B.Dash=0.f;
                B.Attack=FMath::Max(B.Attack,.45f);
                F.Flare(B.At(98),FLinearColor(.03f,.89f,.96f),129,.45f,1,1.55f);
                ++Affected;
                break;
            }
        }
        // Offer a shield top-up with a ceiling. Never shrink a stronger shield.
        const float Limit=F.P->MaxHP()*.38f;
        const float Bonus=F.P->MaxHP()*Picket::Return(Danger,Parry);
        F.Shield=FMath::Max(F.Shield,FMath::Min(Limit,F.Shield+Bonus));
        if(S.Notice<1.f)Announce(S,Parry?TEXT("Call reflected   /   Patrol stunned"):TEXT("Signal cut   /   No reinforcements"),2.1f);
        FluxSoundAtGain(F.GetWorld(),FarSound::Hidden,.45f);
    }
    else if(Result==EAnswer::Reinforce)
    {
        // The player can cross a checkpoint during the call. Other encounters
        // keep their seats and can reduce or suppress the relief detail.
        const int32 Count=FMath::Min(Picket::Capacity(Danger)-F.Bots.Num(),Picket::Relief(Danger));
        for(int32 I=0;I<Count;++I)
        {
            auto& Unit=Spawn(F,S,Picket::Seat(S.Call.Crew,6+I));
            Unit.Attack=FMath::Max(Unit.Attack,1.44f+I*.21f);
            F.Flare(Unit.At(85),FLinearColor(1.f,.145f,.05f),135,.5f,1,1.58f);
            ++Affected;
        }
        if(Affected>0)
        {
            if(S.Notice<1.f)Announce(S,FString::Printf(TEXT("Signal sent   /   %d reinforcements"),Affected),2.55f);
            FluxSoundAtGain(F.GetWorld(),FarSound::Awaken,.47f);
        }
    }
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxPlayMetrics"))||FParse::Param(FCommandLine::Get(),TEXT("FluxPicket")))
        UE_LOG(LogTemp,Display,TEXT("Picket answer site=%d crew=%d outcome=%d affected=%d active=%d"),S.Site,S.Call.Crew,int32(Result),Affected,F.Bots.Num());
#endif
    for(auto& Seat:S.Sentries)Seat.Reset();
}
