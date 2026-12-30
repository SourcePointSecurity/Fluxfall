#include "ArcCombat.h"
#include "MoonEvents.h"
#include "CrownLight.h"
#include "ShotSweep.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

namespace ArcFlight
{
using FHandle=TWeakObjectPtr<UProceduralMeshComponent>;
FLinearColor Tint(int Id)
{
    static const FLinearColor Colors[]={{.41f,.81f,3.8f},{4.f,.42f,.034f},{.19f,2.28f,3.f},{.24f,3.f,1.48f},{.16f,2.8f,2.4f},{1.58f,.94f,3.2f},{1.28f,3.06f,.31f},{3.5f,1.65f,.47f}};
    static_assert(UE_ARRAY_COUNT(Colors)==FArcCombat::Schools);
    return Colors[FMath::Clamp(Id,0,FArcCombat::Schools-1)];
}
FHandle Part(AField& F,const TCHAR* Name,FVector Point)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(&F);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
    Mesh->SetWorldLocation(Point);
    FluxLoadMesh(Mesh,FString(Name));
    Mesh->RegisterComponent();
    return Mesh;
}
void Place(const FHandle& Mesh,FVector Point,FRotator Rotation,double Scale=1.)
{
    if (auto* M=Mesh.Get())
        M->SetWorldTransform(FTransform(Rotation,Point,FVector(Scale)));
}
void Release(FHandle& Handle)
{
    if (auto* M=Handle.Get()) M->DestroyComponent();
    Handle.Reset();
}
bool Trace(AField& F,FVector Start,FVector End,FHitResult& Hit)
{
    return F.GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
bool Open(AField& F,FVector Start,FVector End)
{
    return !F.GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
int32 Find(const AField& F,const TWeakObjectPtr<AActor>& Actor)
{
    auto* Target=Actor.Get();
    return Target ? F.Bots.IndexOfByPredicate([Target](const FHostile& B){return B.Actor==Target;}) : INDEX_NONE;
}
// Custom fauna and machines expose a moving torso, lens and separate limbs.
// Keep the original four sample order on legacy spells and actors.
static int Part(int Index)
{
    static constexpr int Priority[]={1,3,2,0};
    return Index<4?Priority[Index]:Index;
}
bool Exposed(AField& F,FVector From,const FHostile& B,FVector& To)
{
    if(B.Maneuver.Custom()){
        for(int I=0;I<Wildhunt::SampleCount(B);++I){
            To=Wildhunt::Sample(B,Part(I)).Center;
            if(Open(F,From,To))return true;
        }
        return false;
    }
    for (int H : {105,164,65,35})
    {
        To=Wildhunt::New(B.Type)?Wildhunt::Sample(B,H==105?1:H==164?3:H==65?2:0).Center:B.At(H);
        if (Open(F,From,To)) return true;
    }
    return false;
}
int32 Acquire(AField& F,FVector Origin,FVector Dir,double MaxDist,FVector& Aim)
{
    int32 Choice=INDEX_NONE;
    double Score=1.e9;
    for (int I=0; I<F.Bots.Num(); ++I)
    {
        const auto& B=F.Bots[I];
        const bool Custom=B.Maneuver.Custom();
        const int Count=Custom?Wildhunt::SampleCount(B):4;
        for(int L=0;L<Count;++L)
        {
            static constexpr int Height[]={105,164,65,35};
            const FVector P=(Custom||Wildhunt::New(B.Type))?Wildhunt::Sample(B,Part(L)).Center:B.At(Height[L]);
            const FVector D=P-Origin;
            const double Along=D|Dir;
            if (Along<=0 || Along>MaxDist) continue;
            const double Delta=(D-Dir*Along).Size();
            if (Delta>47.*B.Scale+.089*Along) continue;
            const double Weight=FMath::Max(0.,Delta-31.*B.Scale)/Along+Along*.000006;
            if (Weight<Score && Open(F,Origin,P)) { Aim=P; Choice=I; Score=Weight; }
        }
    }
    return Choice;
}
// First contact with a padded body sphere, including initial overlaps.
double Contact(FVector Delta,FVector Dir,double Radius)
{
    const double Along=Delta|Dir;
    const double D=Radius*Radius-(Delta-Dir*Along).SizeSquared();
    if (D<0.) return -1.;
    const double Offset=FMath::Sqrt(D);
    return Along+Offset<0. ? -1. : FMath::Max(0.,Along-Offset);
}
bool Ground(AField& F,FVector Origin,FVector Dir,FVector& Result)
{
    FVector Target;
    if (Acquire(F,Origin,Dir,4200.,Target)==INDEX_NONE)
    {
        FHitResult Wall;
        Target=Origin+Dir*2040.;
        if (Trace(F,Origin,Target,Wall))
        {
            if (Wall.bStartPenetrating) return false;
            Target=Wall.ImpactPoint+Wall.ImpactNormal*36.;
        }
        Target.Z=FMath::Min(Target.Z,Origin.Z+39.);
    }
    FHitResult Floor;
    if (!Trace(F,Target,FVector(Target.X,Target.Y,-64),Floor) || Floor.bStartPenetrating || Floor.ImpactNormal.Z<.7) return false;
    Result=Floor.ImpactPoint+FVector(0,0,8);
    return Open(F,Origin,Result+FVector(0,0,42));
}
bool SpawnPoint(AField& F,int Order,FVector& Result,const FVector* Used)
{
    const FVector O=F.GetActorLocation();
    for (int K=0; K<24; ++K)
    {
        const double Yaw=F.GetControlRotation().Yaw+(Order==0?-34. : Order==1?34.:88.)+K*45.;
        FVector P=O+FRotator(0,Yaw,0).Vector()*(K<8 ? 149. : K<16 ? 79. : 238.);
        P=F.Nav.OnFloor(P);
        bool Apart=true;
        for(int I=0;I<Order;++I)if(FVector::DistSquared2D(P,Used[I])<86.*86.)Apart=false;
        if(Apart&&F.Nav.Walkable(P)&&Open(F,O,P+FVector(0,0,64))){Result=P;return true;}
    }
    return false;
}
float ActualLoss(float Before,float After)
{
    return FMath::Clamp(Before-After,0.f,Before);
}
float ShieldGrant(float Existing,float Bonus,float MaxHP)
{
    return FMath::Max(Existing,FMath::Min(Existing+Bonus,MaxHP*.5f));
}
// Heel and toe extrema in the exported lower-leg meshes. Anchor the lower
// endpoint on the stance half of each stride instead of lifting all four feet.
double HipHeight(double Pitch,bool Front)
{
    const double Angle=FMath::DegreesToRadians(Pitch);
    const double Edge=Pitch<0 ? (Front?19.085:13.085) : (Front?-4.239:-10.239);
    return 66.*FMath::Cos(Angle)-Edge*FMath::Sin(Angle);
}
}

static_assert(FArcCombat::Schools==UFluxSave::SchoolCount);

struct FArcCombat::FInvocation
{
    FFluxSpellStats Stats;
    int32 School=0, Leeches=0;
    VanguardInk::Cast Ink;
    SpellEvo::FSeed EvolutionSeed;
    unsigned CraftTag=0;
    unsigned LoomPass=0;
    FVector LoomFrom{};
};

bool FArcCombat::RecastHit(AField& F,int32 School,int32 Index,float Amount)
{
    if(!SpellRecast::Valid(School))return false;
    // A school tag credits real damage and kills. Secondary spell dispatch
    // bypasses all cast, focus, echo, reaction and equipment callbacks.
    auto& Tag=RecastPayload[School];
    if(!Tag){Tag=MakeShared<FInvocation>();Tag->School=School;}
    return Strike(F,Index,Tag,Amount,true);
}

bool FArcCombat::Strike(AField& F,int32 Index,const FSpell& Spell,float Amount,bool Secondary)
{
    if (!F.Bots.IsValidIndex(Index) || !Spell || Amount<=0) return false;
    const FFluxSpellStats& S=Spell->Stats;
    const int32 Id=Spell->School;
    FHostile& B=F.Bots[Index];
    const float Before=B.HP;
    if (!IsValid(B.Actor) || Before<=0) return false;
    const TWeakObjectPtr<AActor> Target=B.Actor;
    if (!Secondary)
    {
        if(Spell->Ink.Serial)F.Insignia.Land(F,Spell->Ink);
        const bool Pounce=Id==3 && S.Focused && B.Wind>0 && B.Stun<=0 && !B.Boss();
        if(B.Mael)Maelstrom::Spell(F,B,Id);
        ArcPair::Trigger(F,B,Id,Amount);
        if (S.Execute && Before<B.Max*.35f) Amount*=1.6f;
        if (S.Stun>0)
        {
            if(Pounce){
                ++BellBreaks;
                F.Flare(Wildhunt::Body(B),ArcFlight::Tint(3),155,.22f,1,1.2f);
                FluxSound(F.GetWorld(),51);
            }
            const float Pin=Id==3&&S.Form==MoonPack::Hound&&S.Gift==1&&!B.Boss()?.18f:0.f;
            B.Stun=FMath::Max(B.Stun,S.Stun*(B.Boss()?.18f:Pounce?2.f:1.f)+Pin);
            if (!B.Boss()) { B.Wind=0; B.Dash=0; }
        }
    }
    const FVector LoomPoint=!Secondary&&Spell->LoomPass?Wildhunt::Body(B):FVector::ZeroVector;
    const bool Evolve=!Secondary&&Spell->EvolutionSeed.Ticket.Fresh()&&Evolution.Target(F,B);
    const FVector EvolutionPoint=(Evolve||Spell->CraftTag)?Wildhunt::Body(B):FVector::ZeroVector;
    // Damage grants drops, XP and contract credit and may swap-remove the target.
    // The original reference cannot be used past this point.
    if(F.Proof.Active){
        TGuardValue<bool> SlotDamage(F.Proof.SpellContact,true);
        F.Damage(Index,Amount);
    }else F.Damage(Index,Amount);
    const int32 Live=ArcFlight::Find(F,Target);
    const bool Died=Live==INDEX_NONE;
    const float Loss=F.Proof.Active?(F.Proof.Exercise.Enabled?F.Proof.Exercise.LastLoss:Amount):ArcFlight::ActualLoss(Before,Died?0.f:F.Bots[Live].HP);
    if (Loss<=0) return false;
    if(!Secondary&&Spell->CraftTag)F.Craft.Land(F,FluxFieldcraft::Spellwork,Spell->CraftTag,Id,EvolutionPoint);
    if(Evolve)Evolution.Touch(F,Spell->EvolutionSeed,Target,EvolutionPoint);
    if (!Secondary&&Spell->LoomPass){
        F.Loom.Arm(F,Spell->LoomPass,Spell->LoomFrom,LoomPoint);
        Spell->LoomPass=0;
    }
    ++Hits[Id]; DamageDone[Id]+=Loss;
    if (Died) ++Kills[Id];
    if (S.Leech && Spell->Leeches<5 && F.HP<F.P->MaxHP())
    {
        ++Spell->Leeches;
        F.HP=FMath::Min(F.P->MaxHP(),F.HP+.01f*F.P->MaxHP());
    }
    if (!Secondary && !Died)
    {
        if (S.Echo && Delayed.Num()<192) Delayed.Add({Target,Spell,.18f,Amount*.5f,1});
        if (Id==1 && Delayed.Num()<192) Delayed.Add({Target,Spell,.38f,Amount*.08f,3});
    }
    return true;
}

#include "CrownCombat.inl"
#include "GardenCombat.inl"

void FArcCombat::Lightning(AField& F,const FSpell& Spell,int32 First)
{
    FVector From=F.Eye->GetComponentLocation();
    TSet<AActor*> Visited;
    int32 Index=First;
    const auto& S=Spell->Stats;
    FVector BranchRoot=From;
    bool Branching=S.Focused;
    for (int J=0; J<S.Count && Index!=INDEX_NONE; ++J)
    {
        FVector To;
        if (!ArcFlight::Exposed(F,From,F.Bots[Index],To)) break;
        if(J==0){
            const FVector Direction=(To-From).GetSafeNormal();
            const float Block=F.Squad.PanelHit(From,Direction,float(FVector::Dist(From,To)));
            if(Block>=0){
                const int32 Source=ArcFlight::Find(F,F.Squad.Panel.Owner);
                // A Fork can find the projector through its conductive shield,
                // provided that the actual projector is in range and in view.
                FVector Tip;
                if(S.Focused && Source>=0 && ArcFlight::Exposed(F,From,F.Bots[Source],Tip) &&
                   FVector::DistSquared(From,Tip)<6200.*6200.){
                    Index=Source;To=Tip;
                }else{
                    const FVector End=From+Direction*Block;
                    F.TraceLight(From+F.GetControlRotation().RotateVector({46,-21,-19}),End,1,1.6f,.12f);
                    F.PanelImpact(End,S.Damage);
                    return;
                }
            }
            BranchRoot=To;
        }else if(Branching)++FocusForks;
        Visited.Add(F.Bots[Index].Actor);
        FVector Last=From;
        if (J==0)
        {
            const FVector Palm=From+F.GetControlRotation().RotateVector({46,-21,-19});
            if (ArcFlight::Open(F,From,Palm) && ArcFlight::Open(F,Palm,To)) Last=Palm;
        }
        const FVector Start=Last;
        const float Life=.124f+.018f*J;
        if(J<6)F.Pyro.Arc(F,Start,To,J==0?1.15f:.82f);
        for (int K=1; K<=8; ++K)
        {
            FVector Knot=FMath::Lerp(Start,To,K/8.);
            if (K!=8)
            {
                const FVector Bend=Knot+Vfx.VRand()*FMath::Min(43.,(To-Start).Size()*.06);
                if (ArcFlight::Open(F,Last,Bend) && ArcFlight::Open(F,Bend,To)) Knot=Bend;
            }
            if (!ArcFlight::Open(F,Last,Knot)) Knot=To;
            // Hold the projected thickness steady as the bolt leaves the hand.
            const float Width=FMath::Clamp(float(FVector::Dist(Last,F.Eye->GetComponentLocation()))*.0054f,.63f,4.6f);
            F.TraceLight(Last,Knot,1,Width,Life);
            if (K==3 || K==6)
            {
                const FVector Joint=Knot+Vfx.VRand()*34.;
                const FVector Tip=Joint+(To-Start).GetSafeNormal()*54.+Vfx.VRand()*25.;
                if (ArcFlight::Open(F,Knot,Joint)&&ArcFlight::Open(F,Joint,Tip))
                {
                    F.TraceLight(Knot,Joint,3,Width*.55f,Life*.88f);
                    F.TraceLight(Joint,Tip,3,Width*.31f,Life*.72f);
                }
            }
            Last=Knot;
            if (Last.Equals(To)) break;
        }
        if(J==0){ArcShow.Contact(0,To,From-To,S.Focused);F.Motes.Emit(F,AetherFX::ECue::Spark,To,From-To);}
        F.Flare(To,ArcFlight::Tint(0),137,.23f,2,1.72f);
        F.Burst(To,7,true);
        Strike(F,Index,Spell,S.Damage);
        // Reacquire after each hit as a kill may swap-remove an array entry.
        // First three branches originate on the same conductor. Surplus ranks
        // chain outwards. A sparse group falls back to the last successful arc.
        Index=INDEX_NONE;
        if(J>=3)Branching=false;
        for(int Pass=0;Pass<2&&Index==INDEX_NONE;++Pass){
            From=Branching?BranchRoot:To;
            double Best=S.Radius*S.Radius;
            for (int I=0; I<F.Bots.Num(); ++I){
                const FHostile& B=F.Bots[I];
                if(Visited.Contains(B.Actor))continue;
                const double Dist=FVector::DistSquared((B.Maneuver.Custom()||Wildhunt::New(B.Type))?Wildhunt::Body(B):B.At(105),From);
                if(Dist>=S.Radius*S.Radius)continue;
                const bool LiveProjector=B.Type==Wildhunt::Prism &&
                   ((F.Squad.Panel.Active()&&F.Squad.Panel.Owner.Get()==B.Actor) || (B.Wind>0&&B.Hunt.Linked));
                const double Rank=Dist-(S.Focused&&LiveProjector?S.Radius*S.Radius:0.);
                FVector Visible;
                if(Rank<Best && ArcFlight::Exposed(F,From,B,Visible)){ Best=Rank;Index=I; }
            }
            if(Index!=INDEX_NONE || !Branching || J==0)break;
            Branching=false;
        }
    }
}

bool FArcCombat::Cast(AField& F,int32 School)
{
    if (School<0 || School>=Schools || !F.P || !F.Eye || F.Menu || F.Dead || F.Clear || F.HP<=0 || Cooldown[School]>0) return false;
    const FFluxSpellStats S=F.P->Spell(School);
    if (Mana<S.Cost || S.Count<=0) return false;
    const FVector Origin=F.Eye->GetComponentLocation(), Dir=F.GetControlRotation().Vector();
    int32 First=INDEX_NONE;
    FVector Aim=FVector::ZeroVector;
    FVector Den[3];
    FPlant Where{};
    const bool Variant=F.P->VerseChoice(School)>0;
    FluxVerses::FTicket NewVerse;
    if(Variant)
    {
        if(!Verses.Prepare(F,School,NewVerse))return false;
        const auto& Spot=NewVerse.Track.Focus;
        Aim=FVector(Spot.X,Spot.Y,Spot.Z);
    }
    else
    {
    if (School==0)
    {
        First=ArcFlight::Acquire(F,Origin,Dir,6200.,Aim);
        if (First==INDEX_NONE) return false;
    }
    if (School==1 && Balls.Num()+S.Count>12) return false;
    if (School==2){
        if (S.Focused) Aim=F.Nav.OnFloor(F.GetActorLocation())+FVector(0,0,8);
        else if (!ArcFlight::Ground(F,Origin,Dir,Aim)) return false;
    }
    if (School==3)
        for (int J=0; J<FMath::Min(S.Count,3); ++J)
            if (!ArcFlight::SpawnPoint(F,J,Den[J],Den)) return false;

    if((School==4||School==5)&&!ReadyCrown(F,School,S))return false;
    // Plant location declared before the alternative launch path.
    if(School==6&&(Thorns||!Sow(F,S,Where)))return false;
    if(School==7&&Sun)return false;
    } // original incantation
    FSpell Spell=MakeShared<FInvocation>();
    Spell->Stats=S;
    if(Variant)Spell->Stats.Stun*=.65f;
    Spell->School=School;
    Mana=FMath::Max(0.f,Mana-S.Cost);
    Cooldown[School]=Duration[School]=S.Cooldown;
    ++Casts[School];
    Spell->EvolutionSeed=Evolution.Pay(F,School,S.Damage,Dir);
    F.Pets.LinkCast(F,School);
    F.GunTrack.Cast(F,School);
    Spell->CraftTag=F.Craft.Token(F,FluxFieldcraft::Spellwork);
    if(Canticle.Paid(F,School,S.Damage,Origin,Dir,Aim))
    {
        // Only a school tag. Secondary damage cannot cast a second spell,
        // leech, trigger a pair, or grant another cast's worth of mastery.
        CanticlePayload=MakeShared<FInvocation>();
        CanticlePayload->School=School;
    }
    Spell->Ink=F.Insignia.Paid(F,School);
    Spell->LoomPass=F.Loom.Clock.Permit();Spell->LoomFrom=Origin;
    F.Prism.Cast(F);
    F.Trek.Spell(F);
    F.Trek.Wake.Cast(F,School);
    F.PilotRites.Spell(F,School);
    F.Inlay.Cast(F,School);
    F.HP=FMath::Min(F.P->MaxHP(),F.HP+S.Heal);
    F.Shield=ArcFlight::ShieldGrant(F.Shield,S.Shield,F.P->MaxHP());
    if(F.Proof.Active){
        F.Proof.Start(F);
        if(F.Proof.Current.Live())++F.Proof.Current.Casts;
    }else{
        F.P->AwardSpellXP(School,20);
        F.SavePending=true;
    }
    for(int Slot=0;Slot<2;++Slot)
        if(F.P->SpellSlot(Slot)==School)Recasts[Slot].Paid(F,Slot,School,S.Damage);
    F.Cast=.4f;
    ArcShow.Begin(School,S.Focused);
    F.AdvanceContract(2);
    if(Variant)
    {
        VersePayload[School]=Spell;
        Verses.Start(F,NewVerse);
        return true;
    }
    FluxSound(F.GetWorld(),School==4?364:School==5?371:School==6?412:School==7?415:18+School);
    const FVector Palm=Origin+F.GetControlRotation().RotateVector({79,-33,-24});
    if (ArcFlight::Open(F,Origin,Palm)) F.Flare(Palm,ArcFlight::Tint(School),39,.24f,2,1.7f);
    switch (School)
    {
    case 6:Plant(F,Spell,Where);break;
    case 7:
        Sun=Spell;Shutter.Begin(S.Count,S.Duration);
        for(int32 I=0;I<3;++I)
        {
            Facet[I]=ArcFlight::Part(F,TEXT("garden_facet"),Palm);
            if(Facet[I].IsValid())Facet[I]->SetVisibility(false);
        }
        LensAngle=0;Spoken=false;
        break;
    case 4:case 5:
        CreateCrown(F,Spell);
        break;
    case 0:
        Lightning(F,Spell,First);
        break;
    case 1:
        for (int J=0; J<S.Count; ++J)
        {
            auto& B=Balls.AddDefaulted_GetRef();
            B.Spell=Spell;
            B.Life=S.Duration;
            B.Dir=Dir.RotateAngleAxis(J==0?0.:J==1?-5.:5.,FVector::UpVector);
            B.Point=Origin;
            B.Core=ArcFlight::Part(F,TEXT("fireball"),Origin);
            B.Shell=ArcFlight::Part(F,TEXT("fireball_mantle"),Origin);
            if (B.Core.IsValid()) B.Core->SetVisibility(false);
            if (B.Shell.IsValid()) B.Shell->SetVisibility(false);
        }
        break;
    case 2:
        Ice=Spell;
        StormAt=Aim;
        F.Motes.Emit(F,AetherFX::ECue::Ice,StormAt+FVector(0,0,11));
        StormTime=S.Duration;
        Pulses=S.Count;
        UntilPulse=0;
        F.Flare(StormAt,ArcFlight::Tint(2),S.Radius*.5f,.46f,2,4.f,true);
        break;
    case 3:
        EndPack();
        Wolf=Spell;
        WolfTime=S.Duration;
        Kit.Start(S.Form,S.Gift);
        FVector Point{};
        const int AimId=ArcFlight::Acquire(F,Origin,Dir,S.Radius,Point);
        if(F.Bots.IsValidIndex(AimId)&&ArcFlight::Open(F,Origin,Point))
        {
            Command=F.Bots[AimId].Actor;
            PointTime=1.12f;
        }
        Hunt=F.Nav;
        Repath=0;
        WolfAt=Den[0];
        F.Motes.Emit(F,AetherFX::ECue::Bloom,Den[0]+FVector(0,0,7));
        ArcShow.Summon(Den[0]+FVector(0,0,3),S.Focused);
        for (int J=0; J<FMath::Min(S.Count,3); ++J)
        {
            auto& W=Pack.AddDefaulted_GetRef();
            W.At=Den[J];W.Bite=J*.091f;
            W.Facing=F.GetControlRotation().Yaw;
            static const TCHAR* Names[]={TEXT("wolf_body"),TEXT("wolf_head"),TEXT("wolf_fore"),TEXT("wolf_fore"),TEXT("wolf_hind"),TEXT("wolf_hind"),TEXT("wolf_tail")};
            if(!MoonVisual::Bind(F,W.Rig,Kit.Form))
                for (int K=0; K<7; ++K) W.Part[K]=ArcFlight::Part(F,Names[K],W.At);
            Moonwell::FX(F,0,Kit.Form,W.At+FVector(0,0,64),W.At);
        }
        Spirits(F,0);
        break;
    }
    return true;
}

bool FArcCombat::HasSnare(FVector* Where) const
{
    for(const auto& Ball:Balls)if(Ball.Snare){
        if(Where)*Where=Ball.Point;
        return true;
    }
    return false;
}

void FArcCombat::Projectiles(AField& F,float Dt)
{
    for (int N=Balls.Num()-1; N>=0; --N)
    {
        auto& B=Balls[N];
        const auto& S=B.Spell->Stats;
        const FVector Start=B.Point;
        const double Step=B.Snare?0.:2470.*FMath::Min(Dt,B.Life);
        const FVector End=Start+B.Dir*Step;
        FHitResult Wall;
        const bool Blocked=!B.Snare && F.GetWorld()->SweepSingleByChannel(Wall,Start,End,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(14.f),FCollisionQueryParams(NAME_None,false,&F));
        double Distance=Blocked ? FMath::Max(0.,double(Wall.Distance)-.5) : Step;
        int32 Direct=INDEX_NONE;
        for (int I=0; !B.Snare&&I<F.Bots.Num(); ++I)
        {
            const auto& Enemy=F.Bots[I];
            if(Enemy.Maneuver.Custom()){
                const auto Tap=FluxWeakspot::Trace(F,Enemy,Start,B.Dir,Distance,14.);
                if(Tap.Slot>=0){Direct=I;Distance=Tap.Travel;}
                continue;
            }
            for (int Slot=0;Slot<Wildhunt::SampleCount(Enemy);Slot++)
            {
                const auto Sample=Wildhunt::Sample(Enemy,Slot);
                const FVector P=Sample.Center;
                const double Hit=ArcFlight::Contact(P-Start,B.Dir,14.+((Wildhunt::New(Enemy.Type)||Enemy.Chimes||Enemy.Bloom||Enemy.CrownFight)?Sample.Radius:39.*Enemy.Scale));
                if (Hit>=0. && Hit<Distance && ArcFlight::Open(F,Start,P)) { Direct=I; Distance=Hit; }
            }
        }
        if(!B.Snare){
            const float D=F.Squad.PanelHit(Start,B.Dir,float(Distance),14.f);
            if(D>=0){
                F.PanelImpact(Start+B.Dir*D,S.Damage);
                ArcFlight::Release(B.Core);ArcFlight::Release(B.Shell);
                Balls.RemoveAtSwap(N);
                continue;
            }
        }
        B.Point=Start+B.Dir*Distance;
        B.Life-=Dt;
        if(S.Focused && Blocked && !Wall.bStartPenetrating && Direct==INDEX_NONE){
            // Stick to the swept surface. A direct hit on an enemy still
            // explodes immediately. Keep the centre on this side of cover.
            B.Snare=true; B.Life=1.8f; B.Trail=0;
            B.Normal=Wall.ImpactNormal.GetSafeNormal();
            B.Dir=B.Normal;
            F.Burst(B.Point,9);FluxSound(F.GetWorld(),50);
            FluxWorldImpact(F.GetWorld(),B.Point,B.Normal,1.28f);
        }
        if(B.Snare){
            bool Found=false;
            const double Trip=FMath::Min(245.,.56*S.Radius);
            if(B.Life<1.64f)
                for(const auto& Enemy:F.Bots){
                    if(FVector::DistSquared(Wildhunt::Body(Enemy),B.Point)>Trip*Trip)continue;
                    FVector Visible;
                    if(ArcFlight::Exposed(F,B.Point,Enemy,Visible)){Found=true;break;}
                }
            if(B.Life>0 && !Found){
                const FRotator Pose=B.Normal.Rotation();
                const float Pulse=.5f+.5f*FMath::Cos(23*B.Life);
                const bool Show=FVector::DistSquared(B.Point,F.Eye->GetComponentLocation())>64.*64.;
                if(B.Core.IsValid())B.Core->SetVisibility(Show);
                if(B.Shell.IsValid())B.Shell->SetVisibility(Show);
                ArcFlight::Place(B.Core,B.Point,FRotator(Pose.Pitch,Pose.Yaw,Elapsed*211),.71+.19*Pulse);
                ArcFlight::Place(B.Shell,B.Point,FRotator(Pose.Pitch,Pose.Yaw,-Elapsed*175),1.12+.24*Pulse);
                if((B.Trail-=Dt)<=0){
                    B.Trail=.095f;
                    F.Flare(B.Point,ArcFlight::Tint(1),71,.14f,0,.42f);
                    for(int Side=0;Side<6;++Side){
                        const auto Arm=Pose.RotateVector(FVector(0,1,0)).RotateAngleAxis(60*Side+Elapsed*45,B.Normal);
                        const FVector Outer=B.Point+Arm*(52+9*Pulse);
                        if(ArcFlight::Open(F,B.Point,Outer))F.TraceLight(Outer,Outer-Arm*17,0,2.4f,.11f);
                    }
                }
                continue;
            }
            if(Found)++SnareTrips;
            ++SnareBursts;
        }
        if (Blocked || B.Snare || Direct!=INDEX_NONE || B.Life<=0)
        {
            F.Motes.Emit(F,AetherFX::ECue::Coal,B.Point);
            F.Pyro.Fire(F,B.Point,S.Focused?125.f:92.f,B.Snare?B.Normal:FVector::UpVector,B.Snare);
            ArcShow.Contact(1,B.Point,B.Snare?B.Normal:(Blocked&&Direct==INDEX_NONE?FVector(Wall.ImpactNormal):-B.Dir),S.Focused);
            F.Flare(B.Point,ArcFlight::Tint(1),196,.41f,0,3.1f);
            F.Flare(B.Point,ArcFlight::Tint(1),98,.35f,1,6.f);
            F.Burst(B.Point,22);
            if (!B.Snare && Blocked && Direct==INDEX_NONE) FluxWorldImpact(F.GetWorld(),B.Point,Wall.ImpactNormal,2.3f);
            for (int I=F.Bots.Num()-1; I>=0; --I)
            {
                const FHostile& Enemy=F.Bots[I];
                const double Range=FVector::Dist(FluxWeakspot::Center(Enemy,92),B.Point);
                FVector Face;
                if (I!=Direct && (Range>S.Radius || !ArcFlight::Exposed(F,B.Point,Enemy,Face))) continue;
                const float Falloff=I==Direct?1.f:FMath::Lerp(1.f,.49f,float(Range/FMath::Max(1.f,S.Radius)));
                Strike(F,I,B.Spell,S.Damage*Falloff);
            }
            ArcFlight::Release(B.Core);
            ArcFlight::Release(B.Shell);
            Balls.RemoveAtSwap(N);
            continue;
        }
        const bool Visible=FVector::DistSquared(B.Point,F.Eye->GetComponentLocation())>95.*95.;
        if (B.Core.IsValid()) B.Core->SetVisibility(Visible);
        if (B.Shell.IsValid()) B.Shell->SetVisibility(Visible);
        FRotator Facing=B.Dir.Rotation();
        // Ease the visual into the traced path from the left palm. Keep the
        // authoritative impact on the reticle and never shift through cover.
        const float NearView=FMath::Clamp(1.f-float(S.Duration-B.Life)/.265f,0.f,1.f);
        const FVector Offset=Facing.RotateVector(FVector(0,-44,-24))*NearView;
        const FVector Visual=NearView>0 && ArcFlight::Open(F,B.Point,B.Point+Offset)?B.Point+Offset:B.Point;
        Facing.Roll=B.Life*441;
        ArcFlight::Place(B.Core,Visual,Facing);
        Facing.Roll*=-.69f;
        ArcFlight::Place(B.Shell,Visual,Facing,1.+.12*FMath::Sin(B.Life*22.));
        if (Visible && (B.Trail-=Dt)<=0)
        {
            B.Trail=.043f;
            F.Flare(Visual,ArcFlight::Tint(1),56,.12f,0,.24f);
            for (int J=0;J<4;J++)
            {
                const FVector Ember=Vfx.VRand();
                F.Particle(Visual+Ember*10,-B.Dir*110+Ember*92,FVector(5,1.35,1.35),.12f,false);
            }
        }
    }
}

void FArcCombat::Blizzard(AField& F,float Dt)
{
    if (Ice)
    {
        const auto& S=Ice->Stats;
        StormTime=FMath::Max(0.f,StormTime-Dt);
        if(S.Focused)StormAt=F.Nav.OnFloor(F.GetActorLocation())+FVector(0,0,8);
        ArcShow.Storm(StormAt,S.Radius,StormTime,S.Focused);
        UntilPulse-=Dt;
        const FVector Core=StormAt+FVector(0,0,48);
        while (UntilPulse<=0 && Pulses>0)
        {
            UntilPulse+=FMath::Max(.05f,S.Interval);
            --Pulses;
            F.Flare(StormAt,ArcFlight::Tint(2)*.68f,S.Radius*1.49f,.65f,1,1.34f,true);
            for (int I=F.Bots.Num()-1; I>=0; --I)
            {
                const FHostile& B=F.Bots[I];
                FVector Impact;
                if (FVector::DistSquared2D(B.Pos,Core)>S.Radius*S.Radius ||
                    FMath::Abs(FluxWeakspot::Center(B,100).Z-Core.Z)>605 || !ArcFlight::Exposed(F,Core,B,Impact)) continue;
                F.Flare(Impact,ArcFlight::Tint(2),73,.22f,2,1.94f);
                F.Burst(Impact,4,true);
                Strike(F,I,Ice,S.Damage);
            }
            for (int J=0; J<12 && Shards.Num()<24; ++J)
            {
                const double Angle=J*30.+Pulses*19.;
                const FVector P=Core+FRotator(0,Angle,0).Vector()*(S.Radius*Vfx.FRandRange(.15f,.96f));
                if (!ArcFlight::Open(F,Core,P)) continue;
                FHitResult Floor,Roof;
                if (!ArcFlight::Trace(F,P,P-FVector(0,0,403),Floor) || Floor.bStartPenetrating || Floor.ImpactNormal.Z<.6) continue;
                const FVector End=Floor.ImpactPoint+FVector(0,0,29);
                FVector Start=End+FVector(50,0,541);
                if (ArcFlight::Trace(F,End,Start,Roof)) Start=Roof.ImpactPoint+Roof.ImpactNormal*36.;
                if (Start.Z-End.Z<94. || !ArcFlight::Open(F,Start,End)) continue;
                auto& Chip=Shards.AddDefaulted_GetRef();
                Chip.Start=Start;
                Chip.End=End;
                Chip.Mesh=IdleShards.Num()?IdleShards.Pop(EAllowShrinking::No):ArcFlight::Part(F,TEXT("ice_shard"),Start);
                if (Chip.Mesh.IsValid()) Chip.Mesh->SetVisibility(true);
            }
        }
        if (StormTime<=0) Ice.Reset();
    }
    for (int I=Shards.Num()-1; I>=0; --I)
    {
        auto& Chip=Shards[I];
        Chip.Age+=Dt;
        const float T=FMath::Min(Chip.Age/.39f,1.f);
        const FVector P=FMath::Lerp(Chip.Start,Chip.End,T*T);
        FRotator R=(Chip.End-Chip.Start).Rotation();
        R.Roll=T*218;
        ArcFlight::Place(Chip.Mesh,P,R,1.25);
        if (Chip.Age<=Dt && ArcFlight::Open(F,Chip.Start,Chip.End))
            F.TraceLight(Chip.Start,Chip.End,1,.82f,.22f);
        if (T<1) continue;
        F.Flare(P,ArcFlight::Tint(2),49,.21f,0,1.6f);
        F.Particle(P,FVector(0,0,150)+Vfx.VRand()*92,FVector(11,4,4),.24f,true);
        if (Chip.Mesh.IsValid())
        {
            Chip.Mesh->SetVisibility(false);
            IdleShards.Add(Chip.Mesh);
        }
        Shards.RemoveAtSwap(I);
    }
}

void FArcCombat::EndPack()
{
    for(auto& W:Pack)
    {
        MoonVisual::Release(W.Rig);
        for(auto& Joint:W.Part)ArcFlight::Release(Joint);
    }
    Pack.Reset();
    Wolf.Reset();
    WolfTime=0;
    Quarry.Reset();Command.Reset();LastRush.Reset();Marked.Reset();
    Scented.Reset();Kit={};PointTime=CueDelay=0;
    Hunt=FFluxNav();
}

bool FArcCombat::Rushing()const
{
    for(const auto& W:Pack)if(W.Run>0||W.Charge>0)return true;
    return false;
}

bool FArcCombat::GuardBolt(AField& F,FVector Contact)
{
    // The caller already tested the swept bolt against walls, hero catches,
    // current and transit protection. Do not spend charges during invulnerability.
    if(!Wolf||WolfTime<=0||!Kit.Ready()||F.Menu||F.HP<=0||F.Dead||F.Clear||F.Wait>0||F.Evade>0||F.SinceHit<.26f)return false;
    const FVector Player=F.GetActorLocation();
    for(const auto& W:Pack)
    {
        const auto Head=W.At+FVector(0,0,78);
        if(FVector::DistSquared(Head,Player)>MoonPack::Shield*MoonPack::Shield||
           !ArcFlight::Open(F,Head,Player)||!ArcFlight::Open(F,Head,Contact))continue;
        if(!Kit.Block())return false;
        ++Interceptions;
        Repath=0;
        Moonwell::FX(F,3,Kit.Form,Contact,Head);
        return true;
    }
    return false;
}

namespace MoonChase
{
static bool Valid(const FHostile& B,FVector Player,float Limit)
{
    return MoonPack::Eligible(FVector::Dist2D(Player,B.Pos),Limit,B.At(35).Z-B.Pos.Z,
        B.HP>0&&!B.Cloaked&&IsValid(B.Actor)&&!B.Actor->IsHidden());
}
static bool Lane(AField& F,FVector From,const FHostile& B)
{
    const auto Head=From+FVector(0,0,78);
    return ArcFlight::Open(F,Head,B.Pos+FVector(0,0,78))&&ArcFlight::Open(F,Head,FluxWeakspot::Center(B,65));
}
static bool Straight(AField& F,FVector From,const FHostile& B)
{
    return FBreadcrumbPath::Straight(F.Nav,From,B.Pos)&&Lane(F,From,B);
}
static bool Step(AField& F,FVector& P,FVector Move)
{
    // Recheck at sub-cell intervals even for a long frame during a rush.
    const int Steps=FMath::Clamp(FMath::CeilToInt(Move.Size2D()/24.),1,18);
    auto A=P;
    for(int J=1;J<=Steps;++J)
    {
        const auto B=F.Nav.OnFloor(P+Move*(double(J)/Steps));
        const auto Neck=FVector(0,0,78);
        if(!F.Nav.Walkable(B)||!Highline::LegalRise(A,B)||!FBreadcrumbPath::Straight(F.Nav,A,B)||
           !ArcFlight::Open(F,A+Neck,B+Neck))return false;
        A=B;
    }
    P=A;return true;
}
}

void FArcCombat::ChoosePack(AField& F)
{
    const auto& S=Wolf->Stats;
    const auto Here=F.GetActorLocation();
    Quarry.Reset();
    Repath=S.Focused?.104f:.22f;
    FBreadcrumbPath Estimate;
    int Probes=0;
    // Reserve at most one indirect approach. Companions choose visible
    // flanks independently and share a single field around larger walls.
    for(int I=0;I<Pack.Num();++I)
    {
        auto& W=Pack[I];
        const auto Old=W.Target;
        double Best=1.e12;
        int Choice=INDEX_NONE;
        bool Indirect=false;
        for(int Id=0;Id<F.Bots.Num();++Id)
        {
            const auto& B=F.Bots[Id];
            if(!MoonChase::Valid(B,Here,S.Radius))continue;
            const bool Sticky=Old.Get()==B.Actor;
            const bool Locked=Sticky&&(W.Run>0||W.Charge>0);
            const bool Bell=S.Focused&&B.Wind>0&&B.Stun<=0;
            const bool Pointed=I==0&&PointTime>0&&Command.Get()==B.Actor;
            const double Range=FVector::Dist2D(Here,B.Pos),D=FVector::Dist2D(W.At,B.Pos);
            if(I==0&&Kit.Form==MoonPack::Guard&&!Kit.Counter&&!Bell&&!Pointed&&Range>MoonPack::Chase)continue;
            bool Taken=false;
            for(int K=0;K<I;++K)Taken|=Pack[K].Target.Get()==B.Actor;
            // Nonnegative detour means a worse lower bound cannot win.
            const double BaseCost=Locked?-1.e9:MoonPack::Score(D,Range,0.,Taken,Sticky,Pointed,Bell,B.Boss(),S.Radius);
            if(BaseCost>=Best)continue;
            const bool Open=MoonChase::Straight(F,W.At,B);
            if(!Open&&Quarry.IsValid()&&Quarry.Get()!=B.Actor&&!Locked)continue;
            double Detour=Open?0.:170.;
            if(!Open&&I==0&&FVector::DistSquared2D(W.At,Here)<450.*450.&&Probes<3)
            {
                ++Probes;
                if(Estimate.Build(F.Nav,Here,B.Pos,false))Detour=FMath::Clamp(Estimate.Length-Range,0.,1160.);
            }
            const double Score=BaseCost+Detour;
            if(Score<Best){Best=Score;Choice=Id;Indirect=!Open;}
        }
        if(Choice==INDEX_NONE)W.Target.Reset();
        else
        {
            const auto& B=F.Bots[Choice];
            W.Target=B.Actor;
            if(Indirect&&!Quarry.IsValid())Quarry=B.Actor;
            if(Old!=W.Target)
            {
                if(I>0&&W.Target!=Pack[0].Target)++Flanks;
                if(!I&&CueDelay<=0&&FVector::DistSquared2D(W.At,B.Pos)>440.*440.&&
                   ArcFlight::Open(F,F.Eye->GetComponentLocation(),FluxWeakspot::Center(B,105)))
                {
                    Moonwell::FX(F,7,Kit.Form,FluxWeakspot::Center(B,105),W.At+FVector(0,0,78));
                    CueDelay=1.1f;
                }
            }
        }
        W.FollowFlow=Indirect;
        if(Old!=W.Target){W.Run=W.Charge=W.Anticipate=0;}
    }
    const int Id=ArcFlight::Find(F,Quarry);
    if(Id>=0)Hunt.Update(F.Bots[Id].Pos);
}

void FArcCombat::Spirits(AField& F,float Dt)
{
    if(!Wolf)return;
    WolfTime=FMath::Max(0.f,WolfTime-Dt);
    if(WolfTime<=0)
    {
        for(const auto& W:Pack)Moonwell::FX(F,1,Kit.Form,W.At+FVector(0,0,64),W.At);
        EndPack();
        return;
    }
    const auto& S=Wolf->Stats;
    const FVector Here=F.GetActorLocation();
    Repath-=Dt;PointTime-=Dt;CueDelay-=Dt;Kit.Tick(Dt);
    if(Repath<=0)ChoosePack(F);
    for(int I=0;I<Pack.Num();++I)
    {
        FSpirit& W=Pack[I];
        W.Bite-=Dt;
        W.Lunge=FMath::Max(0.f,W.Lunge-Dt);
        const int32 Index=ArcFlight::Find(F,W.Target);
        const bool Hunting=Index!=INDEX_NONE&&MoonChase::Valid(F.Bots[Index],Here,S.Radius);
        const FVector Goal=Hunting?F.Bots[Index].Pos:Here;
        const auto Old=W.At;
        const FVector Face=Hunting?FluxWeakspot::Center(F.Bots[Index],65):Here;
        const double D=FVector::Dist2D(W.At,Goal);
        const bool Lane=Hunting&&MoonChase::Lane(F,W.At,F.Bots[Index]);
        const bool Direct=Lane&&FBreadcrumbPath::Straight(F.Nav,W.At,Goal);
        const float Lead=MoonPack::Announce(Kit.Form);
        if(!Hunting)
        {
            if(W.Target.IsStale()||W.Target.IsValid())Repath=0;
            W.Target.Reset();W.Run=W.Charge=W.Anticipate=0;
        }
        if(!Direct&&(W.Run>0||W.Charge>0))
        {
            W.Run=W.Charge=W.Anticipate=0;Repath=0;
        }
        if(W.Run>0)W.Run=FMath::Max(0.f,W.Run-Dt);
        const bool Urgent=Hunting&&S.Focused&&F.Bots[Index].Wind>0&&!F.Bots[Index].Boss();
        if(Kit.Form==MoonPack::Hart&&!Urgent&&Direct&&W.Bite<=.18f&&Dt>0&&
           !Rushing()&&Kit.Rush(W.Target!=LastRush,D))
        {
            LastRush=W.Target;
            W.Charge=Lead;
        }
        if(W.Charge>0)
        {
            W.Charge=FMath::Max(0.f,W.Charge-Dt);
            if(W.Charge<=0)
            {
                W.Run=1.22f;++RushStarts;
                Moonwell::FX(F,5,Kit.Form,W.At+FVector(0,0,64),W.At);
            }
        }
        const double Speed=W.Run>0?1840.:D>1000.?1080.:845.;
        // The bite anticipates contact during approach, with its own cooldown.
        // Pack Bell is allowed to pounce promptly on an active warning.
        const double LeadTime=Urgent?.115:Lead;
        if(Lane&&W.Bite<=LeadTime&&D<=MoonPack::Reach+Speed*LeadTime)
            W.Anticipate=FMath::Min(1.f,W.Anticipate+float(Dt/LeadTime));
        else if(!Lane||D>MoonPack::Reach+Speed*LeadTime+36.)W.Anticipate=0;
        if(W.Run>0||W.Charge>0)W.Anticipate=W.Run>0?1.f:1.f-W.Charge/Lead;
        const bool InReach=Lane&&D<=MoonPack::Reach;
        const bool Rest=!Hunting&&D<=194.;
        if(!InReach&&!Rest&&W.Charge<=0&&Dt>0)
        {
            FVector Dir;
            if(!Hunting)Dir=F.Nav.Connected(W.At)?F.Nav.Direction(W.At):FVector::ZeroVector;
            else if(Direct)Dir=(Goal-W.At).GetSafeNormal2D();
            else if(W.FollowFlow&&Quarry==W.Target)Dir=Hunt.Direction(W.At);
            else{Dir=FVector::ZeroVector;Repath=0;}
            FVector Step=Dir;
            for(int K=0;K<Pack.Num();++K)if(K!=I&&W.Run<=0)
            {
                const FVector Offset=W.At-Pack[K].At;
                const auto Distance=Offset.Size2D();
                if(Distance<114.)
                {
                    const auto Away=Distance>1.?Offset.GetSafeNormal2D():FVector(0,K>I?1.:-1.,0);
                    Step+=Away*(.69*(1.-Distance/114.));
                }
            }
            const double Travel=FMath::Min(Speed*Dt,Direct?FMath::Max(0.,D-105.):Speed*Dt);
            if(!MoonChase::Step(F,W.At,Step.GetSafeNormal2D()*Travel)&&
               !MoonChase::Step(F,W.At,Dir*Travel))
            {
                ++BlockedSteps;W.Run=0;
                // Don't flood the grid every frame in a narrow portal.
                Repath=FMath::Min(Repath,.076f);
            }
        }
        const FVector Head=W.At+FVector(0,0,78);
        const double Remain=FVector::Dist2D(W.At,Goal);
        const double Turn=FMath::FindDeltaAngleDegrees(double(W.Facing),(Goal-W.At).Rotation().Yaw);
        const bool Close=Hunting&&Remain<=MoonPack::Reach&&MoonChase::Lane(F,W.At,F.Bots[Index]);
        if(Close&&W.Charge<=0&&W.Bite<=0&&W.Anticipate>=.999f&&Dt>0&&(Remain<23.||FMath::Abs(Turn)<44.))
        {
            W.Bite=FMath::Max(.12f,S.Interval);
            W.Lunge=.24f;
            const bool Rush=W.Run>0,Follow=W.Target==Marked&&Kit.Follow>0;
            const bool Charged=Kit.Counter;
            W.Run=W.Anticipate=0;
            const auto Target=W.Target;
            if(Strike(F,Index,Wolf,S.Damage*Kit.Power(Rush,Follow)))
            {
                Kit.Contact(Rush,Follow);
                if(Rush){++RushHits;Marked=Target;}
                else if(Charged)++Counters;
                else if(Follow)++Pursuits;
                Moonwell::FX(F,Rush?6:Charged?4:2,Kit.Form,Face,Head);
                if(Kit.Form==MoonPack::Hound&&Kit.Gift==2&&Mana<MaxMana&&Scented.Num()<4&&!Scented.ContainsByPredicate([&](const TWeakObjectPtr<AActor>& A){return A.HasSameIndexAndSerialNumber(Target);}))
                {
                    Scented.Add(Target);++ManaBites;
                    Mana=FMath::Min(MaxMana,Mana+3.f);
                    Moonwell::FX(F,8,Kit.Form,Here,Head);
                }
                if(ArcFlight::Find(F,Target)==INDEX_NONE)Repath=0;
            }
        }
        const FVector Travel=W.At-Old;
        const float Motion=FMath::Min(1.f,float(Travel.Size2D())/FMath::Max(.01f,Dt*580.f));
        const double Desired=(Motion>.1f?Travel:Goal-W.At).Rotation().Yaw;
        W.Facing=FMath::FixedTurn(W.Facing,float(Desired),Dt*721.f);
        W.Stride+=float(Travel.Size2D())*.035f;
        W.Rig.Guard=Kit.Ready()?1.f:0.f;
        FVector Tail=W.At+FVector(0,0,70);
        const FRotator BodyRotation(0,W.Facing,0);
        if(!MoonVisual::Pose(F,W.Rig,Hunt,W.At,W.Facing,Motion,W.Stride,Dt,Face,Close,
            W.Anticipate,W.Lunge,Elapsed,I,Tail))
        {
            const double Reach=FMath::Sin(W.Lunge*13.09);
            const double Rise=Motion*3.*FMath::Abs(FMath::Sin(W.Stride))+Reach*7.+1.4*FMath::Sin(Elapsed*4.+I);
            const FVector Body=W.At+BodyRotation.RotateVector({Reach*18.,0,66.+Rise});
            ArcFlight::Place(W.Part[0],Body,BodyRotation);
            const FVector HeadPivot=Body+BodyRotation.RotateVector({41,0,12});
            const double Pitch=Close?FMath::Clamp((Face-HeadPivot).Rotation().Pitch,-24.,36.):0.;
            ArcFlight::Place(W.Part[1],HeadPivot,FRotator(Pitch-14*Reach+Motion*5*FMath::Cos(W.Stride),W.Facing,0));
            for (int K=0; K<4; ++K)
            {
                const bool Front=K<2;
                const double Phase=W.Stride+(K==0||K==3 ? 0. : 3.14159265359);
                const double Swing=24.*FMath::Sin(Phase)*Motion+Reach*(Front?19.:-15.);
                const double Lift=9.*Motion*FMath::Max(0.,FMath::Cos(Phase))+(Front?10.:0.)*Reach;
                FVector Pivot=Body+BodyRotation.RotateVector({Front?33.:-34.,K%2?14.:-14.,0});
                Pivot.Z=Highline::Floor(Hunt.Spans,Pivot)+ArcFlight::HipHeight(Swing,Front)+Lift;
                ArcFlight::Place(W.Part[K+2],Pivot,FRotator(Swing,W.Facing,0));
            }
            Tail=Body+BodyRotation.RotateVector({-46,0,7});
            ArcFlight::Place(W.Part[6],Tail,FRotator(12.-19.*Motion,W.Facing+22.*FMath::Sin(Elapsed*7.+I),0));
        }
        if (I==0) WolfAt=W.At;
        if (Motion>.3f && Vfx.FRand()<Dt*17.f)
            F.Particle(Tail,FVector(0,0,66)-BodyRotation.Vector()*77,FVector(21,3,3),.29f,true);
    }
}

void FArcCombat::Drop(AField& F,FVector Location,int School,int Grade)
{
    if (School<0 || School>=Schools || Location.ContainsNaN()) return;
    if (Tomes.Num()>=8)
    {
        ArcFlight::Release(Tomes[0].Book);
        ArcFlight::Release(Tomes[0].Rune);
        Tomes.RemoveAt(0);
    }
    FTome& Tome=Tomes.AddDefaulted_GetRef();
    Tome.School=School;
    Tome.Grade=FMath::Clamp(Grade,0,5);
    Tome.At=Location;
    FHitResult Floor;
    if (ArcFlight::Trace(F,Location+FVector(0,0,16),Location-FVector(0,0,700),Floor) && !Floor.bStartPenetrating)
        Tome.At=Floor.ImpactPoint;
    Tome.At.Z+=53;
    Tome.Book=ArcFlight::Part(F,TEXT("tome"),Tome.At);
    Tome.Rune=ArcFlight::Part(F,TEXT("tome_rune"),Tome.At+FVector(0,0,29));
    F.Flare(Tome.At,ArcFlight::Tint(School),180,.41f,2,1.7f);
    F.Burst(Tome.At,12,true);
}
void FArcCombat::Books(AField& F,float Dt)
{
    for (int I=Tomes.Num()-1; I>=0; --I)
    {
        FTome& Tome=Tomes[I];
        const float Before=Tome.Age;
        const float T=Tome.Age+=Dt;
        if (T>=4.f)
        {
            ArcFlight::Release(Tome.Book);
            ArcFlight::Release(Tome.Rune);
            Tomes.RemoveAtSwap(I);
            continue;
        }
        const FVector P=Tome.At+FVector(0,0,8.*FMath::Sin(3.7*T));
        const double Scale=(1.16+.079*Tome.Grade)*FMath::Min(1.,(4.-T)*4.);
        ArcFlight::Place(Tome.Book,P,FRotator(0,T*79.,0),Scale);
        ArcFlight::Place(Tome.Rune,P+FVector(0,0,Scale*(29.+5.*FMath::Sin(5.*T))),FRotator(0,-T*135.,0),Scale);
        if (int(Before*4)!=int(T*4)) F.Flare(P,ArcFlight::Tint(Tome.School)*.45f,93,.32f,1,1.42f);
    }
}

void FArcCombat::Tick(AField& F,float Dt)
{
    if (Dt<=0 || F.Menu || F.Dead || F.Clear || !F.P) return;
    Elapsed+=Dt;
    Mana=FMath::Min(MaxMana,Mana+Dt*10.f);
    for (float& Time:Cooldown) Time=FMath::Max(0.f,Time-Dt);
    for (int I=Delayed.Num()-1; I>=0; --I)
    {
        FAftershock& Hit=Delayed[I];
        const int32 Index=ArcFlight::Find(F,Hit.Target);
        if (Index==INDEX_NONE) { Delayed.RemoveAtSwap(I); continue; }
        Hit.Delay-=Dt;
        if (Hit.Delay>0) continue;
        Hit.Delay+=.38f;
        const FVector P=FluxWeakspot::Center(F.Bots[Index],104);
        F.Flare(P,ArcFlight::Tint(Hit.Spell->School),78,.18f,0,1.38f);
        Strike(F,Index,Hit.Spell,Hit.Amount,true);
        if (--Hit.Remaining<=0) Delayed.RemoveAtSwap(I);
    }
    Projectiles(F,Dt);
    Blizzard(F,Dt);
    Spirits(F,Dt);
    if(Tide)AdvanceWater(F,Dt);
    if(Moon)AdvanceMoon(F,Dt);
    if(Thorns)Grow(F,Dt);
    if(Sun)FocusLight(F,Dt);
    Canticle.Tick(F,Dt);
    for(int Slot=0;Slot<2;++Slot)Recasts[Slot].Tick(F,Slot,Dt);
    Verses.Tick(F,Dt);
    Evolution.Tick(F,Dt);
    Books(F,Dt);
    for(const auto& Trap: Balls)if(Trap.Snare){ArcShow.Snare(Trap.Point,Trap.Normal,Trap.Life);break;}
    ArcShow.Tick(F,Dt);
}

void FArcCombat::Reset(AField&)
{
    Verses.Release();
    for(auto& ActiveVerse:VersePayload)ActiveVerse.Reset();
    Evolution.Release();
    Canticle.Clear();
    for(auto& Follow:Recasts)Follow.Clear();
    EndGarden();
    EndCrown();
    EndPack();
    for (auto& B:Balls) { ArcFlight::Release(B.Core); ArcFlight::Release(B.Shell); }
    for (auto& S:Shards) ArcFlight::Release(S.Mesh);
    for (auto& M:IdleShards) ArcFlight::Release(M);
    for (auto& T:Tomes) { ArcFlight::Release(T.Book); ArcFlight::Release(T.Rune); }
    ArcShow.Reset();
    *this=FArcCombat{};
}


#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSpellContactTest,"Flux.Arcanum.SweptContact",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSpellContactTest::RunTest(const FString&)
{
    const FVector Dir=FVector::ForwardVector;
    const double Range=ArcFlight::Contact({100,0,0},Dir,39);
    TestEqual(TEXT("First contact precedes centre"),Range,61.);
    TestTrue(TEXT("First wall wins"),Range>60.);
    TestEqual(TEXT("Initial overlap"),ArcFlight::Contact({-5,0,0},Dir,25),0.);
    TestEqual(TEXT("Tangency"),ArcFlight::Contact({200,39,0},Dir,39),200.);
    TestTrue(TEXT("Miss above target"),ArcFlight::Contact({500,0,-46},Dir,45)<0.);
    TestTrue(TEXT("Do not reacquire passed targets"),ArcFlight::Contact({-100,0,0},Dir,39)<0.);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSpellRatesTest,"Flux.Arcanum.Accounting",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSpellRatesTest::RunTest(const FString&)
{
    TestEqual(TEXT("No overkill credit"),ArcFlight::ActualLoss(42,-150),42.f);
    TestEqual(TEXT("Boss gate credits only actual loss"),ArcFlight::ActualLoss(109,100),9.f);
    TestEqual(TEXT("Healing never becomes damage"),ArcFlight::ActualLoss(50,75),0.f);
    TestEqual(TEXT("Spell shields capped"),ArcFlight::ShieldGrant(91,25,200),100.f);
    TestEqual(TEXT("Stronger hero shield preserved"),ArcFlight::ShieldGrant(150,25,200),150.f);
    FArcCombat State;
    TestEqual(TEXT("Full initial mana"),State.Mana,State.MaxMana);
    TestEqual(TEXT("No lingering meshes"),State.ActiveTomes()+State.ActiveShards()+State.ActiveFireballs()+State.ActiveWolves(),0);
    return true;
}
#endif

