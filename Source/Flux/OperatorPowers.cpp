#include "OperatorPowers.h"
#include "OperatorSignals.h"
#include "OperatorWakeRules.h"
#include "OperatorShapes.h"
#include "OperatorModels.h"
#include "Field.h"
#include "Hero.h"
#include "FluxWeakspot.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace OperatorEngine
{
using E=OperatorRules::ESkill;
using Proc=OperatorRules::EProc;
using Key=TWeakObjectPtr<AActor>;
using KitType=Crew::FCast;
namespace Shape=OperatorShapes;

static bool Visible(const FHostile& B)
{
    return B.HP>0&&!B.Cloaked&&IsValid(B.Actor)&&!B.Actor->IsHidden();
}
static int Find(const AField& F,const Key& Subject)
{
    const auto* Actor=Subject.Get();
    return Actor?F.Bots.IndexOfByPredicate([Actor](const FHostile& B){return Actor==B.Actor&&Visible(B);}):INDEX_NONE;
}
static FVector Body(const FHostile& B){return FluxWeakspot::Center(B,108);}
static bool Open(AField& F,FVector A,FVector B)
{
    return Nightglass::Projectile::Reach(F,A,B);
}
static FVector Clip(AField& F,FVector A,FVector B,double Gap=8.)
{
    const FVector D=B-A;
    if(D.IsNearlyZero())return A;
    double Distance=D.Size();
    const FVector Axis=D/Distance;
    FHitResult Wall;
    if(F.GetWorld()->LineTraceSingleByChannel(Wall,A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
        Distance=FMath::Max(0.,double(Wall.Distance)-Gap);
    const float Plate=F.Squad.PanelHit(A,Axis,float(Distance));
    if(Plate>=0.f)Distance=FMath::Max(0.,double(Plate)-Gap);
    return A+Axis*Distance;
}
static FVector Aim(const AField& F){return F.GetControlRotation().Vector();}
static FVector Flat(const AField& F){return FRotator(0,F.GetControlRotation().Yaw,0).Vector();}
static FVector Eye(const AField& F){return F.Eye->GetComponentLocation();}
static FVector Hand(AField& F)
{
    return Clip(F,Eye(F),Eye(F)+F.GetControlRotation().RotateVector(FVector(73.,-19.,-15.)));
}
static int Crosshair(AField& F,const KitType& K)
{
    int Best=INDEX_NONE;
    double Cost=2.;
    const FVector A=Eye(F),AimDir=Aim(F);
    for(int J=0;J<F.Bots.Num();++J)
    {
        const auto& B=F.Bots[J];
        if(!Visible(B))continue;
        const FVector P=Body(B),D=P-A;
        const double D2=D.SizeSquared();
        if(D2>FMath::Square(double(K.Range))||D2<1.)continue;
        const double Distance=FMath::Sqrt(D2),Facing=(AimDir|D)/Distance;
        const double Score=1.-Facing+.014*Distance/K.Range;
        if(Facing<Shape::Threshold(K,Distance)||Score>=Cost||!Open(F,A,P))continue;
        Best=J;
        Cost=Score;
    }
    return Best;
}
static FVector Center(AField& F,const KitType& K)
{
    const auto Form=OperatorRules::At(K.Hero).Form;
    const FVector A=Eye(F),Dir=Aim(F),Along=Flat(F),Here=F.GetActorLocation();
    const double Range=K.Range;
    // Ground-facing reticle for a support field. Keep a spring or dome
    // within a step of its owner on a level cast.
    const bool Aid=Form==E::Spring||Form==E::Catch||Form==E::Aquifer;
    const int Mark=Aid?INDEX_NONE:Crosshair(F,K);
    if(Mark>=0)return Body(F.Bots[Mark]);
    const double Height=A.Z-F.Nav.OnFloor(Here).Z;
    const double Ground=Dir.Z<-.12?Shape::Bound(Height*Dir.Size2D()/-Dir.Z,0.,Range):Range*.66;
    const double Cast=Aid?FMath::Min(Ground,double(K.Radius)*.55):Ground;
    const FVector End=Clip(F,A,A+Along*Cast,23.);
    for(int J=0;J<=10;++J)
    {
        const FVector P=FMath::Lerp(A,End,1.-.1*J);
        if(!F.Nav.Walkable(P))continue;
        const auto Floor=F.Nav.OnFloor(P),Spot=Floor+FVector(0,0,101);
        if(FMath::Abs(Here.Z-Spot.Z)>360.||!Open(F,A,Spot)||!Open(F,Spot,Floor+FVector(0,0,10)))continue;
        return Spot;
    }
    return Here;
}
static bool Detail(const AField& F)
{
    return !F.OutputCab.Applied.Compact&&F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f;
}
static int Hue(int H){return OperatorRules::At(H).Hue;}
static void Link(AField& F,FVector A,FVector B,int H,float Width=2.65f,float Life=.15f)
{
    if(FVector::DistSquared(A,B)<12.||!Open(F,A,B))return;
    const bool Full=Detail(F);
    if(H>=Crew::Aris){F.OperatorArt.Trace(F,A,B,H,Width,Life);return;}
    F.TraceLight(A,B,Hue(H),Full?Width:1.15f,Full?Life:.105f);
}
static void Mark(AField& F,FVector P,int H,float Radius=47.f,FVector Direction=FVector::UpVector)
{
    if(!Detail(F)||FVector::DistSquared(P,Eye(F))<152.*152.)return;
    using Cue=AetherFX::ECue;
    static constexpr Cue Flight[]={
        Cue::Shear,Cue::Anvil,Cue::Bloom,Cue::Bank,Cue::Fence,Cue::Shear,Cue::Parry,
        Cue::Vent,Cue::Ice,Cue::Press,Cue::Ice,Cue::Shear,Cue::Shatter,Cue::Mote,
        Cue::Crit,Cue::Coal,Cue::Press,Cue::Thorn,Cue::Parry,Cue::Spark,Cue::Ice,
        Cue::Anvil,Cue::Brine,Cue::Skip,Cue::Bank,Cue::Bloom,
        Cue::Sun,Cue::Anvil,Cue::Bloom,Cue::Shear,Cue::Brine,Cue::Mote,
        Cue::Parry,Cue::Press,Cue::Spark,Cue::Bloom,Cue::Fence,Cue::Brine};
    static_assert(UE_ARRAY_COUNT(Flight)==OperatorRules::Total);
    F.Motes.Emit(F,Flight[H-OperatorRules::First],P,Direction);
    if(H>=Crew::Aris)Radius=FMath::Min(Radius,float(FVector::Dist(P,Eye(F))*.067));
    F.Flare(P,Crew::Color(H)*(H>=Crew::Aris?1.24f:2.f),Radius,.20f,1,1.31f);
}
static void Rim(AField& F,FVector C,double R,const KitType& K,int I)
{
    if(!Detail(F))return;
    const auto Form=OperatorRules::At(K.Hero).Form;
    const bool Inward=Form==E::Still||Form==E::Tide||Form==E::Pressure||Form==E::Vortex;
    const bool Petals=Form==E::Spring||Form==E::Bloom||Form==E::Aquifer||Form==E::MoonPool;
    const bool Hard=OperatorRules::Heavy(Form);
    const int Segments=Hard?8:Petals?6:10;
    const auto Floor=F.Nav.OnFloor(C);
    const double Drop=Shape::Bound(C.Z-Floor.Z-15.,0.,87.);
    const auto CenterPoint=C-FVector(0,0,Drop);
    for(int J=0;J<Segments;++J)
    {
        const double Turn=(J+.17*I)*(360./Segments);
        const auto Direction=FVector::ForwardVector.RotateAngleAxis(Turn,FVector::UpVector);
        const auto A=CenterPoint+Direction*R;
        const auto B=CenterPoint+Direction.RotateAngleAxis((Hard?13.:Petals?19.:22.),FVector::UpVector)
            *(R*(Hard?.86:Petals?.56:1.));
        if(!Open(F,C,A)||!Open(F,C,B))continue;
        Link(F,A,B,K.Hero,Hard?4.f:2.6f,.28f);
        if(Petals)
        {
            const auto End=CenterPoint+Direction.RotateAngleAxis(35.,FVector::UpVector)*R;
            if(Open(F,C,End))Link(F,B,End,K.Hero,2.25f,.26f);
        }
        if(Inward||Hard)Link(F,A,A-Direction*(R*.17)+FVector(0,0,Hard?47.:20.),K.Hero,2.9f,.19f);
    }
}

// A stable bounded queue. Snapshot target identities before any impact.
// F.Damage may remove combatants and rearrange their array on every hit.
struct FChoice
{
    Key Subject;
    FVector Source=FVector::ZeroVector;
    double Score=0.;
    bool Core=false;
};
struct FPlan
{
    FChoice Picks[OperatorRules::MaxTargets];
    int N=0;
    bool Has(AActor* Actor)const
    {
        for(int J=0;J<N;++J)if(Picks[J].Subject.Get()==Actor)return true;
        return false;
    }
    void Add(const FHostile& B,const KitType& K,FVector From,double Score,bool Core=false)
    {
        const int Limit=OperatorRules::Clamp(K.Targets,1,OperatorRules::MaxTargets);
        if(!Visible(B)||Has(B.Actor))return;
        int J=0;
        while(J<N&&Picks[J].Score<=Score)++J;
        if(J>=Limit)return;
        if(N<Limit)++N;
        for(int T=N-1;T>J;--T)Picks[T]=Picks[T-1];
        Picks[J]={Key(B.Actor),From,Score,Core};
    }
    void Area(AField& F,const KitType& K,FVector C,double Radius,double Inner=0.)
    {
        for(const auto& B:F.Bots)
        {
            if(!Visible(B))continue;
            const auto P=Body(B);
            const double Dist=FVector::DistSquared(C,P);
            if(Dist>Radius*Radius||Dist<Inner*Inner||!Open(F,C,P))continue;
            Add(B,K,C,Dist,Dist<=FMath::Square(Radius*.48));
        }
    }
    void Lane(AField& F,const KitType& K,FVector A,FVector B,double Radius)
    {
        const FVector End=Clip(F,A,B);
        if((End-A).SizeSquared()<16.)return;
        if(K.Hero==Crew::Aris)
        {
            // Begin on the projected wrist, not the camera axis. Perspective
            // collapses a straight ray from the eye to a single screen pixel.
            const FVector Ray=End-A;
            const FVector Base=Hand(F);
            const auto Root=Clip(F,A,A+(Base-A)*2.29);
            if(Detail(F)&&Ray.SizeSquared()>470.*470.)
            {
                const auto Elbow=FMath::Lerp(Root,End,.11)-FVector(0,0,36.);
                const auto Tip=FMath::Lerp(Root,End,.35)+FVector(0,0,22.);
                Link(F,Root,Elbow,K.Hero,4.8f,.18f);
                Link(F,Elbow,Tip,K.Hero,4.4f,.20f);
                Link(F,Tip,End,K.Hero,3.3f,.22f);
            }
            else Link(F,Root,End,K.Hero,2.f,.12f);
        }
        else Link(F,A,End,K.Hero,4.5f,.21f);
        for(const auto& Bot:F.Bots)
        {
            if(!Visible(Bot))continue;
            const FVector P=Body(Bot),Near=FMath::ClosestPointOnSegment(P,A,End);
            const double Miss=FVector::DistSquared(P,Near);
            if(Miss>Radius*Radius||!Open(F,Near,P))continue;
            Add(Bot,K,Near,Miss+FVector::DistSquared(A,P)*.004);
        }
    }
    void Fan(AField& F,const KitType& K,int I,FVector A,FVector Direction)
    {
        const FVector Side=FVector::UpVector^Direction;
        const double Shift=Shape::Wing(K,I);
        const auto Form=OperatorRules::At(K.Hero).Form;
        const int Steps=Detail(F)?6:2;
        for(int J=0;J<=Steps;++J)
        {
            const double Signed=2.*J/Steps-1.;
            const auto End=A+Direction*K.Range+Side*(Shift+Signed*Shape::Cone(K,I,K.Range));
            const auto Axis=(End-A).GetSafeNormal();
            const auto C=Clip(F,A,A+Axis*K.Range);
            const auto Tip=C-A;
            const auto Root=A+Tip*(Form==E::Venom?.16:.52);
            Link(F,Root,C,K.Hero,J*2==Steps?4.1f:2.f,.16f);
        }
        for(const auto& B:F.Bots)
        {
            if(!Visible(B))continue;
            const FVector P=Body(B),D=P-A;
            const double Along=D|Direction;
            if(Along<0.||D.SizeSquared()>FMath::Square(double(K.Range)))continue;
            const double Width=Shape::Cone(K,I,Along);
            const double Across=(D|Side)-Shift*Along/K.Range;
            if(FMath::Abs(Across)>Width||FMath::Abs(D.Z)>.68*Width+97.||!Open(F,A,P))continue;
            Add(B,K,A,FMath::Square(Across)+D.SizeSquared()*.028);
        }
    }
    void Arc(AField& F,const KitType& K,int Index,FVector Source,FVector Forward)
    {
        if(Index==INDEX_NONE)return;
        const auto Spec=OperatorRules::At(K.Hero).Form;
        const auto& Origin=F.Bots[Index];
        Add(Origin,K,Source,-1.);
        const auto First=Body(Origin);
        auto Current=First;
        while(N<K.Targets)
        {
            const FHostile* Next=nullptr;
            double Cost=MAX_dbl;
            for(const auto& B:F.Bots)
            {
                if(!Visible(B)||Has(B.Actor))continue;
                const FVector P=Body(B),Diff=P-Current;
                const double R=Diff.SizeSquared(),Depth=Diff|Forward;
                if(R>K.Radius*K.Radius||(Spec==E::Mirror&&Depth<12.))continue;
                const double Score=R-(Spec==E::Mirror?Depth*67.:0.);
                if(Score>=Cost||!Open(F,Current,P))continue;
                Next=&B;Cost=Score;
            }
            if(!Next)break;
            const int Prev=N;
            Add(*Next,K,Current,double(N));
            if(N==Prev)break;
            // Wire splits at one node. Mirror bounces toward the rear.
            if(Spec==E::Mirror)Current=Body(*Next);
        }
    }
};


// Ground-only pulls and shoves. Sweep the standing capsule through each
// segment and refuse slopes, cliffs, shield faces and occupied destinations.
// Flight, scripted movement, elite attacks and boss maneuvers retain control.
static void Move(AField& F,FHostile& B,FVector Destination,double Strength)
{
    if(B.Boss()||B.StitchProtected||B.Flying()||B.Shell||B.Giant||B.Walker||B.Patrol.Kind||
       B.Court.Kind||B.Captain>=0||B.PushCD>0||B.Lift>9.f||B.Maneuver.Busy()||B.Breach.Heading())return;
    const auto Dir=(Destination-B.Pos).GetSafeNormal2D();
    if(Dir.IsNearlyZero())return;
    const auto Query=FCollisionQueryParams(NAME_None,false,&F);
    const auto Hull=FCollisionShape::MakeCapsule(28.f*B.Scale,72.f*B.Scale);
    for(int J=0;J<12&&Strength>0.;++J)
    {
        const double Free=FVector::Dist2D(B.Pos,Destination)-87.;
        if(Free<1.)break;
        const double Step=FMath::Min(FMath::Min(21.,Strength),Free);
        const auto Test=B.Pos+Dir*Step;
        if(!F.Nav.Walkable(Test))break;
        const auto Next=F.Nav.OnFloor(Test);
        if(FMath::Abs(B.Pos.Z-Next.Z)>16.||FVector::DistSquared2D(F.GetActorLocation(),Next)<134.*134.)break;
        const auto Change=Next-B.Pos,C=B.At(88);
        if(!Open(F,C,C+Change)||F.GetWorld()->SweepTestByChannel(C,C+Change,FQuat::Identity,ECC_Visibility,Hull,Query))break;
        const bool Occupied=F.Bots.ContainsByPredicate([&](const FHostile& Other)
        {
            if(&B==&Other||!Visible(Other)||FMath::Abs(Next.Z-Other.Pos.Z)>135.)return false;
            const double Distance=FVector::DistSquared2D(Next,Other.Pos);
            return Distance<FMath::Square(38.*(B.Scale+Other.Scale))&&Distance<FVector::DistSquared2D(B.Pos,Other.Pos);
        });
        if(Occupied)break;
        B.Prev=B.Pos=Next;
        B.Blocked=0;
        B.PushCD=.16f;
        Strength-=Step;
    }
}
}

void FOperatorDrive::Trace(AField& F,FVector StartPoint,FVector EndPoint,int Hero,float Width,float Life)
{
    if(Running&&Hero==Kit.Hero&&Wake.Ready())
    {
        Wake.Trace(StartPoint,EndPoint,Width,Life,Elapsed);
        return;
    }
    if(!F.Eye||F.Sparks.Num()>=282||!Crew::Valid(Hero))return;
    const bool Full=OperatorEngine::Detail(F);
    const FVector Origin=F.Eye->GetComponentLocation(),Forward=F.GetControlRotation().Vector();
    const auto Stroke=SignalCrew::Stroke((StartPoint-Origin)|Forward,(EndPoint-Origin)|Forward,Width,Full);
    if(!Stroke.Visible())return;
    const auto A=FMath::Lerp(StartPoint,EndPoint,Stroke.First);
    const auto B=FMath::Lerp(StartPoint,EndPoint,Stroke.Last);
    const FVector Line=B-A;
    if(Line.SizeSquared()<17.)return;
    auto* Ink=TrailInk.Get();
    if(!Ink)
    {
        // M_Corona is the existing additive, soft-edged optics material.
        // The shared pool resets materials on reuse. Keep only a weak cache.
        auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Corona.M_Corona"));
        if(!Surface)return;
        Ink=UMaterialInstanceDynamic::Create(Surface,&F);
        if(!Ink)return;
        Ink->SetScalarParameterValue(TEXT("Kind"),3.f);
        TrailInk=Ink;
    }
    const float Exposure=FluxOutput::Corona(F.OutputCab.Applied.Flash,false,false);
    Ink->SetVectorParameterValue(TEXT("Color"),Crew::Color(Hero)*((Full?.86f:.47f)*Exposure));
    auto* Part=F.Sprite(OperatorEngine::Hue(Hero),(A+B)*.5,FVector(Line.Size(),Stroke.Thickness,Stroke.Thickness));
    Part->SetWorldRotation(Line.Rotation());
    Part->SetMaterial(0,Ink);
    const float Duration=Full?FMath::Min(Life,.185f):.095f;
    F.Sparks.Add({Part,FVector(0,0,Duration*286.),Duration});
}

bool FOperatorDrive::Live(const AField& F)const
{
    return Running&&F.P&&F.P->Hero==Kit.Hero&&F.ActiveCrew.Hero==Kit.Hero&&F.ActiveCrew.Stamp==Kit.Stamp&&
        F.HP>0&&!F.Dead&&!F.Clear&&F.GetWorld()&&F.Eye;
}
int FOperatorDrive::Gesture(int Hero)
{
    using E=OperatorRules::ESkill;
    const auto Form=OperatorRules::At(Hero).Form;
    if(OperatorRules::Planted(Form)||OperatorRules::Blocks(Form)||Form==E::Drone)return FFluxHandRig::Cup;
    if(Form==E::Scissor||Form==E::Outriders||Form==E::DawnFan)return FFluxHandRig::Point;
    if(Form==E::Hook||Form==E::Comb||Form==E::Wire||Form==E::Mirror||Form==E::Rivet||Form==E::Scope)return FFluxHandRig::Point;
    return FFluxHandRig::CastOpen;
}
float FOperatorDrive::GestureTime(const AField& Field,float Remaining,bool FreeHand)
{
    if(!HoldGesture||!Running)return Remaining;
    // A newer action or grip change cancels the extension for the rest
    // of this cast, even if the player immediately swaps back.
    if(!FreeHand||!Field.P||Field.P->Hero!=Kit.Hero||Field.P->Equipped!=CastWeapon||
        Field.Swap>0.f||Field.Reload>0.f||Field.Aim>.075f||Field.Firing||Field.Fire>0.f||
        Field.Slide>0.f||Field.Evade>0.f||Field.Dead||Field.Clear||Field.SpellAim||
        (Remaining>0.f&&Remaining+Elapsed>.47f))
    {
        HoldGesture=false;
        return Remaining;
    }
    return SignalCrew::Wake::DisplayPose(Remaining,Kit.Duration-Elapsed);
}
FString FOperatorDrive::Status()const
{
    if(!Running)return FString();
    const auto* Name=Crew::Power(Kit.Hero);
    if(Kit.Capacity>0)return FString::Printf(TEXT("%s   %d/%d   Guard %d/%d"),Name,Pulses,Kit.Shots,Blocks,Kit.Capacity);
    if(!Pulses)return FString::Printf(TEXT("%s   %.1fs"),Name,FMath::Max(0.f,OperatorRules::At(Kit.Hero).Charge-Elapsed));
    return FString::Printf(TEXT("%s   %d/%d   %d hits"),Name,Pulses,Kit.Shots,Hits);
}
void FOperatorDrive::End(AField& F,bool Complete)
{
    Wake.End();
    HoldGesture=false;
    if(auto* Part=Device.Get())Part->DestroyComponent();
    Device.Reset();
    Lamp.Reset();
    Lock.Reset();
    if(Running&&F.ActiveCrew.Hero==Kit.Hero&&F.ActiveCrew.Stamp==Kit.Stamp)F.PowerTime=0;
    if(Running&&Complete)FluxSoundAtGain(F.GetWorld(),OperatorRules::Sound(Kit.Hero,2),.47f);
    Running=false;
}
void FOperatorDrive::Reset(AField& F)
{
    End(F,false);
    *this=FOperatorDrive{};
}
bool FOperatorDrive::CanBegin(AField& F)const
{
    if(Running||!F.P||!F.GetWorld()||!F.Eye||F.Slip.Traveling()||!OperatorRules::Valid(F.P->Hero))return false;
    if(OperatorRules::Primary(F.P->Hero)&&OperatorEngine::Crosshair(F,Crew::Build(F.P.Get()))==INDEX_NONE)
    {
        F.Message(TEXT("HOOK   /   Aim at a visible enemy in range"),-1);
        return false;
    }
    return true;
}
void FOperatorDrive::Begin(AField& F)
{
    using namespace OperatorEngine;
    Reset(F);
    if(!F.P||!F.GetWorld()||!F.Eye||!OperatorRules::Valid(F.ActiveCrew.Hero))return;
    Kit=F.ActiveCrew;
    Level=F.P->Level;
    Running=true;
    HoldGesture=Kit.Hero>=Crew::Aris;
    CastWeapon=F.P->Equipped;
    Wake.Begin(F,Kit.Hero);
    F.PowerTime=Kit.Duration;
    Start=Wheel=Foot=Touch=F.GetActorLocation();
    Front=Flat(F);
    const auto Form=OperatorRules::At(Kit.Hero).Form;
    const bool Sweep=OperatorRules::Swept(Form);
    Site=Sweep?Clip(F,Start,Start+Front*Kit.Range,16.):OperatorRules::Anchored(Form)?Center(F,Kit):Start;
    if(Form==E::Hook||Form==E::Comb)
    {
        const int Index=Crosshair(F,Kit);
        if(Index>=0)Lock=F.Bots[Index].Actor;
    }
    FluxSoundAtGain(F.GetWorld(),OperatorRules::Sound(Kit.Hero,0),.64f);
    if(OperatorRules::Planted(Form)||Form==E::Catch)
    {
        Link(F,Hand(F),Site,Kit.Hero,2.3f,.26f);
        Rim(F,Site,Shape::Width(Kit,0),Kit,0);
    }

    auto* Part=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
    Part->SetAbsolute(true,true,true);
    Part->SetCanEverAffectNavigation(false);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCastShadow(false);
    Part->SetVisibility(false);
    FluxLoadMesh(Part,OperatorModels::Key(Kit.Hero,10));
    if(!Part->GetNumSections()){Part->DestroyComponent();return;}
    // FluxLoadMesh already resolves the authored signal swatch. Its
    // brightest channel can be below full scale, even before linearization.
    for(int32 J=0;J<Part->GetNumSections();++J)
    {
        auto* Dye=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(J));
        if(Dye&&GetNameSafe(Dye->GetMaterial())==TEXT("M_Signal")){Lamp=Dye;break;}
    }
    Part->RegisterComponent();
    Device=Part;
    Pose(F);
}
void FOperatorDrive::Barrier(AField& F,float Fraction)
{
    const float Amount=OperatorRules::Grant(Fraction,F.P->MaxHP(),F.Shield);
    F.Shield+=Amount;
    Granted+=Amount;
}
void FOperatorDrive::Heal(AField& F,float Fraction)
{
    const float Max=F.P->MaxHP();
    if(!(F.HP>0&&F.HP<Max&&Fraction>0))return;
    const float Amount=FMath::Min(Max*Fraction,Max-F.HP);
    F.HP+=Amount;
    Restored+=Amount;
}
void FOperatorDrive::Payout(AField& F,bool Successful)
{
    using namespace OperatorEngine;
    const auto ProcId=OperatorRules::At(Kit.Hero).Effect;
    using Style=OperatorRules::EStyle;
    const auto Choice=OperatorRules::Style(Kit.Hero,Kit.Mode);
    const auto Here=F.GetActorLocation();
    if(ProcId==Proc::Veil)Barrier(F,Kit.Shield);
    if(Choice==Style::Aegis)Barrier(F,.025f);
    if(Choice==Style::Restore)Heal(F,.015f);
    const float Mana=(Choice==Style::Capacitor?3.f:0.f)+(Successful?Kit.Mana:0.f);
    if(Mana>0)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Mana);
    if(OperatorRules::At(Kit.Hero).Form==E::Aquifer)
    {
        const FVector Side=FVector::UpVector^Front;
        for(int J=0;J<3;++J)
        {
            if(Pulses<Kit.Shots&&(Pulses-1)%3!=J)continue;
            const auto Spring=Clip(F,Site,Site+Side*(SignalCrew::Well(J)*Kit.Radius));
            if(FVector::DistSquared(Spring,Here)>FMath::Square(.75*Kit.Radius)||!Open(F,Spring,Here))continue;
            Heal(F,Kit.Regen);
            break;
        }
    }
    else if(ProcId==Proc::Mend&&FVector::DistSquared(Site,Here)<=Kit.Radius*Kit.Radius&&Open(F,Site,Here))Heal(F,Kit.Regen);
    if(!Successful)return;
    if(ProcId==Proc::Repair)Heal(F,Kit.Regen);
    if(ProcId==Proc::Haste)F.Turbo=FMath::Max(F.Turbo,Kit.Lift);
    if(ProcId==Proc::Rack)
    {
        const int Cap=F.P->Magazine();
        if(F.Ammo<0||F.Ammo>=Cap)return;
        F.Ammo=FMath::Min(Cap,F.Ammo+FMath::CeilToInt(Cap*Kit.Mag));
        F.Mags.Add(F.P->Equipped,F.Ammo);
    }
}
void FOperatorDrive::Apply(AField& F,FHostile& B,bool Final)
{
    using namespace OperatorEngine;
    const auto& Profile=OperatorRules::At(Kit.Hero);
    const auto Effect=Profile.Effect;
    if(Effect==Proc::Expose)B.Marked=FMath::Max(B.Marked,Kit.Mark);
    if(B.Boss()||B.StitchProtected)return;
    if(Effect==Proc::Stagger||(Effect==Proc::Break&&Final))
    {
        B.Stun=FMath::Max(B.Stun,Kit.Stun);
        B.Dash=B.Wind=B.Readiness=0;
        B.RearTell=false;
    }
    if(Effect==Proc::Chill)B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+Kit.Control);
    if(Effect==Proc::Fire)
    {
        const float Strength=8.f+.41f*Level;
        if(B.Burn<=0||B.HeatDamage<=Strength)
        {
            B.Burn=FMath::Max(B.Burn,Kit.Control);
            B.HeatDamage=Strength;
            B.HeatSource=INDEX_NONE;
        }
    }
    if(Effect==Proc::Reel)
    {
        const auto Axis=(B.Pos-Site).GetSafeNormal2D();
        const auto Out=(Axis.IsNearlyZero()?Front:Axis)*434.;
        const auto Goal=Profile.Form==E::Hook?F.GetActorLocation():Final&&Profile.Form==E::Tide?B.Pos+Out:Site;
        Move(F,B,Goal,Kit.Dash);
    }
    if(Effect==Proc::Shove)Move(F,B,B.Pos+Front*434.,Kit.Dash);
}
void FOperatorDrive::Intercept(AField& F)
{
    using namespace OperatorEngine;
    const auto& Profile=OperatorRules::At(Kit.Hero);
    if(!OperatorRules::Blocks(Profile.Form)||Blocks>=Kit.Capacity)return;
    const auto Here=F.GetActorLocation();
    const bool Convoy=Profile.Form==E::Convoy;
    const auto CenterPoint=Profile.Form==E::Catch?Site:Convoy?
        Clip(F,Wheel,FMath::Lerp(Start,Site,SignalCrew::Convoy(Shape::Travel(Kit,Elapsed)))):Here;
    const bool Near=FVector::DistSquared(CenterPoint,Here)<=Kit.Radius*Kit.Radius&&Open(F,CenterPoint,Here);
    const bool Screen=Profile.Form==E::Glass||Profile.Form==E::Breakwater||Convoy;
    const auto Direction=Convoy?Front:Flat(F);
    for(int J=F.Bolts.Num()-1;J>=0&&Blocks<Kit.Capacity;--J)
    {
        const auto& Bolt=F.Bolts[J];
        if(Bolt.Life<=0||Bolt.BossStrike||Bolt.Thunder||Bolt.StitchProtected)continue;
        const auto Point=Bolt.Pos;
        const auto D=Point-CenterPoint;
        if(D.SizeSquared()>Kit.Radius*Kit.Radius||!Open(F,CenterPoint,Point))continue;
        if(Screen&&(D|Direction)<(Convoy?-96.:0.))continue;
        Link(F,Point,CenterPoint+FVector(0,0,44),Kit.Hero,2.3f);
        if(Blocks<3)Mark(F,Point,Kit.Hero,52.f);
        if(Wake.Ready())Wake.Contact(Point,Direction,true,Elapsed);
        F.Recycle(Bolt.Orb);
        F.Bolts.RemoveAtSwap(J);
        ++Blocks;
        if(Screen)++Stored;
        Glow=.27f;
        if(Profile.Effect==Proc::Guard&&Near)Barrier(F,Kit.Shield);
    }
}


