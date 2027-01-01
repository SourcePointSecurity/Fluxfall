// Full title-to-terminal journey, using normal directional movement,
// assisted camera turns and the same Xbox context buttons as the player.
// No placement, cooldown, hit, flag, inventory or award overrides.
if(!S.Started){Pad.Write(PC,Dt);return;}
const int32 Stamp=Lines::Recorded(4,P.OutlandsLines);
const int32 Position=Lines::Stage(S.Site);
if(Lines::Route(S.Site)!=4||!Run.Boss||Run.Mask!=7||P.OutlandsJobs[Home]!=7||!Has(P.OutlandsSeen,S.Site)||
    P.OutlandsTaken!=Bit(Home)||Lines::Normalize(P.OutlandsLines,P.OutlandsTaken)!=P.OutlandsLines||
    Stamp<Run.Stamps||Stamp>Run.Stamps+1)
{Fail(TEXT("Aurora Post route or marks"));return;}
if(Run.LastPost!=S.Site)
{
    if(Run.LastPost>=0)
    {
        if(!Lines::CanArrive(Run.LastPost,S.Site,S.EnteredFrom,P.OutlandsLines,P.OutlandsTaken)||
            !S.Dispatch.Active()||S.Dispatch.Carrying()||Run.Handovers!=Run.Legs+1)
        {Fail(TEXT("physical freight handoff"));return;}
        ++Run.Legs;
        Run.Boards+=int(Ferry(S.Site,S.EnteredFrom));
    }
    Run.LastPost=S.Site;Run.Footstep=Here;Run.PriorPhase=-1;
    Run.Station={};Run.Contact.Reset();Run.Sample=T+.9f;Run.Anchor=Here;
}
Run.Walk+=FMath::Min(155.,FVector::Dist2D(Here,Run.Footstep));
Run.Footstep=Here;
if(Run.PriorPhase!=int(S.Dispatch.Phase)||Run.Stamps!=Stamp||T>=Run.Notice)
{
    UE_LOG(LogTemp,Display,TEXT("FluxLinePlay stop=%d site=%d stamps=%d stage=%d legs=%d phase=%d chart=%d pin=%d goal=%d range=%.1f hp=%.1f time=%.2f metres=%.1f"),
        Position,S.Site,Stamp,int(S.Dispatch.Started),Run.Legs,int(S.Dispatch.Phase),int(F.Chart),S.MapPin,S.Current,
        FVector::Dist2D(Here,Destination(F,S,S.Current)),F.HP,T-16.f,Run.Walk*.01);
    Run.Notice=T+10.f;
    Run.PriorPhase=int(S.Dispatch.Phase);
    Run.Stamps=Stamp;
}
if(Stamp==5)
{
    if(S.Dispatch.Active()||F.Chart||S.Site!=32||Run.Legs!=4||Run.Boards!=1||Run.Handovers!=4||
        Run.Walk<48000.||Run.Shots<=0||P.Kills<=0||P.OutlandsLines!=Lines::Prefix(4,5))
    {Fail(TEXT("terminal journey proof"));return;}
    Run.Closed=true;
    UE_LOG(LogTemp,Display,TEXT("FluxLinePlay complete PASS hero=%d class=%d seed=%d stamps=%d crossings=%d ferries=%d metres=%.1f seconds=%.2f kills=%d deaths=%d shots=%d cover=%.2f writes=0"),
        P.Hero,P.Calling(),P.CampaignSeed,Stamp,Run.Legs,Run.Boards,Run.Walk*.01,T-16.f,
        P.Kills,Run.Deaths,Run.Shots,Run.Seconds);
    FPlatformMisc::RequestExit(false);return;
}
if(F.Chart)
{
    if(T>=Run.Menu)
    {
        Run.Menu=T+.29f;
        if(S.Extract&&S.Dispatch.Carrying()&&S.Confirmed==Lines::Advance(S.Site))
        {Pad.A=true;++Run.Handovers;}
        else if(S.Confirmed>=0){Fail(TEXT("unrequested shipping destination"));return;}
        else if(!S.Panel)Pad.RB=true;
        else if(S.MapPin!=Depot)Pad.Right=true;
        else if(CanDispatch(F,S))Pad.X=true;
        else {Fail(TEXT("dock unavailable"));return;}
    }
    Pad.Write(PC,Dt);return;
}
if(!S.Dispatch.Active())
{
    if(!CanDispatch(F,S)){Fail(TEXT("delivery stopped"));return;}
    if(T>=Run.Menu){Pad.Right=true;Run.Menu=T+.29f;}
    Pad.Write(PC,Dt);return;
}
if(S.Dispatch.Carrying()&&GateHere(F,S)==Toward(S.Site,Lines::Advance(S.Site)))
{
    if(T>=Run.Menu){Pad.A=true;Run.Menu=T+.29f;}
    Pad.Write(PC,Dt);return;
}
