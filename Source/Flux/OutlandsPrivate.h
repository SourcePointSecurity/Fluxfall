#pragma once
#include "Outlands.h"
#include "OutlandsRival.h"
#include "OutlandsPicket.h"
#include "OutlandsLines.h"
#include "OutlandsFeel.h"
#include "OutlandsWaves.h"
#include "OutlandsRoll.h"
#include "Arena.h"

class UFluxSave;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;

namespace Outland
{
constexpr int32 Depot=3, Cache=4, Gate=5, Beacons=9;
struct FFace
{
    FVector Point=FVector::ZeroVector,Normal=FVector::ZeroVector;
    double Height=0.;
    bool Good()const{return !Normal.IsNearlyZero();}
    bool Low()const{return Good()&&Height<136.;}
};
struct FCrossing
{
    FVector Path[4]{};
    float Age=-1.f;
    bool Active()const{return Age>=0.f;}
};
struct FMarker
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UStaticMeshComponent> Halo;
    TWeakObjectPtr<UProceduralMeshComponent> Drum,Dial,Crown,Finial;
    TWeakObjectPtr<UPointLightComponent> LocalLight;
    float Watts=0;
    bool Lit=false,CutAway=false,Detail=false;
    FVector Pos=FVector::ZeroVector;
};
struct FFreight
{
    enum class EPhase:uint8 { Idle,Watch,Run,Recovered,Missed };
    EPhase Phase=EPhase::Idle;
    TArray<FVector> Street;
    TWeakObjectPtr<AActor> Carrier,Escort;
    FVector Signal=FVector::ZeroVector;
    int32 Exit=INDEX_NONE,Next=1;
    float Clock=0.f,Total=0.f,Delay=0.f;
    bool Returning=false;
    bool Offered()const{return Street.Num()>1&&Phase==EPhase::Idle;}
    bool Active()const{return Phase==EPhase::Watch||Phase==EPhase::Run;}
    bool Chasing()const{return Phase==EPhase::Run;}
    bool Sealed()const{return Phase==EPhase::Recovered;}
    int32 MetresToExit()const
    {
        if(!Chasing()||!Street.IsValidIndex(Next))return 0;
        double Length=FVector::Dist(Signal,Street[Next]);
        for(int32 I=Next+1;I<Street.Num();++I)Length+=FVector::Dist(Street[I-1],Street[I]);
        return FMath::Max(1,FMath::CeilToInt(float(Length*.01)));
    }
    int32 Tenths()const{return !Chasing()?0:FMath::Max(1,FMath::CeilToInt(Clock*10.f));}
    bool Urgent()const{return Chasing()&&(Clock<=5.f||MetresToExit()<=10);}
};
struct FFiringLane
{
    FVector Seat=FVector::ZeroVector,Facing=FVector::ZeroVector,Threat=FVector::ZeroVector,Approach=FVector::ZeroVector;
    bool Found()const{return !Facing.IsNearlyZero();}
};
struct FSideMove
{
    TWeakObjectPtr<AActor> Runner;
    FVector Target=FVector::ZeroVector;
    float Held=0.f,Alert=0.f,Cooldown=0.f,Remaining=0.f;
    int32 Edge=0;
    bool Ready()const{return Runner.IsValid()&&Alert<=0.f&&Remaining>0.f;}
};
struct FSurvey
{
    int32 Pin=INDEX_NONE;
    FVector Start=FVector::ZeroVector,End=FVector::ZeroVector;
    TArray<FVector> Steps;
    float Metres=0.f;
    bool Ready()const{return Steps.Num()>=2;}
    bool Following(int32 Goal,FVector Here)const
    {
        return Ready()&&Pin==Goal&&FVector::DistSquared2D(Here,Start)<380.*380.;
    }
    FVector Bearing(int32 Goal,FVector Here)const
    {
        if(!Following(Goal,Here))return FVector::ZeroVector;
        // Once the operator reaches a bend, point past it while waiting
        // for the next street update. Never steer back to a nearby corner.
        for(int32 K=1;K<Steps.Num();++K)
            if(K+1==Steps.Num()||FVector::DistSquared2D(Here,Steps[K])>90.*90.)
                return (Steps[K]-Here).GetSafeNormal2D();
        return FVector::ZeroVector;
    }
};
// Only stamps persist. A carried case crosses a single confirmed border.
enum class EDispatch:uint8 { None,Collect,Transit,Recover,Relay,Storm,Final,Return };
struct FDispatch
{
    EDispatch Phase=EDispatch::None;
    FVector Signal=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Warden;
    float Hold=0,Flash=0,Strike=0,SinceBlock=0;
    int32 Blocks=0;
    bool Started=false;
    bool Active()const{return Phase!=EDispatch::None;}
    bool Carrying()const{return Phase==EDispatch::Transit;}
    int32 Pin(int32 District)const
    {
        return Carrying()?Gate+Toward(District,Lines::Advance(District)):Depot;
    }
};
struct FDockSwarm
{
    enum class EMode:uint8 { Idle,Warning,Fighting,Clear };
    EMode Mode=EMode::Idle;
    int32 Wave=0,Total=0,Alive=0,Initial=0,Side=0,Group=0;
    float Countdown=0.f,Delay=0.f,Age=0.f,Track=0.f,Pulse=0.f;
    FVector Approach=FVector::ZeroVector,Contact=FVector::ZeroVector,Valve=FVector::ZeroVector;
    bool ValveReady=false,Last=false;
    TArray<TWeakObjectPtr<AActor>> Units;
    TArray<FVector> Doors;
    int32 BlockedPlans=0;
    bool UsedValve=false;
    bool Active()const{return Mode!=EMode::Idle;}
    bool Warning()const{return Mode==EMode::Warning;}
    bool Fighting()const{return Mode==EMode::Fighting;}
    bool Clear()const{return Mode==EMode::Clear;}
    const TCHAR* Name()const
    {
        static const TCHAR* Groups[]={TEXT("Vanguard"),TEXT("Railguard"),TEXT("Breachers"),
            TEXT("Sky swarm"),TEXT("Broadside"),TEXT("Ravagers"),TEXT("Iron tide"),
            TEXT("Wing patrol"),TEXT("Marksmen"),TEXT("Storm pack")};
        static_assert(UE_ARRAY_COUNT(Groups)==Assault::Platoons);
        return Groups[FMath::Clamp(Group,0,Assault::Platoons-1)];
    }
};
enum class ELink:uint8 { Off,Steady,Fading };
struct FState
{
    // Shared over-the-shoulder presentation. Only Outlands owns the district.
    FOutlandsRig Rig;
    bool Third=false,HiddenWeapon=false,InCover=false,ShotBlocked=false;
    FFace Candidate,Wall;
    FCrossing Vault;
    FCoverRoll Roll;
    FDockSwarm Swarm;
    int32 Reach=0,TrainingPick=0,SkillsSeen=0,RollChain=0;
    bool Training=false,DashPending=false,WasRolling=false;
    float SkillWait=0.f,LastBlock=0.f,SkillFlash=0.f;
    int32 EarnedRank=0;
    FVector AimAt=FVector::ZeroVector;
    float Duck=0,Recheck=0,Peek=0,Guard=0,Free=0;
    double Arm=1.,Shoulder=1.;
    Feel::FRelease Release;
    float BlockedVault=0,CameraDt=0,Seam=0;
    double FocusInverse=0.,Clearance=0.;
    FVector2D Relief=FVector2D::ZeroVector;
    bool RigHidden=false;
    int32 Site=Home,Task=0,Marked=INDEX_NONE,Point=INDEX_NONE;
    int32 Hunted=INDEX_NONE,Confirmed=INDEX_NONE,Focus=Home,Cursor=Home;
    int32 Ticket=INDEX_NONE,Phase=0,Ledger=0,Current=INDEX_NONE;
    int32 EnteredFrom=INDEX_NONE,Panel=0,PadX=0,PadY=0;
    bool ShoreLatch=false;
    ELink Link=ELink::Off;
    float Hold=0,Breath=0,Repeat=0,Race=0,Notice=0,NextPulse=0;
    float GuardTime=0,Tempt=0,Stall=0,TravelAge=0;
    float Squall=16.f;
    int32 Front=INDEX_NONE;
    int32 Flotilla=0,Claim=INDEX_NONE;
    FRaceClock Rival;
    Picket::FCall Call;
    TWeakObjectPtr<AActor> Sentries[6];
    float Blink=0.f;
    TWeakObjectPtr<AActor> Rivals[4];
    bool ClaimAt(int32 Id)const{return Id>=0&&Claim==Id;}
    FVector StormAnchor=FVector::ZeroVector,StormLock=FVector::ZeroVector;
    bool Active=false,Started=false,BossUp=false;
    bool Extract=false,Challenge=false,Loaded=false;
    bool DroneMoving=false;
    EJob Kind=EJob::Light;
    FString Area,Receipt;
    FMarker Marker[Beacons];
    TWeakObjectPtr<AActor> Goods[3],Drone,Leader;
    TWeakObjectPtr<UProceduralMeshComponent> SignalWheel,SupplySkiff,Mast;
    float MastDrop=0.f;
    FVector DronePos=FVector::ZeroVector;
    FVector RouteGoal=FVector::ZeroVector;
    // Reverse flood to the tracked objective. Keep the enemy flow field intact.
    TUniquePtr<FFluxNav> Guide;
    int32 LastGoal=INDEX_NONE;
    int32 MapPin=INDEX_NONE;
    FSurvey Preview,Street;
    float StreetAge=0.f;
    FFreight Freight;
    FDispatch Dispatch;
    FSideMove SideMove;
    TWeakObjectPtr<AActor> RailPatrol;
    FVector RailSeat=FVector::ZeroVector,RailFacing=FVector::ZeroVector;
    FVector RailApproach=FVector::ZeroVector,RailPost=FVector::ZeroVector;
    float RailHint=0.f,RailDuty=0.f;
    bool TriedRail=false;
    bool Paid(int64 Mask)const{return Has(Mask,Site);}
};

