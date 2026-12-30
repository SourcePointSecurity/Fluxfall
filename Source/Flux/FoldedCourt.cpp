#include "FoldedCourt.h"
#include "CourtMotion.h"
#include "Field.h"
#include "AudioFX.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace FluxContact
{
bool Path(AField*,FVector,FVector);
bool GroundPath(AField*,FVector,FVector);
bool MeleePath(AField*,const FHostile&,FVector);
}

namespace FoldedCourt
{
namespace Hall
{
bool Ordinary(const AField& F)
{
    if(!F.P||F.P->Wave<6||!F.Ready||F.Menu||F.Dead||F.Clear||F.HP<=0||F.Wait>0||
        !F.BossPending||F.Practice||F.Proof.Active||F.HasBoss||F.Story||F.Vigil.Active||
        F.Dungeon.Active()||F.Aviary.Active()||F.Summit.Active()||F.Lantern.Active()||
        F.Estuary.Active()||F.Opera.Active()||F.Redoubt.Active()||F.Passage.Active())return false;
    if(!F.P->JourneyId)return true;
    return F.P->JourneyId==1&&F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave&&Driftbound::Signed(*F.P);
}

bool Suspended(const AField& F)
{
    return F.Pursuers.Active()||F.Pursuers.Warning()||F.Age<F.Convoy.QuietUntil||
        F.Foundry.Heat.Work()||F.Rescue.Run.Escort()||F.Skiff.IsRunning();
}

FHostile* Unit(AField& F,TWeakObjectPtr<AActor> Id)
{
    AActor* Actor=Id.Get();
    return Actor?F.Bots.FindByPredicate([Actor](const FHostile& B){return B.Actor==Actor&&B.HP>0;}):nullptr;
}

bool Partner(AField& F,const FHostile& B,const FHostile& C)
{
    if(!IsValid(C.Actor)||C.HP<=0||C.Boss()||C.Court.Kind||C.Patrol.Kind||C.Caravan.Kind||
       !C.Pack.Natural||C.Variant||C.Cloaked||C.Type==17||C.Chorus||Wildhunt::New(C.Type)||
       C.Disrupt>0||C.VaultGuard>=0||C.Captain>=0||C.Guard>0||F.Squad.Panel.Ward.Get()==C.Actor||
       (C.Court.GuardedBy.IsValid()&&C.Court.GuardedBy.Get()!=B.Actor))return false;
    return FVector::DistSquared(B.At(111),C.At(108))<=Supply*Supply&&
        FluxContact::Path(&F,Tip(B),C.At(108))&&FluxContact::Path(&F,B.At(111),Tip(B));
}
void Unlink(AField& F,FHostile& B)
{
    auto& U=B.Court;
    if(auto* Ally=Unit(F,U.Patient))
        if(Ally->Court.GuardedBy.Get()==B.Actor)Ally->Court.GuardedBy.Reset();
    U.Patient.Reset();U.Ward=0;U.Linked=false;
}
void Lower(FHostile& B)
{
    B.Court.Casting=false;B.Court.Tell=0;B.Wind=0;
    if(auto* M=B.Court.Tape.Get())M->SetVisibility(false);
}
void Withdraw(AField& F,FHostile& B)
{
    Lower(B);Unlink(F,B);
    B.Attack=FMath::Max(B.Attack,.78f);B.Readiness=0;
}
void Tether(AField& F,FHostile& B,FHostile& C,bool Bright)
{
    const auto At=C.At(108),Port=Tip(B);
    F.TraceLight(Port,At,0,Bright?2.4f:1.6f,.145f);
    const FVector R=FVector::CrossProduct(FVector::UpVector,(F.GetActorLocation()-At).GetSafeNormal2D());
    for(double S:{-1.,1.})
    {
        FVector Root=At+R*(S*49.);
        F.TraceLight(Root-FVector(0,0,24),Root+FVector(0,0,24),0,4,.15f);
    }
}
void Pulse(AField& F,FHostile& B)
{
    const auto& U=B.Court;
    const auto End=U.Origin+FVector(0,0,22);
    for(int J=0;J<(U.Kind==Veilmoth?2:1);++J)
    {
        const auto A=Tip(B,J);
        const auto C=U.Kind==Quillwright?B.Lock:U.Kind==Gongkeeper?End:End+FVector(-U.Axis.Y,U.Axis.X,0)*(J?Gap:-Gap);
        if(FluxContact::Path(&F,B.At(115),A)&&FluxContact::Path(&F,A,C))F.TraceLight(A,C,U.Kind==Veilmoth?3:0,1.75f,.10f);
    }
}
}

bool Recruit(AField& F,FHostile& B,int32 Override)
{
    if(Override>=0||!B.Pack.Natural||B.Variant||B.Boss()||B.Caravan.Kind||B.Patrol.Kind||
       B.Captain>=0||B.VaultGuard>=0||B.Chorus||!Hall::Ordinary(F)||Hall::Suspended(F)||
       FParse::Param(FCommandLine::Get(),TEXT("ClassicCourt")))return false;
    int Count=0,Mask=0;
    for(const auto& C:F.Bots)if(C.Court.Kind)
    {
        Mask|=1<<C.Court.Kind;
        if(++Count>=2)return false;
    }
    const int32 W=F.P->Wave,Quota=FOpeningRanks::Regulars(W);
    const int K=F.CourtSeats.Pick(uint32(F.P->CampaignSeed),F.P->JourneyId,W,Quota,F.Left,B.Type,Mask);
    if(!Valid(K))return false;
    B.Court.Kind=K;
    const float Previous=B.Scale;
    B.Scale=K==Veilmoth?.88f:FMath::Min(B.Scale,1.08f);
    if(!Bind(F,B))
    {
        B.Court={};B.Scale=Previous;
        return false;
    }
    F.CourtSeats.Commit(K,Quota-F.Left);
    B.HP=B.Max*=K==Gongkeeper?1.19f:1.12f;
    B.Attack=FMath::Max(B.Attack,1.16f);
    return true;
}

bool MayTell(const AField& F,const FHostile& B)
{
    return ClearWind(F.Age,F.Convoy.QuietUntil,F.Bind,F.SinceHit,B.Disrupt)&&
           !Hall::Suspended(F)&&F.Zones.IsEmpty()&&B.Court.Ward<=0&&!B.Court.Casting;
}

void Start(AField& F,FHostile& B)
{
    auto& U=B.Court;
    Hall::Unlink(F,B);
    U.Casting=true;U.Trace=U.Strike=U.Broken=0;
    B.Wind=B.WindMax=FMath::Max(B.WindMax,Wind(U.Kind));
    const auto Here=F.GetActorLocation();
    B.Lock=Here;
    U.Origin=F.Nav.OnFloor(U.Kind==Riftclaw?B.Pos:Here);
    U.Axis=(Here-B.Pos).GetSafeNormal2D();
    if(U.Axis.IsNearlyZero())U.Axis=FRotator(0,B.Turn,0).Vector();

    if(U.Kind==Gongkeeper&&(B.Pattern%2)==0)
    {
        double Best=Supply*Supply+1.;
        for(const auto& C:F.Bots)
        {
            const double D=FVector::DistSquared(B.At(111),C.At(108));
            if(D<Best&&Hall::Partner(F,B,C)){Best=D;U.Patient=C.Actor;U.Linked=true;}
        }
    }
    if(U.Kind==Quillwright)
    {
        auto Lead=F.GetVelocity().GetClampedToMaxSize2D(640)*.31;Lead.Z=0;
        auto Next=Here+Lead;
        Next.Z+=F.Nav.OnFloor(Next).Z-U.Origin.Z;
        if(FMath::Abs(Next.Z-Here.Z)<116.&&FluxContact::Path(&F,B.At(125),Next))B.Lock=Next;
    }
    else if(!U.Linked&&!Paint(F,B))
    {
        Hall::Withdraw(F,B);B.Lane=-B.Lane;B.EvadeTime=.47f;
        return;
    }
    FluxWorldSound(F.GetWorld(),WindCue(U.Kind),B.At(123),.49f,3500);
}

void Cue(AField& F,FHostile& B,float Before)
{
    auto& U=B.Court;
    if(!U.Casting)return;
    U.Tell=1-CourtMotion::Sat(B.Wind/B.WindMax);
    if(U.Linked||U.Kind==Riftclaw)return;
    const float Start=1-Before/B.WindMax;
    for(float Mark:{.29f,.62f,.85f})
        if(Start<Mark&&U.Tell>=Mark){Hall::Pulse(F,B);break;}
}

void Step(AField& F,FHostile& B,float Dt)
{
    auto& U=B.Court;
    U.Strike=CourtMotion::Sat(U.Strike-Dt/CourtMotion::ReleaseTime);
    U.Broken=CourtMotion::Sat(U.Broken-Dt/CourtMotion::BrokenTime);
    if(!U.Casting&&U.Ward<=0)return;
    // Stuns, silence and knockbacks can arrive after this unit's own tick.
    if(B.Stun>0||B.Disrupt>0||(U.Casting&&(B.Wind<=0||F.Bind>0))||Hall::Suspended(F))
    {
        Hall::Withdraw(F,B);
        return;
    }
    if(!U.Linked)return;
    auto* Ally=Hall::Unit(F,U.Patient);
    if(!Ally||!Hall::Partner(F,B,*Ally))
    {
        Hall::Withdraw(F,B);
        return;
    }
    if(U.Ward>0)
    {
        U.Ward-=Dt;
        if(U.Ward<=0){Hall::Unlink(F,B);return;}
    }
    U.Trace-=Dt;
    if(U.Trace<=0)
    {
        U.Trace=.14f;
        Hall::Tether(F,B,*Ally,U.Ward>0);
    }
}

bool Cut(AField& F,FHostile& B,int32 Slot)
{
    auto& U=B.Court;
    if(!CanMask(Slot,U.Casting&&B.Wind>0,B.HP>0&&F.HP>0&&!F.Dead&&!F.Clear,B.Stun>0||B.Disrupt>0))return false;
    Hall::Withdraw(F,B);
    ++U.Breaks;U.Broken=1;
    B.Stun=CourtMotion::BrokenTime;
    B.Attack=FMath::Max(B.Attack,B.Stun+.64f);
    FluxWorldSound(F.GetWorld(),914,Face(B),.57f,3400);
    if(F.OutputCab.Applied.Flash>=50&&F.Tune[6]>=.5f)F.Burst(Face(B),4,true);
    return true;
}

float Ward(AField& F,FHostile& B,float Power,bool Crit)
{
    if(Power<=0)return Power;
    auto* Owner=Hall::Unit(F,B.Court.GuardedBy);
    B.Court.GuardedBy.Reset();
    if(!Owner||Owner->Court.Patient.Get()!=B.Actor)return Power;
    const bool OK=Owner->Court.Kind==Gongkeeper&&Owner->Court.Ward>0&&Owner->Stun<=0&&Owner->Disrupt<=0&&
        !Hall::Suspended(F)&&Hall::Partner(F,*Owner,B);
    Hall::Unlink(F,*Owner);
    if(!OK)return Power;
    FluxWorldSound(F.GetWorld(),915,B.At(108),.43f,3250);
    return Screen(Power,B.Max,Crit);
}

void Down(AField& F,FHostile& B)
{
    Hall::Lower(B);
    Hall::Unlink(F,B);
}

void Attack(AField& F,FHostile& B)
{
    auto& U=B.Court;
    if(!U.Casting)return;
    const int K=U.Kind;
    const bool Mark=U.Tape.IsValid()&&U.Tape->IsVisible();
    Hall::Lower(B);
    B.Attack=Recovery(K);
    const auto Here=F.GetActorLocation();
    if(F.Dead||F.Clear||F.HP<=0||B.HP<=0||B.Stun>0||B.Disrupt>0||F.Bind>0||Hall::Suspended(F)||
       !FluxContact::Path(&F,B.At(115),Here))
    {
        Hall::Unlink(F,B);
        return;
    }
    const auto Relative=Here-U.Origin;
    const FVector Right(-U.Axis.Y,U.Axis.X,0);
    const float X=float(Relative|U.Axis),Y=float(Relative|Right);
    const auto Feet=F.Nav.OnFloor(Here);
    bool Harm=false;
    if(K==Quillwright)
    {
        const auto From=Tip(B);
        if(!FluxContact::Path(&F,B.At(127),From)||!FluxContact::Path(&F,From,B.Lock)||
           FVector::DistSquared(From,B.Lock)<100.*100.)return;
        F.Bolt(From,B.Lock,1630.f,Force(K));
    }
    else if(K==Gongkeeper&&U.Linked)
    {
        auto* Ally=Hall::Unit(F,U.Patient);
        if(!Ally||!Hall::Partner(F,B,*Ally)){Hall::Unlink(F,B);return;}
        U.Ward=WardTime;Ally->Court.GuardedBy=B.Actor;
        Hall::Tether(F,B,*Ally,true);
    }
    else if(!Mark)return;
    else if(K==Riftclaw)
    {
        if(FVector::DistSquared(B.Pos,U.Origin)>55.*55.)return;
        Harm=Wedge(X,Y,float(Here.Z-B.At(100).Z))&&FluxContact::MeleePath(&F,B,Here)&&FluxContact::GroundPath(&F,B.Pos,Feet);
        if(F.OutputCab.Applied.Flash>0)
            for(int Side=0;Side<2;++Side)
            {
                const auto A=Tip(B,Side);
                const auto D=B.At(102)+U.Axis*154+Right*(Side?-25.:25.);
                if(FluxContact::Path(&F,A,D))F.TraceLight(A,D,2,4,.095f);
            }
    }
    else
    {
        const bool Planted=Here.Z-Feet.Z<159.&&FMath::Abs(Feet.Z-U.Origin.Z)<232.;
        Harm=Planted&&(K==Veilmoth?InLanes(X,Y):Relative.SizeSquared2D()<=Pulse*Pulse)&&
             FluxContact::GroundPath(&F,U.Origin,Feet);
        if(K==Veilmoth)
        {
            // The two emitters can straddle thin cover. Only the side feeding
            // this strip may energize it, even with line of sight to the body.
            bool Fed=false;
            for(int J=0;J<2;++J)
            {
                const auto Anchor=F.Nav.OnFloor(U.Origin+Right*(J?Gap:-Gap));
                const auto P=Anchor+FVector(0,0,27);
                const auto Muzzle=Tip(B,J);
                if(!FluxContact::Path(&F,B.At(115),Muzzle)||!FluxContact::Path(&F,Muzzle,P))continue;
                F.Pyro.Arc(F,Muzzle,P,.91f,true);
                if(Harm&&J==(Y>0?1:0)&&FluxContact::GroundPath(&F,Anchor,Feet))Fed=true;
            }
            Harm=Harm&&Fed;
        }
        else
        {
            const auto Port=Tip(B),Hit=U.Origin+FVector(0,0,31);
            if(!FluxContact::Path(&F,B.At(115),Port)||!FluxContact::Path(&F,Port,Hit))return;
            if(F.OutputCab.Applied.Flash>0)F.Burst(Hit,6);
        }
    }
    U.Strike=1;B.Strike=.39f;++B.Pattern;
    FluxWorldSound(F.GetWorld(),WindCue(K)+1,B.At(119),.53f,3600);
    if(Harm)F.TakeHit(Force(K),false,{ImpactCue::EKind::Pattern,B.Pos-Here});
}

const TCHAR* Name(int32 K)
{
    static constexpr const TCHAR* Names[]={TEXT(""),TEXT("RIFTCLAW"),TEXT("QUILLWRIGHT"),TEXT("VEILMOTH"),TEXT("GONGKEEPER")};
    return Names[Valid(K)?K:0];
}

const TCHAR* Signal(const FHostile& B)
{
    const auto& U=B.Court;
    if(U.Broken>0)return TEXT("MASK BROKEN");
    if(U.Ward>0)return TEXT("WARD   /   ONE HIT");
    if(U.Kind==Riftclaw)return TEXT("STEP OUT");
    if(U.Kind==Quillwright)return TEXT("SIDESTEP");
    if(U.Kind==Veilmoth)return TEXT("HOLD CENTER");
    return U.Linked?TEXT("STOP WARD"):TEXT("LEAVE RING");
}
}
