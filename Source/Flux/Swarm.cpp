#include "Swarm.h"
#include "Field.h"
#include "Highcourt.h"
#include "Campaign.h"
#include "AudioFX.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace SwarmOps
{
static bool Crossable(const FFluxNav& Grid,FVector From,FVector To)
{
    if(Grid.Layered())return Grid.Line(From,To);
    // The two-sheet line routine is defined only on overlapping decks.
    // Check the ordinary floor at less than half-cell spacing elsewhere.
    FVector Prev=From;
    for(int I=1;I<=14;++I)
    {
        const auto Q=Grid.OnFloor(From+(To-From)*(I/14.));
        if(!Grid.Walkable(Q)||FMath::Abs(Prev.Z-Q.Z)>30.)return false;
        Prev=Q;
    }
    return true;
}
static bool Open(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,
        FCollisionQueryParams(NAME_None,false,&F));
}
static bool Safe(AField& F,FVector Point,bool Boss,bool Relax=false)
{
    const auto& N=F.Nav;
    if(!N.Connected(Point)||Highline::Reserved(N.Spans,Point))return false;
    if(FVector::DistSquared2D(Point,F.GetActorLocation())<FMath::Square(Boss?2000.:1800.))return false;
    for(const auto& B:F.Bots)
        if(FVector::DistSquared2D(Point,B.Pos)<FMath::Square(Boss||B.Boss()?385.:245.))return false;
    if(!Relax)
    {
        // Don't place large silhouettes inside a relief, under a deck or on
        // the narrow side of a doorway. Steering still uses stock pathing.
        const double R=Boss?185.:64.;
        for(FVector Delta:{FVector(R,0,0),FVector(-R,0,0),FVector(0,R,0),FVector(0,-R,0)})
            if(!N.Walkable(Point+Delta))return false;
    }
    return true;
}
static const FHostile* BossOf(const AField& F)
{
    return F.Bots.FindByPredicate([](const FHostile& B){return B.HP>0&&B.Boss();});
}
static bool Connection(AField& F,const FHostile& Chief,const AActor* Ward,FVector& A,FVector& B)
{
    if(!Ward||Chief.HP<=0||Chief.Stun>0)return false;
    const auto* G=F.Bots.FindByPredicate([Ward](const FHostile& U){return U.Actor==Ward;});
    if(!G||G->HP<=0||G->Stun>0||G->Cloaked||FMath::Abs(Chief.Pos.Z-G->Pos.Z)>165.)return false;
    A=G->At(110);B=Chief.At(94);
    return FVector::DistSquared(A,B)<1650.*1650.&&Open(F,A,B);
}
static void Strip(AField& F,TWeakObjectPtr<UStaticMeshComponent>& Handle,FVector A,FVector B,
    float Width,int32 Paint)
{
    auto* Part=Handle.Get();
    if(!Part)
    {
        Part=F.Sprite(Paint,A,FVector(1));Handle=Part;
    }
    const auto D=B-A;
    Part->SetWorldLocationAndRotation((A+B)*.5,D.Rotation());
    Part->SetWorldScale3D(FVector(D.Size(),Width,Width)*.01);
}
static void Hide(AField& F,TWeakObjectPtr<UStaticMeshComponent>& Handle)
{
    if(auto* Part=Handle.Get())F.Recycle(Part);
    Handle.Reset();
}
}

bool FSwarmRun::Active(const AField& F)
{
    return F.P&&F.P->JourneyId==2&&!F.Practice&&!F.Proof.Active;
}

bool FSwarmRun::Resting(const AField& F)const
{
    return Clock.Rest&&Active(F)&&F.Bots.IsEmpty();
}

void FSwarmRun::Reset(AField& F)
{
    Unlink(F);Markers(F,false);*this=FSwarmRun{};
}

void FSwarmRun::Begin(AField& F)
{
    District=F.P->Wave;
    Kind=Endless::Front(uint32(F.Seed),District,0);
    // Left always counts *all* remaining regulars across the three fronts.
    // Hold the native boss latch until the signalled third-surge deployment.
    F.Left=F.Opening.Siege.Enabled?3*FluxSiege::Front(District):Endless::Horde(District);
    F.BossPending=true;
    F.Spawn=District<=10?.62f:1.65f;
}

