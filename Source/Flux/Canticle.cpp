#include "Canticle.h"
#include "CanticleFlight.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"

static_assert(Canticles::Schools==UFluxSave::SchoolCount);

namespace Canticles
{
static bool Live(const AField& F)
{
    return F.P&&F.Eye&&F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&((!F.Practice&&!F.Proof.Active)||F.Proof.PowersActive())&&
        !F.Proof.Leaving&&!F.AirGate.Open&&F.HP>0&&F.Wait<=0&&!F.Trek.Choosing(F)&&!F.Swarm.Resting(F);
}
static bool Exposed(AField& F,FVector From,const FHostile& B,FVector& To)
{
    if(!IsValid(B.Actor)||B.HP<=0||B.Cloaked||!ArcFlight::Exposed(F,From,B,To))return false;
    const auto Ray=To-From;
    return Ray.IsNearlyZero()||F.Squad.PanelHit(From,Ray.GetSafeNormal(),float(Ray.Size()))<0;
}
FVector Clip(AField& F,FVector From,FVector End,double Margin)
{
    const auto Ray=End-From;
    const double Range=Ray.Size();
    if(Range<.001)return From;
    const auto Unit=Ray/Range;
    FHitResult Wall;
    double Distance=Range;
    if(ArcFlight::Trace(F,From,End,Wall))Distance=Wall.bStartPenetrating?0.:Wall.Distance;
    const float Block=F.Squad.PanelHit(From,Unit,float(Distance));
    if(Block>=0)Distance=FMath::Min(Distance,double(Block));
    return Distance>=Range?End:From+Unit*FMath::Max(0.,Distance-Margin);
}
FVector Familiar(AField& F,double Time)
{
    const auto Center=F.Eye->GetComponentLocation();
    const auto Heading=FRotator(0,F.GetControlRotation().Yaw,0);
    const double Swing=F.Tune[6]<.5f?0.:FMath::Sin(Time*3.5);
    return Clip(F,Center,Center+Heading.RotateVector(FVector(216.+Swing*36.,-118.+Swing*26.,48.-Swing*17.)),46.);
}
}

void FCanticle::Power(AField& F)
{
    if(!Canticles::Live(F)||!Clock.Power(F.P->SpellSlot(0),F.P->SpellSlot(1),F.P->Hero))return;
    FluxSound(F.GetWorld(),1068+Clock.Lead);
}

bool FCanticle::Paid(AField& F,int32 School,float Damage,FVector Origin,FVector Aim,FVector Target)
{
    if(!Canticles::Live(F))return false;
    const auto Next=Clock.Paid(F.P->SpellSlot(0),F.P->SpellSlot(1),F.P->Hero,School,F.P->SpellMK(School));
    if(!Next.Live())return false;
    End();
    ++Releases;
    Verse=Next;
    // Snapshot mastery before this cast's XP, including the short banner
    // tail that outlives the lightning and lance animations.
    Answer=School+(Verse.Master?Canticles::Schools:0);
    Banner=1.65f;
    Strength=Damage;
    Mirrors=Verse.Mirrors();
    Eye=Origin;Direction=Aim;
    Right=FRotator(0,F.GetControlRotation().Yaw,0).RotateVector(FVector::RightVector);
    // Preserve the released aim, even if the primary spell kills its target
    // before the extra pulse. A moving ice focus uses the caster's feet.
    if(School==2)Target+=FVector(0,0,72);
    else if(School!=0&&ArcFlight::Acquire(F,Eye,Aim,4200.,Target)==INDEX_NONE)
        Target=Eye+Aim*1650.;
    Point=Canticles::Clip(F,Eye,Target,32.);
    Relay=Point;
    Ledge=Canticles::Clip(F,Point,Point+FVector(0,0,770),34.);
    Hawk=Canticles::Familiar(F,0.);
    if(Verse.From(2)||School==5)
    {
        const float Max=F.P->MaxHP();
        const float Gain=(Verse.From(2)?.10f:0.f)+(School==5?.12f:0.f);
        F.Shield=ArcFlight::ShieldGrant(F.Shield,Max*Gain,Max);
    }
    if(Verse.From(5))F.HeroCD=FMath::Max(0.f,F.HeroCD-2.f);
    if(Verse.From(6))Counter(F,2,false);
    Conjure(F);
    FluxSound(F.GetWorld(),1076+School);
    return true;
}

