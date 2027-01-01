#include "Outlands.h"
#include "OutlandsPrivate.h"
#include "Field.h"
#include "AudioFX.h"
#include "FarSound.h"
#include "Highcourt.h"
#include "BreadcrumbPath.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Outland
{
namespace Director
{
#include "OutlandsCraft.inl"
static void Award(AField& F,int32 XP,int32 Alloy)
{
    UFluxSave& P=*F.P;
    const int32 Before=P.Level;
    P.GrantAlloy(Alloy);
    P.AwardMastery(XP);
    TrainDock(F,XP);
    P.XP+=XP;
    while(P.Level<100000000&&P.XP>=P.NextXP())
    {
        P.XP-=P.NextXP();
        ++P.Level;
    }
    if(P.Level!=Before)F.Waymarks.Earn(F,Before,false);
    F.SavePending=true;
}
static void Announce(FState& S,const FString& Text,float Time=3.3f)
{
    S.Receipt=Text;
    S.Notice=Time;
}
static void Glow(AField& F,FState& S,int32 I)
{
    if(auto* M=S.Marker[I].Halo.Get();M&&F.Paints.IsValidIndex(4))
        M->SetMaterial(0,F.Paints[4]);
    const FVector At=S.Marker[I].Pos+FVector(0,0,78);
    F.Flare(At,FLinearColor(.15f,1.8f,1.4f),175.f,.56f,2,2.1f,true);
    FluxWorldSound(F.GetWorld(),FarSound::Site(int(S.Kind)),At,.59f,6000);
}

static void Bank(AField& F,FState& S,int32 I)
{
    if(!Available(S.Kind,S.Task,I))return;
    S.Task=Complete(S.Kind,S.Task,I);
    F.P->OutlandsJobs[S.Site]=S.Task;
    const bool Win=S.Kind==EJob::Race&&S.Task==7&&S.Race>0.f;
    const int32 XP=35+5*Risk(S.Site);
    Award(F,XP,Win?48:8);
    Glow(F,S,I);
    if(S.Marked==I)S.Marked=INDEX_NONE;
    S.Point=INDEX_NONE;
    S.Hold=0.f;
    S.LastGoal=INDEX_NONE;
    S.Ledger=0;
    // Signal a possible firing lane before the player has run past it.
    S.Breath=S.Site==Home&&F.P->Wave==1&&F.P->OutlandsCycle==0&&!S.TriedRail?.25f:.9f;
    F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*.09f);
    Announce(S,Win?TEXT("Ahead of the flood   /   +40 bonus Alloy"):
        FString::Printf(TEXT("%s   /   %d of 3   +%d XP"),JobName(S.Kind),CountPins(S.Task),XP));
    if(S.Task==7)
    {
        if(auto* Drone=S.Drone.Get())Drone->Destroy();
        S.Drone.Reset();
        S.Marked=INDEX_NONE;
        S.Hold=0.f;
        S.Breath=5.f;
    }
}

static void CacheReward(AField& F,FState& S)
{
    if(S.Paid(F.P->OutlandsSalvage))return;
    F.P->OutlandsSalvage|=Bit(S.Site);
    if(auto* A=S.Marker[Cache].Actor.Get())A->Destroy();
    const int32 Drop=F.P->RollLoot(true,VaultTrail::ESource::Cache);
    if(Drop>=0)F.Prize(Drop,S.Marker[Cache].Pos+FVector(0,0,88));
    if(S.Marked==Cache)S.Marked=INDEX_NONE;
    const bool Bonus=S.Freight.Sealed();
    Award(F,Bonus?145:60,Bonus?70:25);
    F.HP=FMath::Min(F.P->MaxHP(),F.HP+F.P->MaxHP()*.4f);
    FluxSoundAtGain(F.GetWorld(),FarSound::Hidden,.71f);
    Announce(S,Bonus?TEXT("Cache and cargo   /   +145 XP   +70 Alloy"):TEXT("Found a hidden cache   /   +60 XP   +25 Alloy"));
}

static FHostile* Find(AField& F,const FState& S)
{
    if(!S.Leader.IsValid())return nullptr;
    return F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==S.Leader.Get()&&B.HP>0;});
}

