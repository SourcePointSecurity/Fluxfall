#include "Nightglass.h"
#include "SurfContact.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "ShotCredit.h"
#include "ShotSweep.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

// One immutable launch snapshot plus the existing once-per-trigger gates.
// A fan has three independent physical rounds sharing exactly one ledger.
struct FNightglassLedger
{
    FFluxOffense Offense;
    FFluxShotCredit Credit;
    int32 Id=INDEX_NONE,Ammo=0;
    float Power=0,Aim=0;
    bool Recorded=false;
};

namespace Nightglass
{
namespace Projectile
{
static bool Open(AField& F,FVector A,FVector B)
{
    if(FVector::DistSquared(A,B)<.00001)return true;
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
bool Reach(AField& F,FVector A,FVector B)
{
    const FVector D=B-A;
    return Open(F,A,B)&&(D.IsNearlyZero()||F.Squad.PanelHit(A,D.GetSafeNormal(),float(D.Size()))<0);
}
int Find(AField& F,const AActor* Body)
{
    if(!Body)return INDEX_NONE;
    return F.Bots.IndexOfByPredicate([&](const FHostile& B){return B.HP>0&&B.Actor==Body;});
}
static FVector Socket(AField& F,int Hand)
{
    const FVector Eye=F.Eye->GetComponentLocation();
    const FVector Tip=F.GlassView.Muzzle(F,Hand);
    const FVector D=Tip-Eye;
    if(D.SizeSquared()>285.*285.||D.IsNearlyZero()||Tip.ContainsNaN())return Eye;
    FHitResult Obstacle;
    double Span=D.Size();
    if(F.GetWorld()->LineTraceSingleByChannel(Obstacle,Eye,Tip,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
        Span=FMath::Max(0.,double(Obstacle.Distance)-9.);
    const float Panel=F.Squad.PanelHit(Eye,D.GetSafeNormal(),float(Span));
    if(Panel>=0)Span=FMath::Max(0.,double(Panel)-9.);
    return Eye+D.GetSafeNormal()*Span;
}

// One continuous cast per substep, from the eye even while the rig is
// animating. The camera ray is authoritative. Offset trails never decide hits.
FContact Query(AField& F,FVector Start,FVector End,double Extent,bool Actors)
{
    return QueryIgnoring(F,Start,End,Extent,nullptr,Actors);
}
FContact QueryIgnoring(AField& F,FVector Start,FVector End,double Extent,const AActor* Ignore,bool Actors)
{
    FContact C;
    const FVector D=End-Start;
    const double Span=D.Size();
    if(Span<.00001)return C;
    const FVector N=D/Span;
    FHitResult Hit;
    const FCollisionQueryParams Params(NAME_None,false,&F);
    const bool Solid=Extent>0?
        F.GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(float(Extent)),Params):
        F.GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params);
    C.Travel=Solid?FMath::Clamp(double(Hit.Distance),0.,Span):Span;
    if(Solid)
    {
        C.Kind=EKind::Surface;C.Normal=Hit.ImpactNormal;
        C.Inside=Hit.bStartPenetrating;
    }
    double Cut=Solid?FMath::Max(0.,C.Travel-.1):Span+.00001;
    if(Cut<=0)return C;
    auto Touch=[&](FVector Center,double Size)
    {
        const FVector V=Center-Start;
        const double At=Entry(V|N,V.SizeSquared(),Size+Extent,Cut);
        // A large sample can extend around a wall. Its actual centre has
        // to be on this side of the wall and any active directional panel.
        if(At<0.||!Reach(F,Start+N*At,Center))return -1.;
        return At;
    };
    if(Actors)
    {
        for(int I=0;I<F.Bots.Num();++I)
        {
            const auto& B=F.Bots[I];
            if(B.HP<=0||(Ignore&&B.Actor==Ignore))continue;
            if(FVector::DistSquared(Start,B.At(110))>FMath::Square(Cut+Extent+570.*B.Scale))continue;
            for(int K=Wildhunt::SampleCount(B)-1;K>=0;--K)
            {
                const auto Body=Wildhunt::Sample(B,K);
                const double At=Touch(Body.Center,Body.Radius);
                if(At<0.)continue;
                C.Kind=EKind::Enemy;C.Index=I;C.Slot=K;C.Critical=Body.Critical;
                Cut=C.Travel=At;
            }
        }
        for(int I=0;I<F.Supplies.Num();++I)
        {
            const auto& Supply=F.Supplies[I];
            if(Supply.Type>=3||FVector::DistSquared(Start,Supply.Pos)>FMath::Square(Cut+Extent+215.))continue;
            for(int K=-1;K<=1;++K)
            {
                const double H=Supply.Height()+K*(Supply.Height()-42.);
                const double At=Touch(Supply.Pos+FVector(0,0,H),42.);
                if(At<0.)continue;
                C.Kind=EKind::Supply;C.Index=I;Cut=C.Travel=At;
            }
        }
    }
    if(const float Plate=F.Squad.PanelHit(Start,N,float(Cut),float(Extent));Plate>=0)
    {
        C.Kind=EKind::Panel;C.Travel=Plate;
    }
    return C;
}

static FVector Advance(FVector Velocity,double Dt,bool Heavy)
{
    FVector D=Velocity*Dt;
    if(Heavy)D.Z-=.5*Gravity*Dt*Dt;
    return D;
}
static FVector Deflect(FVector Velocity,FVector Normal)
{
    const double Strike=Velocity|Normal;
    // Tangential drag and restitution are separate. A bounded lift makes
    // glancing contact useful without launching a steep shot into the roof.
    return (Velocity-Normal*Strike)*.82+Normal*UpAfter(Strike);
}
}
}

void FNightglass::Cancel()
{
    Lever.Stop();
    if(auto* Sound=ChargeAudio.Get())Sound->Stop();
    ChargeAudio.Reset();
    Path.Reset();GuideAge=0;
}
void FNightglass::Reset(AField& F)
{
    Cancel();
    for(auto& R:Live)if(R.Body.Shape.IsValid())R.Body.Shape->DestroyComponent();
    for(auto& B:Pool)if(B.Shape.IsValid())B.Shape->DestroyComponent();
    *this=FNightglass{};
}
void FNightglass::Equip(AField& F)
{
    // A committed projectile outlives a switch. It cannot progress the
    // next weapon's streak, even if the player switches back to the same ID.
    Cancel();Mark.Reset();Pair=Nightglass::FPair{};Sockets.Reset();
    Springs[0]=Springs[1]=Glint=0;
    ArmedId=F.P->Equipped;
}
void FNightglass::Sample(AField& F,float Pressure)
{
    if(!Nightglass::Handles(F.P->Gun().Model))return;
    const bool Blocked=!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0||F.HP<=0||F.Swap>0||
        F.Proof.Console||F.BlockTrigger||F.PadFeel.BlockRight;
    Lever.Sample(Pressure,Blocked);
    if(Blocked)Cancel();
}
bool FNightglass::Request(AField& F,float Dt)
{
    using namespace Nightglass;
    const int M=F.P->Gun().Model;
    if(!Handles(M)||ArmedId!=F.P->Equipped||F.Swap>0||F.Menu||F.Wait>0||F.HP<=0||F.Dead||F.Clear||!F.Ready)
    {Cancel();return false;}
    if(F.Reload>0||!F.Ammo)
    {
        if(Auto(M))Lever.Stop(false);
        else Cancel();
        return false;
    }
    const bool Prior=Charging();
    const int Stage=Blades();
    const bool Now=Lever.Ready(M,F.Ammo,F.Fire,Dt);
    if(!Prior&&Charging())
    {
        ++DrawStarts;
        ChargeAudio=FluxSound(F.GetWorld(),124);
        if(F.Proof.Active)F.Proof.Start(F);
    }
    if(Charging()&&Blades()>Stage&&Blades()>=2)
        F.LineOps.Feedback(F,Blades()==3?.25f:.15f,.045f);
    if(!Now||F.Fire>0)return false;
    if(M!=Duet&&Live.Num()+(M==Shiver?Blades():1)>Limit)
    {
        Cancel();return false;
    }
    return true;
}

void FNightglass::Shoot(AField& F)
{
    using namespace Nightglass;
    const int M=F.P->Gun().Model;
    if(!Handles(M)||F.Ammo<=0||F.Reload>0||F.Swap>0||F.Menu||F.HP<=0||F.Dead||F.Clear||F.Wait>0)return;
    const int Count=M==Shiver?FMath::Clamp(Blades(),1,FMath::Min(3,F.Ammo)):1;
    if(M!=Duet&&Live.Num()+Count>Limit){Cancel();return;}
    const int Hand=M==Duet?Pair.Fire(F.GlassView.LeftFree(F)):0;
    if(M==Duet){if(Hand)++LeftShots;else ++RightShots;}
    if(F.Proof.Active){F.Proof.Start(F);F.Proof.Current.Round();}
    auto File=MakeShared<FNightglassLedger>();
    File->Id=F.P->Equipped;
    F.Prism.Launch(F);
    File->Offense=FFluxShotCredit::Capture(F);
    File->Power=F.P->Damage()*(F.Relay>0?1.35f:1.f);
    File->Aim=F.Aim;
    const float Delay=F.P->IntervalFor(File->Id)*(F.P->Hero==0&&F.PowerTime>0?F.ActiveCrew.ShotInterval:1.f);
    F.Fire=Delay+(Auto(M)?FMath::Clamp(F.Fire,-.04f,0.f):0.f);
    F.Ammo-=Count;File->Ammo=F.Ammo;
    F.Mags.Add(File->Id,F.Ammo);
    F.RivetFX.Press(M,Delay,Hand);
    ++Fired[M-Duet];
    bool Special=M==Shiver&&Count==3;
    const uint64 Ticket=M==Diadem?Sockets.Send(Special):0;
    if(M==Diadem&&Special)++Crowns;
    if(auto* Sound=ChargeAudio.Get())Sound->Stop();
    ChargeAudio.Reset();Lever.Consume();
    Springs[Hand]=1;
    const FVector Origin=F.Eye->GetComponentLocation(),Tip=Projectile::Socket(F,Hand);
    MuzzleFX(F,M,Tip,Hand,Count,Special);
    const auto View=F.GetControlRotation().Quaternion();
    const float Degrees=F.P->SpreadFor(File->Id)*F.Prism.Spread()*(1.f-.68f*F.Aim)*(M==Shiver?.54f:1.f);
    for(int J=0;J<Count;++J)
    {
        const double Yaw=M==Shiver?Spread(J,Count,F.Aim):0.;
        const FVector Center=View.GetAxisX().RotateAngleAxis(Yaw,View.GetAxisZ());
        const float Cone=FMath::DegreesToRadians(Degrees);
        const FVector Aim=F.Proof.Active?F.Proof.Spread.VRandCone(Center,Cone):FMath::VRandCone(Center,Cone);
        FRound R;
        R.Model=M;R.File=File;R.Ticket=Ticket;R.Empowered=Special;R.Hand=Hand;
        R.At=Origin;R.Previous=Tip;R.Tip=Tip-Origin;
        R.Velocity=Aim*(M==Duet?Range:Speed(M));
        if(M==Duet)
        {
            Step(F,R,1.);
            return;
        }
        if(M==Shiver)
        {
            const FVector Offset=View.GetAxisY()*((J-(Count-1)*.5)*7.);
            if(Projectile::Reach(F,Tip,Tip+Offset))
            {
                R.Tip+=Offset;R.Previous+=Offset;
            }
        }
        R.Body=Spawn(F,M);
        Live.Add(MoveTemp(R));
        ++Projectiles;
    }
}

void FNightglass::ResolveMote(AField& F,const FRound& R,bool Connected)
{
    const bool WasReady=Sockets.Charged();
    Sockets.Receive(R.Ticket,Connected);
    if(!WasReady&&Sockets.Charged()&&F.P->Equipped==R.File->Id)
        F.LineOps.Feedback(F,.23f,.064f);
}

void FNightglass::Direct(AField& F,FRound& R,int Target,int Bone,bool Crit)
{
    using namespace Nightglass;
    auto& File=*R.File;
    const auto& O=File.Offense;
    auto& B=F.Bots[Target];
    AActor* Victim=B.Actor;
    const FVector From=Wildhunt::Sample(B,Bone).Center;
    switch(R.Model)
    {
        case Duet:
            R.Empowered=Pair.Connect(Mark.Get()==Victim);
            if(R.Empowered){Mark.Reset();FluxSound(F.GetWorld(),120);}
            else Mark=Victim;
            break;
        case Shiver:
            R.Anchor=Victim;R.Bone=Bone;
            R.Offset=R.At-From;
            R.Fuse=Nightglass::Embed;
            R.Embedded=true;++Shards;
            break;
        case Diadem:
            ResolveMote(F,R,true);
            break;
        default:break;
    }
    const bool First=!File.Recorded;
    if(First)
    {
        File.Recorded=true;
        ++Landed[R.Model-Duet];
        if(F.Proof.Active)F.Proof.Current.Contact(Crit);
        if(R.Empowered)
        {
            ++Techniques[R.Model-Duet];
            if(F.P->Equipped==File.Id)
            {
                Glint=1;
                F.LineOps.Feedback(F,.32f,.059f);
            }
        }
    }
    File.Credit.BodySlot=Bone;
    File.Credit.Incoming=R.Velocity.GetSafeNormal();
    const float Mult=File.Credit.Multiplier(F,B,File.Id,Crit,File.Aim,float(R.Travel),File.Ammo,O.S,&O,R.Empowered);
    const bool Storm=First&&O.Chain&&++F.Arc%4==0;
    const float DirectPower=File.Power*Mult*(R.Empowered?Bonus(R.Model):1.f);
    // Damage can kill, split, summon and swap. From here all target lookups
    // use actor identity or a fresh index. Never dereference B or Victim.
    const FVector ChainFrom=Storm?FluxWeakspot::ChainOrigin(B,From):From;
    F.Damage(Target,DirectPower,Crit,File.Id);
    if(R.Model==Hailstone)Scatter(F,R,Victim);
    else
    {
        HitFX(F,R.At,R.Model,R.Empowered);
        if(R.Model==Diadem&&R.Empowered)Chain(F,R,Victim,From);
    }
    if(Storm)FFluxShotCredit::Chain(F,ChainFrom,File.Id,File.Power,O.RelicGrade);
}

void FNightglass::Scatter(AField& F,FRound& R,AActor* Exclude)
{
    using namespace Nightglass;
    HitFX(F,R.At,Hailstone,R.Skipped);
    FluxWorldSound(F.GetWorld(),123,R.At,.66f,5450.f);
    struct FVictim{TWeakObjectPtr<AActor> Body;float Scale;};
    TArray<FVictim,TInlineAllocator<12>> Targets;
    for(const FHostile& B:F.Bots)
    {
        if(B.HP<=0||B.Actor==Exclude)continue;
        const FVector At=Wildhunt::Body(B);
        const float Scale=Splash(FVector::Dist(At,R.At));
        if(Scale>0&&Projectile::Reach(F,R.At,At))Targets.Add(FVictim{B.Actor,Scale});
    }
    for(const auto& V:Targets)
    {
        const int Slot=Projectile::Find(F,V.Body.Get());
        if(Slot==INDEX_NONE)continue;
        if(!R.File->Recorded)
        {
            if(F.Proof.Active)F.Proof.Current.Contact(false);
            R.File->Recorded=true;++Landed[Hailstone-Duet];
        }
        ++Splashes;
        F.Damage(Slot,R.File->Power*V.Scale,false,R.File->Id);
    }
}

void FNightglass::Chain(AField& F,FRound& R,AActor* Exclude,FVector Origin)
{
    using namespace Nightglass;
    AActor* First=nullptr;
    for(int I=0;I<2;++I)
    {
        int Index=INDEX_NONE;
        double Best=Jump*Jump+.001;
        FVector End=Origin;
        for(int K=0;K<F.Bots.Num();++K)
        {
            const auto& B=F.Bots[K];
            if(B.HP<=0||B.Actor==Exclude||B.Actor==First||B.Cloaked)continue;
            const FVector At=Wildhunt::Aim(B);
            const double D=FVector::DistSquared(At,Origin);
            if(D>=Best||!Projectile::Reach(F,Origin,At))continue;
            Best=D;Index=K;End=At;
        }
        if(Index==INDEX_NONE)break;
        if(I==0)
        {
            FluxWorldSound(F.GetWorld(),129,Origin,.65f,5300.f);
            First=F.Bots[Index].Actor;
        }
        ++Arcs;
        Lattice(F,Origin,End,I);
        F.Damage(Index,R.File->Power*FanScale(I),false,R.File->Id);
        Origin=End;
    }
}

bool FNightglass::Embed(AField& F,FRound& R,double Dt)
{
    using namespace Nightglass;
    // Follow only this same hit volume, including on articulated bosses.
    // New geometry, teleport, death or a missing socket cancels the shard.
    const int Index=Projectile::Find(F,R.Anchor.Get());
    if(Index==INDEX_NONE||R.Bone<0||R.Bone>=Wildhunt::SampleCount(F.Bots[Index]))return false;
    const FVector Center=Wildhunt::Sample(F.Bots[Index],R.Bone).Center;
    const FVector Next=Center+R.Offset;
    if(FVector::DistSquared(Next,R.At)>350.*350.||!Projectile::Open(F,R.At,Next))return false;
    R.At=Next;
    R.Fuse-=Dt;
    if(R.Fuse>.000001)return true;
    if(!Projectile::Reach(F,R.At,Center))return false;
    ++Shatters;
    if(ShatterCue<=0){FluxWorldSound(F.GetWorld(),126,R.At,.53f,4150.f);ShatterCue=.075f;}
    HitFX(F,R.At,Shiver,true);
    F.Damage(Index,R.File->Power*.15f,false,R.File->Id);
    return false;
}

bool FNightglass::Step(AField& F,FRound& R,double Dt)
{
    using namespace Nightglass;
    using Projectile::EKind;
    if(R.Embedded)return Embed(F,R,Dt);
    const bool Heavy=R.Model==Hailstone;
    // A substep's midpoint sag is under .023 cm. Preserve remaining travel
    // on both sides of a skip or on the first partially embedded frame.
    while(Dt>.00000001)
    {
        const double Slice=Heavy?FMath::Min(Dt,1./90.):Dt;
        FVector D=Projectile::Advance(R.Velocity,Slice,Heavy);
        const double Length=D.Size();
        if(Length<.000001)return false;
        const double Left=Range-R.Travel;
        const bool End=Length>=Left-.000001;
        if(End)D*=Left/Length;
        const auto C=Projectile::Query(F,R.At,R.At+D,Radius(R.Model));
        const double Seconds=Slice*C.Travel/Length;
        R.At+=D.GetSafeNormal()*C.Travel;
        R.Travel+=C.Travel;R.Time+=Seconds;Dt-=Seconds;
        if(Heavy)R.Velocity.Z-=Gravity*Seconds;
        if(C.Kind==EKind::Air&&!End)continue;
        if(R.Model==Duet)
        {
            const FVector Start=Projectile::Open(F,R.Previous,R.At)?R.Previous:F.Eye->GetComponentLocation();
            F.TraceLight(Start,R.At,R.Hand?1:5,1.35f,.06f);
        }
        if(C.Kind==EKind::Enemy)
        {
            Direct(F,R,C.Index,C.Slot,C.Critical);
            return R.Embedded&&Embed(F,R,Dt);
        }
        const bool WetSurface=C.Kind==EKind::Surface&&!C.Inside&&
            Breakshore::Spray(F,R.At-C.Normal*Radius(R.Model),C.Normal,Heavy?1.9f:1.f);
        if(C.Kind==EKind::Surface&&Heavy&&R.Travel<Range-.00001&&
           Skip(R.Skipped,C.Inside,C.Normal.Z,R.Velocity|C.Normal))
        {
            ++Skips;
            R.Skipped=R.Empowered=true;
            R.Velocity=Projectile::Deflect(R.Velocity,C.Normal);
            if(Projectile::Open(F,R.Previous,R.At))F.TraceLight(R.Previous,R.At,1,2.2f,.075f);
            if(F.P->Equipped==R.File->Id&&R.Travel<1850.)F.LineOps.Feedback(F,.16f,.044f);
            R.At+=C.Normal*.5;R.Previous=R.At;
            FluxWorldSound(F.GetWorld(),122,R.At,.73f,5000.f);
            F.Flare(R.At,FLinearColor(.18f,2.35f,2.f),120,.22f,1,2.2f,true);
            F.Burst(R.At,6,true);
            continue;
        }
        if(R.Model==Diadem)ResolveMote(F,R,false);
        if(R.Model==Duet){Pair.Miss();Mark.Reset();}
        if(C.Kind==EKind::Panel)
        {
            F.PanelImpact(R.At,R.File->Power*(R.Empowered?Bonus(R.Model):1.f));
            ++Deflections;return false;
        }
        if(C.Kind==EKind::Surface)
        {
            ++WorldHits;
            if(C.Inside)return false;
            if(!WetSurface)FluxWorldImpact(F.GetWorld(),R.At-C.Normal*Radius(R.Model),C.Normal);
        }
        if(C.Kind==EKind::Supply){++Crates;F.Trigger(C.Index,R.File->Id);}
        if(Heavy)Scatter(F,R,nullptr);
        else if(C.Kind==EKind::Surface&&!WetSurface)F.Burst(R.At,2,R.Model!=Duet);
        return false;
    }
    return true;
}

void FNightglass::Tick(AField& F,float Dt)
{
    using namespace Nightglass;
    if(!Handles(F.P->Gun().Model)&&Live.IsEmpty())return;
    Pair.Tick(Dt);
    if(Pair.Remaining<=0||Projectile::Find(F,Mark.Get())<0){Mark.Reset();Pair.Miss();}
    for(float& S:Springs)S=FMath::Max(0.f,S-Dt/Pulse);
    Glint=FMath::Max(0.f,Glint-Dt/.32f);
    ShatterCue-=Dt;
    for(int K=0;K<Live.Num();)
    {
        auto& R=Live[K];
        if(Step(F,R,Dt))
        {
            R.Paint+=Dt;
            Paint(F,R);++K;
        }
        else
        {
            Reclaim(R);
            Live.RemoveAt(K,1,EAllowShrinking::No);
        }
    }
    if(F.P->Gun().Model==Hailstone&&F.Aim>.45f&&F.Reload<=0&&F.Swap<=0)
    {
        GuideAge-=Dt;
        if(GuideAge<=0){GuideAge=.075f;Predict(F);}
    }
    else if(!Path.IsEmpty()){GuideAge=0;Path.Reset();}
}
void FNightglass::Predict(AField& F)
{
    using namespace Nightglass;
    using Projectile::EKind;
    Path.Reset();
    FVector At=F.Eye->GetComponentLocation();
    FVector V=F.GetControlRotation().Vector()*Speed(Hailstone);
    bool Bank=false;
    // Advisory centreline only. Ignore enemy locations, aim assistance,
    // and spread. Do not project the guide behind occluders.
    for(int I=0;I<32;++I)
    {
        constexpr double Slice=.047;
        const FVector D=Projectile::Advance(V,Slice,true);
        const auto C=Projectile::Query(F,At,At+D,Radius(Hailstone),false);
        At+=D.GetSafeNormal()*C.Travel;
        V.Z-=Gravity*Slice*C.Travel/D.Size();
        if(!Projectile::Reach(F,F.Eye->GetComponentLocation(),At))break;
        if(C.Kind==EKind::Surface&&Skip(Bank,C.Inside,C.Normal.Z,V|C.Normal))
        {
            Bank=true;At+=C.Normal*.5;
            V=Projectile::Deflect(V,C.Normal);
            Path.Add(FGuide{At,1});
            continue;
        }
        if(C.Kind!=EKind::Air)
        {
            if(!C.Inside)Path.Add(FGuide{At,3});
            break;
        }
        if(I%2==0)Path.Add(FGuide{At,Bank?2:0});
    }
}
