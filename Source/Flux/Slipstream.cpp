#include "Slipstream.h"
#include "Longreach.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Slipstream
{
static FVector World(V P){return {P.X,P.Y,P.Z};}
static V Local(FVector P){return {P.X,P.Y,P.Z};}
static bool Visible(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static bool Clear(AField& F,FVector A,FVector B)
{
    const auto* C=F.GetCapsuleComponent();
    const auto Shell=FCollisionShape::MakeCapsule(C->GetScaledCapsuleRadius()+9.f,C->GetScaledCapsuleHalfHeight()+5.f);
    return !F.GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Shell,FCollisionQueryParams(NAME_None,false,&F));
}
static bool Flat(const AField& F,V P)
{
    if(!P.Inside())return false;
    const FVector At=World(P);
    return F.Nav.Walkable(At)&&FMath::Abs(F.Nav.OnFloor(At).Z)<1.;
}
static bool Corridor(AField& F,const FArc& Arc,double Lane,int Begin=0)
{
    if(!Flat(F,Arc.At(1.,Lane))||!Flat(F,Arc.At(.93,Lane)))return false;
    // Reject shortcuts across a nav wall, including short partition walls.
    // No playable change of floor. The landing must be open all the way down.
    for(int I=Begin;I<=Segments*2;I++)
        if(!Flat(F,Arc.At(double(I)/(Segments*2),Lane)))return false;
    FVector P=World(Arc.At(double(Begin)/(Segments*2),Lane));
    for(int I=Begin+2;I<=Segments*2;I+=2)
    {
        const FVector Next=World(Arc.At(double(I)/(Segments*2),Lane));
        if(!Clear(F,P,Next))return false;
        P=Next;
    }
    // Reserve one extra frame at the fastest exit speed and a safe
    // landing footprint before momentum is handed back to normal movement.
    const V Buffer=Arc.At(1.,Lane)+Arc.Along*112.;
    return Flat(F,Buffer)&&Clear(F,P,World(Buffer));
}
static bool OpenSite(AField& F,V At,const FArc& Trial)
{
    if(!Flat(F,At)||!Flat(F,Trial.From)||!Flat(F,Trial.At(.5)))return false;
    const FVector Halo=World(At);
    if(!Visible(F,World(Trial.From),Halo)||!Visible(F,Halo-FVector(0,0,540),Halo+FVector(0,0,166)))return false;
    if(F.GetWorld()->OverlapBlockingTestByChannel(Halo,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeSphere(106.f),FCollisionQueryParams(NAME_None,false,&F)))return false;
    if(!Corridor(F,Trial,0.))return false;
    // Every advertised run-up supports low and high jumps, including
    // low-gravity districts. Require room for at least one wide turn.
    for(double Z:{130.,258.,328.})
    {
        FArc Extra;
        V Start=Trial.From;Start.Z=Z;
        if(!Extra.Make(Start,At)||!Corridor(F,Extra,0.))return false;
    }
    return Corridor(F,Trial,-230.)||Corridor(F,Trial,230.);
}
static void Sound(AField& F,int Id,float Volume)
{
    FluxWorldSound(F.GetWorld(),Id,F.GetPawnViewLocation(),Volume,1700.f);
}
}

void FSlipstream::Reset(AField& F)
{
    if(auto* Existing=FluxWind(F.GetWorld()))Existing->Online=false;
    for(auto& B:Beacon)if(B.Ring.IsValid())B.Ring->DestroyComponent();
    for(auto& P:Thread)if(P.IsValid())F.Recycle(P.Get());
    *this=FSlipstream{};
}

void FSlipstream::Deploy(AField& F)
{
    using namespace Slipstream;
    Reset(F);
    if(F.Proof.Active||F.Practice||FParse::Param(FCommandLine::Get(),TEXT("NoSlipstream")))return;
    FSite Reservations[2];
    auto* Scene=FluxWind(F.GetWorld());
    Wind.Present=Scene&&Scene->Plan.Lanes.Num()==2;
    if(Wind.Present)
    {
        for(int I=0;I<2;++I)
        {
            const auto& Run=Scene->Plan.Lanes[I];
            Reservations[I]={Local(Run.At(Longreach::Hook,0,Height)),Local(Run.At(Longreach::Hook-1420.,0,176.))};
        }
    }
    Layout.Build(uint32(F.LayoutSeed),[&](V Pos,const FArc& Check){return OpenSite(F,Pos,Check);},
        Reservations,Wind.Present?2:0);
    if(Wind.Present)Scene->Online=Layout.Count>0;
    for(int I=0;I<Layout.Count;++I)
    {
        auto* M=NewObject<UProceduralMeshComponent>(&F);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCanEverAffectNavigation(false);
        M->SetCastShadow(false);
        M->SetWorldLocation(World(Layout.Points[I].Ring));
        Beacon[I].Lamp=Carillon::Load(M,TEXT("slip_halo"));
        Beacon[I].Ring=M;
        M->SetVisibility(false);
        M->RegisterComponent();
        if(M->GetNumSections()==0){Reset(F);return;}
    }
}

