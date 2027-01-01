#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "TempestRules.h"
#include "Salvage.h"
#include "Loadout.h"
#include "Bench.h"
#include "Attire.h"
#include "KitBag.h"
#include "KilnGrowth.h"
#include "AuroraBook.h"
#include "HighwaterBook.h"
#include "ArmorRules.h"
#include "VaultRules.h"
#include "RelicRules.h"
#include "PrismRules.h"
#include "SoundingRules.h"
#include "SluiceRules.h"
#include "StrongboxRules.h"
#include "BondRules.h"
#include "SigilRules.h"
#include "DungeonRecord.h"
#include "VigilRecord.h"
#include "TandemRecord.h"
#include "EdgeLocker.h"
#include "Vocation.h"
#include "IsleRecord.h"
#include "FieldStudy.h"
#include "LootPrefs.h"
#include "CrownfallBook.h"
#include "Progress.generated.h"

// Catalog indices are permanent save IDs. Append entries, never reorder them.
struct FFluxGun
{
    const TCHAR* Name;
    int32 Model;
    float Power;       // Damage per pellet before mastery.
    float Interval;    // Seconds between shots.
    float Spread;      // Cone half-angle in degrees.
    float Reload;
    int32 Mag;
    int32 Pellets;
    int32 Unlock;      // Minimum operator level for a drop.
};

struct FFluxSkills
{
    float Interval = 1, Spread = 1, Crit = 1, Speed = 1, Incoming = 1;
    float NovaDamage = 1, NovaRadius = 1, Stun = 1;
    float Heal = .55f, Recovery = 1, Life = 0;
    float Stunned = 1, Finisher = 1, LowHP = 1;
    int32 Rounds = 0;
    float LinkBonus = 0;
    int32 TrainedFamily = 0;

    float Power = 1, Capacity = 1, Reload = 1, Health = 1, Delay = 1;
    float BossBonus = 0, NearBonus = 0, FarBonus = 0, FreshBonus = 0, HipBonus = 0, AimBonus = 0;
};

// Fixed-size trigger-time values only. No save object or per-weapon arrays retained.
struct FFluxOffense
{
    int32 FireClass=INDEX_NONE;
    uint32 BenchMask=0;
    int32 CharmId=0,SurgeTier=0,SurgeIndex=0;
    float EdgeShot=1;
    bool BenchStill=false,BenchRiposte=false;
    int32 SlipLaunch=0;
    int32 RangeTread=INDEX_NONE;
    uint32 LensSerial=0;
    uint32 LoomStamp=0;
    uint32 PatternStamp=0;
    uint32 LegacyEpoch=0,LegacySerial=0;
    uint32 CraftTag=0;
    uint32 BrandEpoch=0;
    uint32 InlayStamp=0;
    uint32 MoonSerial=0;
    uint32 FurnaceSerial=0;
    Prism::FRelease PrismShot;
    VanguardInk::Mark SigilMark;
    FFluxSkills S;
    int32 RelicId=0,RelicGrade=0,RelicSeal=0;
    float RelicSent=0,RelicScale=1;
    int32 PathSerial=0;
    bool PathGuard=false,PathAir=false,PathStill=false,PathLink=false;
    int32 Id=0, Tier=0, Mag=1, First=0, Second=0;
    int32 Spec=0, Precision=0, Engraving=0, Power=0, Art=-1, Doctrine=-1;
    int32 ChipB=0, RankB=0;
    int32 Temper=0;
    bool Refract=false,Matched=false;
    float CritTrait=0, BossTrait=0, ExecuteTrait=0;
    bool LinkTuned=false, PathA=false, PathB=false, PathC=false;
    bool Refund=false, Chain=false, Low=false, Powered=false;
    float BurnScale=1;
    int32 Hero=0, Level=1, Talent1=0, Talent2=0, Talent3=0, Talent5=0;
    float HitBonus(bool Crit, bool Boss, bool Stunned, float TargetHP, float Aim, float Range, int32 Ammo, bool Technique=false,bool* LinkedOut=nullptr) const;
};

struct FFluxNode
{
    const TCHAR* Name;
    const TCHAR* Effect;
    void (*Apply)(FFluxSkills&, int32);
};

struct FFluxSpellNode
{
    const TCHAR* Name;
    const TCHAR* Effect;
};

// Snapshot at cast time. Distance is in cm, timers in seconds, Heal and Shield in HP.
struct FFluxSpellStats
{
    float Cost=0, Damage=0, Cooldown=0, Radius=0, Duration=0, Interval=0;
    float Stun=0, Heal=0, Shield=0;
    int32 Count=0;
    bool Echo=false, Execute=false, Leech=false;
    bool Focused=false;
    int32 Form=0, Gift=0; // Companion role at cast, not a live reference.
    int32 Mode=0, Budget=0;
    float Reach=0, Pull=0;
};

USTRUCT()
struct FFluxSpellRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) int32 Experience=0;
    UPROPERTY(SaveGame) TArray<uint8> Ranks;
    UPROPERTY(SaveGame) int32 Grade=0;
    UPROPERTY(SaveGame) int32 BookRank=0;
    UPROPERTY(SaveGame) int32 CatalystMask=1;
    UPROPERTY(SaveGame) int32 ActiveCatalyst=0;
    UPROPERTY(SaveGame) int32 HuntSteps=0;
    UPROPERTY(SaveGame) int32 HuntWave=0;
    // Optional school branches. An old record keeps the original spell.
    UPROPERTY(SaveGame) int32 Evolution=0;
    UPROPERTY(SaveGame) int32 Incantation=0;
};

