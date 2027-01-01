// Test-only -FluxTidePlay, reached through HarborRun with an empty disposable
// profile. No teleports, inventory changes, clock skips or scripted damage.
// Walk and shoot both openings. Use the actual chart to train, cross and
// return, and verify independent paid masks and both skill balances in play.
if(TidePlay)
{
    const int32 Bank=S.Reach;
    const int32 Path=1+(P.Hero%2);
    if(S.Site!=Home||Bank<0||Bank>1||P.OutlandsReach!=Bank||
        P.DockXP.Num()!=Dockcraft::Branches||S.Kind!=(Bank?EJob::Break:EJob::Light))
    {Fail(TEXT("unexpected shore or loadout"));return;}
    if(!S.Started){Pad.Write(PC,Dt);return;}
    if(Run.Trips==2&&!Bank)
    {
        if(!Won||!Has(P.OutlandsOtherTaken,Home)||!Has(P.OutlandsOtherSeen,Home)||
           P.OutlandsJobs[Home]!=7||!P.OutlandsOtherJobs.IsValidIndex(Home)||P.OutlandsOtherJobs[Home]!=7||
           F.Chart||Run.Wards!=3||Run.Raids[0]!=3||Run.Raids[1]!=7||Run.Cleared[0]!=3||Run.Cleared[1]!=7||
           P.DockPath!=Path||P.DockXP[0]!=Run.PilotXP||P.DockXP[0]<200||P.DockXP[Path]<200||
           P.DockXP[3-Path]||P.Level<2||P.Kills<29||Run.Shots<3||
           Run.Maps[0]!=F.LayoutSeed||Run.Maps[0]==Run.Maps[1])
        {Fail(TEXT("round-trip attestation"));return;}
        UE_LOG(LogTemp,Display,TEXT("FluxTidePlay complete PASS hero=%d class=%d seed=%d shores=2 orders=6 waves=5 arrivals=27 guardians=2 trips=2 layouts=%d,%d level=%d path=%d training=%d,%d kills=%d shots=%d seconds=%.2f deaths=%d writes=0"),
            P.Hero,P.Calling(),P.CampaignSeed,Run.Maps[0],Run.Maps[1],P.Level,Path,P.DockXP[0],P.DockXP[Path],
            P.Kills,Run.Shots,T-16.f,Run.Deaths);
        Run.Closed=true;
        FPlatformMisc::RequestExit(false);return;
    }
    if(Run.Trips!=Bank&&F.Chart){Pad.Write(PC,Dt);return;}
    if(Run.Trips!=Bank){Fail(TEXT("passage unavailable"));return;}
    Run.Maps[Bank]=F.LayoutSeed;
    if(S.BossUp)Run.Wards|=1<<Bank;
    const auto& AssaultWave=S.Swarm;
    if(AssaultWave.Fighting()||AssaultWave.Clear())
    {
        if(AssaultWave.Wave<1||AssaultWave.Wave>2+Bank||AssaultWave.Initial!=3+Bank+AssaultWave.Wave)
        {Fail(TEXT("unexpected assault wave"));return;}
        const int32 BitMask=1<<(AssaultWave.Wave-1);
        if(AssaultWave.Fighting()&&!(Run.Raids[Bank]&BitMask))
        {
            if(AssaultWave.Units.Num()!=AssaultWave.Initial){Fail(TEXT("entry count"));return;}
            Run.Raids[Bank]|=BitMask;
            UE_LOG(LogTemp,Display,TEXT("FluxTidePlay wave shore=%d wave=%d troops=%d kind=%d at=%.2f"),
                Bank,AssaultWave.Wave,AssaultWave.Initial,AssaultWave.Group,T-16.f);
        }
        if(AssaultWave.Clear())Run.Cleared[Bank]|=BitMask;
    }
    if(Bank&&(!Has(P.OutlandsOtherTaken,Home)||P.DockPath!=Path||P.DockXP[0]!=Run.PilotXP||
        P.OutlandsOtherJobs.Num()!=Sites||P.OutlandsOtherJobs[Home]!=7))
    {Fail(TEXT("retained Lantern Coast profile"));return;}
    if(Won&&(F.Chart||ReachReady(F,S)))
    {
        if(T>=Run.Menu)
        {
            Run.Menu=T+.28f;
            if(!F.Chart)Pad.Right=true;
            else if(S.Training)
            {
                if(Bank){Fail(TEXT("unexpected school visit"));return;}
                if(S.TrainingPick==Path)Pad.A=true;
                else Pad.RB=true;
            }
            else if(!Bank&&P.DockPath!=Path)Pad.Study=true;
            else if(S.Confirmed==Sites+1)
            {
                if(!Bank)Run.PilotXP=P.DockXP[0];
                UE_LOG(LogTemp,Display,TEXT("FluxTidePlay earned shore=%d mask=%d xp0=%d xp1=%d xp2=%d path=%d level=%d kills=%d at=%.2f"),
                    Bank,S.Task,P.DockXP[0],P.DockXP[1],P.DockXP[2],P.DockPath,P.Level,P.Kills,T-16.f);
                Pad.A=true;
                ++Run.Trips;
            }
            else if(S.Confirmed!=INDEX_NONE||S.Panel){Fail(TEXT("unexpected charter panel"));return;}
            else if(!ReachReady(F,S))Pad.B=true;
            else Pad.Passage=true;
        }
        Pad.Write(PC,Dt);return;
    }
    if(F.Chart){Fail(TEXT("unexpected atlas before payout"));return;}
}
