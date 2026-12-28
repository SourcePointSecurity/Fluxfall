#include "Caravan.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "CaravanLoot.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FluxContact
{
bool Path(AField*,FVector,FVector);
bool GroundPath(AField*,FVector,FVector);
}

namespace Caravan
{
namespace Courier
{
bool District(const AField& F)
{
    if(!F.P||F.P->JourneyId!=1||F.P->Wave<5)return false;
    const bool Ordinary=F.Trek.Mode(F)&&!F.HasBoss&&!F.Vigil.Active&&!F.Summit.Active()&&
        !F.Dungeon.Active()&&!F.Lantern.Active()&&!F.Estuary.Active()&&!F.Opera.Active()&&
        !F.Passage.Active()&&!F.Redoubt.Active()&&F.Trek.Room==F.P->Wave&&!F.Trek.Pending;
    return Allowed(F.P->JourneyId,F.P->Wave,Ordinary,Driftbound::Signed(*F.P));
}
bool Busy(const AField& F)
{
    return F.Rescue.Run.Escort()||F.Skiff.IsRunning()||F.Foundry.Heat.Work();
}

void Cancel(FHostile& B,float Delay)
{
    B.Door.Aiming=B.RearTell=false;
    B.Wind=B.Readiness=B.Caravan.Tell=0;
    B.Attack=FMath::Max(B.Attack,Delay);
}
FVector Point(const FHostile& B,int Side)
{
    const auto Axis=(B.Lock-B.Pos).GetSafeNormal2D();
    const FVector Lateral(-Axis.Y,Axis.X,0.);
    if(B.Caravan.Kind==Tollhorn)return B.Lock+Lateral*(Side?108.:-108.);
    if(B.Caravan.Kind==Caskguard)return Side?B.Lock+Axis*340.:B.Lock;
    return B.Lock+Lateral*(Side?-42.:42.);
}
// A wall immediately in front of the muzzle must stop the attack even
// when the authored emitter extends through it.
bool SectorClear(AField& F,const FHostile& B,int Side,FVector& Port,FVector& Aim)
{
    Aim=Point(B,Side);
    Port=CaravanVisual::Tip(B,Side);
    if(Port.ContainsNaN()||!FluxContact::Path(&F,B.At(119),Port))return false;
    if(B.Caravan.Kind==Waxwing)
        return (Aim-Port).SizeSquared()>55.*55.&&FluxContact::Path(&F,Port,Aim);
    const auto Floor=F.Nav.OnFloor(Aim);
    if(!F.Nav.Walkable(Floor)||FMath::Abs(Floor.Z-(B.Lock.Z-88.))>126.)return false;
    const auto Origin=F.Nav.OnFloor(B.Lock);
    if(!FluxContact::GroundPath(&F,Origin,Floor))return false;
    if(B.Caravan.Kind==Tollhorn&&!FluxContact::GroundPath(&F,B.Pos,Floor))return false;
    // Zone() projects downward. Never let an opening in a catwalk move a
    // warning to an unsuspecting player on the floor below.
    if(Floor.Z>32.)
    {
        FHitResult Deck;
        if(!F.GetWorld()->LineTraceSingleByChannel(Deck,Floor+FVector(0,0,38),Floor-FVector(0,0,26),
           ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))||Deck.bStartPenetrating||
           FMath::Abs(Deck.ImpactPoint.Z-Floor.Z)>25.)return false;
    }
    Aim=Floor+FVector(0,0,30);
    return FluxContact::Path(&F,Port,Aim)&&FluxContact::Path(&F,B.At(119),Aim);
}
}