USTRUCT()
struct FFluxRoll
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) int32 Quality = 0;
    UPROPERTY(SaveGame) int32 ItemLevel = 1;
    UPROPERTY(SaveGame) int32 Primary = 0;
    UPROPERTY(SaveGame) int32 Secondary = 0;
    UPROPERTY(SaveGame) int32 FirstValue = 0;
    UPROPERTY(SaveGame) int32 SecondValue = 0;
    UPROPERTY(SaveGame) int32 Serial = 0;
    UPROPERTY(SaveGame) int32 ChipA = 0;
    UPROPERTY(SaveGame) int32 ChipB = 0;
    UPROPERTY(SaveGame) int32 RankA = 0;
    UPROPERTY(SaveGame) int32 RankB = 0;
    UPROPERTY(SaveGame) int32 Frame = 0;
    UPROPERTY(SaveGame) int32 Tuning = 0;
    UPROPERTY(SaveGame) bool Favorite = false;
    UPROPERTY(SaveGame) int32 Engraving = 0;
    UPROPERTY(SaveGame) int32 EngravingRank = 0;
    UPROPERTY(SaveGame) int32 Refinement = 0;
    UPROPERTY(SaveGame) int32 PrecisionXP = 0;
    UPROPERTY(SaveGame) int32 TemperHits=0;
    UPROPERTY(SaveGame) bool Refract=false;
    UPROPERTY(SaveGame) int32 LearnedTraits=0;
    UPROPERTY(SaveGame) int32 ActiveTrait=-1;
    Tempest::FGear TempestGear(bool IsOwned=true) const {return {IsOwned,Quality,Primary,Secondary,SecondValue};}
    Tempest::FAlternate Alternate() const {return {LearnedTraits,ActiveTrait};}
    int32 EffectiveSecondary() const
    {
        return ActiveTrait<0?Secondary:Tempest::Effective(TempestGear(),Alternate());
    }
};

USTRUCT()
struct FPrismPair
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Kit=0;
 UPROPERTY(SaveGame) int32 A=-1;
 UPROPERTY(SaveGame) int32 B=-1;
};

USTRUCT()
struct FPrismMark
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Sector=0;
 UPROPERTY(SaveGame) int32 Earned=0;
 UPROPERTY(SaveGame) int32 Total=0;
};

