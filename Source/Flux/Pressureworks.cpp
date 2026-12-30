#include "Pressureworks.h"
#include "Field.h"
#include "AudioFX.h"
#include "StormWarden.h"
#include "Engine/World.h"

namespace FluxContact
{
bool GroundPath(AField*,FVector,FVector);
bool ClearStep(const FFluxNav&,FVector,FVector);
bool Path(AField*,FVector,FVector);
}

namespace Pressureworks
{
namespace Physics
{
FVector Up(double Height){return FVector(0,0,Height);}
bool Safe(AField& F,const FVector& At,bool Near)
{
    if(!Site(At.X,At.Y)||Highline::Reserved(F.Nav.Spans,At)||!F.Nav.Connected(At))return false;
    if(F.Opening.Active&&At.X>0&&At.X<2530.){
        // Reserve the four nominal arrival points as well as the actual
        // first fighter. A player looking straight out has an open shot.
        for(const double Heading:{-9.,9.,-17.5,17.5}){
            const FVector Approach=FRotator(0,Heading,0).Vector();
            const double Forward=At|Approach;
            if(Forward>1440.&&Forward<2460.&&FVector::DistSquared2D(At,Approach*Forward)<147.*147.)return false;
        }
    }
    for(const auto& S:F.Supplies)if(FVector::DistSquared2D(S.Pos,At)<451.*451.)return false;
    for(const auto& B:F.Bots)if(FVector::DistSquared2D(B.Pos,At)<310.*310.)return false;
    if(Near&&!FluxContact::Path(&F,F.GetActorLocation(),At+Up(77)))return false;
    for(auto D:{FVector(94,0,0),FVector(-94,0,0),FVector(0,94,0),FVector(0,-94,0)})
        if(!F.Nav.Walkable(At+D)||FMath::Abs(F.Nav.OnFloor(At+D).Z-At.Z)>5.)return false;
    return !F.GetWorld()->OverlapBlockingTestByChannel(At+Up(93),FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeBox(FVector(78,78,86)),FCollisionQueryParams(NAME_None,false,&F));
}
bool Place(AField& F,FRun& R,EKind K,FVector At,bool Near)
{
    At=F.Nav.OnFloor(At);
    if(!Safe(F,At,Near))return false;
    FMachine M;
    M.Kind=K;
    if(!Assemble(F,M,At,float((At-F.GetActorLocation()).Rotation().Yaw)))return false;
    // Reuse the existing ammunition contact path. Every specialist already
    // tests these exact supply volumes before applying damage. A weak actor
    // key prevents remove-at-swap and cache bit fields from changing identity.
    F.Supplies.Add({M.Parent.Get(),At,int(K)});
    R.Machines.Add(MoveTemp(M));return true;
}
bool Loose(const FHostile& B)
{
    const bool Named=B.Maneuver.Custom()||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind||B.Chorus||B.Giant||B.Shell||
        B.Captain>=0||B.VaultGuard>=0||B.Pursuit.Kind||B.Moon.Active||B.CrownFight;
    return CanMove(B.Type,B.Boss(),B.Flying(),Named,B.StitchProtected);
}
bool CanTouch(const FHostile& B)
{
    return IsValid(B.Actor)&&B.HP>0&&!B.Moon.Active&&!B.CrownFight&&!B.StitchProtected;
}
void Push(AField& F,FRun& R,FMachine& M,FHostile& B,const FVector& Where)
{
    if(!Loose(B))return;
    const bool Inward=M.Kind==EKind::Bell;
    const float Distance=Toss(M.Kind,float(FVector::Dist2D(Where,B.Pos)),M.Heavy);
    if(Distance<1)return;
    const auto Direction=Inward?(Where-B.Pos).GetSafeNormal2D():M.Heading;
    if(Direction.IsNearlyZero())return;
    const auto End=B.Pos+Direction*Distance;
    // A body pushed toward the operator stops short of their capsule.
    if(FVector::DistSquared2D(B.Pos,F.GetActorLocation())<SafeBubble*SafeBubble&&
       FVector::DistSquared2D(End,F.GetActorLocation())<SafeBubble*SafeBubble)return;
    FShove* Existing=R.Shoves.FindByPredicate([&](const FShove& S){return S.Target.Get()==B.Actor;});
    if(!Existing){
        if(R.Shoves.Num()>=MaxPush)return;
        Existing=&R.Shoves.AddDefaulted_GetRef();
    }
    auto& S=*Existing;
    S.Target=B.Actor;S.Grade=M.Grade;S.OriginGun=M.OriginGun;
    S.Direction=Direction;S.Motion={Distance,ThrowTime(M.Kind),0};
    B.Stun=FMath::Max(B.Stun,S.Motion.Seconds+.08f);
    B.Dash=B.Readiness=B.Wind=0;
    B.Attack=FMath::Max(B.Attack,B.Stun+.26f);
    StormWarden::Silence(B);
}
void Strike(AField& F,FRun& R,FMachine& M,int Index,FVector Point)
{
    auto& B=F.Bots[Index];
    if(!CanTouch(B)||M.Hit.Num()>=MaxHits||M.Hit.ContainsByPredicate([&](const auto& H){return H.Get()==B.Actor;}))return;
    const auto Center=B.At(94);
    if(!FluxContact::Path(&F,Point,Center)||F.Squad.PanelHit(Point,(Center-Point).GetSafeNormal(),float((Center-Point).Size()))>=0)return;
    M.Hit.Add(B.Actor);++R.Touches;
    Push(F,R,M,B,Point);
    // Existing chill and arc windows prime shell and giant interruptions.
    // Named elites still use their own displacement and timing rules.
    const bool Heavy=B.Boss()||B.Giant;
    if(M.Kind==EKind::Bell)B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+(Heavy?1.3f:2.75f));
    if(M.Kind==EKind::Reel)B.ArcUntil=FMath::Max(B.ArcUntil,F.Age+(Heavy?1.4f:2.5f));
    const float Power=Contact(M.Kind,M.Banks)*M.Grade*(Heavy?.67f:1.f);
    if(!M.Reduced&&F.OutputCab.Applied.Flash>25){
        if(M.Kind==EKind::Reel)F.Pyro.Arc(F,Point,Center,.52f,true);
        else F.Flare(Center,Light(M.Kind),36,.16f,2);
    }
    F.Damage(Index,Power,false,M.OriginGun);
}
void Toll(AField& F,FRun& R,FMachine& M)
{
    if(M.Clock<Duration(M.Kind))return;
    M.Live=false;
    for(int I=F.Bots.Num()-1;I>=0;--I){
        if(!F.Bots.IsValidIndex(I))continue;
        const auto& B=F.Bots[I];
        if(FVector::DistSquared(B.At(81),M.Here)>FMath::Square(TollRadius(M.Heavy))||
           FMath::Abs(B.Pos.Z-M.Source.Z)>101.||!FluxContact::GroundPath(&F,M.Source,B.Pos))continue;
        Strike(F,R,M,I,M.Here);
    }
}
void Impact(AField& F,FRun& R,const FVector& Point,const FVector& Normal)
{
    if(R.Slam>0)return;
    R.Slam=.094f;
    FluxWorldSound(F.GetWorld(),1213,Point,.49f,2900);
    if(F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f){
        FluxWorldImpact(F.GetWorld(),Point,Normal,.64f);
        F.Flare(Point+Normal*6.,FLinearColor(1.8f,1.23f,.23f),33,.18f,1);
    }
}
// Only the directed piston and the free reel can translate. Sweep against
// scenery first, then clip the enemy segment to that impact. No endpoint
// overlap test for fast projectiles and no damage through a blind corner.
void Roll(AField& F,FRun& R,FMachine& M,float Dt)
{
    const bool Wheel=M.Kind==EKind::Reel;
    const float Radius=Reach(M.Kind);
    double Remaining=FMath::Min(Dt,FMath::Max(0.f,Duration(M.Kind)-M.Clock+Dt));
    const auto Ignore=FCollisionQueryParams(NAME_None,false,&F);
    for(int Attempt=0;Attempt<2&&Remaining>.0001&&M.Live;++Attempt){
        const auto A=M.Here;
        auto Goal=A+M.Heading*(Remaining*M.Velocity);
        if(Wheel){
            const double Deck=F.Nav.OnFloor(Goal).Z;
            if(FMath::Abs(Deck-M.Source.Z)>93.){M.Live=false;break;}
            Goal.Z=Deck+FMath::Max(46.,84.-540.*M.Clock*M.Clock);
        }
        FHitResult Hit;
        const bool ContactWall=F.GetWorld()->SweepSingleByChannel(Hit,A,Goal,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(Radius),Ignore);
        if(ContactWall&&Hit.bStartPenetrating){M.Live=false;break;}
        const FVector End=ContactWall?Hit.Location:Goal;
        const double Length=FVector::Distance(A,End);
        const FVector Delta=(End-A).GetSafeNormal();
        const float Barrier=F.Squad.PanelHit(A,Delta,float(Length),Radius);
        M.Here=Barrier>=0?A+Delta*Barrier:End;
        M.Cycle=FMath::Fmod(M.Cycle+float(FVector::Dist2D(A,M.Here)*1.26),360.f);
        for(int I=F.Bots.Num()-1;I>=0;--I){
            if(!F.Bots.IsValidIndex(I))continue;
            const auto& B=F.Bots[I];
            const auto Torso=B.At(77);
            const auto Point=FMath::ClosestPointOnSegment(Torso,A,M.Here);
            if(FVector::DistSquared(Torso,Point)>FMath::Square(51.*B.Scale+Radius))continue;
            Strike(F,R,M,I,Point);
        }
        if(!M.Reduced&&F.OutputCab.Applied.Flash>25&&Length>6.)
            F.TraceLight(A,M.Here,Wheel?3:0,1.48f,.076f);
        if(Barrier>=0){F.PanelImpact(M.Here,Contact(M.Kind,M.Banks)*M.Grade);M.Live=false;break;}
        if(!ContactWall)break;
        Impact(F,R,Hit.ImpactPoint,Hit.ImpactNormal);
        const auto Normal=Hit.Normal.GetSafeNormal2D();
        const double Dot=M.Heading|Normal;
        if(!Wheel||!Reflect(Dot,M.Banks)||FMath::Abs(Hit.ImpactNormal.Z)>.70){
            M.Live=false;break;
        }
        M.Heading=(M.Heading-2.*Dot*Normal).GetSafeNormal2D();
        M.Here+=Normal*1.3;M.Velocity=Attenuate(M.Velocity);
        ++R.Banks;++M.Banks;
        Remaining*=1.-Hit.Time;
    }
    if(M.Clock>=Duration(M.Kind))M.Live=false;
}
bool Resolve(AField& F,FRun& R,FShove& S,float Dt)
{
    auto* Actor=S.Target.Get();
    if(!Actor)return false;
    const int I=F.Bots.IndexOfByPredicate([&](const FHostile& B){return B.Actor==Actor;});
    if(I<0)return false;
    auto& B=F.Bots[I];
    if(!Loose(B)||!CanTouch(B))return false;
    const auto Start=B.Pos;
    const double Speed=S.Motion.Speed();
    const double Step=S.Motion.Travel(Dt);
    if(Step<=0)return false;
    const auto End=F.Nav.OnFloor(Start+S.Direction*Step);
    if(FMath::Abs(End.Z-Start.Z)>43.)return false;
    const auto Player=F.GetActorLocation();
    if(FMath::Abs(Player.Z-Start.Z)<200.&&
       FVector::DistSquared2D(Player,FMath::ClosestPointOnSegment(Player,Start,End))<SafeBubble*SafeBubble&&
       FVector::DistSquared2D(Player,End)<FVector::DistSquared2D(Player,Start))return false;
    const auto Ignore=FCollisionQueryParams(NAME_None,false,&F);
    auto Cast=[&](FHitResult& H,FVector Target){
        return F.GetWorld()->SweepSingleByChannel(H,Start+Up(74),Target+Up(74),FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeSphere(float(BodyRadius)),Ignore);
    };
    FHitResult Hit;
    bool Wall=Cast(Hit,End);
    auto Walk=[&](FVector Delta){
        return FluxContact::ClearStep(F.Nav,Start,Delta)&&FluxContact::GroundPath(&F,Start,Start+Delta);
    };
    if(!Wall&&Walk(End-Start)){
        B.Pos=End;
        return S.Motion.Time<S.Motion.Seconds;
    }
    // The walk grid is inflated by the body radius plus a half-cell. A
    // rejected cell alone must never earn wall damage. Confirm the surface.
    if(!Wall)Wall=Cast(Hit,End+S.Direction*55.);
    if(!Wall||Hit.bStartPenetrating)return false;
    const double Closing=Speed*(-(Hit.ImpactNormal|S.Direction));
    const float Power=WallPower(float(Closing))*S.Grade;
    if(Power<=0)return false;
    ++R.Collisions;
    Impact(F,R,Hit.ImpactPoint,Hit.ImpactNormal);
    B.Stun=FMath::Max(B.Stun,.47f);
    F.Damage(I,Power,false,S.OriginGun);
    return false;
}
}

