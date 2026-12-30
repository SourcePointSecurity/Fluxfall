// Included once by ArcCombat.cpp. All damaging contacts run through Strike,
// including Proofroom accounting, capstones, Resonance and kill credit.
namespace CrownFlow
{
using Nightglass::Projectile::Reach;
using Nightglass::Projectile::Query;
using Nightglass::Projectile::EKind;
static FVector Heading(const AField& F,int Mode,int Index)
{
    return FRotator(0,F.GetControlRotation().Yaw+TideRules::Branch(Mode,Index),0).Vector();
}
static auto Part(AField& F,const TCHAR* Name,int School)
{
    auto* M=NewObject<UProceduralMeshComponent>(&F);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);M->SetGenerateOverlapEvents(false);
    M->SetVisibility(false);M->SetCastShadow(false);M->SetReceivesDecals(false);
    if(auto* Lamp=Carillon::Load(M,Name))Lamp->SetVectorParameterValue(TEXT("Color"),ArcFlight::Tint(School));
    M->RegisterComponent();
    return M;
}
static void Show(const ArcFlight::FHandle& M,FVector At,FRotator Q,FVector Scale)
{
    if(auto* Mesh=M.Get())
    {
        if(Scale.GetMin()<=.01){Mesh->SetVisibility(false);return;}
        Mesh->SetWorldTransform(FTransform(Q,At,Scale));Mesh->SetVisibility(true);
    }
}
static bool Clear(AField& F,FVector A,FVector B,double Radius)
{
    return Query(F,A,B,Radius,false).Kind==EKind::Air;
}
static bool Course(AField& F,FVector From,FVector To)
{
    const FVector H(0,0,45);
    return F.Nav.Walkable(To)&&FMath::Abs(To.Z-From.Z)<33.&&Clear(F,From+H,To+H,19.);
}
static double Arm(AField& F,FVector Point,FVector Side,double Range)
{
    const FVector From=Point+FVector(0,0,39);
    const auto C=Query(F,From,From+Side*Range,12.,false);
    double Span=C.Kind==EKind::Air?Range:FMath::Max(0.,C.Travel-15.);
    // A wave cannot bridge a raised walk or extend over its ledge.
    if(!F.Nav.Spans.IsEmpty())
    {
        const int N=TideRules::Segments(Span);
        for(int J=1;J<=N;++J)
        {
            const FVector P=Point+Side*(Span*J/N);
            if(FMath::Abs(F.Nav.OnFloor(P).Z-P.Z)>19.)return Span*(J-1)/N;
        }
    }
    return Span;
}
}

bool FArcCombat::ReadyCrown(AField& F,int32 School,const FFluxSpellStats& S)
{
    if(S.Duration<=0||S.Reach<=0||S.Radius<=0)return false;
    if(School==5)return !Moon&&S.Budget>0&&S.Count<=TideRules::MaxBlades&&S.Interval>0;
    if(Tide)return false;
    const FVector Feet=F.Nav.OnFloor(F.GetActorLocation());
    if(FMath::Abs(F.GetActorLocation().Z-Feet.Z-98.)>185.||
        !CrownFlow::Reach(F,F.GetActorLocation(),Feet+FVector(0,0,45)))return false;
    // Require enough floor to display the initial front on every paid leg.
    for(int J=0;J<(S.Mode==2?2:1);++J)
    {
        FVector Last=Feet;
        const FVector Dir=CrownFlow::Heading(F,S.Mode,J);
        for(int I=1;I<=5;++I)
        {
            const FVector P=F.Nav.OnFloor(Feet+Dir*(28.*I));
            if(!CrownFlow::Course(F,Last,P))return false;
            Last=P;
        }
    }
    return true;
}

