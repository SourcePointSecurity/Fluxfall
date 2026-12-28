#include "AfterCombat.h"
#include "Field.h"
#include "AudioFX.h"
#include "Hero.h"
#include "ShotSweep.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "ProceduralMeshComponent.h"

namespace EchoFlight
{
using Nightglass::Projectile::Reach;
using Nightglass::Projectile::Find;
using Nightglass::Projectile::Query;
using Nightglass::Projectile::EKind;

static constexpr const TCHAR* NeedRoom=TEXT("Step clear to project Backtrace");
static constexpr const TCHAR* NeedTarget=TEXT("Aim at an exposed enemy within magnetic range");

static FVector Center(const FHostile& B,int Socket=INDEX_NONE)
{
    if(Socket>=0&&Socket<Wildhunt::SampleCount(B))return Wildhunt::Sample(B,Socket).Center;
    // Use an ordinary body position for autonomous aim. No weak-spot cuts,
    // bells, armor removal or weapon critical rewards from these effects.
    return Wildhunt::Body(B);
}
static bool Lane(AField& F,FVector A,FVector B)
{
    const auto C=Query(F,A,B,10.,false);
    return C.Kind==EKind::Air;
}
static FVector Hand(AField& F)
{
    const FVector Eye=F.Eye->GetComponentLocation();
    const FQuat Q=F.GetControlRotation().Quaternion();
    const FVector P=Eye+Q.GetAxisX()*69.-Q.GetAxisY()*31.-Q.GetAxisZ()*18.;
    return Lane(F,Eye,P)?P:Eye;
}
static bool Presented(AField& F,FVector Muzzle,FVector To,int Victim)
{
    if(!Reach(F,Muzzle,To))return false;
    const auto C=Query(F,Muzzle,To,0.);
    return C.Kind==EKind::Enemy&&C.Index==Victim;
}
static bool Perch(AField& F,FVector& Floor)
{
    const FVector Player=F.GetActorLocation();
    FVector Forward=F.GetControlRotation().Vector().GetSafeNormal2D();
    if(Forward.IsNearlyZero())Forward=FVector::ForwardVector;
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
    for(double X:{284.,176.,54.,-125.})for(double Y:{147.,-147.})
    {
        const FVector P=F.Nav.OnFloor(Player+Forward*X+Right*Y);
        if(!F.Nav.Walkable(P)||FMath::Abs(P.Z+98.-Player.Z)>245.)continue;
        bool Open=true;
        for(int I=1;I<7;++I)if(!F.Nav.Walkable(Player+(P-Player)*(I/7.))){Open=false;break;}
        if(!Open||!Lane(F,Player,P+FVector(0,0,98)))continue;
        for(const auto& Enemy:F.Bots)if(FVector::DistSquared2D(P,Enemy.Pos)<126.*126.){Open=false;break;}
        if(Open){Floor=P;return true;}
    }
    return false;
}
}

void FAfterCombat::Reset(AField& F)
{
    Finish(F);
    *this=FAfterCombat{};
}
void FAfterCombat::Finish(AField& F)
{
    for(auto& Ref:Parts)if(auto* Part=Ref.Get())Part->DestroyComponent();
    Parts.Reset();Saw.Reset();Glow.Reset();Dial.Reset();
    if(Active()&&F.ActiveCrew.Hero==Kit.Hero)F.PowerTime=0;
    State=EState::Idle;
    Target.Reset();Tape.Reset();Events.Reset();Visited.Reset();Breadcrumbs.Reset();
    Kit=Crew::FCast{};
}
void FAfterCombat::SaveFrame(AField& F,bool Force)
{
    if(!Force&&LastSample>=0&&F.Age-LastSample+.0001f<EchoRules::Frame)return;
    FFrame Frame;
    Frame.Floor=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    Frame.When=LastSample=F.Age;
    Frame.Yaw=float(F.GetControlRotation().Yaw);
    Frame.Speed=float(F.GetVelocity().Size2D());
    Frame.FootYaw=Frame.Speed>24.f?float(F.GetVelocity().Rotation().Yaw):Frame.Yaw;
    while(History.Num()&&(History.Num()>=EchoRules::Frames||History[0].When<F.Age-EchoRules::Memory-.11f))
        History.RemoveAt(0,1,EAllowShrinking::No);
    if(History.Num()&&History.Last().When==F.Age)History.Last()=Frame;
    else History.Add(Frame);
    while(Recent.Num()&&Recent[0].When<F.Age-EchoRules::Memory)
        Recent.RemoveAt(0,1,EAllowShrinking::No);
}