void FCanticle::End()
{
    for(auto& M:Art)ArcFlight::Release(M);
    Touched.Reset();
    Verse={};
    Step=Mirrors=0;
    Elapsed=GlowTime=0.;
    Rewarded=false;
}
void FCanticle::Clear()
{
    End();
    Counterpoint::Clear(Score);
    Clock.Reset();
    Answer=-1;Banner=0;
}

void FCanticle::Tick(AField& F,float Delta)
{
    if(F.Menu||!(Delta>0))return;
    if(!Canticles::Live(F))
    {
        if(Clock.Open()||Active()||Banner>0||Score)Clear();
        return;
    }
    Clock.Check(F.P->SpellSlot(0),F.P->SpellSlot(1),F.P->Hero);
    Clock.Advance(Delta);
    Banner=FMath::Max(0.f,Banner-Delta);
    if(Score)Counterpoint::Tick(F,Delta);
    if(!Active())return;
    Elapsed+=Delta;
    // Absolute deadlines give the same number of beats across frame rates.
    // Perform attacks here, after the paid spell consumes its target index.
    while(Step<Verse.Count()&&Elapsed+Canticles::Epsilon>=Verse.At(Step))
    {
        Pulse(F);
        ++Pulses;
        ++Step;
        if(!Active()||!Canticles::Live(F)){Clear();return;}
    }
    if(Elapsed>=Verse.Life()){End();return;}
    Show(F);
}

bool FCanticle::Contact(AField& F,int32 Index,FVector To,float Factor,float Slow)
{
    if(!F.Bots.IsValidIndex(Index)||!Canticles::Live(F))return false;
    auto& B=F.Bots[Index];
    const bool Boss=B.Boss();
    float Amount=Strength*Factor*Verse.Scale(Boss);
    if(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave)
        Amount=FMath::Min(Amount,FMath::Max(0.f,B.HP-1.f));
    if(!(Amount>0))return false;
    const TWeakObjectPtr<AActor> Owner=B.Actor;
    const bool CanPin=!Boss&&!B.Patrol.Kind;
    if(!F.Magic.Strike(F,Index,F.Magic.CanticlePayload,Amount,true))return false;
    // Strike can kill and swap-remove a hostile. Re-find it by identity.
    const int32 Still=ArcFlight::Find(F,Owner);
    if(Still!=INDEX_NONE&&CanPin)
    {
        auto& Pin=F.Bots[Still].Stun;
        Pin=FMath::Max(Pin,Slow+(Verse.From(0)?.28f:0.f));
    }
    if(!Rewarded)
    {
        Rewarded=true;
        if(Verse.From(3))F.HP=FMath::Min(F.P->MaxHP(),F.HP+F.P->MaxHP()*.06f);
        if(Verse.From(4))F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+12.f);
    }
    ++Hits;
    F.Flare(To,ArcFlight::Tint(Verse.Finish),101,.16f,1);
    return true;
}

