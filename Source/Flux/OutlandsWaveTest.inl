// Native layout and training probes. They operate exclusively within the
// disposable replay started by -FluxTest -FluxTrial -FluxOutlands.
bool InspectWard(AField& F,const FState& S,int32& Waves,int32& Doors,int32& Valves)
{
    using namespace Director;
    if(!F.Test||!F.TrialMode||!Journey(F)||!F.P||!F.Ready)return false;
    int32 LastTeam=INDEX_NONE;
    for(int32 Phase=0;Phase<1+int32(S.Site==Home);++Phase)
    {
        const int32 Total=Assault::Waves(S.Site,F.P->OutlandsCycle,S.Reach,Phase!=0);
        LastTeam=INDEX_NONE;
        for(int32 I=1;I<=Total;++I)
        {
            FDockSwarm W;
            W.Wave=I;
            W.Initial=Assault::Strength(S.Site,F.P->OutlandsCycle,S.Reach,Phase!=0,I);
            W.Group=Assault::Detachment(uint32(F.P->CampaignSeed),S.Site,F.P->OutlandsCycle,S.Reach,I);
            W.Side=Assault::Bearing(uint32(F.P->CampaignSeed),S.Site,F.P->OutlandsCycle,S.Reach,I);
            if(W.Group==LastTeam||W.Initial>Assault::Ranks||W.Initial<4)return false;
            LastTeam=W.Group;
            W.Mode=FDockSwarm::EMode::Warning;
            W.Delay=Assault::Lead(S.Site,S.Reach,Phase!=0);
            FDockSwarm Repeat=W;
            if(!SelectDoors(F,S,W)||!SelectDoors(F,S,Repeat)||W.Doors.Num()!=W.Initial||
                !ReadyDoors(F,S,W)||W.Countdown!=0.f||W.BlockedPlans||W.Delay!=Repeat.Delay||
                W.Doors!=Repeat.Doors||W.Approach!=Repeat.Approach)return false;

            // Simulate sprinting into the lead entrance without teleporting
            // the live pilot. Only that door moves. Chasing its replacement
            // must not buy a second countdown or disguise the actual bearing.
            const FVector Feet=F.Nav.OnFloor(F.GetActorLocation());
            const FVector Blocked=Feet+(W.Approach-Feet).GetSafeNormal2D()*125.;
            for(int32 Attempt=0;Attempt<2;++Attempt)
            {
                Repeat.Countdown=0.f;
                Repeat.Approach=Repeat.Doors[0]=Blocked;
                Repeat.Side=(W.Side+2)%4;
                if(ReadyDoors(F,S,Repeat)!=(Attempt==1)||Repeat.BlockedPlans!=1||
                    !Repeat.Warning()||Repeat.Doors.Num()!=W.Initial||Repeat.Approach!=Repeat.Doors[0]||
                    !ValidDoor(F,S,Repeat.Approach))return false;
                const double Bearing=(Repeat.Approach-Feet).Rotation().Yaw;
                if(Repeat.Side!=FMath::RoundToInt((Bearing+360.)/90.)%4||
                    Repeat.Countdown!=(Attempt==0?.9f:0.f)||Repeat.Delay!=.9f)return false;
                for(int32 K=1;K<W.Initial;++K)
                    if(Repeat.Doors[K]!=W.Doors[K]||
                        FVector::DistSquared2D(Repeat.Doors[K],Repeat.Approach)<220.*220.)return false;
            }
            for(int32 K=0;K<W.Initial;++K)
            {
                const FVector At=W.Doors[K];
                FHostile Host;
                Host.Type=Assault::ClassAt(W.Group,K);
                if(Host.Boss()||!ValidDoor(F,S,At)||!F.Nav.Connected(At)||At.ContainsNaN())return false;
                for(int32 J=0;J<K;++J)
                    if(FVector::DistSquared2D(At,W.Doors[J])<220.*220.)return false;
                ++Doors;
            }
            if(S.Reach)
            {
                PrimeValve(F,W);
                if(W.ValveReady)
                {
                    if(!F.Nav.Connected(W.Valve)||FVector::Dist2D(W.Valve,F.GetActorLocation())<310.)
                        return false;
                    ++Valves;
                }
            }
            ++Waves;
        }
    }
    return true;
}