void FAfterCombat::Record(AField& F,FHostile& Bot,int32 Slot,int32 Gun)
{
    if(F.P->Hero!=Crew::Echo||!Bot.Actor||Bot.HP<=0||F.Dead||F.Clear||F.HP<=0)return;
    // One event for the original ledger. The replay deals power damage via
    // AField::Damage, so it never feeds its own tape.
    if(Recent.Num()>=EchoRules::Contacts)Recent.RemoveAt(0,1,EAllowShrinking::No);
    FEvent E;E.Victim=Bot.Actor;E.Socket=Slot;E.Gun=Gun;E.When=F.Age;
    Recent.Add(E);++Marks;
}

bool FAfterCombat::CanPlace(AField& F)
{
    if(!F.P||F.HP<=0||F.Dead||F.Clear||Active())return false;
    if(F.P->Hero==Crew::Echo)
    {
        SaveFrame(F,true);
        Parked=true;
        for(const auto& Frame:History)
            if(Frame.When>=F.Age-EchoRules::Memory&&FVector::DistSquared2D(Frame.Floor,History.Last().Floor)>167.*167.)
            {Parked=false;break;}
        if(!Parked||EchoFlight::Perch(F,Anchor))return true;
        F.Message(EchoFlight::NeedRoom,13);
        return false;
    }
    if(F.P->Hero!=Crew::Ferris)return true;
    const auto Build=Crew::Build(F.P.Get());
    At=EchoFlight::Hand(F);
    const int I=Pick(F,At,true,Build.Range);
    if(I<0)
    {
        F.Message(EchoFlight::NeedTarget,13);
        return false;
    }
    Target=F.Bots[I].Actor;
    Aim=EchoFlight::Center(F.Bots[I]);
    return true;
}

void FAfterCombat::Begin(AField& F)
{
    if(Active())return;
    Kit=F.ActiveCrew;
    if(Kit.Hero!=Crew::Echo&&Kit.Hero!=Crew::Ferris)return;
    // Retire only this ability's own failed-placement hint after a retry.
    if(F.Toast==EchoFlight::NeedRoom||F.Toast==EchoFlight::NeedTarget)
    {
        F.Toast.Reset();
        F.ToastTime=0.f;
    }
    F.PowerTime=Kit.Duration;
    Level=F.P->Level;
    Time=Leg=Spin=Turn=Effect=Stride=Tempo=0;
    Fired=Hits=Substitutes=0;Rewinding=false;Twist=Probe=0;Guide.Reset();
    if(Kit.Hero==Crew::Echo)
    {
        State=EState::Replay;
        SaveFrame(F,true);
        Unspool(F);
        At=Parked?Anchor:Tape[0].Floor;
        Heading=Tape[0].Yaw;
        Assemble(F);
        FluxSound(F.GetWorld(),221);
        FluxWorldSound(F.GetWorld(),222,At+FVector(0,0,83),.73f,4600.f);
        F.Flare(At+FVector(0,0,84),FLinearColor(.14f,2.1f,1.5f),134,.27f,1,2.2f);
        Replay(F,0);
    }
    else
    {
        State=EState::Seek;
        At=EchoFlight::Hand(F);Leg=Kit.Range;
        Breadcrumbs.Add(At);
        Assemble(F);
        FluxSound(F.GetWorld(),226);
        F.LineOps.Feedback(F,.46f,.092f);
    }
}

