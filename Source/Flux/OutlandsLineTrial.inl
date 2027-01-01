// Continue the real opening profile after the C3 guardian. The short
// integration replay moves between interaction pads and accelerates kills.
// The separate -FluxLinePlay pilot walks the complete route and fights.
Pilot::FPad Pad;
const float FrameTime=FMath::Max(.001f,Now-Before);
auto MoveStage=[&](int32 Id,float Delay=.27f)
{
    Run.LineStep=Id;
    Run.LineAt=Now+Delay;
    Run.LineMark=Now;
};
auto ReadBack=[&]()
{
    TArray<uint8> Buffer;
    if(!UGameplayStatics::SaveGameToMemory(F.P,Buffer))return false;
    const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
    return Copy&&Copy->OutlandsLines==F.P->OutlandsLines&&Copy->OutlandsTaken==Bit(Home)&&
        Lines::Normalize(Copy->OutlandsLines,Copy->OutlandsTaken)==Copy->OutlandsLines&&
        Copy->OutlandsSite==S.Site&&Copy->Alloy==F.P->Alloy;
};
if(Now-Run.LineMark>13.f)
{
    UE_LOG(LogTemp,Error,TEXT("FluxLine stall step=%d phase=%d leg=%d pin=%d time=%.2f"),
        Run.LineStep,int(S.Dispatch.Phase),Run.LineLeg,S.MapPin,Now);
    Check(false,TEXT("Lantern Lines stage deadline"));
    return;
}
F.Evade=5.f;
const int32 Stop=Lines::Stage(S.Site);
const auto& D=S.Dispatch;
if(Run.LineStep==17)
{
    Pad.LT=true;
    PC.SetControlRotation((D.Signal+FVector(0,0,155.)-F.Eye->GetComponentLocation()).Rotation());
}
if(Now<Run.LineAt){Pad.Write(PC,FrameTime);return;}
switch(Run.LineStep)
{
case 0:
    if(!Check(S.Site==Home&&S.Paid(F.P->OutlandsTaken)&&!S.BossUp&&F.P->OutlandsLines==0&&
        CanDispatch(F,S),TEXT("newly secured line origin")))return;
    MoveStage(1);
    break;
case 1:
    if(!Check(!F.Chart&&CanDispatch(F,S),TEXT("collect from eligible dock")))return;
    Replay::Place(F,S.Marker[Depot].Pos);
    Run.LineAlloy=F.P->Alloy;
    Pad.Right=true;MoveStage(2);
    break;
case 2:
    if(!Check(F.Chart&&S.Panel==0,TEXT("line on region chart")))return;
    Pad.RB=true;MoveStage(3);
    break;
case 3:
    if(!F.Chart||S.Panel!=1){Check(false,TEXT("district tab for shipment"));return;}
    if(S.MapPin!=Depot){Pad.Right=true;Run.LineAt=Now+.24f;break;}
    if(!Check(CanDispatch(F,S),TEXT("local dock accepts shipment")))return;
    if(!Run.LineDetour)Shot(TEXT("Line01Dock"));
    MoveStage(4);
    break;
case 4:
    Pad.X=true;MoveStage(5);
    break;
case 5:
    if(!Check(!F.Chart&&D.Phase==EDispatch::Collect&&F.Reload<=0.f,TEXT("Xbox X collects without reloading")))return;
    MoveStage(6);
    break;
case 6:
    if(!D.Carrying())break;
    if(!Check(F.P->OutlandsLines==Lines::Prefix(4,Stop+1)&&F.P->Alloy==Run.LineAlloy&&
        S.Current==Gate+2,TEXT("pickup and reissue have no payout")))return;
    if(!Run.LineDetour)Shot(TEXT("Line02Case"));
    MoveStage(7);
    break;
case 7:
{
    if(S.TravelAge<1.15f)break;
    const int32 Exit=Run.LineDetour?2:S.Site==Home?1:3;
    Run.LineDepart=S.Site;
    Replay::Place(F,S.Marker[Gate+Exit].Pos);
    if(!Check(GateHere(F,S)==Exit,TEXT("walkable departure gate")))return;
    Pad.A=true;MoveStage(8);break;
}
case 8:
    if(!Check(F.Chart&&S.Extract&&S.Confirmed>=0,TEXT("delivery crossing asks for consent")))return;
    if(Ferry(S.Site,Toward(S.Site,S.Confirmed)))Shot(TEXT("Line05Ferry"));
    MoveStage(9);
    break;
case 9:
    Pad.A=true;MoveStage(10,.43f);
    break;
case 10:
    if(!S.Started)break;
    if(!Run.LineDetour)
    {
        if(!Check(!D.Active()&&F.P->OutlandsLines==Bit(Home)&&!F.Chart,TEXT("detour retains stamp and leaves cargo")))return;
        if(S.Site==Home+1){MoveStage(7);break;}
        if(!Check(S.Site==Home&&Lines::Resume(4,F.P->OutlandsLines,F.P->OutlandsTaken)==Home,
            TEXT("physical backtrack to last stamp")))return;
        Run.LineDetour=true;
        MoveStage(1);
        break;
    }
    if(!Check(S.Site==Lines::Advance(Run.LineDepart)&&S.EnteredFrom==0&&D.Active()&&!D.Carrying()&&
        S.Current==Depot&&!F.Chart&&F.P->OutlandsTaken==Bit(Home)&&F.P->OutlandsJobs[S.Site]==0,
        TEXT("line crosses into uncleared district")))return;
    ++Run.LineLeg;
    Replay::Place(F,S.Marker[Depot].Pos);
    MoveStage(11);
    break;
case 11:
    if(!D.Started)break;
    if(!Check(Stop==Run.LineLeg&&S.Current==Depot&&!S.Rival.Running&&!S.Freight.Active()&&
        !S.BossUp&&S.Task==0,TEXT("freight takes priority at the mast")))return;
    PC.SetControlRotation((D.Signal+FVector(0,0,125.)-F.Eye->GetComponentLocation()).Rotation());
    if(Stop==1)MoveStage(12);
    if(Stop==2)
    {
        PC.SetControlRotation((S.Marker[Gate+2].Pos-F.GetActorLocation()).Rotation());
        MoveStage(15);
    }
    if(Stop==3)MoveStage(17,.54f);
    if(Stop==4)MoveStage(18);
    break;
case 12:
    if(!Check(D.Phase==EDispatch::Recover&&F.Nav.Connected(D.Signal)&&FVector::Dist2D(D.Signal,
        S.Marker[Depot].Pos)>660.,TEXT("loose signal on a navigable street")))return;
    Shot(TEXT("Line03Core"));
    MoveStage(13);
    break;
case 13:
    Replay::Place(F,D.Signal);
    MoveStage(14);
    break;
case 14:
    if(!Check(D.Phase==EDispatch::Return&&S.Current==Depot,TEXT("case must be returned before reward")))return;
    Replay::Place(F,S.Marker[Depot].Pos);
    MoveStage(19);
    break;
case 15:
    if(!Check(D.Phase==EDispatch::Relay&&D.Hold>0.f&&F.Bots.Num()>=1,TEXT("relay has armed opposition")))return;
    Shot(TEXT("Line04Relay"));
    Run.LineRepeat=FMath::RoundToInt(D.Hold*1000.f);
    MoveStage(16,.70f);
    break;
case 16:
    if(!Check(D.Hold*1000.f>Run.LineRepeat,TEXT("relay advances in range")))return;
    MoveStage(19);
    break;
case 17:
    if(!Run.LineAimed&&D.Phase==EDispatch::Storm&&D.Hold>.10f)
    {
        Run.LineAimed=true;
        if(!Check(F.Aim>.5f&&D.Hold<2.4f,TEXT("Xbox LT steers the storm light")))return;
        if(!Check(S.Mast.IsValid()&&S.MastDrop>.99f&&S.Notice<=0.f,TEXT("dock mast clears storm sight")))return;
        Shot(TEXT("Line06Storm"));
    }
    if(D.Phase==EDispatch::Return)
    {
        if(!Check(Run.LineAimed,TEXT("storm redirected after held aim")))return;
        Pad.LT=false;
        MoveStage(14,.08f);
    }
    break;
case 18:
    if(!Check(D.Phase==EDispatch::Final&&D.Warden.IsValid(),TEXT("quartermaster at the terminal")))return;
    Shot(TEXT("Line07Quartermaster"));
    MoveStage(21);
    break;
case 21:
    for(int32 I=0;I<F.Bots.Num();++I)if(F.Bots[I].Actor==D.Warden.Get())
    {F.Damage(I,F.Bots[I].Max*32.f,true);break;}
    MoveStage(14);
    break;
case 19:
    if(Stop<4&&!D.Carrying())break;
    if(Stop==4&&D.Active())break;
    if(Stop==3&&!Check(S.MastDrop==0.f,TEXT("dock mast rises for return")))return;
    if(!Check(F.P->OutlandsLines==Lines::Prefix(4,Stop+1)&&ReadBack()&&F.P->OutlandsJobs[S.Site]==0,
        TEXT("single delivery saved independently")))return;
    if(!Run.LineRestart)
    {
        Run.LineRestart=true;
        Run.LineAlloy=F.P->Alloy;
        Pad.Write(PC,FrameTime);
        MoveStage(20,.47f);
        F.Sector();
        return;
    }
    if(Stop<4){MoveStage(7);break;}
    if(!Check(Lines::Finished(F.P->OutlandsLines)==1&&Run.LineLeg==4&&
        !Lines::CanCollect(S.Site,F.P->OutlandsLines,F.P->OutlandsTaken),TEXT("terminal cannot pay twice")))return;
    Run.LineAlloy=F.P->Alloy;
    Pad.Write(PC,FrameTime);
    MoveStage(22,.53f);
    F.Sector();
    return;
case 20:
    if(!Check(!D.Active()&&S.Site==17&&F.P->Alloy==Run.LineAlloy&&CanDispatch(F,S)&&
        Lines::Resume(4,F.P->OutlandsLines,F.P->OutlandsTaken)==17,TEXT("interrupted hostile stop resumes")))return;
    MoveStage(1);
    break;
case 22:
    if(!Check(!D.Active()&&!CanDispatch(F,S)&&F.P->Alloy==Run.LineAlloy&&F.P->Wave==Run.StartWave+1&&
        F.Shield>=.119f*F.P->MaxHP()&&ReadBack(),TEXT("completed line reinforces revisits")))return;
    Pad.Right=true;
    MoveStage(23);
    break;
case 23:
    if(!Check(F.Chart&&S.Cursor==S.Site&&S.Site==32,TEXT("updated five-stop line on map")))return;
    Shot(TEXT("Line08Complete"));
    MoveStage(24);
    break;
case 24:
    Run.Closed=true;
    UE_LOG(LogTemp,Display,TEXT("FluxLine complete PASS checks=%d stamps=5 trips=4 ferry=1 detour=1 recovery=1 saved=1 Xbox=1"),Run.Passing);
    FPlatformMisc::RequestExit(false);
    return;
default:Check(false,TEXT("unknown line replay stage"));return;
}
Pad.Write(PC,FrameTime);