bool FSwarmRun::Mark(AField& F,bool Boss,int32 Ahead)
{
    const int32 Slot=Emitted+Ahead;
    const FVector Here=F.GetActorLocation();
    const auto* Anchor=Clock.Finale?SwarmOps::BossOf(F):nullptr;
    const uint32 Ticket=Endless::Shuffle(uint32(F.Seed)^uint32(District)*107u^
        uint32(Slot+1)*131u^uint32(Routes)*23u);
    const double Yaw=F.GetControlRotation().Yaw;
    const double Side=((Clock.Issued+Ahead)&1)?1.:-1.;
    const double Fan=Kind==Endless::Cross?64.:Kind==Endless::Wing?51.:Kind==Endless::Rush?21.:36.;
    const bool Opener=!Boss&&District<=10&&Clock.Surge==0&&Slot<5;
    // Let the first arrivals show the player where the action is. Preserve
    // each front's spacing, then widen to its usual flanking routes.
    const double Spread=Kind==Endless::Rush?10.:Kind==Endless::Siege?9.:Kind==Endless::Wing?13.:12.;
    const double Turn=Opener?(Slot<3?Spread:Spread*2.):Fan;
    const double Heading=Yaw+(Boss||Slot==0?0.:Side*Turn);
    auto Try=[&](FVector Point,bool Clear,bool Relax=false)
    {
        Point.Z=0;
        Point=F.Nav.OnFloor(Point);
        if(!SwarmOps::Safe(F,Point,Boss,Relax))return false;
        for(int32 Gate=0;Gate<Ahead;++Gate)
        {
            if(FVector::DistSquared2D(Gates[Gate],Point)<FMath::Square(355.))return false;
            const double Facing=(Gates[Gate]-Here).GetSafeNormal2D()|(Point-Here).GetSafeNormal2D();
            if(!Relax&&Facing>.997)return false;
        }
        if(Clear&&!SwarmOps::Open(F,Here,Point+FVector(0,0,110)))return false;
        Portal=Point;
        return true;
    };
    // First escort tries to support the chief from its flank.
    if(Anchor&&!ScreenCount&&District>=4)
    {
        for(int I=0;I<8;++I)
        {
            const FVector Spot=Anchor->Pos+FRotator(0,Yaw+90.+45.*I,0).Vector()*600.;
            if(Try(Spot,false)&&SwarmOps::Open(F,Anchor->At(94),Portal+FVector(0,0,110)))return true;
        }
    }
    const double Range=Boss?2420.:Endless::Radius(Kind);
    if(Opener){
        for(double Offset:{0.,-3.,4.,-6.,8.,-10.,12.}){
            const FVector Ray=FRotator(0,Heading+Side*Offset,0).Vector();
            const bool Hidden=F.Bots.ContainsByPredicate([&](const FHostile& Other){
                return FVector::DotProduct((Other.Pos-Here).GetSafeNormal2D(),Ray)>.995;
            });
            if(Hidden)continue;
            for(double Radius:{Range,Range+340.,1940.,2360.,2860.}){
                if(Try(Here+Ray*Radius,true))return true;
            }
        }
    }
    for(int I=0;I<18;++I)
    {
        const int J=I%2?-(I+1)/2:I/2;
        const double Radius=Range+(I?int(Endless::Shuffle(Ticket+I)%820u)-220:0);
        const double Angle=Heading+J*(I<7?14.:20.);
        if(Try(Here+FRotator(0,Angle,0).Vector()*Radius,I<5))return true;
    }
    for(int I=0;I<24;++I)
        if(Try(FluxSpawn(F.GetWorld(),int32((Ticket%24+I)%24)),false))return true;
    // Rare edge or cramped room: use the same connected escape flood as
    // doorway recovery. Never trade arrival distance for spawn throughput.
    FVector Exit;
    if(F.Nav.EscapeCell(Here,Exit)&&Try(Exit,false,true))return true;
    for(int I=0;I<24;++I)
        if(Try(FluxSpawn(F.GetWorld(),I),false,true))return true;
    ++Routes;
    return false;
}