void FArcCombat::CreateCrown(AField& F,const FSpell& Spell)
{
    const auto& S=Spell->Stats;
    if(Spell->School==4)
    {
        Tide=Spell;WaterTime=S.Mode==1?S.Duration*2.f+.23f:S.Duration+TideRules::Rise;
        for(int J=0;J<(S.Mode==2?2:1);++J)
        {
            auto& W=Waves.AddDefaulted_GetRef();
            W.Ground=F.Nav.OnFloor(F.GetActorLocation());
            W.Direction=CrownFlow::Heading(F,S.Mode,J);
            for(auto& M:W.Strip)M=CrownFlow::Part(F,TEXT("wavecrest"),4);
            W.Pillar=CrownFlow::Part(F,TEXT("tide_spire"),4);
        }
        FluxWorldSound(F.GetWorld(),S.Mode==2?369:365,Waves[0].Ground,.66f,4300);
        return;
    }
    Moon=Spell;if(++Serial==0)++Serial;
    Budget=FMath::Min(12,S.Budget);MoonTime=S.Duration;Rearm=S.Mode==1?.16f:0.f;
    for(int I=0;I<S.Count;++I)
    {
        auto& D=Disc.AddDefaulted_GetRef();
        D.Blade=CrownFlow::Part(F,TEXT("moon_blade"),5);
        D.Pearl=CrownFlow::Part(F,TEXT("moon_pearl"),5);
    }
}
void FArcCombat::EndWater()
{
    for(auto& W:Waves)
    {
        for(auto& M:W.Strip)ArcFlight::Release(M);
        ArcFlight::Release(W.Pillar);
    }
    for(auto& List:Swept)List.Reset();
    Waves.Reset();Drifts.Reset();Tide.Reset();WaterTime=Spray=0;
}
void FArcCombat::EndMoon()
{
    for(auto& D:Disc){ArcFlight::Release(D.Blade);ArcFlight::Release(D.Pearl);}
    Disc.Reset();Moon.Reset();Budget=Credits=0;MoonTime=Rearm=0;
}
void FArcCombat::EndCrown()
{
    if(Tide)EndWater();
    if(Moon)EndMoon();
}

void FArcCombat::Current(AField& F,FFront& W,bool Burst)
{
    const auto& S=Tide->Stats;
    const FVector Side=FVector::CrossProduct(FVector::UpVector,W.Direction);
    auto& Seen=Swept[Burst?2:W.Back?1:0];
    const FVector Center=Burst?W.Spire:W.Ground;
    const FVector Source=Center+FVector(0,0,62);
    // A shared ledger for both forks. The return pass has a separate one.
    TArray<TWeakObjectPtr<AActor>,TInlineAllocator<16>> Targets;
    for(const auto& B:F.Bots)
    {
        if(!IsValid(B.Actor)||B.HP<=0||Seen.Contains(B.Actor))continue;
        const FVector D=B.Pos-Center;
        const double Height=D.Z+B.Lift;
        if(Burst)
        {
            if(D.Size2D()>S.Radius||FMath::Abs(Height)>TideRules::Depth)continue;
        }
        else if(!TideRules::Contact(D|W.Direction,D|Side,Height,S.Radius))continue;
        const FVector Point=FluxWeakspot::Center(B,60);
        if(!CrownFlow::Reach(F,Source,Point))continue;
        if(!Burst)
        {
            const double Width=D|Side;
            if(FMath::Abs(Width)>CrownFlow::Arm(F,W.Ground,Width<0?-Side:Side,S.Radius))continue;
        }
        Targets.Add(B.Actor);
    }
    for(const auto& Key:Targets)
    {
        const int I=ArcFlight::Find(F,Key);
        if(I<0)continue;
        const auto& Bot=F.Bots[I];
        const FVector Point=FluxWeakspot::Center(Bot,78);
        const double Offset=(W.Ground-Bot.Pos)|Side;
        const bool Drag=!Burst&&!F.Proof.Active&&!Bot.Boss()&&FMath::Abs(Bot.Lift)<25&&
            (Bot.Maneuver.Custom()?!Bot.Flying():(Bot.Type!=3&&Bot.Type!=8&&Bot.Type!=20&&Bot.Type!=Wildhunt::Sentry))&&
            FMath::Abs(Offset)>28.&&!Drifts.ContainsByPredicate([Key](const FDrift& D){return D.Key==Key;});
        Seen.Add(Key);
        const float Amount=S.Damage*TideRules::Weight(Burst,W.Back);
        if(!Strike(F,I,Tide,Amount))continue;
        if(Drag&&ArcFlight::Find(F,Key)>=0)
        {
            auto& D=Drifts.AddDefaulted_GetRef();D.Key=Key;
            D.Offset=Side*TideRules::Clamp(Offset,-S.Pull,S.Pull);
        }
        if(Spray<=0.f){FluxWorldSound(F.GetWorld(),366,Point,.47f,3700);Spray=.119f;}
        F.Motes.Emit(F,AetherFX::ECue::Brine,Point);
        F.Flare(Point,ArcFlight::Tint(4),83,.16f,2,1.6f);
    }
}

