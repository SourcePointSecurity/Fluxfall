#include "SkyTithe.h"
#include "AudioFX.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace SkyTithe
{
static bool Eligible(const AField& F)
{
    return F.P&&F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave&&!F.HasBoss&&
           !F.Dungeon.Active()&&!F.Summit.Active()&&!F.Vigil.Active&&!F.P->ReadOnly();
}
static bool Clear(const AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static bool Safe(const AField& F)
{
    return F.Ready&&!F.Menu&&!F.Chart&&!F.Dead&&!F.Clear&&F.HP>0&&F.Wait<=0&&F.Eye;
}
static bool AtSite(const AField& F,FVector Base,double Size)
{
    const FVector P=F.GetActorLocation();
    return !F.GetCharacterMovement()->IsFalling()&&FMath::Abs(P.Z-Base.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight())<46.&&
           FVector::DistSquared2D(P,Base)<=Size*Size&&Clear(F,P,Base+FVector(0.,0.,48.));
}
}

void FSkyTithe::Erase()
{
    if(Owner.IsValid())Owner->Destroy();
    Owner.Reset();
    Queued=SkyTithe::EMark::None;
}

void FSkyTithe::Reset(AField&)
{
    Erase();
    *this=FSkyTithe{};
}

bool FSkyTithe::Deploy(AField& F)
{
    auto* World=F.GetWorld();
    const auto Jobs=FluxObjectiveSites(World),Survey=FluxSurveySites(World);
    auto Floor=[&](FVector P){return F.Nav.Walkable(P)&&FMath::Abs(F.Nav.OnFloor(P).Z)<1.;};
    auto Clear=[&](FVector P){
        for(auto Q:Jobs)if(FVector::Dist2D(P,Q)<248.)return false;
        for(auto Q:Survey)if(FVector::Dist2D(P,Q)<248.)return false;
        for(const auto& S:F.Supplies)if(FVector::Dist2D(P,S.Pos)<148.)return false;
        return true;
    };
    FCollisionQueryParams Ignore(NAME_None,false,&F);
    const auto Hull=FCollisionShape::MakeBox(FVector(180,180,90));
    auto Air=[&](FVector A,FVector B,double Alt){
        const FVector Lift(0,0,Alt);
        if(World->SweepTestByChannel(A+Lift,B+Lift,FQuat::Identity,ECC_Visibility,Hull,Ignore))return false;
        // Check the suspended box and its entire descent, not just the deck.
        const FVector Middle=Lane.B;
        return !World->SweepTestByChannel(Middle+Lift,Middle+FVector(0,0,56),FQuat::Identity,
                     ECC_Visibility,FCollisionShape::MakeSphere(50.f),Ignore);
    };
    const int Seed=int(uint32(F.P->CampaignSeed)+7919u*uint32(Room));
    if(!Lane.Plan(Seed,Floor,Clear,Air)||!Assemble(F))return false;
    Run.Stage=SkyTithe::EStage::Drift;
    Pose(F,0.f);
    return true;
}

SkyTithe::EMark FSkyTithe::Reticle(const AField& F)const
{
    using namespace SkyTithe;
    if(!VisibleEvent()||!F.Eye)return EMark::None;
    const FVector Eye=F.Eye->GetComponentLocation(),Ray=F.GetControlRotation().Vector();
    double Best=1.;
    EMark Selection=EMark::None;
    auto Try=[&](FVector Target,EMark Key){
        const FVector V=Target-Eye;
        const double Depth=V|Ray;
        const double Size=RadiusAt(Key,Depth);
        if(Size<=0.)return;
        const double Error=(V-Ray*Depth).SizeSquared()/(Size*Size);
        if(Error>=Best||!Clear(F,Eye,Target))return;
        // Hostiles use analytic hit samples. Resist triggering the bonus
        // while the player's target is an opponent in front of the rig.
        for(const auto& B:F.Bots){
            if(B.HP<=0)continue;
            for(float H:{60.f,122.f,166.f}){
                const FVector Center=B.At(H)-Eye;
                const double D=Center|Ray;
                if(D>0.&&D<Depth&&(Center-Ray*D).Size()<49.*B.Scale)return;
            }
        }
        Selection=Key;Best=Error;
    };
    if(Run.Stage==EStage::Drift)Try(Core,EMark::Core);
    if(Run.Stage==EStage::Bid){Try(Left,EMark::Fork);Try(Right,EMark::Gun);}
    if(Run.Stage==EStage::Tell)Try(Vent(),Run.Vent());
    return Selection;
}

// Treat the fire-control link as a radio pulse sampled on the actual weapon
// release. Never consume a bullet, projectile, hit or mastery callback here.
void FSkyTithe::Shot(AField& F)
{
    using namespace SkyTithe;
    if(!VisibleEvent()||Queued!=EMark::None||!Safe(F)||!Eligible(F)||
       !F.BossPending||Room!=F.P->Wave||F.P->TithePaidWave>=Room)return;
    if(Run.Stage==EStage::Bid){if(!Primed)return;Primed=false;}
    Queued=Reticle(F);
}

void FSkyTithe::Feedback(AField& F,SkyTithe::EBeat Event)
{
    using namespace SkyTithe;
    auto Local=[&](int Id,FVector P,float Volume=.62f){
        FluxWorldSound(F.GetWorld(),Id,P,Volume,3750.f);
    };
    switch(Event)
    {
    case EBeat::Catch:
        Dock=Along;
        Primed=false;
        F.Motes.Emit(F,AetherFX::ECue::Lock,Core,Lane.B-Core);
        Local(525,Core);
        F.Flare(Core,FLinearColor(.21f,1.3f,1.62f),93,.38f,1,1.8f);
        break;
    case EBeat::Send:
        Dock=Along;
        Run.Reverse=FVector::DistSquared2D(F.GetActorLocation(),Lane.C)>
            FVector::DistSquared2D(F.GetActorLocation(),Lane.A);
        Local(526,Run.Stage==EStage::Fly?Left:Right);break;
    case EBeat::Gate:{
        Dock=Along;
        const FVector Point=Run.Wins==1?(Run.Reverse?Lane.C:Lane.A):(Run.Reverse?Lane.A:Lane.C);
        Local(527,Point+FVector(0,0,50));
        F.Flare(Point+FVector(0,0,18),FLinearColor(.13f,1.3f,1.45f),124,.4f,1,1.6f,true);
        break;
    }
    case EBeat::Wind:
        Pulse=F.GetActorLocation();Pulse.Z=0;
        ++Warnings;
        Local(528,Vent(),.73f);break;
    case EBeat::Impact:{
        const FVector Origin=Pulse+FVector(0,0,39);
        Local(529,Origin);
        F.Flare(Origin,FLinearColor(1.4f,.56f,.15f),Radius,.33f,1,1.65f,true);
        const FVector P=F.GetActorLocation();
        const double Feet=P.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if(Threatened(FVector::Dist2D(P,Pulse),Feet)&&Clear(F,Vent(),Origin)&&Clear(F,Origin,P))
        {
            const float Old=F.HP+F.Shield;
            // A small optional attack should not scale into a lethal wall
            // at high waves. Preserve armor, evasions and actual hit logic.
            const float Factor=1.032f+.05f*(Room-1)+.078f*FMath::Max(0,Room-15);
            F.TakeHit(10.f/Factor,false,{ImpactCue::EKind::Blast,Origin-P});
            if(F.HP+F.Shield<Old)++Hits;
        }
        break;
    }
    case EBeat::Crack:{
        ++Interrupted;
        const FVector LensAt=Run.Wins==1?Right:Left;
        F.Motes.Emit(F,AetherFX::ECue::Vent,LensAt,LensAt-At);
        Local(530,LensAt);
        F.Flare(LensAt,FLinearColor(1.f,.55f,.19f),110,.33f,2,1.6f);
        break;
    }
    case EBeat::Bank:{
        const auto Tier=Run.Payoff;
        if(!Eligible(F)||!Pay(*F.P,Room,Tier))break;
        if(Tier==EPath::Race){
            const float Limit=F.P->MaxHP()*.22f;
            F.Shield=FMath::Max(F.Shield,FMath::Min(Limit,F.Shield+.64f*Limit));
        }
        F.SavePending=true;
        const FVector Prize=Lane.B+FVector(0,0,65);
        F.Motes.Emit(F,AetherFX::ECue::Receipt,Prize);
        Local(531,Prize,.73f);
        F.Flare(Prize,FLinearColor(.31f,1.25f,.83f),105,.58f,1,1.8f);
        if(Tier==EPath::Duel)
            F.Message(FString::Printf(TEXT("CANNON BROKEN   /   +34 ALLOY   +65 %s XP"),UFluxSave::SpellName(F.P->SpellSlot(0))),-1);
        else F.Message(Tier==EPath::Race?TEXT("SKY RUN   /   +28 ALLOY   +120 MASTERY   WARD"):
            TEXT("SKY TITHE   /   +12 ALLOY   +45 MASTERY"),-1);
        break;
    }
    case EBeat::Leave:if(Seen)Local(532,At,.28f);break;
    default:break;
    }
}

void FSkyTithe::Step(AField& F,float Dt)
{
    using namespace SkyTithe;
    if(!F.Trek.Mode(F)&&!Room)return;
    if(Room&&Run.Stage==EStage::Absent)return;
    if(!Eligible(F)||F.HP<=0||F.Dead||F.Clear||F.GetActorLocation().Z< -300.||(Room&&Room!=F.P->Wave))
    {
        if(Room)Reset(F);
        return;
    }
    if(!Safe(F)||Dt<=0.f)return;
    if(!Room){
        Room=F.P->Wave;
        if(Visit(F.P->CampaignSeed,Room)!=Room||F.P->TithePaidWave>=Room||!F.BossPending||!Deploy(F))return;
    }
    if(!Owner.IsValid())return;
    const bool Closed=!F.BossPending||F.Bots.ContainsByPredicate([](const FHostile& B){return B.Principal();});
    if(Closed){
        if(!Run.Terminal())Feedback(F,Run.Close());
        Erase();return;
    }
    if(Run.Terminal()){
        Run.Since+=Dt;
        if(Run.Since>1.52)Erase();
        else Pose(F,Dt);
        return;
    }
    if(Run.Stage==EStage::Drift&&F.Left+F.Bots.Num()<5&&Queued==EMark::None){
        Feedback(F,Run.Close());Erase();return;
    }
    FSample In;
    In.Tap=Queued;Queued=EMark::None;
    const FVector P=F.GetActorLocation();
    if(Run.Stage==EStage::Bid||Run.Stage==EStage::Lower)In.Base=AtSite(F,Lane.B,BaseRange);
    if(Run.Stage==EStage::Fly)In.Gate=AtSite(F,Goal(),Grab);
    In.Far=FVector::DistSquared2D(P,Lane.B)>2500.*2500.;
    if(Run.Stage==EStage::Coast&&Run.Since>.84&&!In.Far&&!F.GetCharacterMovement()->IsFalling()&&
       FMath::Abs(P.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight())<32.)
        In.Line=Clear(F,Vent(),FVector(P.X,P.Y,42.));
    if(Run.Stage==EStage::Bid&&!F.Firing&&F.Fire<=0)Primed=true;
    const auto Event=Run.Step(FMath::Min(.12,double(Dt)),In);
    Feedback(F,Event);
    Pose(F,Dt);
    if(Event!=EBeat::Quiet||Run.Age>=NextTrace){
        NextTrace=Run.Age+.076;
        const FVector Eye=F.Eye->GetComponentLocation();
        Seen=FVector::DistSquared2D(P,At)<2880.*2880.&&Clear(F,Eye,Core);
        BoxSeen=Run.Engaged()&&Clear(F,Eye,Lane.B+FVector(0,0,56));
        LiveLeft=Seen&&Clear(F,Eye,Left);LiveRight=Seen&&Clear(F,Eye,Right);
        Lens=Seen&&(F.GetControlRotation().Vector()|(At-Eye).GetSafeNormal())>.925;
        if(Seen&&!Heard&&Run.Stage==EStage::Drift){Heard=true;FluxWorldSound(F.GetWorld(),524,At,.59f,3300);}
    }
}
