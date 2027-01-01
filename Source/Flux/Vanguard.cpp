#include "Vanguard.h"
#include "AetherGuard.h"
#include "Field.h"
#include "PatrolFX.h"
#include "VanguardVisual.h"
#include "Engine/World.h"

void AetherSignal(AField&,FHostile&,int32);

namespace Vanguard
{
namespace Detail
{
static FVector Up(double Z){return FVector(0,0,Z);}
static bool Clear(const AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
// Use one swept box, including the entire front width. Centre + both sides
// must stay on the same deck. Reject ramps, partial bridges and low ceilings.
static bool Lane(const AField& F,FVector A,FVector B,double Half,double Top,bool Walk)
{
    const double D=FVector::Dist2D(A,B);
    if(D<1.||D>2450.||FMath::Abs(B.Z-A.Z)>2.)return false;
    const FVector Offset=Up((Top+5.)*.5);
    const FQuat Rot=(B-A).GetSafeNormal2D().Rotation().Quaternion();
    if(F.GetWorld()->SweepTestByChannel(A+Offset,B+Offset,Rot,ECC_Visibility,
        FCollisionShape::MakeBox(FVector(3.,Half,(Top-5.)*.5)),FCollisionQueryParams(NAME_None,false,&F)))return false;
    const int N=FMath::CeilToInt(D/32.);
    const FVector Edge=Rot.GetRightVector()*Half;
    for(int I=0;I<=N;++I)
    {
        const FVector P=FMath::Lerp(A,B,double(I)/N);
        if(Walk&&!F.Nav.Walkable(P))return false;
        for(double K:{-1.,0.,1.})
            if(FMath::Abs(F.Nav.OnFloor(P+Edge*K).Z-A.Z)>2.)return false;
    }
    return !Walk||FBreadcrumbPath::Straight(F.Nav,A,B);
}
static bool Warden(const AField& F)
{
    for(const auto& E:F.Bots)if(E.Boss()&&E.HP>0)return true;
    return false;
}
static void Cue(AField& F,FHostile& B,int Event,float T)
{
    auto& U=B.Patrol;
    if(U.Rank&&(Event==1||Event==3))AetherSignal(F,B,Event);
    const float Alpha=U.Bolts?-FMath::Max(.001f,T):T;
    if(!U.Bolts&&(Event==1||Event==2)&&(U.Kind==Kilnback||U.Kind==Zenith))
        PatrolFX::Cue(F,U.Kind,Event,U.Left,U.Right,Alpha,U.HalfWidth,U.Rank);
    else PatrolFX::Cue(F,U.Kind,Event,U.Left,U.Right,Alpha,0.f,U.Rank);
}
static void Finish(AField& F,FHostile& B,bool Broken=false,bool Announce=true)
{
    auto& U=B.Patrol;
    if(!U.Telling&&U.Life<=0&&U.Run<=0)return;
    B.Wind=B.Readiness=0;
    U.Telling=false;U.Life=U.Run=0;
    U.Patient.Reset();U.Mending=U.Bolts=false;
    if(Broken)
    {
        ++U.Breaks;
        U.Broken=1.4f;
        if(U.Rank)AetherSignal(F,B,6);
        B.Stun=FMath::Max(B.Stun,U.Rank?1.08f:.75f);
        B.Attack=FMath::Max(B.Attack,U.Rank?2.56f:2.14f);
        PatrolFX::Cue(F,U.Kind,6,B.At(164),B.At(105),1.f,0.f,U.Rank);
    }
    else
    {
        B.Attack=FMath::Max(B.Attack,ResetTime(U.Kind));
        if(Announce)PatrolFX::Cue(F,U.Kind,5,B.At(105),F.GetActorLocation(),1.f);
    }
}
static FHostile* FindPatient(AField& F,FHostile& B,bool Select)
{
    if(!Clear(F,B.At(122),VanguardVisual::Muzzle(B)))return nullptr;
    FHostile* Best=nullptr;
    float Ratio=Select?.82f:1.f;
    for(auto& Other:F.Bots)
    {
        if(&B==&Other||Other.Boss()||Other.Patrol.Kind||Other.Type==10||Other.Cloaked||
           Other.HP<=0||Other.Max<=0||!IsValid(Other.Actor)||Other.Actor->IsHidden()||
           (!Select&&B.Patrol.Patient.Get()!=Other.Actor))continue;
        if(Other.HP>=Other.Max*Ratio||FVector::DistSquared(B.At(122),Other.At(105))>1150.*1150.)continue;
        if(!Clear(F,VanguardVisual::Muzzle(B),Other.At(105)))continue;
        Best=&Other;Ratio=Other.HP/Other.Max;
    }
    return Best;
}
static void Aim(AField& F,FHostile& B)
{
    auto& U=B.Patrol;
    U.Mending=U.Bolts=false;U.HalfWidth=0;
    U.Patient.Reset();
    U.From=B.Pos;
    U.To=F.Nav.OnFloor(B.Lock);
    const FVector Axis=(U.To-U.From).GetSafeNormal2D();
    const double D=FVector::Dist2D(U.From,U.To);
    if(U.Kind==Haven&&!U.Heals)
    {
        if(FHostile* Patient=FindPatient(F,B,true))
        {
            U.Patient=Patient->Actor;U.Mending=true;
            U.Left=VanguardVisual::Muzzle(B);U.Right=Patient->At(105);
            return;
        }
    }
    else if(D>385.&&D<=1900.&&FMath::Abs(U.To.Z-U.From.Z)<2.&&
        FMath::Abs(B.Lock.Z-U.To.Z-98.)<129.)
    {
        if(U.Kind==Loom&&Lane(F,U.From,U.To,8.,90.,false))
        {
            // Lay the fence between the player and the weaver. A player who
            // holds position has time to choose either flank.
            U.To-=Axis*126.;
            const FVector Side=FVector::CrossProduct(FVector::UpVector,Axis);
            for(double W:{U.Rank?AetherGuard::Reach:GateWidth,264.,145.})
            {
                const FVector E=Side*W;
                if(!Lane(F,U.To-E,U.To+E,33.,72.,false)||!Clear(F,U.To-E+Up(31),U.To+E+Up(31)))continue;
                U.Left=U.To-E+Up(31);U.Right=U.To+E+Up(31);return;
            }
        }
        else if(U.Kind==Kilnback)
        {
            U.From+=Axis*56.;
            const auto Past=U.To+Axis*244.;
            for(double Width:{U.Rank?AetherGuard::Breaker:WaveWidth,140.,89.})
            {
                const auto End=Lane(F,U.From,Past,Width,80.,false)?Past:U.To;
                if((End-U.To).SizeSquared()<1.&&!Lane(F,U.From,U.To,Width,80.,false))continue;
                U.Left=U.From+Up(14);U.Right=End+Up(14);
                if(!Clear(F,U.Left,U.Right))continue;
                U.To=End;U.HalfWidth=float(Width);
                return;
            }
        }
        else if(U.Kind==Zenith&&D<=(U.Rank?AetherGuard::Range:1520.)&&Lane(F,U.From,U.To,75.,282.,true))
        {
            U.HalfWidth=74.f;
            U.Left=U.From+Up(14);U.Right=U.To+Up(14);return;
        }
    }
    U.Bolts=true;U.Left=VanguardVisual::Muzzle(B);U.Right=B.Lock;
}
}

bool Attach(AField& F,FHostile& B,int Override)
{
    int K=0;
#if !UE_BUILD_SHIPPING
    if(F.TrialMode&&F.Test&&Override>=101&&Override<=104)K=Override-100;
#endif
    if(!K)
    {
        if(Override>=0||F.VanguardSpent||F.HasBoss||F.Proof.Active||F.Practice||
           F.P->Wave<6||F.Left!=Slot(F.P->Wave)||F.Foundry.Heat.Work()||
           Wildhunt::New(B.Type)||FParse::Param(FCommandLine::Get(),TEXT("ClassicPatrol")))return false;
        K=Appointment(uint32(F.Seed),F.P->Wave,F.P->SkyvaultWave!=F.P->Wave,F.P->CisternWave!=F.P->Wave,F.P->CanopyWave!=F.P->Wave,F.P->ZephyrWave!=F.P->Wave,F.P->CausewayWave!=F.P->Wave,F.P->RainfrontWave==F.P->Wave,F.P->BreakshoreWave==F.P->Wave);
        if(!K||FVector::DistSquared2D(B.Pos,F.GetActorLocation())<1325.*1325.)return false;
        F.VanguardSpent=true;
    }
    const int Type=B.Type;
    const float Scale=B.Scale,Lift=B.Lift;
    B.Patrol.Kind=K;
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicLieutenants"));
    B.Patrol.Rank=AetherGuard::Rank(F.P->JourneyId,F.P->Wave,K,Classic);
    B.Type=Host(K);B.Scale=1;B.Lift=K==Zenith?76:0;
    B.Actor->SetActorScale3D(FVector(1));
    // A failed commission falls through to the existing guild body and stats.
    bool Bound=VanguardVisual::Bind(F,B);
    if(!Bound&&B.Patrol.Rank)
    {
        B.Patrol.Rank=0;
        Bound=VanguardVisual::Bind(F,B);
    }
    if(!Bound)
    {
        B.Patrol=FUnit{};B.PatrolRig.Reset();
        B.Type=Type;B.Scale=Scale;B.Lift=Lift;
        B.Actor->SetActorScale3D(FVector(Scale));
        B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,180,0));return false;
    }
    B.Variant=0;
    B.HP=B.Max=Health(K)*AetherGuard::Power(B.Patrol.Rank)*(1+.088f*(F.P->Wave-1)+.055f*FMath::Max(0,F.P->Wave-15));
    B.Attack=FMath::Max(B.Attack,1.25f);
    B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
    VanguardVisual::Pose(F,B,0,0);
    PatrolFX::Cue(F,K,0,B.Pos,B.At(164),0);
    return true;
}

