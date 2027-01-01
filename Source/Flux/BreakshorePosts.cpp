#include "BreakshorePosts.h"
#include "Field.h"
#include "Breakshore.h"
#include "Wildcoast.h"
#include "Crossrail.h"
#include "Causeway.h"
#include "BreadcrumbPath.h"
#include "BreakshorePostPath.h"
#include "AudioFX.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace BreakshorePosts
{
#include "BreakshorePostArt.inl"

void FPair::Clear(bool Preserve)
{
    const auto Previous=Merit;
    for(auto& Post:Site)if(auto* Old=Post.Body.Get())Old->Destroy();
    *this=FPair{};
    if(Preserve){
        Merit=Previous;
        if(Merit.Active())Merit.State=EMerit::Expired;
    }
}

void FPair::Begin(AField& F)
{
    if(!F.P||F.P->JourneyId<0||F.P->JourneyId>2||F.Practice||F.Proof.Active||
       F.Automation||F.Vigil.Active||F.IsleRun.Active())return;
    Surge=FSwarmRun::Active(F)?F.Swarm.Clock.Surge:0;
    Pending=true;
}

// Reuse the encounter's immutable flow field. Search two independent arcs
// with a private deck, keeping the starting corridor and every pickup clear.
bool FPair::Install(AField& F)
{
    auto* World=F.GetWorld();
    const auto& Nav=F.Nav;
    const auto Origin=Nav.OnFloor(F.GetActorLocation());
    if(!World||!F.P||!Nav.Connected(Origin))return false;
    Order.Deal(uint32(F.Seed),F.P->Wave,F.P->JourneyId,Surge);
    FRandomStream Deck(int32(Mix(Order.Key+uint32(Attempts))));
    TArray<FVector> Reserved=FluxObjectiveSites(World);
    Reserved.Append(FluxSurveySites(World));
    for(const auto& Item:F.Supplies)Reserved.Add(Item.Pos);
    for(const auto& Route:F.SkySteps.Routes){
        Reserved.Add(Route.Launch());
        for(int J=0;J<Route.Steps;++J)Reserved.Add(Route.At(J));
    }
    for(int J=0;J<24;++J)Reserved.Add(FluxSpawn(World,J));
    if(const auto* Tide=Rainfront::Find(World);Tide&&Tide->Sites.Ready())
        for(const auto& Lake:Tide->Sites.Lake)Reserved.Add(Lake);
    if(const auto* Coast=Wildcoast::Find(World);Coast&&Coast->SitesPlan.Active())
        for(const auto& Well:Coast->SitesPlan.Wells)Reserved.Add(Well);
    if(const auto* Bells=Causeway::Find(World);Bells&&Bells->Sites.Active())
        for(const auto& Bell:Bells->Sites.Bells)Reserved.Add(Bell);
    if(const auto* Rail=Crossrail::Find(World);Rail&&Rail->Sites.Active())
        for(const auto& Pad:Rail->Sites.Pads)Reserved.Add(Pad);
    if(const auto* Shore=Breakshore::Find(World))
        for(int J=0;J<Shore->Sites.Num;++J)Reserved.Add(Shore->Sites.Pad[J]);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FieldStationSite),false,&F);
    FBreadcrumbPath Path;
    TArray<FVector> FirstApproach;
    double FirstLeg=0;
    const auto Safe=[&](FVector& Foot,FVector Inward,int Seat)
    {
        if((Foot.X>0&&FMath::Abs(Foot.Y)<520.)||Highline::Reserved(Nav.Spans,Foot,270.)||
           !Nav.Connected(Foot)||!Nav.Walkable(Foot))return false;
        const auto Gap=FVector::DistSquared2D(Foot,Site[0].Floor);
        if(Seat&&(Gap<1720.*1720.||Gap>6500.*6500.))return false;
        for(const auto& Other:Reserved)if(FVector::DistSquared2D(Foot,Other)<430.*430.)return false;
        const auto Across=FVector(-Inward.Y,Inward.X,0);
        const FVector Stand=Foot+StandOff*Inward;
        for(auto P:{Foot+Across*120.,Foot-Across*120.,Foot-Inward*120.,Stand,Stand+Across*72.,Stand-Across*72.})
            if(!Nav.Walkable(P)||!Nav.Connected(P)||FMath::Abs(Nav.OnFloor(P).Z-Foot.Z)>16.)return false;
        if(!Path.Build(Nav,Origin,Stand,false))return false;
        // At spawn the two paths share the starting floor. Leave enough
        // time to stop and focus at the far end at regular walking speed.
        // Later surges may start on the opposite edge of the district.
        if(Path.Length>4700.+Origin.Size2D())return false;
        if(Seat&&Path.Length+FirstLeg>LinkBudget&&!ShortLink(Nav,FirstApproach,Path.Legs))return false;
        FHitResult Hit;
        const auto Lift=FVector(0,0,68);
        if(!World->LineTraceSingleByChannel(Hit,Foot+Lift,Foot-Lift,ECC_Visibility,Query)&&
           !World->LineTraceSingleByChannel(Hit,Foot+Lift,Foot-Lift,ECC_Pawn,Query))return false;
        if(FMath::Abs(Hit.ImpactPoint.Z-Foot.Z)>18.||Hit.ImpactNormal.Z<.94)return false;
        Foot.Z=Hit.ImpactPoint.Z;
        const auto Air=FVector(0,0,99);
        const auto Space=FCollisionShape::MakeBox(FVector(78,78,90));
        for(const auto& At:{Foot+Air,Stand+Air})
            if(World->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Visibility,Space,Query)||
               World->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Pawn,Space,Query))return false;
        if(World->LineTraceTestByChannel(Stand+FVector(0,0,151),Foot+FVector(0,0,118),ECC_Visibility,Query))return false;
        if(!Seat){
            FirstLeg=Path.Length;
            FirstApproach=Path.Legs;
        }
        return true;
    };
    const double Mirror=(Order.Key&1u)?-1.:1.;
    for(int Seat=0;Seat<2;++Seat){
        bool Found=false;
        // Keep the normal draw on opposite banks. If a displaced Swarm
        // start makes every crossing too long, also try a separated pair
        // on one bank. The normal distance and sight tests still apply.
        const int Extra=Seat&&Origin.Size2D()>600.?36:0;
        for(int J=0;J<144+Extra;++J){
            const double Angle=(Seat&&J<144?Mirror:-Mirror)*Deck.FRandRange(16.f,164.f);
            const auto Radial=FRotator(0,Angle,0).Vector();
            auto Foot=Nav.OnFloor(Radial*Deck.FRandRange(1580.f,3580.f));
            if(!Safe(Foot,-Radial,Seat))continue;
            Site[Seat].Floor=Foot;Found=true;break;
        }
        if(!Found)return false;
    }
    for(int Seat=0;Seat<2;++Seat){
        const auto Foot=Site[Seat].Floor;
        if(!Workshop::Build(World,Site[Seat],Order.Type[Seat],Seat,Foot,(-Foot).GetSafeNormal2D().Rotation())){
            for(auto& Post:Site)if(auto* Old=Post.Body.Get())Old->Destroy();
            return false;
        }
    }
    Live=true;Pending=false;UpdateArt();return true;
}