UCLASS()
class UFluxSave : public USaveGame
{
    GENERATED_BODY()

public:
    UFluxSave();
    UPROPERTY(SaveGame) int32 Level = 1;
    UPROPERTY(SaveGame) int32 XP = 0;
    UPROPERTY(SaveGame) int32 Wave = 1;
    UPROPERTY(SaveGame) int32 Spec = 0;
    UPROPERTY(SaveGame) int32 Equipped = 0;
    UPROPERTY(SaveGame) int32 Kills = 0;
    UPROPERTY(SaveGame) TArray<int32> Owned;
    UPROPERTY(SaveGame) TArray<int32> GunXP;
    UPROPERTY(SaveGame) FFieldStudy FieldStudy;
    UPROPERTY(SaveGame) FLootPrefs Priorities;
    // Board, subject ID and target rank. Absent on older profiles.
    UPROPERTY(SaveGame) FIntVector TrainingGoal=FIntVector::ZeroValue;
    friend class FTrainingMapProfile;
    UPROPERTY(SaveGame) int32 CampaignSeed = 0;
    UPROPERTY(SaveGame) int32 BossKills = 0;
    UPROPERTY(SaveGame) int32 LastRewardedBossWave = 0;
    UPROPERTY(SaveGame) int32 SwarmPaidWave = 0;
    UPROPERTY(SaveGame) int32 SwarmBest = 0;
    UPROPERTY(SaveGame) int32 EliteRewardWave = 0;
    UPROPERTY(SaveGame) int32 Relic = 0;
    UPROPERTY(SaveGame) TArray<int32> RelicStock;
    UPROPERTY(SaveGame) int32 RelicVersion=0;
    // PvE Expedition. Room ownership derives from Wave, outside practice.
    // Pre-1.1 signed contracts keep their original district bosses.
    UPROPERTY(SaveGame) bool TrekFreshOpening=false;
    // Absence on older signed saves preserves their bounties and effects.
    UPROPERTY(SaveGame) bool TrekForecast=false;
    UPROPERTY(SaveGame) int32 TrekHall=0;
    UPROPERTY(SaveGame) int32 TrekLane=0;
    UPROPERTY(SaveGame) int32 TrekGun=-1;
    // Optional offhand study. A confirmed weapon ID plus one, or zero on old profiles.
    UPROPERTY(SaveGame) int32 TrekReserve=0;
    UPROPERTY(SaveGame) int32 TrekSeals=0;
    UPROPERTY(SaveGame) int32 TrekPaid=0;
    UPROPERTY(SaveGame) FBrassChart Isles;
    UPROPERTY(SaveGame) FFluxAstralLog Astral;
    // Indexed by the permanent relic source, never by a shuffled Warden card.
    UPROPERTY(SaveGame) TArray<uint8> WardenCrests;
    UPROPERTY(SaveGame) int32 CrestThrough=0;
    UPROPERTY(SaveGame) int32 LoomCode=0;
    UPROPERTY(SaveGame) int32 InlayBag=0;
    UPROPERTY(SaveGame) int32 InlayPin=-1;
    UPROPERTY(SaveGame) int32 InlayRecent=-1;
    UPROPERTY(SaveGame) TArray<int32> InlayFits;
    // One reversible Expedition pattern per owned weapon ID. Empty before first print.
    UPROPERTY(SaveGame) TArray<uint8> PatternCuts;
    // Expedition hunt collection. Three two-bit ranks and the last credited sector.
    UPROPERTY(SaveGame) int64 CaravanCores=0;
    UPROPERTY(SaveGame) TArray<int32> WakeStudy;
    UPROPERTY(SaveGame) int32 WakeWorn=0;
    UPROPERTY(SaveGame) int32 WakeTrack=1;
    UPROPERTY(SaveGame) int32 ZenithRank=0;
    UPROPERTY(SaveGame) int32 ZenithPaid=0;
    UPROPERTY(SaveGame) TArray<int32> PeakWins;
    UPROPERTY(SaveGame) TArray<int32> PeakStars;
    UPROPERTY(SaveGame) TArray<FDungeonRecord> DungeonStops;
    UPROPERTY(SaveGame) FVigilRecord VigilRecord;
    UPROPERTY(SaveGame) FTandemRecord Tandem;
    UPROPERTY(SaveGame) int32 RescuePaidWave=0;
    UPROPERTY(SaveGame) int32 TithePaidWave=0;
    UPROPERTY(SaveGame) int32 CaravanPaid=0;
    // Independent records. Existing profiles keep their loadout and travel
    // alone until the player calls a pet from Skills.
    UPROPERTY(SaveGame) int32 PetSlot=0;
    UPROPERTY(SaveGame) int32 MoonsailWave=0;
    UPROPERTY(SaveGame) int32 PursuitWave=0;
    UPROPERTY(SaveGame) int32 CourtStamp=0;
    UPROPERTY(SaveGame) int32 CourtBits=0;
    UPROPERTY(SaveGame) int32 SpillwayWave=0;
    UPROPERTY(SaveGame) TArray<int32> HuntRanks;
    UPROPERTY(SaveGame) TArray<uint8> HuntFitted;
    UPROPERTY(SaveGame) TArray<int32> PetXP;
    UPROPERTY(SaveGame) TArray<int32> PetTrees;
    UPROPERTY(SaveGame) TArray<int32> PetMedals;
    UPROPERTY(SaveGame) int32 PeakCrest=0;
    // The Last Signal is independent of room selection, Vault tickets and the relay beacons.
    UPROPERTY(SaveGame) TArray<int32> BeaconClears;
    UPROPERTY(SaveGame) int32 BeaconIssued=0;
    UPROPERTY(SaveGame) int32 BeaconActive=0;
    UPROPERTY(SaveGame) int32 BeaconMastered=0;
    UPROPERTY(SaveGame) int32 BeaconPick=0;
    UPROPERTY(SaveGame) int32 BeaconRisk=0;
    UPROPERTY(SaveGame) int32 BeaconStep=0;
    UPROPERTY(SaveGame) int32 BeaconSecrets=0;
    UPROPERTY(SaveGame) int32 BeaconEpoch=0;
    UPROPERTY(SaveGame) int32 EstuaryCycle=0;
    UPROPERTY(SaveGame) int32 EstuaryPaid=0;
    UPROPERTY(SaveGame) int32 EstuaryGold=0;
    UPROPERTY(SaveGame) int32 EstuaryViews=0;
    UPROPERTY(SaveGame) int32 EstuaryFinds=0;
    UPROPERTY(SaveGame) int32 EstuaryParcel=0;
    UPROPERTY(SaveGame) int32 EstuaryGun=-1;
    UPROPERTY(SaveGame) int32 EstuaryPlus=0;
    UPROPERTY(SaveGame) int32 EstuaryStamp=0;
    // Redoubt's session wallet is distinct from its monotone paid-wave cursor.
    UPROPERTY(SaveGame) int32 RedoubtSerial=0;
    UPROPERTY(SaveGame) int64 RedoubtThrough=0;
    UPROPERTY(SaveGame) TArray<int32> RedoubtRun;
    UPROPERTY(SaveGame) TArray<int32> RedoubtMedals;
    UPROPERTY(SaveGame) TArray<int64> ConfluenceBook;
    bool ConfluenceDial=false; // Session cue only. Never persisted.
    UPROPERTY(SaveGame) int32 OperaShow=0;
    UPROPERTY(SaveGame) int32 OperaSeason=0;
    UPROPERTY(SaveGame) int32 OperaAct=0;
    UPROPERTY(SaveGame) int32 OperaStamp=0;
    UPROPERTY(SaveGame) int32 OperaHard=0;
    UPROPERTY(SaveGame) int32 OperaFound=0;
    UPROPERTY(SaveGame) int32 OperaFast=0;
    UPROPERTY(SaveGame) TArray<int32> OperaPicks;
    UPROPERTY(SaveGame) TArray<int32> OperaBest;
    UPROPERTY(SaveGame) TArray<int32> OperaWins;
    UPROPERTY(SaveGame) TArray<int32> OperaProof;
    // Quick PvE passage. A seal holds the same target until the chest pays.
    UPROPERTY(SaveGame) TArray<int32> PassageWins;
    UPROPERTY(SaveGame) TArray<int32> PassageGold;
    UPROPERTY(SaveGame) TArray<int32> PassageClean;
    UPROPERTY(SaveGame) TArray<int32> PassageStamp;
    UPROPERTY(SaveGame) TArray<int32> PassageFast;
    UPROPERTY(SaveGame) int32 PassageSerial=0;
    UPROPERTY(SaveGame) int32 PassageVenue=0;
    UPROPERTY(SaveGame) int32 PassageSeed=0;
    UPROPERTY(SaveGame) int32 PassageRoom=0;
    UPROPERTY(SaveGame) int32 PassageFocus=-1;
    UPROPERTY(SaveGame) int32 PassageGun=-1;
    UPROPERTY(SaveGame) int32 PassageSecret=0;
    UPROPERTY(SaveGame) int32 PassageGoldRun=0;
    UPROPERTY(SaveGame) int32 PassageFell=0;
    UPROPERTY(SaveGame) int32 PassageMillis=0;
    UPROPERTY(SaveGame) int32 PassageChain=0;
    UPROPERTY(SaveGame) int32 PassageTour=0;
    UPROPERTY(SaveGame) TArray<int32> EstuaryWins;
    UPROPERTY(SaveGame) TArray<int32> EstuaryHero;
    UPROPERTY(SaveGame) int32 PeakAt=0;
    UPROPERTY(SaveGame) int32 PeakZone=-1;
    UPROPERTY(SaveGame) int32 PeakRisk=0;
    UPROPERTY(SaveGame) int32 PeakGun=-1;
    void TrekRepair();
    int32 TrekPay(int32& Gain,int32& Metal,bool& Fresh);
    UPROPERTY(SaveGame) int32 Scion=0;
    // Per-core preferences. Builds and loan copies never replace campaign progress.
    UPROPERTY(SaveGame) int32 KrakenMarks=0;
    UPROPERTY(SaveGame) int32 HydraMarks=0;
    UPROPERTY(SaveGame) int32 TideModes=0;
    int32 TideMarks(int32 Id)const;
    bool TideActive(int32 Id)const;
    bool ToggleTide(int32 Id);
    bool ScionFit(int32 Id);
    UPROPERTY(SaveGame) int32 RelicWave=0;
    UPROPERTY(SaveGame) int32 RelicFocus=0;
    UPROPERTY(SaveGame) int32 RelicMeter=0;
    UPROPERTY(SaveGame) bool RelicChosen=false;
    void RepairRelics();
    void LoanRelics();
    int32 RelicCopies(int32 Id)const;
    int32 RelicRank(int32 Id)const;
    FluxRelic::FLaw RelicLaw()const;
    bool FitRelic(int32 Id);
    FluxRelic::FClaim ClaimRelic(int32 Type,bool Warden,bool Practice,int32 Broken=0,int32 Interrupts=0);
    UPROPERTY(SaveGame) int32 CacheWave=0;
    UPROPERTY(SaveGame) int32 DistrictWave=0;
    UPROPERTY(SaveGame) int32 HighlineWave=0;
    UPROPERTY(SaveGame) int32 DriftWave=0;
    UPROPERTY(SaveGame) int32 RelayfallWave=0;
    UPROPERTY(SaveGame) int32 UndertowWave=0;
    UPROPERTY(SaveGame) int32 LongreachWave=0;
    UPROPERTY(SaveGame) int32 WhitecapWave=0;
    UPROPERTY(SaveGame) int32 RailheadWave=0;
 UPROPERTY(SaveGame) int32 SkyvaultWave=0;
 UPROPERTY(SaveGame) int32 CisternWave=0;
 UPROPERTY(SaveGame) int32 CanopyWave=0;
    UPROPERTY(SaveGame) int32 ZephyrWave=0;
    UPROPERTY(SaveGame) int32 CausewayWave=0;
    UPROPERTY(SaveGame) int32 WildcoastWave=0;
    UPROPERTY(SaveGame) int32 RainfrontWave=0;
    UPROPERTY(SaveGame) int32 HighcourtTicket=0;
    UPROPERTY(SaveGame) int64 HighcourtLedger=0;
    UPROPERTY(SaveGame) int64 HighcourtStars=0;
    UPROPERTY(SaveGame) int32 StormRosterWave=0;
    UPROPERTY(SaveGame) int32 CarillonRosterWave=0;
    UPROPERTY(SaveGame) int32 RootwakeRosterWave=0;
    UPROPERTY(SaveGame) int32 SummitRosterWave=0;
    UPROPERTY(SaveGame) int32 RouteRewardWave=0;
    UPROPERTY(SaveGame) int32 RoutesWon=0;
    UPROPERTY(SaveGame) int32 BeaconWave=0;
    UPROPERTY(SaveGame) int32 BeaconCount=0;
    UPROPERTY(SaveGame) int32 CacheMask=0;
    UPROPERTY(SaveGame) int32 SkystepWave=0;
    UPROPERTY(SaveGame) int32 SkystepMask=0;
    UPROPERTY(SaveGame) int32 WornHonor=0;
    UPROPERTY(SaveGame) int32 HonorClaims=0;
    friend class FFluxHonorsTest;
    friend void FluxHonorsTrial(class AField&,float);
    UPROPERTY(SaveGame) int32 Hero = 0;
    UPROPERTY(SaveGame) TArray<uint8> OutfitIds;
    UPROPERTY(SaveGame) TArray<int32> HeroRanks;
    UPROPERTY(SaveGame) TArray<int32> HeroPaths;
    UPROPERTY(SaveGame) TArray<int32> HeroChoices; // Three independent rows per hero, 0 default / 1 left / 2 right.
    // Append-only species slots. One bit per field, no per-kill records.
    UPROPERTY(SaveGame) int32 DossierSeen=0;
    UPROPERTY(SaveGame) int32 DossierFirst=0;
    UPROPERTY(SaveGame) int32 DossierSecond=0;
    UPROPERTY(SaveGame) int32 DossierStudied=0;
    UPROPERTY(SaveGame) int32 DossierPin=0;
    UPROPERTY(SaveGame) int32 DossierThrough=0;
    UPROPERTY(SaveGame) int32 Shards = 0;
    UPROPERTY(SaveGame) TArray<int32> Skins;
    UPROPERTY(SaveGame) int32 StyleBits = 1;
    UPROPERTY(SaveGame) int32 SkyMap=0;
    UPROPERTY(SaveGame) int32 SkyPaid=0;
    UPROPERTY(SaveGame) int32 SkyTicket=0;
    UPROPERTY(SaveGame) int32 BountyWave = 0;
    UPROPERTY(SaveGame) int32 CaseSector=0;
    UPROPERTY(SaveGame) int32 CaseFind=INDEX_NONE;
    void RepairCase();
    bool PrepareCase(bool Practice);
    GalleryCase::FQuote CaseOffer(int Side)const;
    bool CollectCase(const GalleryCase::FQuote& Q,bool Practice);
    FString DropDetail(int Id)const;
    UPROPERTY(SaveGame) int32 SluiceWave=0;
    UPROPERTY(SaveGame) int32 SluiceState=0;
    UPROPERTY(SaveGame) int32 GyreSector=0;
    UPROPERTY(SaveGame) int32 GyreMask=0;
    void RepairSluice();
    Canal::FQuote ValveOffer(int Site) const;
    bool TurnValve(const Canal::FQuote& Shown,bool Practice);
    UPROPERTY(SaveGame) int32 SurveyWave=0;
    UPROPERTY(SaveGame) int32 SurveyMask=0;
    UPROPERTY(SaveGame) int32 SurveyPaid=0;
    Sounding::FLog SurveyLog()const;
    void RepairSurvey();
    bool SurveyScan(int Sector,int Index,bool Practice);
    Sounding::FOffer SurveyOffer(int Kind)const;
    bool SurveyGrant(const Sounding::FOffer& Asked,bool Practice);
    static FString FormatAffix(int32 Stat,int32 Value);
    UPROPERTY(SaveGame) int32 Contracts = 0;
    UPROPERTY(SaveGame) int32 TrailWave=0;
    UPROPERTY(SaveGame) int32 TrailTier=0;
    UPROPERTY(SaveGame) int32 FoundryWave=0;
    UPROPERTY(SaveGame) int32 FoundryTier=0;
    UPROPERTY(SaveGame) int32 Alloy = 0;
    UPROPERTY(SaveGame) int32 FocusGun = -1;
    UPROPERTY(SaveGame) int32 BrassPaid=0;
    UPROPERTY(SaveGame) int32 BrassBank=0;
    BrassBook::Card Drill;
    int32 BrassStatus=0,BrassReceipt=INDEX_NONE,BrassGain=0;
    int32 BrassNext(int32 Id)const;
    int32 BrassDown(int32 Tagged,bool Campaign,float Now=0);
    FString BrassHint(int32 Id)const;
    UPROPERTY(SaveGame) int32 FocusProgress = 0;
    UPROPERTY(SaveGame) FSalvageBook Requests;
    UPROPERTY(SaveGame) TArray<FFluxPreset> Presets;
    UPROPERTY(SaveGame) FFluxEdgeLocker Edges;
    UPROPERTY(SaveGame) FFluxBench Bench;
    UPROPERTY(SaveGame) FFluxAttire Attire;
    UPROPERTY(SaveGame) FFluxKitBag Kits;
    UPROPERTY(SaveGame) FFluxVocation Vocation;
    int32 Calling()const{return Vocation.Active(Spec);}
    int64 CallingBuild()const{return Vocation.Code(Calling());}
    FString CallingName()const{return FString(ANSI_TO_TCHAR(FluxClasses::Roster[Calling()].Name));}
    int32 ClassLevel()const{return Bench.Loan?FluxClasses::Levels[FluxClasses::Budget-1]:Level;}
    int32 ClassRank(int32 Id=-1)const{return Bench.Loan?FluxMastery::MaxRank:Vocation.Mastery(Id<0?Calling():Id);}
    int32 ClassPoints(int32 Id=-1)const{return FluxMastery::Budget(ClassLevel(),ClassRank(Id));}
    FluxMastery::FWorn Attunement(int32 Id)const{return FluxMastery::Wearing(Id,Gun().Model,EdgeLaw::Family(Edges.Worn()),Plate,SpellSlot(0),SpellSlot(1));}
    int32 ClassCrest()const{return FluxMastery::Crest(ClassRank(),Attunement(Calling()).Total());}
    float ClassEdgePower(int32 Item)const;
    void ApplyClass(int32 Item,FFluxSkills& Info)const;
    int32 CallingFocus()const{return Vocation.FocusOf(Calling());}
    bool ChooseCalling(int32 Id,int64 Value,int32 Pins=INDEX_NONE){return Vocation.Set(Spec,ClassLevel(),Id,Value,Pins,Bench.Loan);}
    UPROPERTY(SaveGame) bool QuickEnabled=false;
    UPROPERTY(SaveGame) TArray<int32> QuickSlots;
    void RepairQuick();
    int QuickId(int Slot) const;
    bool QuickAssign(int Slot,int Id);
    int QuickFill(int First);
    UPROPERTY(SaveGame) TArray<int32> TechniqueCodes;
    void RepairLens();
    int LensCode(int S)const;
    bool LensSelect(int R,int Side);
    UPROPERTY(SaveGame) int32 PrismMask=0;
    UPROPERTY(SaveGame) int32 PrismClaim=0;
    UPROPERTY(SaveGame) int32 PrismTarget=0;
    UPROPERTY(SaveGame) TArray<FPrismPair> PrismKits;
    UPROPERTY(SaveGame) TArray<FPrismMark> PrismMastery;
    int32 PrismKit(int32 Id) const;
    int32 PrismPart(int32 Id,int32 Slot) const;
    bool PrismGold(int32 Part) const;
    bool PrismFit(int32 Id,int32 Kit);
    int32 PrismReward();
    void PrismRepair();
    bool PrismCredit(int32 Part);
    // A single worn plate. Only progression and the standing order persist.
    UPROPERTY(SaveGame) TArray<int32> PlateStock;
    // Stable indices for each independent 15-node board. A legacy save starts unspent.
    UPROPERTY(SaveGame) TArray<int32> ClassTraining;
    UPROPERTY(SaveGame) TArray<int32> OperatorTraining;
    UPROPERTY(SaveGame) TArray<int32> WeaponTraining;
    UPROPERTY(SaveGame) TArray<int32> SpellTraining;
    UPROPERTY(SaveGame) TArray<int32> ArmorTraining;
    UPROPERTY(SaveGame) int32 Plate=INDEX_NONE;
    UPROPERTY(SaveGame) int32 Lining=0;
    UPROPERTY(SaveGame) int32 PlateWave=0;
    UPROPERTY(SaveGame) int32 PlateOrder=INDEX_NONE;
    UPROPERTY(SaveGame) int32 PlatePhase=0;
    int32 PlateRank(int32 Id) const;
    void RepairArmor();
    bool FitPlate(int32 Id,int32 Style);
    bool BuyPlate(int32 Id,const UndertowPlate::FQuote& Bid);
    UndertowPlate::FFind ClaimPlate(bool Practice);
    UPROPERTY(SaveGame) TArray<int32> Doctrines; // Five rows per spec. Zero or column + 1.
    UPROPERTY(SaveGame) TArray<FFluxRoll> Rolls;