static FHostile& Spawn(AField& F,const FState& S,int32 Type,float Mult=1.f)
{
    // Let all normal rigs, weak points, weapon awards and mastery credit be
    // bound by the same dispatch as the other journeys. Outlands owns pacing.
    F.AddBot(Type);
    auto& Unit=F.Bots.Last();
    F.Left=0;
    F.BossPending=false;
    Unit.Max*=Mult*(1.f+.058f*Risk(S.Site));
    Unit.HP=Unit.Max;
    return Unit;
}

#include "OutlandsFreight.inl"
#include "OutlandsPicket.inl"

static void Patrol(AField& F,FState& S,bool Rush)
{
    const int32 Danger=Risk(S.Site);
    if(!Rush)
    {
        if(S.Call.Live())return;
        static const bool ClassicPatrol=FParse::Param(FCommandLine::Get(),TEXT("ClassicOutlandsPatrol"));
        if(!ClassicPatrol&&PicketStart(F,S))return;
    }
    const int32 Cap=FMath::Min(11,4+Danger+int32(Rush)*2);
    if(F.Bots.Num()>=Cap)return;
    const int32 Class=(S.Site+F.P->OutlandsCycle)%5;
    constexpr int32 Teams[][5]={
        {1,3,0,10,8},{1,7,4,15,9},{3,8,1,2,17},{0,1,2,16,18},{1,4,9,20,19}};
    const int32 N=FMath::Min(Cap-F.Bots.Num(),Rush?2+Danger/2:1+int32(Danger>=2)+F.Dice.RandRange(0,1));
    // Offer one real low wall after the first or second checkpoint.
    // The patrol budget and the player's chosen destination stay intact.
    FFiringLane Lane;
    if(!S.TriedRail&&!Rush&&S.Site==Home&&F.P->Wave==1&&F.P->OutlandsCycle==0&&CountPins(S.Task)>0&&CountPins(S.Task)<3)
    {
        // A poor approach leaves the next lamp eligible for a second look.
        const int32 Pin=ActivePin(F,S);
        if(Pin>=0&&Pin<3)Lane=FiringLane(F,Destination(F,S,Pin));
        S.TriedRail=Lane.Found();
    }
    for(int32 I=0;I<N;++I)
    {
        int32 Type=Teams[Class][F.Dice.RandRange(0,F.P->Wave<=2&&Danger==0?2:4)];
        if(S.Site==Home&&F.P->Wave==1&&S.Ticket==INDEX_NONE)Type=I==0?1:0;
        if(Type==10&&F.Bots.IsEmpty())Type=1;
        const bool Teaching=I==0&&Lane.Found();
        if(Lane.Found()&&I==1&&CountPins(S.Task)==2)Type=3;
        auto& Unit=Spawn(F,S,Teaching?1:Type,Teaching?1.35f:1.f);
        if(Teaching)
        {
            Unit.Pos=Unit.Prev=Lane.Threat;
            const double Trip=FVector::Dist2D(F.GetActorLocation(),Lane.Approach)+FVector::Dist2D(Lane.Approach,Lane.Seat);
            Unit.Attack=FMath::Max(Unit.Attack,FMath::Clamp(float(Trip/600.)+1.05f,2.75f,7.25f));
            if(Unit.Actor)Unit.Actor->SetActorLocation(Unit.At(85));
            F.Flare(Unit.At(92),FLinearColor(.95f,.46f,.10f),125,.61f,1,1.45f);
            S.RailPatrol=Unit.Actor;
            S.RailSeat=Lane.Seat;
            S.RailFacing=Lane.Facing;
            const auto Post=F.Nav.OnFloor(Lane.Seat+(Lane.Threat-Lane.Seat).GetSafeNormal2D()*1540.);
            S.RailPost=F.Nav.Connected(Post)&&FBreadcrumbPath::Straight(F.Nav,Lane.Threat,Post)?Post:Lane.Threat;
            S.RailApproach=Lane.Approach;
            S.RailDuty=11.f;
            S.RailHint=8.5f;
        }
    }
    S.Ticket=F.P->Kills;
}