bool Recruit(AField& F,FHostile& B,int Override)
{
    int K=None;
#if !UE_BUILD_SHIPPING
    if(F.Test&&F.TrialMode&&Override>=111&&Override<=113)K=Override-110;
#endif
    if(!K)
    {
        if(Override>=0||!Courier::District(F)||!F.BossPending||B.Variant||B.Patrol.Kind||
           Wildhunt::New(B.Type)||B.Boss()||!F.Ready||F.HP<=0||F.Dead||F.Clear)return false;
        K=F.Convoy.Request(uint32(F.P->CampaignSeed),F.P->Wave,F.Left);
        if(!K||Courier::Busy(F)||FVector::DistSquared2D(F.GetActorLocation(),B.Pos)<1450.*1450.||
           !F.Nav.Connected(B.Pos)||F.Bots.ContainsByPredicate([](const FHostile& Other)
           {return Other.Caravan.Kind!=0||Other.Patrol.Kind!=0;}))return false;
    }

    // Preserve all rolled recruitment data on missing art. No RNG consumption
    // and no extra contacts added to the encounter.
    const int Previous=B.Type;
    const float Lift=B.Lift,Scale=B.Scale;
    B.Caravan.Kind=K;B.Caravan.Room=F.P->Wave;
    B.Type=Host(K);B.Scale=K==Tollhorn?1.1f:K==Waxwing?1.f:.98f;
    B.Lift=K==Waxwing?85.f:0.f;
    B.Actor->SetActorScale3D(FVector(B.Scale));
    if(!CaravanVisual::Bind(F,B))
    {
        B.Caravan={};B.CaravanRig.Reset();B.Type=Previous;B.Lift=Lift;B.Scale=Scale;
        B.Actor->SetActorScale3D(FVector(Scale));
        B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,180,0));
        return false;
    }
    if(Override<0)F.Convoy.Admit(F.P->Wave,F.Left);
    B.HP=B.Max=Life(K)*(1+.088f*(F.P->Wave-1)+.055f*FMath::Max(0,F.P->Wave-15));
    B.Attack=FMath::Max(1.16f,B.Attack);
    B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
    CaravanVisual::Pose(F,B,0,0);
    return true;
}

void Intro(AField& F)
{
    F.Convoy.QuietUntil=F.Age+2.6f;
    for(auto& B:F.Bots)if(B.Caravan.Kind)Courier::Cancel(B,2.6f);
}

bool MayTell(const AField& F,const FHostile& B)
{
    return F.Age>=F.Convoy.QuietUntil&&B.Disrupt<=0&&F.Bind<=0&&F.SinceHit>.38f&&F.Zones.IsEmpty();
}
void Start(AField& F,FHostile& B)
{
    const int K=B.Caravan.Kind;
    B.Caravan.Raise();
    B.Wind=B.WindMax=FMath::Max(B.WindMax,Prepare(K));
    B.Lock=F.GetActorLocation();
    FluxWorldSound(F.GetWorld(),760+2*(K-1),B.At(123),.59f,3600);
}

void Cue(AField& F,FHostile& B,float Before)
{
    B.Caravan.Tick(0,B.Wind,B.WindMax);
    // Two previews, no lingering damaging actor until the release.
    if(!((Before>=.84f*B.WindMax&&B.Wind<.84f*B.WindMax)||
         (Before>=.34f*B.WindMax&&B.Wind<.34f*B.WindMax)))return;
    for(int Side=0;Side<2;++Side)
    {
        FVector From,To;
        if(!Courier::SectorClear(F,B,Side,From,To))continue;
        const auto D=(To-From).GetSafeNormal();
        const auto N=FMath::Min(225.,(To-From).Size()*.58);
        F.TraceLight(From,From+D*N,0,2.6f,.13f);
        if(B.Caravan.Kind!=Waxwing)
        {
            const auto Center=To-FVector(0,0,19);
            for(int I=0;I<4;++I)
            {
                const auto V=FVector::ForwardVector.RotateAngleAxis(90.*I,FVector::UpVector);
                F.TraceLight(Center+V*24.,Center+V*54.,0,3.f,.14f);
            }
        }
    }
}