void FAfterCombat::Unspool(AField& F)
{
    using namespace EchoRules;
    const float Start=F.Age-Memory;
    for(auto Item:History)
    {
        Item.When=Bound((Item.When-Start)/Memory,0.f,1.f)*Kit.Duration;
        if(Tape.Num()&&Item.When<=Tape.Last().When)Tape.Last()=Item;
        else Tape.Add(Item);
    }
    const int Budget=Limit(Kit.Shots,Kit.Duration,Kit.Interval);
    // Keep the newest usable shots, then preserve chronological order. A
    // late volley backfills earlier slots to keep all releases separated.
    for(int I=Recent.Num()-1;I>=0&&Events.Num()<Budget;--I)
    {
        const auto& E=Recent[I];
        if(E.When<Start)break;
        if(EchoFlight::Find(F,E.Victim.Get())>=0)Events.Insert(E,0);
    }
    if(Events.IsEmpty())
    {
        const int N=Fallback(Budget);
        for(int I=0;I<N;++I)
        {
            FEvent E;E.When=Start+Memory*((I+.5f)/N);
            Events.Add(E);
        }
    }
    float Last=0;
    for(int I=0;I<Events.Num();++I)
    {
        FEvent& E=Events[I];
        E.When=Last=Cue((E.When-Start)/Memory,I,Events.Num(),Last,Kit.Duration,Kit.Interval);
    }
}
void FAfterCombat::Shield(AField& F)
{
    if(F.HP<=0||F.Dead)return;
    const float Give=EchoRules::Guard(F.P->MaxHP(),F.Shield,Kit.Shield);
    if(Give>0){++Shields;F.Shield+=Give;}
}

