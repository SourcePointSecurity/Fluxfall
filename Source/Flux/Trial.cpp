#include "Field.h"
#include "FrameProbe.h"
#include "Whitecap.h"
#include "BasinPlan.h"
#include "SignalPlan.h"
#include "TheatrePlan.h"
#include "PassagePlan.h"
#include "WatchPlan.h"
#include "TitanBeam.h"
#include "Railhead.h"
#include "Skyvault.h"
#include "Undertow.h"
#include "Longreach.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

#if !UE_BUILD_SHIPPING
void FluxServiceTrial(AField& F,float Last);
void FluxCaravanTrial(AField& F,float Previous);
void FluxTidepoolTrial(AField& F,float Previous);
void FluxCultivarTrial(AField& F,float Previous);
void FluxTechniqueTrial(AField& F,float Previous);
void FluxSurveyTrial(AField& F,float Previous);
void FluxQuickdrawTrial(AField& F,float Previous);
void FluxPrismTrial(AField& F,float Previous);
void FluxBattalionTrial(AField& F,float Previous);
void FluxMaelVisualTrial(AField& F,float Previous);
void FluxSlipstreamTrial(AField& F,float Previous);
void FluxDepthTrial(AField& F,float Previous);
void FluxGauntletTrial(AField& F,float Previous);
void FluxTandemMarkTrial(AField& F,float Previous);
void FluxStrataTrial(AField& F,float Previous);
#endif
void FluxAssemblyTrial(AField& F,float Prev);
void FluxTailorTrial(AField& F,float Prior);
void FluxRelayfallTrial(AField& F,float Previous);
void FluxDriftTrial(AField& F,float Previous);
#if !UE_BUILD_SHIPPING
void FluxRegaliaTrial(AField& F,float Previous);
void FluxHorizonTrial(AField& F,float Previous);
void FluxFieldKitTrial(AField& F,float Previous);
void FluxPanoramaTrial(AField& F,float Previous);
void FluxGalleriaTrial(AField& F,float Previous);
void FluxConcourseTrial(AField& F,float Previous);
#endif
void FluxLightingTrial(AField& F,float Previous);
void FluxWeatherTrial(AField& F,float Previous);
void FluxArcShowTrial(AField& F,float Previous);
#if !UE_BUILD_SHIPPING
void FluxReceiverTest(AField& F,float Previous);
void FluxSurfaceTrial(AField& F,float Previous);
#endif
// Developer-only disposable profile. No writes to campaign slots.
void AField::Trial(float Previous){
#if !UE_BUILD_SHIPPING
 FluxRunMetrics::Tick(*this,Previous);
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCaptains"))){
  extern void FluxStandardTrial(AField&,float);
  FluxStandardTrial(*this,Previous);return;
 }
 const FFluxMotionReview MotionReview{*this};
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPrizewind"))){extern void FluxPrizewindTrial(AField&,float);FluxPrizewindTrial(*this,Previous);return;}
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBossPact"))){
  extern void FluxBossPactTrial(AField&,float);
  FluxBossPactTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBrands"))){
  extern void FluxBrandsTrial(AField&,float);
  FluxBrandsTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxIntaglio"))){
  extern void FluxIntaglioTrial(AField&,float);
  FluxIntaglioTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArmoryMouse"))){
  extern void FluxArmoryMouseTrial(AField&,float);
  FluxArmoryMouseTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDraft"))){
  extern void FluxDraftTrial(AField&,float);
  FluxDraftTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSunforge"))){
  extern void FluxSunforgeTrial(AField&,float);
  FluxSunforgeTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAirGate"))){
  extern void FluxAirGateTrial(AField&,float);
  FluxAirGateTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMoonsail"))){
  extern void FluxMoonsailTrial(AField&,float);
  FluxMoonsailTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMoonsailVisual"))){
  extern void FluxMoonsailVisualTrial(AField&,float);
  FluxMoonsailVisualTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCaravanArt"))){
  extern void FluxCaravanArtTrial(AField&,float);
  FluxCaravanArtTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHuntGuide"))){
  extern void FluxHuntGuideTrial(AField&,float);
  FluxHuntGuideTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPetMenu"))){
  extern void FluxPetMenuTrial(AField&,float);
  FluxPetMenuTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWeatherline"))){
  extern void FluxWeatherlineTrial(AField&,float);
  FluxWeatherlineTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPetEscort"))){
  extern void FluxPetEscortTrial(AField&,float);
  FluxPetEscortTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPetMatch"))){
  extern void FluxPetMatchTrial(AField&,float);
  FluxPetMatchTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxReserve"))){
  extern void FluxReserveTrial(AField&,float);
  FluxReserveTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTraverse"))){
  extern void FluxTraverseTrial(AField&,float);
  FluxTraverseTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTrailhead"))){
  extern void FluxTrailheadTrial(AField&,float);
  FluxTrailheadTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPetPair"))){
  extern void FluxPetPairTrial(AField&,float);
  FluxPetPairTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCrest"))){
  extern void FluxCrestTrial(AField&,float);
  FluxCrestTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTalent"))){
  extern void FluxTalentTrial(AField&,float);
  FluxTalentTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSunprint"))){
  FluxSunprintTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFirefly"))){
  extern void FluxFireflyTrial(AField&,float);
  FluxFireflyTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxUpgrade"))){
  extern void FluxUpgradeTrial(AField&,float);
  FluxUpgradeTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxIlluminator"))){
  extern void FluxIlluminatorTrial(AField&,float);
  FluxIlluminatorTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRelay"))){
  extern void FluxRelayTrial(AField&,float);
  FluxRelayTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxExitReplay"))){
  extern void FluxExitReplay(AField&,float);
  FluxExitReplay(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSurge"))){
  extern void FluxSurgeTrial(AField&,float);
  FluxSurgeTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArrivals"))){
  extern void FluxArrivalTrial(AField&,float);
  FluxArrivalTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWardens"))){
  extern void FluxWardenBoard(AField&);
  FluxWardenBoard(*this);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPeakFaces"))){
  extern void FluxPeakFaces(AField&);
  FluxPeakFaces(*this);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHighcourt"))){
  extern void FluxHighcourtTrial(AField&,float);
  FluxHighcourtTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRainfront"))){
  extern void FluxRainfrontTrial(AField&,float);
  FluxRainfrontTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMech"))){
  extern void FluxMechTrial(AField&,float);
  FluxMechTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSpecies"))){
  extern void FluxSpeciesTrial(AField&,float);
  FluxSpeciesTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMovement"))){
  extern void FluxMovementTrial(AField&,float);
  FluxMovementTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxOpening"))){
  extern void FluxOpeningTrial(AField&,float);
  FluxOpeningTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSignal"))){
  extern void FluxSignalTrial(AField&,float);
  FluxSignalTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRejoin"))){
  extern void FluxRejoinTrial(AField&,float);
  FluxRejoinTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxThreadGate"))){
  extern void FluxThreadGateTrial(AField&,float);
  FluxThreadGateTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSignalWorks"))){
  extern void FluxSignalWorksTrial(AField&,float);
  FluxSignalWorksTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRivetMotion"))){
  extern void FluxRivetMotionTrial(AField&,float);
  FluxRivetMotionTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRivetGuard"))){
  extern void FluxRivetGuardTrial(AField&,float);
  FluxRivetGuardTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWakeEngines"))){
  extern void FluxWakeEnginesTrial(AField&,float);
  FluxWakeEnginesTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGlassMarshal"))){
  extern void FluxGlassMarshalTrial(AField&,float);
  FluxGlassMarshalTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHammerworks"))){
  extern void FluxHammerworksTrial(AField&,float);
  FluxHammerworksTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPressureworks"))){
  extern void FluxPressureworksTrial(AField&,float);
  FluxPressureworksTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxConvoyGiants"))){
  extern void FluxConvoyGiantTrial(AField&,float);
  FluxConvoyGiantTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWeaponFinder"))){
  extern void FluxTargetListTrial(AField&,float);
  FluxTargetListTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHearts"))){
  extern void FluxHeartTrial(AField&,float);
  FluxHeartTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxIsles"))){
  extern void FluxIslesTrial(AField&,float);
  FluxIslesTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGlasswing"))){
  extern void FluxGlasswingTrial(AField&,float);
  FluxGlasswingTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxShellBeasts"))){
  extern void FluxShellTrial(AField&,float);
  FluxShellTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCrossrail"))){
  extern void FluxCrossrailTrial(AField&,float);
  FluxCrossrailTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPetTraining"))){
  extern void FluxPetTrainingTrial(AField&,float);
  FluxPetTrainingTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSpellDesk"))){
  extern void FluxSpellDeskTrial(AField&,float);
  FluxSpellDeskTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGardenTrial"))){
  extern void FluxSpellGardenTrial(AField&,float);
  FluxSpellGardenTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRecasts"))){
  extern void FluxRecastTrial(AField&,float);
  FluxRecastTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBondArts"))){
  extern void FluxBondTrial(AField&,float);
  FluxBondTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGlass"))){
  extern void FluxGlassTrial(AField&,float);
  FluxGlassTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxOptics"))){
  extern void FluxOpticsTrial(AField&,float);
  FluxOpticsTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxJourney"))){
  extern void FluxJourneyTrial(AField&,float);
  FluxJourneyTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPadJourney"))){
  extern void FluxPadJourneyTrial(AField&,float);
  FluxPadJourneyTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPadCheck"))){
  extern void FluxPadCheckTrial(AField&,float);
  FluxPadCheckTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPursuit"))){
  extern void FluxPursuitTrial(AField&,float);
  FluxPursuitTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxStronghold"))){
  extern void FluxStrongholdTrial(AField&,float);
  FluxStrongholdTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBrandCharm"))){
  extern void FluxBrandCharmTrial(AField&,float);
  FluxBrandCharmTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHeirloom"))){
  extern void FluxHeirloomTrial(AField&,float);
  FluxHeirloomTrial(*this,Previous);return;
 }