    Tempest::FDraft TempestDraft() const;
    int32 BeginTempest(bool Practice);
    int32 CloseTempest(bool Practice);
    bool GrantRouteReward(bool Practice);
    int32 TrailPaid() const;
    bool PayTrail(int32 Sector,int32 Grade,int32 SourceGun,bool Practice,int32& RewardId,int32& Amount);
    Tempest::FStatus CheckTempest(int32 Id,Tempest::EAction Action,int32 Choice,bool Practice) const;
    Tempest::FStatus ApplyTempest(int32 Id,Tempest::EAction Action,int32 Choice,bool Practice);

    UPROPERTY(SaveGame) int32 JourneyId=0; // Stable FluxJourney:: IDs, separate slot banks.
    UPROPERTY(SaveGame) int32 BreakshoreWave=0;
    UPROPERTY(SaveGame) int32 LifelineFreight=0;
    UPROPERTY(SaveGame) int32 LifelineLosses=0;
    UPROPERTY(SaveGame) int32 OutlandsSite=12;
    UPROPERTY(SaveGame) int64 OutlandsTaken=0;
    UPROPERTY(SaveGame) int64 OutlandsLines=0;
    UPROPERTY(SaveGame) int64 OutlandsRivals=0;
    UPROPERTY(SaveGame) int64 OutlandsSeen=0;
    UPROPERTY(SaveGame) int64 OutlandsSalvage=0;
    UPROPERTY(SaveGame) int32 OutlandsCycle=0;
    UPROPERTY(SaveGame) TArray<int32> OutlandsJobs;
    // Keep the legacy fields as the current 50-tile atlas. Crossing swaps
    // this bank in one operation. Old profiles start on Lantern Coast.
    UPROPERTY(SaveGame) int32 OutlandsReach=0;
    UPROPERTY(SaveGame) int32 OutlandsOtherSite=12;
    UPROPERTY(SaveGame) int32 OutlandsOtherCycle=0;
    UPROPERTY(SaveGame) int64 OutlandsOtherTaken=0;
    UPROPERTY(SaveGame) int64 OutlandsOtherLines=0;
    UPROPERTY(SaveGame) int64 OutlandsOtherRivals=0;
    UPROPERTY(SaveGame) int64 OutlandsOtherSeen=0;
    UPROPERTY(SaveGame) int64 OutlandsOtherSalvage=0;
    UPROPERTY(SaveGame) TArray<int32> OutlandsOtherJobs;
    UPROPERTY(SaveGame) int32 DockPath=0;
    UPROPERTY(SaveGame) TArray<int32> DockXP;
    UPROPERTY(SaveGame) int32 ProfileSlot=0; // Original checkpoints default to the first profile.
    static UFluxSave* Load(int32 Journey=0,int32 Profile=0);
    bool Store();
    bool ReadOnly() const { return SessionLocked; }
    bool Recovered() const { return UsingBackup; }
    int64 SaveRevision() const { return Revision; }