void FSwarmRun::Arrive(AField& F,FHostile& Bot)
{
    Bot.Prev=Bot.Pos=Portal;
    const bool Visible=SwarmOps::Open(F,F.GetActorLocation(),Bot.At(110));
    Bot.Attack=FMath::Max(Bot.Attack,Bot.Boss()?1.65f:Visible?1.52f:1.05f);
    Bot.Turn=(F.GetActorLocation()-Portal).Rotation().Yaw;
}

void FSwarmRun::Release(AField& F)
{
    const bool Escort=Clock.Finale;
    Endless::FCensus Count;
    for(const auto& B:F.Bots)if(!B.Boss())Count.Add(B.Type);
    ActorType=Chief?F.BossType:Endless::Role(uint32(F.Seed),District,Clock.Surge,Clock.Issued,Escort,Count);
    if(Chief)
    {
        F.BossPending=false;
        ++F.Left; // AddBot consumes one entry from the queue.
    }
    // Stock constructors, XP, variants, elite appointments and kill paths.
    Issuing=true;
    F.AddBot(Chief||Escort?ActorType:-1);
    Issuing=false;
    if(Flight.Pending()&&!Chief&&!Escort&&!F.Bots.IsEmpty())
    {
        auto& Line=F.Bots.Last();
        if(!Line.Boss()&&!Line.Principal())
        {
            const float Ratio=SwarmFlow::LineStrength(Clock.Surge,District,F.P->Level);
            Line.Max*=Ratio;
            Line.HP*=Ratio;
        }
    }
    Pending=false;++Emitted;Routes=0;
    Peak=FMath::Max(Peak,F.Bots.Num());
    if(Chief)
    {
        Clock.Finale=true;
        F.Spawn=1.65f;
        return;
    }
    ++Clock.Issued;
    if(Escort&&District>=4&&!ScreenCount&&SwarmOps::BossOf(F)&&!F.Bots.IsEmpty())
    {
        const auto& NewGuard=F.Bots.Last();
        FVector A,B;
        if(SwarmOps::Connection(F,*SwarmOps::BossOf(F),NewGuard.Actor,A,B))
        {
            Guard=NewGuard.Actor;Linked=true;++ScreenCount;GuardTime=6;
            Link(F,0);
            if(Linked)FluxSoundAtGain(F.GetWorld(),405,.60f);
        }
    }
    F.Spawn=Endless::Cadence(District,Kind,Clock.Issued,Escort);
    if(F.Opening.Siege.Enabled&&!Escort)
    {
        const int Batch=FluxSiege::Front(District)/3;
        F.Spawn=FluxSiege::Delay(Clock.Issued);
        if(Clock.Issued%Batch==0&&Clock.Issued<3*Batch)
        {
            F.Spawn=4.5f;
            F.Message(FString::Printf(TEXT("NEXT WAVE   /   %d OF 9"),3*Clock.Surge+Clock.Issued/Batch+1),10);
        }
    }
    else if(!F.HasBoss&&!Escort)F.Spawn=F.Orders.State.NextArrival(F.Spawn);
}

void FSwarmRun::Unlink(AField& F)
{
    SwarmOps::Hide(F,Tether);
    Guard.Reset();Linked=false;GuardTime=0;
}

void FSwarmRun::Link(AField& F,float Dt)
{
    if(!Linked)return;
    const auto* Boss=SwarmOps::BossOf(F);
    GuardTime-=Dt;
    FVector A,B;
    if(GuardTime<=0||!Boss||!SwarmOps::Connection(F,*Boss,Guard.Get(),A,B))
    {
        Unlink(F);
        return;
    }
    SwarmOps::Strip(F,Tether,A,B,4.2f,0);
}

float FSwarmRun::Screen(AField& F,const FHostile& Bot,float Incoming)
{
    FVector A,B;
    if(Linked&&Active(F)&&Bot.Boss())
    {
        // Recheck at damage time. A stun, death or loss of sight ends the
        // link immediately, including subsequent pellets in the same shot.
        if(SwarmOps::Connection(F,Bot,Guard.Get(),A,B))return Incoming*.8f;
        Unlink(F);
    }
    return Incoming;
}

