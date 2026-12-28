#include "Slipstream.h"
#include "Longreach.h"
#include "Field.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"

namespace Longreach
{
static_assert(Delivery==Run,"The visible and simulated lanes must match");
namespace Drive
{
static Slipstream::V Local(FVector P){return {P.X,P.Y,P.Z};}
static FVector World(Slipstream::V P){return {P.X,P.Y,P.Z};}
static bool Open(AField& F,FVector A,FVector B)
{
    const auto* Body=F.GetCapsuleComponent();
    const float H=Body->GetScaledCapsuleHalfHeight(),R=Body->GetScaledCapsuleRadius();
    const auto Shell=FCollisionShape::MakeCapsule(R+5.f,H+2.f);
    // Keep the guard hull off the starting floor. CharacterMovement still
    // sweeps the actual capsule through the full displacement below it.
    A.Z=FMath::Max(A.Z,double(H)+5.);
    B.Z=FMath::Max(B.Z,double(H)+5.);
    return F.Nav.Walkable(B)&&FMath::Abs(F.Nav.OnFloor(B).Z)<1.&&
        !F.GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Shell,FCollisionQueryParams(NAME_None,false,&F));
}
static bool ClearLane(AField& F,const FTrace& Trace)
{
    for(double Rail:{0.,-224.,224.})
    {
        auto Prev=World(Trace.From);
        for(int K=1;K<=16;++K)
        {
            const auto Point=World(Trace.At(K/16.,Rail));
            if(!Open(F,Prev,Point))return false;
            Prev=Point;
        }
        if(!Open(F,Prev,Prev+World(Trace.Along)*234.))return false;
    }
    return true;
}
static void Cue(AField& F,int Audio,float Strength)
{
    FluxWorldSound(F.GetWorld(),Audio,F.GetPawnViewLocation(),Strength,1580.f);
}
static void Command(AField& F,FFlight& Flight,double Step,double Rail)
{
    auto* Motion=F.GetCharacterMovement();
    const auto& Curve=Flight.Path;
    const double T=Slipstream::Limit(Flight.Phase+Step/Curve.Duration,0.,1.);
    const FVector Here=F.GetActorLocation();
    const FVector Base=World(Curve.At(Flight.Phase,Flight.Rail));
    const FVector Next=World(Curve.At(T,Rail));
    const double Span=FMath::Max(.001,Step);
    FVector Velocity=(Next-Base)/Span+(Base-Here)*FMath::Min(16.,1./Span);
    Velocity.Z-=.5*Motion->GetGravityZ()*Span;
    Motion->Velocity=Velocity.GetClampedToMaxSize(2920.);
    Flight.Goal=Local(Next);
    Flight.Rail=Rail;
}
}
}

bool FSlipstream::StartWind(AField& F,float Dt,bool Tap,bool Ground,bool Priority)
{
    using namespace Longreach;
    auto* Scene=FluxWind(F.GetWorld());
    if(!Scene){StopWind(F,true);Wind.Present=false;return false;}
    const FVector P=F.GetActorLocation();
    Scene->Viewer(P);
    Wind.Blend=FMath::FInterpTo(Wind.Blend,Riding()?1.f:0.f,Dt,8.f);
    Wind.Chime-=Dt;Wind.Linked-=Dt;Wind.Denied-=Dt;
    for(float& C:Scene->Cool)C=FMath::Max(0.f,C-Dt);
    const int Was=Wind.Station;
    Wind.Station=!Riding()&&Ground&&!Priority?Scene->Plan.Pad(P):INDEX_NONE;
    Scene->Armed=INDEX_NONE;
    Wind.Aligned=false;
    if(Priority){if(Riding())StopWind(F,false);return false;}
    if(Wind.Station<0)return false;
    const auto& Channel=Scene->Plan.Lanes[Wind.Station];
    Wind.Aligned=FTrace::Facing(Drive::Local(Channel.Axis),Drive::Local(F.GetControlRotation().Vector()));
    if(Scene->Cool[Wind.Station]>0)return false;
    Scene->Armed=Wind.Station;
    if(Wind.Station!=Was&&Wind.Chime<=0)
    {
        Wind.Chime=1.3f;Drive::Cue(F,136,.42f);
    }
    if(!Tap||!Wind.Aligned)return false;
    Wind.Path.Make(Drive::Local(Channel.Start),Drive::Local(Channel.Axis),Drive::Local(P));
    if(!Drive::ClearLane(F,Wind.Path))
    {
        ++Wind.Rejected;Wind.Denied=.78f;
        Drive::Cue(F,141,.42f);
        return false; // keep the ordinary jump
    }
    // The first grounded tap is the only activation. A held A or Space
    // cannot turn a landing into an involuntary second launch.
    F.StopJumping();
    auto* Motion=F.GetCharacterMovement();
    Motion->SetMovementMode(MOVE_Falling);
    if(!Motion->IsFalling())return false;
    Wind.Current=Wind.Station;
    Scene->Cool[Wind.Current]=Cycle;
    Scene->Flying=Wind.Current;
    ++Wind.Count;
    Wind.Phase=Wind.Stalled=Wind.Rail=0;
    Target=PreviousTarget=INDEX_NONE;
    Open=Available=false;Scan=0;Bonus=false;
    Journey.Jump();
    Drive::Command(F,Wind,Dt,0.);
    F.LineOps.Feedback(F,.39f,.105f,false);
    Drive::Cue(F,137,.58f);
    Drive::Cue(F,138,.43f);
    return true;
}