void FArcCombat::AdvanceWater(AField& F,float Dt)
{
    const auto& S=Tide->Stats;
    const double Step=S.Reach*double(Dt)/S.Duration;
    WaterTime=FMath::Max(.001f,WaterTime-Dt);Spray-=Dt;
    bool Live=false;
    for(auto& W:Waves)
    {
        const FVector Side=FVector::CrossProduct(FVector::UpVector,W.Direction);
        const FRotator Yaw=W.Direction.Rotation();
        if(W.Rise>0)
        {
            W.Rise-=Dt;
            const double T=1.-W.Rise/TideRules::Rise;
            const double Size=FMath::SmoothStep(0.,.19,T)*(1.-FMath::SmoothStep(.58,1.,T));
            CrownFlow::Show(W.Pillar,W.Spire,FRotator(0,Yaw.Yaw+T*106.,0),FVector(Size*W.Size));
            Live|=W.Rise>0;
        }
        if(W.Finished)continue;
        Live=true;
        double Left=Step;
        if(W.Pause>0)
        {
            const float Wait=FMath::Min(W.Pause,Dt);
            W.Pause-=Wait;Left*=1.-Wait/Dt;
            if(W.Pause>0)continue;
        }
        for(int Pass=0;Pass<2&&Left>.00001&&!W.Finished;++Pass)
        {
            const double Remaining=W.Back?W.Distance:FMath::Max(0.,double(S.Reach-W.Distance));
            const double Span=FMath::Min(Remaining,Left);
            const int N=TideRules::Segments(Span);
            bool Hard=false;
            for(int I=0;I<N;++I)
            {
                const double Travel=Span/N;
                const FVector P=F.Nav.OnFloor(W.Ground+W.Direction*(W.Back?-Travel:Travel));
                if(!CrownFlow::Course(F,W.Ground,P)){Hard=true;break;}
                W.Ground=P;W.Distance+=float(W.Back?-Travel:Travel);
                Left-=Travel;
                Current(F,W,false);
            }
            if(!Hard&&Span+.001<Remaining)break;
            if(W.Back){W.Finished=true;break;}
            W.Spire=W.Ground;
            if(Hard&&W.Distance>100.f)
                W.Spire=F.Nav.OnFloor(W.Ground-W.Direction*72.);
            W.Size=0;
            for(float K:{1.f,.68f,.4f,.22f})
            {
                if(CrownFlow::Clear(F,W.Spire+FVector(0,0,64*K),W.Spire+FVector(0,0,161*K),60.*K))
                {W.Size=K;break;}
            }
            W.Rise=TideRules::Rise;
            ++Breakers;
            Current(F,W,true);
            FluxWorldSound(F.GetWorld(),367,W.Spire,.72f,4700.f);
            CrownLight::Cue(F,367,W.Spire,W.Spire+FVector(0,0,TideRules::Pillar*W.Size),S.Radius);
            if(S.Mode!=1||W.Distance<80.f)W.Finished=true;
            else
            {
                W.Back=true;W.Ribbon=0;W.Pause=.23f;Left=0;
                for(auto& M:W.Strip)if(M.IsValid())M->SetVisibility(false);
                FluxWorldSound(F.GetWorld(),368,W.Spire,.58f,4400);
            }
        }
        if(W.Pause>0)continue;
        if(W.Finished)
        {
            for(auto& M:W.Strip)if(M.IsValid())M->SetVisibility(false);
            FluxWorldSound(F.GetWorld(),370,W.Ground,.48f,3600);
            continue;
        }
        const double A=CrownFlow::Arm(F,W.Ground,-Side,S.Radius);
        const double B=CrownFlow::Arm(F,W.Ground,Side,S.Radius);
        const double Pitch=(A+B)/4.;
        const double Growth=FMath::SmoothStep(20.,185.,double(W.Distance));
        for(int J=0;J<4;++J)
        {
            const FVector P=W.Ground+Side*((J+.5)*Pitch-A);
            const double Height=(.95+.14*FMath::Sin(Elapsed*12.+J*2.))*Growth;
            const bool Clear=Pitch>22.&&CrownFlow::Clear(F,W.Ground+FVector(0,0,38),P+FVector(0,0,38),12.);
            CrownFlow::Show(W.Strip[J],P,FRotator(0,Yaw.Yaw+(W.Back?180.:0.),0),
                Clear?FVector(FMath::Min(1.,Pitch/105.),Pitch/161.,Height):FVector::ZeroVector);
        }
        W.Ribbon-=Dt;
        if(W.Ribbon<=0&&A+B>48.)
        {
            const FVector Lift=W.Ground+FVector(0,0,28);
            CrownLight::Cue(F,W.Back?368:365,Lift-Side*A,Lift+Side*B,
                FMath::Clamp(W.Back?1.f-W.Distance/S.Reach:W.Distance/S.Reach,0.f,1.f));
            W.Ribbon+=1.f/12.f;
        }
    }
    for(int I=Drifts.Num()-1;I>=0;--I)
    {
        auto& D=Drifts[I];
        const int Index=ArcFlight::Find(F,D.Key);
        if(Index<0){Drifts.RemoveAtSwap(I);continue;}
        auto& Bot=F.Bots[Index];
        const FVector Delta=D.Offset*TideRules::Advance(Dt,D.Left);
        const int N=TideRules::Segments(Delta.Size());
        bool Stop=false;
        for(int J=0;J<N;++J)
        {
            const FVector P=F.Nav.OnFloor(Bot.Pos+Delta/N);
            const FVector H(0,0,76);
            if(FVector::DistSquared2D(P,F.GetActorLocation())<118.*118.||
               !CrownFlow::Course(F,Bot.Pos,P)||!CrownFlow::Clear(F,Bot.Pos+H,P+H,38.)||
               F.Bots.ContainsByPredicate([&](const FHostile& Other){
                   return Other.Actor!=Bot.Actor&&FVector::DistSquared(Other.Pos,P)<88.*88.;
               }))
            {Stop=true;break;}
            if(!D.Counted){D.Counted=true;++Drags;}
            Bot.Prev=Bot.Pos=P;Bot.Blocked=0;
        }
        D.Offset-=Delta;D.Left-=Dt;
        if(Stop||D.Left<=0)Drifts.RemoveAtSwap(I);
    }
    if(!Live&&Drifts.IsEmpty())EndWater();
}