// Stormreach has a second source of pressure. The beacon locks a spot on
// the street three seconds before its volley. A player can keep moving,
// intercept the projectiles, or put solid cover between them and the beacon.
static void Squall(AField& F,FState& S,float Dt)
{
    if(S.Site<Shore||S.Paid(F.P->OutlandsTaken)||S.BossUp||S.Task==7)
    {
        S.Front=INDEX_NONE;
        return;
    }
    S.Squall-=Dt;
    if(S.Squall<=3.f&&S.Front<0)
    {
        const FVector Here=F.GetActorLocation();
        const int32 First=F.Dice.RandRange(0,3);
        const auto Query=FCollisionQueryParams(NAME_None,false,&F);
        for(int32 I=0;I<4;++I)
        {
            const int32 Side=(First+I)%4;
            const FVector Into=FRotator(0,90.*Side,0).Vector();
            const FVector From=Here+FVector(0,0,16.);
            const FVector Goal=From+Into*1900.;
            FHitResult Cut;
            const bool Block=F.GetWorld()->LineTraceSingleByChannel(Cut,From,Goal,ECC_Visibility,Query);
            if(Block&&Cut.Distance<940.)continue;
            S.Front=Side;
            S.StormAnchor=Block?Cut.ImpactPoint-Into*57.:Goal;
            S.StormLock=Here;
            F.Flare(S.StormAnchor,FLinearColor(.24f,.91f,1.8f),114.f,2.95f,1,.36f);
            FluxWorldSound(F.GetWorld(),FarSound::StormTell,S.StormAnchor,.45f,4000);
            break;
        }
        if(S.Front<0)S.Squall=10.f;
    }
    if(S.Squall>0.f||S.Front<0)return;
    const FVector Across=FRotator(0,90.*(S.Front+1),0).Vector();
    for(int32 I=-2;I<=2;++I)
        F.Bolt(S.StormAnchor,S.StormLock+Across*(I*265.),1120.f,9.f);
    FluxWorldSound(F.GetWorld(),FarSound::StormHit,S.StormAnchor,.59f,4800);
    S.Front=INDEX_NONE;
    S.Squall=F.Dice.FRandRange(17.f,22.f);
}

static void StartGuardian(AField& F,FState& S)
{
    if(S.BossUp)return;
    S.Challenge=S.Site==Home&&Stronghold(*F.P);
    F.HasBoss=Risk(S.Site)>=2||S.Challenge;
    F.BossType=S.Challenge?32:BossAt(*F.P,S.Site);
    auto& Enemy=Spawn(F,S,F.BossType,S.Challenge?1.38f:1.f);
    S.Leader=Enemy.Actor;
    S.BossUp=true;
    S.Phase=0;
    S.NextPulse=5.f;
    S.Hold=0.f;
    S.Hunted=INDEX_NONE;
    S.Marked=INDEX_NONE;
    F.HP=FMath::Min(F.P->MaxHP(),F.HP+.25f*F.P->MaxHP());
    const float Share=GuardShare(Neighbors(S.Site,F.P->OutlandsTaken),Watch(S.Site,F.P->OutlandsTaken,F.P->OutlandsRivals));
    F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*Share);
    Announce(S,Highcourt::Name(Enemy)+TEXT("   /   Guardian awake"));
    FluxSoundAtGain(F.GetWorld(),FarSound::Awaken,.61f);
}

