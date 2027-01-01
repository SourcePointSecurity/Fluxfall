#include "Outlands.h"
#include "OutlandsPrivate.h"
#include "OutlandsCoast.h"
#include "Field.h"
#include "AudioFX.h"
#include "FarSound.h"
#include "Highcourt.h"
#include "HighcourtArt.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace Outland
{
bool Journey(const AField& F)
{
    return ShoulderGame(F)&&F.P->JourneyId==FluxJourney::Outlands;
}
FJourneyPass::FJourneyPass(const AField& F)
{
    if(!Journey(F)||!F.Ready||F.Clear||F.Dead||F.HP<=0.f)return;
    const auto& P=*F.P;
    Owner=F.P.Get();
    Slot=P.ProfileSlot;
    Seed=P.CampaignSeed;
    Cycle=P.OutlandsCycle;
    Reach=P.OutlandsReach;
    Pilot=P.Hero;
    Site=P.OutlandsSite;
    Level=P.Level;
    Charge=F.Waymarks.Meter.Progress;
    Promoted=F.Classes.EarnedId;
    Seconds=FMath::Clamp(F.Classes.EarnedUntil-F.Age,0.f,3.4f);
}
bool FJourneyPass::Arrive(AField& F)
{
    // A rejected handoff is spent too. Never add a charge or fire level-up
    // effects here. The destination starts with the exact amount carried.
    const auto* Source=Owner.Get();
    Owner.Reset();
    if(!Source||Source!=F.P.Get()||!Journey(F)||!F.Ready||F.Clear||F.Dead||F.HP<=0.f)return false;
    const auto& P=*F.P;
    if(Slot!=P.ProfileSlot||Seed!=P.CampaignSeed||Cycle!=P.OutlandsCycle||Reach!=P.OutlandsReach||Pilot!=P.Hero||
        Site!=P.OutlandsSite||Level!=P.Level)return false;
    if(FluxWaymark::Rank(Level)>0)
        F.Waymarks.Meter.Progress=FMath::Clamp(Charge,0,FluxWaymark::Target(Level));
    if(Seconds>0.f&&Promoted==P.Calling())
    {
        F.Classes.EarnedId=Promoted;
        F.Classes.EarnedUntil=F.Age+Seconds;
    }
    return true;
}
bool Crowned(const UFluxSave& P)
{
    // Once the whole region is green, the home job is repurposed as the
    // final defense. The ordinary three-pip completion is still 7 then.
    return Bits(P.OutlandsTaken)==All&&P.OutlandsJobs.IsValidIndex(Home)&&P.OutlandsJobs[Home]==0;
}
bool Stronghold(const UFluxSave& P)
{
    return Bits(P.OutlandsTaken)==All&&!Crowned(P);
}

const TCHAR* FleetName(int32 Number)
{
    static const TCHAR* Names[]={TEXT("Black Kites"),TEXT("Rust Pilots"),TEXT("Night Divers"),
        TEXT("Dune Dogs"),TEXT("Lantern Jackals"),TEXT("Gale Runners")};
    static_assert(UE_ARRAY_COUNT(Names)==Fleets);
    return Names[FMath::Clamp(Number,0,Fleets-1)];
}
void SignalClaim(AField& F,FState& S)
{
    auto& P=*F.P;
    S.Flotilla=FleetAt(P,S.Site);
    S.Claim=Intercept(S.Site,P.OutlandsTaken,P.OutlandsRivals,Stronghold(P))?
        PrizeSite(Reaches::LocalSeed(uint32(P.CampaignSeed),S.Reach),S.Site,P.OutlandsCycle):INDEX_NONE;
}

static const TCHAR* CinderName(int32 Id)
{
    static const TCHAR* Names[]={
        TEXT("Petal Lock"),TEXT("Reed Gallery"),TEXT("Tideglass Hall"),TEXT("Rain Arches"),TEXT("Fern Causeway"),
        TEXT("Clapper Bay"),TEXT("Echo Foundry"),TEXT("Brass Sound"),TEXT("Bell Court"),TEXT("Vesper Head"),
        TEXT("Old Coppers"),TEXT("Clay Steps"),TEXT("Marrow Kilns"),TEXT("Soot Wharf"),TEXT("The Firemouth"),
        TEXT("Spool Landing"),TEXT("Luff Terrace"),TEXT("Threadwind"),TEXT("Spindle Bank"),TEXT("Leeward Row"),
        TEXT("Sunpan Point"),TEXT("Flake Fields"),TEXT("Salt Orchard"),TEXT("Chalk Gallery"),TEXT("Brine Crown"),
        TEXT("Indigo Rim"),TEXT("Starlit Lock"),TEXT("Moonreef Dome"),TEXT("Lens Quarter"),TEXT("Night Mirror"),
        TEXT("Bronze Falls"),TEXT("Deep Sluice"),TEXT("Copper Narrows"),TEXT("Wheel Bridge"),TEXT("Mill Tail"),
        TEXT("Ribbon Gate"),TEXT("Basket Quay"),TEXT("Kite Market"),TEXT("Saffron Steps"),TEXT("Cloud Bazaar"),
        TEXT("Glass Current"),TEXT("Static Reach"),TEXT("Storm Coil"),TEXT("Arc Piers"),TEXT("Skybreak"),
        TEXT("Coral Watch"),TEXT("Bright Sound"),TEXT("Beacon Crown"),TEXT("Pearl Landing"),TEXT("Lantern End")};
    static_assert(UE_ARRAY_COUNT(Names)==Sites);
    return Names[Safe(Id)];
}

const TCHAR* ReachName(int32 Reach){return Reach?TEXT("Cinder Sound"):TEXT("Lantern Coast");}
const TCHAR* ShoreName(int32 Reach,int32 Site)
{
    return Reach?(Site<Shore?TEXT("Kilnwater"):TEXT("Moonreef")):(Site<Shore?TEXT("Glasswake"):TEXT("Stormreach"));
}

bool ReachOpen(const UFluxSave& P)
{
    return P.OutlandsReach==1||Bits(P.OutlandsTaken)||P.OutlandsCycle>0||Bits(P.OutlandsOtherSeen);
}

bool ReachReady(const AField& F,const FState& S)
{
    if(!S.Active||!F.P||!ReachOpen(*F.P)||S.BossUp||S.Swarm.Active()||S.Vault.Active()||
        S.Roll.Active()||S.Hunted>=0||S.Loaded||S.Rival.Running||S.Freight.Active()||
        S.Dispatch.Active()||S.Call.Live()||F.Dead||F.Clear||F.HP<=0.f)return false;
    if(F.Age>F.SinceHit+.01f&&F.SinceHit<4.f)return false;
    const auto Here=F.GetActorLocation();
    return !F.Bots.ContainsByPredicate([&](const FHostile& B){
        return B.HP>0.f&&FVector::DistSquared2D(Here,B.Pos)<1350.*1350.;});
}

void SwitchReach(UFluxSave& P)
{
    Swap(P.OutlandsSite,P.OutlandsOtherSite);
    Swap(P.OutlandsCycle,P.OutlandsOtherCycle);
    Swap(P.OutlandsTaken,P.OutlandsOtherTaken);
    Swap(P.OutlandsLines,P.OutlandsOtherLines);
    Swap(P.OutlandsRivals,P.OutlandsOtherRivals);
    Swap(P.OutlandsSeen,P.OutlandsOtherSeen);
    Swap(P.OutlandsSalvage,P.OutlandsOtherSalvage);
    Swap(P.OutlandsJobs,P.OutlandsOtherJobs);
    P.OutlandsReach=P.OutlandsReach?0:1;
    P.OutlandsJobs.SetNumZeroed(Sites);
}

EJob JobAt(const UFluxSave& P,int32 Site)
{
    return Reaches::Order(uint32(P.CampaignSeed),Site,P.OutlandsCycle,P.OutlandsReach);
}
int32 WaterAt(const UFluxSave& P,int32 Site)
{
    return Reaches::Coast(Site,P.OutlandsCycle,P.OutlandsReach);
}
int32 FleetAt(const UFluxSave& P,int32 Site)
{
    return Fleet(Reaches::LocalSeed(uint32(P.CampaignSeed),P.OutlandsReach),Site,P.OutlandsCycle);
}
int32 BossAt(const UFluxSave& P,int32 Site)
{
    return Reaches::Warden(Site,P.OutlandsCycle,P.OutlandsReach);
}

const TCHAR* AreaName(int32 Id,int32 Reach)
{
    if(Reach)return CinderName(Id);
    static const TCHAR* Names[]={
        TEXT("Rime Keep"),TEXT("Sable Pier"),TEXT("Lantern Strait"),TEXT("Northworks"),TEXT("Ember Court"),
        TEXT("Orchid Bay"),TEXT("West Viaduct"),TEXT("The Glass Mile"),TEXT("Sunlit Row"),TEXT("Wind Tower"),
        TEXT("Lost Quay"),TEXT("Brine Market"),TEXT("Compass Dock"),TEXT("Evenfall"),TEXT("Copper Ridge"),
        TEXT("Kite Marsh"),TEXT("Eel Gardens"),TEXT("Lift Station"),TEXT("Beacon Row"),TEXT("Cinder Yard"),
        TEXT("Hollow Crown"),TEXT("Low Docks"),TEXT("Pearl Stair"),TEXT("Ash Wharf"),TEXT("The Black Sun"),
        TEXT("Volt Citadel"),TEXT("Keel Basin"),TEXT("The Salt Road"),TEXT("Grey Channel"),TEXT("Hammer Spire"),
        TEXT("Cold Foundry"),TEXT("Rook Street"),TEXT("Aurora Lane"),TEXT("Glass Forest"),TEXT("Last Copper"),
        TEXT("Kelp Harbor"),TEXT("Crane Alley"),TEXT("Storm Station"),TEXT("Siren Locks"),TEXT("Old Descent"),
        TEXT("Wreck Market"),TEXT("Helio Gate"),TEXT("The Mooring"),TEXT("Warden Point"),TEXT("Rose Yard"),
        TEXT("Ivory Keep"),TEXT("Moon Vault"),TEXT("Drift Road"),TEXT("Cobalt Slope"),TEXT("The Last Star")};
    static_assert(UE_ARRAY_COUNT(Names)==Sites);
    return Names[Safe(Id)];
}
const TCHAR* DirectionName(int32 Way)
{
    static const TCHAR* WayNames[]={TEXT("North"),TEXT("East"),TEXT("South"),TEXT("West")};
    return Way>=0&&Way<4?WayNames[Way]:TEXT("Dock");
}
const TCHAR* JobName(EJob Kind)
{
    static const TCHAR* Names[]={TEXT("Light the harbor"),TEXT("Pilot the courier"),TEXT("Cut the grid"),
        TEXT("Bring them home"),TEXT("Stem the tide"),TEXT("The bounty"),TEXT("Beat the flood"),TEXT("Read the stars")};
    static_assert(UE_ARRAY_COUNT(Names)==int(EJob::Count));
    return Names[uint8(Kind)];
}
const TCHAR* JobHint(EJob Kind,int32 Completed,float RaceTime)
{
    if(Completed>=3)return TEXT("At the dock, repel waves before the guardian.");
    // A partial route keeps its gates. Only the uninterrupted first run
    // has a live flood timer and is still eligible for the speed bonus.
    if(Kind==EJob::Race&&Completed>0)
        return RaceTime>0.f?TEXT("Finish before the flood timer expires."):
            TEXT("Run the remaining gates in order.");
    static const TCHAR* Hints[]={
        TEXT("Stand by each lamp until it locks."),
        TEXT("Keep within 12 m of the courier."),
        TEXT("Shoot the three red reactors."),
        TEXT("Collect a lifepod and return it to the dock."),
        TEXT("Stay in each circle for eight seconds."),
        TEXT("Approach each post and kill its captain."),
        TEXT("Run the gates in order. Beat 55s for a bonus."),
        TEXT("Aim at the lens from within 36 m.")};
    static_assert(UE_ARRAY_COUNT(Hints)==int(EJob::Count));
    return Hints[uint8(Kind)];
}

FString Headline(const AField& F,const FState& S)
{
    if(S.Swarm.Active())return S.Swarm.Last?TEXT("Last defense"):TEXT("Hold the dock");
    if(S.BossUp)return S.Challenge?TEXT("Last light"):TEXT("Defeat the guardian");
    if(S.Dispatch.Active())return DispatchTitle(S);
    if(S.Site==Home&&Stronghold(*F.P))return FString(TEXT("Defend "))+AreaName(Home,S.Reach);
    if(S.Freight.Chasing())return FString::Printf(TEXT("Catch carrier   /   %d.%d s left"),
        S.Freight.Tenths()/10,S.Freight.Tenths()%10);
    if(S.Freight.Active())return TEXT("Patrol   /   Guarded cache");
    if(S.Current==Cache&&S.Freight.Sealed())return TEXT("Cargo recovered");
    if(S.Rival.Running)return FString::Printf(TEXT("%s   /   %.1f s"),FleetName(S.Flotilla),S.Rival.Remaining);
    if(S.ClaimAt(S.Current))return FString::Printf(TEXT("Optional   /   %s"),FleetName(S.Flotilla));
    if(S.Paid(F.P->OutlandsTaken))return Crowned(*F.P)?TEXT("The lights are back"):TEXT("District secured");
    if(S.Task==7)return TEXT("Turn on the beacon");
    return JobName(S.Kind);
}

FString TargetName(const AField& F,const FState& S,int32 Index)
{
    if(S.ClaimAt(Index))return S.Rival.Running?TEXT("Rival captain"):TEXT("Rival salvage");
    if(Index==Cache)return S.Freight.Active()?TEXT("Carrier"):S.Freight.Sealed()?TEXT("Cache and cargo"):
        S.Freight.Offered()?TEXT("Guarded cache"):TEXT("Hidden cache");
    if(Index==Depot)
    {
        if(S.Swarm.Active())return S.Swarm.Fighting()?TEXT("Dock raider"):S.Swarm.Clear()?TEXT("Regroup"):TEXT("Incoming wave");
        if(S.BossUp)return Highcourt::Name(F);
        if(S.Loaded)return TEXT("Deliver lifepod");
        if(S.Dispatch.Active()&&!S.Dispatch.Carrying())return DispatchTag(S);
        if(S.Site==Home&&Stronghold(*F.P))return TEXT("Last defense");
        if(S.Task==7&&!S.Paid(F.P->OutlandsTaken))return TEXT("Start defense");
        return TEXT("District dock");
    }
    if(Index>=Gate&&Index<Beacons)return FString(Ferry(S.Site,Index-Gate)?TEXT("Ferry to "):TEXT(""))+
        AreaName(Neighbor(S.Site,Index-Gate),S.Reach);
    if(Index<0||Index>2)return TEXT("Town square");
    static const TCHAR* Targets[]={TEXT("Lamp"),TEXT("Courier"),TEXT("Reactor"),TEXT("Lifepod"),
        TEXT("Defense"),TEXT("Captain"),TEXT("Gate"),TEXT("Lens")};
    return FString::Printf(TEXT("%s %d"),Targets[uint8(S.Kind)],Index+1);
}

FVector Destination(const AField& F,const FState& S,int32 Index)
{
    if(Index==Depot&&S.Swarm.Fighting())return S.Swarm.Contact;
    if(Index==Depot&&S.Swarm.Warning())return S.Swarm.Approach;
    if(Index==Cache&&S.Freight.Active())return S.Freight.Signal;
    if(Index==Depot&&S.Dispatch.Active()&&!S.Dispatch.Carrying())return DispatchPoint(S);
    if((Index==Depot&&S.BossUp)||(Index>=0&&Index==S.Hunted))
        for(const auto& B:F.Bots)if(B.Actor==S.Leader.Get())return B.Pos;
    if(Index>=0&&Index<3&&S.Kind==EJob::Courier&&S.Drone.IsValid())return S.DronePos;
    return S.Marker[FMath::Clamp(Index,0,Beacons-1)].Pos;
}

int32 GateHere(const AField& F,const FState& S)
{
    if(!S.Active||S.TravelAge<1.f||S.Vault.Active()||S.Roll.Active()||S.Swarm.Active()||S.InCover||S.BossUp||F.Slide>0.f)return INDEX_NONE;
    double Best=248.*248.;
    int32 Choice=INDEX_NONE;
    for(int32 Way=0;Way<4;++Way)
    {
        const int32 Id=Neighbor(S.Site,Way);
        if(!Valid(Id))continue;
        const FVector Delta=F.GetActorLocation()-S.Marker[Gate+Way].Pos;
        if(Delta.SizeSquared2D()<Best&&FMath::Abs(Delta.Z-94.)<112.)
        {
            Best=Delta.SizeSquared2D();
            Choice=Way;
        }
    }
    return Choice;
}

int32 Suggested(const UFluxSave& P,int32 From)
{
    if(Stronghold(P))return Home;
    int32 Choice=INDEX_NONE;
    int32 Best=MAX_int32;
    for(int32 I=0;I<Sites;++I)
    {
        if(I==From||Has(P.OutlandsTaken,I))continue;
        const int32 Cost=8*Distance(From,I)+2*Risk(I)-int32(Has(P.OutlandsSeen,I));
        if(Cost<Best){Best=Cost;Choice=I;}
    }
    return Choice;
}
int32 ActivePin(const AField& F,const FState& S)
{
    if(S.Swarm.Active()||S.BossUp||S.Loaded)return Depot;
    if(S.Dispatch.Active())return S.Dispatch.Pin(S.Site);
    if(S.Rival.Running)return S.Claim;
    if(S.Hunted>=0)return S.Hunted;
    if(S.Marked>=0&&S.Marked<Beacons)
    {
        if(S.Marked>=Gate||S.Marked==Depot)return S.Marked;
        if(S.Marked==Cache&&!S.Paid(F.P->OutlandsSalvage))return Cache;
        if(S.ClaimAt(S.Marked)||(S.Marked<3&&!S.Paid(F.P->OutlandsTaken)&&Available(S.Kind,S.Task,S.Marked)))return S.Marked;
    }
    if(Valid(S.Focus)&&S.Focus!=S.Site)return Gate+Toward(S.Site,S.Focus);
    if(S.Paid(F.P->OutlandsTaken))
    {
        if(S.Site==Home&&Stronghold(*F.P))return Depot;
        if(!S.Paid(F.P->OutlandsSalvage))return Cache;
        if(S.Claim>=0)return S.Claim;
        const int32 Next=Suggested(*F.P,S.Site);
        return Valid(Next)?Gate+Toward(S.Site,Next):Depot;
    }
    if(S.Task==7)return Depot;
    if(S.Point>=0&&Available(S.Kind,S.Task,S.Point))return S.Point;
    return FMath::Clamp(NextTask(S.Task),0,2);
}

bool JumpReady(const AField& F,const FState& S,int32 To)
{
    if(!CanJump(S.Site,To,F.P->OutlandsTaken)||S.BossUp||S.Loaded||S.Hunted>=0||S.Vault.Active()||S.Swarm.Active()||S.Roll.Active())return false;
    if(F.Age>F.SinceHit+.01f&&F.SinceHit<4.f)return false;
    const FVector Here=F.GetActorLocation();
    for(const auto& B:F.Bots)if(FVector::DistSquared2D(B.Pos,Here)<1350.*1350.)return false;
    return true;
}

static void Fence(AField& F,APlayerController& PC)
{
    F.Quick.Fence(F,PC);
    F.PadFeel.Exit(F,PC);
    F.BlockTrigger=true;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.FlashLight->SetIntensity(0.f);
}
}