    static int32 GunCount();
    static const FFluxGun& Gun(int32 Id);
    const FFluxGun& Gun() const { return Gun(Equipped); }

    const TCHAR* SpecName() const;
    const TCHAR* SpecBonus() const;
    void CycleSpec();
    static constexpr int32 Nodes = 15;
    static constexpr int32 Budget = 24;
    const FFluxNode& Node(int32 Id) const;
    const TCHAR* Branch(int32 Column,int32 PageNode=0) const;
    int32 Points(int32 PageNode=0) const;
    int32 AscensionBudget() const;
    int32 DoctrineBudget() const { return FMath::Clamp((Level+10)/20,0,5); }
    int32 DoctrinePick(int32 Row) const;
    int32 SignaturePercent(int32 Id,bool Secondary) const;
    static constexpr int32 MaxRarity=11;
    static constexpr int32 MaxTier=16;
    UPROPERTY(SaveGame) TArray<int32> DungeonReceipts;
    UPROPERTY(SaveGame) int32 DungeonAscended=0;
    UPROPERTY(SaveGame) int32 OriginalAwards=0;
    int32 DungeonPay(int32 Zone,int32 WinCounter,bool Excellence);
    int32 DungeonStage(int32 Zone)const;
    bool CanFind(int32 Id)const;
    void RepairDungeons();
    static bool KilnGun(int32 Id){return KilnGrowth::Gun(Id);}
    static bool GlassGun(int32 Id){return Glassworks::Gun(Id);}
    static bool CanTemper(int32 Id){return KilnGun(Id)||GlassGun(Id)||StarKit::Gun(Id)||BrassBook::Gun(Id)||AuroraBook::Gun(Id)||AfterstormBook::Gun(Id)||Highwater::Gun(Id)||Archipelago::Gun(Id)||Arsenal::Gun(Id);}
    bool Attuned(int32 Id) const
    {
        const auto& R=Roll(Id);
        return (R.FirstValue>0&&StarKit::Fits(Id,R.Primary))||
            (R.SecondValue>0&&StarKit::Fits(Id,R.EffectiveSecondary()));
    }
    FString ConduitText(int32 Id) const;
    bool SwapTemper(int32 Id);
    int32 TemperRank(int32 Id) const {return CanTemper(Id)?KilnGrowth::Rank(Roll(Id).TemperHits):0;}
    FString TemperText(int32 Id) const;
    static int32 TierLevel(int32 Tier);
    static int32 ArtFamily(int32 Id);
    int32 ArtBudget(int32 Id) const;
    int32 ArtPoints(int32 Id) const;
    int32 ArtRank(int32 Id,int32 Index) const;
    int32 EngravingPower(int32 Id) const;
    static const TCHAR* EngravingName(int32 Index);
    FString EngravingText(int32 Id,int32 Index) const;
    FString PrecisionText(int32 Id) const;
    int32 PrecisionRank(int32 Id) const;
    void AwardPrecision(bool Headshot,float Range,int32* Earlier=nullptr);
    int32 Rank(int32 Id) const;
    int32 MaxRank(int32 Id) const;
    FString Requirement(int32 Id) const;
    bool Learn(int32 Id);
    bool Refund(int32 Id);
    bool Respec(int32 PageNode=0);
    FFluxSkills Skills() const;
    bool Equip(int32 Id);
    int32 CycleId(int32 Delta) const;
    void Cycle(int32 Delta);