void FAfterCombat::Pulse(AField& F,const FEvent& Event)
{
    using namespace EchoFlight;
    const FVector Root=At+FVector(0,0,115);
    if(!Reach(F,Root,Emitter)){++Misses;return;}
    int TargetIndex=Find(F,Event.Victim.Get());
    auto Legal=[&](int Index,FVector P)
    {
        return FVector::DistSquared(Emitter,P)<=FMath::Square(double(Kit.Range))&&Presented(F,Emitter,P,Index);
    };
    FVector End=TargetIndex>=0?Center(F.Bots[TargetIndex],Event.Socket):Emitter;
    const bool Original=TargetIndex>=0&&Legal(TargetIndex,End);
    if(!Original)
    {
        if(Substitutes>=EchoRules::Fallback(EchoRules::Limit(Kit.Shots,Kit.Duration,Kit.Interval))){++Misses;return;}
        TargetIndex=INDEX_NONE;
        const FVector Forward=FRotator(0,Heading,0).Vector();
        double Best=1.e9;
        for(int I=0;I<F.Bots.Num();++I)
        {
            const auto& B=F.Bots[I];
            if(!B.Actor||B.HP<=0)continue;
            const FVector P=Center(B),D=P-Emitter;
            const double Cosine=D.GetSafeNormal2D()|Forward;
            if(Cosine<.16)continue;
            const double Score=D.Size()*(1.25-.55*Cosine);
            if(Score>=Best||!Legal(I,P))continue;
            TargetIndex=I;Best=Score;End=P;
        }
        if(TargetIndex<0){++Misses;return;}
        ++Substitutes;++FallbackHits;
    }
    ++ReplayHits;
    if(++Hits==1)Shield(F);
    Effect=.125f;Aim=End;
    FluxWorldSound(F.GetWorld(),Original?223:225,Emitter,.68f,4500.f);
    F.TraceLight(Emitter,End,1,Original?2.8f:1.5f,.108f);
    F.Flare(End,FLinearColor(.13f,2.4f,1.46f),56,.16f,1,1.3f);
    const auto Dir=(End-Emitter).GetSafeNormal();
    FVector R,U;Dir.FindBestAxisVectors(R,U);
    for(int I=0;I<5;++I)
    {
        const FVector N=R.RotateAngleAxis(I*72.,Dir);
        F.Particle(End,N*165.-Dir*107.,FVector(11,2,2),.15f,true);
    }
    auto& B=F.Bots[TargetIndex];
    if(!B.Boss()&&!F.Proof.Active)B.Stun=FMath::Max(B.Stun,Kit.Stun*(Original?1.f:.45f));
    const int Source=Original&&F.P->Owned.Contains(Event.Gun)?Event.Gun:INDEX_NONE;
    F.Damage(TargetIndex,Kit.TraceDamage(Level)*(Original?1.f:.45f),false,Source);
}
void FAfterCombat::Replay(AField& F,float Dt)
{
    ++Playback;
    int K=0;
    while(K+1<Tape.Num()&&Tape[K+1].When<=Time)++K;
    FFrame Frame=Tape[K];
    if(K+1<Tape.Num())
    {
        const auto& End=Tape[K+1];
        const double T=FMath::Clamp(double(Time-Frame.When)/FMath::Max(.0001,double(End.When-Frame.When)),0.,1.);
        if(FVector::DistSquared(Frame.Floor,End.Floor)<260.*260.)
            Frame.Floor=FMath::Lerp(Frame.Floor,End.Floor,T);
        Frame.Yaw+=FMath::FindDeltaAngleDegrees(Frame.Yaw,End.Yaw)*float(T);
        Frame.Speed=FMath::Lerp(Frame.Speed,End.Speed,float(T));
        Frame.FootYaw+=FMath::FindDeltaAngleDegrees(Frame.FootYaw,End.FootYaw)*float(T);
    }
    At=Parked?Anchor:Frame.Floor;
    Heading=Frame.Yaw;
    if(Parked)Frame.Speed=0;
    Show(F,Frame,Dt);
    if(Fired<Events.Num()&&Time+.00001f>=Events[Fired].When)
    {
        Pulse(F,Events[Fired]);
        ++Fired;
    }
    if(Time>=Kit.Duration)
    {
        FluxWorldSound(F.GetWorld(),224,At+FVector(0,0,100),.63f,4400.f);
        F.Flare(At+FVector(0,0,113),FLinearColor(.15f,1.61f,1.1f),92,.21f,1,2.f);
        Finish(F);
    }
}
int FAfterCombat::Pick(AField& F,FVector Origin,bool First,double Range)const
{
    using namespace EchoFlight;
    const FVector Eye=F.Eye->GetComponentLocation();
    const FVector Forward=F.GetControlRotation().Vector();
    int Chosen=INDEX_NONE;
    double Best=1.e9;
    for(int I=0;I<F.Bots.Num();++I)
    {
        const auto& B=F.Bots[I];
        if(B.HP<=0||!B.Actor||Visited.ContainsByPredicate([&](const auto& V){return V.Get()==B.Actor;}))continue;
        const FVector P=Center(B);
        const double Score=EchoRules::Score(Forward|(P-Eye).GetSafeNormal(),FVector::Dist(P,Origin),Range,First);
        if(Score>=Best||!Lane(F,Origin,P)||(First&&!Reach(F,Eye,P)))continue;
        Best=Score;Chosen=I;
    }
    return Chosen;
}