void FSwarmRun::Markers(AField& F,bool Visible)
{
    for(int I=0;I<2;++I)
    {
        if(!Visible)
        {
            for(auto& Part:Sign[I])SwarmOps::Hide(F,Part);
            continue;
        }
        // One plus sign and one lightning bolt. Both read in silhouette.
        const auto Facing=(F.GetActorLocation()-Pad[I]).GetSafeNormal2D();
        const FVector Side(Facing.Y,-Facing.X,0);
        const auto Up=FVector::UpVector;
        auto Draw=[&](int Slot,FVector A,FVector B,float Width)
        {
            SwarmOps::Strip(F,Sign[I][Slot],Pad[I]+A,Pad[I]+B,Width,I?0:4);
        };
        const double Radius=59.;
        Draw(0,Side*Radius+Up*6.,Facing*Radius+Up*6.,5);
        Draw(1,Side*Radius+Up*6.,-Facing*Radius+Up*6.,5);
        Draw(2,-Side*Radius+Up*6.,Facing*Radius+Up*6.,5);
        Draw(3,-Side*Radius+Up*6.,-Facing*Radius+Up*6.,5);
        const FVector H=Up*(106.+FMath::Sin(F.Age*3.)*4.);
        if(!I)
        {
            Draw(4,H-Up*27.,H+Up*27.,10);
            Draw(5,H-Side*27.,H+Side*27.,10);
        }
        else
        {
            Draw(4,H+Side*12.+Up*29.,H-Side*13.,8);
            Draw(5,H-Side*13.,H+Side*13.,8);
            Draw(6,H+Side*13.,H-Side*12.-Up*29.,8);
        }
    }
}

void FSwarmRun::Supply(AField& F,int32 Side)
{
    if(Choice)return;
    Choice=Side;
    const float Max=F.P->MaxHP();
    if(Side==1)
    {
        F.HP=FMath::Min(Max,F.HP+Max*.42f);
        F.Shield=FMath::Max(F.Shield,.27f*Max);
    }
    else
    {
        F.Magic.Mana=F.Magic.MaxMana;
        for(float& Timer:F.Magic.Cooldown)Timer=FMath::Max(0.f,Timer-6.f);
        F.HeroCD=FMath::Max(0.f,F.HeroCD-6.f);
        // Don't invoke an artificial reload effect or grant a free extra
        // action to a weapon whose reload animation is already in flight.
        if(F.Reload<=0)
        {
            F.Ammo=F.P->Magazine();
            F.Mags.Add(F.P->Equipped,F.Ammo);
        }
    }
    ++Claims;
    Markers(F,false);
    F.Flare(Pad[Side-1]+FVector(0,0,75),Side==1?FLinearColor(.22f,1.9f,.68f):FLinearColor(2.f,1.f,.15f),98,.25f,1);
    FluxSoundAtGain(F.GetWorld(),Side==1?403:404,.75f);
    Clock.Left=FMath::Min(Clock.Left,1.8f);
}

void FSwarmRun::Rest(AField& F,float Dt)
{
    const auto Here=F.GetActorLocation();
    if(!Placed&&Pulse<=0)
    {
        Pulse=.24f;
        const double Yaw=F.GetControlRotation().Yaw;
        // Search pairs of safe, directly reachable sites. Never put a
        // temporary upgrade through walls, on another deck or underfoot.
        for(double D:{342.,246.,196.})
        {
            for(double Offset:{0.,-55.,55.,-118.,118.,180.})
            {
                bool Pair=true;
                for(int I=0;I<2;++I)
                {
                    const FVector Aim=Here+FRotator(0,Yaw+Offset+(I?38.:-38.),0).Vector()*D;
                    const FVector Q=F.Nav.OnFloor(Aim);
                    Pad[I]=Q;
                    const FVector Feet=F.Nav.OnFloor(Here);
                    if(FMath::Abs(Here.Z-Q.Z-96.)>120.||
                       !F.Nav.Connected(Q)||!SwarmOps::Crossable(F.Nav,Feet,Q)||
                       !SwarmOps::Open(F,Here,Q+FVector(0,0,104))||
                       !SwarmOps::Open(F,Q+FVector(0,0,15),Q+FVector(0,0,146)))
                    {Pair=false;break;}
                }
                if(Pair){Placed=true;break;}
            }
            if(Placed)break;
        }
    }
    if(Placed&&!Choice)
    {
        if(Pulse<=0||!Sign[0][0].IsValid()){Markers(F,true);Pulse=.065f;}
        if(Clock.Left<6.28f)
        {
            for(int I=0;I<2;++I)
            {
                if(FVector::DistSquared2D(Here,Pad[I])<104.*104.&&
                    FMath::Abs(Here.Z-Pad[I].Z-96.)<83.&&
                    SwarmOps::Open(F,Here,Pad[I]+FVector(0,0,93)))
                {Supply(F,I+1);break;}
            }
        }
    }
    if(Clock.Advance(Dt))
    {
        Markers(F,false);
        F.Spawn=.82f;
        Kind=Endless::Front(uint32(F.Seed),District,Clock.Surge);
        Choice=0;Placed=false;
        FluxSoundAtGain(F.GetWorld(),402,.52f);
    }
}