    // Schools are shared by all heroes and specializations. Accept local 0..8
    // and page-relative 60..68 so both UI and automation use the same rules.
    static constexpr int32 SchoolCount=8;
    static constexpr int32 CatalystCount=9;
    static const TCHAR* SpellName(int32 School);
    static const FFluxSpellNode& SpellNode(int32 School,int32 NodeId);
    static int32 SpellMax(int32 NodeId);
    int32 SpellRank(int32 School,int32 NodeId) const;
    int32 SpellPoints(int32 School) const;
    FString SpellRequirement(int32 School,int32 NodeId) const;
    bool SpellLearn(int32 School,int32 NodeId);
    bool SpellRefund(int32 School,int32 NodeId);
    bool SpellReset(int32 School);
    int32 SpellCareerXP(int32 School)const{return Spellbooks.IsValidIndex(School)?Spellbooks[School].Experience:0;}
    int32 SpellMK(int32 School) const;
    int32 EvolutionMK(int32 SchoolId)const;
    int32 VerseMK(int32 SchoolId)const;
    int32 VerseChoice(int32 SchoolId)const;
    bool SetVerse(int32 SchoolId,int32 Form);
    int32 EvolutionCode(int32 SchoolId)const;
    bool SetEvolution(int32 SchoolId,int32 Code);
    int32 SpellProgress(int32 School) const;
    int32 SpellNeed(int32 School) const;
    void AwardSpellXP(int32 School,int32 Amount);
    int32 SpellSlot(int32 SlotIndex) const;
    bool EquipSpell(int32 SlotIndex,int32 School);
    FFluxSpellStats Spell(int32 School) const;