void FOutlands::Reset(AField& F)
{
    if(!State)return;
    Outland::Cleanup(F,*State);
    State.Reset();
    if(!F.Ready||!Outland::Journey(F)){Arrival=LineFrom=Track=INDEX_NONE;}
}

void FOutlands::Plan(AField& F)
{
    using namespace Outland;
    if(!Journey(F))return;
    auto& P=*F.P;
    P.OutlandsSite=Safe(P.OutlandsSite);
    P.OutlandsCycle=Region(P.OutlandsCycle);
    P.OutlandsTaken=Bits(P.OutlandsTaken);
    P.OutlandsSeen=Bits(P.OutlandsSeen)|P.OutlandsTaken;
    P.OutlandsSalvage=Bits(P.OutlandsSalvage);
    P.OutlandsRivals=Bits(P.OutlandsRivals)&P.OutlandsTaken;
    P.OutlandsJobs.SetNumZeroed(Sites);
    for(int32& Value:P.OutlandsJobs)Value=FMath::Clamp(Value,0,7);
    P.OutlandsReach=int32(P.OutlandsReach==1);
    P.DockPath=FMath::Clamp(P.DockPath,0,Dockcraft::Branches-1);
    P.DockXP.SetNumZeroed(Dockcraft::Branches);
    const int32 Row=Reaches::Rotate(P.OutlandsCycle,P.OutlandsReach);
    TerrainDraw=FShoreMap(uint32(P.CampaignSeed),Row).Draw(Reaches::Tile(P.OutlandsSite,P.OutlandsReach),Row);
    F.LayoutSeed=int32(Layout(uint32(P.CampaignSeed),TerrainDraw));
    F.Biome=(P.OutlandsSite%Width+P.OutlandsSite/Width*3+P.OutlandsCycle+P.OutlandsReach*2)%4;
    F.Anomaly=0;
    F.GetCharacterMovement()->GravityScale=1.f;
    F.GetCharacterMovement()->JumpZVelocity=480.f;
    F.HasBoss=false;
    F.BossPending=false;
    F.BossType=BossAt(P,P.OutlandsSite);
    F.Contract=2;
    F.Counted=0;
    F.ToastTime=0;
}

