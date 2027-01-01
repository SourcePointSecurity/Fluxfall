#include "BreakshoreSignals.h"
#include "Field.h"
#include "BreadcrumbPath.h"
#include "BreakshoreSignalsRules.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace BreakshoreSignals
{
struct FCast
{
    FPlan Plan;
    FVector Prior{};
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    bool Cut=false,Support=false;
};

namespace Paint
{
// All strokes, outlines, the safe arrows and the landing vane share one
// unlit vertex-colour draw. The floor geometry is fixed at lock-in, and
// a successful disarm changes the section only once. It never pulses.
struct FBoard
{
    TArray<FVector> Vertices,Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    FColor Key,Landing,Blast,Arrow;

    explicit FBoard(int Flash)
    {
        Vertices.Reserve(800);Normals.Reserve(800);Colors.Reserve(800);Indices.Reserve(2400);
        const int Light=63+FMath::Clamp(Flash,0,100)*61/100;
        auto Ink=[Light](int R,int G,int B){
            auto Tint=FLinearColor::FromSRGBColor(FColor(uint8(R),uint8(G),uint8(B))).ToFColor(false);
            Tint.A=uint8(Light);
            return Tint;
        };
        Key=FColor(1,3,5,0);
        Landing=Ink(112,252,254);Blast=Ink(255,166,75);Arrow=Ink(244,255,254);
    }
    void Quad(FVector A,FVector B,FVector C,FVector D,FColor Ink)
    {
        const int32 I=Vertices.Num();
        Vertices.Append({A,B,C,D});
        const auto Normal=FVector::CrossProduct(D-A,B-A).GetSafeNormal();
        for(int K=0;K<4;++K){Normals.Add(Normal);Colors.Add(Ink);}
        Indices.Append({I,I+1,I+2,I,I+2,I+3,I+2,I+1,I,I+3,I+2,I});
    }
    void Stroke(FVector A,FVector B,double Width,FColor Ink)
    {
        const auto Axis=(B-A).GetSafeNormal2D();
        const auto Side=Right(Axis);
        for(int K=0;K<2;++K){
            const auto W=Side*(Width+(K?0.:4.));
            const auto H=FVector(0,0,K?1.6:0.);
            const auto Tail=A+H-Axis*(K?0.:4.);
            const auto Tip=B+H+Axis*(K?0.:4.);
            Quad(Tail-W,Tip-W,Tip+W,Tail+W,K?Ink:Key);
        }
    }
    void Ring(FVector Center,int Steps,double Radius,bool Pad)
    {
        const auto Axis=FVector::ForwardVector;
        for(int I=0;I<Steps;++I){
            const auto A=Axis.RotateAngleAxis(I*360./Steps,FVector::UpVector);
            const auto B=Axis.RotateAngleAxis((I+(Pad?.89:.74))*360./Steps,FVector::UpVector);
            const auto End=I%4?12.:Pad?32.:25.;
            for(int K=0;K<2;++K){
                const auto Mid=Center+FVector(0.,0.,K?1.6:0.);
                const double Low=Radius-End-(K?0.:4.),High=Radius+(K?0.:4.);
                Quad(Mid+A*Low,Mid+A*High,Mid+B*High,Mid+B*Low,K?(Pad?Landing:Blast):Key);
            }
        }
    }
    void Project(const FPlan& P,bool Cut,double Z)
    {
        const FVector Elevation(0,0,Z);
        // Orange crosses stay at exactly the eventual hazard centers.
        for(int I=0;I<P.Count(Cut);++I){
            const auto Hub=P.Ring[I]+Elevation;
            Ring(Hub,20,P.Radius(),false);
            for(int Sign:{-1,1}){
                const auto Axis=(P.Axis+Right(P.Axis)*Sign).GetSafeNormal2D()*66.;
                Stroke(Hub-Axis,Hub+Axis,7.,Blast);
            }
        }
        if(P.Blink()){
            const auto At=P.Pad+Elevation;
            Ring(At,24,PadRadius,true);
            const auto Stripe=(P.Axis+Right(P.Axis)*2.).GetSafeNormal2D();
            for(int K=-2;K<=2;++K){
                const auto Mid=At+Right(Stripe)*(K*36.);
                const auto Bar=Stripe*(K==0?107.:FMath::Abs(K)==1?98.:78.);
                Stroke(Mid-Bar,Mid+Bar,8.,Landing);
            }
            // An upright, open diamond identifies the contestable pad
            // above grass or foam without covering the enemy's core.
            const auto Face=(P.Pad-P.Origin).GetSafeNormal2D();
            const auto Mid=At+Face*105.+FVector(0.,0.,68.);
            for(int K=0;K<2;++K){
                const auto Center=Mid-Face*(K?1.6:0.);
                for(int R:{-1,1})for(int U:{-1,1}){
                    const auto Rung=Right(Face)*R;
                    const auto Up=FVector::UpVector*U;
                    const double Low=K?21.:17.,High=K?30.:34.;
                    Quad(Center+Rung*Low,Center+Rung*High,Center+Up*(High*1.35),
                         Center+Up*(Low*1.35),K?Landing:Key);
                }
            }
        }
        // The two hollow arrows indicate one checked exit. For a blink,
        // they point away from the flier instead of into the landing pad.
        const auto Axis=(P.Exit-P.Origin).GetSafeNormal2D();
        for(int K=0;K<2;++K){
            const auto Nose=P.Exit+Elevation-Axis*(10.+K*57.);
            for(int Side:{-1,1})Stroke(Nose-Axis*35.+Right(Axis)*(Side*47.),Nose,6.,Arrow);
        }
    }
};

static bool Show(AField& F,FHostile& B,FCast& State)
{
    auto* Mesh=State.Mesh.Get();
    if(!Mesh){
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
        if(!Material||!IsValid(B.Actor))return false;
        Mesh=NewObject<UProceduralMeshComponent>(B.Actor);
        Mesh->SetAbsolute(true,true,true);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->SetVisibleInRayTracing(false);
        Mesh->SetReceivesDecals(false);
        Mesh->PrimaryComponentTick.bCanEverTick=false;
        Mesh->PrimaryComponentTick.bStartWithTickEnabled=false;
        Mesh->SetMaterial(0,Material);
        State.Mesh=Mesh;
    }
    FBoard Board{int(F.OutputCab.Applied.Flash)};
    Board.Project(State.Plan,State.Cut,19.);
    Mesh->CreateMeshSection(0,Board.Vertices,Board.Indices,Board.Normals,{},Board.Colors,{},false);
    if(!Mesh->IsRegistered())Mesh->RegisterComponent();
    if(Mesh->IsRegistered())return true;
    Mesh->DestroyComponent();
    return false;
}
}


namespace Check
{
static FVector Feet(const AField& F)
{
    return F.GetActorLocation()-FVector(0.,0.,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

static bool Regular(AField& F,const FHostile& B)
{
    const bool Invalid=F.Practice||F.Proof.Active||F.Dead||F.Clear||!F.Ready||F.HP<=0||
        F.HasBoss||F.Swarm.Clock.Finale||F.Vigil.Active||F.IsleRun.Active()||F.Dungeon.Active()||
        F.Aviary.Active()||F.Lantern.Active()||F.Estuary.Active()||F.Opera.Active()||
        F.Summit.Active()||F.Trek.Pending||F.Foundry.Heat.Work()||
        F.Passage.Active()||F.Redoubt.Active()||F.Calling.Hidden()||F.Bind>0||F.SinceHit<.33f;
    if(Invalid||F.P->BreakshoreWave!=F.P->Wave||!F.Eye||F.Bolts.Num()>14||!F.Zones.IsEmpty())return false;
    if(B.Wind<=0||B.Stun>0||B.Disrupt>0||B.HP<=0||B.Ambush||!IsValid(B.Actor)||B.Actor->IsHidden()||
       B.Maneuver.Custom()||B.Maneuver.Standard||B.Maneuver.Busy()||B.Pursuit.Kind||B.Patrol.Kind||
       B.VaultGuard>=0||B.Captain>=0||B.Breach.Heading()||
       B.Court.Kind||B.Caravan.Kind||B.Giant||B.Shell||B.Island||B.Chorus||B.Moon.Active||
       B.OrderWind||B.Sight.Aiding||B.Door.Aiming||B.Door.Narrowing||B.Door.Waiting||B.Door.Backing||
       F.Orders.Slot(B)>=0||F.SupportLine.Pending)return false;
    // Support fire already narrows a salvo under pressure or when its target
    // is stationary. Never promote a one- or two-ring reservation to three.
    if(B.Signals.Forecast&&(B.Type!=Sapper||B.Signals.Marks!=3||!B.Signals.Seen))return false;
    if(B.Type==Specter&&F.SupportLine.Working&&
       (F.SupportLine.Threat||F.Age<F.SupportLine.Gate.Danger))return false;
    if(FVector::DistSquared(B.Lock,F.GetActorLocation())>25.)return false;
    for(const auto& Other:F.Bots){
        if(Other.Ambush||Other.Principal()||Other.Pursuit.Kind)return false;
        if(Other.Actor!=B.Actor&&(Other.Dash>0||(Other.Wind>0&&FlankRules::Heavy(Other.Type))))return false;
    }
    return true;
}

static bool BodyFree(const AField& F,const FHostile& B,FVector Spot)
{
    for(const auto& Other:F.Bots)
        if(Other.Actor!=B.Actor&&Other.HP>0&&FVector::DistSquared2D(Other.Pos,Spot)<175.*175.)return false;
    for(const auto& Hazard:F.Zones)
        if(!Hazard.Spent&&FVector::DistSquared2D(Hazard.Pos,Spot)<FMath::Square(double(Hazard.Radius)+80.))return false;
    return true;
}

// The portable grid gives a bounded shortlist. Commit to only one candidate,
// then verify the actual floor, capsule, sightlines and landing headroom.
// No sweep runs during the ensuing tell.
struct FPhysical
{
    AField& Field;
    const FHostile& Bot;
    FCollisionQueryParams Query;
    FPhysical(AField& F,const FHostile& B)
        :Field(F),Bot(B),Query(SCENE_QUERY_STAT(FluxSignalPath),false,&F)
    {
        Query.AddIgnoredActor(B.Actor);
    }
    bool Sight(FVector A,FVector B)const
    {
        return !Field.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Query);
    }
    bool Level(FVector Spot)const
    {
        FHitResult Hit;
        const FVector Height(0.,0.,36.);
        auto* World=Field.GetWorld();
        if(!World->LineTraceSingleByChannel(Hit,Spot+Height,Spot-Height,ECC_Visibility,Query)&&
           !World->LineTraceSingleByChannel(Hit,Spot+Height,Spot-Height,ECC_Pawn,Query))return false;
        return !Hit.bStartPenetrating&&Hit.ImpactNormal.Z>.96&&CloseLayer(Hit.ImpactPoint,Spot,16.);
    }
    bool Clear(FVector A,FVector B)const
    {
        const auto* Capsule=Field.GetCapsuleComponent();
        const float Half=Capsule->GetScaledCapsuleHalfHeight();
        const FVector Raise(0.,0.,Half+7.);
        const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius()+2.f,Half-3.f);
        return !Field.GetWorld()->SweepTestByChannel(A+Raise,B+Raise,FQuat::Identity,ECC_Pawn,Shape,Query);
    }
    bool Open(FVector Pad)const
    {
        const FVector High=Pad+FVector(0.,0.,245.);
        return Field.Nav.Connected(Pad)&&BodyFree(Field,Bot,Pad)&&Sight(Bot.At(114),High)&&
            Sight(Bot.At(114),Pad+FVector(0.,0.,116.))&&
            !Field.GetWorld()->SweepTestByChannel(Pad+FVector(0.,0.,106.),High,FQuat::Identity,
                ECC_Visibility,FCollisionShape::MakeSphere(49.f),Query);
    }
    bool Viewable(const FPlan& P)const
    {
        const auto Eye=Field.Eye->GetComponentLocation();
        const auto Aim=Field.GetControlRotation().Vector();
        if(((Bot.At(115)-Eye).GetSafeNormal()|Aim)<.79||!Sight(Eye,Bot.At(115)))return false;
        if(P.Blink()){
            const auto Vane=P.Pad+FVector(0.,0.,76.);
            if(((Vane-Eye).GetSafeNormal()|Aim)<.74||!Sight(Eye,Vane)||
               !Level(P.Pad)||!Clear(P.Origin,P.Pad)||!Open(P.Pad))return false;
        }
        if(!BodyFree(Field,Bot,P.Exit)||!Level(P.Exit)||!Clear(P.Origin,P.Exit))return false;
        for(int I=0;I<P.Count();++I){
            const auto Spot=P.Ring[I];
            if(!Level(Spot)||!Sight(Bot.At(114),Spot+FVector(0.,0.,42.)))return false;
        }
        return true;
    }
};
}

bool Enabled(const TCHAR* Command)
{
    return !FParse::Param(Command,TEXT("ClassicSignals"));
}

void Begin(AField& F,FHostile& B)
{
    if(!F.P||!Select(B.Type,B.Pattern,F.P->JourneyId,F.P->Wave,B.Pack.Natural,B.RearTell,F.Automation)||
       !Enabled(FCommandLine::Get())||!Check::Regular(F,B)||!F.Nav.Connected(B.Pos))return;
    const auto Feet=Check::Feet(F);
    const auto Here=F.Nav.OnFloor(Feet);
    if(!CloseLayer(Here,Feet,26.))return;
    const auto Toward=(B.Pos-Here).GetSafeNormal2D();
    const double Across=Dot(Right(Toward),F.GetControlRotation().Vector());
    const int Preferred=FMath::Abs(Across)>.10?(Across>0.?1:-1):((B.Pattern/2)%2?-B.Lane:B.Lane);
    FPlan Plan;
    if(!Survey(F.Nav,B.Type,Preferred,Here,B.Pos,F.GetVelocity(),Plan)||
       !Check::FPhysical(F,B).Viewable(Plan))return;
    auto Cast=MakeShared<FCast>();
    Cast->Plan=Plan;Cast->Prior=Feet;Cast->Support=B.Signals.Forecast;
    if(!Paint::Show(F,B,*Cast))return;
    B.Ambush=MoveTemp(Cast);
    B.Wind=B.WindMax=FMath::Max(B.WindMax,Duration(B.Type));
    if(F.SupportLine.Working){
        const float Tail=B.Type==Sapper?FlankRules::Tail(B.Type):1.1f;
        F.SupportLine.Gate.Danger=FMath::Max(F.SupportLine.Gate.Danger,F.Age+B.WindMax+Tail);
    }
}

void Drop(FHostile& B)
{
    if(!B.Ambush)return;
    if(auto* Mark=B.Ambush->Mesh.Get())Mark->DestroyComponent();
    if(B.Ambush->Support)B.Signals.Forecast=false;
    B.Ambush.Reset();
}

static void Interrupt(FHostile& B,bool Counter)
{
    Drop(B);
    B.Wind=B.Readiness=0.f;
    B.Attack=FMath::Max(B.Attack,Recovery(B.Type));
    ++B.Pattern;
    if(Counter){
        B.Stun=FMath::Max(B.Stun,.84f);
        B.Marked=FMath::Max(B.Marked,1.68f);
    }
}

void Step(AField& F,FHostile& B)
{
    if(!B.Ambush)return;
    auto& Cast=*B.Ambush;
    if(B.Stun>0||B.Disrupt>0||B.Wind<=0||B.HP<=0||F.Dead||F.Clear||
       F.Calling.Hidden()||!Cast.Mesh.IsValid()||!IsValid(B.Actor)||B.Actor->IsHidden()){
        Interrupt(B,false);
        return;
    }
    if(Cast.Plan.Blink()){
        const auto Now=Check::Feet(F);
        if(Touch(Cast.Prior,Now,Cast.Plan.Pad)){
            Interrupt(B,true);
            return;
        }
        Cast.Prior=Now;
    }
}

void Critical(AField& F,FHostile& B)
{
    if(!B.Ambush||B.Ambush->Cut||B.Stun>0||B.Disrupt>0||B.Wind<=0)return;
    if(B.Ambush->Plan.Blink())Interrupt(B,true);
    else{
        B.Ambush->Cut=true;
        if(!Paint::Show(F,B,*B.Ambush))Interrupt(B,false);
    }
}

const TCHAR* Hint(const FHostile& B)
{
    return B.Type==Specter?TEXT("TAKE PAD / CRIT"):B.Ambush&&B.Ambush->Cut?TEXT("CENTER ONLY"):TEXT("CRIT CUTS LINE");
}


bool Release(AField& F,FHostile& B)
{
    if(!B.Ambush)return false;
    const FPlan Plan=B.Ambush->Plan;
    const bool Cut=B.Ambush->Cut,Support=B.Ambush->Support;
    const bool Visible=B.Ambush->Mesh.IsValid();
    Drop(B);
    B.Attack=Recovery(B.Type);
    ++B.Pattern;
    const Check::FPhysical Scene(F,B);
    const auto At=B.At(114);
    if(!Visible||F.Calling.Hidden()||B.Stun>0||B.Disrupt>0||
       !Scene.Sight(At,B.Lock)||!Scene.Sight(At,F.GetActorLocation()))return true;
    if(!Plan.Blink())SightlineVisual::Discharge(F,B,At,B.Lock);
    for(int I=0;I<Plan.Count(Cut);++I){
        const auto Spot=Plan.Ring[I];
        if(!Scene.Sight(At,Spot+FVector(0.,0.,42.)))continue;
        F.Zone(Spot,float(Plan.Radius()),RingPower(B.Type),RingDelay(B.Type,I));
        if(Support)++F.SupportLine.Hazards;
    }
    if(Plan.Blink()){
        F.Bolt(At,B.Lock,1040,13);
        if(FVector::DistSquared2D(F.GetActorLocation(),Plan.Pad)>FMath::Square(208.)&&Scene.Open(Plan.Pad)){
            // Keep the departure and arrival effects brief. Never move the
            // player or resolve our flight as a melee sweep through them.
            const bool Bursts=F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>25&&F.Sparks.Num()<148;
            if(Bursts)F.Burst(At,6,true);
            B.Prev=B.Pos=Plan.Pad;
            B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
            if(Bursts)F.Burst(B.At(114),6,true);
        }
    }else FluxSound(F.GetWorld(),11);
    return true;
}

#if !UE_BUILD_SHIPPING
bool Inspect(AField& F,FHostile& B,FProbe& Probe)
{
    if(!B.Ambush)return false;
    auto& State=*B.Ambush;
    auto* M=State.Mesh.Get();
    if(!M||!M->IsRegistered()||!M->IsVisible()||M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
       M->GetGenerateOverlapEvents()||M->IsComponentTickEnabled()||M->GetOwner()!=B.Actor||
       !M->GetComponentLocation().IsNearlyZero()||!M->GetMaterial(0))return false;
    Probe.Mesh=M;
    Probe.Draws=M->GetNumSections();
    auto* Section=M->GetProcMeshSection(0);
    if(!Section||!Section->bSectionVisible||Section->bEnableCollision)return false;
    Probe.Triangles=Section->ProcIndexBuffer.Num()/3;
    Probe.Pad=State.Plan.Pad;
    Probe.Exit=State.Plan.Exit;
    Probe.Cut=State.Cut;
    Probe.Safe=Check::FPhysical(F,B).Viewable(State.Plan);
    for(int I=0;I<State.Plan.Count();++I){
        Probe.Ring[I]=State.Plan.Ring[I];
        Probe.Safe&=FVector::Dist2D(Probe.Ring[I],Probe.Exit)>=State.Plan.Radius()+80.;
    }
    return true;
}
#endif
}
