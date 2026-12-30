#include "DoorPlay.h"
#include "VaultRecall.h"
#include "Engine/World.h"
#include "Field.h"
#include "StageRecovery.h"
#include "Camera/CameraComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FluxContact
{
bool Path(AField* Field,FVector From,FVector To);
bool GroundPath(AField* Field,FVector From,FVector To);
bool ClearStep(const FFluxNav& Nav,FVector From,FVector Delta);
}

namespace DoorPlay
{
static bool Hidden(AField& F,const FHostile& B,FVector At)
{
    const FVector Eye=F.Eye->GetComponentLocation();
    auto Seen=[&](double Height)
    {
        return FluxContact::Path(&F,Eye,At+FVector(0,0,B.Lift+Height*B.Scale));
    };
    if(Seen(106)||Seen(36)||Seen(B.Bloom?431.:B.Chimes?307.:181.))return false;
    // A center hidden by a post is not sufficient cover for a whole silhouette.
    const FVector Across=FVector::CrossProduct(FVector::UpVector,(Eye-At).GetSafeNormal2D())*
        (B.Boss()?151.:58.*B.Scale);
    const FVector Chest=At+FVector(0,0,B.Lift+118*B.Scale);
    return !FluxContact::Path(&F,Eye,Chest+Across)&&!FluxContact::Path(&F,Eye,Chest-Across);
}
static bool ClearOfOthers(const AField& F,const FHostile& B,FVector P)
{
    for(const auto& Other:F.Bots)if(&Other!=&B&&FVector::DistSquared2D(P,Other.Pos)<242.*242.)return false;
    return true;
}
static void Beacon(AField& F,FVector P,float Duration)
{
    F.TraceLight(P+FVector(0,0,12),P+FVector(0,0,215),0,3.f,Duration);
    for(int I=0;I<6;++I)
    {
        const FVector A=FVector(91,0,8).RotateAngleAxis(I*60.,FVector::UpVector);
        F.TraceLight(P+A,P+A.RotateAngleAxis(60.,FVector::UpVector),0,2.4f,Duration);
    }
}
static bool Cover(AField& F,const FHostile& B,FVector At,FVector Player)
{
    return FVector::DistSquared2D(At,B.Pos)<=220.*220.&&F.Nav.Walkable(At)&&
        FluxContact::ClearStep(F.Nav,B.Pos,At-B.Pos)&&FluxContact::GroundPath(&F,B.Pos,At)&&
        ClearOfOthers(F,B,At)&&!FluxContact::Path(&F,At+FVector(0,0,115*B.Scale),Player);
}
}

void FDoorPlay::Reset(AField& F)
{
    *this=FDoorPlay{};
    Active=!F.Proof.Active&&!F.Practice&&!FParse::Param(FCommandLine::Get(),TEXT("ClassicTactics"));
    if(Active)DoorPlay::Discover(FluxMap(F.GetWorld()),F.Nav,Gates);
}
void FDoorPlay::Admit(AField& F,FHostile& B)
{
    using namespace DoorPlay;
    // Leave the original spawn roll untouched. A nearby exposed roll gets a
    // bounded search on the same approach, never a reroll of enemy selection.
    if(B.Boss())return;
    const FVector Player=F.GetActorLocation();
    const double D=FVector::Dist2D(Player,B.Pos);
    if(D>=1800.&&F.Nav.Connected(B.Pos)&&Hidden(F,B,B.Pos))return;
    const FVector Bearing=(B.Pos-Player).GetSafeNormal2D();
    const FVector Forward=Bearing.IsNearlyZero()?FVector::ForwardVector:Bearing;
    FVector Safe=B.Pos;
    double Longest=F.Nav.Connected(B.Pos)?D:0.;
    for(int I=0;I<10;++I)
    {
        const FVector Way=Forward.RotateAngleAxis((I%2?1.:-1.)*(18.+(I/2)*23.),FVector::UpVector);
        const FVector P=F.Nav.OnFloor(Player+Way*FMath::Clamp(D+210.*(I/2),2180.,3800.));
        if(!F.Nav.Connected(P)||Highline::Reserved(F.Nav.Spans,P)||!ClearOfOthers(F,B,P))continue;
        if(Hidden(F,B,P)){B.Pos=P;return;}
        const double Dist=FVector::Dist2D(P,Player);
        if(Dist>Longest){Safe=P;Longest=Dist;}
    }
    if(D<1800.||!F.Nav.Connected(B.Pos))
    {
        if(Longest<1800.)F.Nav.EscapeCell(Player,Safe);
        B.Pos=Safe;
    }
    // An open plaza may have no shade. Delay combat and clearly mark the arrival.
    ++Reveals;
    B.Attack=FMath::Max(1.52f,B.Attack);
    if(F.EnemyMotion.Active)B.Door.Signal=true;
    else Beacon(F,B.Pos,.54f);
}
void FDoorPlay::Arrived(AField& F,FHostile& B)
{
    if(B.Door.Signal)DoorPlay::Beacon(F,B.Pos,.54f);
    B.Door.Signal=false;
}

