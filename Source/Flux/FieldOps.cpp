#include "FieldOps.h"
#include "Field.h"
#include "AudioFX.h"
#include "Tactics.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace Ironwork
{
namespace Site
{
static bool Clear(const AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static void Sound(AField& F,int Id,FVector P,float Volume=.57f)
{
    FluxWorldSound(F.GetWorld(),Id,P,Volume,4030.f);
}
static int Remaining(const AField& F){return FMath::Max(0,F.Left)+F.Bots.Num();}
static EJob Role(const FHostile& B)
{
    using FluxTactics::ERole;
    const auto RoleId=FluxTactics::Profiles[B.Type].Role;
    return RoleId==ERole::Brawler||RoleId==ERole::Lancer?EJob::Ram:
        RoleId==ERole::Skirmisher||B.Flying()?EJob::Hook:EJob::Sapper;
}
static bool Valid(const FHostile& B)
{
    return B.HP>0&&!B.Cloaked&&!B.Boss()&&IsValid(B.Actor)&&!B.Actor->IsHidden();
}
static const FHostile* Find(const AField& F,TWeakObjectPtr<AActor> Handle)
{
    const auto* Id=Handle.Get();
    if(!Id)return nullptr;
    return F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==Id&&Valid(B);});
}
}
}

bool FFieldOps::Regular(const AField& F)const
{
    return F.P&&F.Ready&&!F.Practice&&!F.Proof.Active&&!F.HasBoss&&F.BossPending&&
        F.HP>0&&F.Wait<=0&&!F.Dead&&!F.Clear;
}
bool FFieldOps::Paid(const AField& F)const
{
    return F.P&&Ironwork::Valid(F.P->Wave,F.P->FoundryWave,F.P->FoundryTier);
}
bool FFieldOps::Eligible(const AField& F)const
{
    return Heat.Phase==Ironwork::EPhase::Idle&&Ironwork::Eligible(Regular(F),Paid(F),
        F.Courier.Running(),Ironwork::Site::Remaining(F));
}
bool FFieldOps::Inside(const AField& F)const
{
    const FVector Here=F.GetActorLocation();
    return FVector::DistSquared2D(Here,Center)<=Ironwork::Radius*Ironwork::Radius&&
        Here.Z>=42.&&Here.Z<335.&&Ironwork::Site::Clear(F,Center+FVector(0,0,126),Here);
}
int32 FFieldOps::Pad(const AField& F)const
{
    const FVector Here=F.GetActorLocation();
    for(int Sign:{-1,1})
        if(FVector::DistSquared2D(Here,Socket(Sign))<Ironwork::Touch*Ironwork::Touch&&
           Ironwork::Site::Clear(F,Here,Socket(Sign)+FVector(0,0,84)))return Sign;
    return 0;
}
bool FFieldOps::Locate(AField& F)
{
    // Query only on an explicit map request. Never reseed the campaign,
    // disturb the current enemy flow or place the machine on the routes.
    if(Chosen)return Ready;
    Chosen=true;
    const auto Stops=FluxObjectiveSites(F.GetWorld());
    const FCollisionQueryParams Query(NAME_None,false,&F);
    FFluxNav Grid=F.Nav;
    Grid.Update(FVector::ZeroVector);
    Ready=Ironwork::Search(uint32(F.LayoutSeed),[&](int X,int Y,int U,int V)
    {
        const FVector At(X,Y,0),Dir(U,V,0);
        for(const auto& P:Stops)if(FVector::DistSquared2D(P,At)<375.*375.)return false;
        for(int J=-8;J<=8;++J)
        {
            const FVector Test=At+Dir*(J*68.);
            if(!Grid.Walkable(Test)||FMath::Abs(Grid.OnFloor(Test).Z)>1.)return false;
        }
        const FVector Half(73.+U*545.,73.+FMath::Abs(V)*545.,104.);
        if(F.GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,110),
            FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(Half),Query))return false;
        if(F.GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,349),
            FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(FVector(114,114,146)),Query))return false;
        FVector Walk=At;
        for(int K=0;K<250&&Walk.Size2D()>146.;++K)Walk=Grid.OnFloor(Walk+Grid.Direction(Walk)*16.);
        if(Walk.Size2D()>146.)return false;
        Center=At;Axis=Dir;
        return true;
    });
    return Ready;
}