FVector FOperatorDrive::Orbit(AField& F)const
{
    using namespace OperatorEngine;
    const auto A=Eye(F);
    const auto Axis=Flat(F),Across=FVector::UpVector^Axis;
    // A real offset, shared by the launch point and the rendered lens even
    // at low visual settings. A ceiling always shortens the orbit.
    const double Angle=Elapsed*4.3;
    const auto Offset=Axis*(202.+46.*FMath::Cos(Angle))+Across*(143.*FMath::Sin(Angle))+FVector(0,0,88.+28.*FMath::Cos(Angle));
    return Clip(F,A,A+Offset,28.);
}
void FOperatorDrive::Build(AField& F,int I,OperatorEngine::FPlan& Work)
{
    using namespace OperatorEngine;
    const E Form=OperatorRules::At(Kit.Hero).Form;
    const FVector Here=F.GetActorLocation(),A=Eye(F),AimDir=Aim(F),Facing=Flat(F);
    const FVector Side=FVector::UpVector^Front;
    const int H=Kit.Hero;
    const bool Final=I+1==Kit.Shots;
    const double R=Shape::Width(Kit,I),D=Kit.Range;
    const auto Muzzle=Hand(F);
    // The queued impact is valid independently of where a decorative
    // muzzle sits. A hidden muzzle falls back to a clear eye socket.
    const auto Source=[&](FVector P){return Open(F,Muzzle,P)?Muzzle:A;};
#include "OperatorSignals.inl"
    if(OperatorRules::Planted(Form))
    {
        const auto Offset=Front.RotateAngleAxis(Shape::Twist(Kit,I),FVector::UpVector)*Shape::Offset(Kit,I);
        const auto C=Offset.IsNearlyZero()?Site:Clip(F,Site,Site+Offset);
        Rim(F,C,R,Kit,I+1);
        if(Form==E::Flare||Form==E::Piston)
        {
            const auto Crown=Clip(F,C,C+FVector(0,0,Form==E::Piston?275.:571.));
            Link(F,Crown,C,H,5.1f,.24f);
        }
        if(Form==E::Bloom&&!Final)Link(F,Site,C,H,3.7f,.21f);
        Work.Area(F,Kit,C,R);
        Mark(F,C,H,Final?98.f:58.f);
        return;
    }
    if(Form==E::Hook)
    {
        const int K=Find(F,Lock);
        if(K==INDEX_NONE)return;
        const auto& B=F.Bots[K];
        const auto P=Body(B);
        if(FVector::DistSquared(A,P)>D*D||!Open(F,A,P))return;
        Work.Add(B,Kit,Source(P),0.);
        return;
    }
    if(Form==E::Comb)
    {
        const auto From=I?Touch:A;
        const int Prior=Find(F,Lock);
        if(!I&&Prior>=0)
        {
            const auto P=Body(F.Bots[Prior]);
            if(FVector::DistSquared(A,P)<=D*D&&Open(F,A,P))
            {
                Work.Add(F.Bots[Prior],Kit,Source(P),0.);
                return;
            }
        }
        for(const auto& B:F.Bots)
        {
            if(!Visible(B))continue;
            const auto P=Body(B);
            const double Distance=FVector::DistSquared(P,From);
            if(Distance>(I?R*R:D*D)||FVector::DistSquared(A,P)>D*D||!Open(F,From,P))continue;
            const double Repeat=B.Actor==Lock.Get()?D*D+1.:0.;
            Work.Add(B,Kit,I?From:Source(P),Distance+Repeat);
        }
        if(!Work.N)Touch=A;
        return;
    }
    if(Form==E::Orbit)
    {
        const double Distance=Shape::Offset(Kit,I);
        const double Outer=FMath::Min(Distance+R,D);
        Work.Area(F,Kit,Here,Outer,FMath::Max(0.,Distance-R));
        Rim(F,Here,Distance,Kit,I+1);
        return;
    }
    if(Form==E::Eclipse||Form==E::Venom||Form==E::Shears)
    {
        if(Form==E::Shears&&Final)Work.Lane(F,Kit,A,A+AimDir*D,R*.81);
        else Work.Fan(F,Kit,I,Here,Facing);
        return;
    }
    if(Form==E::Rivet||Form==E::Wire||Form==E::Mirror||Form==E::Glass)
    {
        const int K=Crosshair(F,Kit);
        if(K==INDEX_NONE)
        {
            Link(F,Muzzle,Clip(F,Muzzle,Muzzle+AimDir*D),H,2.f);
            return;
        }
        const auto P=Body(F.Bots[K]);
        Work.Arc(F,Kit,K,Source(P),AimDir);
        return;
    }
    if(Form==E::Drone)
    {
        const auto Lens=Orbit(F);
        for(const auto& B:F.Bots)
        {
            if(!Visible(B))continue;
            const auto P=Body(B),Diff=P-A;
            const double Size=Diff.Size();
            if(Size>D||(AimDir|Diff.GetSafeNormal())<Shape::Threshold(Kit,Size)||!Open(F,A,P)||!Open(F,Lens,P))continue;
            Work.Add(B,Kit,Lens,FVector::DistSquared(Lens,P));
        }
        return;
    }
    if(Form==E::Twins)
    {
        const auto Diagonal=Front.RotateAngleAxis(Shape::Sign(I)*47.,FVector::UpVector);
        const auto Lo=Clip(F,Site,Site-Diagonal*D*.48),Hi=Clip(F,Site,Site+Diagonal*D*.48);
        Work.Lane(F,Kit,Lo,Hi,R);
        Mark(F,Site,H,56.f,Diagonal);
        return;
    }
    if(Form==E::Scope||Form==E::Lances)
    {
        const FVector Flank=FVector::UpVector^Facing;
        const auto Dir=(AimDir*D+Flank*Shape::Wing(Kit,I)).GetSafeNormal();
        const auto End=Clip(F,A,A+Dir*D);
        Work.Lane(F,Kit,A,End,R);
        Link(F,Muzzle,End,H,2.5f,.29f);
        return;
    }
    if(Form==E::Mines)
    {
        const auto Trap=Foot;
        Foot=Here;
        if(FVector::DistSquared(Trap,Here)>D*D)return;
        const auto Ground=F.Nav.OnFloor(Trap)+FVector(0,0,84);
        const auto C=Clip(F,Trap,Ground);
        Work.Area(F,Kit,C,R);
        Rim(F,C,R,Kit,I+1);
        Mark(F,C,H,97.f);
        return;
    }
    if(Form==E::Catch)
    {
        Work.Area(F,Kit,Site,R);
        Rim(F,Site,R,Kit,I+1);
        if(Detail(F))
        {
            for(double Sign:{-1.,1.})
            {
                const auto Crown=Clip(F,Site,Site+FVector(0,0,R*.57));
                const auto Mid=Clip(F,Site,Site+Side*(Sign*R*.71)+FVector(0,0,R*.39));
                Link(F,Crown,Mid,H,2.5f,.31f);
                Link(F,Mid,Clip(F,Site,Site+Side*(Sign*R)),H,2.5f,.31f);
            }
        }
        return;
    }
    if(Form==E::Relay)
    {
        if(Final)
        {
            const auto Lo=Clip(F,Site,Site-Side*R*2.55),Hi=Clip(F,Site,Site+Side*R*2.55);
            Work.Lane(F,Kit,Lo,Hi,R*1.24);
            Mark(F,Site,H,84.f);
        }
        else
        {
            const auto Offset=Clip(F,Start,Start+Side*Shape::Wing(Kit,I));
            Work.Lane(F,Kit,Offset,Offset+Front*D,R);
        }
        return;
    }
    if(!OperatorRules::Swept(Form))return;
    const double T=Shape::Leg(Kit,I),Prev=Shape::Leg(Kit,I-1);
    if(Form==E::Saw)
    {
        // Preserve both sides of the turn even with an odd number of
        // pulses or a long simulation frame. One actor per pulse at most.
        const auto Goal=T<=.5?FMath::Lerp(Start,Site,2.*T):FMath::Lerp(Site,Here,T*2.-1.);
        if(Prev<.5&&T>.5)
        {
            const auto Turn=Clip(F,Wheel,Site);
            Work.Lane(F,Kit,Wheel,Turn,R);
            Wheel=Turn;
        }
        const auto End=Clip(F,Wheel,Goal);
        Work.Lane(F,Kit,Wheel,End,R);
        Wheel=End;
        Mark(F,Wheel,H,72.f);
        return;
    }
    const auto Goal=FMath::Lerp(Start,Site,T);
    // A shield raised mid-cast can stop a traveling wave.
    const auto End=Clip(F,Wheel,Goal);
    Work.Lane(F,Kit,Wheel,End,Kit.Radius);
    Wheel=End;
    if(Form==E::Rail)
    {
        const auto Left=Clip(F,End,End-Side*R),Right=Clip(F,End,End+Side*R);
        Link(F,Left,Right,H,5.f,.27f);
        if(Detail(F))Link(F,Left+FVector(0,0,46),Right+FVector(0,0,46),H,2.6f,.18f);
    }
    if(Form==E::Drill&&Final)
    {
        Work.Area(F,Kit,End,R);
        Rim(F,End,R,Kit,I+1);
        Link(F,End,Clip(F,End,End+FVector(0,0,356)),H,5.f,.23f);
    }
    Mark(F,End,H,Final?125.f:65.f);
}
void FOperatorDrive::Pulse(AField& F,int I)
{
    using namespace OperatorEngine;
    const auto Form=OperatorRules::At(Kit.Hero).Form;
    Glow=.27f;
    FPlan Plan;
    Build(F,I,Plan);
    const bool Charged=Stored>0&&Plan.N>0;
    if(Charged)--Stored;
    if(Elapsed>=NextSound)
    {
        FluxSoundAtGain(F.GetWorld(),OperatorRules::Sound(Kit.Hero,1),.48f);
        NextSound=Elapsed+.12f;
    }
    const int Before=Hits;
    const float Base=OperatorRules::Damage(Kit,Level);
    for(int J=0;J<Plan.N&&Live(F);++J)
    {
        const auto& Pick=Plan.Picks[J];
        const int Index=Find(F,Pick.Subject);
        if(Index==INDEX_NONE)continue;
        auto& B=F.Bots[Index];
        const auto P=Body(B);
        if(!Open(F,Pick.Source,P))continue;
        const float Raw=Base*Shape::LastBonus(Kit,I,Pick.Core,Charged);
        const float Force=B.Boss()?FMath::Min(Raw,OperatorRules::BossCeiling(Kit,B.Max)):Raw;
        if(Form==E::Comb){Touch=P;Lock=Pick.Subject;}
        Link(F,Pick.Source,P,Kit.Hero,Charged?5.f:J==0?3.4f:2.f);
        if(J<2)Mark(F,P,Kit.Hero,Charged?96.f:50.f,(P-Pick.Source).GetSafeNormal());
        if(J<2&&Wake.Ready())Wake.Contact(P,Front,Charged||I+1==Kit.Shots,Elapsed);
        ++Hits;
        Apply(F,B,I+1==Kit.Shots);
        F.Damage(Index,Force);
    }
    if(!Live(F))return;
    if(Hits>Before)
    {
        ++Beats;
        F.Paths.Signal(F,SlipPaths::EGoal::Pulse);
    }
    Payout(F,Hits>Before);
}