// Announce several safe portals in a single sight picture. Budget only
// regular seats. Never queue past a wave boundary, an escort or a resupply.
// A single game tick may spend at most one seat, even under a large hitch.
bool FSwarmRun::Pack(AField& F,float Dt)
{
    const int Reserve=Endless::Escort(District,F.HasBoss);
    const int Limit=Endless::Cap(District,Clock.Surge,false);
    if(!Flight.Pending())
    {
        if(Clock.Finale||Clock.CallBoss(F.Left,Reserve))return false;
        if(F.Spawn>SwarmFlow::Warning||F.Bots.Num()>=Limit)return true;
        const int Want=SwarmFlow::Request(uint32(F.Seed),Kind,District,Clock.Surge,Clock.Issued,
                                         F.Left,Limit,F.Bots.Num(),Reserve);
        if(Want<=0)return false;
        int Found=0;
        // Speculative positions only. Each new gate must clear every earlier
        // position, the player and the connected floor before the warning.
        for(;Found<Want;++Found)
        {
            if(!Mark(F,false,Found))break;
            Gates[Found]=Portal;
        }
        if(!Found){F.Spawn=.92f;return true;}
        Flight.Begin(Found);
        Pending=true;Chief=false;
        Signal=SwarmFlow::Warning;Pulse=0;Arrivals+=Found;
        Portal=Gates[0];
#if !UE_BUILD_SHIPPING
        ++Deployments;Largest=FMath::Max(Largest,Found);
#endif
        if(Found>=3)FluxSoundAtGain(F.GetWorld(),402,.19f);
    }
    else
    {
        const bool Due=Flight.Tick(Dt);
        Signal=FMath::Max(0.f,SwarmFlow::Warning-Flight.Age);
        if(Due&&F.Bots.Num()<Limit)
        {
            Portal=Gates[Flight.Next];
            const bool Allowed=SwarmOps::Safe(F,Portal,false,true);
            if(Allowed)
            {
#if !UE_BUILD_SHIPPING
                Earliest=FMath::Min(Earliest,Flight.Age);
                if(Flight.Accepted==0)++Leaders;
#endif
                Release(F);
            }
            else
            {
                ++Routes;
#if !UE_BUILD_SHIPPING
                ++Reroutes;
#endif
            }
            Flight.Advance(Allowed,Kind);
            Pending=Flight.Pending();
            if(!Pending)
            {
                const int Batch=SwarmFlow::Rank(District);
                const bool Boundary=Clock.Issued%Batch==0&&Clock.Issued<Batch*3;
                F.Spawn=SwarmFlow::Interval(District,Kind,Flight.Accepted,Boundary);
                if(Clock.CallBoss(F.Left,Reserve))F.Spawn=2.45f;
                return true;
            }
            Portal=Gates[Flight.Next];
        }
    }
    if(Pulse<=0)
    {
        const int Tone=Kind==Endless::Siege||Kind==Endless::Cross?3:0;
        for(int I=Flight.Next;I<Flight.Count;++I)
        {
            const FVector Ring=Gates[I]+FVector(0,0,12);
            const FVector View=(F.GetActorLocation()-Gates[I]).GetSafeNormal2D();
            const FVector Right(View.Y,-View.X,0);
            const double Wait=FMath::Max(0.,double(Signal))+(I-Flight.Next)*SwarmFlow::Spacing(Kind);
            const double Radius=44.+Wait*31.;
            for(double Side : {-1.,1.})
            {
                const FVector Hinge=Ring+Right*(Side*Radius);
                const FVector Top=Hinge+FVector(0,0,94.+(I==Flight.Next?21.:0.));
                F.TraceLight(Hinge,Top,Tone,4,.22f);
                F.TraceLight(Top,Top-Right*(Side*26.)-FVector(0,0,18),Tone,3,.22f);
            }
        }
        Pulse=.18f;
    }
    return true;
}