bool FDoorPlay::Shelter(AField& F,FHostile& B)
{
    using namespace DoorPlay;
    auto& D=B.Door;
    if(B.Flash<=0||D.RestUntil>F.Age||B.Disrupt>0||!Gates.IsValidIndex(D.Portal))return false;
    const FVector Player=F.GetActorLocation();
    if(FVector::DistSquared2D(Player,B.Pos)<416.*416.)return false;
    D.RestUntil=F.Age+.58f;
    const auto& Gate=Gates[D.Portal];
    const int Side=((B.Pos-Gate.Center)|Gate.Tangent)>0?1:-1;
    for(int I=-1;I<6;++I)
    {
        if(I<0&&D.CoverUntil<=F.Age)continue;
        const double Sign=I%2?-1.:1.;
        const FVector At=I<0?D.Shade:F.Nav.OnFloor(B.Pos+Gate.Tangent*(Side*Sign*(89.+(I/2)*61.)));
        ++Probes;
        if(FVector::DistSquared2D(At,B.Pos)<31.*31.||!Cover(F,B,At,Player))continue;
        D.Shade=At;D.Retreat=.76f;D.RestUntil=F.Age+3.1f;
        D.Backing=true;D.Visible=0;D.CoverUntil=0;
        B.Attack=FMath::Max(.74f,B.Attack);
        ++Withdrawals;
        return true;
    }
    return false;
}
bool FDoorPlay::Observe(AField& F,FHostile& B,bool Idle,bool Sight,float Dt)
{
    using namespace DoorPlay;
    if(!Active||!Crosses(B.Type))return true;
    auto& U=B.Door;
    U.Waiting=false;
    if(B.Wind>0)
    {
        if(U.Aiming&&Gates.IsValidIndex(U.Portal))
        {
            auto& Gate=Gates[U.Portal];
            Gate.FreeAt=FMath::Max(Gate.FreeAt,F.Age+B.Wind+Separation);
        }
        return true;
    }
    U.Aiming=false;
    if(!Idle||F.Orders.Slot(B)>=0||F.Foundry.Heat.Work())
    {
        U=FUnit{};
        return true;
    }
    const bool Was=U.Narrowing;
    const bool Near=Scan(U,Gates,B.Pos,Dt);
    if(Near&&!Was)++Crossings;
    if(!Shoots(B.Type))return true;
    if(U.Backing)
    {
        U.Retreat-=Dt;
        if(U.Retreat>0)
        {
            if(FVector::DistSquared2D(U.Shade,B.Pos)<26.*26.)U.Retreat=FMath::Min(.22f,U.Retreat);
            return false;
        }
        U.Backing=false;U.Visible=0;
    }
    if(!Near){U.Visible=0;return true;}
    if(!Sight)
    {
        U.Visible=0;U.Shade=B.Pos;U.CoverUntil=F.Age+.58f;
        return true;
    }
    if(Shelter(F,B))return false;
    const bool WasExposed=U.Visible>0;
    const bool Go=Acquire(U,Sight,Dt,Gates[U.Portal].FreeAt,F.Age,B.Attack);
    if(!WasExposed&&U.Waiting)
    {
        ++Stops;
        // Two amber rails frame the shoulder before the regular closing
        // reticle begins. Existing weapon warnings retain their full time.
        const FVector Axis=(F.GetActorLocation()-B.Pos).GetSafeNormal2D();
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Axis);
        for(double Sign:{-1.,1.})
        {
            const FVector A=B.At(129)+Right*(Sign*41.);
            F.TraceLight(A,A+FVector(0,0,37),0,2.6f,.19f);
        }
    }
    return Go;
}
bool FDoorPlay::Free(const FHostile& B,float Age)const
{
    const auto& U=B.Door;
    return !Active||!DoorPlay::Shoots(B.Type)||!U.Narrowing||!Gates.IsValidIndex(U.Portal)||
        Gates[U.Portal].FreeAt<=Age;
}
void FDoorPlay::Commit(AField& F,FHostile& B)
{
    using namespace DoorPlay;
    auto& U=B.Door;
    if(!Active||!Shoots(B.Type)||!U.Narrowing||!Gates.IsValidIndex(U.Portal)||B.OrderWind)return;
    U.Aiming=true;
    ++Telegraphs;
    auto& Gate=Gates[U.Portal];
    Gate.FreeAt=F.Age+B.WindMax+Separation;
}
bool FDoorPlay::Release(AField& F,FHostile& B)
{
    if(!B.Door.Aiming)return true;
    B.Door.Aiming=false;
    const FVector Origin=B.At(B.Type==1?128:114);
    if(FluxContact::Path(&F,Origin,F.GetActorLocation())&&FluxContact::Path(&F,Origin,B.Lock))
    {
        ++Shots;
        return true;
    }
    // No delayed grenade or snare through the wall if cover wins the tell.
    ++Denied;B.Door.Visible=0;B.Readiness=0;B.Attack=FMath::Max(B.Attack,B.Type==19?3.f:B.Type==18?2.65f:1.75f);
    return false;
}
bool FDoorPlay::Move(AField& F,FHostile& B,FVector& Route,float& Rate)const
{
    auto& U=B.Door;
    if(!Active||(!U.Waiting&&!U.Backing))return false;
    Route=FVector::ZeroVector;Rate=0;
    if(U.Backing&&FVector::DistSquared2D(U.Shade,B.Pos)>26.*26.)
    {
        if(!FluxContact::ClearStep(F.Nav,B.Pos,U.Shade-B.Pos))
        {
            U.Backing=false;return false;
        }
        Route=(U.Shade-B.Pos).GetSafeNormal2D();Rate=1.08f;
    }
    return true;
}
// Called by both input-independent AI styles, and only on mission maps.
// In particular, the legacy steering switch cannot bypass the room check.
static void RecoverPosted(FDoorPlay& Play,AField& F,FHostile& B,float Dt)
{
    using namespace DoorPlay;
    auto& U=B.Door;
    const auto Posts=StageRecovery::For(F,B);
    if(!Posts.Count||(U.Warning>0&&FMath::Abs(U.Posted)!=Posts.Key))
    {
        U.Warning=U.Recover=U.Retry=B.Blocked=0;U.Posted=0;
        return;
    }
    const FVector Here=F.GetActorLocation();
    auto Space=[&](FVector Point)
    {
        if(!ClearOfOthers(F,B,Point))return false;
        for(const auto& Other:F.Bots)
            if(&Other!=&B&&Other.Door.Warning>0&&FVector::DistSquared2D(Point,Other.Door.Arrival)<242.*242.)return false;
        const FCollisionQueryParams Ignore(NAME_None,false,&F);
        const float Half=135.f+.5f*FMath::Max(0.f,B.Lift);
        return !F.GetWorld()->OverlapBlockingTestByChannel(Point+FVector(0,0,Half+6.),FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(81.f,Half),Ignore);
    };
    auto Land=[&](FVector Point,float Rest)
    {
        B.Pos=B.Prev=F.Nav.OnFloor(Point);
        B.Attack=FMath::Max(B.Attack,Rest);
        B.Readiness=B.Blocked=0;B.Door=FUnit{};
        ++Play.Rescues;
    };
    U.Retry-=Dt;
    if(U.Warning>0)
    {
        U.Warning-=Dt;
        if(U.Warning<=0)
        {
            const bool Compact=U.Posted<0;
            const double D=FVector::DistSquared2D(Here,U.Arrival);
            const bool Ready=Compact?(U.Recover>=1.68f&&FarEnough(D,false)):SafeWindow(U.Recover,D,false);
            if(Ready&&StageRecovery::Footprint(F.Nav,U.Arrival)&&Space(U.Arrival))
                Land(U.Arrival,Compact?1.96f:1.42f);
            else {U.Warning=U.Recover=0;U.Posted=0;U.Retry=.24f;}
        }
        else
        {
            if(int(U.Recover*4)!=int((U.Recover+Dt)*4))Beacon(F,U.Arrival,.28f);
            U.Recover+=Dt;
        }
        return;
    }
    if(!RecoveryDue(B.Blocked,U.Retry))return;
    U.Retry=.46f;
    const auto Next=StageRecovery::Choose(Posts,F.Nav,Here,B.Pos,B.Blocked>=3.75f,Space,
        [&](FVector P){return Hidden(F,B,P);});
    if(Next.Hidden){Land(Next.At,1.42f);return;}
    if(B.Blocked<3.75f||Next.Range2<=0.)return;
    // A compact roof can have no ground 26 m from the player. Give a longer
    // warning and a longer attack delay without ever crossing the 18 m floor.
    const bool Compact=!FarEnough(Next.Range2,true);
    U.Posted=Compact?-Posts.Key:Posts.Key;
    U.Warning=Compact?1.8f:1.26f;U.Recover=0;U.Arrival=Next.At;
    ++Play.Announced;
    Beacon(F,Next.At,.32f);
}

