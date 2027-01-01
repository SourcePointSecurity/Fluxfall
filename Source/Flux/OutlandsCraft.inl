// Called by the ordinary checkpoint, freight, rival and guardian payout path.
// Character and class XP are awarded independently by the combat system.
static void TrainDock(AField& F,int32 XP)
{
    auto& P=*F.P;
    if(XP<=0||!P.DockXP.IsValidIndex(P.DockPath))return;
    int32& Value=P.DockXP[P.DockPath];
    Value=FMath::Clamp(Value+FMath::Min(9000,XP),0,9000);
    F.SavePending=true;
}

static bool DockVisible(AField& F,FVector Eye,FVector Goal)
{
    return !F.GetWorld()->LineTraceTestByChannel(Eye,Goal,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}

static void Disorient(AField& F,const FVector& Point,float Radius,float Duration)
{
    for(auto& Bot:F.Bots)
    {
        if(Bot.HP<=0.f||!Bot.Actor||Bot.Boss()||FVector::DistSquared(Bot.Pos,Point)>Radius*Radius||
            !DockVisible(F,Point,Bot.At(95)))continue;
        Bot.Wind=Bot.Dash=0.f;
        Bot.Stun=FMath::Max(Bot.Stun,Duration);
        Bot.Attack=FMath::Max(Bot.Attack,.5f);
        F.Flare(Bot.At(136),FLinearColor(.1f,1.45f,1.8f),94.f,.35f,1,1.4f);
    }
}

static int32 DockArc(AField& F,int32 Tier)
{
    // Plan each jump after resolving damage. Kills can reorder the live array.
    TArray<TWeakObjectPtr<AActor>,TInlineAllocator<3>> Hit;
    FVector Source=F.GetActorLocation()+FVector(0,0,46);
    for(int32 Hop=0;Hop<(Tier>=3?3:1);++Hop)
    {
        double Best=Hop==0?2700.*2700.:1250.*1250.;
        int32 Index=INDEX_NONE;
        for(int32 I=0;I<F.Bots.Num();++I)
        {
            const auto& B=F.Bots[I];
            const double Dist=FVector::DistSquared(Source,B.At(95));
            if(B.HP<=0.f||!B.Actor||B.Cloaked||Dist>=Best||
                Hit.ContainsByPredicate([&](const auto& A){return A.Get()==B.Actor;})||
                !DockVisible(F,Source,B.At(95)))continue;
            Index=I;
            Best=Dist;
        }
        if(Index==INDEX_NONE)break;
        auto& Target=F.Bots[Index];
        Hit.Add(TWeakObjectPtr<AActor>(Target.Actor));
        const FVector Point=Target.At(95);
        for(int32 I=1;I<=6;++I)
            F.Flare(FMath::Lerp(Source,Point,double(I)/6.),FLinearColor(.31f,1.27f,3.f),28.f,.22f,1,1.45f);
        F.Flare(Point,FLinearColor(.73f,.51f,2.36f),125.f,.33f,1,2.f);
        Source=Point;
        if(Tier>=4)Target.Marked=FMath::Max(Target.Marked,3.5f);
        F.Damage(Index,(29.f+FMath::Min(F.P->Level,1200)*1.72f)*(1.f-.16f*Hop));
    }
    return Hit.Num();
}

static void DockPower(AField& F,FState& S,float Dt)
{
    const auto& P=*F.P;
    const int32 Path=P.DockPath;
    if(!P.DockXP.IsValidIndex(Path))return;
    const int32 Tier=Dockcraft::Rank(P.DockXP[Path]);
    S.SkillWait=FMath::Max(0.f,S.SkillWait-Dt);
    S.SkillFlash=FMath::Max(0.f,S.SkillFlash-Dt);
    const int32 Starts=F.Calling.Starts+F.Arts.Slots[0].Starts+F.Arts.Slots[1].Starts+F.Arts.Slots[2].Starts;
    const bool Cast=Starts>S.SkillsSeen;
    S.SkillsSeen=Starts;
    const bool Block=S.Guard>S.LastBlock+.001f;
    S.LastBlock=S.Guard;
    const bool Dash=S.DashPending&&!S.Roll.Active();
    const bool Landed=Dash&&S.WasRolling&&S.InCover;
    if(Dash){S.DashPending=false;S.WasRolling=false;}
    if(S.SkillWait>0.f||F.Dead||F.HP<=0.f)return;
    const FVector Center=F.GetActorLocation();
    if(Path==0)
    {
        if(!Dash)return;
        const int32 Mag=P.Magazine();
        if(F.Ammo<Mag&&F.Reload<=0.f)
        {
            F.Ammo=FMath::Min(Mag,F.Ammo+FMath::Max(1,(Mag+4)/5));
            F.Mags.Add(P.Equipped,F.Ammo);
        }
        else if(Tier==1)return; // With no round to grant, preserve the next ready dodge.
        if(Tier>=2)Disorient(F,Center,690.f,.85f);
        if(Tier>=3)F.Shield=FMath::Max(F.Shield,FMath::Min(F.Shield+.08f*P.MaxHP(),.40f*P.MaxHP()));
        if(Tier>=4&&Landed)F.Nova(Center,.36f,true);
        if(Tier>=6)F.DashCD=0.f;
    }
    else if(Path==1)
    {
        if(!Block)return;
        F.Nova(Center,Tier>=6?.64f:.29f,true);
        if(Tier>=2)F.HP=FMath::Min(P.MaxHP(),F.HP+.08f*P.MaxHP());
        if(Tier>=3)F.DashCD=0.f;
        if(Tier>=4)F.FillMag();
    }
    else
    {
        if(!Cast||!DockArc(F,Tier))return;
        if(Tier>=2)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+.12f*F.Magic.MaxMana);
        if(Tier>=6)F.Nova(Center,.25f,true);
    }
    S.SkillWait=Dockcraft::Cooldown(Path,Tier);
    S.SkillFlash=1.25f;
    F.Flare(Center-FVector(0,0,77),Path==0?FLinearColor(.11f,1.7f,1.23f):
        Path==1?FLinearColor(2.f,.95f,.2f):FLinearColor(.46f,.65f,2.26f),132.f,.42f,2,3.f,true);
    if(S.Notice<=.3f&&!S.Swarm.Active())
    {
        S.Receipt=FString::Printf(TEXT("%s   /   Rank %d"),DockName(Path),Tier);
        S.Notice=1.25f;
    }
}