void FSlipstream::Sever(AField& F,bool Stop)
{
    if(!IsTethered())return;
    auto* Motion=F.GetCharacterMovement();
    if(Stop)
    {
        // Tighten the brake on deliberate drop. Preserve lateral momentum
        // without launching up through the overhead ring.
        auto V=Motion->Velocity.GetClampedToMaxSize2D(645.);
        V.Z=FMath::Min(-140.,V.Z);
        Motion->Velocity=V;
        ++Drops;
    }
    Hook=INDEX_NONE;
    Bonus=false;
    for(auto& S:Thread)if(S.IsValid())F.Recycle(S.Get());
    Thread.Reset();
    Slipstream::Sound(F,114,.46f);
}

void FSlipstream::Suspend(AField& F)
{
    if(!Layout.Count)return;
    Journey.Armed=false;
    Target=PreviousTarget=INDEX_NONE;Open=Available=false;
    if(Riding())StopWind(F,true);
    if(IsTethered())Sever(F,true);
    for(auto& S:Thread)if(S.IsValid())F.Recycle(S.Get());
    Thread.Reset();
    Ease=0;
    for(auto& B:Beacon)if(B.Ring.IsValid()&&B.Ring->IsVisible())B.Ring->SetVisibility(false);
}

void FSlipstream::Confirm(AField& F,const FHostile& Enemy,int32 Stamp)
{
    if(!Stamp||F.HP<=0||Enemy.HP<=0||F.Dead||F.Clear||F.Menu||F.Practice||F.Proof.Active||!Journey.Claim(Stamp))return;
    LastGain=FMath::Clamp(F.Magic.MaxMana-F.Magic.Mana,0.f,12.f);
    F.Magic.Mana+=LastGain;
    ++Rewards;Feedback=.95f;
    Slipstream::Sound(F,115,.64f);
    F.LineOps.Feedback(F,.24f,.085f,false);
}

float FSlipstream::View(const AField& F)const
{
    return FMath::Max(6.5f*Ease,7.f*Wind.Blend)*(1.f-F.Aim)*F.Tune[6];
}

