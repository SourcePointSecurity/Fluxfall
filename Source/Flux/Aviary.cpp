#include "Aviary.h"
#include "Field.h"
#include "AviaryLoot.h"
#include "MoonsailVisual.h"
#include "SummitPlan.h"
#include "AudioFX.h"
#include "TempestRules.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

namespace Moonsail
{
static bool Ordinary(const AField& F)
{
    return F.P&&Card(F.P->JourneyId,F.P->Wave)&&F.Trek.Mode(F)&&!F.Practice&&!F.Proof.Active&&
        !F.Story&&!F.P->ReadOnly()&&!F.Vigil.Active&&!F.Summit.Active()&&!F.Dungeon.Active()&&
        !F.Lantern.Active()&&!F.Estuary.Active()&&!F.Opera.Active()&&!F.Passage.Active()&&
        !F.Redoubt.Active()&&F.HasBoss&&!F.BossPending&&F.Trek.Room==F.P->Wave&&
        !F.Trek.Pending&&Driftbound::Signed(*F.P)&&F.Trek.Plan.Room==3&&
        F.BossType==F.Trek.Boss(F.P->TrekLane);
}

static void Fence(AField& F)
{
    if(auto* PC=Cast<APlayerController>(F.GetController()))
    {
        F.Quick.Fence(F,*PC);
        F.PadFeel.Exit(F,*PC);
    }
    F.PadFeel.TriggerHeld=F.Firing=false;
    F.Stick=F.Drift=FVector2D::ZeroVector;
    F.GetCharacterMovement()->StopMovementImmediately();
}

static void Unbind(FHostile& B)
{
    if(!B.MoonRig)return;
    MoonsailVisual::Release(B);
    B.MoonRig.Reset();
}
}

bool FAviary::Eligible(const AField& F)const
{
    return !Travel&&!Active()&&F.Ready&&!F.Clear&&!F.Dead&&!F.Menu&&F.HP>0&&
        Moonsail::Ordinary(F)&&!AviaryLoot::Claimed(F);
}

bool FAviary::Enter(AField& F)
{
    if(!Eligible(F))return false;
    // This one-shot ticket is deliberately never part of UFluxSave. The
    // signed route, current warden and campaign RNG stay authoritative.
    Travel=true;
    Room=F.P->Wave;
    Promised=F.BossType;
    F.Sector();
    Moonsail::Fence(F);
    return true;
}

void FAviary::Reset(AField& F)
{
    if(!Travel&&!InCourt)return;
    Sky.Clear();
    for(auto& B:F.Bots)if(B.Moon.Active)Moonsail::Unbind(B);
    if(Husk)
    {
        Moonsail::Unbind(*Husk);
        if(IsValid(Husk->Actor))Husk->Actor->Destroy();
    }
    const bool Request=Travel&&!InCourt;
    const int32 W=Room,T=Promised;
    *this=FAviary{};
    if(Request){Travel=true;Room=W;Promised=T;}
}

void FAviary::Bind(const AField& F)
{
    if(!Travel)return;
    Travel=false;
    InCourt=F.Ready&&Moonsail::Ordinary(F)&&F.P->Wave==Room&&F.BossType==Promised&&
        !AviaryLoot::Claimed(F);
}

void FAviary::Deploy(AField& F)
{
    F.Left=0;F.Spawn=0;F.BossPending=false;
    const FVector Center=SummitPlan::Center(2);
    if(SummitPlan::Venue(F.GetWorld())!=5||!F.Bots.IsEmpty()||!F.Nav.Walkable(Center))
    {
        Failed=true;
        return;
    }
    // The shell shares a legacy boss classification only. It is never
    // recruited through AddBot, and cannot replace a promise, relic or kill.
    FHostile B{};
    B.Moon.Active=true;B.Type=12;B.Scale=1;B.Turn=180;
    B.Pos=B.Prev=Center;B.Lock=F.GetActorLocation();
    B.Max=B.HP=Moonsail::Health(Room,F.P->Level)*Tempest::Rules(F.ChallengeTier).WardenHP;
    B.Actor=F.GetWorld()->SpawnActor<AActor>();
    if(!IsValid(B.Actor)){Failed=true;return;}
    auto* Root=NewObject<USceneComponent>(B.Actor);
    B.Actor->SetRootComponent(Root);
    Root->RegisterComponent();
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,B.Turn,0));
    if(!MoonsailVisual::Bind(F,B)||!MoonsailVisual::IsBound(B))
    {
        Moonsail::Unbind(B);
        B.Actor->Destroy();Failed=true;return;
    }
    F.Bots.Add(MoveTemp(B));
    auto& Crane=F.Bots.Last();
    MoonsailVisual::Pose(F,Crane,0,0);
    Sky.Bind(F);
    Ready=true;
    F.Nav.Update(F.GetActorLocation());
    FluxWorldSound(F.GetWorld(),780,Crane.At(230),.6f,7000);
}

