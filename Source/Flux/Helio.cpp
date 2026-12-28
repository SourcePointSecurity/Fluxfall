#include "Helio.h"
#include "Field.h"
#include "AudioFX.h"
#include "HelmLight.h"
#include "Hero.h"
#include "ShotSweep.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "ProceduralMeshComponent.h"

namespace SolGround
{
using Nightglass::Projectile::Reach;
static FVector Feet(AField& F)
{
    return F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}
static bool Plan(AField& F,const Crew::FCast& Kit,FVector Front,FVector Side,FVector& Anchor,float& Half)
{
    // Aim sets the requested distance. If a wall is too close try the
    // shorter symmetric span on this side of it. Never split the pair.
    const FVector Eye=F.Eye->GetComponentLocation(),Aim=F.GetControlRotation().Vector();
    const double Near=Kit.Radius+162.;
    const double Far=Kit.Range;
    const double Height=FMath::Max(90.,Eye.Z-F.Nav.OnFloor(Eye).Z);
    double Request=FMath::Clamp(Aim.Z<-.08?Height*Aim.Size2D()/-Aim.Z:Far*.76,Near,Far);
    if(Aim.Z>=-.08)
    {
        double Best=.976;
        for(const auto& B:F.Bots)
        {
            const FVector Target=Wildhunt::Body(B),D=Target-Eye;
            const double Dot=D.GetSafeNormal()|Aim;
            if(Dot<=Best||D.Size2D()>Far||!Reach(F,Eye,Target))continue;
            Best=Dot;Request=FMath::Clamp(D|Front,Near,Far);
        }
    }
    const FCollisionQueryParams Params(NAME_None,false,&F);
    for(double Dist=Request;;Dist=FMath::Max(Near,Dist-132.))
    {
        const FVector C=F.Nav.OnFloor(Eye+Front*Dist);
        if(F.Nav.Walkable(C)&&Reach(F,Eye,C+FVector(0,0,18)))
        {
            for(double H:{540.,429.,320.})
            {
                bool Ok=true;
                for(int I=-12;I<=12;++I)
                {
                    const FVector P=C+Side*(H*I/12.);
                    if(!F.Nav.Walkable(P)||FMath::Abs(F.Nav.OnFloor(P).Z-C.Z)>8.){Ok=false;break;}
                }
                if(!Ok)continue;
                const FVector A=C-Side*H,B=C+Side*H;
                if(!Reach(F,Eye,A+FVector(0,0,72))||!Reach(F,Eye,B+FVector(0,0,72)))continue;
                for(double Z:{24.,105.})
                {
                    const FVector Lift(0,0,Z);
                    if(!Reach(F,A+Lift,B+Lift)){Ok=false;break;}
                }
                for(FVector P:{A,B})
                {
                    if(!Ok)break;
                    if(F.GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,75),FQuat::Identity,
                        ECC_Visibility,FCollisionShape::MakeBox(FVector(65,65,65)),Params))Ok=false;
                }
                if(Ok){Anchor=C;Half=float(H);return true;}
            }
        }
        if(Dist<=Near)break;
    }
    return false;
}
}

bool FHelio::CanPlace(AField& F)
{
    if(Active())return false;
    if(F.P->Hero==Crew::Kora)return true;
    if(F.P->Hero!=Crew::Vale)return false;
    Front=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
    Edge=FVector::CrossProduct(FVector::UpVector,Front);
    if(SolGround::Plan(F,Crew::Build(F.P.Get()),Front,Edge,Anchor,Half))return true;
    if(Notice<=0)
    {
        FluxSound(F.GetWorld(),363);
        F.Toast=TEXT("WAYSTONES   /   Aim at wider, level ground");F.ToastTime=1.35f;
        Notice=.65f;
    }
    return false;
}

void FHelio::Begin(AField& F)
{
    Kit=F.ActiveCrew;Level=F.P->Level;Elapsed=Flash=Frame=0;Charges=Pulses=Hits=0;
    Perfect=Crossed=false;Running=true;
    Prev=SolGround::Feet(F);
    const bool Sun=Kit.Hero==Crew::Kora;
    if(Sun)Anchor=Prev;
    F.PowerTime=Kit.Duration+(Sun?SunRules::Cut:0.f);
    Build(F);Pose(F);
    FluxSound(F.GetWorld(),Sun?350:357);
    if(!Sun)FluxWorldSound(F.GetWorld(),358,Anchor,.65f,4200.f);
}
void FHelio::Finish(AField& F)
{
    for(auto& Ref:Parts)if(auto* M=Ref.Get())M->DestroyComponent();
    Parts.Reset();Lamps.Reset();
    if(Running&&F.ActiveCrew.Hero==Kit.Hero)F.PowerTime=0;
    Running=false;
}
void FHelio::Reset(AField& F)
{
    Finish(F);*this=FHelio{};
}