int32 FOutlands::Card(const AField& F,int32 Normal)const
{
    return Outland::Journey(F)?TerrainDraw:Normal;
}

bool FOutlands::Begin(AField& F)
{
    using namespace Outland;
    if(!Journey(F))return false;
    State=MakeShared<FState>();
    auto& S=*State;
    S.Active=true;
    S.Site=Safe(F.P->OutlandsSite);
    S.Cursor=S.Site;
    if(Track==S.Site)Track=INDEX_NONE;
    S.Focus=Valid(Track)?Track:S.Site;
    S.Task=F.P->OutlandsJobs.IsValidIndex(S.Site)?F.P->OutlandsJobs[S.Site]&7:0;
    S.Reach=F.P->OutlandsReach;
    S.Kind=JobAt(*F.P,S.Site);
    SignalClaim(F,S);
    S.EnteredFrom=Arrival;
    LandShipment(F,S,LineFrom);
    LineFrom=INDEX_NONE;
    Arrival=INDEX_NONE;
    S.Area=F.District;
    S.Shoulder=LeftShoulder?-1.:1.;
    F.Left=0;
    F.Swap=0;
    F.BossPending=false;
    F.Spawn=60.f;
    F.Opening={};
    F.HasBoss=false;
    F.AfterAction.Begin(F);
    PlaceDistrict(F,S);
    const bool Finale=S.Site==Home&&Stronghold(*F.P);
    if(Finale||!S.Paid(F.P->OutlandsTaken))HighcourtArt::Prepare(F,Finale?32:F.BossType);
    return true;
}

