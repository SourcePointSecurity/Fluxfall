#include "Lifeline.h"
#include "LifelinePrivate.h"
#include "LifelineDeck.h"
#include "Field.h"
#include "AudioFX.h"
#include "FarSound.h"
#include "Highcourt.h"
#include "VanguardVisual.h"
#include "CaravanVisual.h"
#include "FieldLife.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

static bool LifelineUsesDeck(const AField& F)
{
    return F.P&&F.P->JourneyId==FluxJourney::Lifeline&&!F.Practice&&!F.Proof.Active&&
        (F.P->CacheWave!=F.P->Wave||F.P->BreakshoreWave==F.P->Wave);
}
int32 FLifeline::Layout(const AField& F,int32 Normal)const
{
    return LifelineUsesDeck(F)?int32(LifelineOps::Road::Draw(uint32(F.Seed),F.P->Wave).Layout):Normal;
}
int32 FLifeline::Card(const AField& F,int32 Normal)const
{
    return LifelineUsesDeck(F)?LifelineOps::Road::Draw(uint32(F.Seed),F.P->Wave).Selector:Normal;
}

bool FLifeline::Recruit(AField& F,FHostile& B,float StockHP)
{
    if(!Live||Live->Dispatch<101||StockHP<=0||B.Boss())return false;
    const int32 Code=Live->Dispatch;
    if(LifelineOps::Road::Base(Code)!=B.Type)return false;
    if(LifelineOps::Road::Ecological(Code))return FluxLife::RecruitGuest(F,B,StockHP,Code-130);
    if(Code<=104)
    {
        const int32 K=Code-100;
        B.Patrol.Kind=K;
        if(!VanguardVisual::Bind(F,B)){B.Patrol={};B.PatrolRig.Reset();return false;}
        B.Scale=1;B.Lift=K==Vanguard::Zenith?76:0;
        B.Actor->SetActorScale3D(FVector(B.Scale));
        B.HP=B.Max=B.Max*Vanguard::Health(K)/StockHP;
        B.Variant=0;B.Attack=FMath::Max(B.Attack,1.25f);
        B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
        VanguardVisual::Pose(F,B,0,0);
        return true;
    }
    if(Code>=111&&Code<=113)
    {
        const int32 K=Code-110;
        B.Caravan.Kind=K;B.Caravan.Room=Live->Wave;
        if(!CaravanVisual::Bind(F,B)){B.Caravan={};B.CaravanRig.Reset();return false;}
        B.Scale=K==Caravan::Tollhorn?1.1f:K==Caravan::Waxwing?1.f:.98f;
        B.Lift=K==Caravan::Waxwing?85.f:0.f;
        B.Actor->SetActorScale3D(FVector(B.Scale));
        B.HP=B.Max=B.Max*Caravan::Life(K)/StockHP;
        B.Attack=FMath::Max(1.16f,B.Attack);
        B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
        CaravanVisual::Pose(F,B,0,0);
        return true;
    }
    if(Code>=121&&Code<=124)
    {
        const int32 K=Code-120;
        const float Previous=B.Scale;
        B.Court.Kind=K;
        B.Scale=K==FoldedCourt::Veilmoth?.88f:FMath::Min(B.Scale,1.08f);
        if(!FoldedCourt::Bind(F,B)){B.Court={};B.Scale=Previous;return false;}
        B.HP=B.Max=B.Max*(K==FoldedCourt::Gongkeeper?1.19f:1.12f);
        B.Attack=FMath::Max(B.Attack,1.16f);
        return true;
    }
    return false;
}

