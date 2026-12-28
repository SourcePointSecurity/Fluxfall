// SummitCombat::Detail. The same beat ledger drives the pose, warning stripes,
// impact times and AI. No detached delayed damage survives a phase transition.
static void ChoirSound(AField& F,const FHostile& B,int Id,float Gain)
{
    FluxWorldSound(F.GetWorld(),Id,B.At(186),Gain,7550.f);
}
static void Cadence(AField& F,FHostile& B,float Before,float After)
{
    auto& A=*B.CrownFight;
    const auto& C=A.Beat;
    const FVector Cross=Up^A.Direction;
    const FVector Offset=Foot(F)-A.Foot;
    for(int K=0;K<OpalScore::Count(C);++K)
    {
        const float At=OpalScore::Release(C,K);
        if(K&&Before<At-.52f&&After>=At-.52f)
        {
            ChoirSound(F,B,627,.44f);
            // Reach up with just the unbroken baton for the answering phrase.
            F.Flare(A.Foot+Up*23.,FLinearColor(.3f,1.f,2.f),173,.26f,1,.97f);
        }
        if(Before>At+OpalScore::Active||After<At)continue;
        if(!(A.Pulse&(1<<K)))
        {
            A.Pulse|=1<<K;
            A.Hit=false;B.Strike=.42f;
            ChoirSound(F,B,C.Move==4?622:C.Move==3?621:620,K?.52f:.71f);
            for(int Side=1;Side<=2;++Side)if(C.Live()&Side)
            {
                const FVector Origin=SummitVisual::Muzzle(B,Side);
                F.Flare(Origin,FLinearColor(2.55f,.69f,.14f),140,.2f,1,1.1f);
                F.Particle(Origin,(A.Foot-Origin).GetSafeNormal()*860.,FVector(51,5,5),.26f,false);
            }
            if(Clear(F,B.At(178),A.Foot+Up*33.))Shards(F,B,A.Foot+Up*23.,8,float(K)*1.3f);
        }
        if(A.Hit)continue;
        const int Side=OpalScore::Contact(C,K,{float(Offset|A.Direction),float(Offset|Cross)},float(Offset.Z));
        if(Side)
        {
            const FVector Origin=SummitVisual::Muzzle(B,Side);
            const FVector Source=A.Foot+Up*58.;
            Harm(F,B,OpalScore::Power(C,K),Source,Clear(F,B.At(185),Origin)&&Clear(F,Origin,Source));
        }
    }
}
static void ChoirStep(AField& F,FHostile& B,float Time)
{
    auto& A=*B.CrownFight;
    auto& C=A.Beat;
    B.Flash=FMath::Max(0.f,B.Flash-Time);
    B.Strike=FMath::Max(0.f,B.Strike-Time);
    B.Stun=FMath::Max(0.f,B.Stun-Time);
    const FVector Player=F.GetActorLocation();
    const FVector Delta=Player-B.Pos;
    const float Z=float(Foot(F).Z-B.Pos.Z);
    const bool Free=C.Play==EPlay::Roam&&B.Stun<=0&&Z>=-100&&Z<260&&
        Delta.SizeSquared2D()<OpalScore::Range*OpalScore::Range&&Clear(F,B.At(182),Player);
    const float Before=C.Live()?C.Length-C.Left:0.f;
    const int Event=OpalScore::Advance(C,Time,Free);
    if(C.Lit()&&(Event==SummitDuel::Raise||C.U()<OpalScore::Track))
    {
        Mark(F,B);
        A.Foot=F.Nav.OnFloor(Player);
        A.Foot.X=Player.X;A.Foot.Y=Player.Y;
    }
    if(Event==SummitDuel::Raise)
    {
        A.Hit=false;A.Pulse=0;++A.Signals;
        ChoirSound(F,B,C.Move==4?619:C.Move==3?618:617,.69f);
    }
    // Never rotate the projected footprint after lock. Body aims toward the
    // player again in recovery, so the exposed pearl stays shootable.
    const FVector Heading=C.Lit()||C.Live()?A.Direction:Delta.GetSafeNormal2D();
    if(!Heading.IsNearlyZero())B.Turn=FMath::FixedTurn(B.Turn,float(Heading.Rotation().Yaw),Time*192.f);
    Mirror(B);
    if(C.Live())Cadence(F,B,Before,C.Length-C.Left);
    SummitVisual::Pose(F,B,Time,0);
    if(Event==SummitDuel::Reveal){Reveal(F,B);ChoirSound(F,B,624,.61f);}
}