void FSlipstream::StopWind(AField& F,bool Brake)
{
    if(!Riding())return;
    auto* Scene=FluxWind(F.GetWorld());
    if(Scene)Scene->Flying=Scene->Armed=INDEX_NONE;
    Wind.Current=Wind.Station=INDEX_NONE;
    if(!IsTethered())
    {
        auto* Motion=F.GetCharacterMovement();
        Journey.Armed=false;
        Flight=Motion->IsFalling();
        Target=INDEX_NONE;Open=Available=false;
        if(Brake&&Flight)
        {
            Motion->Velocity=Motion->Velocity.GetClampedToMaxSize2D(662.);
            Motion->Velocity.Z=FMath::Min(-164.,Motion->Velocity.Z);
        }
    }
}

void FSlipstream::RideWind(AField& F,float Dt,bool Tap,FVector Input)
{
    using namespace Longreach;
    auto* Motion=F.GetCharacterMovement();
    const FVector Here=F.GetActorLocation();
    const double Last=Wind.Phase;
    Wind.Phase=Wind.Path.Progress(Drive::Local(Here));
    if(IsTethered())
    {
        const auto* Scene=FluxWind(F.GetWorld());
        if(Scene&&Layout.Count>Hook)
        {
            const auto End=Scene->Plan.Lanes[Wind.Current].At(Longreach::Hook,0,Slipstream::Height);
            const double Gap=FVector::Dist(End,Drive::World(Layout.Points[Hook].Ring));
            if(FTrace::Match(Gap,Wind.Phase))
            {
                Wind.Gain=FMath::Clamp(F.Magic.MaxMana-F.Magic.Mana,0.f,8.f);
                F.Magic.Mana+=Wind.Gain;
                Wind.Linked=.72f;++Wind.Transfers;
                Drive::Cue(F,140,.51f);
            }
        }
        StopWind(F,false);
        return;
    }
    if(Tap)
    {
        ++Wind.Brakes;
        StopWind(F,true);
        Drive::Cue(F,139,.48f);return;
    }
    if(!Motion->IsFalling()){StopWind(F,false);return;}
    Wind.Stalled=Wind.Phase<=Last+.00005?Wind.Stalled+Dt:0.f;
    const double T=Slipstream::Limit(Wind.Phase+Dt/Wind.Path.Duration,0.,1.);
    const double Steer=Drive::Local(Input).Dot(Wind.Path.Across);
    const double Rail=Wind.Path.Input(Wind.Rail,Steer,Dt);
    const FVector Goal=Drive::World(Wind.Path.At(T,Rail));
    const bool Off=Wind.Stalled>.17f||FVector::DistSquared(Here,Drive::World(Wind.Goal))>192.*192.;
    if(Off||!Drive::Open(F,Here,Goal))
    {
        ++Wind.Cuts;Wind.Denied=.65f;
        StopWind(F,true);
        Drive::Cue(F,141,.44f);return;
    }
    if(Wind.Phase>=Release)
    {
        // Coast down under actual sector gravity. Freefall distance is
        // capped, with a separate buffer on the reserved walking lane.
        const double H=FMath::Max(1.,Here.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-2.);
        const double Gravity=FMath::Max(1.,-double(Motion->GetGravityZ()));
        const double V=-286.;
        const double Time=(V+std::sqrt(V*V+2.*Gravity*H))/Gravity;
        const auto End=Drive::World(Wind.Path.At(1.,Rail));
        FVector Carry=(End-Here)/FMath::Max(.026,Time);
        Carry.Z=V;
        Motion->Velocity=Carry.GetClampedToMaxSize2D(1780.);
        ++Wind.Released;
        StopWind(F,false);
        Drive::Cue(F,139,.49f);
        return;
    }
    Drive::Command(F,Wind,Dt,Rail);
}