void FAfterCombat::Impact(AField& F,int Index)
{
    auto& B=F.Bots[Index];
    Visited.Add(B.Actor);
    Target.Reset();++Hits;++SawHits;
    Turn=EchoRules::Turn;State=EState::Turn;Effect=.12f;
    Breadcrumbs.Add(At);
    FluxWorldSound(F.GetWorld(),228,At,.8f,4600.f);
    F.Flare(At,FLinearColor(.29f,2.12f,1.f),67,.142f,1,1.65f);
    F.LineOps.Feedback(F,.215f,.054f);
    for(int J=0;J<8;++J)
    {
        const FVector D=FVector(255,0,J%2?159.:-55.).RotateAngleAxis(45.*J+Spin,FVector::UpVector);
        F.Particle(At,D,FVector(16,2,2),.155f,J%3!=0);
    }
    if(!B.Boss()&&!F.Proof.Active)B.Stun=FMath::Max(B.Stun,Kit.Stun);
    F.Damage(Index,Kit.SawDamage(Level),false);
}

void FAfterCombat::Recall(AField& F)
{
    if(State==EState::Return)return;
    Target.Reset();
    State=EState::Return;
    FluxWorldSound(F.GetWorld(),230,At,.75f,4800.f);
}
void FAfterCombat::Fly(AField& F,float Dt)
{
    using namespace EchoFlight;
    const FVector Previous=At;
    double Seconds=Dt;
    // Sweep every outbound and return segment. No target pointer survives
    // a damage event. Budget a bounded amount of homing per simulation tick.
    for(int Sub=0;Sub<24&&Seconds>.000001;++Sub)
    {
        const double Slice=FMath::Min(Seconds,1./90.);
        Seconds-=Slice;
        if(State==EState::Turn)
        {
            Turn-=float(Slice);
            if(Turn>0)continue;
            const int Next=Hits>=Kit.Targets?INDEX_NONE:Pick(F,At,false,Kit.Radius);
            if(Next==INDEX_NONE){Recall(F);continue;}
            FluxWorldSound(F.GetWorld(),229,At,.59f,4400.f);
            Target=F.Bots[Next].Actor;
            State=EState::Seek;Leg=Kit.Radius;
        }
        if(State==EState::Return)
        {
            const FVector Goal=Hand(F);
            const bool Open=Lane(F,At,Goal);
            if(EchoRules::CanCatch(Hits,Open,FVector::Dist(At,Goal)))
            {
                ++Catches;Shield(F);
                F.LineOps.Feedback(F,.47f,.091f);
                FluxSound(F.GetWorld(),231);
                F.Flare(Goal,FLinearColor(.19f,1.85f,.9f),25,.102f,1,1.23f);
                // A small half-ring breaks away from the wrist as the magnet catches.
                const FQuat Grip=F.GetControlRotation().Quaternion();
                const FVector CenterPoint=Goal+Grip.GetAxisX()*49.-Grip.GetAxisY()*6.;
                for(int J=0;J<9;++J)
                {
                    const double Phase=1.96+.29*J;
                    const FVector Dir=Grip.GetAxisY()*FMath::Cos(Phase)+Grip.GetAxisZ()*FMath::Sin(Phase);
                    F.TraceLight(CenterPoint+Dir*13.,CenterPoint+Dir*(J%2?17.:21.),J%2?1:4,.63f,.115f);
                }
                Finish(F);return;
            }
            Aim=Goal;
            if(!Open)
            {
                // A corner can cut the return. Reverse along visited contact
                // points while they are clear. A new obstruction ends the run.
                while(Breadcrumbs.Num()&&FVector::DistSquared(At,Breadcrumbs.Last())<14.*14.)
                    Breadcrumbs.Pop(EAllowShrinking::No);
                if(!Breadcrumbs.Num()||!Lane(F,At,Breadcrumbs.Last()))
                {++Broken;F.Burst(At,6,true);Finish(F);return;}
                Aim=Breadcrumbs.Last();Rewinding=true;
            }
            else if(Hits==0&&FVector::DistSquared(At,Goal)<=88.*88.)
            {Finish(F);return;}
            const FVector D=Aim-At;
            At+=D.GetSafeNormal()*FMath::Min(D.Size(),EchoRules::Inbound*Slice);
            continue;
        }
        const int I=Find(F,Target.Get());
        if(I==INDEX_NONE||Leg<=.001f){Recall(F);continue;}
        Aim=Center(F.Bots[I]);
        const FVector Dir=(Aim-At).GetSafeNormal();
        const double Span=FMath::Min(double(Leg),FMath::Min(FVector::Dist(At,Aim),EchoRules::Outbound*Slice));
        if(Span<.00001){Impact(F,I);continue;}
        const auto Hit=Query(F,At,At+Dir*Span,10.,false);
        double Travel=Hit.Travel;
        int Body=INDEX_NONE;
        for(int J=0;J<F.Bots.Num();++J)
        {
            const auto& B=F.Bots[J];
            if(B.HP<=0||!B.Actor||FVector::DistSquared(At,B.At(110))>FMath::Square(Travel+570.*B.Scale))continue;
            if(Visited.ContainsByPredicate([&](const auto& V){return V.Get()==B.Actor;}))continue;
            for(int K=0;K<Wildhunt::SampleCount(B);++K)
            {
                const auto S=Wildhunt::Sample(B,K);
                const FVector D=S.Center-At;
                const double Touch=Nightglass::Entry(D|Dir,D.SizeSquared(),S.Radius+10.,Travel);
                if(Touch<0||!Reach(F,At+Dir*Touch,S.Center))continue;
                Body=J;Travel=Touch;
            }
        }
        At+=Dir*Travel;
        Leg-=float(Travel);
        if(Body>=0){Impact(F,Body);continue;}
        if(Hit.Kind!=EKind::Air)
        {
            ++Broken;
            F.Burst(At,5,true);
            At-=Dir*FMath::Min(Travel,2.);
            Recall(F);
        }
    }
    if(Time>=Kit.Duration){++Broken;F.Burst(At,6,true);Finish(F);return;}
    Paint(F,Previous,Dt);
}