    UPROPERTY(SaveGame) int32 MoonShield=0;
    UPROPERTY(SaveGame) int32 MoonHart=0;
    UPROPERTY(SaveGame) int32 MoonShieldWave=0;
    UPROPERTY(SaveGame) int32 MoonHartWave=0;
    UPROPERTY(SaveGame) int32 MoonBossWave=0;
    UPROPERTY(SaveGame) int32 MoonTarget=0;
    UPROPERTY(SaveGame) int32 MoonChoice=0;
    MoonBond::Record Bond() const;
    int32 WolfForm() const;
    int32 WolfGift() const;
    bool SelectWolf(int32 Form,int32 Gift);
    bool TrackWolf(int32 Form);
    int32 FindWolf(int32 Enemy,bool FirstBoss,bool Eligible);
    int32 TomeGrade(int32 School) const;
    int32 TomeRank(int32 School) const;
    FString RollTome(bool Elite);
    int32 IsleTome(int32 School,int32 Grade,int32 Gain);

    UPROPERTY(SaveGame) int32 RitualSlot=INDEX_NONE;
    UPROPERTY(SaveGame) int32 RitualTarget=INDEX_NONE;
    UPROPERTY(SaveGame) int32 RitualBonusWave=0;
    static const TCHAR* RitualName(int32 School);
    int32 RitualProgress(int32 School) const;
    bool RitualOwned(int32 School) const;
    bool RitualClaimed(int32 School) const;
    bool RitualAction(int32 School,bool Clear,bool Practice);
    int32 RitualCredit(int32 EnemyType,bool FirstBoss,bool Practice);
    UPROPERTY(Transient) int32 LastTomeSchool=INDEX_NONE;
    UPROPERTY(Transient) int32 LastTomeGrade=0;
    UPROPERTY(SaveGame) int32 SigilKnown=0;
    UPROPERTY(SaveGame) int32 SigilEtched=0;
    UPROPERTY(SaveGame) int32 SigilWave=0;
    VanguardInk::Shelf SigilShelf() const;
    int32 EarnSigil(int32 Kind,bool Broken,bool Eligible);
    bool SetSigil(int32 School,int32 Kind);
    FFluxSpellStats PreviewSigil(int32 School) const;
    int32 Catalyst(int32 School) const;
    bool CatalystOwned(int32 School,int32 Id) const;
    bool CycleCatalyst(int32 School);
    static const TCHAR* CatalystName(int32 Id);
    static const TCHAR* CatalystText(int32 Id);

    int32 NextXP() const;
    int32 GunLevel(int32 Id) const;
    int32 LegacyMK(int32 GunId)const;
    int32 LegacyCode(int32 GunId)const;
    bool SetLegacy(int32 GunId,int32 Word);
    int32 GunNextXP(int32 Id) const;
    void AwardMastery(int32 Amount);
    float MaxHP() const;
    float Cooldown() const;
    float DamageFor(int32 Id) const;
    float MagazineBase(int32 Id) const;
    int32 MagazineFor(int32 Id) const;
    float ReloadFor(int32 Id) const;
    float Damage() const;
    int32 Magazine() const;
    float ReloadTime() const;
    float IntervalFor(int32 Id) const;
    float SpreadFor(int32 Id) const;
    float DPSFor(int32 Id) const;
    FFluxOffense Offense() const;
    float HitBonus(bool Crit, bool Boss, bool Stunned, float TargetHP, float Aim, float Range, int32 Ammo, bool Technique=false) const;
    int32 Rarity(int32 Id) const;
    FLinearColor LootColor(int32 Id) const;
    const TCHAR* RarityName(int32 Id) const;
    static const TCHAR* GradeText(int32 Grade);
    static FLinearColor GradeColor(int32 Grade);
    const FFluxRoll& Roll(int32 Id) const;
    FString AffixText(int32 Id, bool Secondary) const;
    int32 SignatureTier(int32 Id) const;
    const TCHAR* SignatureName(int32 Id) const;
    static const TCHAR* WeaponBehavior(int32 Id);
    FString SignatureText(int32 Id, bool Secondary) const;
    FString LootNotice(int32 Id) const;
    VaultTrail::FHistory Findings;
    int32 RollLoot(bool Elite,VaultTrail::ESource Source=VaultTrail::ESource::Normal,int32 BossFloor=0);
    void GrantAlloy(int32 Amount);
    int32 GrantStudySparks(int32 Amount);
    int32 ForgeCost(int32 Id,int32 Row) const;
    FString ForgeLock(int32 Id,int32 Row) const;
    bool Forge(int32 Id,int32 Row);