namespace CrownFlow
{
// Keep ready blades below and outside the reticle. Rotate around the
// character in world space for sweep mode. Hide blocked orbital samples.
static FVector Orbit(AField& F,int I,int N,float T,const FFluxSpellStats& S)
{
    const FVector Here=F.GetActorLocation();
    if(S.Mode==1)
    {
        const double A=I*360./N+T*273.;
        return Here+FRotator(0,A,0).Vector()*(S.Radius*.81)+FVector(0,0,12.*FMath::Sin(A*.08));
    }
    const FQuat Aim=F.GetControlRotation().Quaternion();
    const int Side=I%2?-1:1;
    const double Tuck=FMath::Clamp(double(F.Eye->FieldOfView)/94.,.51,1.03);
    return F.Eye->GetComponentLocation()+Aim.RotateVector(FVector(149.+27.*FMath::Sin(T*3.+I),
        Side*(97.+19.*FMath::Cos(T*3.+I))*Tuck,(-47.+(I/2)*76.+7.*FMath::Cos(T*5.+I))*Tuck));
}
}

bool FArcCombat::AutoGate() const
{
    return Moon&&MoonTime>0&&Moon->Stats.Mode==1;
}

int32 FArcCombat::GateReady()const
{
    if(!Moon||MoonTime<=0||Rearm>0||Budget<=0)return 0;
    int32 N=0;
    for(const auto& D:Disc)N+=!D.Flying;
    return Moon->Stats.Mode==1?N:FMath::Min(N,Budget);
}