static void RaiseClaim(AField& F,FState& S);
static void DistrictWon(AField& F,FState& S)
{
    const bool Last=S.Challenge;
    S.BossUp=false;
    S.Challenge=false;
    S.Leader.Reset();
    F.Left=0;
    F.HasBoss=false;
    F.BossPending=false;
    S.Marked=INDEX_NONE;
    S.Breath=20.f;
    if(Last)
    {
        if(!Stronghold(*F.P))return;
        F.P->OutlandsJobs[Home]=0;
        S.Task=0;
    }
    else
    {
        if(S.Paid(F.P->OutlandsTaken))return;
        F.P->OutlandsTaken|=Bit(S.Site);
        F.P->OutlandsSeen|=Bit(S.Site);
        F.P->OutlandsJobs[S.Site]=7;
        S.Task=7;
    }
    RaiseClaim(F,S);
    const int32 Grant=Last?750:120+30*Risk(S.Site);
    Award(F,Grant,Last?240:30+7*Risk(S.Site));
    const int32 Drop=F.P->Advance();
    if(Drop>=0)F.Prize(Drop,F.GetActorLocation());
    Glow(F,S,Depot);
    DockShift(F,S);
    F.HP=F.P->MaxHP();
    F.FillMag();
    FluxSoundAtGain(F.GetWorld(),Last?FarSound::SavedHarbor:FarSound::Secured,.7f);
    S.GuardTime=8.f;
    S.NextPulse=0.f;
    Announce(S,Last?(F.P->OutlandsCycle<LastCycle?TEXT("The harbor is safe   /   New region available on the map"):
        TEXT("The last harbor is safe   /   All regions secured")):
        Stronghold(*F.P)?FString::Printf(TEXT("All 50 districts lit   /   Return to %s"),AreaName(Home,S.Reach)):
        Lines::CanCollect(S.Site,F.P->OutlandsLines,F.P->OutlandsTaken)?TEXT("Lantern Line open   /   Map   /   District   /   Select D"):
        FString::Printf(TEXT("%s secured   /   +%d XP   /   Fast travel open"),AreaName(S.Site,S.Reach),Grant),6.4f);
    F.Store();
    F.SavePending=false;
}

static void Surge(AField& F,FState& S,FVector Origin)
{
    TGuardValue<bool> Charge(F.Opening.Siege.FromBoss,true);
    const auto Player=F.GetActorLocation();
    const FVector In=(Player-Origin).GetSafeNormal2D();
    const FVector Side=FVector::CrossProduct(FVector::UpVector,In);
    const int32 Form=S.Challenge?(S.Ledger++%4):S.Site==0?0:S.Site==4?1:S.Site==20?2:S.Site==24?3:
        (S.Site+F.P->OutlandsCycle)%4;
    if(Form==0)
    {
        for(int32 I=-2;I<=2;++I)
            F.Bolt(Origin,Origin+(Player-Origin).RotateAngleAxis(I*9.,FVector::UpVector),1000.f,12.f);
        Announce(S,TEXT("Shrapnel fan   /   Get behind cover"),1.7f);
    }
    else if(Form==1)
    {
        for(int32 I=-2;I<=2;++I)F.Zone(Player+In*(375.*I),215.f,22.f,1.36f+.09f*I);
        Announce(S,TEXT("Burn line   /   Step sideways"),1.7f);
    }
    else if(Form==2)
    {
        for(int32 I=0;I<6;++I)
            F.Zone(Player+Side.RotateAngleAxis(60.*I,FVector::UpVector)*540.,212.f,22.f,1.46f);
        Announce(S,TEXT("Hollow ring   /   Hold the center or escape"),1.7f);
    }
    else
    {
        const FVector Ahead=F.GetVelocity().GetClampedToMaxSize2D(480.);
        F.Zone(Player,297.f,22.f,1.25f);
        F.Zone(Player+Ahead*1.5,320.f,25.f,1.89f);
        Announce(S,TEXT("Twin strikes   /   Change direction"),1.8f);
    }
}
static void Guardian(AField& F,FState& S,float Dt)
{
    auto* Enemy=Find(F,S);
    if(!Enemy){DistrictWon(F,S);return;}
    const FVector Origin=Enemy->At(120);
    const float Fraction=Enemy->HP/FMath::Max(1.f,Enemy->Max);
    const int32 Phase=Fraction<.34f?2:Fraction<.68f?1:0;
    if(Phase>S.Phase)
    {
        S.Phase=Phase;
        S.NextPulse=1.9f;
        if(Risk(S.Site)>=2||S.Challenge)Patrol(F,S,true);
        Announce(S,FString::Printf(TEXT("Guardian   /   Phase %d"),Phase+1),1.7f);
    }
    S.NextPulse-=Dt;
    if(S.NextPulse<=0.f&&S.Phase>0&&(Risk(S.Site)>0||S.Challenge))
    {
        Surge(F,S,Origin);
        S.NextPulse=S.Challenge?6.1f:S.Phase==1?10.f:8.f;
    }
}
static bool Close(const FVector& P,const FVector& Feet,double Radius)
{
    return FVector::DistSquared2D(P,Feet)<Radius*Radius&&FMath::Abs(P.Z-Feet.Z)<125.;
}