FString ReadContact(const FState& S);
bool Journey(const AField& F);
// A map confirmation is a continuation of this sortie. Never store this
// handoff on an actor or profile. A fresh deployment starts with no charge.
struct FJourneyPass
{
    explicit FJourneyPass(const AField& F);
    bool Arrive(AField& F);
private:
    TWeakObjectPtr<UFluxSave> Owner;
    int32 Slot=INDEX_NONE,Seed=0,Cycle=0,Pilot=0,Site=0,Level=0,Reach=0;
    int32 Charge=0,Promoted=INDEX_NONE;
    float Seconds=0.f;
};
struct FClassGauge
{
    int32 Rank=1;
    float Fill=0.f;
    bool Promoted=false,Skill=false,Echo=false;
};
FClassGauge ReadClass(const AField& F);
struct FCapeGauge
{
    int32 Art=INDEX_NONE;
    float Cooldown=0.f;
    bool Holding=false,Ready=false;
};
FCapeGauge ReadCape(const AField& F);
struct FSpellTile
{
    int32 School=INDEX_NONE;
    float Cost=0.f,Seconds=0.f,Fill=0.f;
    bool Repeat=false,Winding=false,Affordable=false;
};
struct FSpellTray
{
    FSpellTile Slot[2];
    float Mana=0.f,Maximum=1.f;
    bool Visible=false;
};
FSpellTray ReadSpells(const AField& F);
bool ShoulderGame(const AField& F);
bool InField(const AField& F);
bool PadInterrupted(const AField& F);
bool Stronghold(const UFluxSave& P);
bool Crowned(const UFluxSave& P);
const TCHAR* AreaName(int32 Id,int32 Reach=0);
const TCHAR* ReachName(int32 Reach);
inline const TCHAR* DockName(int32 Path)
{
    return Path==1?TEXT("Breakwater"):Path==2?TEXT("Arc Lamp"):TEXT("Slipstream");
}
const TCHAR* ShoreName(int32 Reach,int32 Site);
bool ReachOpen(const UFluxSave& P);
bool ReachReady(const AField& F,const FState& S);
void SwitchReach(UFluxSave& P);
#if !UE_BUILD_SHIPPING
bool InspectWard(AField& F,const FState& S,int32& Waves,int32& Doors,int32& Valves);
bool ExerciseDockcraft(AField& F,FState& S);
#endif
EJob JobAt(const UFluxSave& P,int32 Site);
int32 BossAt(const UFluxSave& P,int32 Site);
int32 WaterAt(const UFluxSave& P,int32 Site);
int32 FleetAt(const UFluxSave& P,int32 Site);
const TCHAR* FleetName(int32 Number);
const TCHAR* LineName(int32 Id);
bool CanDispatch(const AField& F,const FState& S);
void LandShipment(const AField& F,FState& S,int32 From);
void QueueShipment(FState& S);
void PauseShipment(FState& S);
FString LineAdvice(const AField& F,int32 Id);
FString DispatchTitle(const FState& S);
FString DispatchHint(const FState& S);
FString DispatchTag(const FState& S);
float DispatchFill(const FState& S);
FVector DispatchPoint(const FState& S);
void SignalClaim(AField& F,FState& S);
const TCHAR* JobName(EJob Kind);
const TCHAR* JobHint(EJob Kind,int32 Completed,float RaceTime);
const TCHAR* DirectionName(int32 Way);
FString Headline(const AField& F,const FState& S);
FString TargetName(const AField& F,const FState& S,int32 Index);
FVector Destination(const AField& F,const FState& S,int32 Index);
int32 GateHere(const AField& F,const FState& S);
int32 Suggested(const UFluxSave& P,int32 From);
int32 ActivePin(const AField& F,const FState& S);
bool JumpReady(const AField& F,const FState& S,int32 Destination);
void RouteTo(AField& F,FState& S,int32 Pin);
void Survey(const AField& F,FState& S);
void TrackStreet(const AField& F,FState& S,float Dt);
void PlanFreight(const AField& F,FState& S);
void Flank(AField& F,FState& S,float Dt);
FFiringLane FiringLane(AField& F,FVector Goal,const FVector* VisibleThreat=nullptr);

FVector ChartPosition(const AField& F,const FState& S,int32 Pin);
void PlaceDistrict(AField& F,FState& S);
void DockShift(AField& F,FState& S);
void DockAerial(FState& S,float Dt);
void Cleanup(AField& F,FState& S);
void UpdateDistrict(AField& F,FState& S,float Dt);
void StepRig(AField& F,FState& S,bool Third,float Dt);
void ReleaseCover(AField& F,FState& S);
FFace CheckFace(AField& F,const FVector& Direction);
FFace CheckFaceAt(AField& F,const FVector& Direction,FVector Offset);
bool CanCross(AField& F,const FFace& Face,FCrossing& Path);
void TickCrossing(AField& F,FState& S,float Dt);
void DriveLights(AField& F,FState& S);
void ScreenLights(const AField& F,FState& S,const FMinimalViewInfo& View);
void UpdateShoulder(AField& F,FState& S,FMinimalViewInfo& View);
}