void FFieldOps::Reset(AField& F)
{
    Remove(F);
    *this=FFieldOps{};
}
bool FFieldOps::Input(AField& F,bool Open,bool Accept,bool Close,int Step)
{
    if(!Panel)
    {
        if(!Open||Close||Accept||!Regular(F))return false;
        Panel=true;Confirm=false;
        if(Eligible(F))Locate(F);
        FluxSound(F.GetWorld(),13);
        return true;
    }
    // D-pad right closes the ordinary chart but selects the second
    // column inside this page. B/Esc remains back in either context.
    if(Step)
    {
        if(Heat.Busy())Confirm=Step>0;
        else Stoke=Step>0;
        FluxSound(F.GetWorld(),13);
        return true;
    }
    if(Close||Open){Panel=false;return true;}
    if(!Accept)return true;
    if(Heat.Busy())
    {
        if(Confirm)
        {
            Heat.Stop(Ironwork::EReason::Cancel);
            Resolve(F);
        }
    }
    else if(Eligible(F)&&Ready)Start(F);
    else {FluxSound(F.GetWorld(),13);return true;}
    Panel=false;F.Chart=F.Menu=false;
    return true;
}
void FFieldOps::Start(AField& F)
{
    if(!Eligible(F)||!Ready||!Heat.Start(Stoke))return;
    Wave=F.P->Wave;Seed=F.P->CampaignSeed;++Starts;
    Assemble(F);
    Delay=.52f;
    Ironwork::Site::Sound(F,171,Center+FVector(0,0,187));
}
void FFieldOps::Resolve(AField& F)
{
    using namespace Ironwork;
    if(Heat.Phase==EPhase::Pay)
    {
        const bool Alive=F.P&&!F.Practice&&!F.Proof.Active&&F.HP>0&&!F.Dead&&F.P->CampaignSeed==Seed;
        if(Heat.Claim(Wave,F.P?F.P->Wave:0,Paid(F),Alive))
        {
            // Stamp before granting, independently of enemy identity or
            // the lifetime of the simulated press and its projected cells.
            auto* P=F.P.Get();
            P->FoundryWave=Wave;P->FoundryTier=Heat.Stake;
            Gun=P->Equipped;
            const int32 Before=P->Alloy,OldXP=P->GunXP.IsValidIndex(Gun)?P->GunXP[Gun]:0;
            P->GrantAlloy(Alloy(Heat.Stake,Heat.Stoke));P->AwardMastery(Mastery(Heat.Stake));
            Spoils=P->Alloy-Before;XP=P->GunXP.IsValidIndex(Gun)?P->GunXP[Gun]-OldXP:0;
            // Normal loot roll. Do not fulfill a reserved elite order or
            // touch the boss, marked-kill and courier reward counters.
            if(Heat.Stake==3)
            {
                WinId=P->RollLoot(false,VaultTrail::ESource::Hold);
                if(WinId>=0)F.Prize(WinId,Center+FVector(0,0,112));
            }
            Banner=FString::Printf(TEXT("+%d ALLOY    +%d GUN XP%s"),Spoils,XP,
                WinId>=0?TEXT("    + GEAR"):TEXT(""));
            F.SavePending=true;++Banks;
            FluxSound(F.GetWorld(),Heat.Stake==3?178:175);
            F.LineOps.Feedback(F,.39f,.119f,false);
        }
    }
    if(Heat.Phase==EPhase::Miss)
    {
        Banner=Heat.Reason==EReason::Overheat?TEXT("OVERHEAT    /    CHARGE LOST"):
            Heat.Reason==EReason::Cancel?TEXT("ABANDONED    /    NO PAYOUT"):
            Heat.Reason==EReason::Out?TEXT("HORDE CLEARED    /    NO HEAT READY"):
            Heat.Reason==EReason::Late?TEXT("TIME EXPIRED    /    CHARGE LOST"):TEXT("SESSION CLOSED");
        if(F.HP>0&&!F.Dead)FluxSound(F.GetWorld(),177);
    }
    Notice=3.3f;Carrier.Reset();Tell=0;Reached=false;
    for(auto& Member:Crew)Member.Reset();
    Remove(F);
}

