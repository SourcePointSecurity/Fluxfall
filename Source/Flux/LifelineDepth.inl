// Nonshipping only. This is a single isolated mission, separate from the
// staged sweep and sixty fresh title-screen pilots. Seed progression once,
// then restrict the pilot to the same controller and turn path as the tours.
namespace LifelineHarbor
{
// Count player seconds once per frame, even if several allies cross the
// same ray. Role time is additive and ignores holds and revives. These
// estimates are not traces and never touch the simulation or its RNG.
struct FDeckSample
{
    double Seconds=0,Aiming=0,Overlap=0,Duty=0,Outside=0;
    double Original=0,Posed=0,Peeking=0;
    int32 PriorSide=0,Crossings=0;
    static bool InFront(const FVector& Eye,const FVector& Forward,const FVector& Feet,float Duck=0.f)
    {
        const double Flat=Forward.SizeSquared2D();
        if(Flat<=.001)return false;
        const FVector Diff=Feet-Eye;
        const double Along=(Diff.X*Forward.X+Diff.Y*Forward.Y)/Flat;
        if(Along<=0.||Along>685.)return false;
        const FVector Near=Eye+Forward*Along;
        return Near.Z>=Feet.Z+18.&&Near.Z<=Feet.Z+174.-37.*Duck&&
            FVector::DistSquared2D(Near,Feet)<=48.*48.;
    }
    void Observe(const AField& F,const FRun& R,float Dt)
    {
        if(!R.Aboard){PriorSide=0;return;}
        Seconds+=Dt;
        const bool Active=R.Recovery<=0&&(F.Aim>.26f||F.Firing);
        if(Active)Aiming+=Dt;
        const auto Eye=F.Eye->GetComponentLocation();
        const auto Forward=F.GetControlRotation().Vector();
        const auto Across=FVector::CrossProduct(FVector::UpVector,R.Approach);
        const auto& Center=R.Site[Pad];
        bool Covered=false,Before=false,After=false;
        for(int32 I=0;I<Wing;++I)
        {
            const auto& Member=R.Team[I];
            if(!Member.Up()||Member.Supporting||R.OrderAt(I)==EOrder::Post)
            {
                if(I==1)PriorSide=0;
                continue;
            }
            Duty+=Dt;
            if(FVector::DistSquared2D(Member.Feet,Center)>Board*Board)Outside+=Dt;
            if(Member.CoverPose.Peek>0)Peeking+=Dt;
            if(Active&&InFront(Eye,Forward,Member.Feet))
            {
                // Compare the old posture and the rendered one on the same
                // sight ray. The common rig lowers the hips by 37 cm.
                Covered=true;
                Before|=InFront(Eye,Forward,Member.Feet,Member.OriginalDuck);
                After|=InFront(Eye,Forward,Member.Feet,Member.CoverPose.Duck);
            }
            if(I!=1)continue;
            // Don't count shuffling around the centerline as a side change.
            const double Lateral=(Member.Feet-Center)|Across;
            const int32 Next=Lateral>85.?1:Lateral< -85.?-1:0;
            if(Next&&PriorSide&&Next!=PriorSide)++Crossings;
            if(Next)PriorSide=Next;
        }
        if(Covered)Overlap+=Dt;
        if(Before)Original+=Dt;
        if(After)Posed+=Dt;
    }
};
struct FDepth
{
    FPilot Pilot;
    FDeckSample Deck;
    double Started=0;
    float Next=0,Low=1.f,Wounded=0,Recovering=0,Waiting=0,Stationary=0,Longest=0;
    float EnterFight=-1,EnterLift=-1,StartHold=-1,Closest=1.e8f;
    int32 Wave=0,Level=0,StartKills=0,Freight=0,LastStage=-1,LastRescue=-1,LastChoice=-1;
    int32 Upgrades=0,Hits=0,Peak=0;
    int32 HeldLevel=0,HeldProgress=0,HeldGun=0;
    int32 Frames=0,Look=0,Shoot=0,Heal=0,Pulse=0,Complex=0;
    TArray<int32> Pack;
    void Snapshot(const UFluxSave& P)
    {
        HeldLevel=P.Level;HeldProgress=P.XP;HeldGun=P.GunLevel(0);
        if(Pack.Num()!=P.Owned.Num())Pack=P.Owned;
    }
    bool Retained(const UFluxSave& P)const
    {
        if(P.Level<HeldLevel||(P.Level==HeldLevel&&P.XP<HeldProgress)||P.GunLevel(0)<HeldGun||
           !P.Owned.Contains(0)||!P.Owned.Contains(1))return false;
        for(int32 Gun:Pack)if(!P.Owned.Contains(Gun))return false;
        return true;
    }
    float HealthBefore=-1,ShieldBefore=-1,HpLoss=0,ShieldLoss=0;
    float Linked=0,Open=0,EscortFocus=0,LeaderMax=0,LastLeader=0;
    int32 Reserve=0;
    bool Lean=false,Ready=false,Photos=false;
    int32 ReturnCrew=-1,BoardCrew=-1,PriorAids=0,TransitAids=0,PhotoBits=0;
    float LastFrame=-1;
    void Snap(int32 Slot,const TCHAR* Label,float Now)
    {
        const int32 Bit=1<<(Slot-1);
        if(!Photos||(PhotoBits&Bit)||FScreenshotRequest::IsScreenshotRequested())return;
        const auto Name=FString::Printf(TEXT("LifelineDepth-%02d-%s.png"),Slot,Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        PhotoBits|=Bit;
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth moment wave=%d id=%d t=%.2f name=%s"),
            Wave,Slot,Now,*Name);
    }
    FVector Reference=FVector::ZeroVector;
};
static int32 Career(UFluxSave& P,int32 Wave,bool Lean)
{
    // Conservative starter loadout. Use normal promotion thresholds and
    // learn costs. No elite gear, special rolls or post-launch assistance.
    int32 Earned=0,Victories=0;
    for(int32 Prior=1;Prior<Wave;++Prior)
    {
        const auto Route=Plan(uint32(P.CampaignSeed),Prior,0);
        Earned+=FreightAtLift(Prior,Route.Pressure,false,!Lean);
        // The opening cohort averaged about 50 defeats per sortie.
        Victories+=48+13*(RescueRoute::Stops(Prior)-1);
    }
    if(Lean)Victories/=2;
    P.Wave=Wave;P.LifelineFreight=Earned;
    P.Kills=Victories;P.XP=20*Victories;P.Level=1;
    // The second circuit can exceed level 500. The bounded history above
    // and the positive promotion fee also bound this loop.
    while(P.XP>=P.NextXP()){P.XP-=P.NextXP();++P.Level;}
    P.AwardMastery((20*Victories+35*Earned)/(Lean?10:3));
    if(P.PetXP.IsValidIndex(P.PetSlot-1))
        P.PetXP[P.PetSlot-1]=FieldPet::Award(0,Victories);
    int32 Bought=0;
    for(int32 Pass=0;Pass<5;++Pass)
    {
        for(int32 I=0;I<60;++I)
        {
            if(I>=30&&I<45)continue;
            if(Lean&&I>=15)continue;
            if(P.Learn(I))++Bought;
        }
    }
    return Bought;
}
}