#if WITH_EDITOR
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPassageProof"))){
  extern void FluxPassageProof(AField&,float);
  FluxPassageProof(*this,Previous);return;
 }
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPilgrimage"))){
  extern void FluxPilgrimageTrial(AField&,float);
  FluxPilgrimageTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFirstLight"))){
  extern void FluxFirstLightTrial(AField&,float);
  FluxFirstLightTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxService"))){FluxServiceTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMounts"))){Hardware.Trial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBasinViews"))){FluxBasinViews(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWatchViews"))){FluxWatchViews(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRedoubtArt"))){
   extern void FluxRedoubtArt(AField&,float);
   FluxRedoubtArt(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxLastStand"))){
   extern void FluxLastStand(AField&,float);
   FluxLastStand(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRedoubtPlay"))){
   extern void FluxRedoubtPlay(AField&,float);
   FluxRedoubtPlay(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPassageViews"))){FluxPassageViews(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTheatreViews"))){FluxTheatreViews(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFurnaceback"))){extern void FluxFurnacebackTrial(AField&,float);FluxFurnacebackTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRayvolt"))){extern void FluxRayvoltTrial(AField&,float);FluxRayvoltTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArmature"))){
  extern void FluxArmatureTrial(AField&,float);
  FluxArmatureTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAtelier"))){
  FluxAtelierTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArchipelago"))){
  extern void FluxArchipelagoTrial(AField&,float);
  FluxArchipelagoTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHighwater"))){
  extern void FluxHighwaterTrial(AField&,float);
  FluxHighwaterTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAfterstormGuns"))){
  extern void FluxAfterstormGunsTrial(AField&,float);
  FluxAfterstormGunsTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArmorShop"))){
  extern void FluxArmorShopTrial(AField&,float);
  FluxArmorShopTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArmorer"))){
  extern void FluxArmorerTrial(AField&,float);
  FluxArmorerTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxConvergence"))){extern void FluxConvergenceTrial(AField&,float);FluxConvergenceTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxStormfront"))){extern void FluxStormfrontTrial(AField&,float);FluxStormfrontTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxThunderRun"))){extern void FluxThunderRunTrial(AField&,float);FluxThunderRunTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCaravan"))){FluxCaravanTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTidepool"))){FluxTidepoolTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCultivar"))){FluxCultivarTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTechniques"))){FluxTechniqueTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBreezeTrial"))){
   extern void FluxBreezeTrial(AField&,float);
   FluxBreezeTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFocusHUD"))){
   extern void FluxSightTrial(AField&,float);
   FluxSightTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTideplate"))){
   extern void FluxTideplate(AField&,float);
   FluxTideplate(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPassageMetal"))){
   extern void FluxPassageMetal(AField&,float);
   FluxPassageMetal(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPassagePlay"))){
   extern void FluxPassageTrial(AField&,float);
   FluxPassageTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxOperaPlay"))){
   extern void FluxOperaTrial(AField&,float);
   FluxOperaTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxEstuaryPlay"))){
   extern void FluxEstuaryTrial(AField&,float);
   FluxEstuaryTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBeaconGame"))){
   extern void FluxBeaconTrial(AField&,float);
   FluxBeaconTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSignalViews"))){FluxSignalViews(*this,Previous);return;}
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCartouche"))){extern void FluxCartoucheTrial(AField&,float);FluxCartoucheTrial(*this,Previous);return;}
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxVaultWorld"))){
   extern void FluxVaultWorldTrial(AField&,float);
   FluxVaultWorldTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSummitWorld"))){
   extern void FluxSummitWorldTrial(AField&,float);
   FluxSummitWorldTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCauseway"))){
   extern void FluxCausewayTrial(AField&,float);
   FluxCausewayTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxZephyrViews"))){
   extern void FluxZephyrTrial(AField&,float);
   FluxZephyrTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGlasshouse"))){
   extern void FluxGlasshouseTrial(AField&,float);
   FluxGlasshouseTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCistern"))){
   extern void FluxCisternTrial(AField&,float);
   FluxCisternTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSluice"))){
   extern void FluxSluiceTrial(AField&,float);
   FluxSluiceTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCrown"))){
   extern void FluxCrownTrial(AField&,float);
   FluxCrownTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPairLens"))){
   extern void FluxPairLensTrial(AField&,float);
   FluxPairLensTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCrownBook"))){
   extern void FluxCrownBook(AField&,float);
   FluxCrownBook(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHelio"))){
   extern void FluxHelioTrial(AField&,float);
   FluxHelioTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSolKit"))){
   extern void FluxSolKitTrial(AField&,float);
   FluxSolKitTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxLodestarKit"))){
   extern void FluxLodestarKitTrial(AField&,float);
   FluxLodestarKitTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSoundings"))){FluxSurveyTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxQuickdraw"))){FluxQuickdrawTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPrism"))){FluxPrismTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWeatherTrial"))){FluxWeatherTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxLongreach"))){FluxLongreachTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMotionAudit"))){
  extern void FluxMotionAudit(AField&,float);
  FluxMotionAudit(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBattalion"))){FluxBattalionTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMaelVisual"))){FluxMaelVisualTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSlipstream"))){FluxSlipstreamTrial(*this,Previous);return;}
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFurnace"))){
  extern void FluxFurnaceTrial(AField&,float);
  FluxFurnaceTrial(*this,Previous);return;
 }
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBoltPath"))){
  extern void FluxBoltPathTrial(AField&,float);
  FluxBoltPathTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxConfluence"))){
  extern void FluxConfluenceTrial(AField&,float);
  FluxConfluenceTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGyres"))){FluxGyreTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxStrata"))){FluxStrataTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSpellhand"))){
  extern void FluxSpellhandTrial(AField&,float);
  FluxSpellhandTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWindstep"))){FluxWindstepTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRoost"))){
  extern void FluxRoostTrial(AField&,float);
  FluxRoostTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxObservatory"))){
  extern void FluxObservatoryTrial(AField&,float);
  FluxObservatoryTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAtlas"))){
  extern void FluxAtlasTrial(AField&,float);
  FluxAtlasTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCompass"))){
   extern void FluxCompassTrial(AField&,float);
   FluxCompassTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDepartures"))){
  extern void FluxDeparturesTrial(AField&,float);
  FluxDeparturesTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWayfinder"))){
  extern void FluxWayfinderTrial(AField&,float);
  FluxWayfinderTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxZenith"))){
  extern void FluxZenithTrial(AField&,float);
  FluxZenithTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTithe"))){FluxTitheTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRescue"))){
  extern void FluxRescueTrial(AField&,float);
  FluxRescueTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxVigil"))){
  extern void FluxVigilTrial(AField&,float);
  FluxVigilTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDungeonReplay"))){
  extern void FluxDungeonReplay(AField&,float);
  FluxDungeonReplay(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArsenal"))){
  extern void FluxArsenalTrial(AField&,float);
  FluxArsenalTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPatterns"))){
  extern void FluxPatternsTrial(AField&,float);
  FluxPatternsTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPairings"))){
  extern void FluxPairingsTrial(AField&,float);
  FluxPairingsTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxLoom"))){
  extern void FluxLoomTrial(AField&,float);
  FluxLoomTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWake"))){
  extern void FluxWakeTrial(AField&,float);
  FluxWakeTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTandem"))){
  extern void FluxTandemTrial(AField&,float);
  FluxTandemTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSummitKit"))){
  extern void FluxSummitKit(AField&,float);
  FluxSummitKit(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSummitDuel"))){
  extern void FluxSummitDuel(AField&,float);
  FluxSummitDuel(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSwarmRun"))){
  extern void FluxSwarmRunTrial(AField&,float);
  FluxSwarmRunTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGarden"))){
  extern void FluxGardenTrial(AField&,float);
  FluxGardenTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxImpact"))){
  extern void FluxImpactTrial(AField&,float);
  FluxImpactTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGunplay"))){
  extern void FluxGunplayTrial(AField&,float);
  FluxGunplayTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRigTrial"))){FluxAssemblyTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPortraits"))){FluxPortraitTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDeck"))){FluxFlightTest(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTransit"))){FluxRelayfallTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMantles"))){
  extern void FluxMantleTrial(AField&,float);
  FluxMantleTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRegalia"))){FluxRegaliaTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHorizon"))){FluxHorizonTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFieldKit"))){FluxFieldKitTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSkyline"))){
  extern void FluxSkylineTrial(AField&,float);
  FluxSkylineTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPanorama"))){FluxPanoramaTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGalleria"))){FluxGalleriaTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAirworks"))){extern void FluxAirworksTrial(AField&,float);FluxAirworksTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxConcourse"))){FluxConcourseTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxLightTrial"))){FluxLightingTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHighline"))){HighlineTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRitual"))){RitualTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHunt"))){HuntTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRehearsal"))){
  extern void FluxRehearsalTrial(AField&,float);
  FluxRehearsalTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxKitBag"))){extern void FluxKitBagTrial(AField&,float);FluxKitBagTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRangeHouse"))){extern void FluxRangeHouseTrial(AField&,float);FluxRangeHouseTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxProofroom"))){ProofroomTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxKiln"))){KilnTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxReceiver"))){FluxReceiverTest(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSurfaceTrial"))){FluxSurfaceTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxVector"))){VectorTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDossier"))){
  extern void FluxDossierTrial(AField&,float);
  FluxDossierTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBond"))){
  extern void FluxMoonBondTrial(AField&,float);
  FluxMoonBondTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMentor"))){
  extern void FluxMentorTrial(AField&,float);
  FluxMentorTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGuide"))){
  extern void FluxGuideTrial(AField&,float);
  FluxGuideTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxEncore"))){
  extern void FluxEncoreTrial(AField&,float);
  FluxEncoreTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWelcome"))){
  extern void FluxWelcomeTrial(AField&,float);
  FluxWelcomeTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxGallerySalvage"))){
  extern void FluxGallerySalvage(AField&,float);
  FluxGallerySalvage(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSalvage"))){SalvageTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFocus"))){
   extern void FluxFocusTrial(AField&,float);
   FluxFocusTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCombatHUD"))){
   extern void FluxCombatHudTrial(AField&,float);
   FluxCombatHudTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHonors"))){
   extern void FluxHonorsTrial(AField&,float);
   FluxHonorsTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxVault"))){
   extern void FluxVaultTrial(AField&,float);
   FluxVaultTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTraining"))){
   extern void FluxTrainingTrial(AField&,float);
   FluxTrainingTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCabinet"))){
   extern void FluxCabinetTrial(AField&,float);
   FluxCabinetTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSightline"))){SightlineTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPaths"))){PathTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBuildGuide"))){
  extern void FluxBuildGuide(AField&,float);
  FluxBuildGuide(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxLoadout"))){LoadoutTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxStarfall"))){FluxStarfallTest(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTailor"))){FluxTailorTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRelics"))){RelicTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxStitch"))){extern void FluxStitchTrial(AField&,float);FluxStitchTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFiligree"))){extern void FluxInlayTrial(AField&,float);FluxInlayTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArmor"))){ArmorTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxInteriors"))){InsideTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxVista"))){VistaTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDepth"))){FluxDepthTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFieldNotes"))){
  extern void FluxFieldNotesTrial(AField&,float);
  FluxFieldNotesTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMotes"))){
  extern void FluxMotesTrial(AField&,float);
  FluxMotesTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTandemMark"))){FluxTandemMarkTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArgent"))||FParse::Param(FCommandLine::Get(),TEXT("FluxGauntlets"))){FluxGauntletTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxHands"))){HandTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTempest"))){TempestTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBreadcrumbs"))){FluxBreadcrumbTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFlank"))){FluxFlankTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBreakaway"))){FluxBreakawayTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxImpactCue"))){extern void FluxImpactCueTrial(AField&,float);FluxImpactCueTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBlindside"))){extern void FluxBlindsideTrial(AField&,float);FluxBlindsideTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxVanguard"))){extern void FluxVanguardTrial(AField&,float);FluxVanguardTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAetherGuard"))){extern void FluxAetherGuardTrial(AField&,float);FluxAetherGuardTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWitness"))){extern void FluxWitnessTrial(AField&,float);FluxWitnessTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCourt"))){extern void FluxCourtTrial(AField&,float);FluxCourtTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSpillway"))){FluxSpillwayTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxVanguardVisual"))){extern void FluxVanguardVisualTrial(AField&,float);FluxVanguardVisualTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSigil"))){extern void FluxSigilTrial(AField&,float);FluxSigilTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxPack"))){extern void FluxPackTrial(AField&,float);FluxPackTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMaelstrom"))){FluxMaelstromTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTitanBeam"))){FluxTitanBeamTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRootwake"))){FluxRootwakeTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxFieldOps"))){FluxFieldOpsTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxSkyvault"))){FluxSkyvaultTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCircuit"))){extern void FluxCircuitTrial(AField&,float);FluxCircuitTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRailhead"))){FluxRailheadTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWhitecap"))){FluxWhitecapTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWindway"))){FluxWindwayTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxUndertow"))){FluxUndertowTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDriftWorld"))){FluxDriftTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBeaconArt"))){FluxBeaconArtTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAuroraArt"))){FluxAuroraArtTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBrassArt"))){FluxBrassArtTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxLodestarArt"))){FluxLodestarArtTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRivetArt"))||FParse::Param(FCommandLine::Get(),TEXT("FluxMachinedArt"))){FluxRivetArtTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxEchoes"))){FluxEchoTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCastList"))){
  extern void FluxCastList(AField&,float);
  FluxCastList(*this,Previous);return;
 }
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWaywatch"))){
   extern void FluxWaywatch(AField&,float);
   FluxWaywatch(*this,Previous);return;
 }
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxTactics"))){FluxTacticsTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxAuroraArms"))){extern void FluxAuroraTrial(AField&,float);FluxAuroraTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBrassKit"))){extern void FluxBrassKitTrial(AField&,float);FluxBrassKitTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBrassline"))){FluxBrasslineTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxLodestar"))){FluxLodestarTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxNightglass"))){FluxNightglassTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxWindlass"))){FluxSlipTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxCarillon"))){FluxCarillonTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxOrrery"))){OrreryTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxDriftHunt"))){DriftHuntTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxRunTrial"))||FParse::Param(FCommandLine::Get(),TEXT("FluxRampTrial"))){RouteTrial(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxBreakline"))){BreaklineTest(Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxMoonVisual"))){
  extern void FluxMoonVisualTrial(AField&,float);
  FluxMoonVisualTrial(*this,Previous);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArcShow"))){FluxArcShowTrial(*this,Previous);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxArc"))){ArcTest(Previous);return;}