bool FSlipstream::WindDisplay(AHUD* HUD,const AField& F,UCanvas* Canvas)const
{
    const auto* Scene=FluxWind(F.GetWorld());
    if(!Scene)return false;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float C=Canvas->SizeX*.5f,M=Canvas->SizeY*.5f;
    const FLinearColor Dark(.004f,.014f,.031f,.87f),Mint(.25f,.99f,.72f),Gold(1,.75f,.29f),Air(.17f,.79f,1);
    const bool Pad=Riding()?UsingPad:F.LineOps.ControllerInput;
    FString Hint;
    FLinearColor Shade=Mint;
    if(Wind.Denied>0) {Hint=TEXT("WIND LANE BLOCKED");Shade=Gold;}
    else if(Wind.Linked>0&&Feedback<=0)
    {
        Hint=Wind.Gain>.49f?FString::Printf(TEXT("RING LINK   /   +%d MANA"),FMath::RoundToInt(Wind.Gain)):TEXT("RING LINK   /   MANA FULL");
        const float Y=M-151*U;
        HUD->DrawRect(Dark,C-119*U,Y,238*U,25*U);
        FluxText(Canvas,Hint,C,Y+4*U,14*U,Mint,true);
        return false; // retain the normal aerial shot window
    }
    else if(Riding())
    {
        if(Available&&Target>=0&&Target<Layout.Count)
        {
            const auto End=Scene->Plan.Lanes[Wind.Current].At(Longreach::Hook,0,Slipstream::Height);
            const double Gap=FVector::Dist(End,Longreach::Drive::World(Layout.Points[Target].Ring));
            const float Possible=FMath::Clamp(F.Magic.MaxMana-F.Magic.Mana,0.f,8.f);
            Hint=Pad?TEXT("A    LINK RING"):TEXT("SPACE    LINK RING");
            if(Longreach::FTrace::Match(Gap,Wind.Phase)&&Possible>=.5f)
                Hint+=FString::Printf(TEXT("   /   +%d MANA"),FMath::RoundToInt(Possible));
        }
        else
        {
            Shade=Air;
            Hint=Pad?TEXT("AIM UP AT RING    /    A TO BRAKE"):TEXT("AIM UP AT RING    /    SPACE TO BRAKE");
        }
    }
    else if(Wind.Station>=0)
    {
        const float Left=Scene->Cool[Wind.Station];
        if(Left>0){Shade=Gold;Hint=FString::Printf(TEXT("WIND LANE RECHARGING   %.1fs"),Left);}
        else if(!Wind.Aligned){Shade=Gold;Hint=TEXT("WIND LANE   /   FACE THE ARROWS");}
        else Hint=Pad?TEXT("A    RIDE WIND LANE"):TEXT("SPACE    RIDE WIND LANE");
    }
    else
    {
        if(IsTethered()||Target>=0||F.Firing||F.Aim>.2f||F.Hurt>0||F.HasBoss||Wind.Count)return false;
        const FVector Eye=F.Eye->GetComponentLocation();
        for(const auto& Strip:Scene->Plan.Lanes)
        {
            const FVector Point=Strip.Start+FVector(0,0,82);
            const double D=FVector::Dist(Point,Eye);
            if(D>1680||((Point-Eye).GetSafeNormal()|F.GetControlRotation().Vector())<.87)continue;
            if(F.GetWorld()->LineTraceTestByChannel(Eye,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
            const FVector At=HUD->Project(Point);
            if(FMath::Abs(At.X-C)>340*U||At.Y<105*U||At.Y>M+130*U)continue;
            HUD->DrawRect(Dark,At.X-98*U,At.Y-12*U,196*U,24*U);
            FluxText(Canvas,TEXT("WIND LANE   /   STEP ON PAD"),At.X,At.Y-8*U,13*U,Gold,true);
            break;
        }
        return false;
    }
    const float Top=M-116*U;
    HUD->DrawRect(Dark,C-146*U,Top,292*U,27*U);
    HUD->DrawRect(Shade,C-146*U,Top,3*U,27*U);
    FluxText(Canvas,Hint,C,Top+4*U,14*U,Shade,true);
    if(Riding())
    {
        HUD->DrawRect(Dark,C-146*U,Top+27*U,292*U,4*U);
        HUD->DrawRect(Air,C-146*U,Top+27*U,292*float(Wind.Phase)*U,3*U);
    }
    return true;
}