void FDoorPlay::Recover(AField& F,FHostile& B,float Dt)
{
    using namespace DoorPlay;
    auto& U=B.Door;
    if(B.Blocked<=2.5f){U.Recover=U.Warning=U.Retry=0;return;}
    if(StageRecovery::Staged(F)){RecoverPosted(*this,F,B,Dt);return;}
    if(U.Warning>0&&U.Posted){U.Warning=U.Recover=U.Retry=B.Blocked=0;U.Posted=0;return;}
    U.Posted=0;
    const bool Key=B.VaultGuard>=0&&F.Dungeon.Active();
    const auto* Vault=Key?VaultPlan::Get(F.GetWorld()):nullptr;
    if(Key&&(!Vault||F.Dungeon.Final()||B.Boss()||B.VaultGuard>1||
       VaultPlan::Resolve(Vault->Dungeon,Vault->Room)!=F.Dungeon.Venue()))
    {
        U.Recover=U.Warning=U.Retry=B.Blocked=0;
        return;
    }
    const FVector Here=F.GetActorLocation();
    auto Valid=[&](FVector P)
    {
        if(Vault)
        {
            if(!VaultPlan::FRecall::Member(*Vault,B.VaultGuard,P)||!F.Nav.OnFloor(P).Equals(P,2.)||
               FVector::DistSquared2D(B.Pos,P)<245.*245.)return false;
            // Reserve announced pads as soon as the ring appears. Two
            // sentinels may need relief during the same simulation tick.
            for(const auto& Other:F.Bots)
                if(&Other!=&B&&Other.Door.Warning>0&&
                   FVector::DistSquared2D(P,Other.Door.Arrival)<242.*242.)return false;
            FCollisionQueryParams Ignore(NAME_None,false,&F);
            if(F.GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,141),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(91.f,135.f),Ignore))return false;
        }
        return F.Nav.Connected(P)&&!Highline::Reserved(F.Nav.Spans,P)&&ClearOfOthers(F,B,P);
    };
    auto Land=[&](FVector P)
    {
        B.Prev=B.Pos=F.Nav.OnFloor(P);
        B.Attack=FMath::Max(1.42f,B.Attack);
        B.Readiness=0;B.Blocked=0;B.Door=FUnit{};
        ++Rescues;
    };
    U.Retry-=Dt;
    if(U.Warning>0)
    {
        U.Warning-=Dt;
        if(U.Warning<=0)
        {
            const double D=FVector::DistSquared2D(Here,U.Arrival);
            if(Valid(U.Arrival)&&SafeWindow(U.Recover,D,false))Land(U.Arrival);
            else U.Retry=.24f;
        }
        else
        {
            if(int(U.Recover*4)!=int((U.Recover+Dt)*4))Beacon(F,U.Arrival,.28f);
            U.Recover+=Dt;
        }
        return;
    }
    if(!RecoveryDue(B.Blocked,U.Retry))return;
    U.Retry=.46f;
    // Prove a route back before any off-camera relocation. Never accept a
    // visible candidate simply because the first eight attempts failed.
    FVector Away=FVector::ZeroVector;
    double Best=0;
    const int Attempts=Vault?VaultPlan::FRecall::Count:24;
    for(int K=0;K<Attempts;++K)
    {
        const FVector P=Vault?VaultPlan::FRecall::At(*Vault,B.VaultGuard,K):F.Nav.OnFloor(FluxSpawn(F.GetWorld(),K));
        const double D=FVector::DistSquared2D(Here,P);
        if(!FarEnough(D,false)||!Valid(P))continue;
        if(Hidden(F,B,P)){Land(P);return;}
        if(D>Best){Best=D;Away=P;}
    }
    if(B.Blocked<3.75f)return;
    if(!FarEnough(Best,true)&&(Vault||!F.Nav.EscapeCell(Here,Away)||!Valid(Away)))return;
    U.Warning=1.26f;U.Recover=0;U.Arrival=Away;
    ++Announced;
    Beacon(F,Away,.32f);
}