void Attack(AField& F,FHostile& B)
{
    const int K=B.Caravan.Kind;
    if(B.Caravan.Tell<=0)return;
    B.Caravan.Tell=0;B.Attack=Recovery(K);
    if(F.Dead||F.Clear||F.HP<=0||B.Disrupt>0||B.Stun>0||F.Age<F.Convoy.QuietUntil||
       !FluxContact::Path(&F,B.At(119),F.GetActorLocation()))return;
    int Count=0;
    for(int Side=0;Side<2;++Side)
    {
        FVector From,To;
        if(!Courier::SectorClear(F,B,Side,From,To))continue;
        if(K==Waxwing)
        {
            F.Bolt(From,To,1010,Impact(K));
            const auto Wing=From+(To-From).RotateAngleAxis(Side?16.:-16.,FVector::UpVector);
            F.Bolt(From,Wing,935,Impact(K));
        }
        else
        {
            F.Zone(To,Radius(K),Impact(K),Fuse(K));
            F.TraceLight(From,To,0,3,.14f);
        }
        ++Count;
    }
    if(!Count)return;
    ++B.Pattern;B.Caravan.Strike=1;B.Strike=.34f;
    FluxWorldSound(F.GetWorld(),761+2*(K-1),B.At(116),.62f,3800);
}

void Wound(AField& F,FHostile& B,float Damage,bool Crit)
{
    if(B.Wind<=0||!B.Caravan.Contact(Damage,B.Max,Crit,B.Stun>0||B.Disrupt>0))return;
    Courier::Cancel(B,1.64f);
    B.Stun=FMath::Max(B.Stun,.95f);
    const auto Eye=B.At(164);
    FluxWorldSound(F.GetWorld(),766,Eye,.62f,3600);
    for(int I=0;I<6;++I)
    {
        const FVector D=FVector(1,0,.28).RotateAngleAxis(I*60.,FVector::UpVector);
        F.Particle(Eye+D*20.,D*205.,FVector(13,3,3),.2f,true);
    }
}
void Step(AField& F,FHostile& B,float Dt)
{
    B.Caravan.Tick(Dt,B.Wind,B.WindMax);
    if(B.Wind>0&&(B.Stun>0||B.Disrupt>0))Wound(F,B,0,false);
}
FString Claim(AField& F,const FUnit& Unit)
{
    if(!Courier::District(F)||!F.Ready||F.Dead||F.HP<=0||F.Clear||F.P->ReadOnly())return {};
    const int Before=F.P->CaravanPaid;
    const auto* Expected=CaravanLoot::Preview(F,Unit.Kind);
    if(!Expected||!Pay(*F.P,Unit))return {};
    // This runs after the stock kill and its weapon refund. Marked loot
    // and stamp share the existing deferred save and retry boundary.
    const bool Alloy=FCString::Stricmp(Expected,TEXT("Alloy"))==0;
    const auto Result=CaravanLoot::Claim(F,Unit.Kind);
    if(Result.IsEmpty()){F.P->CaravanPaid=Before;return {};}
    if(Alloy)FluxSoundAtGain(F.GetWorld(),767,.65f);
    F.SavePending=true;
    return FString(TEXT("HUNT   /   "))+Result;
}
FString Header(const AField& F,const FHostile& B)
{
    const int K=B.Caravan.Kind;
    const auto* Name=K==Tollhorn?TEXT("TOLLHORN"):K==Waxwing?TEXT("WAXWING"):TEXT("CASKGUARD");
    const auto* Drop=CaravanLoot::Preview(F,K);
    return Drop?FString::Printf(TEXT("%s   /   %s"),Name,Drop):FString(Name);
}
const TCHAR* Prompt(const FHostile& B,bool Paid)
{
    if(B.Wind>0)return B.Caravan.Pressure>0.f?TEXT("Keep firing or stun"):TEXT("Hit crest or deal 30%");
    if(B.Caravan.Broken>0)return Paid?TEXT("Interrupted"):TEXT("Exposed   /   Finish");
    if(B.Caravan.Earned&&!Paid)return TEXT("Exposed   /   Finish");
    if(Paid)return B.Caravan.Kind==Tollhorn?TEXT("Step back"):B.Caravan.Kind==Waxwing?TEXT("Break sight"):TEXT("Dodge sideways");
    return TEXT("Interrupt, then defeat");
}
}