bool ExerciseDockcraft(AField& F,FState& S)
{
    using namespace Director;
    if(!F.Test||!F.TrialMode||!Journey(F)||!F.P||!F.Ready||!F.Bots.IsEmpty())return false;
    auto& P=*F.P;
    if(P.DockXP.Num()!=Dockcraft::Branches)return false;
    const FVector Here=F.Nav.OnFloor(F.GetActorLocation());
    TArray<FVector> Points;
    for(int32 I=0;I<100&&Points.Num()<3;++I)
    {
        const FVector Point=F.Nav.OnFloor(Here+FRotator(0,I*137.5,0).Vector()*(320.+(I%5)*60.));
        if(!F.Nav.Connected(Point)||!DockVisible(F,Here+FVector(0,0,135.),Point+FVector(0,0,95.))||
            Points.ContainsByPredicate([&](const auto& At){return FVector::DistSquared2D(Point,At)<185.*185.||
                !DockVisible(F,At+FVector(0,0,95.),Point+FVector(0,0,95.));}))continue;
        Points.Add(Point);
        FHostile& Unit=Spawn(F,S,1);
        Unit.Prev=Unit.Pos=Point;
        Unit.HP=Unit.Max=100000.f;
        Unit.Actor->SetActorLocation(Unit.At(85));
    }
    if(Points.Num()!=3)return false;
    for(int32 Path=0;Path<Dockcraft::Branches;++Path)
    {
        P.DockPath=Path;
        for(int32 Tier=1;Tier<=Dockcraft::Levels;++Tier)
        {
            P.DockXP[Path]=0;
            TrainDock(F,Dockcraft::Threshold(Tier));
            if(Dockcraft::Rank(P.DockXP[Path])!=Tier)return false;
            S.Guard=S.LastBlock=S.SkillWait=0.f;
            S.SkillsSeen=F.Calling.Starts+F.Arts.Slots[0].Starts+F.Arts.Slots[1].Starts+F.Arts.Slots[2].Starts;
            F.DashCD=3.f;
            F.Shield=F.Reload=F.Magic.Mana=0.f;
            F.HP=.45f*P.MaxHP();
            F.Ammo=0;
            for(auto& B:F.Bots){B.Stun=B.Marked=0.f;B.HP=B.Max;}
            if(Path==0){S.DashPending=true;S.WasRolling=true;S.InCover=true;}
            else if(Path==1)S.Guard=.5f;
            else ++F.Calling.Starts;
            DockPower(F,S,.016f);
            S.InCover=false;
            int32 Hits=0,Marks=0;
            for(const auto& B:F.Bots){Hits+=int32(B.HP<B.Max);Marks+=int32(B.Marked>0.f);}
            if(S.SkillWait!=Dockcraft::Cooldown(Path,Tier))return false;
            if(Path==0&&(!F.Ammo||F.Mags.FindRef(P.Equipped)!=F.Ammo||((F.DashCD==0.f)!=(Tier>=6))||((F.Shield>0)!=(Tier>=3))||
                (Tier>=2&&F.Bots[0].Stun<=0.f)||((Hits>0)!=(Tier>=4))))return false;
            if(Path==1&&(!Hits||((F.DashCD==0.f)!=(Tier>=3))||
                ((F.HP>.46f*P.MaxHP())!=(Tier>=2))||((F.Ammo>0)!=(Tier>=4))))return false;
            if(Path==2&&(Hits!=(Tier>=3?3:1)||(Tier>=4&&Marks!=3)||
                (Tier>=2&&F.Magic.Mana<=0.f)))return false;
            const float Wait=S.SkillWait;
            S.Guard=.5f;
            S.DashPending=true;
            ++F.Calling.Starts;
            DockPower(F,S,.016f);
            if(S.SkillWait>=Wait||S.SkillWait<Wait-.02f)return false;
        }
    }
    for(int32 I=0;I<Dockcraft::Branches;++I)if(P.DockXP[I]!=9000)return false;
    {
        // Slipstream I should never consume its charge on a full magazine
        // or during an existing reload. A successful top-up must survive
        // the same magazine lookup that Equip performs on a weapon swap.
        P.DockPath=0;
        P.DockXP[0]=0;
        F.FillMag();
        S.SkillWait=0.f;
        S.DashPending=true;
        DockPower(F,S,.016f);
        if(S.SkillWait>0.f||F.Ammo!=P.Magazine())return false;
        --F.Ammo;F.Mags.Add(P.Equipped,F.Ammo);
        F.Reload=.75f;
        S.DashPending=true;
        DockPower(F,S,.016f);
        if(S.SkillWait>0.f||F.Ammo!=P.Magazine()-1)return false;
        F.Reload=0.f;
        S.DashPending=true;
        DockPower(F,S,.016f);
        if(S.SkillWait!=Dockcraft::Cooldown(0,1)||F.Mags.FindRef(P.Equipped)!=P.Magazine())return false;
        TGuardValue<bool> KeepPending(F.SavePending,false);
        FDockSwarm Wave;
        Wave.Initial=4;
        const int32 Limit=Dockcraft::Threshold(Dockcraft::Levels);
        for(int32 Path=0;Path<Dockcraft::Branches;++Path)
        {
            P.DockPath=Path;
            P.DockXP[Path]=0;
            Wave.UsedValve=false;
            if(!WaveCredit(F,Wave).Contains(TEXT("+69 XP"))||P.DockXP[Path]!=69||!F.SavePending)return false;
            Wave.UsedValve=true;
            if(!WaveCredit(F,Wave).Contains(TEXT("+91 XP"))||P.DockXP[Path]!=160)return false;
            P.DockXP[Path]=Limit-7;
            F.SavePending=false;
            const FString Receipt=WaveCredit(F,Wave);
            if(!Receipt.Contains(TEXT("+7 XP"))||!Receipt.Contains(TEXT("Rank 6"))||
                !F.SavePending||P.DockXP[Path]!=Limit)return false;
            F.SavePending=false;
            const FString Mastered=WaveCredit(F,Wave);
            if(!Mastered.Contains(TEXT("Mastered"))||Mastered.Contains(TEXT("+"))||
                F.SavePending||P.DockXP[Path]!=Limit)return false;
        }
    }
    P.DockPath=0;
    P.DockXP.Init(0,Dockcraft::Branches);
    return true;
}