    // Return the new or upgraded catalog ID, already permanently owned, or INDEX_NONE.
    int32 Kill(bool Melee=false);
    int32 Advance();

private:
    friend struct FFluxContinuity;
    friend struct FJourneyHub;
    friend class FFluxSignalLedger;
    friend class FFluxEstuaryLedger;
    friend class FFluxPlaybill;
    friend class FFluxPassageTest;
    friend class FFluxRedoubtBankTest;
    friend class FConfluenceLedgerTest;
    friend class FFluxContinuityTest;
    friend class FFluxBoardProfile;
    friend class FFluxAuroraAwards;
    friend class FFluxAuroraPassageTest;
    friend class FFluxSummitProgressTest;
    friend class FFluxZenithTest;
    friend class FFluxZenithVigil;
    friend struct FZenithWallet;
    // Process-only guards. Never copied by Unreal serialization or practice profiles.
    const struct FFluxStorage* SessionOwner=nullptr;
    TArray<uint8> OnDisk[2];
    bool SlotExists[2]={};
    bool SessionLocked=false;
    bool UsingBackup=false;
    UPROPERTY(SaveGame) int32 CheckpointFormat=0;
    UPROPERTY(SaveGame) int64 Revision = 0;
    UPROPERTY(SaveGame) int32 TempestSelected=0;
    UPROPERTY(SaveGame) int32 TempestTier=0;
    UPROPERTY(SaveGame) int32 TempestWave=0;
    UPROPERTY(SaveGame) int32 TempestPaid=0;
    UPROPERTY(SaveGame) int32 Sparks=0;
    UPROPERTY(SaveGame) int32 TempestDuplicates=0;
    UPROPERTY(SaveGame) int32 TempestLastRoll=0;
    UPROPERTY(SaveGame) bool TempestSuspended=false;
    bool TempestCampaign=false;
    void WriteTempest(const Tempest::FDraft& D);
    void NormalizeTempest();
    void TempestDrop(bool Unchanged);
    friend class FFluxSoundingProfile;
    friend class FSluiceAccountTest;
    friend class FFluxTempestProgressTest;
    friend struct FTempestTestAccess;
    friend struct FFluxSalvageChecks;
    UPROPERTY(SaveGame) int32 DryKills = 0;
    UPROPERTY(SaveGame) int32 LootSerial = 0;
    friend class FAfterProfileTest;
    friend class FSolsticeProfileTest;
    friend class FFurnacePilotTest;
    friend class FFluxGallerySaveTest;
    int LastCaseDrop=INDEX_NONE,LastCaseA=0,LastCaseB=0,LastCaseGrade=0,LastCaseXP=0,LastCaseAlloy=0;
    bool LastWasNew = false;
    UPROPERTY(SaveGame) TArray<int32> SkillRanks;
    UPROPERTY(SaveGame) TArray<int32> AdvancedRanks;
    UPROPERTY(SaveGame) TArray<uint8> WeaponRanks;
    UPROPERTY(SaveGame) TArray<uint8> MasteryPaths;
    void RepairGunLegacies();
    friend class FGunLegacyProfile;
    UPROPERTY(SaveGame) TArray<FFluxSpellRecord> Spellbooks;
    UPROPERTY(SaveGame) TArray<int32> EquippedSpells;
    UPROPERTY(SaveGame) int64 TomeSerial=0;
    UPROPERTY(SaveGame) int32 DryTomes=0;
    UPROPERTY(SaveGame) int32 EliteCycle=0;
    void NormalizeSpells();
    void NormalizeRituals();
    FFluxSpellStats SpellWith(int32 School,int32 Gear) const;
    void WriteBond(const MoonBond::Record& State);
    friend class FFluxRitualTest;
    friend class FFluxFoundryHoldTest;
    void ValidateSpells(int32 School);
    friend class FFluxArcanumTest;
    friend class FFluxEvolutionProfile;
    friend class FSpellVerseProfile;
    friend class FFluxCrownBookTest;
    friend class FFluxGardenTest;
    friend class FVanguardSigilTest;
    FFluxSkills SkillsFor(int32 Id) const;
    void ValidateTree(int32 PageNode=0);
    friend class FFluxTreeTest;
    friend class FHighlineCrewTest;
    friend class FStarfallCrewTest;
    friend class FFluxLootTest;
    friend class FFluxAscensionTest;
    friend class FFluxMasteryTest;
    friend class FFluxEclipseLootTest;
    friend class FFluxLodestarLootTest;
    friend class FFluxBrassArsenal;
    friend class FFluxCircuitSaveTest;
    friend class FFluxBreaklineLootTest;
    friend class FFluxVectorLootTest;
    friend class FFluxKilnLootTest;
    friend class FFluxGlassLootTest;
    friend class FFluxVaultDrops;
    friend class FLootPrioritiesTest;
    friend void FluxVaultTrial(class AField&,float);
    friend struct FProofRoom;
    friend struct FLoadoutRules;
    friend class FLoadoutRecallTest;
    friend class FFluxVocationPersistence;
    friend class FFluxSkillForks;
    friend class FFluxSecondCast;
    friend class FFluxWardrobeMemoryTest;
    friend class FFluxOperatorPersistence;
    friend class FFluxBenchTest;
    friend class FFluxEdgeTest;
    friend class FFluxEdgeArtsStudy;
    friend class FFluxWakecraft;
    friend class FFluxSpellLoom;
    friend class FFluxPatternLedger;
    friend class FFluxArsenalCollectionTest;
    friend class FFluxArmorProfileTest;
    friend class FFluxInlayTest;
    friend class FFluxRelicProfileTest;
    friend class FLensProfileTest;
    friend class FFluxDossierTest;
    friend class FPathProfileTest;
    friend class FFluxTeamDrive;
    friend class AField;
    void Normalize();
    friend class FDriftTrailTest;
    float Bonus(int32 Id, int32 Stat) const;
};