Wildhunt::FBodySample FAviary::Sample(const FHostile& B,int Slot)
{
    FVector At{};float Radius=0;
    if(MoonsailVisual::Body(B,Slot,At,Radius)&&Radius>0&&!At.ContainsNaN())
        return {At,Radius,Slot>=0&&Slot<=2};
    return {B.At(184),64.f,false};
}

bool FAviary::Strike(AField& F,FHostile& B,int Slot)
{
    if(!InCourt||Won||Failed||F.HP<=0||F.Dead||B.HP<=0||
       !Beat.Hit(B.Moon,Slot))return false;
    const FVector At=Sample(B,Slot).Center;
    if(B.Moon.Stagger>0)
    {
        B.Wind=0;B.Strike=0;
        B.Exposure=Moonsail::Reprieve;
        FluxWorldSound(F.GetWorld(),Slot==0?789:788,At,.62f,6000);
        const auto Y=FRotator(0,B.Turn,0).RotateVector(FVector::RightVector);
        const int Count=F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25?0:
            F.OutputCab.Applied.Flash<100?5:10;
        for(int I=0;I<Count;++I)
        {
            const double A=I*UE_PI*2./Count;
            const FVector Out=FMath::Cos(A)*Y+FMath::Sin(A)*FVector::UpVector;
            F.Particle(At+Out*32.,Out*360.,FVector(26,2,2),.21f,true);
        }
    }
    else if(F.Tune[6]>=.5f&&F.OutputCab.Applied.Flash>25)F.Particle(At,FVector(0,0,120),FVector(28,5,5),.2f,true);
    return true;
}

void FAviary::Damage(AField& F,FHostile& B,float Amount,bool Crit)
{
    if(!InCourt||Won||Failed||!Ready||F.HP<=0||B.HP<=0||!(Amount>0)||!FMath::IsFinite(Amount))return;
    const float Done=FMath::Min(B.HP,Amount*(B.Moon.Stagger>0?1.45f:1.f));
    B.HP-=Done;
    F.Hit=.14f;B.Flash=.13f;
    if(Crit)F.ConfirmCrit=.14f;
    auto* N=F.Numbers.FindByPredicate([&](const FFloatText& T){return T.Recipient.Get()==B.Actor&&T.Life>=.39f;});
    const auto Anchor=B.At(302);
    if(N){N->Amount+=Done;N->Life=.65f;N->Pos=Anchor;N->Crit|=Crit;}
    else if(F.Numbers.Num()<36)F.Numbers.Add({Anchor,Done,.65f,Crit,B.Actor});
    if(F.Age>=LastSound+.09f)
    {
        LastSound=F.Age;
        FluxSoundAtGain(F.GetWorld(),7,.56f);
    }
    if(B.HP>0)return;
    F.ConfirmKill=.21f;
    Completion=Beat.Seconds;
    Won=true;
    B.Moon.Phase=3;
    B.Moon.Stagger=0;
    Beat.RestFor(B.Moon,0);
    B.Wind=B.Strike=0;
    // A real lethal shot expects the bot gone immediately. Keep only
    // the actor and rig to settle the wings, outside the target list.
    Husk=MakeShared<FHostile>(B);
    F.Bots.RemoveAtSwap(0);
}

void FAviary::Stop(AField& F)
{
    const bool Victory=Won,Defeat=Failed&&!Ready;
    F.Sector();
    Moonsail::Fence(F);
    F.AirGate.Restored(F,Victory,Defeat);
    if(!Victory)
    {
        F.Toast=Defeat?TEXT("Flight unavailable   /   Warden restored"):TEXT("Flight ended   /   Warden restored");
        F.ToastTime=2.3f;
    }
}

void FAviary::Resolve(AField& F,float Dt)
{
    if(!InCourt)return;
    if(!Ready){Stop(F);return;}
    if(F.HP<=0||F.GetActorLocation().Z< -300||(!Won&&F.Bots.Num()!=1))Failed=true;
    if(Failed){Stop(F);return;}
    if(!Won)return;
    // No release or profile mutation inside a projectile or enemy iterator.
    if(Landing<=0)
    {
        F.ClearHazards();
        FluxWorldSound(F.GetWorld(),791,Husk->At(165),.75f,7000);
        if(Moonsail::Ordinary(F)&&F.P->Wave==Room&&Promised==F.BossType&&!AviaryLoot::Claimed(F))
        {
            AviaryLoot::Claim(F,Completion,Beat.Breaks);
            F.SavePending=true;
        }
    }
    Landing+=Dt;
    auto& M=Husk->Moon;
    M.Fall=Moonsail::Clamp01(Landing/Moonsail::Collapse);
    MoonsailVisual::Pose(F,*Husk,Dt,0);
    Sky.Tick(F,Dt,3,M.Fall);
    if(M.Fall>=1)Stop(F);
}