void FCanticle::Shock(AField& F,FVector Center,float Range,float Factor,float Slow,bool Unique)
{
    // Snapshot up to twelve targets before applying damage. A kill can move
    // another victim into its array slot or add a reinforcement mid-pulse.
    TArray<TWeakObjectPtr<AActor>,TInlineAllocator<12>> List;
    for(const auto& B:F.Bots)
    {
        if((Unique&&Touched.Contains(B.Actor))||FVector::DistSquared(Center,Wildhunt::Body(B))>Range*Range)continue;
        FVector To;
        if(!Canticles::Exposed(F,Center,B,To))continue;
        List.Add(B.Actor);
        if(List.Num()==12)break;
    }
    for(const auto& Actor:List)
    {
        const int32 Index=ArcFlight::Find(F,Actor);
        FVector To;
        if(Index==INDEX_NONE||!Canticles::Exposed(F,Center,F.Bots[Index],To))continue;
        if(!Contact(F,Index,To,Factor,Slow))continue;
        if(Unique)Touched.Add(Actor);
        if(Verse.Finish==6)F.TraceLight(Center,To,3,2.f,.16f);
    }
}

void FCanticle::Ranged(AField& F,FVector From,FVector At,float Range,bool Once)
{
    int32 Best=INDEX_NONE;
    double Distance=Range*Range;
    FVector Target=From;
    for(int32 I=0;I<F.Bots.Num();++I)
    {
        const auto& B=F.Bots[I];
        if(Once&&Touched.Contains(B.Actor))continue;
        const double D=FVector::DistSquared(At,Wildhunt::Body(B));
        FVector To;
        if(D>=Distance||!Canticles::Exposed(F,From,B,To))continue;
        Best=I;Distance=D;Target=To;
    }
    if(Best==INDEX_NONE)return;
    if(Once)Touched.Add(F.Bots[Best].Actor);
    if(Verse.Finish==0)
    {
        F.Pyro.Arc(F,From,Target,1.05f,true);
        F.Motes.Emit(F,AetherFX::ECue::Spark,Target);
        Relay=Target;
    }
    else F.Motes.Emit(F,Verse.Finish==5?AetherFX::ECue::Mote:AetherFX::ECue::Bloom,Target);
    F.TraceLight(From,Target,Verse.Finish==0?1:3,2.6f,.16f);
    Contact(F,Best,Target,1.f,0.f);
}

void FCanticle::Counter(AField& F,int32 Count,bool Reflect)
{
    if(Count<=0)return;
    const auto Center=F.GetActorLocation();
    TArray<FVector,TInlineAllocator<5>> Screen;
    for(int32 I=F.Bolts.Num()-1;I>=0&&Screen.Num()<Count;--I)
    {
        const auto& B=F.Bolts[I];
        if(B.StitchProtected||B.Life<=0||FVector::DistSquared(Center,B.Pos)>520.*520.||
           (B.Velocity|(Center-B.Pos))<=0||!ArcFlight::Open(F,Center,B.Pos))continue;
        Screen.Add(B.Pos);
        if(B.Orb)F.Recycle(B.Orb);
        F.Bolts.RemoveAtSwap(I);
        ++Stops;
    }
    for(const auto& P:Screen)
    {
        F.TraceLight(Center,P,3,1.5f,.11f);
        F.Motes.Emit(F,AetherFX::ECue::Mote,P);
        if(Reflect)
        {
            --Mirrors;
            Ranged(F,P,P,2300.f,false);
        }
    }
}

FVector FCanticle::Side(AField& F,int32 Index) const
{
    return !Index?Point:Canticles::Clip(F,Point,Point+Right*(Index==1?-436.:436.),33.);
}
FVector FCanticle::Surge(AField& F,int32 Index,double Fraction) const
{
    return Canticles::Clip(F,Point,Point+Right*((Index?-1.:1.)*920.*(1.-Fraction)),20.);
}

