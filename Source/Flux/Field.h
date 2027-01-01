#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Arena.h"
#include "Progress.h"
#include "ArcCombat.h"
#include "Resonance.h"
#include "DriftHunt.h"
#include "Breakline.h"
#include "Kiln.h"
#include "Nightglass.h"
#include "Brassline.h"
#include "AuroraFire.h"
#include "AfterstormFire.h"
#include "Lodestar.h"
#include "NightglassRender.h"
#include "Technique.h"
#include "Quickdraw.h"
#include "Stronghold.h"
#include "IsleRun.h"
#include "SectorReport.h"
#include "SpellLoom.h"
#include "WeaponPatterns.h"
#include "Summit.h"
#include "DungeonTrail.h"
#include "Lightkeeper.h"
#include "EstuaryTravel.h"
#include "OperaTravel.h"
#include "PassageTravel.h"
#include "Redoubt.h"
#include "Zenith.h"
#include "Vigil.h"
#include "Rescue.h"
#include "SkyTithe.h"
#include "Spillway.h"
#include "Caravan.h"
#include "FoldedCourt.h"
#include "ZenithHarness.h"
#include "Workshop.h"
#include "Soundings.h"
#include "Strongbox.h"
#include "Heirloom.h"
#include "Skystep.h"
#include "Lighthouse.h"
#include "Dossier.h"
#include "Circuit.h"
#include "Sluice.h"
#include "RelayRun.h"
#include "CrewPanel.h"
#include "Furnace.h"
#include "Firefly.h"
#include "Sunprint.h"
#include "OperatorPowers.h"
#include "PetTeam.h"
#include "WildDuets.h"
#include "GunLegacy.h"
#include "Fieldcraft.h"
#include "PetEscort.h"
#include "Weatherline.h"
#include "PetDesk.h"
#include "TalentDeck.h"
#include "AfterCombat.h"
#include "Helio.h"
#include "Swarm.h"
#include "Rituals.h"
#include "Bonds.h"
#include "Vanguard.h"
#include "VanguardVisual.h"
#include "Insignia.h"
#include "Wildhunt.h"
#include "FieldOrders.h"
#include "SupportLine.h"
#include "Breakaway.h"
#include "DoorPlay.h"
#include "Breadcrumbs.h"
#include "FieldOps.h"
#include "WildhuntVisual.h"
#include "DriftOrrery.h"
#include "Carillon.h"
#include "Rootwake.h"
#include "TitanBeam.h"
#include "Riptide.h"
#include "Slipstream.h"
#include "Windstep.h"
#include "GalleryFlight.h"
#include "Meridian.h"
#include "HandRig.h"
#include "VectorRig.h"
#include "KilnRender.h"
#include "VectorFire.h"
#include "CrewMotion.h"
#include "Proofroom.h"
#include "Armor.h"
#include "Inlay.h"
#include "Crossstitch.h"
#include "Starfall.h"
#include "Relics.h"
#include "Sightline.h"
#include "PadCheck.h"
#include "Rejoin.h"
#include "TitleActions.h"
#include "OpeningRanks.h"
#include "FieldLife.h"
#include "Waymarks.h"
#include "AcousticBank.h"
#include "BladeView.h"
#include "WorkshopRig.h"
#include "BenchDesk.h"
#include "GearStudio.h"
#include "EdgeFight.h"
#include "OutputCabinet.h"
#include "AetherBursts.h"
#include "FlightDeck.h"
#include "VocationDesk.h"
#include "VocationAction.h"
#include "DemoReel.h"
#include "VocationCast.h"
#include "JourneyHub.h"
#include "OpticMount.h"
#include "OpticZoom.h"
#include "SightlineVisual.h"
#include "StudioMotion.h"
#include "OperatorPaths.h"
#include "PrismForge.h"
#include "MaelVisual.h"
#include "SummitCombat.h"
#include "Aviary.h"
#include "AirGate.h"
#include "OpalCourt.h"
#include "PrismHardware.h"
#include "ServiceRig.h"
#include "LodestarRender.h"
#include "BrasslineRender.h"
#include "AuroraRender.h"
#include "RivetAction.h"
#include "OutputRules.h"
#include "FluxRibbons.h"
#include "SunforgeFX.h"
#include "Intaglio.h"
#include "BrandCharm.h"
#include "BossPact.h"
#include "BossBrands.h"
#include "ThunderRun.h"
#include "DistrictWarm.h"
#include "VaultDesk.h"
#include "TrainingDesk.h"
#include "Rainfront.h"
#include "ImpactCue.h"
#include "Outlands.h"
#include "Lifeline.h"
#include "BreakshorePosts.h"
#include "BreakshoreReads.h"
#include "BreakshoreSignals.h"
#include "Field.generated.h"
class UProceduralMeshComponent;
namespace ShellBeasts { struct FRig; }
namespace Highcourt { struct FFight; }
namespace HighcourtArt { struct FLookahead; }
struct FHostile {
 FluxLife::FUnit Maneuver;
 TSharedPtr<Wildsignal::FRig> Wildlife;
 TSharedPtr<Ironfold::FRig> Walker;
 TSharedPtr<ShellBeasts::FRig> Shell;
 TSharedPtr<ConvoyGiants::FRig> Giant;
 RedoubtWave::FDrive Breach;
 int32 VaultGuard=-1,Captain=-1;
 TSharedPtr<ZenithHarness::FRig> Harness;
 BrassBook::Mark DrillTag;
 Vanguard::FUnit Patrol;
 Caravan::FUnit Caravan;
 FoldedCourt::FMember Court;
 TSharedPtr<CaravanVisual::FRig> CaravanRig;
 TSharedPtr<OpalCourt::FRig> Chorus;
 TSharedPtr<VanguardVisual::FRig> PatrolRig;
 ArcPair::FMark Reaction;
 Wildhunt::FUnit Hunt;
 WildhuntVisual::FRig Visual;
 SightlineVisual::FRig Sight;
 DriftOrrery::FRig Orrery;
 TSharedPtr<Carillon::FRig> Chimes;
 TSharedPtr<BrassIsles::FRig> Island;
 TWeakObjectPtr<USceneComponent> AstralLens;
 TSharedPtr<Rootwake::FRig> Bloom;
 Maelstrom::FMonster Surge;
 TSharedPtr<TitanBeam::FRig> Beacon;
 AActor* Actor=nullptr;
 USceneComponent* Limb[4]={};
 FPursuitState Pursuit;
 TSharedPtr<FurnacebackVisual::FRig> ForgeRig;
 TSharedPtr<RayvoltVisual::FRig> RayRig;
 Moonsail::FRigState Moon;
 TSharedPtr<MoonsailVisual::FRig> MoonRig;
 TSharedPtr<MaelVisual::FRig> Mael;
 TSharedPtr<SummitVisual::FRig> CrownRig;
 TSharedPtr<SummitCombat::FState> CrownFight;
 TSharedPtr<Highcourt::FFight> Diadem;
 BreakshoreReads::FImpact ArmorImpact;
 float CrownOpen=0,CrownTimer=0,CrownTellTime=0;
 int32 CrownPhase=0,CrownTell=0,CrownLit=0,CrownBroken=0;
 FVector Pos;
 float HP,Max,Scale,Phase=0,Attack=1,Stun=0,Flash=0;
 int32 Type=0,Pattern=0;
 float Lift=0,Wind=0,WindMax=1,Strike=0,Dash=0,Turn=180;
 FVector Lock=FVector::ZeroVector;
 bool Enraged=false;
 USceneComponent* Core=nullptr;
 float ChilledUntil=0,ArcUntil=0,FresnelUntil=0,SoakedUntil=0;
 float WaterLock=0,WellUntil=0;
 uint8 WaterReply=0;
 float Blocked=0,Burn=0,HeatTick=0,HeatDamage=0,Marked=0,Guard=0,Orbit=0;
 int Variant=0;
 int32 HeatSource=INDEX_NONE;
 float Armor=0,Exposure=0,Disrupt=0,PushCD=0,EvadeTime=0;
 float Strafe=0,Stride=0,Readiness=0; int Lane=0;
 bool Cloaked=false;
 bool OrderWind=false,RearTell=false;
 DoorPlay::FUnit Door;
 FFlankAction Signals;
 TSharedPtr<BreakshoreSignals::FCast> Ambush;
 Breakaway::FMember Pack;
 float Turbine=0,Panel=0,Wheel=0;
 int32 Discharges=0;
 TWeakObjectPtr<class UAudioComponent> WarningVoice;
 FVector Prev=FVector::ZeroVector;
 bool StitchProtected=false;
 bool Boss() const {return Type==5||Type==6||(Type>=11&&Type<=14)||(Type>=21&&Type<=26)||Type==DriftOrrery::Type||Type==Carillon::Type||Type==32||SummitDuel::Boss(Type);}
 bool Principal() const {return Boss()&&!Pursuit.Kind;}
 bool Flying() const {if(Maneuver.Custom())return Maneuver.Aerial();return Type==3||Type==6||Type==8||Type==14||Type==17||Type==20||Type==23||Type==26;}
 FVector At(float Height) const {return Pos+FVector(0,0,Lift+Height*Scale);}
};
struct FSupply {
 AActor* Actor;
 FVector Pos;
 int32 Type;
 int CacheBit=0;
 float Height() const {return Type==3?28:Type==2?80:57;}
};
struct FVolley {
 FVector Pos=FVector::ZeroVector,Velocity=FVector::ZeroVector;
 UStaticMeshComponent* Orb=nullptr;
 float Life=0,Power=0;
 FVector PreviousPawn=FVector::ZeroVector;
 bool StitchProtected=false;
 bool Thunder=false;
 bool BossStrike=false;
};
struct FZone {
 FVector Pos;
 UProceduralMeshComponent* Ring;
 float Life,Radius,Power;
 bool Wave=false,Spent=false;
 TArray<FVector> Contour[3]{},Warped{};
 Sunforge::EMark Element=Sunforge::EMark::Plain;
 int32 PactId=0;
 bool Thunder=false;
 bool BossStrike=false,Royal=false,Umbra=false; FVector Seam=FVector::ZeroVector;
};
struct FFloatText {
 FVector Pos;
 float Amount,Life;
 bool Crit;
 TWeakObjectPtr<AActor> Recipient;
};
namespace ImpactRig { struct FFall; }
struct FWreck {
 AActor* Body;
 FVector Start;
 float Age;
 TSharedPtr<Carillon::FRig> Chimes{};
 TSharedPtr<Rootwake::FRig> Bloom{};
 TSharedPtr<ImpactRig::FFall> Fall{};
};
struct FSpark {
 UStaticMeshComponent* Mesh;
 FVector Velocity;
 float Life;
 float Spin=0;
};
UCLASS()
class AFluxMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AFluxMode();
};
// Keep the native class path stable. Editor scripting also exposes CoreUObject.Field.
UCLASS(meta=(ScriptName="FluxField"))
class AField : public ACharacter {
 GENERATED_BODY()
public:
 AField();
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& View) override;
 UPROPERTY(Transient) TArray<TObjectPtr<AActor>> EyeShells;
 virtual void Tick(float Dt) override;
 UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
 UPROPERTY() TObjectPtr<UFluxSave> P;
 FJourneyHub Journey;
 FOpticMount Sights;
 FOpticZoom Optic;
 UPROPERTY(Transient) TArray<TObjectPtr<UFluxSave>> JourneyFiles;
 UPROPERTY(Transient) TArray<TObjectPtr<UFluxSave>> SlotFiles;
 int32 GatePage=0,GateMode=0,GateSlot=0;
 bool GateEnabled=false;
 float GateClock=0.f;
 void GateInput(APlayerController& PC);
 UFluxSave* PreviewSlot(int32 Mode,int32 Slot);
 bool SelectSlot(int32 Mode,int32 Slot);
 bool DeleteSlot(int32 Mode,int32 Slot);
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Weapon;
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> HandParts;
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> ArgentParts;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> LensGlyph;
 float NextLensFrame=0;
 void TickLens();
 void CloseLens();
 void PrepareLens();
 FFluxHandRig Hands;
 FKilnRender KilnView;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> FocusMesh;
 int32 BoundFocus=INDEX_NONE;
 void WearFocus();
 void RitualTest(float Previous);
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> VectorParts;
 FFluxVectorRig VectorView;
 FFluxVectorFire Vector;
 Wildhunt::FSquad Squad;
 FFieldOrders Orders;
 FSupportLine SupportLine;
 Breakaway::FTeam Packs;
 FDoorPlay Doorways;
 FBreadcrumbs Guideway;
 FFieldOps Foundry;
 FSoundings Soundings;
 FGalleryCase Cabinet;
 FLighthouse Lighthouse;
 FBattleDossier Dossier;
 FCircuit Circuit;
 FSluice Sluice;
 void HuntTest(float Previous);
 void OrreryTest(float Previous);
 FMeridian Meridian;
 FSlipstream Slip;
 FWindstep AirStep;
 FGalleryFlight Roofline;
 void PanelImpact(FVector Point,float Amount);
 void PaintHunt();
 float HuntImpact=0;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> HuntLines;
 void KilnTest(float Previous);
 void VectorTest(float Previous);
 void InsideTest(float Previous);
 FOpeningRanks Opening;
 FluxLife::FTraffic EnemyMotion;
 FFluxWaymarks Waymarks;
 FFluxEdgeFight Blades;
 FFluxBladeView BladeView;
 FWorkshopRig WorkshopRig;
 FBenchDesk BenchDesk;
 FGearStudio GearStudio;
 FKitBagMenu KitBag;
 FBenchFX BenchFX;
 FluxAcoustic::FStride Stride;
 Thunder::FRun Pursuers;
 DistrictWarm::FOrder Rehearsal;
 TArray<FHostile> Bots;
 FFluxRibbons Ribbons;
 FSunforgeFX Pyro;
 FBossPact BossPact;
 TSharedPtr<HighcourtArt::FLookahead> CourtLookahead;
 int32 PendingCourtHost=INDEX_NONE;
 FBossBrands Brands;
 FBrandCharm Tally;
 TArray<FSpark> Sparks;
 TArray<FVolley> Bolts;
 TArray<FSupply> Supplies;
 Heirloom::FDisplay Valises;
 Skystep::FTrail SkySteps;
 BreakshorePosts::FPair FieldPosts;
 TSharedPtr<BreakshoreReads::FBatch> ThreatMarks;
 void Scatter();
 void Trigger(int32 Index,int32 SourceGun=INDEX_NONE);
 void FillMag();
 bool SavePending=false,Firing=false,InNova=false;
 int32 KillChain=0;
 float Relay=0;
 int32 Anomaly=0;
 float Storm=0,BeamTime=0;
 FVector BeamStart=FVector::ZeroVector,BeamEnd=FVector::ZeroVector;
 UPROPERTY() TObjectPtr<UStaticMeshComponent> Beam;
 void Overload(FHostile& B);
 TArray<FZone> Zones;
 TArray<FFloatText> Numbers;
 TArray<FWreck> Wrecks;
 UPROPERTY() TObjectPtr<class UPointLightComponent> FlashLight;
 // UE reflection stores a 16-bit field offset. Keep component references
 // ahead of the large non-reflected activity and simulation records.
 UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Fittings;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> DisplayGun;
 UPROPERTY() TObjectPtr<UPointLightComponent> Bench;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FXPool;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> ReloadMag;
 UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;
 FFluxNav Nav;
 FRandomStream Dice;
 int32 Ammo=0,Left=0,Cursor=0,Seed=0;
 TMap<int32,int32> Mags;
 float HP=100,Fire=0,Reload=0,Heal=0,Pulse=0,Hit=0,Hurt=0,Kick=0,Aim=0,Walk=0,Spawn=0,Flow=0,ToastTime=0,Wait=0,Clock=0;
 bool Menu=false,Dead=false,Clear=false,Ready=false,Test=false,SaveFail=false;
 FString Toast,BossReport;
 float BossReportTime=0;
 void Sector();
 void EnterGauntlet();
 void ReturnHome();
 bool Practice=false;
 UPROPERTY() TObjectPtr<UFluxSave> Story;
 FProofRoom Proof;
 FFlightDeck Deck;
 FClassDesk Classes;
 FCallingCombat Calling;
 FPathCombat Arts;
 FReel Reel;
 float LodTimer=0;
 FSalvageScreen RequestMenu;
 FLoadoutMenu Builds;
 FFluxArmor Ward;
 FInlay Inlay;
 FFluxRelics Vault;
 void RelicTest(float Previous);
 void ArmorTest(float Previous);
 UPROPERTY(Transient) TObjectPtr<UFluxSave> LoadoutPreview;
 void LoadoutTest(float Previous);
 void SalvageTest(float Previous);
 UPROPERTY(Transient) TArray<TObjectPtr<UFluxSave>> ProofKits;
 UPROPERTY(Transient) TObjectPtr<UFluxSave> ProofPending;
 void ProofroomTest(float Previous);
 void AddBot(int32 Override=-1);
 void UpdateEnemies(float Dt);
 void Anim(FHostile& B,float Dt,float Speed);
 void EnemyAttack(FHostile& B);
 ImpactCue::FReport LastImpact;
 FOutlands Outlands;
 FLifeline Lifeline;
 void TakeHit(float Power,bool BossStrike=false,ImpactCue::FAttack From={});
 void Nova(FVector Point,float Factor,bool Routed=false);
 void Zone(FVector Point,float Radius,float Power,float Delay);
 void Bolt(FVector Start,FVector AimAt,float Speed,float Power);
 void UpdateFX(float Dt);
 void CatchLastBell(float Dt,float Remaining);
 void ResetFX();
 UStaticMeshComponent* Sprite(int32 Color,FVector At,FVector Size);
 void Trial(float Previous);
 int32 NextBoss=0,Biome=1,Node=0,Arc=0;
 StudioMotion::FStock CosmeticStock;
 float DashCD=0,Evade=0,Shield=0,Echo=0,Cast=0,Swap=0,Landing=0,LastZ=0,Shock=0,Roll=0,Age=0,SinceHit=0;
 FVector EchoPos=FVector::ZeroVector;
 bool Tree=false,Revived=false,Showcase=false,TrialMode=false,HasBoss=false,TrialFail=false;
 int32 TrialStep=0;
 FString BiomeLabel;
 void Equip();
 void Shoot();
 void Damage(int32 Index,float Amount,bool Crit=false,int32 SourceGun=INDEX_NONE);
 void Burst(FVector At,int32 Count,bool Blue=false);
 void Particle(FVector At,FVector V,FVector Size,float Life,bool Blue);
 void Message(FString Text,int32 Sound);
 void Store();
 void Simulate(float Dt);
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Badge;
 UPROPERTY() TObjectPtr<UPointLightComponent> SpellLight;
 bool HeroPage=false,Settings=false,Chart=false,BossPending=false,Expedition=false,Automation=false;
 FVaultDesk ArmoryDesk;
 FTrainingDesk TrainingDesk;
 int SettingsRow=0,HeroNode=0,LootSort=0,LootFilter=0,LayoutSeed=0,BossType=5;
 float Tune[8]={1,1,1,.13f,1,1,1,.45f};
 FSightline PadFeel;
 FPadCheck PadLink;
 FFireRejoin Rejoin;
 FOutputCabinet OutputCab;
 UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraSystem>> AetherArt;
 FAetherBursts Motes;
 float TemperReadyAt=0; // combat-age deadline, shared by every weapon
 void SightlineTest(float Previous);
 FVector2D Stick=FVector2D::ZeroVector;
 FString District;
 float PowerTime=0,HeroCD=0,LastCast=0,Slide=0;
 FLinearColor NoticeColor=FLinearColor::White;
 FIntaglio Mint;
 using FTrail=FIntaglio::FReceipt;
 TArray<FTrail> Trails;
 void ExpeditionTest(float Previous);
 void Options(bool Save);
 void BadgeSwap();
 void IndoorLoot();
 void HeroCast();
 FArcCombat Magic;
 FBreakline LineOps;
 FKiln Kiln;
 FNightglass Glass;
 FBrassline Brass;
 FAuroraFire Aurora;
 FLodestar Lode;
 FNightglassRender GlassView;
 FServiceRig Service;
 FLodestarRig LodeView;
 FBrasslineRig BrassView;
 FAuroraRig AuroraView;
 FAfterstormFire Afterstorm; FAtelierTransit Atelier;
 FAfterstormRig AfterstormView;
 FRivetAction RivetFX;
 FPrismForge Prism;
 FThreadField Stitch;
 FPrismHardware Hardware;
 FWorkshop Workshop;
 FTechnique Technique;
 FQuickdraw Quick;
 FAviary Aviary;
 FAirGate AirGate;
 FStronghold Trek;
 BrassIsles::FRun IsleRun;
 FSectorReport AfterAction;
 FSpellLoom Loom;
 FWeaponPatterns Patterns;
 FSummit Summit;
 FDungeonTrail Dungeon;
 FLightkeeper Lantern;
 FEstuaryTravel Estuary;
 FOperaTravel Opera;
 FPassageTravel Passage;
 FRedoubt Redoubt;
 FZenith Zenith;
 FVigil Vigil;
 FRescue Rescue;
 FSkyTithe Skiff;
 FSpillway Spillway;
 Caravan::FRun Convoy;
 FoldedCourt::FRoster CourtSeats;
 FCrewPanel CrewMenu;
 FOperatorPaths Paths;
 void PathTest(float Previous);
 FRitualMenu Rituals;
 FCompanionMenu Bonds;
 FInsignia Insignia;
 bool VanguardSpent=false;
 Crew::FCast ActiveCrew;
 FCrewMotion Mobility;
 FConstellation Constellation;
 FFurnacePowers Furnace;
 FFirefly Firefly;
 FPilotRites PilotRites;
 FOperatorDrive OperatorArt;
 FPetTeam Pets;
 Rainfront::FLinks WaterLinks;
 FWildDuets Duets;
 FGunLegacy GunTrack;
 FluxFieldcraft::FTraining Craft;
 FPetEscort PetEscort;
 FWeatherline Weatherline;
 FPetDesk PetDesk;
 FFluxTalentDesk TalentDesk;
 FAfterCombat After;
 FHelio Sol;
 FSwarmRun Swarm;
 void HighlineTest(float Previous);
 void HandTest(float Previous);
 void VistaTest(float Previous);
 FRelayRun Courier;
 FDriftHunt TrailHunt;
 void DriftHuntTest(float Previous);
 int32 ChallengeTier=0,TrialGate=0,FinalBounty=0;
 void RetuneChallenge(int32 NewTier);
 void TempestTest(float Previous);
 void RouteTrial(float Previous);
 void BreaklineTest(float Previous);
 int32 School=0,DropGrade=0;
 bool BindTrigger=false,BlockTrigger=false,SpellAim=false;
 float TomeTime=0,SpellNoteTime=0;
 FString TomeMessage,SpellNote;
 void ArcTest(float Previous);
 void GrantTome(FVector Location,bool Elite);
 void UseSpell(int32 Slot);
 void BookInput(APlayerController* PC,bool Accept,bool Left,bool Right);
 int ForgeRow=-1,StyleView=-1,Contract=0,Counted=0,LastTideLight=INDEX_NONE;
 float Bank=0, BankSpeed=0, StrafeTilt=0, Carry=0, ConfirmKill=0, ConfirmCrit=0;
 FluxTitle::FPointer Pointer;
 bool ConfirmQuit=false;
 float BarrelSpeed=0,BarrelAngle=0,Heat=0,FieldTick=0,BarrierPulse=0;
 FVector GravityWell=FVector::ZeroVector;
 void EclipsePower(float Dt);
 void EclipseStrike(FHostile& B);
 void EclipseWeapon(int Model,FVector Origin,FVector Dir,float HitRange,float WallRange,FVector Center);
 void EclipseTest(float Previous);
 void TraceLight(FVector Start,FVector End,int Hue,float Width,float Time);
 struct FCorona {
  UStaticMeshComponent* Component;
  UMaterialInstanceDynamic* Material;
  FVector Point;
  FLinearColor Tint;
  float Age,Duration,Width,Expansion,Spin;
  bool Ground;
 };
 TArray<FCorona> Flares;
 void Flare(FVector Point,FLinearColor Tint,float Width,float Duration,int Shape=0,float Expansion=1,bool Ground=false);
 void Optics(float Dt);
 bool EclipseMode=false;
 bool OpenTrigger=false,Frontier=false;
 float InspectYaw=0,OrbitTime=0,Rebound=0,Energy=0,Turbo=0,Bind=0,ContractFlash=0;
 FVector2D Drift=FVector2D::ZeroVector;
 void RefreshSkin();
 void DisplayStyle(int Id);
 void HideStyle();
 void GunFX(FVector Muzzle,FVector Dir,int Model);
 void ImpactFX(FVector At,FVector Normal,int Model);
 void Recycle(UStaticMeshComponent* Part);
 void ClearHazards();
 void AdvanceContract(int Type);
 void StartPower(int HeroId);
 void Powers(float Dt);
 void AttackExtra(FHostile& B);
 void AnimateExtra(FHostile& B,float Dt,float Windup,float Recoil,float StrikeValue);
 void FrontierTest(float Previous);


 
 void Signature(FHostile& B);
 void Prize(int32 Id,FVector At);
 void SpecialFX(float Dt);
};
UCLASS()
class AFluxHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