void FOutlands::CommitDash(bool Transfer)
{
    if(!State||!State->Active)return;
    State->DashPending=true;
    State->WasRolling=Transfer;
}

bool FOutlands::Step(AField& F,float Dt)
{
    if(!State||!State->Active||!Outland::Journey(F))return false;
    Outland::UpdateDistrict(F,*State,Dt);
    return true;
}

bool FOutlands::MapInput(AField& F,APlayerController& PC,float Dt)
{
    using namespace Outland;
    if(!State||!ShoulderGame(F)||!F.Ready||F.Dead||F.Clear||F.Wait>0.f||F.Quick.Active)return false;
    auto& S=*State;
    const auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
    const auto Cue=[&](int Id=FluxAcoustic::Navigation){FluxSoundAtGain(F.GetWorld(),Id,.43f);};
    if(!F.Menu&&InField(F))
    {
        const bool Stable=!S.Release.Fenced&&!PadInterrupted(F);
        if(!Stable)S.Tempt=0.f;
        const bool LT=Stable&&!F.PadFeel.BlockLeft&&(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.3f||
            PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger));
        if(Tap(EKeys::F6)){FirstPerson=!FirstPerson;Cue(FirstPerson?FarSound::Eye:FarSound::Shoulder);}
        if(Tap(EKeys::LeftAlt)){LeftShoulder=!LeftShoulder;Cue(LeftShoulder?FarSound::Left:FarSound::Right);}
        if(LT&&Tap(EKeys::Gamepad_FaceButton_Left))
        {
            S.Tempt=.001f;
            return true;
        }
        if(S.Tempt>0.f)
        {
            if(!PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left))
            {
                if(S.Tempt<.55f){LeftShoulder=!LeftShoulder;Cue(LeftShoulder?FarSound::Left:FarSound::Right);}
                S.Tempt=0.f;
            }
            else if(S.Tempt<.55f)
            {
                S.Tempt+=Dt;
                if(S.Tempt>=.55f){FirstPerson=!FirstPerson;Cue(FirstPerson?FarSound::Eye:FarSound::Shoulder);}
            }
        }
        if(!S.Active)return false;
        const int32 Crossing=GateHere(F,S);
        const bool Use=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||(Stable&&Tap(EKeys::Gamepad_FaceButton_Bottom));
        if(Crossing>=0&&Use)
        {
            S.Confirmed=S.Cursor=Neighbor(S.Site,Crossing);
            S.Extract=true;
            S.Panel=0;
            F.Chart=F.Menu=true;
            Fence(F,PC);
            Cue(FarSound::OpenMap);
            return true;
        }
        if(Tap(EKeys::M)||(Stable&&!LT&&Tap(EKeys::Gamepad_DPad_Right)))
        {
            S.Training=false;
            S.Cursor=S.Focus;
            S.Preview.Pin=INDEX_NONE;
            S.MapPin=ActivePin(F,S);
            S.Panel=0;
            S.Extract=false;
            S.ShoreLatch=true;
            S.Confirmed=INDEX_NONE;
            S.Repeat=.2f;
            S.PadX=S.PadY=0;
            F.Chart=F.Menu=true;
            Fence(F,PC);
            Cue(FarSound::OpenMap);
            return true;
        }
        return false;
    }
    if(!S.Active||!F.Chart||!F.Menu)return false;
    const auto& Mouse=F.Pointer;
    if(S.Training)
    {
#include "OutlandsTraining.inl"
        return true;
    }
    const bool Modal=S.Confirmed!=INDEX_NONE;
    const bool Close=Tap(EKeys::Escape)||Tap(EKeys::M)||Tap(EKeys::Gamepad_FaceButton_Right)||
        Tap(EKeys::Tab)||Tap(EKeys::Gamepad_Special_Right)||Tap(EKeys::RightMouseButton)||
        (Modal?Mouse.Hit(388,400,221,49):Mouse.Hit(1082,32,150,42));
    const bool Confirm=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||Tap(EKeys::Gamepad_FaceButton_Bottom)||
        (Modal?Mouse.Hit(667,400,221,49):Mouse.Hit(844,474,368,47));
    const bool Take=Tap(EKeys::R)||Tap(EKeys::Gamepad_FaceButton_Left)||
        (!S.Panel&&Mouse.Hit(844,534,368,42));
    const bool New=Tap(EKeys::T)||Tap(EKeys::Gamepad_FaceButton_Top)||
        (S.Panel?Mouse.Hit(844,534,368,42):Mouse.Hit(843,626,367,47));
    auto Leave=[&]()
    {
        F.Chart=F.Menu=false;
        S.Extract=false;
        S.Confirmed=INDEX_NONE;
        Fence(F,PC);
        Cue();
    };
    if(S.Confirmed!=INDEX_NONE)
    {
        if(Close)
        {
            if(S.Extract)Leave();
            else {S.Confirmed=INDEX_NONE;Cue();}
        }
        else if(Confirm)
        {
            const int32 To=S.Confirmed;
            const bool Other=To==Sites+1&&ReachReady(F,S);
            const bool Next=To==Sites&&Crowned(*F.P)&&F.P->OutlandsCycle<LastCycle&&!S.Swarm.Active()&&!S.BossUp;
            const int32 Way=Toward(S.Site,To);
            const bool Crossing=S.Extract&&Way>=0&&GateHere(F,S)==Way&&Neighbor(S.Site,Way)==To;
            if(!Other&&!Next&&!Crossing&&!JumpReady(F,S,To)){S.Confirmed=INDEX_NONE;return true;}
            Leave();
            if(Other)
            {
                SwitchReach(*F.P);
                Arrival=LineFrom=Track=INDEX_NONE;
            }
            else if(Next)
            {
                ++F.P->OutlandsCycle;
                F.P->OutlandsTaken=F.P->OutlandsSeen=F.P->OutlandsSalvage=F.P->OutlandsRivals=0;
                F.P->OutlandsLines=0;
                LineFrom=INDEX_NONE;
                F.P->OutlandsJobs.Init(0,Sites);
                F.P->OutlandsSite=Home;
                Arrival=Track=INDEX_NONE;
            }
            else
            {
                // Only the correct physical exit may transport the case.
                // A menu jump keeps the last stamp but never issues the next.
                LineFrom=Crossing&&S.Dispatch.Carrying()&&To==Lines::Advance(S.Site)?S.Site:INDEX_NONE;
                if(S.Dispatch.Active())Track=INDEX_NONE;
                F.P->OutlandsSite=To;
                Arrival=Crossing?Opposite(Way):INDEX_NONE;
                if(!Crossing||To==Track)Track=INDEX_NONE;
            }
            F.Store();
            // A confirmed crossing stays in this world and profile. Move
            // only the visual rig off the state that Sector will release.
            // The next pose moves it to the arrival before making it visible.
            FOutlandsRig Traveller;
            FJourneyPass Pass(F);
            if(!Next&&!Other&&S.Rig.CanTravel(F))
            {
                S.Rig.Park();
                Traveller=MoveTemp(S.Rig);
            }
            F.Sector();
            // Never carry an actor through a reset, failed bind or new region.
            const bool Same=!Next&&State&&State->Active&&(Other||State->Site==To)&&Pass.Arrive(F);
            if(Same&&!State->Rig.Actor()&&Traveller.CanTravel(F))State->Rig=MoveTemp(Traveller);
            else Traveller.Reset();
        }
        return true;
    }
    if(Close){Leave();return true;}
    if(Tap(EKeys::Gamepad_Special_Left)||Tap(EKeys::H)||Mouse.Hit(608,28,181,38))
    {
        S.Training=true;
        S.TrainingPick=F.P->DockPath;
        S.PadX=S.PadY=0;
        S.Repeat=.20f;
        Cue();return true;
    }
    if(!S.Panel&&(Tap(EKeys::Gamepad_LeftThumbstick)||Tap(EKeys::G)||Mouse.Hit(824,79,408,38)))
    {
        if(ReachReady(F,S)){S.Confirmed=Sites+1;Cue();}
        else Cue(FarSound::Deflect);
        return true;
    }
    if(Tap(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Gamepad_RightShoulder)||Tap(EKeys::Q)||Tap(EKeys::E)||
        (!S.Panel&&Mouse.Hit(248,79,194,38))||(S.Panel&&Mouse.Hit(44,79,194,38)))
    {
        S.Panel=1-S.Panel;
        S.MapPin=ActivePin(F,S);
        Cue();return true;
    }
    if(Tap(EKeys::Gamepad_RightThumbstick)||Tap(EKeys::F6)){FirstPerson=!FirstPerson;Cue(FirstPerson?FarSound::Eye:FarSound::Shoulder);return true;}
    int32 DX=int32(Tap(EKeys::Right)||Tap(EKeys::D)||Tap(EKeys::Gamepad_DPad_Right))-
        int32(Tap(EKeys::Left)||Tap(EKeys::A)||Tap(EKeys::Gamepad_DPad_Left));
    int32 DY=int32(Tap(EKeys::Down)||Tap(EKeys::S)||Tap(EKeys::Gamepad_DPad_Down))-
        int32(Tap(EKeys::Up)||Tap(EKeys::W)||Tap(EKeys::Gamepad_DPad_Up));
    const double X=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    const double Y=-PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    const int32 StickX=FMath::Abs(X)>.61&&FMath::Abs(X)>FMath::Abs(Y)?(X>0.?1:-1):0;
    const int32 StickY=!StickX&&FMath::Abs(Y)>.61?(Y>0.?1:-1):0;
    S.Repeat-=Dt;
    if(!DX&&!DY&&(StickX||StickY)&&(StickX!=S.PadX||StickY!=S.PadY||S.Repeat<=0.f))
    {
        DX=StickX;DY=StickY;
        S.Repeat=(S.PadX||S.PadY)?.16f:.35f;
    }
    S.PadX=StickX;S.PadY=StickY;
    if(S.Panel)
    {
        if(Mouse.Pressed)
        {
            for(int32 I=0;I<Beacons;++I)
            {
                if(I>=Gate&&!Valid(Neighbor(S.Site,I-Gate)))continue;
                if(I==Cache&&S.Paid(F.P->OutlandsSalvage))continue;
                if(I<3&&!S.ClaimAt(I)&&(S.Paid(F.P->OutlandsTaken)||!Available(S.Kind,S.Task,I)))continue;
                const FVector P=ChartPosition(F,S,I);
                const float DotX=LayoutUI::LocalX+float(P.Y)*LayoutUI::LocalSize/(2*FluxWorldHalf);
                const float DotY=LayoutUI::LocalY-float(P.X)*LayoutUI::LocalSize/(2*FluxWorldHalf);
                if(Mouse.Hit(DotX-15,DotY-15,30,30)){S.MapPin=I;Cue();break;}
            }
        }
        if(DX||DY)
        {
            const int32 StepDir=(DX?DX:DY)>0?1:-1;
            for(int32 I=0;I<Beacons;++I)
            {
                S.MapPin=(S.MapPin+StepDir+Beacons)%Beacons;
                if(S.MapPin==Depot||S.ClaimAt(S.MapPin)||(S.MapPin==Cache&&!S.Paid(F.P->OutlandsSalvage))||
                  (S.MapPin<3&&!S.Paid(F.P->OutlandsTaken)&&Available(S.Kind,S.Task,S.MapPin))||
                  (S.MapPin>=Gate&&Valid(Neighbor(S.Site,S.MapPin-Gate))))break;
            }
            Cue();
        }
        const bool AtDock=S.MapPin==Depot;
        const bool CaseButton=Take||Mouse.Hit(844,407,368,49);
        if(AtDock&&CaseButton&&CanDispatch(F,S))
        {
            QueueShipment(S);
            Track=INDEX_NONE;
            Leave();
            return true;
        }
        if(New||Confirm)
        {
            if(S.Dispatch.Active()&&!New&&S.MapPin==S.Dispatch.Pin(S.Site))
            {
                Leave();
                return true;
            }
            PauseShipment(S);
            S.Marked=New?INDEX_NONE:S.MapPin;
            Track=INDEX_NONE;S.Focus=S.Site;
            Leave();
        }
        return true;
    }
    const float Pressure=FMath::Max(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis),
        PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis));
    if(Pressure<.15f)S.ShoreLatch=false;
    const bool ChangeShore=Tap(EKeys::PageUp)||Tap(EKeys::PageDown)||Mouse.Hit(455,79,334,38)||
        (!S.ShoreLatch&&(Pressure>.48f||Tap(EKeys::Gamepad_LeftTrigger)||Tap(EKeys::Gamepad_RightTrigger)));
    if(ChangeShore)
    {
        S.Cursor=OtherSide(S.Cursor);
        S.ShoreLatch=true;
        Cue();
        return true;
    }
    const int32 SideStart=Safe(S.Cursor)/Shore*Shore;
    if(Mouse.Pressed)for(int32 I=SideStart;I<SideStart+Shore;++I)
        if(Mouse.Hit(LayoutUI::TileX(I),LayoutUI::TileY(I),LayoutUI::CellW,LayoutUI::CellH))
        {S.Cursor=I;Cue();break;}
    if(DX||DY)
    {
        const int32 Way=DX?(DX>0?1:3):(DY>0?2:0);
        const int32 Next=Neighbor(S.Cursor,Way);
        if(Valid(Next)){S.Cursor=Next;Cue();}
    }
    if(New)
    {
        if(Crowned(*F.P)&&F.P->OutlandsCycle<LastCycle){S.Confirmed=Sites;Cue();}
        else {S.Cursor=S.Site;Cue();}
    }
    else if(Take&&JumpReady(F,S,S.Cursor))
    {
        S.Confirmed=S.Cursor;
        Cue();
    }
    else if(Confirm)
    {
        if(S.Dispatch.Active()&&S.Dispatch.Carrying()&&S.Cursor==Lines::Advance(S.Site))
        {
            Leave();
            return true;
        }
        PauseShipment(S);
        S.Focus=S.Cursor;
        S.Marked=INDEX_NONE;
        Track=S.Site==S.Focus?INDEX_NONE:S.Focus;
        Leave();
    }
    return true;
}