void FRun::Build(AField& F)
{
    if(!F.P||!F.GetWorld()||!Machines.IsEmpty())return;
    const bool Real=!F.Test&&!F.TrialMode&&!F.Automation&&!F.Showcase&&!GIsAutomationTesting;
    bool Trial=false;
#if !UE_BUILD_SHIPPING
    Trial=F.TrialMode&&F.Test&&(FParse::Param(FCommandLine::Get(),TEXT("FluxPressureworks"))||
        FParse::Param(FCommandLine::Get(),TEXT("FluxHammerworks")));
#endif
    if(!Enabled(F.P->JourneyId,F.P->Wave,F.Opening.Siege.Enabled,Real,FBossPact::Eligible(F),Trial))return;
    const uint32 Seed=uint32(F.LayoutSeed)^0xae4187u;
    FRandomStream Art(int32(Seed&0x7fffffffu));
    const auto Here=F.GetActorLocation();
    F.Nav.Update(Here);
    const auto& Rooms=FluxMap(F.GetWorld());
    // Early props face the approach. The open centre lane is reserved for
    // enemies. The outer three prefer squares and accessible interiors.
    for(int J=0;J<Cap;++J){
        const auto K=Choice(Seed,J);
        const bool Near=J<Types;
        const double Side=((int(Seed&1u)+J)%2)?1.:-1.;
        for(int Tries=0;Tries<32;++Tries){
            FVector Candidate;
            if(Near){
                const double Forward=1250.+J*483.+Art.FRandRange(-96.f,165.f);
                const double Shift=Side*Art.FRandRange(283.f,Tries<4?517.f:1080.f);
                Candidate=FVector(Forward,Shift,0);
                if(Tries>=8)Candidate=Candidate.RotateAngleAxis(Art.FRandRange(-158.f,158.f),FVector::UpVector);
            }else{
                Candidate=FVector(Art.FRandRange(3220.f,6600.f),0,0).RotateAngleAxis(Art.FRandRange(-180.f,180.f),FVector::UpVector);
                if(Tries<18&&!Rooms.IsEmpty()){
                    const int Start=Art.RandRange(0,Rooms.Num()-1);
                    for(int Search=0;Search<FMath::Min(Rooms.Num(),36);++Search){
                        const auto& Room=Rooms[(Start+Search)%Rooms.Num()];
                        if(Room.Kind!=2&&Room.Kind!=3)continue;
                        Candidate=Room.Center+FVector(Art.FRandRange(-610.f,610.f),Art.FRandRange(-610.f,610.f),0);
                        break;
                    }
                }
                if(Candidate.SizeSquared2D()<2820.*2820.)continue;
            }
            if(Physics::Place(F,*this,K,Candidate,Near))break;
        }
    }
}
void FRun::Clear()
{
    // Unbroken machines still belong to F.Supplies and are removed there.
    for(auto& M:Machines)if(M.Broken)if(auto* Actor=M.Parent.Get())Actor->Destroy();
    *this=FRun{};
}
const TCHAR* FRun::Caption(AActor* Actor)const
{
    if(!Actor)return nullptr;
    for(const auto& M:Machines)if(!M.Broken&&M.Parent.Get()==Actor){
        if(M.Kind==EKind::Jack)return TEXT("RAM JACK   /   SHOVE");
        if(M.Kind==EKind::Bell)return TEXT("RIME BELL   /   PULL");
        return TEXT("ARC REEL   /   BANK");
    }
    return nullptr;
}
int FRun::BladeTarget(AField& F,FVector Origin,FVector Direction,float ReachCM,double SwingCos)const
{
    if(Machines.IsEmpty()||F.Dead||F.Menu||F.Clear||F.HP<=0||!F.Ready||F.Wait>0)return INDEX_NONE;
    int Best=INDEX_NONE;double Closest=DBL_MAX;
    for(const auto& M:Machines){
        if(M.Broken||!M.Parent.IsValid())continue;
        const FVector Point=M.Source+Physics::Up(M.Kind==EKind::Reel?84:M.Kind==EKind::Jack?61:73);
        const auto Span=Point-Origin;
        const double Dist=Span.Length();
        if(Dist<=1.)continue;
        const auto Aim=Span/Dist;
        const double Dot=Direction|Aim;
        if(!InStroke(Dist,Dot,ReachCM,SwingCos))continue;
        const double Score=Dist*.37+(1.-Dot)*1250.;
        if(Score>=Closest||!FluxContact::Path(&F,Origin,Point)||F.Squad.PanelHit(Origin,Aim,float(Dist))>=0)continue;
        const int Candidate=F.Supplies.IndexOfByPredicate([&](const FSupply& S){return S.Actor==M.Parent.Get();});
        if(Candidate==INDEX_NONE)continue;
        Closest=Score;Best=Candidate;
    }
    return Best;
}
bool FRun::Swing(AField& F,FVector Origin,FVector Direction,float ReachCM,double SwingCos,int Item,bool Heavy)
{
    const int I=BladeTarget(F,Origin,Direction,ReachCM,SwingCos);
    if(!F.P||!F.Supplies.IsValidIndex(I)||!EdgeLaw::Valid(Item))return false;
    const auto Point=F.Supplies[I].Pos+Physics::Up(F.Supplies[I].Height());
    if(!Burst(F,I,F.P->Equipped,Heavy))return false;
    FluxWorldSound(F.GetWorld(),EdgeLaw::Sound(EdgeLaw::Family(Item),false)+2+int(Heavy),Point,Heavy?.61f:.48f,1850);
    if(F.Tune[6]>.5f)F.Shock=FMath::Max(F.Shock,Heavy?.27f:.11f);
    return true;
}
bool FRun::Burst(AField& F,int Index,int Gun,bool Heavy)
{
    if(!F.Supplies.IsValidIndex(Index))return true;
    const auto& S=F.Supplies[Index];
    if(S.Type<0||S.Type>2||Machines.IsEmpty()||!IsValid(S.Actor))return false;
    auto* M=Machines.FindByPredicate([&](const FMachine& X){return !X.Broken&&X.Parent.Get()==S.Actor;});
    if(!M)return false;
    if(!F.P||!F.Ready||F.Menu||F.Dead||F.Clear||F.HP<=0)return true;
    M->OriginGun=Gun>=0&&Gun<F.P->GunCount()?Gun:F.P->Equipped;
    M->Grade=Loss(F.P->Wave);
    M->Live=M->Broken=true;M->Clock=0;
    M->Heavy=Heavy;M->Velocity=LaunchSpeed(M->Kind,Heavy);
    M->Heading=(M->Source-F.GetActorLocation()).GetSafeNormal2D();
    if(M->Heading.IsNearlyZero())M->Heading=F.GetControlRotation().Vector().GetSafeNormal2D();
    if(M->Heading.IsNearlyZero())M->Heading=FVector::ForwardVector;
    // Remove the contact volume synchronously. Apply forces later, after
    // the weapon or projectile loop releases its current hostile reference.
    F.Supplies.RemoveAtSwap(Index);++Activated;
    Split(F,*M);return true;
}
void FRun::Tick(AField& F,float Dt)
{
    if(Machines.IsEmpty()||!F.P||!F.Ready||F.Menu||F.Dead||F.Clear||F.HP<=0||!(Dt>0))return;
    Clatter-=Dt;Slam-=Dt;
    for(auto& M:Machines){
        if(!M.Parent.IsValid())continue;
        if(!M.Broken){Idle(F,M);continue;}
        M.Clock+=Dt;
        if(M.Live){
            if(M.Kind==EKind::Bell)Physics::Toll(F,*this,M);
            else Physics::Roll(F,*this,M,Dt);
            if(!M.Live)++Impacts;
        }
        Fragments(F,*this,M,Dt);
        if(!M.Parent.IsValid())++Broken;
    }
    for(int I=Shoves.Num()-1;I>=0;--I)
        if(!Physics::Resolve(F,*this,Shoves[I],Dt))Shoves.RemoveAtSwap(I,EAllowShrinking::No);
}
}