namespace LifelineOps
{
bool Clear(const AField& F,FVector From,FVector To)
{
    return !F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
bool Close(const AField& F,FVector Feet,FVector Site,double Distance)
{
    return FMath::Abs(Feet.Z-Site.Z)<132.&&FVector::DistSquared2D(Feet,Site)<=Distance*Distance&&
        Clear(F,Feet+FVector(0,0,105),Site+FVector(0,0,105));
}
FVector Floor(const AField& F)
{
    return F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}
int32 Find(const AField& F,const TWeakObjectPtr<AActor>& Actor)
{
    if(!Actor.IsValid())return INDEX_NONE;
    return F.Bots.IndexOfByPredicate([&](const FHostile& B){return B.Actor==Actor.Get()&&B.HP>0;});
}
int32 FRun::Upright()const
{
    int32 N=0;
    for(const auto& Peer:Team)N+=Peer.Up()?1:0;
    return N;
}
int32 FRun::Together(const AField& F)const
{
    int32 N=0;
    for(const auto& Peer:Team)N+=Peer.Up()&&Close(F,Peer.Feet,Site[Pad],850.)?1:0;
    return N;
}
int32 FRun::Station()const
{
    if(InDetour())return Detour;
    if(Manifest.Stage==EStage::Lift)return Pad;
    if(!Manifest.Working())return INDEX_NONE;
    return Carrying?Link:Manifest.JobIndex();
}
FVector FRun::Target(const AField& F)const
{
    if(InDetour())return Site[Detour];
    if(Tender.Leg.Moving()||(Tender.Leg.Delivered()&&Manifest.Stage==EStage::Lift&&!Tender.Arrived))
        return Tender.Target(F,*this);
    const int32 TrackId=Find(F,Hunting?Quarry:Ward);
    if(TrackId!=INDEX_NONE)return F.Bots[TrackId].Pos;
    const int32 K=Station();
    return Site[K<0?Pad:K];
}
float FRun::Progress()const
{
    if(InDetour())return BonusTime/2.3f;
    if(Tender.Leg.Moving())return (Tender.Leg.Done+Tender.Work)/Tender.Leg.Count;
    if(Manifest.Working())return Hunting?0.f:Charge/Channel(Job());
    return Manifest.Stage==EStage::Lift?Manifest.Hold/Route.Hold:0.f;
}

bool OpenSite(const AField& F,FVector Place,double Radius)
{
    if(!F.Nav.Connected(Place)||FMath::Abs(Place.Z)>1.||Highline::Reserved(F.Nav.Spans,Place,90.))return false;
    if(Radius>0)
    {
        const FVector X(Radius,0,0),Y(0,Radius,0);
        if(!F.Nav.Walkable(Place+X)||!F.Nav.Walkable(Place-X)||
           !F.Nav.Walkable(Place+Y)||!F.Nav.Walkable(Place-Y))return false;
    }
    return Clear(F,Place+FVector(0,0,18),Place+FVector(0,0,195));
}

// Draw from the district's authored sites and openings in the actual flood.
// Reserve the widest landing first. Prefer a different quarter for each job.
// Never install a site into a disconnected courtyard just to satisfy spacing.
static void Locate(AField& F,FRun& Run)
{
    F.Nav.Update(F.GetActorLocation());
    TArray<FVector> Places;
    Places.Reserve(160);
    auto Try=[&](FVector At,double Radius)
    {
        At=F.Nav.OnFloor(At);
        if(!OpenSite(F,At,Radius))return;
        for(const auto& S:F.Supplies)if(FVector::DistSquared2D(S.Pos,At)<165.*165.)return;
        for(const auto& Other:Places)if(FVector::DistSquared2D(At,Other)<365.*365.)return;
        Places.Add(At);
    };
    for(auto At:FluxObjectiveSites(F.GetWorld()))Try(At,95);
    for(auto At:FluxSurveySites(F.GetWorld()))Try(At,80);
    for(int I=0;I<400&&Places.Num()<128;++I)
    {
        const double Radius=Run.Random.FRandRange(1950.f,8100.f);
        Try(FRotator(0,Run.Random.FRandRange(-180.f,180.f),0).Vector()*Radius,110);
    }
    if(Places.Num()<16)
    {
        for(int I=0;I<24;++I)Try(FluxSpawn(F.GetWorld(),I),0);
        for(int I=0;I<96;++I)Try(FVector(500+(I%6)*390,(I/6-8)*430,0),0);
    }
    TArray<int32,TInlineAllocator<Stations>> Picked;
    for(int32 K:{Pad,0,1,Link,Detour})
    {
        double Best=-1.e20;
        const double Preferred=K==Pad?5100.:K==0?3050.:K==Link?2850.:4200.;
        FVector Origin=FVector::ZeroVector;
        if(K==1||K==Detour)Origin=Run.Site[0];
        if(K==Link)Origin=Run.Site[Run.Route.Jobs[0]==EJob::Courier?0:1];
        for(const FVector& At:Places)
        {
            double Nearest=At.Size2D();
            for(int32 P:Picked)Nearest=FMath::Min(Nearest,FVector::Dist2D(Run.Site[P],At));
            if(Nearest<300.)continue;
            const double Gap=FVector::Dist2D(At,Origin);
            double Score=-FMath::Abs(Gap-Preferred)+Run.Random.FRandRange(0.f,650.f);
            Score-=FMath::Max(0.,2000.-Nearest)*5.;
            if(K==Pad)
            {
                if(OpenSite(F,At,285))Score+=2350.;
                // The centre and both fan banks need an open descent shaft.
                const FVector Side(0,210,0),Low(0,0,210),High(0,0,1375);
                if(Clear(F,At+Low,At+High)&&Clear(F,At+Side+Low,At+Side+High)&&
                    Clear(F,At-Side+Low,At-Side+High))Score+=5900.;
            }
            if(K==Detour)Score-=FMath::Abs(FVector::Dist2D(At,Run.Site[Pad])-3600.)*.52;
            if(Score>Best){Best=Score;Run.Site[K]=At;}
        }
        if(Best< -1.e18)
        {
            // The start avenue is guaranteed by BuildArena even in legacy yards.
            for(int I=1;I<=9;++I)
            {
                const FVector At=F.Nav.OnFloor(FVector(I*255,0,0));
                if(!F.Nav.Connected(At))continue;
                bool Taken=false;
                for(int32 P:Picked)Taken|=FVector::Dist2D(At,Run.Site[P])<224.;
                if(!Taken){Run.Site[K]=At;break;}
            }
        }
        Picked.Add(K);
    }
    Run.Tender.Plan(F,Run,Places);
}
// Switching classes mid-sortie should never turn an earlier class's bank
// into XP earned on this trip. The two snapshots are read only at the ends.
static int32 TotalClassXP(const UFluxSave& P)
{
    static_assert(FluxMastery::Full<MAX_int32/FluxClasses::Count);
    int32 Total=0;
    for(int32 Id=0;Id<FluxClasses::Count;++Id)Total+=P.Vocation.XP(Id);
    return Total;
}
void FRun::Build(AField& F)
{
    Wave=F.P->Wave;
    Patrol.Grade=PatrolRules::TierAt(Wave);
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("ClassicLifelinePressure")))Patrol.Grade=0;
#endif
    Route=Plan(uint32(F.LayoutSeed),Wave,F.P->LifelineLosses);
    Random.Initialize(int32(Route.Seed));
    Rank=Tier(F.P->LifelineFreight);
    StartKills=F.P->Kills;
    StartingClassXP=TotalClassXP(*F.P);
    ClassDelta=SkillBalance=EchoBalance=0;
    Life=Reinforcements(Rank)+int32(Road::Veteran(Wave)>=12);
    Manifest.Time=Route.Time;
    if(Rank>=1)Manifest.Power();
    // Suppress the ordinary scheduled Warden, weather card and endless surge.
    // Each Lifeline route has its own intercept after both jobs.
    F.Opening.Siege.Enabled=false;
    F.EnemyMotion.Active=true;
    F.HasBoss=true;F.BossPending=false;
    F.Left=0;F.NextBoss=Wave;F.BossType=Route.Boss;
    F.Anomaly=0;F.ToastTime=0;F.Spawn=0;F.GetCharacterMovement()->GravityScale=1.f;
    F.GetCharacterMovement()->JumpZVelocity=480.f;
    Locate(F,*this);
    for(int32 I=0;I<Stations;++I)
        if(I!=Link||Route.UsesLink())Gear[I].Build(F,Site[I],I,I<2?Route.Jobs[I]:EJob::Courier);
    for(int32 I=0;I<Wing;++I)
    {
        auto& A=Team[I];
        A.Hero=Officer(I,F.P->Hero);A.Ammo=Magazine(I);A.HP=A.Max=Health(I,Rank);
        A.Cadence=.32f+.17f*I;A.Skill=2.f+I;A.Grace=2.5f;
        FVector At(255.+I*105.,I==1?205.:-215.+I*180.,0.);
        if(!F.Nav.Connected(At))At=FVector(240.+I*110.,0,0);
        A.Feet=A.Anchor=F.Nav.OnFloor(At);
    }
    Animate(F);
    NextPair=2.1f;
    Say(TEXT("D-pad Right or M    /    Mission map"),6.f);
}
void FRun::Release()
{
    Tender.Release();
    for(auto& Peer:Team)Peer.Rig.Reset();
    for(auto& G:Gear)G.Reset();
}
void FRun::Arrival(AField& F,int32 Type,bool Leader)
{
    const int32 Old=F.Bots.Num();
    const int32 Host=Leader?Type:Road::Base(Type);
    if(Host<0)return;
    F.Left=1;
    {
        TGuardValue<int32> Ticket(Dispatch,Type);
        F.AddBot(Host);
    }
    F.Left=0;
    if(F.Bots.Num()==Old)return;
    FHostile& B=F.Bots.Last();
    ++Sent;
    if(!Leader&&Type<100)
    {
        B.Variant=Road::Variant(Wave,Issued);
        if(B.Variant)B.Max*=1.27f;
    }
    if(!Leader)++Issued;
    // Long careers already get level-scaled enemy health. Reserve time
    // for the lift by bounding the second multiplier for solo Wardens.
    if(Leader&&Wave>35)
        B.Max*=1.90f/(1.f+FMath::Min(4.f,.045f*(Wave-15)));
    const float Factor=Leader?1.14f+.025f*Route.Pressure:1.13f+.035f*Route.Pressure;
    B.Max*=Factor;B.HP=B.Max;
    if(Leader&&Tender.Leg.Count)
        B.HP=B.Max=FMath::Max(B.Max,RescueRoute::Endurance(Wave,F.P->Level));
    if(Patrol.Grade)
    {
        const float HealthFactor=Leader?PatrolRules::LeaderScale(Patrol.Grade):PatrolRules::TroopScale(Patrol.Grade);
        B.HP=B.Max=B.Max*HealthFactor;
    }
    if(Leader)Ward=B.Actor;
    const FVector Here=F.GetActorLocation();
    // Send the first landing rush down an open approach to the craft.
    // Entrants start outside the ring, in sight, with time to intercept.
    if(!Leader&&Manifest.Stage==EStage::Lift&&Aboard&&(Type==0||Type==2||Type==7))
    {
        const auto Dock=Site[Pad];
        const double Facing=F.GetControlRotation().Yaw;
        const double Shift=Random.FRandRange(-58.f,58.f);
        for(int32 Trial=0;Trial<17;++Trial)
        {
            const double Angle=Facing+Shift+(Trial%2?1.:-1.)*(Trial/2)*22.;
            const auto Spot=F.Nav.OnFloor(Dock+FRotator(0,Angle,0).Vector()*Random.FRandRange(1190.f,1720.f));
            if(FVector::DistSquared2D(Spot,Here)<1120.*1120.||!OpenSite(F,Spot,47.)||
               !FBreadcrumbPath::Straight(F.Nav,Dock,Spot)||
               !Clear(F,Spot+FVector(0,0,115),Here))continue;
            B.Prev=B.Pos=Spot;
            B.Actor->SetActorLocation(B.At(85));
            B.Attack=FMath::Max(B.Attack,1.15f);
            F.Flare(Spot+FVector(0,0,10),FLinearColor(1.86f,.41f,.12f),112,.49f,1,1.45f,true);
            break;
        }
    }
    if(!F.Nav.Connected(B.Pos)||FVector::DistSquared2D(B.Pos,Here)<1175.*1175.)
    {
        // Repair a legacy remote spawn while preserving the actor and AI.
        for(int32 I=0;I<22;++I)
        {
            const FVector D=FRotator(0,Random.FRandRange(0.f,360.f),0).Vector();
            const FVector Spot=F.Nav.OnFloor(Here+D*Random.FRandRange(1690.f,3300.f));
            if(!OpenSite(F,Spot,Leader?145.:48.))continue;
            B.Prev=B.Pos=Spot;
            if(B.Actor)B.Actor->SetActorLocation(B.At(85));
            break;
        }
    }
    F.Burst(B.At(85),Leader?18:5,true);
}
void FRun::Reinforce(AField& F,float Dt)
{
    const bool Lift=Manifest.Stage==EStage::Lift;
    if(Manifest.Stage==EStage::Warden&&!Tender.Leg.Moving()&&!Ward.IsValid())
    {
        Arrival(F,Route.Boss,true);
        if(Ward.IsValid())
        {
            Say(FString(TEXT("Intercept   /   "))+Highcourt::Name(F),3.2f);
            FluxSoundAtGain(F.GetWorld(),FarSound::Intercept,.63f);
            NextPair=3.9f;
            if(Patrol.Grade)ArmInterception(F,false);
        }
        return;
    }
    if(Patrol.Grade)
    {
        Patrol.NextRush=FMath::Max(0.f,Patrol.NextRush-Dt);
        Patrol.Guide=FMath::Max(0.f,Patrol.Guide-Dt);
        Links(F,Dt);
    }
    NextPair-=Dt;
    const int32 Limit=ThreatCap(Route.Pressure,Lift);
    if(NextPair>0||F.Bots.Num()>=Limit)return;
    const bool Fresh=Sent==0;
    const bool Ease=Patrol.Grade&&PatrolRules::Ease(Upright(),F.HP/F.P->MaxHP(),Recovery>0);
    const bool Hard=!Fresh&&(Assault>0||Road::Rule(Wave)==Road::Ambush||Road::Rule(Wave)==Road::Overrun);
    const bool Dock=Lift&&Aboard;
    const auto Style=!Patrol.Grade||Fresh||Ease?PatrolRules::EPattern::Column:
        PatrolRules::Pattern(Wave,Patrol.Bursts,Dock&&Patrol.NextRush<=0,Hard&&Assault>0);
    const int32 BaseCount=Fresh?4:Assault>0?3:Lift?2:1+int32(Random.FRand()<.5f);
    const int32 Count=Fresh?4:PatrolRules::BodyCount(Patrol.Grade,BaseCount,Hard,Ease,Dock);
    ++Patrol.Bursts;
    for(int32 K=0;K<Count&&F.Bots.Num()<Limit;++K)
    {
        int32 Type=Road::Seat(Wave,Issued,Random.GetUnsignedInt());
        if(Style==PatrolRules::EPattern::Boarding&&K==0)Type=(Patrol.Bursts&1)?7:0;
        else if(Style==PatrolRules::EPattern::Boarding&&K==1&&Patrol.Grade>=4&&(Patrol.Bursts&1))Type=0;
        else if(Lift&&Aboard&&K==0)Type=Assault==1?7:0;
        else if(Assault>0&&K==0&&Type<100)Type=Road::Group(Wave).Regular[4];
        // Keep space for ordinary combat and avoid two healers sustaining
        // each other. A guest always has a matching stock fallback host.
        if(Type>=100)
        {
            int32 Guests=0;
            for(const FHostile& Other:F.Bots)
                if(Other.Patrol.Kind||Other.Caravan.Kind||Other.Court.Kind||Other.Maneuver.Custom())++Guests;
            if(Guests>=2+int32(Wave>=11)+int32(Wave>=51))Type=Road::Base(Type);
        }
        if(Road::Base(Type)==10&&F.Bots.ContainsByPredicate([](const FHostile& B){return B.Type==10;}))Type=4;
        const int32 PreviousNum=F.Bots.Num();
        Arrival(F,Type);
        if(K<2&&Style!=PatrolRules::EPattern::Column&&F.Bots.Num()>PreviousNum)
            StagePair(F,F.Bots.Last(),Style,K);
    }
    if(Assault>0)--Assault;
    NextPair=Interval(Route.Pressure,Lift,Manifest.Side)*Road::Pace(Wave);
    if(Manifest.Stage==EStage::Warden&&!Tender.Leg.Moving())NextPair+=1.3f;
    if(!Fresh)NextPair*=PatrolRules::Gap(Patrol.Grade,Patrol.Bursts,Ease,Dock);
}
void FRun::Notify(AField& F,const FHostile& B)
{
    if(!Manifest.Running())return;
    if(Patrol.Grade)RecordDown(B);
    if(Intruder.Get()==B.Actor)Intruder.Reset();
    if(Tender.Patrol.Get()==B.Actor)Tender.Patrol.Reset();
    if(Tender.Blocker.Get()==B.Actor)Tender.Blocker.Reset();
    Threats.RemoveAllSwap([&](const FThreat& T){return T.Shooter.Get()==B.Actor;});
    if(Mark.Get()==B.Actor)
    {
        Mark.Reset();MarkTime=0;
        if(Order==EOrder::Focus){Order=EOrder::Rally;OrderTime=0;}
    }
    for(auto& A:Team)if(A.Personal.Target.Get()==B.Actor)A.ReleaseOrder();
    if(Hunting&&Quarry.Get()==B.Actor){Quarry.Reset();Hunting=false;Charge=1.f;}
    if(Ward.Get()==B.Actor&&Manifest.Intercept())
    {
        Ward.Reset();Optional=false;NextPair=1.f;Assault=1;
        FluxSoundAtGain(F.GetWorld(),FarSound::LiftReady,.72f);
        Say(TEXT("Lift unlocked. Board together for extra freight."),4.f);
        F.Flare(Site[Pad]+FVector(0,0,6),FLinearColor(.16f,2.f,1.f),450,.8f,1,1.8f,true);
    }
}
void FRun::Mission(AField& F,float Dt)
{
    const auto Feet=Floor(F);
    if(Tender.Leg.Started)Tender.Advance(F,*this,Dt);
    if(CanDetour())
    {
        if(Close(F,Feet,Site[Detour],Pickup))
        {
            BonusTime+=Dt;
            if(BonusTime>=2.3f&&Manifest.Bonus())
            {
                Optional=false;BonusTime=0;Assault=2;NextPair=0;
                F.Burst(Site[Detour]+FVector(0,0,85),22,true);
                Say(TEXT("Prism loaded   +3 freight    /    Pursuit inbound"),3.f);
                FluxSoundAtGain(F.GetWorld(),FarSound::Detour,.62f);
            }
        }
        else BonusTime=FMath::Max(0.f,BonusTime-Dt);
    }
    if(Manifest.Working())
    {
        const auto Kind=Job();
        const int32 Id=Carrying?Link:Manifest.JobIndex();
        const FVector At=Site[Id];
        const bool Near=Close(F,Feet,At,Kind==EJob::Beacon?Reach:Pickup);
        if(Kind==EJob::Beacon&&Near)
        {
            int32 OnSite=0;
            for(const auto& A:Team)if(A.Up()&&Close(F,A.Feet,At,Reach+120))++OnSite;
            Charge+=Dt*(1.f+Road::BeaconBoost(Wave)*OnSite);
        }
        if(Kind==EJob::Courier&&Near)
        {
            if(!Carrying)
            {
                Carrying=true;Optional=false;Assault=1;NextPair=.5f;
                F.Burst(At+FVector(0,0,70),15,true);
                Say(TEXT("Cell in pack    /    Carry it to the socket"));
            }
            else Charge=1.f;
        }
        if(Kind==EJob::Listen)
        {
            const FVector Sensor=At+FVector(0,0,116);
            const auto Origin=F.Eye->GetComponentLocation();
            const auto Line=Sensor-Origin;
            const double Along=FVector::DotProduct(Line,F.GetControlRotation().Vector());
            const double Tolerance=FMath::Clamp(Along*.11,83.,220.);
            const bool Aimed=Along>0&&Line.Size()<=2200.&&Line.SizeSquared()-Along*Along<Tolerance*Tolerance;
            if(Aimed&&F.Aim>.45f&&Clear(F,Origin,Sensor))Charge+=Dt;
            else Charge=FMath::Max(0.f,Charge-Dt*.24f);
        }
        if(Kind==EJob::Hunt&&Near&&!Hunting&&Charge<1)
        {
            const int32 Before=F.Bots.Num();
            Arrival(F,Wave<6?16:Road::Lead(Wave,1));
            if(F.Bots.Num()>Before)
            {
                auto& B=F.Bots.Last();
                B.HP=B.Max=B.Max*(Wave<6?2.25f:1.4f);
                B.Marked=12.f;Quarry=B.Actor;Hunting=true;Optional=false;
                Say(TEXT("Trace locked    /    Intercept the courier"));
            }
        }
        if(Charge>=Channel(Kind))
        {
            const EStage Current=Manifest.Stage;
            if(Manifest.Complete(Current))
            {
                Carrying=false;Charge=0;Hunting=false;Optional=false;
                F.Burst(At+FVector(0,0,100),18,true);
                F.HP=FMath::Min(F.P->MaxHP(),F.HP+.12f*F.P->MaxHP());
                if(Current==EStage::First)Say(TEXT("Job complete    /    Prism detour on the map"));
                else if(Tender.Leg.Count)Tender.Begin(F,*this);
                else Say(TEXT("Both jobs complete    /    Intercept inbound"));
                FluxSoundAtGain(F.GetWorld(),Current==EStage::First?FarSound::FirstJob:FarSound::SecondJob,.67f);
            }
        }
    }
    if(Manifest.Stage!=EStage::Lift)return;
    Aboard=Close(F,Feet,Site[Pad],Board)&&(!Tender.Leg.Started||Tender.Arrived);
    Contested=false;
    const auto Previous=Intruder;
    Intruder.Reset();
    double Best=1.e20;
    for(const auto& B:F.Bots)
    {
        if(B.HP<=0||!Close(F,B.Pos,Site[Pad],Block))continue;
        Contested=true;
        if(!Aboard)break;
        // A hidden enemy still contests the ring. Reveal a threat only
        // with clear sight. Prefer the previous target in a close tie.
        if(B.Cloaked)continue;
        const double Score=FVector::Dist2D(B.Pos,Feet)-(Previous.Get()==B.Actor?50.:0.);
        if(Score>=Best||!Clear(F,F.GetPawnViewLocation(),Wildhunt::Aim(B)))continue;
        Best=Score;Intruder=B.Actor;
    }
    if(Previous!=Intruder&&Intruder.IsValid())Team[1].Think=0;
    if(Aboard&&!Extracting)
    {
        Optional=false;Extracting=true;Assault=2;NextPair=.15f;
        // Brace against the approach once. Turning the camera to scan a
        // flank must not send the whole team running across the sightline.
        Approach=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
        double Nearest=1700.*1700.;
        for(const auto& B:F.Bots)
        {
            const auto D=B.Pos-Site[Pad];
            if(B.HP<=0||B.Cloaked||D.SizeSquared2D()<1.||D.SizeSquared2D()>=Nearest||
                !Clear(F,Site[Pad]+FVector(0,0,130),Wildhunt::Aim(B)))continue;
            Nearest=D.SizeSquared2D();Approach=D.GetSafeNormal2D();
        }
        if(Order==EOrder::Rally){Order=EOrder::Cover;OrderTime=Route.Hold+10.f;}
        Say(TEXT("Lift descending    /    Keep the ring clear"),3.f);
        FluxSoundAtGain(F.GetWorld(),FarSound::LiftDescend,.72f);
    }
    bool Alert=Recovery>0||Patrol.Raiders[0].Source.IsValid()||Patrol.Raiders[1].Source.IsValid();
    for(const auto& Peer:Team)Alert|=Peer.Down();
    LanceTip.Step(Dt,Aboard&&Contested,Intruder.IsValid(),Alert||Choosing||Patrol.Active()>0,
        Manifest.OrderCharge,StrikeCD,Pulse,Recharge(Wave,Manifest.OrderCharge,Radio),Aboard);
    if(Manifest.Depart(Dt,Route.Hold,Aboard,Contested)||Manifest.Hold>0)BonusTime=0;
}
void FRun::Animate(AField& F)
{
    const int32 Main=Station();
    for(int32 I=0;I<Stations;++I)
    {
        const bool Show=I==Pad?Manifest.Stage==EStage::Lift:
          I==Detour?CanDetour():I==Link?Carrying:
          Manifest.Working()&&!Carrying&&!Hunting&&I==Manifest.JobIndex();
        Gear[I].Pose(F.Age,Show,I==Main,I==Pad,Manifest.Hold/Route.Hold);
    }
}
void FRun::Settle(AField& F)
{
    if(F.Dead||F.Clear||Manifest.Running())return;
    const bool Win=Manifest.Reason==EEnd::Lift;
    ClassDelta=FMath::Max(0,TotalClassXP(*F.P)-StartingClassXP);
    const auto BuildCode=F.P->CallingBuild();
    SkillBalance=FMath::Max(0,F.P->ClassPoints()-FluxClasses::Spent(BuildCode));
    EchoBalance=FMath::Max(0,FluxClasses::EchoPoints(F.P->ClassRank())-FluxClasses::Used(BuildCode));
    Spared=Together(F);
    F.Firing=false;F.Magic.EndPack();F.Wait=5.8f;F.ToastTime=F.BossReportTime=0;
    F.Clear=Win;F.Dead=!Win;F.GetCharacterMovement()->StopMovementImmediately();
    if(Win)
    {
        auto& Save=*F.P;
        Reward=Pay(Manifest,Spared,Route.Pressure);
        Reward.Freight+=Road::Risk(Wave);
        Reward.Alloy+=9*Road::Risk(Wave);
        Reward.Mastery+=35*Road::Risk(Wave);
        Save.LifelineFreight=Bump(Save.LifelineFreight,Reward.Freight);
        Save.GrantAlloy(Reward.Alloy);
        Save.AwardMastery(Reward.Mastery);
        F.Ward.Advance(F);
        const int32 First=Save.Advance();
        const int32 Extra=Manifest.Side?Save.RollLoot(true,VaultTrail::ESource::Chapter):INDEX_NONE;
        const int32 Commander=Road::Final(Wave)?Save.RollLoot(true,VaultTrail::ESource::Chapter):INDEX_NONE;
        const int32 Best=Commander>=0?Commander:Extra>=0?Extra:First;
        if(Best>=0&&Best<Save.GunCount())Receipt=Save.Gun(Best).Name;
        F.FinalBounty=Save.CloseTempest(false);
        FluxSoundAtGain(F.GetWorld(),FarSound::Extract,.84f);
    }
    else
    {
        F.P->LifelineLosses=Bump(F.P->LifelineLosses,1);
        FluxSoundAtGain(F.GetWorld(),FarSound::CargoLost,.81f);
    }
    F.Store();F.SavePending=false;
}
void FRun::Step(AField& F,float Dt)
{
    if(!Manifest.Running()||F.Clear||F.Dead||!F.Ready||Dt<=0)return;
    CalloutTime-=Dt;
    if(F.GetActorLocation().Z< -300)Manifest.Finish(EEnd::Fall);
    else Manifest.Clock(Dt);
    if(Manifest.Running()&&F.HP<=0&&Recovery<=0)
    {
        if(Upright()&&Life>0)
        {
            --Life;Recovery=7.f;Reviving=0;F.Firing=false;
            Order=EOrder::Rally;OrderTime=MarkTime=0;Mark.Reset();Recall();
            F.GetCharacterMovement()->StopMovementImmediately();
            FluxSoundAtGain(F.GetWorld(),FarSound::OperatorDown,.77f);
            Say(TEXT("Operator down    /    Squad recovering"),3.f);
        }
        else Manifest.Finish(EEnd::Wipe);
    }
    if(Manifest.Running())
    {
        if(Recovery>0)
        {
            Recovery-=Dt;
            F.HP=0;F.Evade=.3f;
            if(Recovery<=0||!Upright())Manifest.Finish(EEnd::Wipe);
        }
        if(Manifest.Running())
        {
            StrikeStep(F,Dt);
            Flight(F,Dt);
            if(Recovery>0)F.HP=0;
            if(Recovery<=0&&F.HP>0)Mission(F,Dt);
            if(Manifest.Running())Reinforce(F,Dt);
            Animate(F);
        }
    }
    if(!Manifest.Running())Settle(F);
}
}