void FArcCombat::MoonContact(AField& F,const FHostile& B,uint32 Source)
{
    if(!Moon||F.Menu||F.Dead||F.Clear||F.HP<=0||!IsValid(B.Actor)||B.HP<=0)return;
    const auto& S=Moon->Stats;
    if(!TideRules::Launch(Source,Serial,S.Mode,Budget,Rearm,MoonTime))return;
    const FVector Eye=F.Eye->GetComponentLocation(),Aim=Wildhunt::Body(B);
    if(FVector::DistSquared(Eye,Aim)>FMath::Square(double(S.Reach))||!CrownFlow::Reach(F,Eye,Aim))return;
    // Queue only motion here. The shot still owns a reference to this bot
    // and is allowed to kill it. A missing target spends the trip, no retarget.
    for(int I=0;I<Disc.Num();++I)
    {
        auto& D=Disc[I];
        if(D.Flying)continue;
        const FVector A=CrownFlow::Orbit(F,I,Disc.Num(),Elapsed,S);
        if(!CrownFlow::Clear(F,Eye,A,6.)||!CrownFlow::Clear(F,A,Aim,6.))continue;
        D.Key=B.Actor;D.Point=D.Trail=A;
        D.Age=D.FX=0;D.Recall=D.Hit=D.Lost=false;D.Flying=true;
        ++Blades;--Budget;Rearm=TideRules::Recharge(S.Focused);
        FluxSound(F.GetWorld(),372);
        return;
    }
}

void FArcCombat::EclipseGate(AField& F)
{
    const auto& S=Moon->Stats;
    const FVector Origin=F.GetActorLocation();
    struct FTarget { TWeakObjectPtr<AActor> Key; double Dist; };
    TArray<FTarget,TInlineAllocator<16>> Targets;
    for(const auto& B:F.Bots)
    {
        const FVector Goal=Wildhunt::Body(B);
        const double Range=FVector::DistSquared2D(Origin,Goal);
        if(!IsValid(B.Actor)||B.HP<=0||Range>FMath::Square(double(S.Radius))||
           FMath::Abs(Goal.Z-Origin.Z)>164.||!CrownFlow::Reach(F,Origin,Goal))continue;
        Targets.Add(FTarget{B.Actor,Range});
    }
    if(Targets.IsEmpty())return;
    Targets.StableSort([](const FTarget& A,const FTarget& B){return A.Dist<B.Dist;});
    --Budget;++Sweeps;
    FluxSound(F.GetWorld(),375);
    CrownLight::Cue(F,375,Origin-FVector(0,0,98),Origin+FVector(0,0,2),S.Radius);
    for(int I=0;I<FMath::Min(Disc.Num(),Targets.Num());++I)
    {
        const int Id=ArcFlight::Find(F,Targets[I].Key);
        if(Id<0)continue;
        const FVector Goal=Wildhunt::Body(F.Bots[Id]);
        F.TraceLight(Origin,Goal,1,3,.095f);
        F.Motes.Emit(F,AetherFX::ECue::Mote,Goal);
        F.Flare(Goal,ArcFlight::Tint(5),91,.12f,2);
        Strike(F,Id,Moon,S.Damage);
    }
    FluxWorldSound(F.GetWorld(),373,Origin,.42f,3750);
}

