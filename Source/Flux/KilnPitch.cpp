#include "Kiln.h"
#include "SurfContact.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "AudioFX.h"
#include "ShotCredit.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace KilnFire
{
static bool Open(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static bool Reach(AField& F,FVector A,FVector B)
{
    const FVector D=B-A;
    return F.Squad.PanelHit(A,D.GetSafeNormal(),float(D.Size()))<0&&Open(F,A,B);
}

static void Show(AField& F,FKiln::FCharge& C,float Dt)
{
    const float U=C.Stuck?1.f-C.Remaining/Fuse:0.f;
    const float Pulse=U*(.5f+.5f*FMath::Cos(U*(10.f+7.f*U)*PI));
    const FVector Proposed=C.At+C.Socket*FMath::Max(0.,1.-C.Range/525.);
    const FVector P=C.Stuck||!Open(F,C.At,Proposed)?C.At:Proposed;
    auto Rot=C.Heading.Rotation();
    if(auto* Part=C.Core.Get())
    {
        Part->SetVisibility(true);Part->SetWorldLocationAndRotation(P,Rot);
        Part->SetWorldScale3D(C.Stuck?FVector(.085,.113,.113):FVector(.24,.104,.104));
    }
    if(auto* Part=C.Collar.Get())
    {
        Rot.Roll=45.+(C.Stuck?U*180.:C.Range*.32);
        Part->SetVisibility(true);Part->SetWorldLocationAndRotation(P-C.Heading*5.,Rot);
        Part->SetWorldScale3D(FVector(.042,.136+.083*Pulse,.136+.083*Pulse));
    }
    C.Trail-=Dt;
    if(C.Trail<=0)
    {
        C.Trail=C.Stuck?.136f-.071f*U:.035f;
        if(C.Stuck)
        {
            const FVector V=C.Heading.RotateAngleAxis(90.,FVector::UpVector)*96.-C.Heading*44.;
            F.Particle(P-C.Heading*6.,V,FVector(5.,1.6,1.6),.109f,true);
            F.Flare(P-C.Heading*7.,FLinearColor(.23f,2.34f,1.3f),24+Pulse*24,.102f,1,1.65f);
        }
        else F.Flare(P,FLinearColor(.21f,2.3f,.63f),21,.08f,0,.55f);
    }
}
}

void FKiln::Launch(AField& F,FVector Origin,FVector Direction,FVector Tip)
{
    auto& C=Charges.AddDefaulted_GetRef();
    C.Shot=FFluxShotCredit::Capture(F);
    C.Power=F.P->Damage()*(F.Relay>0?1.35f:1.f);
    C.Id=F.P->Equipped;C.Ammo=F.Ammo;C.Aim=F.Aim;
    C.At=Origin;C.Heading=Direction;C.Socket=Tip-Origin;
    C.Core=F.Sprite(6,Tip,FVector(24,10,10));
    C.Collar=F.Sprite(1,Tip,FVector(4,14,14));
    C.Core->SetVisibility(false);C.Collar->SetVisibility(false);
}

void FKiln::Reclaim(AField& F,FCharge& C)
{
    if(C.Core.IsValid())F.Recycle(C.Core.Get());
    if(C.Collar.IsValid())F.Recycle(C.Collar.Get());
}

// The projectile flies straight to the first contact. The fuse starts there,
// including any leftover time in this frame. The origin of damage is always
// the charge itself, even when its target runs out of sight of the shooter.
bool FKiln::Step(AField& F,FCharge& C,float Dt)
{
    using namespace KilnFire;
    if(!C.Stuck)
    {
        const double Segment=FMath::Min(Speed*Dt,Distance-C.Range);
        if(Segment<=0.)return false;
        const FVector Start=C.At,N=C.Heading;
        FHitResult Wall;
        const bool Solid=F.GetWorld()->SweepSingleByChannel(Wall,Start,Start+N*Segment,
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(float(Radius)),
            FCollisionQueryParams(NAME_None,false,&F));
        double Limit=Solid?FMath::Max(0.,double(Wall.Distance)-.1):Segment+.00001;
        int32 Victim=INDEX_NONE,Supply=INDEX_NONE;
        for(int32 I=0;I<F.Bots.Num();++I)
        {
            const auto& B=F.Bots[I];
            if(B.Maneuver.Custom()){
                const auto Tap=FluxWeakspot::Trace(F,B,Start,N,Limit,Radius);
                if(Tap.Slot>=0){Limit=Tap.Travel;Victim=I;C.Crit=Tap.Critical;C.Bone=Tap.Slot;}
                continue;
            }
            for(int32 K=Wildhunt::SampleCount(B)-1;K>=0;--K)
            {
                const auto Hit=Wildhunt::Sample(B,K);
                const double D=KilnFire::Contact(Start,N,Hit.Center,Radius+Hit.Radius,Limit);
                if(D<0.||!Open(F,Start+N*D,Hit.Center))continue;
                Limit=D;Victim=I;C.Crit=Hit.Critical;C.Bone=K;
            }
        }
        for(int32 I=0;I<F.Supplies.Num();++I)
        {
            const auto& S=F.Supplies[I];
            if(S.Type>=3)continue;
            for(int K=-1;K<=1;++K)
            {
                const FVector P=S.Pos+FVector(0,0,S.Height()+K*(S.Height()-42.));
                const double D=KilnFire::Contact(Start,N,P,42.+Radius,Limit);
                if(D<0.||!Open(F,Start+N*D,P))continue;
                Limit=D;Supply=I;Victim=INDEX_NONE;
            }
        }
        if(const float Block=F.Squad.PanelHit(Start,N,float(Limit),Radius);Block>=0)
        {
            F.PanelImpact(Start+N*Block,C.Power);++Deflected;
            return false;
        }
        const double Path=FMath::Min(Segment,Limit);
        C.At=Start+N*Path;C.Range+=float(Path);
        if(Solid||Victim>=0||Supply>=0)
        {
            C.Stuck=true;
            Dt=FMath::Max(0.f,Dt-float(Path/Speed));
            if(Victim>=0)
            {
                const auto& B=F.Bots[Victim];
                // A timed bell belongs to this contact, never to the later fuse.
                if(B.Bloom&&C.Crit)Rootwake::Cut(F,F.Bots[Victim],C.Bone);
                if(B.Chimes&&C.Crit)Carillon::Ring(F,F.Bots[Victim]);
                if(B.Moon.Active&&C.Crit)F.Aviary.Strike(F,F.Bots[Victim],C.Bone);
                C.Anchor=B.Actor;
                C.Offset=C.At-Wildhunt::Sample(B,C.Bone).Center;
                ++Tags;
            }
            else if(Supply>=0)
            {
                C.Crate=true;
                C.Anchor=F.Supplies[Supply].Actor;
                ++Crates;
            }
            else
            {
                ++Planted;
                C.Heading=Wall.ImpactNormal.IsNearlyZero()?N:-Wall.ImpactNormal;
                if(!Wall.bStartPenetrating&&!Breakshore::Spray(F,Wall.ImpactPoint,Wall.ImpactNormal,.7f))
                    FluxWorldImpact(F.GetWorld(),Wall.ImpactPoint,Wall.ImpactNormal,.7f);
            }
            F.Flare(C.At,FLinearColor(.2f,2.4f,1.3f),47,.19f,1,2.25f);
        }
        else if(C.Range>=Distance)return false;
    }
    else if(C.Anchor.IsValid()&&!C.Crate)
    {
        const auto* B=F.Bots.FindByPredicate([&](const FHostile& Host){return Host.Actor==C.Anchor.Get();});
        if(B)
        {
            const FVector Next=Wildhunt::Sample(*B,C.Bone).Center+C.Offset;
            // A teleport or a closing shutter leaves the charge on this side.
            if(FVector::DistSquared(C.At,Next)>450.*450.||!Open(F,C.At,Next))C.Anchor.Reset();
            else C.At=Next;
        }
        else C.Anchor.Reset();
    }
    if(C.Stuck)
    {
        C.Remaining-=Dt;
        if(!C.Ticked&&C.Remaining<.268f)
        {
            C.Ticked=true;
            FluxWorldSound(F.GetWorld(),77,C.At,.66f,5280.f);
        }
        if(C.Remaining<=0){Explode(F,C);return false;}
    }
    Show(F,C,Dt);
    return true;
}

void FKiln::Explode(AField& F,FCharge& C)
{
    using namespace KilnFire;
    ++Fuses;
    FluxWorldSound(F.GetWorld(),78,C.At,1.f,12600.f);
    F.Flare(C.At,FLinearColor(.09f,2.7f,1.13f),208,.24f,0,2.4f);
    F.Flare(C.At,FLinearColor(.69f,2.5f,1.72f),86,.32f,1,5.1f);
    F.Burst(C.At,19,true);
    for(int32 I=0;I<10;++I)
    {
        const FVector V=FRotator(15.*FMath::Sin(I*2.),36.*I,0).Vector();
        F.Particle(C.At,V*490,FVector(25,2.1,2.1),.17f,true);
    }
    if(C.Crate&&C.Anchor.IsValid())
    {
        const int32 Bin=F.Supplies.IndexOfByPredicate([&](const FSupply& S){return S.Actor==C.Anchor.Get()&&S.Type<3;});
        if(Bin>=0)F.Trigger(Bin,C.Id);
    }
    bool Recorded=false;
    const int32 Target=!C.Crate&&C.Anchor.IsValid()?
        F.Bots.IndexOfByPredicate([&](const FHostile& B){return B.Actor==C.Anchor.Get();}):INDEX_NONE;
    if(Target>=0)
    {
        auto& B=F.Bots[Target];
        const FVector Center=Wildhunt::Sample(B,C.Bone).Center;
        if(Reach(F,C.At,Center))
        {
            FFluxShotCredit Credit;Credit.Incoming=C.Heading;Credit.Cracked=bool(B.Chimes)||bool(B.Bloom);
            const float Mult=Credit.Multiplier(F,B,C.Id,C.Crit,C.Aim,C.Range,C.Ammo,C.Shot.S,&C.Shot,true);
            const bool Chain=C.Shot.Chain&&++F.Arc%4==0;
            const FVector From=FluxWeakspot::Center(B,120);
            if(F.Proof.Active)F.Proof.Current.Contact(C.Crit);
            ++Tricks[4];++Hits[4];Recorded=true;
            if(F.P->Equipped==C.Id)Signal=.25f;
            F.Damage(Target,C.Power*1.20f*Mult,C.Crit,C.Id);
            if(Chain)FFluxShotCredit::Chain(F,From,C.Id,C.Power,C.Shot.RelicGrade);
        }
    }
    // Damage removes by swap. Query live actors again and never apply the
    // splash or a second signature proc to the directly struck target.
    for(int32 I=F.Bots.Num()-1;I>=0;--I)
    {
        const auto& B=F.Bots[I];
        if(Recorded&&B.Actor==C.Anchor.Get())continue;
        const FVector Center=Wildhunt::Body(B);
        const float Scale=SplashScale(FVector::Dist(C.At,Center));
        if(Scale<=0||!Reach(F,C.At,Center))continue;
        if(!Recorded)
        {
            if(F.Proof.Active)F.Proof.Current.Contact(false);
            ++Hits[4];Recorded=true;
        }
        ++Splash;
        F.Damage(I,C.Power*Scale,false,C.Id);
    }
}

void FKiln::Tick(AField& F,float Dt)
{
    Signal=FMath::Max(0.f,Signal-Dt);
    Debounce=FMath::Max(0.f,Debounce-Dt);
    for(int32 I=Charges.Num()-1;I>=0;--I)
        if(!Step(F,Charges[I],Dt))
        {
            Reclaim(F,Charges[I]);
            Charges.RemoveAtSwap(I,1,EAllowShrinking::No);
        }
}