#endif
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto* PC=CastChecked<APlayerController>(Controller);
 auto Button=[&](FKey K,float At){
  if(Tap(At)||Tap(At+.08f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){TrialFail=true;UE_LOG(LogTemp,Error,TEXT("FluxTrial FAILED %s"),What);}
  else UE_LOG(LogTemp,Display,TEXT("FluxTrial OK %s"),What);
 };
 auto Capture=[&](FString Id){
  if(Showcase)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Id+TEXT(".png")),false,false);
 };
 Ready=true;
 // A separate soak run uses perfect targeting, real traces, damage, ammo, cooldowns,
 // movement and AI. Never force damage, kills, level changes or transitions here.
 if(FParse::Param(FCommandLine::Get(),TEXT("FluxEndurance"))){
  if(Clock>900||P->Wave>16){
   UE_LOG(LogTemp,Display,TEXT("FluxEndurance %s wave=%d kills=%d bosses=%d level=%d guns=%d time=%.1f"),
    (P->Wave>16&&P->BossKills==4)?TEXT("PASS"):TEXT("FAIL"),P->Wave,P->Kills,P->BossKills,P->Level,P->Owned.Num(),Clock);
   FPlatformMisc::RequestExit(false);return;
  }
  if(Wait>0)return;
  if(FMath::FloorToInt(Clock/15)!=FMath::FloorToInt(Previous/15)){
   UE_LOG(LogTemp,Display,TEXT("FluxEndurance %.0f sector=%d hp=%.0f alive=%d remaining=%d"),Clock,P->Wave,HP,Bots.Num(),Left);
   if(Left==0&&Bots.Num()<=4)for(const auto& B:Bots){
    UE_LOG(LogTemp,Display,TEXT("FluxEndurance foe=%d hp=%.1f range=%.1f z=%.1f"),B.Type,B.HP,FVector::Dist2D(B.Pos,GetActorLocation()),B.Pos.Z);
   }
  }
  if(TrialStep!=P->Wave){
   TrialStep=P->Wave;
   UE_LOG(LogTemp,Display,TEXT("FluxEndurance sector=%d next=%d boss=%d"),P->Wave,NextBoss,HasBoss?1:0);
   for(int32 K:{0,1,3,4,6,7,9,10,12})while(P->Learn(K)){}
  }
  float Nearest=1e6f;FVector Target=FVector::ZeroVector;
  FVector EyeAt=Eye->GetComponentLocation();int32 Near=0;
  for(auto& B:Bots){
   float Dist=FVector::Dist2D(B.Pos,EyeAt);Near+=Dist<1000?1:0;
   // A floor skimmer, flying optic and grounded humanoid do not share
   // one head height. Use the same weak point that actual weapon traces test.
   const FVector AimPoint=Wildhunt::New(B.Type)?Wildhunt::Sample(B,3).Center:B.At(B.Type==3?108:158);
   if(Dist<Nearest&&!GetWorld()->LineTraceTestByChannel(EyeAt,AimPoint,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))){
    Target=AimPoint;Nearest=Dist;
   }
  }
  const auto Device=FInputDeviceId::CreateFromInternalId(0);
  auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,Clock-Previous,1,FPlatformTime::Cycles64()));};
  auto Use=[&](FKey K,bool State){
   if(PC->IsInputKeyDown(K)!=State)
    PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,State?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  };
  bool FireNow=Nearest<10000;
  if(FireNow)PC->SetControlRotation((Target-EyeAt).Rotation());
  Axis(EKeys::Gamepad_RightTriggerAxis,FireNow?1:0);
  // Release the spell modifier for ordinary healing and Nova.
  const bool Support=(HP<.54f*P->MaxHP()&&Heal<=0)||((Near>=2||Nearest<370)&&Pulse<=0);
  Axis(EKeys::Gamepad_LeftTriggerAxis,FireNow&&!Support?1:0);
  Use(EKeys::Gamepad_LeftShoulder,HP<.54f*P->MaxHP()&&Heal<=0);
  Use(EKeys::Gamepad_RightShoulder,(Near>=2||Nearest<370)&&Pulse<=0);
  Use(EKeys::Gamepad_FaceButton_Left,!FireNow&&Ammo<P->Magazine()/2&&Reload<=0);
  if(!FireNow&&Bots.Num()&&Age>18)PC->SetControlRotation((Bots[0].Pos-GetActorLocation()).GetSafeNormal2D().Rotation());
  Axis(EKeys::Gamepad_LeftY,!FireNow&&Age>18&&Bots.Num()?1:0);
  return;
 }
 if(Tap(.15f)){P->Level=15;P->Spec=0;HP=P->MaxHP();Spawn=10;}
 Button(EKeys::Gamepad_DPad_Up,.3f);
 Button(EKeys::Gamepad_FaceButton_Bottom,.5f);
 Button(EKeys::Gamepad_DPad_Right,.74f);
 Button(EKeys::Gamepad_FaceButton_Bottom,.92f);
 if(Tap(1.1f)){Check(Tree&&P->Rank(0)==1&&P->Rank(1)==1,TEXT("controller skill purchases"));Capture(TEXT("Gunner"));}
 Button(EKeys::Gamepad_FaceButton_Left,1.3f);
 // The class desk replaced the old three-position specialization cycle.
 // Exercise the actual controller browse and apply flow for both choices.
 Button(EKeys::Gamepad_FaceButton_Top,1.41f);
 Button(EKeys::Gamepad_DPad_Right,1.51f);
 Button(EKeys::Gamepad_Special_Right,1.62f);
 if(Tap(1.75f)){Check(!Classes.Active&&P->Calling()==FluxClasses::Medic&&P->Spec==1&&P->Rank(0)==0,TEXT("separate loadouts"));Capture(TEXT("Medic"));}
 Button(EKeys::Gamepad_FaceButton_Top,1.80f);
 Button(EKeys::Gamepad_DPad_Right,1.91f);
 Button(EKeys::Gamepad_Special_Right,2.02f);
 if(Tap(2.15f)){Check(!Classes.Active&&P->Calling()==FluxClasses::Arcanist&&P->Spec==2,TEXT("arcanist selected"));Capture(TEXT("Arcanist"));}
 Button(EKeys::Gamepad_FaceButton_Right,2.35f);
 if(Tap(2.5f)){P->BossKills=6;P->Relic=1;Capture(TEXT("Armory"));}
 Button(EKeys::Gamepad_FaceButton_Left,2.55f);
 Button(EKeys::Gamepad_DPad_Down,2.655f);
 Button(EKeys::Gamepad_FaceButton_Bottom,2.76f);
 Button(EKeys::Gamepad_FaceButton_Right,2.87f);
 Button(EKeys::Gamepad_FaceButton_Right,3.01f);
 Button(EKeys::Gamepad_FaceButton_Right,3.14f);
 if(Tap(3.3f)){Check(!Menu&&DashCD>0&&P->Relic==2,TEXT("core change and evade"));P->Spec=0;Check(P->Rank(0)==1&&P->Rank(1)==0,TEXT("refund retained"));P->BossKills=P->Relic=0;P->RelicChosen=false;}
 for(int32 I=0;I<4;I++){
  float At=3.65f+I*1.45f;
  if(Tap(At)){
   P->Wave=I+1;Sector(); Spawn=9;
   auto& B=Bots[0];B.Pos=FVector(1000,0,0);
   for(int32 J=0;J<2;J++){
    AddBot((I+J+1)%5);
    Bots.Last().Pos=FVector(1030,J?210:-210,0);
   }
   PC->SetControlRotation(FRotator(1,0,0));
  }
  if(Tap(At+.87f)){
   Check(Bots.Num()>=3 && CastChecked<UProceduralMeshComponent>(Bots[1].Limb[2])->GetNumSections()>0,TEXT("environment and meshes"));
   Capture(FString::Printf(TEXT("Zone%d"),Biome));
  }
 }
 for(int32 I=0;I<2;I++){
  float At=9.6f+I*4.9f;
  if(Tap(At)){
   P->Wave=FluxRun::NextBoss(Seed,I==0?1:6);Sector();Spawn=12;
   if(Bots[0].Type!=5+I){Bots[0].Actor->Destroy();Bots.Reset();Left++;AddBot(5+I);}
   Check(HasBoss&&Bots[0].Boss(),TEXT("warden spawned"));
   auto& B=Bots[0];B.Pos=FVector(815,0,0);B.Attack=.33f;
   PC->SetControlRotation(FRotator(6,0,0));
  }
  if(Tap(At+.91f))Capture(FString(FluxRun::Name(Bots[0].Type)));
  if(Tap(At+1.42f)){
   const auto& B=Bots[0];
   if(I==0&&!FParse::Param(FCommandLine::Get(),TEXT("ClassicTitan")))
    Check(B.Beacon&&B.Beacon->Tells==1&&B.Wind>0&&TitanBeam::Active(B)&&B.Beacon->Lines==0,TEXT("lens visible before sweep"));
   else Check(Zones.Num()>0,TEXT("telegraph"));
   Capture(FString::Printf(TEXT("Hazard%d"),I));
  }
  if(Tap(At+2.8f)){
   Check(HP<P->MaxHP(),TEXT("impact damage"));
   Damage(0,Bots[0].Max*.55f);
   Check(Bots[0].Enraged&&(Beam||Zones.ContainsByPredicate([](const FZone& Z){return Z.Wave;})),TEXT("unique warden attack"));
   Bots[0].Attack=0;
  }
  if(Tap(At+3.35f))Capture(FString::Printf(TEXT("Enrage%d"),I));
  if(Tap(At+4.03f)){
   if(I==0&&!FParse::Param(FCommandLine::Get(),TEXT("ClassicTitan"))){
    const auto& R=Bots[0].Beacon;
    Check(R&&R->Lines==1&&R->Contacts>0&&R->Slams==1&&Zones.Num()>=2,TEXT("sweep connected and enraged hammer landed"));
   }else Check(Bolts.Num()>0,TEXT("second phase projectiles"));
   Damage(0,100000); Check(P->BossKills==I+1&&P->Relic==I+1,TEXT("boss reward"));
  }
 }
 if(Tap(19.5f)){
  Sector();SinceHit=2;P->Relic=5; TakeHit(100000);
  Check(Revived&&HP>0,TEXT("phoenix rescue"));
  for(int32 I=0;I<P->GunCount();I++){
   P->Owned.AddUnique(I);P->Equip(I);Equip();
   Check(Weapon->GetNumSections()>0&&Ammo>0,TEXT("weapon swap"));
  }
 }
 if(Tap(20.2f)){
  int32 Old=P->BossKills;
  Damage(0,100000);
  Check(P->BossKills==Old,TEXT("no duplicate core on retry"));
  Check(Supplies.Num()>=9,TEXT("supplies clear of level geometry"));
  AddBot(2);
  for(int32 T:{3,2,1,0}){
   int32 Id=Supplies.IndexOfByPredicate([T](const FSupply& O){return O.Type==T;});
   if(Id<0){Check(false,TEXT("missing prop"));continue;}
   int32 K=Bots.Num()-1;
   Bots[K].Pos=Supplies[Id].Pos;
   HP=1;
   float Before=Bots[K].HP;
   Trigger(Id);
   if(T==3)Check(HP>1,TEXT("cache heal"));
   if(T==2)Check(Relay>0,TEXT("relay overcharge"));
   if(T==1)Check(Bots.IsValidIndex(K)&&Bots[K].Stun>0,TEXT("cryo freeze"));
   if(T==0)Check(!Bots.IsValidIndex(K)||Bots[K].HP<Before,TEXT("fuel blast"));
  }
  HP=P->MaxHP();
 }
 if(Tap(20.6f)){
  P->Spec=2;P->Level=24;P->Respec();
  for(int32 R=0;R<4;R++)for(int32 C=0;C<2;C++)for(int32 N=0;N<3;N++)P->Learn(3*R+C);
  Check(P->Learn(13),TEXT("deep tree unlock"));
  Menu=Tree=true;Node=13;
 }
 if(Tap(20.85f))Capture(TEXT("Capstone"));
 if(Tap(21.15f)){Menu=Tree=false;DashCD=0; if(Bots.IsEmpty())AddBot(2);Bots[0].Pos=GetActorLocation()+FVector(400,0,-90);}
 Button(EKeys::Gamepad_FaceButton_Right,21.23f);
 if(Tap(21.4f))Check(Bots.Num()&&Bots[0].Stun>0,TEXT("time fracture evade freeze"));
 if(Tap(21.53f)){
  const FString Slot=TEXT("Flux_Verify_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
  if(UGameplayStatics::SaveGameToSlot(P,Slot,0)){
   UFluxSave* Loaded=::Cast<UFluxSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
   Check(Loaded&&Loaded->Wave==P->Wave&&Loaded->Rank(13)==1&&Loaded->CampaignSeed==Seed&&Loaded->Owned==P->Owned&&Loaded->BossKills==2,TEXT("isolated disk checkpoint"));
   UGameplayStatics::DeleteGameInSlot(Slot,0);
  }else Check(false,TEXT("isolated disk checkpoint"));
 }
 if(Tap(21.62f)){ReturnHome();EnterGauntlet();Check(Practice&&Tree&&P->Owned.Num()==P->GunCount()&&P->Points()==24&&HasBoss,TEXT("gauntlet setup"));}
 if(Tap(21.9f)){ReturnHome();Check(!Practice&&P->Rank(13)==1&&P->BossKills==2,TEXT("campaign retained"));Ready=false;Capture(TEXT("Deploy"));}
 // Exercise each of the nine final-tier effects through the combat path.
 for(int32 K=0;K<9;K++){
  float At=22.1f+K*.65f;
  if(Tap(At)){
   P->Spec=K/3;P->Respec();P->Level=24;P->Relic=0;
   const int32 Col=K%3;
   for(int32 R=0;R<4;R++)for(int32 C:{Col,(Col+1)%3})for(int32 N=0;N<3;N++)P->Learn(3*R+C);
   Check(P->Learn(12+Col),TEXT("capstone allocated"));
   P->Equip(0);P->Wave=1;Sector();Spawn=12;Ready=true;
   HP=P->MaxHP()*.3f;
   Bots[0].Pos=FVector(450,0,0);Bots[0].HP=Bots[0].Max=5000;
   Ammo=5;
   if(K==1||K==5){
    DashCD=3;
    for(int32 J=0;J<3;J++){AddBot(0);Damage(Bots.Num()-1,100000);}
   }
   if(K==4)DashCD=3;
   if(K==8)Pulse=5;
  }
  if(K==0&&Tap(At+.15f)){
   PC->SetControlRotation((Bots[0].At(164)-Eye->GetComponentLocation()).Rotation());
   Shoot();
  }
  if(K==2||K==7)Button(EKeys::Gamepad_FaceButton_Right,At+.15f);
  if(K==3||K==4||K==8)Button(EKeys::Gamepad_LeftShoulder,At+.15f);
  if(K==6)Button(EKeys::Gamepad_RightShoulder,At+.15f);
  if(Tap(At+.42f)){
   bool Good[]={Ammo==5&&Bots[0].HP<5000,Ammo==P->Magazine(),Shield==25,Shield==50,DashCD<=0,DashCD<=0,Ammo==P->Magazine(),Bots[0].Stun>0,Pulse<=0};
   Check(Good[K],*FString::Printf(TEXT("combat effect %s"),P->Node(12+K%3).Name));
  }
 }
 if(Tap(28.3f)){
  UE_LOG(LogTemp,Display,TEXT("FluxTrial complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
}