void FArcCombat::AdvanceMoon(AField& F,float Dt)
{
    const auto& S=Moon->Stats;
    Rearm-=FMath::Min(Dt,MoonTime);
    MoonTime=FMath::Max(0.f,MoonTime-Dt);
    if(S.Mode==1&&Rearm<=0&&Budget>0)
    {
        EclipseGate(F);
        Rearm+=S.Interval;
    }
    bool Flying=false;
    const FVector Eye=F.Eye->GetComponentLocation();
    for(int I=0;I<Disc.Num();++I)
    {
        auto& D=Disc[I];
        const FVector Home=CrownFlow::Orbit(F,I,Disc.Num(),Elapsed,S);
        // Split exactly at the turnaround. No lost return frames on a hitch.
        float Left=Dt;
        for(int Pass=0;D.Flying&&Left>.000001f&&Pass<2;++Pass)
        {
            const float Total=S.Interval*.5f;
            const float Remain=FMath::Max(0.f,Total-D.Age);
            const float Slice=FMath::Min(Left,Remain);
            const int K=D.Recall?INDEX_NONE:ArcFlight::Find(F,D.Key);
            const bool Alive=K>=0&&F.Bots[K].HP>0;
            const FVector Goal=Alive?Wildhunt::Body(F.Bots[K]):Home;
            if(!D.Recall&&(!Alive||FVector::DistSquared(Eye,Goal)>FMath::Square(double(S.Reach)+70.)))
            {
                D.Trail=D.Point;D.Recall=true;D.Age=D.FX=0;
                continue;
            }
            const FVector To=FMath::Lerp(D.Point,Goal,TideRules::Advance(Slice,Remain));
            if(!D.Lost&&!CrownFlow::Clear(F,D.Point,To,6.))
            {
                F.Flare(D.Point,ArcFlight::Tint(5),42,.16f,1);
                D.Lost=true;
            }
            D.FX-=Slice;
            if(!D.Lost&&(D.FX<=0||Remain<=Slice)&&FVector::DistSquared(D.Trail,To)>1.)
            {
                CrownLight::Cue(F,D.Recall?374:372,D.Trail,To,D.Recall?.76f:1.f);
                D.Trail=To;
                D.FX+=1.f/30.f;
            }
            D.Point=To;D.Age+=Slice;Left-=Slice;
            if(D.Age+.00001f<Total)break;
            D.Trail=To;D.Age=D.FX=0;
            if(!D.Recall)
            {
                if(!D.Lost&&Alive&&CrownFlow::Reach(F,Eye,Goal))
                {
                    D.Hit=Strike(F,K,Moon,S.Damage);
                    if(D.Hit)
                    {
                        F.Motes.Emit(F,AetherFX::ECue::Mote,Goal);
            F.Flare(Goal,ArcFlight::Tint(5),103,.17f,2);
                        FluxWorldSound(F.GetWorld(),373,Goal,.56f,4500);
                    }
                }
                D.Recall=true;D.Key.Reset();
            }
            else
            {
                if(!D.Lost&&D.Hit&&CrownFlow::Clear(F,Eye,Home,6.))
                {
                    ++Returns;
                    if(S.Mode==2&&Credits<2)
                    {
                        ++Credits;++Wards;F.Shield=TideRules::Reward(F.Shield,F.P->MaxHP());
                        FluxSound(F.GetWorld(),376);
                        F.Flare(Home,ArcFlight::Tint(5),53,.18f,2);
                    }
                    else FluxSound(F.GetWorld(),374);
                }
                D.Flying=false;D.Lost=false;D.Hit=false;D.Recall=false;
            }
        }
        Flying|=D.Flying;
        if(!D.Flying)D.Point=Home;
        const bool Shown=D.Flying?!D.Lost:(MoonTime>0&&Budget>0&&CrownFlow::Clear(F,Eye,Home,12.));
        const double Size=Shown?(D.Flying?1.:S.Mode==1?.92:.62):0.;
        const double Yaw=FMath::Fmod(Elapsed*641.+I*73.,360.);
        CrownFlow::Show(D.Blade,D.Point,FRotator(13.*FMath::Sin(Elapsed*6.),Yaw,D.Flying?67.:32.),FVector(Size));
        CrownFlow::Show(D.Pearl,D.Point,FRotator(Yaw,0,41),FVector(Size*(.86+.09*FMath::Sin(Elapsed*17.))));
    }
    if(!Flying&&(!Budget||MoonTime<=0))
    {
        FluxSound(F.GetWorld(),377);
        EndMoon();
    }
}