#include "OutlandsWave.inl"
#include "OutlandsRival.inl"
#include "OutlandsDispatch.inl"

static void Escort(AField& F,FState& S,float Dt,FVector Feet)
{
    const int32 I=NextTask(S.Task);
    auto* A=S.Drone.Get();
    if(!A||I<0||I>=3||!S.Guide)return;
    const FVector Goal=S.Marker[I].Pos;
    S.DroneMoving=FVector::DistSquared2D(Feet,S.DronePos)<1200.*1200.;
    if(S.DroneMoving)
    {
        RouteTo(F,S,I);
        FVector Dir=S.Guide->Direction(S.DronePos);
        if(FVector::DistSquared2D(S.DronePos,Goal)<125.*125.)Dir=(Goal-S.DronePos).GetSafeNormal2D();
        const FVector Advance=S.DronePos+Dir*(Dt*404.);
        if(!Dir.IsNearlyZero()&&F.Nav.Walkable(Advance))
        {
            S.DronePos=F.Nav.OnFloor(Advance);
            A->SetActorRotation(Dir.Rotation());
            S.Stall=0.f;
        }
        else
        {
            // Project a displaced drone to a reachable grid center. The
            // escort never jumps an occluding wall to catch up to its pilot.
            S.Stall+=Dt;
            if(S.Stall>1.2f)
            {
                const int32 Node=S.Guide->ProjectTarget(S.DronePos);
                if(Node>=0)S.DronePos=S.Guide->Site(Node);
                S.Stall=0;
            }
        }
    }
    A->SetActorLocation(S.DronePos+FVector(0,0,147.+8.*FMath::Sin(F.Age*3.2f)));
    if(Close(Goal,S.DronePos,180.))Bank(F,S,I);
}
static void JobStep(AField& F,FState& S,float Dt,FVector Feet)
{
    if(S.Kind==EJob::Courier){Escort(F,S,Dt,Feet);return;}
    if(S.Kind==EJob::Race&&S.Task)S.Race=FMath::Max(0.f,S.Race-Dt);
    if(S.Kind==EJob::Rescue&&S.Loaded)
    {
        if(S.Point<0||S.Point>=3){S.Loaded=false;return;}
        if(auto* A=S.Goods[S.Point].Get())
        {
            const FRotator Yaw(0,F.GetControlRotation().Yaw,0);
            A->SetActorLocationAndRotation(Feet+Yaw.RotateVector(FVector(-43,-83,110+5.*FMath::Sin(F.Age*3.f))),Yaw);
            A->SetActorScale3D(FVector(.44));
        }
        if(Close(S.Marker[Depot].Pos,Feet,306.))
        {
            if(auto* A=S.Goods[S.Point].Get())A->Destroy();
            S.Loaded=false;
            Bank(F,S,S.Point);
        }
        return;
    }
    if(S.Kind==EJob::Hunt&&S.Hunted>=0)
    {
        if(!Find(F,S))
        {
            const int32 Target=S.Hunted;
            S.Hunted=INDEX_NONE;
            S.Leader.Reset();
            Bank(F,S,Target);
        }
        return;
    }
    bool Charging=false;
    for(int32 I=0;I<3;++I)
    {
        if(!Available(S.Kind,S.Task,I))continue;
        const FVector P=S.Marker[I].Pos;
        if(S.Kind==EJob::Break)
        {
            if(!S.Goods[I].IsValid())Bank(F,S,I);
            continue;
        }
        bool Ready=Close(P,Feet,Radius(S.Kind));
        if(S.Kind==EJob::Scan)
        {
            const FVector Eye=F.Eye->GetComponentLocation();
            const FVector At=P+FVector(0,0,135);
            const FVector Gap=At-Eye;
            Ready=F.Aim>.45f&&Gap.SizeSquared()<=3600.*3600.&&
                (Gap.GetSafeNormal()|F.GetControlRotation().Vector())>.984&&
                !F.GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
        }
        if(S.Kind==EJob::Hunt)
        {
            if(FVector::DistSquared2D(P,Feet)>1780.*1780.)continue;
            auto& Captain=Spawn(F,S,((S.Site+I)%2)?7:15,1.65f);
            Captain.Pos=Captain.Prev=P;
            Captain.Actor->SetActorLocation(Captain.At(85));
            S.Leader=Captain.Actor;
            S.Hunted=I;
            Announce(S,FString::Printf(TEXT("Captain %d is on the move"),I+1));
            return;
        }
        if(!Ready)continue;
        if(S.Point!=I){S.Point=I;S.Hold=0.f;S.Ledger=0;}
        if(S.Kind==EJob::Rescue)
        {
            S.Loaded=true;
            Announce(S,TEXT("Lifepod in tow   /   Return to the district dock"));
            return;
        }
        if(S.Kind==EJob::Race)
        {
            if(!S.Task)S.Race=55.f;
            Bank(F,S,I);
            return;
        }
        Charging=true;
        if(S.Kind==EJob::Hold&&S.Ledger==0)
        {
            S.Ledger=1;
            Patrol(F,S,true);
        }
        S.Hold+=Dt;
        if(S.Hold>=Channel(S.Kind))Bank(F,S,I);
        break;
    }
    if(!Charging)S.Hold=FMath::Max(0.f,S.Hold-Dt*1.45f);
    if(S.Hold>0.f&&S.Point>=0&&S.Point<3&&!S.Freight.Active()&&
        (S.Kind==EJob::Light||S.Kind==EJob::Scan||S.Kind==EJob::Hold))
        S.Link=Charging?ELink::Steady:ELink::Fading;
}
}