void FluxLifelineDepth(AField& F,APlayerController& PC,float Previous,int32 Wave,UFluxSave*(*Fresh)(),const TSharedPtr<LifelineOps::FRun>& ActiveRun)
{
    using namespace LifelineHarbor;
    static FDepth D;
    if(Previous<=0||D.Pilot.Owner.Get()!=&F)
    {
        D=FDepth{};D.Pilot.Owner=&F;D.Started=FPlatformTime::Seconds();
    }
    auto& S=D.Pilot;
    if(S.Ended)return;
    const auto* Args=FCommandLine::Get();
    const float T=F.Clock,Dt=FMath::Max(.001f,T-Previous);
    auto Fail=[&](const TCHAR* Cause)
    {
        S.Ended=F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("LifelineDepth complete FAIL %s wave=%d t=%.2f stage=%d stop=%d"),
            Cause,Wave,T,D.LastStage,D.LastRescue);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||
       F.SaveFail||!F.P||!F.Eye||!Fresh||Wave<1||Wave>2*Road::Stages||
       !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
       FParse::Param(Args,TEXT("ClassicLifelineRoute"))||FParse::Param(Args,TEXT("FluxLifelineSweep"))||
       FParse::Param(Args,TEXT("FluxLifelineTour"))||FParse::Param(Args,TEXT("FluxHarborRun")))
    {Fail(TEXT("launch or isolation"));return;}
    if(T>=1175.f||FPlatformTime::Seconds()-D.Started>540.){Fail(TEXT("time limit"));return;}
    if(!D.Ready)
    {
        int32 Seed=F.Seed;
        FParse::Value(Args,TEXT("FluxLifelineDepthSeed="),Seed);
        if(Seed<1||Seed>2000000000){Fail(TEXT("seed"));return;}
        F.P=Fresh();
        if(!F.P||F.P==F.Story||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||
           F.P->JourneyId!=FluxJourney::Lifeline||F.P->SaveRevision())
        {Fail(TEXT("in-memory profile"));return;}
        // Enroll at the same boundary as JourneyHub. Once a seed or a kill
        // exists, an empty slot represents a deliberate solo choice.
        if(!FieldPet::Enroll(*F.P)||F.P->PetSlot!=FieldPet::Starter(FluxJourney::Lifeline))
        {Fail(TEXT("fresh partner before career"));return;}
        F.P->CampaignSeed=F.Seed=Seed;
        D.Lean=FParse::Param(Args,TEXT("FluxLifelineLean"));
        S.Drift=FParse::Param(Args,TEXT("FluxLifelineDrift"));
        S.Learner=FParse::Param(Args,TEXT("FluxLifelineLearner"));
        S.RescuePilot=FParse::Param(Args,TEXT("FluxLifelineRescuePilot"));
        S.Lesson.Enabled=FParse::Param(Args,TEXT("FluxLifelineCoachLances"));
        D.Photos=FParse::Param(Args,TEXT("FluxLifelineDepthShots"));
        if(D.Photos&&FParse::Param(Args,TEXT("NullRHI"))){Fail(TEXT("screenshots require rendering"));return;}
        if(S.Drift&&S.Learner){Fail(TEXT("choose one control policy"));return;}
        if(S.Lesson.Enabled&&!S.Learner){Fail(TEXT("lance lesson requires learner"));return;}
        D.Upgrades=Career(*F.P,Wave,D.Lean);
        D.Snapshot(*F.P);
        D.Wave=Wave;D.StartKills=F.P->Kills;D.Freight=F.P->LifelineFreight;D.Level=F.P->Level;
        F.Ready=true;F.Menu=F.Chart=F.GateEnabled=false;
        F.Sector();
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth deployed active=%d wave=%d starter=%d equipped=%d level=%d progress=%d threshold=%d clean=%d"),
            int32(ActiveRun.IsValid()),ActiveRun?ActiveRun->Wave:INDEX_NONE,F.P->PetSlot,F.P->Equipped,
            F.P->Level,F.P->XP,F.P->NextXP(),int32(!F.P->SaveRevision()));
        if(!ActiveRun||ActiveRun->Wave!=Wave){Fail(TEXT("deployment district"));return;}
        if(F.P->PetSlot!=FieldPet::Gasket||F.P->Equipped!=0){Fail(TEXT("starter loadout"));return;}
        if(F.P->SaveRevision()||F.P->XP>=F.P->NextXP()){Fail(TEXT("starter progression"));return;}
        const auto& Run=*ActiveRun;
        D.Reserve=Run.Life;
        if(D.Reserve!=Reinforcements(Tier(D.Freight))+int32(Wave>Road::Stages)||
           Run.Tender.Leg.Count!=RescueRoute::Stops(Wave)||Run.Route.Pressure!=Plan(0,Wave,0).Pressure)
        {Fail(TEXT("circuit reset changed upgrades, rescues or pressure"));return;}
        D.Ready=true;S.Course=F.Nav;S.Start=T;S.NextCall=T+.45f;S.Ammo=F.Ammo;
        D.Reference=Floor(F);
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth begin wave=%d lean=%d drift=%d seed=%d stageSeed=%u level=%d xp=%d mk=%d nodes=%d freight=%d hp=%.1f dps=%.2f budget=%.1f hold=%.1f stops=%d jobs=%d,%d boss=%d district=%s"),
            Wave,int(D.Lean),int(S.Drift),Seed,Run.Route.Seed,D.Level,F.P->XP,F.P->GunLevel(0),D.Upgrades,D.Freight,
            F.P->MaxHP(),F.P->DPSFor(0),Run.Route.Time,Run.Route.Hold,Run.Tender.Leg.Count,
            int(Run.Route.Jobs[0]),int(Run.Route.Jobs[1]),Run.Route.Boss,*F.District);
        return;
    }
    if(!ActiveRun||!F.Ready||F.GateEnabled||(F.Menu&&!(F.Chart&&S.ChartAt>0))||
       F.P->JourneyId!=FluxJourney::Lifeline||F.P->ReadOnly()||F.P->SaveRevision()||
       F.P->GetOuter()!=GetTransientPackage()||D.Wave!=Wave||ActiveRun->Wave!=Wave)
    {Fail(TEXT("profile or menu changed"));return;}
    FPad Keys;
    const auto& R=*ActiveRun;
    const auto& Boat=R.Tender;
    const auto& M=R.Manifest;
    const float Elapsed=D.LastFrame>=0?D.LastFrame:T-S.Start;
    const int32 Kills=F.P->Kills-D.StartKills;
    auto& Lesson=S.Lesson;
    if(D.LastFrame<0)
    {
        Lesson.Observe(Dt,!F.Menu&&!F.Clear&&!F.Dead&&!R.Choosing&&R.Recovery<=0&&
            R.Aboard&&R.Contested&&R.LanceTip.Visible());
        if(Lesson.Attempts)
        {
            if(R.Choosing&&R.OnPad&&R.Selection==ECall::Barrage)++Lesson.Selected;
            if(!S.Radio&&R.StrikeCD>0&&R.Pulse>0)
            {
                if(!Lesson.Selected||R.Support!=Lesson.Before+1||R.Pulse!=3)
                {Fail(TEXT("incomplete coached radio call"));return;}
                ++S.Radio;
                const double Radius=Road::Veteran(Wave)>=9?735.:595.;
                Lesson.Inside=int(FVector::DistSquared2D(R.Strike,R.Site[Pad])<=Radius*Radius);
            }
            if(S.Radio)Lesson.Impacts=3-R.Pulse;
        }
    }
    if(D.HealthBefore>=0)D.HpLoss+=FMath::Max(0.f,D.HealthBefore-FMath::Max(0.f,F.HP));
    if(D.ShieldBefore>=0)D.ShieldLoss+=FMath::Max(0.f,D.ShieldBefore-F.Shield);
    D.HealthBefore=F.HP;D.ShieldBefore=F.Shield;
    if(F.Dead||F.Clear)
    {
        if(D.Photos)
        {
            // Capture the real debrief before closing. Freeze the measured
            // outcome time and send neutral inputs during this short grace.
            if(D.LastFrame<0)D.LastFrame=Elapsed;
            D.Snap(7,TEXT("Debrief"),Elapsed);
            if(T-S.Start-D.LastFrame>1.25f){Fail(TEXT("debrief capture timeout"));return;}
            if(!(D.PhotoBits&64)||FScreenshotRequest::IsScreenshotRequested()){Keys.Write(PC,Dt);return;}
        }
        const bool Won=M.Reason==EEnd::Lift;
        if(F.Clear!=Won||F.Dead==F.Clear||M.Running()||F.P->Wave!=Wave+int32(Won)||
           F.P->LifelineFreight!=D.Freight+R.Reward.Freight||F.P->LifelineLosses!=int32(!Won))
        {Fail(TEXT("receipt mismatch"));return;}
        if(Won&&(!Boat.Leg.Delivered()||!Boat.Arrived||!R.Aboard||R.Contested||M.Hold<R.Route.Hold||
            Boat.Leg.Stores!=Boat.Leg.Count/2||!S.BossSeen||!R.AlliedFire||S.Clips<=0||Kills<=0||D.StartHold<0))
        {Fail(TEXT("incomplete lift"));return;}
        if(!D.Retained(*F.P)){Fail(TEXT("lost field progress at settlement"));return;}
        if(!Won&&(R.Reward.Freight!=0||R.Reward.Alloy!=0||R.Reward.Mastery!=0||!R.Receipt.IsEmpty()||
            M.Stage!=EStage::Lost||(M.Reason==EEnd::Clock&&M.Time!=0)||
            (M.Reason==EEnd::Wipe&&F.HP>0)||(M.Reason==EEnd::Fall&&F.GetActorLocation().Z>=-300)))
        {Fail(TEXT("unexpected loss receipt or cause"));return;}
        if(S.Learner&&(S.DirectTurns||D.Complex||S.Radio||!D.Look||!D.Frames))
        {Fail(TEXT("learner used advanced commands or missed stick axes"));return;}
        Keys.Write(PC,Dt);S.Ended=true;
        const TCHAR* Result=Won?TEXT("lift"):M.Reason==EEnd::Clock?TEXT("timeout"):M.Reason==EEnd::Wipe?TEXT("wipe"):TEXT("fall");
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth control wave=%d learner=%d frames=%d thumb=%d trigger=%d turnWrites=%d heal=%d nova=%d combos=%d lances=%d"),
            Wave,int(S.Learner),D.Frames,D.Look,D.Shoot,S.DirectTurns,D.Heal,D.Pulse,D.Complex,S.Radio);
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth lesson wave=%d coached=%d frames=%d seconds=%.2f attempts=%d selected=%d calls=%d covers=%d impacts=%d"),
            Wave,int(Lesson.Enabled),Lesson.Frames,Lesson.Exposed,Lesson.Attempts,Lesson.Selected,
            Lesson.Enabled?S.Radio:0,Lesson.Inside,Lesson.Impacts);
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth retention wave=%d result=%s load=%d bank=%d next=%d losses=%d kept=%d owned=%d priorLevel=%d priorXP=%d priorMk=%d xp=%d mk=%d alloy=%d mastery=%d"),
            Wave,Result,M.Load,F.P->LifelineFreight,F.P->Wave,F.P->LifelineLosses,D.Pack.Num(),F.P->Owned.Num(),
            D.HeldLevel,D.HeldProgress,D.HeldGun,F.P->XP,F.P->GunLevel(0),R.Reward.Alloy,R.Reward.Mastery);
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth deck wave=%d seconds=%.2f aim=%.2f overlap=%.2f roleSeconds=%.2f outside=%.2f sides=%d"),
            Wave,D.Deck.Seconds,D.Deck.Aiming,D.Deck.Overlap,D.Deck.Duty,D.Deck.Outside,D.Deck.Crossings);
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth posture wave=%d eased=%d original=%.2f posed=%.2f peeking=%.2f"),
            Wave,int32(EasedStances()),D.Deck.Original,D.Deck.Posed,D.Deck.Peeking);
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth approach wave=%d rescuePilot=%d frames=%d departure=%d contact=%d rescues=%d shots=%d"),
            Wave,int(S.RescuePilot),S.ReturnFrames,D.ReturnCrew,D.BoardCrew,D.TransitAids,D.PhotoBits);
        const auto& Track=R.Patrol;
        const TCHAR* Warden=D.EnterFight<0?TEXT("unseen"):D.EnterLift>=0?TEXT("defeated"):TEXT("engaged");
        auto State=[](const LifelineOps::FMember& A){return A.Up()?2:A.Down()?1:0;};
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth circuit wave=%d tour=%d page=%d upgrades=%d reserve=%d left=%d warden=%s remaining=%.2f roles=%d,%d,%d kills=%d,%d,%d aided=%d,%d,%d"),
            Wave,1+Road::Cycle(Wave),Road::Stage(Wave),Road::Veteran(Wave),D.Reserve,R.Life,Warden,
            D.EnterFight>=0&&D.EnterLift<0?D.LastLeader:0.f,
            State(R.Team[0]),State(R.Team[1]),State(R.Team[2]),
            R.Team[0].Kills,R.Team[1].Kills,R.Team[2].Kills,R.Team[0].Rescues,R.Team[1].Rescues,R.Team[2].Rescues);
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth pressure wave=%d grade=%d groups=%d flanks=%d rush=%d interrupted=%d crossed=%d guards=%d cuts=%d wardMax=%.2f blockedDamage=%.2f links=%.2f open=%.2f targeted=%.2f hullLoss=%.2f shieldLoss=%.2f hits=%d shots=%d medic=%d breach=%d scout=%d heals=%d stuns=%d marks=%d"),
            Wave,Track.Grade,Track.Bursts,Track.Pairs,Track.Boarders,Track.Repelled,Track.Reached,
            Track.Spawned,Track.Cuts,D.LeaderMax,Track.Prevented,D.Linked,D.Open,D.EscortFocus,D.HpLoss,D.ShieldLoss,R.Hits,
            R.AlliedFire,R.Team[0].Shots,R.Team[1].Shots,R.Team[2].Shots,R.Team[0].Skills,R.Team[1].Skills,R.Team[2].Skills);
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth complete PASS wave=%d lean=%d result=%s drift=%d elapsed=%.2f remaining=%.2f fight=%.2f lift=%.2f aboard=%.2f hold=%.2f contested=%.2f stops=%d rescued=%d depots=%d meters=%.2f recoveries=%d blocked=%.2f stall=%.2f low=%.3f wounded=%.2f down=%.2f revives=%d saved=%d kills=%d squadKills=%d peak=%d rounds=%d support=%d freight=%d level=%d writes=0"),
            Wave,int(D.Lean),Result,int(S.Drift),Elapsed,M.Time,D.EnterFight,D.EnterLift,D.StartHold,M.Hold,S.Contest,
            Boat.Leg.Count,Boat.Leg.Done,Boat.Leg.Stores,Boat.Travelled*.01f,Boat.Recoveries,D.Waiting,D.Longest,D.Low,
            D.Wounded,D.Recovering,R.Saves,R.Spared,Kills,R.Assists,D.Peak,S.Clips,R.Support,R.Reward.Freight,F.P->Level);
        FPlatformMisc::RequestExit(false);return;
    }
    if(F.P->Wave!=Wave||F.P->LifelineFreight!=D.Freight||F.P->LifelineLosses)
    {Fail(TEXT("premature bank"));return;}
    D.Snapshot(*F.P);
    if(F.Ammo<S.Ammo)S.Clips+=S.Ammo-F.Ammo;
    S.Ammo=F.Ammo;
    const float Fraction=FMath::Clamp(F.HP/F.P->MaxHP(),0.f,1.f);
    D.Low=FMath::Min(D.Low,Fraction);D.Peak=FMath::Max(D.Peak,F.Bots.Num());
    if(R.Ward.IsValid()&&!S.BossSeen){D.EnterFight=Elapsed;S.BossSeen=true;}
    if(M.Stage==EStage::Lift&&D.EnterLift<0)
    {
        D.EnterLift=Elapsed;D.ReturnCrew=R.Upright();D.PriorAids=R.Saves;
    }
    if(D.EnterLift>=0&&D.StartHold<0)D.TransitAids=R.Saves-D.PriorAids;
    if(R.Aboard&&D.StartHold<0){D.StartHold=Elapsed;D.BoardCrew=R.Upright();}
    if(D.Photos&&!F.Menu&&!R.Choosing)
    {
        if(R.Ward.IsValid()&&D.EnterFight>=0&&Elapsed-D.EnterFight>=1.f)D.Snap(1,TEXT("Intercept"),Elapsed);
        if(D.EnterLift>=0&&Elapsed-D.EnterLift>=.8f)
        {
            if(!R.Extracting)D.Snap(2,TEXT("Return"),Elapsed);
            if(R.Upright()<Wing)D.Snap(3,TEXT("Aid"),Elapsed);
            if(R.Aboard)D.Snap(4,TEXT("Board"),Elapsed);
            if(R.Aboard&&(R.Contested||R.Patrol.Raiders[0].Source.IsValid()||R.Patrol.Raiders[1].Source.IsValid()))
                D.Snap(5,TEXT("Pressure"),Elapsed);
            if(M.Hold>=R.Route.Hold*.78f||R.Recovery>0)D.Snap(6,TEXT("Final"),Elapsed);
        }
    }
    if(!F.Menu&&!R.Choosing)
    {
        D.Deck.Observe(F,R,Dt);
        if(R.Aboard&&R.Contested)S.Contest+=Dt;
        if(R.Ward.IsValid())
        {
            const int32 Chief=Find(F,R.Ward);
            if(Chief>=0)
            {
                D.LeaderMax=F.Bots[Chief].Max;
                D.LastLeader=FMath::Max(0.f,F.Bots[Chief].HP);
                if(R.Patrol.Active())D.Linked+=Dt;
                else D.Open+=Dt;
            }
        }
        for(const auto& A:R.Team)
        {
            if(!A.Up()||!A.Foe.IsValid())continue;
            if(R.Patrol.Feeds(A.Foe.Get())||R.Patrol.Rushing(A.Foe.Get())){D.EscortFocus+=Dt;break;}
        }
        if(R.Recovery>0)D.Recovering+=Dt;
        if(Fraction<.5f)D.Wounded+=Dt;
        if(Boat.Paused)D.Waiting+=Dt;
    }
    const auto Here=Floor(F),Destination=R.Target(F);
    const float RangeM=float(FVector::Dist2D(Here,Destination)*.01);
    const int32 Phase=int32(M.Stage),Stop=Boat.Leg.Done,Choice=int32(Boat.Leg.Chosen);
    if(D.LastRescue!=Stop)
    {
        S.Planned=false;S.ChartAt=0;
    }
    const bool Changed=D.LastStage!=Phase||D.LastRescue!=Stop||D.LastChoice!=Choice;
    // Log extended stationary periods without teleporting past a failure.
    if(Changed||RangeM<4.f||R.Recovery>0||FVector::DistSquared2D(Here,D.Reference)>160.*160.)
    {D.Reference=Here;D.Stationary=0;}
    else D.Stationary+=Dt;
    D.Longest=FMath::Max(D.Longest,D.Stationary);
    if(Changed||T>=D.Next)
    {
        UE_LOG(LogTemp,Display,TEXT("LifelineDepth split wave=%d t=%.2f phase=%d stop=%d depot=%d committed=%d distance=%.1f here=%.0f,%.0f goal=%.0f,%.0f tether=%.1f blocked=%d recoveries=%d active=%d kills=%d hp=%.2f remaining=%.1f"),
            Wave,Elapsed,Phase,Stop,int(Boat.Leg.Supply),Choice,RangeM,Here.X,Here.Y,Destination.X,Destination.Y,
            Boat.Leg.Started?FVector::Dist2D(Boat.Feet,Here)*.01:0.,int(Boat.Paused),Boat.Recoveries,
            R.Upright(),Kills,Fraction,M.Time);
        D.Next=T+20.f;D.LastStage=Phase;D.LastRescue=Stop;D.LastChoice=Choice;
    }
    // Alternate direct and supply choices through actual Xbox chart input.
    if((Stop&1)&&!S.Planned&&Boat.Leg.Moving()&&S.Broadcast<=0&&R.Recovery<=0)
    {
        if(S.ChartAt<=0)S.ChartAt=T;
        const float Age=T-S.ChartAt;
        Keys.Right=Age>.24f&&Age<.36f;
        Keys.X=Age>.61f&&Age<.73f;
        Keys.B=Age>.96f&&Age<1.08f;
        if(Age>1.26f)
        {
            if(F.Menu||F.Chart||!Boat.Leg.Supply){Fail(TEXT("depot command"));return;}
            S.Planned=true;S.ChartAt=0;
        }
    }
    else if(R.Recovery<=0&&F.HP>0)Drive(F,PC,S,R,Keys,Dt);
    else S.Broadcast=0;
    if(Keys.Travel.ContainsNaN()||Keys.Thumb.ContainsNaN()){Fail(TEXT("invalid controller axis"));return;}
    ++D.Frames;
    D.Look+=int32(!Keys.Thumb.IsNearlyZero()&&!Keys.View&&!R.Choosing);
    D.Shoot+=int32(Keys.RT);
    D.Heal+=int32(Keys.LB&&!Keys.LT&&!Keys.Y);
    D.Pulse+=int32(Keys.RB&&!Keys.LT&&!Keys.Y);
    D.Complex+=int32(Keys.Y||Keys.Down||(Keys.LT&&(Keys.LB||Keys.RB||Keys.X)));
    if(S.Learner&&(R.Choosing||S.ChartAt>0||R.Recovery>0||S.Broadcast>0))S.Trainer.Center();
    Keys.Write(PC,Dt);
}