void FAfterCombat::Update(AField& F,float Dt)
{
    if(!F.P||F.HP<=0||F.Dead||F.Clear||(Active()&&F.P->Hero!=Kit.Hero))
    {
        if(Active()||Guide.IsValid()||History.Num()||Recent.Num())Reset(F);
        return;
    }
    if(F.P->Hero==Crew::Echo)SaveFrame(F,false);
    if(!Active())
    {
        if(F.P->Hero!=Crew::Ferris||F.Aim<.51f||F.HeroCD>0||F.Swap>0||F.Reload>0)
        {
            Guide.Reset();Probe=0;
            return;
        }
        // Preview at a bounded cadence. The live cast always re-evaluates
        // both the aim cone and the swept path before spending a charge.
        Probe-=Dt;
        if(Probe<=0)
        {
            Probe=.105f;
            const bool Prior=Guide.IsValid();
            Guide.Reset();
            const int I=Pick(F,EchoFlight::Hand(F),true,Crew::Build(F.P.Get()).Range);
            if(I>=0)
            {
                Guide=F.Bots[I].Actor;
                if(F.Toast==EchoFlight::NeedTarget){F.Toast.Reset();F.ToastTime=0.f;}
                if(!Prior&&F.Age>=LockAt){FluxSound(F.GetWorld(),227);LockAt=F.Age+.78f;}
            }
        }
        if(Guide.IsValid())
        {
            const int I=EchoFlight::Find(F,Guide.Get());
            if(I<0)Guide.Reset();
            else
            {
                Aim=EchoFlight::Center(F.Bots[I]);
                const FVector Eye=F.Eye->GetComponentLocation();
                if(((Aim-Eye).GetSafeNormal()|F.Eye->GetForwardVector())<.71||!EchoFlight::Reach(F,Eye,Aim))Guide.Reset();
            }
        }
        return;
    }
    Time+=Dt;
    Effect=FMath::Max(0.f,Effect-Dt);
    if(State==EState::Replay)Replay(F,Dt);
    else Fly(F,Dt);
    if(Active())F.PowerTime=FMath::Max(.04f,Kit.Duration-Time)+Dt;
}
