// Included in SummitCombat::Detail. Reuses line-of-sight checks, phase
// thresholds, single-hit rules and level-owned effects from the duel.
static void Irrigate(AField& F,FHostile& B,float Before,float After)
{
    auto& A=*B.CrownFight;
    const auto& S=A.Beat;
    const float Reach=float((A.Foot-A.Center).Size2D());
    const auto Trace=TideGarden::Shapes(S,Reach,float(A.Foot.Z-A.Center.Z),Before,After);
    const FVector Right=Up^A.Direction;
    const FVector P=Foot(F)-A.Center;
    if(const auto* Cell=Trace.Contact({float(P|A.Direction),float(P|Right)},float(P.Z)))
    {
        // A wall cutting the actual surface trace still protects the
        // player even when the boss can see over it. Each side has its
        // own emitter and its own live bit. A cast can hurt only once.
        const FVector Origin=SummitVisual::Muzzle(B,Cell->Socket);
        const FVector Source=S.Zone==0?A.Center+Up*53.:
            A.Center+A.Direction*Cell->P.X+Right*Cell->P.Y+Up*(Cell->Floor+67.);
        const bool ClearPath=Clear(F,B.At(165),Origin)&&Clear(F,Origin,Source);
        Harm(F,B,TideGarden::Power(S),Source,ClearPath);
    }
    // Burst once per lane even when one simulation tick spans its start.
    for(int N=0;N<Trace.Num;++N)
    {
        const auto& Cell=Trace.Cells[N];
        if(!Cell.Active||(A.Pulse&Cell.Socket))continue;
        A.Pulse|=Cell.Socket;
        const FVector P0=A.Center+A.Direction*Cell.P.X+Right*Cell.P.Y+Up*(Cell.Floor+33.);
        if(Clear(F,B.At(170),P0))Shards(F,B,P0,S.Zone==0?6:10,Cell.Socket*1.2f);
    }
}
static void TideStep(AField& F,FHostile& B,float Time)
{
    auto& A=*B.CrownFight;
    auto& S=A.Beat;
    B.Flash=FMath::Max(0.f,B.Flash-Time);
    B.Strike=FMath::Max(0.f,B.Strike-Time);
    B.Stun=FMath::Max(0.f,B.Stun-Time);
    const FVector Player=F.GetActorLocation();
    const FVector Delta=Player-B.Pos;
    const float FootZ=float(Foot(F).Z-B.Pos.Z);
    const bool Cast=S.Play==EPlay::Cast;
    const float Before=Cast?S.U():0;
    if(Cast&&Time>=S.Left)Irrigate(F,B,Before,1.f);
    // Rollers stay on the spillway. The other two crops can mark players
    // on a low raised platform but never someone on another storey.
    const bool Free=S.Play==EPlay::Roam&&B.Stun<=0&&Delta.SizeSquared2D()<TideGarden::Range*TideGarden::Range&&
        FootZ>=-60&&FootZ<=(S.Zone==0?76.f:272.f)&&Clear(F,B.At(175),Player);
    const int Event=TideGarden::Tick(S,Time,Free,float((A.Foot-A.Center).Size2D()));
    const float Heading=B.Turn;
    if(S.Play==EPlay::Tell&&(Event==SummitDuel::Raise||S.U()<.25f))
    {
        Mark(F,B);
        // In particular don't chase a late sidestep out of a marked lane.
        A.Foot=FVector(Player.X,Player.Y,S.Zone==0?B.Pos.Z:A.Foot.Z);
        A.Foot=A.Center+(A.Foot-A.Center).GetClampedToMaxSize2D(TideGarden::Range-1.f);
    }
    if(Event==SummitDuel::Raise)
    {
        A.Pulse=0;A.Hit=false;A.SignalAt=0;++A.Signals;
        Echo(F,B,S.Move==4?3:1,S.Move==4?.8f:.62f);
    }
    if(Event==SummitDuel::Release)B.Strike=.42f;
    const auto Facing=S.Play==EPlay::Tell||S.Play==EPlay::Cast?A.Direction:Delta.GetSafeNormal2D();
    if(!Facing.IsNearlyZero())
        B.Turn=FMath::FixedTurn(B.Turn,float(Facing.Rotation().Yaw),Time*163.f);
    // Arc length at the planted outriggers drives the two tripods.
    const float Step=FMath::Min(252.f,2.55f*FMath::Abs(FMath::FindDeltaAngleDegrees(Heading,B.Turn))/Time);
    Mirror(B);
    SummitVisual::Pose(F,B,Time,Step);
    if(Event==SummitDuel::Release)
    {
        Echo(F,B,2,.71f);
        for(int K=1;K<=2;++K)if(K&S.Live())
        {
            const FVector Source=SummitVisual::Muzzle(B,K);
            F.Flare(Source,Hue(B.Type),128,.23f,1,1.68f);
            const FVector Axis=A.Direction*315.+Up*(S.Zone==1?342.:33.);
            for(int J=-2;J<=2;++J)
                F.Particle(Source,Axis+(Up^A.Direction)*double(J*76),FVector(26,4,4),.24f,B.Type!=34);
        }
    }
    if(S.Play==EPlay::Cast)Irrigate(F,B,Before,S.U());
    if(Event==SummitDuel::Reveal)Reveal(F,B);
}