#if !UE_BUILD_SHIPPING
#include "OutlandsWaveTest.inl"
#endif

void UpdateDistrict(AField& F,FState& S,float Dt)
{
    using namespace Director;
    if(F.P->OutlandsJobs.Num()!=Sites||!F.Ready)return;
    if(!S.Started)
    {
        S.Started=true;
        const bool Familiar=S.Paid(F.P->OutlandsSeen);
        F.P->OutlandsSeen|=Bit(S.Site);
        F.SavePending=true;
        const int32 Help=Neighbors(S.Site,F.P->OutlandsTaken);
        const int32 Scouts=Watch(S.Site,F.P->OutlandsTaken,F.P->OutlandsRivals);
        const float LineGuard=Lines::Shield(S.Site,F.P->OutlandsLines);
        if(Help>0||LineGuard>0.f)F.Shield=FMath::Max(F.Shield,(GuardShare(Help,Scouts)+LineGuard)*F.P->MaxHP());
        Announce(S,S.Dispatch.Active()?DispatchTitle(S)+TEXT("   /   Reach the dock"):
            LineGuard>0.f?FString::Printf(TEXT("%s   /   +12%% line shield"),LineName(Lines::Route(S.Site))):
            Scouts>0?FString::Printf(TEXT("Shield from %d %s   /   %d reinforced"),Help,
                Help==1?TEXT("dock"):TEXT("docks"),Scouts):
            Help==1?TEXT("Shield from a neighboring district"):
            Help>0?FString::Printf(TEXT("Shield from %d neighboring districts"),Help):
            S.Paid(F.P->OutlandsTaken)?TEXT("Dock restored   /   Stand by the mast for resupply"):
            S.Site==Home&&!Familiar?TEXT("Follow the amber beacon   /   Open the map for routes"):
            FString::Printf(TEXT("%s    /    %s"),AreaName(S.Site,S.Reach),*S.Area),4.5f);
    }
    DockPower(F,S,Dt);
    S.TravelAge+=Dt;
    if(S.RailDuty>0.f)
    {
        S.RailDuty=FMath::Max(0.f,S.RailDuty-Dt);
        const bool Alive=S.RailPatrol.IsValid()&&F.Bots.ContainsByPredicate([&](const FHostile& B)
            {return B.Actor==S.RailPatrol.Get()&&B.HP>0.f;});
        if(!Alive||S.RailDuty<=0.f||S.Task==7||S.BossUp||S.Dispatch.Active())
        {
            S.RailDuty=0.f;
            S.RailPatrol.Reset();
        }
        S.RailHint=FMath::Max(0.f,S.RailHint-Dt);
        if(S.InCover||S.RailDuty<=0.f)S.RailHint=0.f;
        else if(S.RailHint>0.f&&FVector::DistSquared2D(S.RailApproach,S.RailSeat)>1.&&
            (FVector::DistSquared2D(F.GetActorLocation(),S.RailApproach)<130.*130.||
                FBreadcrumbPath::Straight(F.Nav,F.Nav.OnFloor(F.GetActorLocation()),S.RailSeat)))
            S.RailApproach=S.RailSeat;
    }
    DockShift(F,S);
    S.Notice=FMath::Max(0.f,S.Notice-Dt);
    S.GuardTime=FMath::Max(0.f,S.GuardTime-Dt);
    if(!S.Dispatch.Active())Squall(F,S,Dt);
    const FVector Feet=F.GetActorLocation()-FVector(0,0,92);
    S.Link=ELink::Off;
    DriveLights(F,S);
    FreightWatch(F,S,Dt);
    PicketStep(F,S,Dt);
    Flank(F,S,Dt);
    if(!S.Freight.Active()&&!S.Paid(F.P->OutlandsSalvage)&&Close(S.Marker[Cache].Pos,Feet,210.))CacheReward(F,S);
    if(S.Dispatch.Active())LineStep(F,S,Dt,Feet);
    else if(S.Swarm.Active())FightWave(F,S,Dt,Feet);
    else if(S.BossUp)Guardian(F,S,Dt);
    else if((!S.Paid(F.P->OutlandsTaken)&&S.Task==7)||(S.Site==Home&&Stronghold(*F.P)))
    {
        if(!S.Rival.Running&&!S.Freight.Active()&&Close(S.Marker[Depot].Pos,Feet,340.)&&S.GuardTime<=0.f)
        {
            S.Hold+=Dt;
            if(S.Hold>=1.35f)FirstWave(F,S);
        }
        else S.Hold=0.f;
    }
    else if(!S.Paid(F.P->OutlandsTaken))
    {
        JobStep(F,S,Dt,Feet);
        S.Breath-=Dt;
        if(S.Breath<=0.f&&S.Task!=7&&!S.Freight.Chasing())
        {
            Patrol(F,S,false);
            S.Breath=F.Dice.FRandRange(9.4f,14.2f)-Risk(S.Site)*.68f;
        }
    }
    // A restored dock is a permanent, quiet supply point, useful on the
    // return trip to a dangerous corner or before the final defense.
    else if(!S.Rival.Running&&Close(S.Marker[Depot].Pos,Feet,384.))
    {
        F.HP=FMath::Min(F.P->MaxHP(),F.HP+Dt*F.P->MaxHP()*.18f);
        if(F.Reload<=0.f&&F.Ammo<F.P->Magazine())F.FillMag();
    }
    if(!S.Dispatch.Active()&&!S.Swarm.Active()&&S.Claim>=0&&!S.BossUp&&!S.Freight.Active())RivalWatch(F,S,Dt,Feet);
    DockAerial(S,Dt);
    S.Current=ActivePin(F,S);
    if(S.Dispatch.Active()||S.Kind!=EJob::Courier||!S.Drone.IsValid()||(S.Current>=Depot&&!S.DroneMoving))RouteTo(F,S,S.Current);
    TrackStreet(F,S,Dt);
    F.Left=0;
    F.BossPending=false;
}
}