void FFieldOps::Choose(AField& F,float Dt)
{
    using namespace Ironwork;
    Scout-=Dt;
    if(Scout>0)return;
    Scout=.28f;
    for(auto& Member:Crew)Member.Reset();
    double Cost[]={1.e10,1.e10,1.e10};
    for(const auto& B:F.Bots)
    {
        // Existing squad directives, medics, scripted specialist steering
        // and the violet hunt retain their original priority and behavior.
        if(!Site::Valid(B)||B.Patrol.Kind||(B.Caravan.Kind||B.Court.Kind)||B.Type==10||B.Disrupt>0||B.Dash>0||B.Stun>0||F.Orders.Slot(B)>=0||
           Wildhunt::New(B.Type)||F.TrailHunt.Target.Get()==B.Actor)continue;
        const auto Role=Site::Role(B);
        const int I=int(Role);
        double D=FVector::Dist2D(B.Pos,Center);
        if(D>3130.)continue;
        if(Carrier.Get()==B.Actor)D*=.6;
        if(D>=Cost[I]||!Site::Clear(F,B.At(102),Center+FVector(0,0,123)))continue;
        Crew[I]=B.Actor;Cost[I]=D;
    }
}
bool FFieldOps::Route(AField& F,const FHostile& B,FVector& Direction,float& Speed)
{
    using namespace Ironwork;
    if(!Heat.Work()||!Site::Valid(B)||B.Boss()||B.EvadeTime>0||B.Blocked>.32f||
       B.Wind>0||B.Dash>0||B.Disrupt>0||B.Stun>0||F.Orders.Slot(B)>=0)return false;
    const auto Type=Site::Role(B);
    if(Crew[int(Type)].Get()!=B.Actor||F.TrailHunt.Target.Get()==B.Actor)return false;
    const FVector To=Center-B.Pos;
    if(To.Size2D()<166.||!Site::Clear(F,B.At(97),Center+FVector(0,0,121)))return false;
    // Rammers threaten the player's side of the ring. Hooks cross to the
    // opposing socket. Sappers keep the conduit at range near cover.
    const int Sign=(B.Lane<0?-1:1)*Heat.Side();
    FVector Destination;
    switch(Type)
    {
    case EJob::Ram:
        if(FVector::DistSquared2D(B.Pos,F.GetActorLocation())<717.*717.)return false;
        Destination=Center+(F.GetActorLocation()-Center).GetSafeNormal2D()*337.;
        break;
    case EJob::Hook:
        Destination=Socket(Sign)+To.GetSafeNormal2D()*-378.;
        break;
    default:
        if(To.Size2D()>1840.)Destination=Center+Axis*(Sign*505.);
        else if(To.Size2D()<813.)Destination=B.Pos-To.GetSafeNormal2D()*354.;
        else Destination=B.Pos+FVector::CrossProduct(To.GetSafeNormal2D(),FVector::UpVector)*(Sign*260.);
        break;
    }
    const FVector Dir=(Destination-B.Pos).GetSafeNormal2D();
    const FVector Probe=B.Pos+Dir*108.;
    if(FVector::DistSquared2D(Destination,B.Pos)<128.*128.||Dir.IsNearlyZero()||!F.Nav.Walkable(Probe)||
       FMath::Abs(F.Nav.OnFloor(Probe).Z-B.Pos.Z)>49.)return false;
    // The caller still resolves separation, ramps and collision each step.
    Direction=Dir;Speed=Type==EJob::Ram?.93f:Type==EJob::Hook?.77f:.56f;
    ++Moves;
    return true;
}
void FFieldOps::Break(AField& F,const FHostile& B)
{
    if(!Carrier.IsValid()||!Heat.Work())return;
    if(Heat.Power&&Inside(F)){Heat.Interrupt(true);++Proofs;}
    Ironwork::Site::Sound(F,173,B.At(144),.59f);
    F.LineOps.Feedback(F,.24f,.081f,false);
    F.Flare(B.At(128),FLinearColor(.15f,1.84f,2.2f),113,.2f,1,1.8f);
    Carrier.Reset();Tell=0;Delay=1.04f;Pulse=.64f;
    ++Disarms;
}
void FFieldOps::Hit(AField& F,const FHostile& B,float Damage,bool Crit)
{
    if(!Heat.Work()||Damage<=0||B.Boss()||F.HP<=0||!B.Actor)return;
    if(Carrier.Get()==B.Actor)
    {
        Charged+=Damage;
        if(B.HP<=0||Crit||Charged>=FMath::Max(1.f,.085f*B.Max)||B.Stun>0)
            Break(F,B);
        return;
    }
    if(B.HP<=0&&Heat.Power&&Inside(F)&&FVector::DistSquared2D(B.Pos,Center)<2900.*2900.)
    {
        Heat.Interrupt(false);++Proofs;
    }
}
void FFieldOps::Combat(AField& F,float Dt)
{
    using namespace Ironwork;
    Choose(F,Dt);
    if(Tell>0)
    {
        const auto* B=Site::Find(F,Carrier);
        if(!B||F.Orders.Slot(*B)>=0||F.TrailHunt.Target.Get()==B->Actor||
           FVector::Dist2D(Center,B->Pos)>Reach(Job)+165.||
           !Site::Clear(F,B->At(117),Center+FVector(0,0,128)))
        {
            Carrier.Reset();Tell=0;Delay=.59f;return;
        }
        if(B->Stun>0||B->Disrupt>0){Break(F,*B);return;}
        Tell-=Dt;
        if(Tell<=0)
        {
            Heat.Drain(Job);
            Site::Sound(F,177,Center+FVector(0,0,148),.44f);
            F.Flare(Center+FVector(0,0,146),FLinearColor(2.34f,.38f,.11f),146,.21f,1,1.17f);
            ++Drains;Delay=.87f;Carrier.Reset();
        }
        return;
    }
    Delay-=Dt;if(Delay>0)return;
    Delay=.22f;
    for(int K=0;K<3;++K)
    {
        const auto* B=Site::Find(F,Crew[(K+Heat.Round+Links)%3]);
        if(!B||B->Stun>0||B->Disrupt>0||B->Dash>0||F.Orders.Slot(*B)>=0||F.TrailHunt.Target.Get()==B->Actor)continue;
        const auto Task=Site::Role(*B);
        if(FVector::Dist2D(Center,B->Pos)>Reach(Task)||
           !Site::Clear(F,B->At(117),Center+FVector(0,0,128)))continue;
        Carrier=B->Actor;Job=Task;Tell=Telegraph(Task);Charged=0;++Links;
        Site::Sound(F,172,B->At(126),.66f);
        return;
    }
}
void FFieldOps::Tick(AField& F,float Dt)
{
    using namespace Ironwork;
    if(Notice>0)Notice-=Dt;
    if(!Heat.Busy()||F.Menu||Dt<=0)return;
    if(!F.P||F.P->CampaignSeed!=Seed||F.P->Wave!=Wave||F.Practice||F.Proof.Active||F.HasBoss||F.Courier.Running())
    {
        Heat.Stop(EReason::Changed);Resolve(F);return;
    }
    const bool Alive=!F.Dead&&F.HP>0&&F.GetActorLocation().Z>=-300;
    const int Remaining=Site::Remaining(F);
    const bool Closing=!F.BossPending||F.Clear;
    const bool Near=Inside(F);
    const bool Ground=F.GetCharacterMovement()->IsMovingOnGround()&&!F.Slip.Traveling()&&F.Slide<=0&&
        (Heat.Phase!=EPhase::Offer||F.GetVelocity().Size2D()<200.);
    const int ChoiceNow=Heat.Phase==EPhase::Offer&&Near?Pad(F):0;
    const bool Hot=((F.GetActorLocation()-Center)|Axis)*Heat.Side()>0.;
    Phase+=Dt;Pulse=FMath::Max(0.f,Pulse-Dt);
    const auto Before=Heat.Phase;
    const bool WasWarning=Heat.Warn();
    if(Heat.Work()&&Alive&&!Closing&&Remaining>2)Combat(F,Dt);
    Heat.Step(Dt,{Near,Hot,Ground,Alive,Closing,ChoiceNow,Remaining});
    if(Heat.Phase==EPhase::Pay||Heat.Phase==EPhase::Miss){Resolve(F);return;}
    if(Heat.Phase!=Before)
    {
        Carrier.Reset();Tell=0;Delay=.41f;Scout=0;
        for(auto& Member:Crew)Member.Reset();
        if(Heat.Work())
        {
            if(Before==EPhase::Offer)++Spins;
            Site::Sound(F,176,Center+FVector(0,0,179));F.LineOps.Feedback(F,.33f,.092f,false);
        }
        else if(Heat.Phase==EPhase::Offer)
        {
            Site::Sound(F,174,Center+FVector(0,0,179));
            F.LineOps.Feedback(F,.48f,.11f,false);
        }
    }
    if(!WasWarning&&Heat.Warn())
    {
        ++Vents;Site::Sound(F,171,Socket(Heat.Side()),.38f);
    }
    Reached=Near;
    Display(F);
}
