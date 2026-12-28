#include "Breakaway.h"
#include "Field.h"
#include "Tactics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FluxContact
{
bool Path(AField* Field,FVector From,FVector To);
bool ClearStep(const FFluxNav& Nav,FVector From,FVector Delta);
}

namespace Breakaway
{
namespace Detail
{
bool Ordinary(const AField& F)
{
    if(!F.P||F.P->Wave<8||!F.Ready||F.Menu||F.Dead||F.Clear||F.HP<=0||F.Wait>0||
       !F.BossPending||F.Practice||F.Proof.Active||F.HasBoss||F.Story||F.Vigil.Active||
       F.Dungeon.Active()||F.Aviary.Active()||F.Summit.Active()||F.Lantern.Active()||
       F.Estuary.Active()||F.Opera.Active()||F.Redoubt.Active()||F.Passage.Active())return false;
    switch(F.P->JourneyId)
    {
        case 0:return true;
        case 1:return F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave&&Driftbound::Signed(*F.P);
        case 2:return F.Swarm.Active(F)&&F.Swarm.District==F.P->Wave&&F.Swarm.Clock.Surge<2&&!F.Swarm.Clock.Rest;
        default:return false;
    }
}
bool Free(const AField& F)
{
    if(F.Pursuers.Warning()||F.Pursuers.Active()||F.Foundry.Heat.Work()||F.Skiff.IsRunning()||
       F.Rescue.Run.Escort()||F.Orders.State.Phase!=FieldOrders::EPhase::Rest||
       F.Squad.Orb.Active()||F.Squad.Panel.Active()||F.Bind>0||F.Bots.Num()>18)return false;
    for(const auto& B:F.Bots)
        if(B.Boss()||B.Court.Casting||B.Caravan.Kind||B.Patrol.Kind||B.Captain>=0||B.VaultGuard>=0||B.Chorus)return false;
    return true;
}
FHostile* Lookup(AField& F,AActor* Body)
{
    if(Body)for(auto& B:F.Bots)if(B.Actor==Body)return &B;
    return nullptr;
}
bool ClearUnit(const FHostile& B)
{
    return B.Pack.Natural&&!B.Court.Kind&&B.HP>0&&IsValid(B.Actor)&&B.Stun<=0&&B.Disrupt<=0&&B.Guard<=0&&
           !B.Cloaked&&!B.OrderWind&&!B.Door.Narrowing&&!B.Door.Backing&&!B.Door.Waiting&&
           !B.Door.Warning&&B.Blocked<.28f&&B.Dash<=0;
}
bool Ready(const FHostile& B)
{
    return ClearUnit(B)&&B.Wind<=0&&B.Strike<=.08f&&B.EvadeTime<=0;
}
bool Open(AField& F,FAudit& Record,FVector A,FVector B)
{
    if(Record.Rays>=MaxRays)return false;
    ++Record.Rays;
    return FluxContact::Path(&F,A,B);
}
bool Approach(const FFluxNav& Nav,FVector A,FVector B)
{
    const auto D=B-A;
    if(FMath::Abs(D.Z)>45.||!Nav.Connected(B)||!FluxContact::ClearStep(Nav,A,D))return false;
    // Reject an otherwise flat chord across an unmodeled high edge or
    // intermediate stair, even when both ends are on the same sheet.
    const int N=FMath::Max(1,FMath::CeilToInt(D.Size2D()/48.));
    for(int I=1;I<N;++I)
    {
        const auto Point=A+D*(double(I)/N);
        if(FMath::Abs(Nav.OnFloor(Point).Z-Point.Z)>14.)return false;
    }
    return true;
}
bool Space(const AField& F,const FHostile& B,FVector At)
{
    if(DoorPlay::Nearest(F.Doorways.Gates,At)!=INDEX_NONE)return false;
    for(const auto& C:F.Bots)
        if(&C!=&B&&FMath::Abs(At.Z-C.Pos.Z)<150.&&FVector::DistSquared2D(C.Pos,At)<162.*162.)return false;
    return true;
}
bool Plot(AField& F,FAudit& Record,const FHostile& B,const FHostile& G,int Attempt,FPlan& Plan)
{
    const auto Here=F.GetActorLocation();
    const auto Away=(B.Pos-Here).GetSafeNormal2D();
    const auto Right=FVector::CrossProduct(FVector::UpVector,Away);
    const double Relative=(G.Pos-B.Pos)|Right;
    const int Preferred=FMath::Abs(Relative)<16.?(B.Lane<0?-1:1):Relative>0?-1:1;
    const int Side=Attempt%2?-Preferred:Preferred;
    const bool Peel=B.Type==1;
    const double Width=(Attempt<2?1.:.68)*(Peel?367.:B.Type==2?382.:425.);
    const double Reach=FMath::Clamp(FVector::Dist2D(B.Pos,Here)*.37,310.,B.Type==2?425.:490.);
    const double Forward=Peel?-61.:Reach;
    const auto Shift=Right*(Side*Width);
    const auto Mid=F.Nav.OnFloor(B.Pos+Shift*.76-Away*(Peel?35.:.22*Reach));
    const auto End=F.Nav.OnFloor(B.Pos+Shift-Away*Forward);
    const auto Facing=F.GetControlRotation().Vector().GetSafeNormal2D();
    const auto Aim=(G.Pos-Here).GetSafeNormal2D();
    const auto Out=(End-Here).GetSafeNormal2D();
    // Open a new angle. Never let a stopped gunner and a runner stack up
    // in the player's sights or finish outside the original weapon range.
    const double Range=FVector::Dist2D(End,Here);
    if(Range<535.||(Peel&&Range>1775.)||(Out|Facing)<.69||
       ((Mid-Here).GetSafeNormal2D()|Facing)<.69||(Out|Aim)>(Away|Aim)-.009||
       !Space(F,B,Mid)||!Space(F,B,End)||!Approach(F.Nav,B.Pos,Mid)||!Approach(F.Nav,Mid,End))return false;
    const FVector Chest(0,0,110);
    if(!Open(F,Record,Here,Mid+Chest)||!Open(F,Record,Here,End+Chest)||
       !Open(F,Record,B.Pos+Chest,Mid+Chest)||!Open(F,Record,Mid+Chest,End+Chest))return false;
    Plan={Mid,End,Side};
    return true;
}
}

#if !UE_BUILD_SHIPPING
void FTeam::Summary()const
{
    if(!Verbose||!Wave)return;
    UE_LOG(LogTemp,Display,TEXT("PackAudit summary wave=%d probes=%d guards=%d pairs=%d routes=%d launches=%d peels=%d finish=%d hit=%d lost=%d blocked=%d changed=%d expired=%d pending=%d raysMax=%d pathsMax=%d framesMarked=%d"),
        Wave,Audit.Searches,Audit.Candidates,Audit.Clear,Audit.Paths,Audit.Launches,Audit.Peels,
        Audit.Ends[0],Audit.Ends[1],Audit.Ends[2],Audit.Ends[3],Audit.Ends[4],Audit.Ends[5],
        int(Live),Audit.PeakRays,Audit.PeakShapes,Audit.Marks);
}
#endif

void FTeam::Reset()
{
#if !UE_BUILD_SHIPPING
    Summary();
#endif
    *this=FTeam{};
    const auto* Args=FCommandLine::Get();
#if !UE_BUILD_SHIPPING
    Verbose=FParse::Param(Args,TEXT("PackAudit"));
#endif
    Enabled=!FParse::Param(Args,TEXT("ClassicPacks"))&&!FParse::Param(Args,TEXT("ClassicTactics"))&&
            !FParse::Param(Args,TEXT("SoloOrders"))&&!FParse::Param(Args,TEXT("ClassicFlank"));
}
void FTeam::Abort(AField& F,EStop Stop)
{
    // A finishing runner still needs to reacquire through the normal
    // pressure budget. Scripted hand-offs immediately regain control.
    Regroup=Stop==EStop::Change?0.f:F.Age+FMath::Max(Reacquire,.75f-F.SinceHit);
    ++Audit.Ends[int(Stop)];
    Guard.Reset();Live=false;
#if !UE_BUILD_SHIPPING
    if(Verbose)
    {
        constexpr const TCHAR* Reasons[]={TEXT("arrived"),TEXT("suppressed"),TEXT("lost"),TEXT("stalled"),TEXT("handoff"),TEXT("timeout")};
        UE_LOG(LogTemp,Display,TEXT("PackAudit end wave=%d result=%s seconds=%.3f"),Wave,Reasons[int(Stop)],F.Age-Called);
        Summary();
    }
#endif
    Next=F.Age+Rest;
}

// Score broad positions first. A single pair may try two full and two
// shorter routes. No graph expansion, random stream or crowd allocations.
bool FTeam::Find(AField& F)
{
    using namespace Detail;
    const auto Here=F.GetActorLocation();
    const auto Facing=F.GetControlRotation().Vector().GetSafeNormal2D();
    const auto Z=F.Nav.OnFloor(Here).Z;
    int Shots=0;
    FHostile* Leader=nullptr;
    FHostile* Mover=nullptr;
    double BestValue=-1.;
    for(auto& B:F.Bots)
    {
        if(!Line(B.Type)||!ClearUnit(B)||FMath::Abs(B.Pos.Z-Z)>95.)continue;
        const auto Delta=B.Pos-Here;
        const double Reach=FluxTactics::Profiles[B.Type].Reach;
        const auto Range=Delta.Size2D();
        if(Range<575.||Range>Reach||(Delta.GetSafeNormal2D()|Facing)<.69||
           (B.Attack>.78f&&B.Wind<=0&&B.Strike<=0))continue;
        if(++Shots>3)break;
        if(!Open(F,Audit,B.At(115),Here))continue;
        const double Value=(B.Wind>0?2.:B.Strike>0?1.:0.)+Range/Reach-
            (B.Type==1&&B.Pack.Pressed>=F.Age&&Ready(B)?.68:0.);
        if(Value>BestValue){BestValue=Value;Leader=&B;}
    }
    if(!Leader)return false;
    ++Audit.Candidates;
    BestValue=-1.;Shots=0;
    const auto Axis=(Leader->Pos-Here).GetSafeNormal2D();
    for(auto& B:F.Bots)
    {
        if(&B==Leader||(!Tail(B.Type)&&(B.Type!=1||B.Pack.Pressed<F.Age))||
           !Ready(B)||FMath::Abs(B.Pos.Z-Z)>90.)continue;
        const auto Delta=B.Pos-Here;
        const double D=Delta.Size2D();
        const auto Bearing=Delta.GetSafeNormal2D();
        const auto Cone=Axis|Bearing;
        if(D<905.||D>(B.Type==1?1610.:2140.)||Cone<.895||(Bearing|Facing)<(F.Aim>.4f?.935:.78))continue;
        const double Value=(Tail(B.Type)?1.:0.)+Cone;
        if(Value<=BestValue)continue;
        if(++Shots>3)break;
        if(!Open(F,Audit,B.At(110),Here))continue;
        BestValue=Value;Mover=&B;
    }
    if(!Mover)return false;
    ++Audit.Clear;
    for(int K=0;K<MaxShapes&&Audit.Rays<MaxRays;++K)
    {
        ++Audit.Paths;
        Audit.PeakShapes=FMath::Max(Audit.PeakShapes,K+1);
        if(!Plot(F,Audit,*Mover,*Leader,K,Track))continue;
        Guard=Leader->Actor;Runner=Mover->Actor;
        Life=Mover->HP;
        Live=true;Second=false;Peel=Mover->Type==1;
        Called=Progress=F.Age;Start=Here;
        Best=float(FVector::Dist2D(Mover->Pos,Track.Bend));
        AuditAt=F.Age+.11f;
        ++Audit.Launches;
        if(Peel)++Audit.Peels;
#if !UE_BUILD_SHIPPING
        if(Verbose)
            UE_LOG(LogTemp,Display,TEXT("PackAudit start wave=%d t=%.2f mover=%d guard=%d side=%d attempt=%d travel=%.0f rays=%d"),
                Wave,F.Age,Mover->Type,Leader->Type,Track.Side,K+1,FVector::Dist2D(Mover->Pos,Track.Post),Audit.Rays);
#endif
        return true;
    }
    return false;
}

void FTeam::Follow(AField& F)
{
    using namespace Detail;
    auto* B=Lookup(F,Runner.Get());
    auto* G=Lookup(F,Guard.Get());
    if(!B||!G||!ClearUnit(*G)){Abort(F,EStop::Lost);return;}
    if(B->HP<Life||B->Stun>0||B->Disrupt>0){Abort(F,EStop::Hit);return;}
    if(!Ready(*B)){Abort(F,EStop::Change);return;}
    const auto Here=F.GetActorLocation();
    const auto Delta=B->Pos-Here;
    const auto Facing=F.GetControlRotation().Vector().GetSafeNormal2D();
    if(FVector::DistSquared2D(Here,Start)>496.*496.||Delta.SizeSquared2D()<437.*437.||
       FMath::Abs(F.Nav.OnFloor(Here).Z-B->Pos.Z)>132.||(Facing|Delta.GetSafeNormal2D())<.51)
        {Abort(F,EStop::Lost);return;}
    if(F.Age>=AuditAt)
    {
        AuditAt=F.Age+.11f;
        if(!Open(F,Audit,Here,B->At(110))||!Open(F,Audit,Here,G->At(115)))
            {Abort(F,EStop::Lost);return;}
    }
    if(F.Age<Called+Warn){Progress=F.Age;return;}
    const auto Goal=Second?Track.Post:Track.Bend;
    const float Distance=float(FVector::Dist2D(B->Pos,Goal));
    if(Distance<=37.f)
    {
        if(Second){Abort(F,EStop::Finish);return;}
        Second=true;
        Best=float(FVector::Dist2D(B->Pos,Track.Post));Progress=F.Age;
    }
    else if(Distance<Best-12.f){Progress=F.Age;Best=Distance;}
    if(F.Age-Progress>.29f){Abort(F,EStop::Blocked);return;}
    if(F.Age-Called>Warn+2.60f){Abort(F,EStop::TooSlow);return;}
}

void FTeam::Think(AField& F,float Dt)
{
    if(!Enabled||Dt<=0)return;
    Audit.Rays=0;
    if(!Detail::Ordinary(F)||F.Age<4.f||F.Bots.Num()<3)
    {
        if(Live)Abort(F,EStop::Change);
        Regroup=0;Runner.Reset();
        return;
    }
#if !UE_BUILD_SHIPPING
    Wave=F.P->Wave;
#endif
    for(auto& B:F.Bots)if(B.Type==1&&B.Pack.Natural)B.Pack.Observe(F.Age,B.HP);
    if(Live)
    {
        if(!Detail::Free(F))Abort(F,EStop::Change);
        else Follow(F);
    }
    else if(F.Age<Regroup)
    {
        if(!Detail::Free(F))Regroup=0;
    }
    else if(F.Age>=Next&&F.Bots.Num()>=4&&F.SinceHit>=.63f)
    {
        Next=F.Age+.24f;
        if(!Detail::Free(F))return;
        ++Audit.Searches;
        Find(F);
    }
    Audit.PeakRays=FMath::Max(Audit.PeakRays,Audit.Rays);
}

bool FTeam::Holds(const FHostile& B,float Time)const
{
    return (Live||Regroup>Time)&&B.Actor&&Runner.Get()==B.Actor;
}
bool FTeam::Route(AField& F,const FHostile& B,FVector& Direction,float& Rate)const
{
    if(!Live||Runner.Get()!=B.Actor||B.Door.Narrowing||B.Door.Backing||B.Door.Warning>0)return false;
    Direction=((Second?Track.Post:Track.Bend)-B.Pos).GetSafeNormal2D();
    Rate=F.Age<Called+Warn?0.f:Peel?.87f:1.f;
    return true;
}

// Two dark-backed shin chevrons point along the committed turn. Use
// depth-tested geometry from the existing batch, after every attack tell.
void FTeam::Show(AField& F,TFunctionRef<void(FVector,FVector,int,double)> Draw)
{
    if(!Live||F.Age>Called+Warn+.63f)return;
    const auto* B=Detail::Lookup(F,Runner.Get());
    if(!B||B->HP<Life||!Guard.IsValid())return;
    const auto Toward=(F.GetActorLocation()-B->Pos).GetSafeNormal2D();
    const auto Side=FVector::CrossProduct(Toward,FVector::UpVector)*Track.Side;
    const auto Up=FVector::UpVector;
    const auto Base=B->Pos+Up*45.+Side*44.+Toward*25.;
    for(int Layer=0;Layer<2;++Layer)
    {
        const auto A=Base+Toward*(Layer*5.);
        for(int I=0;I<2;++I)
        {
            const auto C=A+Side*(I*27.);
            for(int J:{-1,1})Draw(C+Up*(J*18.),C+Side*17.,Layer?0:7,Layer?4.:10.);
        }
    }
    ++Audit.Marks;
}
}