bool FHelio::Parry(AField& F,FVector At,FVector Origin,FVector Velocity)
{
    if(!Running||Kit.Hero!=Crew::Kora||F.HP<=0||F.Dead)return false;
    // UpdateFX supplies the exact world contact along the bolt path.
    // SpecialFX has already advanced the clock to the end of this frame.
    const float Flight=float(FVector::Dist(Origin,At)/FMath::Max(1.,Velocity.Size()));
    const float Date=FMath::Max(0.f,Elapsed-Frame)+FMath::Min(Frame,Flight);
    const FVector Normal=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
    if(!SunRules::Guard(Charges,Kit.Capacity,Date,Kit.Duration,Normal|-Velocity.GetSafeNormal2D()))return false;
    const bool First=Charges==0;
    if(First)Perfect=Date<=Kit.Mark;
    const bool Sharp=First&&Perfect;
    const int Cue=Sharp?352:351;
    if(Flash<=.09f||First)FluxSound(F.GetWorld(),Cue);
    ++Charges;Flash=.16f;
    HelioLight::Cue(F,Cue,At,F.GetActorLocation()+Normal*57.+FVector(0,0,11),Sharp?1.5f:1.f);
    if(First)F.Paths.Signal(F,SlipPaths::EGoal::Parry);
    return true;
}

void FHelio::Cross(AField& F)
{
    const FVector Current=SolGround::Feet(F);
    const FVector A=Prev-Anchor,B=Current-Anchor;
    Prev=Current;
    if(Crossed||!SunRules::Cross(A|Front,B|Front,A|Edge,B|Edge,A.Z,B.Z,Half,(B-A).Size()))return;
    const FVector Feet=Current+FVector(0,0,90),Point=Anchor+Edge*FMath::Clamp(B|Edge,-double(Half),double(Half));
    if(!SolGround::Reach(F,Feet,Point+FVector(0,0,90)))return;
    Crossed=true;
    if(Kit.Mode==2)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Kit.Mana);
    else F.Shield=SunRules::Shield(F.Shield,F.P->MaxHP(),Kit.Shield);
    FluxSound(F.GetWorld(),361);
    HelioLight::Cue(F,361,Feet,Feet+FVector(0,0,100),1.f);
    F.Paths.Signal(F,SlipPaths::EGoal::Crossing);
}