void Hurt(AField& F,FHostile& B,bool Crit)
{
    if(Crit&&B.PatrolRig.IsValid()&&B.PatrolRig->Witness)
        B.PatrolRig->Precision.Touch(F.Clock);
    if(B.Patrol.Telling&&(Crit||B.Stun>0||B.Disrupt>0))Detail::Finish(F,B,true);
}

void Down(AField& F,FHostile& B)
{
    Detail::Finish(F,B);
}

bool Permit(const AField& F,const FHostile& B)
{
    if(!B.Patrol.Kind)return true;
    if(F.Squad.Orb.Active()||F.Bind>0||F.SinceHit<.45f||F.Zones.Num()||B.Disrupt>0)return false;
    for(const auto& E:F.Bots)
    {
        if(E.Boss()||E.Dash>0||E.Patrol.Life>0||E.Patrol.Telling)return false;
        if(E.Wind>0&&(Wildhunt::New(E.Type)||E.Type==8||E.Type==18))return false;
    }
    return true;
}

void Begin(AField& F,FHostile& B)
{
    auto& U=B.Patrol;
    B.Wind=B.WindMax=U.Rank?AetherGuard::Prepare(U.Rank):Tell(U.Kind);
    B.Lock=F.GetActorLocation();
    U.Telling=true;
    U.Previous=B.Lock;
    Detail::Aim(F,B);
    Detail::Cue(F,B,1,0);
}