void FOperatorDrive::Pose(AField& F)
{
    using namespace OperatorEngine;
    auto* Part=Device.Get();
    if(!Part)return;
    const auto Form=OperatorRules::At(Kit.Hero).Form;
    const bool Animated=F.Tune[6]>.5f;
    const double D=Elapsed,S=Animated?D:0.;
    const double Charge=Shape::Charge(Kit,D);
    const double Fade=Animated?Shape::Bound(FMath::Min(D/.12,(Kit.Duration-D)/.18)):1.;
    const double Bounce=Animated?Glow/.27:0.;
    const double Spin=Animated?((Kit.Hero%2)?-1.:1.)*(55.+Kit.Hero%7*18.)*D:0.;
    const auto EyePoint=Eye(F),Facing=Flat(F),Here=F.GetActorLocation();
    const auto Look=F.GetControlRotation().Quaternion();
    const double Lens=FMath::Tan(FMath::DegreesToRadians(Shape::Bound(F.Eye->FieldOfView*.5,5.,65.)))/
                      FMath::Tan(FMath::DegreesToRadians(47.));
    const double Lift=FMath::Sin(4.2*S)*.81+Bounce*1.12;
    const FVector Socket=EyePoint+Look.RotateVector(FVector(89.-3.4*Bounce,-34.*Lens,(-13.+Lift)*Lens));
    FVector Place=Socket;
    FQuat Attitude=Look*FRotator(-7.-Bounce*4.,167.+Bounce*8.,Spin).Quaternion();
    double Scale=.71*Lens;
    bool Remote=false;
    if(Form==E::Drone)
    {
        Place=Orbit(F);
        Remote=true;
        Scale=1.73;
        Attitude=Look*FRotator(-15.,172.+4.*Lift,Spin).Quaternion();
    }
    if(OperatorRules::Planted(Form)||Form==E::Catch||Form==E::Twins||Form==E::Relay)
    {
        const double Turn=Form==E::Flare||Form==E::Bloom?S*251.:S*117.;
        const auto Offset=Front.RotateAngleAxis(Turn,FVector::UpVector)*(Form==E::Bloom?70.:Form==E::Flare?47.:0.);
        const double Height=(Form==E::Piston?158.-62.*Bounce:Form==E::Spring?61.:Form==E::Catch?123.:100.)+5.*Lift;
        Place=Clip(F,Site,Site+Offset+FVector(0,0,Height),26.);
        Scale=Shape::Bound(FVector::Dist(EyePoint,Place)*.0035,1.05,2.9);
        Remote=true;
    }
    if(OperatorRules::Swept(Form))
    {
        const double T=Shape::Travel(Kit,D);
        auto Target=Form==E::Saw&&T>.5?FMath::Lerp(Site,Here,2.*T-1.):
            FMath::Lerp(Start,Site,Form==E::Saw?T*2.:T);
        if(Form==E::Bell)Target=FMath::Lerp(T<=.5?Start:Here,Site,SignalCrew::BellLeg(T))+
            (FVector::UpVector^Front)*(Kit.Radius*.91*SignalCrew::BellSide(T));
        if(Form==E::Convoy)Target=FMath::Lerp(Start,Site,SignalCrew::Convoy(T));
        if(Form==E::Scissor)Target=FMath::Lerp(Start,Site,SignalCrew::RailJoint(T));
        Place=Clip(F,Wheel,Target,20.);
        if(Form==E::Drill)Place=Clip(F,Place,Place-FVector(0,0,58),24.);
        Remote=true;
        Scale=1.8;
    }
    if(Form==E::Mines)
    {
        Place=Clip(F,Foot,Foot+Facing*71.-FVector(0,0,67),20.);
        Remote=true;
        Scale=1.53;
    }
    if(Form==E::Orbit)
    {
        const double Turn=S*360./Kit.Interval-50.;
        const double Radius=127.+(Kit.Range-127.)*Shape::Bound((D-OperatorRules::At(Kit.Hero).Charge)/(Kit.Duration-.27));
        Place=Clip(F,Here,Here+Facing.RotateAngleAxis(Turn,FVector::UpVector)*Radius+FVector(0,0,4.*Lift),27.);
        Remote=true;
        Scale=1.83;
    }
    if(Form==E::MoonPool||Form==E::Vortex)
    {
        const double T=Shape::Bound((D-OperatorRules::At(Kit.Hero).Charge)/(Kit.Duration-.27));
        const bool Orbiting=Form==E::MoonPool;
        const auto Anchor=Orbiting?Here:Site;
        const auto Axis=(Orbiting?Facing:Front).RotateAngleAxis(T*(Orbiting?360.:513.),FVector::UpVector);
        const double RadiusNow=Orbiting?Kit.Range*.62:Kit.Radius*SignalCrew::Spiral(T);
        Place=Clip(F,Anchor,Anchor+Axis*RadiusNow+FVector(0,0,56.+Lift*8.),22.);
        Remote=true;
        Scale=1.84;
    }
    if(Form==E::Outriders||Form==E::Breakwater)
    {
        const double Arc=Form==E::Outriders?147.*FMath::Cos(S*4.):0.;
        Place=Clip(F,EyePoint,EyePoint+Facing*188.+(FVector::UpVector^Facing)*Arc+FVector(0,0,-45.),18.);
        Remote=true;
        Scale=1.31;
    }
    if(Remote&&Form!=E::Drone)
    {
        const auto Axis=(EyePoint-Place).GetSafeNormal();
        const auto Face=FRotationMatrix::MakeFromX(Axis.IsNearlyZero()?-Facing:Axis).ToQuat();
        const double Bank=Form==E::Saw?58.:Form==E::Orbit?42.:Form==E::Mines?30.:7.+Lift*3.;
        Attitude=Face*FRotator(Bank,0,Spin*(Form==E::Saw?4.:1.4)).Quaternion();
    }
    if(Remote&&Animated&&Charge<1.)
    {
        Place=FMath::Lerp(Socket,Place,Charge);
        Scale=FMath::Lerp(.71*Lens,Scale,Charge);
    }
    Scale*=Fade*(1.+.068*Bounce);
    // Bounds include the outer tip on Brax's device (11.91 cm with rounding).
    const double Radius=12.*Scale;
    // This is a visible accessory only. Its swept volume cannot overlap a
    // solid wall, a door, or the near plane, even at a narrow field of view.
    const bool Blocked=Scale<.047||F.Slip.Traveling()||FVector::DistSquared(EyePoint,Place)<FMath::Square(Radius+30.)||
        !Open(F,EyePoint,Place)||F.GetWorld()->SweepTestByChannel(EyePoint,Place,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(float(Radius)),FCollisionQueryParams(NAME_None,false,&F));
    if(Blocked)
    {
        if(Part->IsVisible())Part->SetVisibility(false);
        return;
    }
    Part->SetWorldTransform(FTransform(Attitude,Place,FVector(Scale)));
    if(!Part->IsVisible())Part->SetVisibility(true);
    if(auto* Light=Lamp.Get())
    {
        const double Exposure=Shape::Bound(F.OutputCab.Applied.Flash*.01);
        const float Gain=float(.91+Exposure*Fade*(.44+.81*Charge+1.82*Bounce));
        auto Paint=Crew::Color(Kit.Hero)*Gain;Paint.A=1;
        Light->SetVectorParameterValue(TEXT("Color"),Paint);
    }
}
void FOperatorDrive::Update(AField& F,float Dt)
{
    if(!Running)return;
    if(!Live(F)||F.Slip.Traveling()){Reset(F);return;}
    if(F.Menu||!(Dt>0)||!FMath::IsFinite(Dt))return;
    Elapsed=FMath::Min(Kit.Duration,Elapsed+Dt);
    Glow=FMath::Max(0.f,Glow-Dt);
    Intercept(F);
    const int Due=OperatorRules::Due(Kit,Elapsed);
    while(Pulses<Due&&Live(F))
    {
        const int Index=Pulses++;
        Pulse(F,Index);
    }
    if(!Live(F)){Reset(F);return;}
    if(Elapsed>=Kit.Duration){End(F,true);return;}
    Pose(F);
    Wake.Draw(F,Elapsed);
}
