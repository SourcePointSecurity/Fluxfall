// Inside SummitCombat::Detail. The Passage clock owns every damaging event.
// There are no pending actors or world timers to cancel on death or phase shift.
static void PassCue(AField& F,const FHostile& B,int Cue,float Gain)
{
    FluxWorldSound(F.GetWorld(),Custodian::Sound(B.CrownFight->Beat.Zone,Cue),B.At(207),Gain,7750.f);
}
static void PassageBegin(AField& F,FHostile& B)
{
    auto& A=*B.CrownFight;
    const int Zone=B.Type-SummitDuel::First;
    const bool Heroic=F.Passage.Heroic();
    A.Passage=A.Atlas=true;
    A.Beat.Start(Zone,Heroic?2:0);
    B.Scale=1.f;B.Lift=B.Stride=0;
    B.Prev=A.From=A.Dest=A.Anchor=B.Pos;
    B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
    B.Max*=Custodian::Health(F.P?F.P->Wave:1,Heroic,Zone);B.HP=B.Max;
    Mark(F,B);Mirror(B);
    if(!SummitVisual::Bind(F,B)){
        A.Atlas=false;
        UE_LOG(LogTemp,Warning,TEXT("Custodian parts unavailable. Loading stock summit body."));
        SummitVisual::Bind(F,B);
    }
    PassCue(F,B,0,.66f);
}
static void PassageMove(AField& F,FHostile& B,float Dt)
{
    const auto& A=*B.CrownFight;
    const auto& S=A.Beat;
    const FVector To=F.GetActorLocation()-B.Pos;
    const FVector Direct=To.GetSafeNormal2D();
    const bool Held=S.Play==EPlay::Tell||S.Play==EPlay::Cast;
    const FVector Face=Held?A.Direction:Direct;
    if(!Face.IsNearlyZero())
        B.Turn=FMath::FixedTurn(B.Turn,float(Face.Rotation().Yaw),Dt*(S.Zone==1?128.f:207.f));
    if(S.Play==EPlay::Roam&&B.Stun<=0){
        const float Sign=(S.Stage+S.Turn)%2?1.f:-1.f;
        const FVector Cross=Up^Direct;
        const float Reach=S.Zone==1?1800.f:S.Zone==2?1130.f:1450.f;
        const float Radius=S.Zone==1?403.f:570.f;
        const float Bias=FMath::Clamp((float(To.Size2D())-Reach)/1000.f,-1.f,1.f);
        const FVector Goal=A.Anchor+(Direct*Bias+Cross*(Sign*.72)).GetSafeNormal2D()*Radius;
        StepSafe(F,B,B.Pos+(Goal-B.Pos).GetClampedToMaxSize(Dt*(S.Zone==1?178.f:S.Zone==2?454.f:361.f)));
    }
    if(S.Play==EPlay::Cast&&S.Zone!=1){
        const float T=Custodian::CutAge(S);
        const float Ease=SummitDuel::Ease(FMath::Clamp(T/(S.Zone==0?.50f:.23f),0.f,1.f));
        const float Move=S.Zone==0?(S.Move==4?715.f:112.f):(S.Move==4?609.f:329.f);
        const FVector Target=A.Anchor+(A.Center+A.Direction*(Ease*Move)-A.Anchor).GetClampedToMaxSize2D(862.);
        StepSafe(F,B,B.Pos+(Target-B.Pos).GetClampedToMaxSize(Dt*(S.Zone==0?1800.f:2280.f)));
    }
}
static void PassageTrace(AField& F,FHostile& B,float Prev,float Now)
{
    auto& A=*B.CrownFight;
    const auto& S=A.Beat;
    const float Range=float((A.Foot-A.Center).Size2D());
    const auto Sweep=Custodian::Pattern(S,Range);
    const FVector Right=Up^A.Direction;
    const auto WorldPoint=[&](Custodian::V Q,float H){return A.Foot+A.Direction*Q.X+Right*Q.Y+Up*H;};
    const auto Offset=Foot(F)-A.Foot;
    const Custodian::V Local={float(Offset|A.Direction),float(Offset|Right)};
    if(Custodian::Return(S)&&Prev<Custodian::Tail(S)-.61f&&Now>=Custodian::Tail(S)-.61f){
        PassCue(F,B,1,.46f);
        F.Flare(A.Foot+Up*35.,Hue(B.Type),135,.19f,1,1.f);
    }
    bool Sounded=false;
    for(int J=0;J<Sweep.Num;++J){
        const auto& Strike=Sweep.Lines[J];
        if(Now<Strike.Start||Prev>Strike.Start+Strike.Time)continue;
        const bool Echoing=Strike.Start>=Custodian::Tail(S)-.01f;
        const FVector Origin=SummitVisual::Muzzle(B,Strike.Port);
        if(!(A.Pulse&(1<<J))){
            A.Pulse|=1<<J;
            B.Strike=.42f;
            if(!Sounded){
                PassCue(F,B,S.Move==4&&!Echoing?4:2,Echoing?.53f:.74f);
                Sounded=true;
            }
            F.Flare(Origin,Hue(B.Type),132,.16f,1,1.65f);
            if(Clear(F,B.At(192),A.Foot+Up*60.))Shards(F,B,A.Foot+Up*19.,6,float(J)+.3f);
        }
        if(Now>=A.SignalAt){
            const auto P=WorldPoint(Strike.Point(Strike.Local(Now),.7f,0),37.f);
            if(Clear(F,Origin,P)){
                const FVector Flare=Right*(Strike.Port==1?-166.:166.)+Up*(S.Zone==2?221.:124.);
                F.Particle(P,Flare,FVector(26,3,3),.19f,S.Zone==0);
            }
        }
        if(A.Hit||!Strike.Contains(Local,float(Offset.Z),Prev,Now))continue;
        // Track the damaging segment back to its emitter. A sheltered player
        // remains protected even if only the central core can see them.
        const FVector Source=A.Foot+Up*64.;
        const bool ClearPath=Clear(F,B.At(169),Origin)&&Clear(F,Origin,Source);
        Harm(F,B,Custodian::Power(S),Source,ClearPath);
    }
    if(Now>=A.SignalAt)A.SignalAt=Now+.08f;
}
static void PassageStep(AField& F,FHostile& B,float Dt)
{
    auto& A=*B.CrownFight;
    auto& S=A.Beat;
    B.Flash=FMath::Max(0.f,B.Flash-Dt);
    B.Strike=FMath::Max(0.f,B.Strike-Dt);
    B.Stun=FMath::Max(0.f,B.Stun-Dt);
    const FVector Player=F.GetActorLocation();
    const float Floor=float(Foot(F).Z-B.Pos.Z);
    const bool Ready=S.Play==EPlay::Roam&&B.Stun<=0&&Floor>=-62.f&&Floor<=295.f&&
        FVector::DistSquared2D(Player,B.Pos)<=Custodian::Reach*Custodian::Reach&&Clear(F,B.At(185),Player);
    const float Previous=Custodian::CutAge(S);
    const FVector Start=B.Pos;
    if(S.Play==EPlay::Cast&&Dt>=S.Left)PassageTrace(F,B,Previous,S.Length);
    const int Event=Custodian::Tick(S,Dt,Ready);
    if(S.Play==EPlay::Tell&&(Event==SummitDuel::Raise||S.U()<Custodian::Lock)){
        Mark(F,B);
        A.Foot=FVector(Player.X,Player.Y,A.Foot.Z);
        A.Foot=A.Center+(A.Foot-A.Center).GetClampedToMaxSize2D(Custodian::Reach);
    }
    if(Event==SummitDuel::Raise){
        A.Hit=false;A.Pulse=0;A.SignalAt=0;++A.Signals;
        PassCue(F,B,S.Move==4?3:1,S.Move==4?.74f:.6f);
    }
    if(Event==SummitDuel::Release)B.Strike=.42f;
    PassageMove(F,B,Dt);Mirror(B);
    SummitVisual::Pose(F,B,Dt,float(FVector::Dist2D(B.Pos,Start))/Dt);
    if(S.Play==EPlay::Cast)PassageTrace(F,B,Previous,Custodian::CutAge(S));
    if(Event==SummitDuel::Reveal)Reveal(F,B);
}