void Pre(AField& F,FHostile& B,float Dt)
{
    auto& U=B.Patrol;
    U.Broken=FMath::Max(0.f,U.Broken-Dt);
    if(U.Telling||U.Life>0)
    {
        if(B.Stun>0||B.Disrupt>0||(U.Telling&&B.Wind<=0))
            Detail::Finish(F,B,U.Telling);
        else if(Detail::Warden(F)||
                (U.Telling&&U.Kind==Zenith&&!U.Bolts&&FVector::DistSquared2D(B.Pos,U.From)>24.*24.))
            Detail::Finish(F,B);
    }
}

namespace Detail
{
static bool Safe(AField& F,FHostile& B)
{
    auto& U=B.Patrol;
    if(!Clear(F,B.At(122),B.Lock)||!Clear(F,B.At(122),F.GetActorLocation()))return false;
    if(U.Bolts)return Clear(F,B.At(122),VanguardVisual::Muzzle(B))&&Clear(F,VanguardVisual::Muzzle(B),U.Right);
    if(U.Kind==Loom)return Lane(F,U.From,U.To,8.,90.,false)&&Lane(F,U.Left-Up(31),U.Right-Up(31),33.,72.,false);
    if(U.Kind==Kilnback)return Lane(F,U.From,U.To,U.HalfWidth,80.,false);
    if(U.Kind==Zenith)return Lane(F,U.From,U.To,75.,282.,true);
    return U.Mending&&FindPatient(F,B,false)!=nullptr;
}
static void Fire(AField& F,FHostile& B)
{
    auto& U=B.Patrol;
    if(!F.Doorways.Release(F,B)||!Safe(F,B))
    {
        ++U.Fizzles;Finish(F,B);return;
    }
    ++U.Casts;
    ++B.Pattern;
    B.Strike=.42f;
    U.Previous=F.GetActorLocation();
    Cue(F,B,3,1);
    if(U.Bolts)
    {
        const auto M=VanguardVisual::Muzzle(B);
        for(double Angle:{0.,B.Pattern%2?6.:-6.})
            F.Bolt(M,M+(B.Lock-M).RotateAngleAxis(Angle,FVector::UpVector),870,7);
        Finish(F,B,false,false);return;
    }
    if(U.Mending)
    {
        if(auto* W=FindPatient(F,B,false))
        {
            ++U.Heals;
            W->HP=FMath::Min(W->Max,W->HP+.26f*W->Max);
        }
        Finish(F,B,false,false);return;
    }
    U.Telling=false;
    const float Duration=U.Rank?AetherGuard::Fence:Span;
    const float Advance=U.Rank?AetherGuard::Shock:Speed;
    const float Flight=U.Rank?AetherGuard::Swoop:Dive;
    U.Life=U.MaxLife=U.Kind==Loom?Duration:U.Kind==Kilnback?float(FVector::Dist2D(U.From,U.To)/Advance):Flight;
    if(U.Kind==Zenith)U.Run=Flight;
}
// Test the moving player against the moving front, using the same time of
// intersection for all three axes. A camera warp cannot sweep the district.
static bool Hit(AField& F,FHostile& B,FVector A,FVector Z,FVector Axis,double Depth,double Half,double Height)
{
    auto& U=B.Patrol;
    const FVector Here=F.GetActorLocation(),Side=FVector::CrossProduct(FVector::UpVector,Axis);
    const FVector Prior=(Here-U.Previous).SizeSquared()>340.*340.?Here:U.Previous;
    U.Previous=Here;
    double T=0;
    if(!Touch((Prior-A)|Axis,(Prior-A)|Side,Prior.Z-A.Z,
              (Here-Z)|Axis,(Here-Z)|Side,Here.Z-Z.Z,Depth,Half,Height,T))return false;
    const FVector Center=FMath::Lerp(A,Z,T);
    const FVector Impact=FMath::Lerp(Prior,Here,T);
    if(FMath::Abs(F.Nav.OnFloor(Impact).Z-Center.Z)>2.||!Clear(F,Center+Up(36),Impact)||
       !Clear(F,Impact,Here))return false;
    const bool CanHit=!F.Dead&&!F.Clear&&F.Wait<=0&&F.Evade<=0&&F.SinceHit>=.26f;
    if(CanHit)
    {
        ++U.Hits;
        PatrolFX::Cue(F,U.Kind,7,Center+Up(48),Here,1);
        F.TakeHit(U.Kind==Loom?9.f:U.Kind==Kilnback?13.f:12.f,false,{ImpactCue::EKind::Pattern,A-Z});
    }
    return true;
}
}