bool FSwarmRun::Step(AField& F,float Dt)
{
    if(!Active(F))return false;
    if(Clock.Done||F.Dead||F.HP<=0||F.Clear)return true;
    if(!Heard&&F.Ready){Heard=true;FluxSoundAtGain(F.GetWorld(),402,.52f);}
    Pulse-=Dt;
    Link(F,Dt);
    if(Clock.Rest)
    {
        Rest(F,Dt);
        return true;
    }
    const int Quota=F.Opening.Siege.Enabled?FluxSiege::Front(District):Endless::Quota(District,Clock.Surge);
    if(Clock.AtBreak(Quota))
    {
        if(F.Bots.IsEmpty())
        {
            Clock.BeginRest();Pulse=0;Choice=0;Placed=false;
            Rest(F,0);
        }
        return true;
    }
    if(Clock.Finale&&F.Left<=0)return true;
    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicGatePacks"));
    if(!Original&&F.Opening.Siege.Enabled&&!Clock.Finale&&Pack(F,Dt))return true;
    if(F.Bots.Num()>=Endless::Cap(District,Clock.Surge,Clock.Finale))return true;
    if(!Pending)
    {
        Chief=Clock.CallBoss(F.Left,Endless::Escort(District,F.HasBoss));
        if(Chief&&F.Bots.Num()>2)return true;
        const float Warning=Chief?1.18f:.42f;
        if(F.Spawn>Warning)return true;
        if(!Mark(F,Chief)){F.Spawn=.72f;return true;}
        Pending=true;
        // Even after a capacity stall a fresh tell always gets its full
        // exposure. Do not burst-deploy delayed arrivals into a single tick.
        Signal=Warning;Pulse=0;
        ++Arrivals;
        if(Chief)F.Message(FString(TEXT("INBOUND   /   "))+Highcourt::Name(F),16);
    }
    else Signal-=Dt;
    if(Pulse<=0)
    {
        const FVector Ring=Portal+FVector(0,0,12);
        const auto Side=(F.GetActorLocation()-Portal).GetSafeNormal2D();
        const FVector Right(Side.Y,-Side.X,0);
        const double R=(Chief?79.:45.)+FMath::Max(0.f,Signal)*77.;
        for(double S:{-1.,1.})
        {
            const auto Q=Ring+Right*(R*S);
            F.TraceLight(Q,Q+FVector(0,0,Chief?188.:84.),Chief?3:0,4,.17f);
            F.TraceLight(Q,Q-Side*33.-Right*(S*23.),Chief?3:0,4,.17f);
        }
        Pulse=.14f;
    }
    if(Signal<=0&&F.Spawn<=0)
    {
        if(!SwarmOps::Safe(F,Portal,Chief,true))
        {
            // A dash can enter the announced space. Cancel and telegraph
            // again rather than materializing at the player's shoulder.
            Pending=false;F.Spawn=.45f;++Routes;
            return true;
        }
        Release(F);
    }
    return true;
}

void FSwarmRun::Award(AField& F)
{
    Unlink(F);
    Clock.Done=true;
    if(!Active(F)||!Clock.Finale||District!=F.P->Wave||
       !Endless::Eligible(District,F.P->SwarmPaidWave))return;
    F.P->SwarmBest=FMath::Max(District,F.P->SwarmBest);
    F.P->SwarmPaidWave=District;
    const int32 Before=F.P->Alloy;
    F.P->GrantAlloy(Endless::Pay(District,F.HasBoss));
#if !UE_BUILD_SHIPPING
    if(Deployments>0)
        UE_LOG(LogTemp,Display,TEXT("SwarmGates cleared sector=%d packs=%d largest=%d peak=%d started=%d moved=%d earliest=%.4f drops=%d left=%d"),
               District,Deployments,Largest,Peak,Leaders,Reroutes,Earliest,Emitted,F.Left);
#endif
    Gift=F.P->Alloy-Before;
}