void FCanticle::Beam(AField& F,double Spread)
{
    const auto Axis=Direction.RotateAngleAxis(Spread,FVector::UpVector);
    const auto EndPoint=Canticles::Clip(F,Eye,Eye+Axis*3500.,0.);
    const double Length=(EndPoint-Eye).Size();
    // Offset the visible source from the camera so the bright end cap
    // never covers the crosshair. Aim and contacts stay on the true ray.
    const auto Palm=Eye+Axis*117.+Right*15.-FVector(0,0,22);
    if(Length>140.&&ArcFlight::Open(F,Eye,Palm)&&ArcFlight::Open(F,Palm,EndPoint-Axis))
        F.TraceLight(Palm,EndPoint,0,1.65f,.19f);
    F.Motes.Emit(F,AetherFX::ECue::Sun,EndPoint);
    struct FCrossing { TWeakObjectPtr<AActor> Who; FVector To; double Distance; };
    TArray<FCrossing,TInlineAllocator<12>> Line;
    for(const auto& B:F.Bots)
    {
        if(!IsValid(B.Actor)||B.HP<=0||B.Cloaked)continue;
        FCrossing Pick{nullptr,Eye,Length};
        for(int J=0;J<Wildhunt::SampleCount(B);++J)
        {
            const auto Part=Wildhunt::Sample(B,J);
            const auto Ray=Part.Center-Eye;
            const double D=ArcFlight::Contact(Ray,Axis,Part.Radius+33.);
            if(D<0.||D>=Pick.Distance||(Ray|Axis)<=0.||!ArcFlight::Open(F,Eye,Part.Center)||
               F.Squad.PanelHit(Eye,Ray.GetSafeNormal(),float(Ray.Size()))>=0.)continue;
            Pick={B.Actor,Part.Center,D};
        }
        if(Pick.Who.IsValid())Line.Add(Pick);
    }
    Line.Sort([](const FCrossing& A,const FCrossing& B){return A.Distance<B.Distance;});
    int N=0;
    for(const auto& Cross:Line)
    {
        const int32 Index=ArcFlight::Find(F,Cross.Who);
        if(Index==INDEX_NONE||!Contact(F,Index,Cross.To,Spread==0.?1.f:.58f,0.f))continue;
        F.Motes.Emit(F,AetherFX::ECue::Sun,Cross.To);
        if(++N>=12)break;
    }
}

void FCanticle::Pulse(AField& F)
{
    switch(Verse.Finish)
    {
    case 0:
        Ranged(F,Step?Relay:Eye,Relay,860.f,true);
        break;
    case 1:
    {
        const auto Landing=Side(F,Step);
        if(Step&&(Landing-Point).SizeSquared()<196.*196.)break;
        F.Pyro.Fire(F,Landing,Step?69.f:102.f,FVector::UpVector,false);
        F.Motes.Emit(F,AetherFX::ECue::Coal,Landing);
        F.Flare(Landing,ArcFlight::Tint(1),Step?215.f:396.f,.25f,2);
        Shock(F,Landing,Step?333.f:535.f,Step?.61f:1.f,.19f,false);
        break;
    }
    case 2:
        F.Motes.Emit(F,AetherFX::ECue::Ice,Point);
        Shock(F,Point,580.f,1.f,.65f,false);
        break;
    case 3:
    {
        const auto Perch=Canticles::Familiar(F,Verse.At(Step));
        Ranged(F,Perch,Perch,2950.f,false);
        break;
    }
    case 4:
        if(Step==15)
        {
            Shock(F,Point,440.f,.77f,.2f,false);
            F.Motes.Emit(F,AetherFX::ECue::Brine,Point);
        }
        else for(int I=0;I<2;++I)
        {
            const auto Wave=Surge(F,I,Step/14.);
            Shock(F,Wave,250.f,1.f,.2f,true);
            if(Step%5==0)F.Motes.Emit(F,AetherFX::ECue::Brine,Wave);
        }
        break;
    case 5:
        Counter(F,Mirrors,true);
        break;
    case 6:
        if(Step==29)
        {
            Shock(F,Point,660.f,.82f,.24f,false);
            F.Motes.Emit(F,AetherFX::ECue::Thorn,Point);
        }
        else
        {
            Shock(F,Point,555.f,1.f,1.33f,true);
            if(Step%10==0)F.Motes.Emit(F,AetherFX::ECue::Thorn,Point);
        }
        break;
    case 7:
        Beam(F,!Step?0.:Step==1?-9.:9.);
        break;
    }
}