bool FLifeline::Wheel()const{return Live.IsValid()&&Live->Choosing;}
bool FLifeline::HoldsView()const{return Live.IsValid()&&Live->Armed&&Live->OnPad;}
void FLifeline::InterruptRadio(AField& F)
{
    // The device handoff can suspend the whole tick before Input sees
    // the release edge. Nothing armed may survive into a resumed frame.
    if(!Live||(!Live->Armed&&!Live->Choosing))return;
    if(Live->Choosing&&Live->OnPad)
    {
        F.PadFeel.BlockLook=true;
        if(F.P&&F.P->Edges.Layout!=0)
        {
            F.Blades.WaitRelease=true;
            F.Blades.Repeating=false;
            F.Blades.Buffered=0;
        }
    }
    Live->Armed=Live->Choosing=false;
}
bool FLifeline::Track(int32 Role,FVector& Position,bool& IsDown,bool& Ordered)const
{
    Position=FVector::ZeroVector;
    IsDown=false;Ordered=false;
    if(!Live||!Live->Manifest.Running()||Role<0||Role>=LifelineOps::Wing)return false;
    const auto& Ally=Live->Team[Role];
    if(!Ally.Up()&&!Ally.Down())return false;
    Position=Ally.Feet;
    IsDown=Ally.Down();
    Ordered=Ally.Up()&&Ally.Personal.Active();
    return true;
}
void FLifeline::Reset(AField&)
{
    if(Live)Live->Release();
    Live.Reset();
}
bool FLifeline::Begin(AField& F)
{
    if(!F.P||F.P->JourneyId!=FluxJourney::Lifeline||F.Practice||F.Proof.Active)return false;
    Reset(F);
    Live=MakeShared<LifelineOps::FRun>();
    Live->Build(F);
    return true;
}
bool FLifeline::Input(AField& F,APlayerController& PC,float Dt){return Live&&Live->Input(F,PC,Dt);}
bool FLifeline::Engage(AField& F,FHostile& B,float Dt){return Live&&Live->Engage(F,B,Dt);}
void FLifeline::Down(AField& F,const FHostile& B){if(Live)Live->Notify(F,B);}
void FLifeline::Tick(AField& F,float Dt){if(Live)Live->Step(F,Dt);}
FVector FLifeline::Target(const AField& F)const{return Live?Live->Target(F):F.GetActorLocation();}
void FLifeline::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const{if(Live)Live->Paint(HUD,F,Canvas);}
void FLifeline::Map(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const{if(Live)Live->Chart(HUD,F,Canvas);}