void FHelio::Strike(AField& F,bool Wave)
{
    using namespace Nightglass::Projectile;
    const FVector Start=F.Eye->GetComponentLocation()-FVector(0,0,23);
    const FVector Forward=F.GetControlRotation().Vector();
    const FVector Beam=Anchor+FVector(0,0,105);
    const bool Stagger=!Wave||SunRules::Hold(Pulses);
    Flash=.16f;
    if(Wave)
    {
        ++Pulses;
        const FVector A=Beam-Edge*Half,B=Beam+Edge*Half;
        FluxWorldSound(F.GetWorld(),359,Beam,.56f,4100.f);
        if(!Reach(F,A,B))return; // An enemy panel can isolate a post mid-cast.
        HelioLight::Cue(F,359,A,B,Kit.Radius/190.f);
    }
    else
    {
        const int Cue=Charges>0?354:353;
        FluxSound(F.GetWorld(),Cue);
        FVector End=Start+Forward*Kit.Range;
        const auto Block=Query(F,Start,End,0.,false);
        if(Block.Kind!=EKind::Air)End=Start+Forward*Block.Travel;
        HelioLight::Cue(F,Cue,Start,End,Charges?1.f+.25f*Charges+(Perfect?.25f:0.f):1.f);
    }
    struct FCandidate { TWeakObjectPtr<AActor> Key; FVector From,To; double Score; };
    TArray<FCandidate,TInlineAllocator<24>> Targets;
    const double Limit=FMath::Cos(FMath::DegreesToRadians(double(Kit.Radius)));
    for(const auto& Bot:F.Bots)
    {
        if(Bot.HP<=0||!IsValid(Bot.Actor))continue;
        const FVector Point=Wildhunt::Body(Bot);
        FVector From=Start;double Score;
        if(Wave)
        {
            const FVector Delta=Point-Beam;
            const double Along=Delta|Edge;
            if(FMath::Abs(Along)>Half||FMath::Abs(Delta.Z)>180.||FMath::Abs(Bot.Pos.Z-Anchor.Z)>115.)continue;
            From=Beam+Edge*Along;
            Score=FMath::Abs(Delta|Front);
            if(Score>Kit.Radius)continue;
        }
        else
        {
            const FVector Delta=Point-Start;
            const double Distance=Delta.Size(),Dot=Delta.GetSafeNormal()|Forward;
            if(Distance>Kit.Range||Dot<Limit)continue;
            Score=1.-Dot+.055*Distance/Kit.Range;
        }
        if(!Reach(F,From,Point))continue;
        Targets.Add(FCandidate{Bot.Actor,From,Point,Score});
    }
    Targets.StableSort([](const FCandidate& A,const FCandidate& B){return A.Score<B.Score;});
    int Count=0;
    for(const auto& T:Targets)
    {
        if(Count>=Kit.Targets)break;
        const int I=Find(F,T.Key.Get());
        if(I<0)continue;
        auto& Bot=F.Bots[I];
        const float Amount=Wave?Kit.StoneDamage(Level):
            SunRules::Damage(Kit.SunDamage(Level,Charges,Perfect),Kit.Mode==1,Bot.HP,Bot.Max);
        if(Stagger&&!Bot.Boss()&&!F.Proof.Active)Bot.Stun=FMath::Max(Bot.Stun,Kit.Stun);
        if(!Count)FluxWorldSound(F.GetWorld(),Wave?360:355,T.To,.68f,4600.f);
        F.TraceLight(T.From,T.To,Wave?1:0,Wave?1.8f:3.2f,.095f);
        F.Flare(T.To,Wave?FLinearColor(.08f,2.f,1.48f):FLinearColor(2.7f,1.6f,.2f),68,.13f,2);
        ++Count;++Hits;
        F.Damage(I,Amount,false);
    }
    if(!Wave&&!Count)FluxSound(F.GetWorld(),356);
}

void FHelio::Update(AField& F,float Dt)
{
    Notice=FMath::Max(0.f,Notice-Dt);
    if(!Running)return;
    if(F.HP<=0||F.Dead||F.Clear||Kit.Hero!=F.P->Hero){Finish(F);return;}
    Frame=Dt;Elapsed+=Dt;Flash=FMath::Max(0.f,Flash-Dt);
    const bool Sun=Kit.Hero==Crew::Kora;
    const float End=Kit.Duration+(Sun?SunRules::Cut:0.f);
    if(!Sun)
    {
        Cross(F);
        while(Pulses<Kit.Shots&&Elapsed>=SunRules::Due(Pulses,Kit.Interval))Strike(F,true);
    }
    if(Elapsed>=End)
    {
        if(Sun)Strike(F,false);
        else FluxWorldSound(F.GetWorld(),362,Anchor,.65f,3900.f);
        Finish(F);return;
    }
    F.PowerTime=End-Elapsed+Dt;
    Pose(F);
}

FString FHelio::Status() const
{
    const float Left=FMath::Max(0.f,Kit.Duration-Elapsed);
    if(Kit.Hero==Crew::Kora)
    {
        const TCHAR* Step=Left<=0?TEXT("CUT"):Charges>=Kit.Capacity?TEXT("FULL"):Elapsed<=Kit.Mark&&!Charges?TEXT("PARRY"):TEXT("GUARD");
        return FString::Printf(TEXT("%s   %d/%d   %.1fs%s"),Step,Charges,Kit.Capacity,Left,Perfect?TEXT("   PERFECT"):TEXT(""));
    }
    return FString::Printf(TEXT("%s   %d/%d   %.1fs"),Crossed?TEXT("CROSSED"):Kit.Mode==2?TEXT("CROSS  +MP"):TEXT("CROSS  +WARD"),Pulses,Kit.Shots,Left);
}