void FPair::UpdateArt()
{
    for(int J=0;J<2;++J){
        auto& Post=Site[J];
        const int NewTone=Decision.State==EStep::Spent?3:Decision.Entered()?(J==Decision.Start?1:2):0;
        if(NewTone==Post.Tone)continue;
        if(auto* Glow=Post.Signal.Get()){
            const auto Tint=NewTone==3?FLinearColor(.09f,.16f,.22f):NewTone==2?FLinearColor(1.8f,1.6f,.58f):
                NewTone==1?FLinearColor(.24f,.65f,.77f):Workshop::Hue(Order.Type[J]);
            Glow->SetVectorParameterValue(TEXT("Color"),Tint);
            Post.Tone=NewTone;
        }
    }
}

int FPair::Focus(const AField& F)
{
    Nearby=-1;
    if(!Live||Decision.State==EStep::Spent||!F.Eye)return -1;
    const auto Here=F.GetActorLocation();
    const auto Feet=Here.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const auto Eye=F.Eye->GetComponentLocation();
    Facing=F.GetControlRotation().Vector();
    for(int J=0;J<2;++J){
        const auto& Post=Site[J];
        if(!Post.Body.IsValid()||FMath::Abs(Feet-Post.Floor.Z)>45.)continue;
        const double Range=FVector::DistSquared2D(Here,Post.Floor);
        if(Range>Sight*Sight)continue;
        const auto To=Post.Emblem()-Eye;
        const auto Depth=(Facing|To);
        if(Depth<42.||Depth<.73*To.Size()||
           F.GetWorld()->LineTraceTestByChannel(Eye,Post.Emblem(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
        Nearby=J;
        if(Range>Radius*Radius||Depth<.98*To.Size()||(To-Depth*Facing).SizeSquared()>37.*37.)return -1;
        // A hostile stepping into the reticle must never act as an interact prompt.
        for(const auto& B:F.Bots)if(B.HP>0&&IsValid(B.Actor)&&!B.Cloaked){
            const auto Offset=B.At(84)-Eye;
            const auto Along=Offset|Facing;
            if(Along>0&&Along<Depth&&(Offset-Along*Facing).SizeSquared2D()<FMath::Square(60.*B.Scale)&&
               FMath::Abs(Offset.Z-Along*Facing.Z)<92.*B.Scale){Nearby=-1;return -1;}
        }
        return J;
    }
    return -1;
}

// Campaign, Expedition and Swarm can each make this choice. A practice
// weapon, an unranked loadout or a side activity can never earn it.
static bool RegularMerit(const AField& F)
{
    return F.P&&F.P->JourneyId>=0&&F.P->JourneyId<3&&!F.Practice&&!F.Proof.Active&&
        !F.Automation&&!F.Vigil.Active&&!F.IsleRun.Active()&&!F.P->Bench.Loan&&!F.P->ReadOnly();
}

bool FPair::Offer(const AField& F)const
{
    return F.ChallengeTier>0&&RegularMerit(F)&&Merit.Offer(F.P->TempestDraft(),F.P->Wave,F.P->Level,true);
}

void FPair::Mark(const AField& F,const FHostile& Bot,bool Crit,bool& Used)
{
    if(Used||!Merit.ValidShot(Crit,F.SinceHit)||!Bot.Actor||!(Bot.HP>0.f))return;
    // FFluxShotMarks travels with every pellet and every piercing sweep.
    // Reserve the trigger here. Only post-mitigation damage can advance it.
    Used=true;
    Candidate=Bot.Actor;
    ContactTime=F.Clock;
}

bool FPair::Match(const AField& F,const FHostile& Bot)
{
    const bool Same=ContactTime==F.Clock&&Candidate.IsValid()&&Candidate.Get()==Bot.Actor;
    ContactTime=-1;Candidate.Reset();
    return Same;
}

void FPair::Hit(AField& F,const FHostile& Bot,float Before,bool Crit)
{
    if(!(Before>0.f&&Bot.HP<Before)||!FMath::IsFinite(Bot.HP)||!FMath::IsFinite(Before)||
       F.HP<=0||F.Clear||F.Dead||!RegularMerit(F))return;
    if(Merit.Hit(Crit,F.SinceHit)&&Merit.Banked())MeritNote=3.4f;
}

void FPair::Settle(AField& F)
{
    if(!Merit.Attempted()||!F.P)return;
    auto& P=*F.P;
    const bool Allowed=RegularMerit(F)&&F.Clear&&!F.Dead&&F.HP>0&&P.Wave>=2&&
        F.ChallengeTier==Merit.Tier;
    Merit.Settle(P.TempestDraft(),P.Wave>=2?P.Wave-1:0,F.FinalBounty,Allowed,[&](int Amount){
        return P.GrantStudySparks(Amount);
    });
}

void FPair::Pay(AField& F,bool Both)
{
    Grant.Start(Order,Decision.Start,Both);
    if(Offer(F))Merit.Start(Order.Type[Decision.Start],F.P->TempestDraft(),F.P->Wave,F.P->Level,true);
    if(Grant.Has(ECard::Guard))F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*.12f);
    if(Grant.Has(ECard::Spotter))F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+15.f);
    if(Grant.Has(ECard::Stride)){
        F.DashCD=0;
        F.Turbo=FMath::Max(F.Turbo,Grant.Time);
    }
    Nearby=-1;Note=2.f;Active(F,0.f);
}

void FPair::Active(AField& F,float Dt)
{
    if(Grant.Time<=0)return;
    const auto Here=F.GetActorLocation();
    if(Grant.Catch>0&&Grant.Has(ECard::Guard)){
        for(int J=F.Bolts.Num()-1;J>=0&&Grant.Catch>0;--J){
            const auto& Shot=F.Bolts[J];
            const auto Gap=Here-Shot.Pos;
            if(Shot.StitchProtected||Shot.BossStrike||Shot.Thunder||Shot.Life<=0||
               Gap.SizeSquared()>530.*530.||(Shot.Velocity|Gap)<=0||
               F.GetWorld()->LineTraceTestByChannel(Here,Shot.Pos,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
            F.Burst(Shot.Pos,4,true);
            if(Shot.Orb)F.Recycle(Shot.Orb);
            F.Bolts.RemoveAtSwap(J);--Grant.Catch;++Catches;
        }
    }
    if(Grant.Has(ECard::Spotter)){
        Grant.Pulse-=Dt;
        if(Grant.Pulse<=0){
            int Hits=0;
            for(auto& B:F.Bots){
                if(B.HP<=0||!IsValid(B.Actor)||B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind||
                   B.Court.Kind||B.StitchProtected||B.Cloaked||B.Moon.Active||
                   FVector::DistSquared(Here,B.Pos)>2800.*2800.||!F.Calling.Visible(F,Here,B.At(84),B.Actor))continue;
                B.Marked=FMath::Max(B.Marked,2.f);++Painted;
                if(++Hits==4)break;
            }
            Grant.Pulse=Hits?1.7f:.45f;
        }
    }
    if(Grant.Refund>0&&Grant.Has(ECard::Stride)&&F.Evade>0&&F.DashCD>0){
        F.DashCD=0;--Grant.Refund;++Refunds;
    }
    Grant.Time=FMath::Max(0.f,Grant.Time-Dt);
}

void FPair::Step(AField& F,float Dt,bool Aiming,bool Firing)
{
    if((!Live&&!Pending)||!F.P||!F.Ready||F.Dead||F.Clear||F.HP<=0||F.Menu||F.Chart||F.ConfirmQuit||
       F.Wait>0||F.Swarm.Resting(F)||F.Trek.Choosing(F))return;
    if((Merit.Active()||Merit.Banked())&&F.ChallengeTier!=Merit.Tier){Merit.Cancel();MeritNote=3.4f;}
    if(FSwarmRun::Active(F)&&Surge!=F.Swarm.Clock.Surge){Clear(true);Begin(F);}
    if(Pending){
        if((Cool-=Dt)>0||!F.Nav.Connected(F.Nav.OnFloor(F.GetActorLocation())))return;
        if(!Install(F)){
            Cool=.5f;
            if(++Attempts>=5)Pending=false;
            return;
        }
    }
    if(!Live)return;
    if(!Site[0].Body.IsValid()||!Site[1].Body.IsValid()){Clear(true);return;}
    MeritNote=FMath::Max(0.f,MeritNote-Dt);
    if(Merit.Active()){
        Merit.Tick(Dt);
        if(!Merit.Active())MeritNote=2.f;
    }
    Note=FMath::Max(0.f,Note-Dt);
    Active(F,Dt);
    if(Decision.State==EStep::Spent)return;
    const bool Steady=F.GetCharacterMovement()->IsMovingOnGround()&&!F.Slip.IsTethered()&&!F.Slip.Riding()&&
        F.Evade<=0&&F.Slide<=0&&F.GetVelocity().SizeSquared2D()<=145.*145.&&!Firing&&F.Fire<=0&&F.Reload<=0&&F.Swap<=0;
    const auto Event=Decision.Step(Dt,Focus(F),Aiming,Steady);
    if(Event==EEvent::None)return;
    if(Event==EEvent::Single||Event==EEvent::Pair)Pay(F,Event==EEvent::Pair);
    if(Event==EEvent::Expire)Note=1.6f;
    UpdateArt();
    if(!Quiet&&Event!=EEvent::Leave&&Event!=EEvent::Expire){
        const int Seat=Event==EEvent::Pair?1-Decision.Start:Decision.Start;
        FluxWorldSound(F.GetWorld(),Event==EEvent::Pick?449:2416+int(Order.Type[Seat]),Site[Seat].Emblem(),.4f,2250.f);
    }
}
}