void FSlipstream::Move(AField& F,float Dt,bool Tap,bool Held,bool Pad,bool Priority,FVector Input)
{
    using namespace Slipstream;
    if(Layout.Count==0||Dt<=0)return;
    auto* Motion=F.GetCharacterMovement();
    const bool Ground=Motion->IsMovingOnGround();
    const bool Falling=Motion->IsFalling();
    const FVector Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
    Journey.Tick(Dt,Held,Riding());
    Scan-=Dt;Feedback=FMath::Max(0.f,Feedback-Dt);Refusal=FMath::Max(0.f,Refusal-Dt);
    if(Ground)Flight=false;
    if(Tap){UsingPad=Pad;F.LineOps.ControllerInput=Pad;}
    const bool Occupied=Priority||!Motion->PendingLaunchVelocity.IsNearlyZero()||F.Slide>0||
        F.Evade>0||F.Mobility.Launch||F.Bind>0||F.Wait>0||F.Dead||F.Clear;
    if(Wind.Present&&StartWind(F,Dt,Tap,Ground,Occupied)){Visuals(F);return;}
    if(Occupied)
    {
        // A dash, power or enemy pull may already own the next launch.
        // Never write over a pending movement ability.
        Journey.Armed=false;
        if(IsTethered())Sever(F,false);
        Target=INDEX_NONE;Open=Available=false;
        Ease=FMath::FInterpTo(Ease,0.f,Dt,12.f);Visuals(F);return;
    }
    if(Ground&&Tap)Journey.Jump();
    if(IsTethered()&&(Tap||!Falling))
    {
        Sever(F,Falling);
        Tap=false;
    }
    if(!IsTethered())
    {
        // On a reserved current, keep the catch window open through the
        // descending side. Ordinary jumps retain the original timing limits.
        const bool RidingWindow=Riding()&&Journey.Armed&&Journey.Released&&Here.Z>=128.&&Here.Z<=371.;
        const bool Intent=Falling&&(RidingWindow||CanCast(Journey.Armed,Journey.Released,Journey.JumpAge,Here.Z,Motion->Velocity.Z));
        // The pad cone can be disabled in Controller lab. It never rotates
        // the camera, targets an enemy or changes the weapon aim settings.
        Guided=F.PadFeel.Config.SlipAssist&&(Tap?Pad:(Intent?UsingPad:F.LineOps.ControllerInput))&&
            F.Aim<.45f&&!F.Firing;
        PreviousTarget=Target;Target=INDEX_NONE;
        const FVector Look=F.GetControlRotation().Vector();
        double Best=Window(Guided);
        if(!Flight&&(Ground||Intent)&&Look.Z>.095)
        {
            for(int I=0;I<Layout.Count;++I)
            {
                const FVector At=World(Layout.Points[I].Ring),Delta=At-Eye;
                if(!Range(Delta.Size2D())||!Beacon[I].Ring.IsValid())continue;
                const double Score=FVector::DotProduct(Delta.GetSafeNormal(),Look);
                if(Score<Best||!Visible(F,Eye,At))continue;
                Target=I;Best=Score;
            }
        }
        if(Target==INDEX_NONE){Open=false;Scan=0;}
        else if(Tap||Scan<=0||PreviousTarget!=Target||LastIntent!=Intent)
        {
            V From=Local(Here);
            if(Ground)From.Z=176.;
            FArc Proposal;
            const V Ring=Layout.Points[Target].Ring;
            Open=Proposal.Make(From,Ring,Local(Motion->Velocity))&&Corridor(F,Proposal,0.);
            if(Open){Arc=Proposal;Preview=World(Arc.At(1.));}
            Scan=.116f;
        }
        LastIntent=Intent;
        Available=Intent&&Open&&Journey.Cooldown<=0;
        if(Tap&&Intent&&Journey.Cooldown<=0&&Target!=INDEX_NONE)
        {
            if(!Open){++Blocks;Refusal=.62f;}
            else
            {
                Journey.Catch();
                Hook=Target;Target=INDEX_NONE;Available=false;Flight=true;
                Phase=Lane=0;Expected=Here;Wake=Stall=0;Scooped=false;
                ++Casts;Sound(F,112,.63f);
                F.LineOps.Feedback(F,.34f,.09f,false);
            }
        }
    }
    if(Riding())RideWind(F,Dt,Tap,Input);
    if(IsTethered())
    {
        const FVector Anchor=World(Layout.Points[Hook].Ring);
        const double Actual=Arc.Position(Local(Here));
        Stall=Actual<=Phase+.00005?Stall+Dt:0.f;
        Phase=Actual;
        const bool Lost=Stall>.16f||FVector::DistSquared(Here,Expected)>FMath::Square(135.)||
            !Visible(F,Eye,Anchor)||!Beacon[Hook].Ring.IsValid();
        if(Lost||!Falling)
        {
            ++Cuts;Sever(F,true);
        }
        else if(Phase>=Decouple)
        {
            // Project momentum to the preview chevrons, while handing back
            // ordinary air control. No aim or position correction after release.
            const double G=FMath::Max(1.,-double(Motion->GetGravityZ()));
            const double H=FMath::Max(1.,Here.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-2.);
            const double Vz=FMath::Min(-225.,Motion->Velocity.Z);
            const double Freefall=(Vz+std::sqrt(Vz*Vz+2.*G*H))/G;
            FVector Carry=(World(Arc.At(1.,Lane))-Here)/FMath::Max(.024,Freefall);
            Carry.Z=Vz;
            Motion->Velocity=Carry.GetClampedToMaxSize2D(1670.);
            ++Exited;Sever(F,false);
        }
        else
        {
            const double Next=Limit(Phase+Dt/Arc.Duration,Phase,1.);
            const double Stick=Local(Input).Dot(Arc.Side);
            // Validate the remaining side path before accepting a change of
            // lane. Near an obstacle the centre line stays available.
            double Change=Arc.Steer(Lane,Stick,Dt);
            if(std::abs(Change-Lane)>.001)
            {
                const int Start=2*int(Phase*Segments);
                if(!Corridor(F,Arc,Change,Start))Change=Lane;
            }
            const FVector Goal=World(Arc.At(Next,Change));
            if(!Clear(F,Here,Goal)||!Flat(F,Local(Goal)))
            {
                ++Cuts;Sever(F,true);
            }
            else
            {
                // Keep PhysFalling in charge of collision, gravity and landing.
                // Integrate only one short chord at a time. No teleport,
                // root-motion override, collision mode change or invulnerability.
                const double Interval=FMath::Max(.001,double(Dt));
                const FVector Base=World(Arc.At(Phase,Lane));
                FVector Drive=(Goal-Base)/Interval+(Base-Here)*FMath::Min(15.,1./Interval);
                Drive.Z-=.5*Motion->GetGravityZ()*Interval;
                Motion->Velocity=Drive.GetClampedToMaxSize(2450.);
                if(!Scooped&&Phase>=.165){Sound(F,113,.41f);Scooped=true;}
                Lane=Change;Expected=Goal;
                Bonus=Blue(Phase)&&Journey.Claimed!=Journey.Ticket;
            }
        }
    }
    Ease=FMath::FInterpTo(Ease,IsTethered()?1.f:0.f,Dt,IsTethered()?7.f:10.f);
    Visuals(F);
}