void Step(AField& F,FHostile& B,float Dt)
{
    using namespace Detail;
    auto& U=B.Patrol;
    if(Dt<=0)return;
    if(U.Telling)
    {
        if(U.Mending)
        {
            const auto* Patient=FindPatient(F,B,false);
            if(!Patient){++U.Fizzles;Finish(F,B);return;}
            U.Left=VanguardVisual::Muzzle(B);U.Right=Patient->At(105);
        }
        if(U.Bolts)U.Left=VanguardVisual::Muzzle(B);
        B.Wind=FMath::Max(0.f,B.Wind-Dt);
        if(B.Wind>0)Cue(F,B,2,1.f-B.Wind/B.WindMax);
        else Fire(F,B);
        return;
    }
    if(U.Life<=0)return;
    const float After=FMath::Max(0.f,U.Life-Dt);
    const float Before=1.f-U.Life/U.MaxLife,Now=1.f-After/U.MaxLife;
    const auto Axis=(U.To-U.From).GetSafeNormal2D();
    bool Spent=false;
    const int Contacts=U.Hits;
    if(U.Kind==Loom)
    {
        if(!Clear(F,U.Left,U.Right)){Finish(F,B);return;}
        Spent=Hit(F,B,U.To,U.To,Axis,34.,.5*FVector::Dist2D(U.Left,U.Right)+15.,148.);
    }
    else if(U.Kind==Kilnback)
    {
        const FVector Prev=FMath::Lerp(U.From,U.To,Before),Next=FMath::Lerp(U.From,U.To,Now);
        if(FVector::DistSquared2D(Prev,Next)>1.&&!Lane(F,Prev,Next,U.HalfWidth,80.,false))
        {Finish(F,B);return;}
        const FVector Offset=FVector::CrossProduct(FVector::UpVector,Axis)*U.HalfWidth;
        U.Left=Next+Offset+Up(14);U.Right=Next-Offset+Up(14);
        if(!Clear(F,U.Left,U.Right)){Finish(F,B);return;}
        Spent=Hit(F,B,Prev,Next,Axis,46.,U.HalfWidth,157.);
    }
    else
    {
        const FVector Prev=B.Pos,Next=FMath::Lerp(U.From,U.To,Travel(Now));
        if(FVector::DistSquared2D(Prev,Next)>1.&&!Lane(F,Prev,Next,75.,282.,true))
        {Finish(F,B);return;}
        B.Pos=Next;U.Run=After;
        B.Lift=76.f*(1.f-Now)*(1.f-Now);
        U.Left=B.At(92);U.Right=U.To+Up(14);
        Spent=Hit(F,B,Prev,Next,Axis,74.,74.,194.);
    }
    if(Spent||After<=0){Finish(F,B,false,Contacts==U.Hits);return;}
    U.Life=After;
    Cue(F,B,4,Now);
}

void Animate(AField& F,FHostile& B,float Dt,float StrideSpeed)
{
    auto& U=B.Patrol;
    if(U.Life<=0&&(!U.Telling||B.Wind>.46f))
    {
        const auto Aim=U.Telling?(U.Mending?U.Right:B.Lock):F.GetActorLocation();
        B.Turn=FMath::FixedTurn(B.Turn,float((Aim-B.Pos).Rotation().Yaw),Dt*345.f);
    }
    if(U.Kind==Zenith&&U.Run<=0)
    {
        const float Lift=B.Stun>0?4.f:76.f+6.f*FMath::Sin(B.Phase+F.Age*3.f);
        B.Lift=FMath::FInterpTo(B.Lift,Lift,Dt,6.f);
    }
    VanguardVisual::Pose(F,B,Dt,StrideSpeed);
}
}
