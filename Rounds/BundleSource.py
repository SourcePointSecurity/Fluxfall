"""Make and verify a clean, relocatable Unreal project snapshot. No player or editor state."""
import argparse, hashlib, re, zipfile
from pathlib import Path
from urllib.parse import unquote
from Editions import VERSION, PAGES

ROOT = Path(__file__).resolve().parents[1]
ROOT_FILES = ('QA/FluxSiege12.cpp', 'Build.cmd', 'Play.cmd', 'Flux.uproject', 'README.md', 'Skills.md',
              'Arcanum.md', 'Starfall.md', 'Relics.md', 'Paths.md', 'Glassworks.md', 'Orders.md', 'Prismforge.md', 'Rootwake.md', 'Ironwork.md', 'Lens.md', 'Whitecap.md', 'Lodestar.md', 'Galleria.md', 'Afterimage.md', 'Breakwater.md', 'Pathfinder.md', 'Crosswind.md', 'Solarium.md', 'Headwater.md', 'Heirloom.md', 'Studio.md', 'Launch.md', 'Fieldbook.md', 'Start Here.html', 'Build/Windows/Application.ico', 'Verify.ps1', 'Capture.ps1', 'VerifyPackage.ps1',
              'PackageWindows.ps1', '.gitignore')
ROOT_FILES += tuple(page+'.md' for _,page,_ in PAGES)
ROOT_FILES += ('Fluxfall-1.3.0-Release-Notes.md', 'WeaponFeedback.md')
ROOT_DIRS = ('Art', 'Source', 'Content', 'Config', 'Previews', 'Rounds', 'Unity')
EXCLUDED = {'.dat', '.blend1', '.blend2', '.blend3', '.pyc', '.tmp', '.log', '.sav', '.pdb', '.dmp', '.bak'}
EXCLUDED.update({'.exe', '.obj', '.o', '.ilk', '.idb', '.ipdb', '.iobj', '.pch', '.exp', '.lib'})
# A live or interrupted probe can leave a whole generated source tree,
# including check.cpp and extensionless executables, beside its driver.
PROBE_DIRS = {
    'Rounds': ('flux-geometry-', 'ironwork-qa-', 'iron-qa-', 'garden-qa-',
               'roots-qa-', 'wind-qa-', 'clock-qa-', 'polar-qa-', 'atlas-qa-'),
    'Art': ('.court-',),
}
REQUIRED = ('Source/Flux/Expedition.cpp', 'Source/Flux/Resonance.cpp', 'Source/Flux/ArcCombat.cpp',
            'Previews/Spellbook.html', 'Art/Arcanum.blend', 'Content/Models/wolf_body.tri',
            'Content/Audio/21.pcm', 'Previews/ArcBook.png', 'Source/Flux/Breakline.cpp',
            'Content/Audio/27.pcm', 'Content/Models/harpoon_action.tri', 'Art/Breakline.blend',
            'Previews/LineMap.png', 'Rounds/Breakline.md', 'Previews/Breakline.md',
            'Source/Flux/StormWarden.cpp', 'Source/Flux/RelayRun.cpp', 'Source/Flux/Workshop.cpp',
            'Art/StormGuard.blend', 'Previews/Workshop.html', 'Content/Audio/33.pcm',
            'Previews/TempestCore.png', 'Previews/Tempest.md', 'Rounds/Tempest.md',
            'Source/Flux/HandRig.cpp', 'Source/Flux/Highline.h', 'Source/Flux/CrewMotion.cpp', 'Source/Flux/CrewRules.h', 'Content/Models/hand_right.tri', 'Content/Models/kite_body.tri', 'Content/Audio/37.pcm', 'Content/Portraits/Tern.png', 'Content/Portraits/Briar.png', 'Art/Highline.blend', 'Art/FieldKite.blend', 'Art/HighlinePilots.blend', 'Art/crew_planner.py', 'Previews/Crew.html', 'Previews/HighlineKite.png', 'Previews/Highline.md', 'Rounds/Highline.md',
            'Source/Flux/VectorFire.cpp', 'Source/Flux/InsideTest.cpp', 'Source/Flux/VectorLootTest.cpp', 'Content/Models/recurve_frame.tri', 'Content/Models/vector_archive.tri', 'Art/Vector.blend', 'Art/VectorInteriors.blend', 'Art/VectorQA.py', 'Content/Audio/43.pcm', 'Previews/VectorRecurve.png', 'Previews/Vector.md', 'Rounds/Vector.md',
            'Source/Flux/HuntProfiles.h', 'Source/Flux/Rituals.cpp', 'Source/Flux/HuntTest.cpp', 'Content/Models/sentry_tail.tri', 'Content/Models/prism_shield.tri', 'Content/Models/weevil_pod.tri', 'Content/Portraits/Focus4.png', 'Content/Audio/51.pcm', 'Art/Wildhunt.blend', 'Art/Focus.blend', 'Art/WorkshopTile.py', 'Art/WorkshopMaterial.py', 'Art/T_Workshop.tga', 'Art/WorkshopQA.py', 'Content/Finish/M_Workshop.uasset', 'Content/Finish/T_Workshop.uasset', 'Previews/HuntSentryTell.png', 'Previews/RitualPanel.png', 'Previews/Wildhunt.md', 'Rounds/Wildhunt.md',
            'Art/Drift.blend', 'Art/Drift.py', 'Art/Orrery.blend', 'Art/Orrery.py', 'Source/Flux/DriftHunt.cpp', 'Source/Flux/DriftOrrery.cpp', 'Previews/Drift.md', 'Rounds/Drift.md',
            'Source/Flux/Proofroom.cpp', 'Source/Flux/ProofroomArena.cpp', 'Source/Flux/ProofroomTest.cpp', 'Source/Flux/LightTrial.cpp', 'Content/Audio/63.pcm', 'Content/Finish/M_ProofSurface.uasset', 'Content/Models/courier_action.tri', 'Content/Models/kestrel_frame.tri', 'Content/Models/proof_wheel.tri', 'Art/Proofroom.blend', 'Art/Receiver.blend', 'Rounds/CompareLight.py','Rounds/CompareCounters.py','Source/Flux/FrameSamples.h','Source/Flux/ReceiverTest.cpp', 'Previews/ProofRange.png', 'Previews/Proofroom.md', 'Rounds/Proofroom.md',
            'Art/Transit.blend', 'Content/Models/relay_engine.tri', 'Content/Models/relay_wagon_lo.tri', 'Content/Audio/67.pcm', 'Source/Flux/Salvage.cpp', 'Source/Flux/RelayTransit.cpp', 'Rounds/CheckTransit.py', 'Previews/Relay42Turn.png', 'Previews/SalvageReserve.png', 'Previews/Relayfall.md', 'Rounds/Relayfall.md',
            'Art/FlightDeck.blend', 'Art/Sightline.blend', 'Art/SightlineSamples.z', 'Source/Flux/FlightDeck.cpp', 'Source/Flux/Sightline.cpp', 'Source/Flux/AssemblyTrial.cpp', 'Source/Flux/SightlineLod.cpp', 'Content/Models/deck_moss.tri', 'Content/Models/sight_lancer_near_head.tri', 'Previews/DeckVEGA.png', 'Previews/SightlineLab.png', 'Previews/Sightline.md', 'Rounds/Sightline.md',
            'Art/Fathom.blend', 'Art/Fathom.md', 'Art/FathomMaterial.py', 'Content/Finish/M_Fathom.uasset', 'Source/Flux/LoadoutTest.cpp', 'Source/Flux/FathomTrial.cpp', 'Source/Flux/ArcShowTrial.cpp', 'Previews/Fathom.md', 'Rounds/Fathom.md',
            'Art/Kiln.blend', 'Art/Kiln.md', 'Art/KilnQA.py', 'Source/Flux/KilnTest.cpp', 'Source/Flux/KilnRender.cpp', 'Source/Flux/KilnLootTest.cpp', 'Source/Flux/KilnMechanics.h', 'Previews/Kiln.md', 'Rounds/Kiln.md',
            'Previews/Atlas.html', 'Rounds/Atlas.py', 'Art/Undertow.blend', 'Art/UndertowStories.blend', 'Art/Tailor.blend', 'Art/TailorFit.py', 'Art/Undertow.md', 'Source/Flux/UndertowTrial.cpp', 'Source/Flux/ArmorTest.cpp', 'Source/Flux/TailorTest.cpp', 'Previews/Undertow.md', 'Rounds/Undertow.md',
            'Art/Starfall.blend', 'Art/WardBell.blend', 'Art/StarGlass.py', 'Art/Starfall.md', 'Content/Finish/M_StarGlass.uasset', 'Source/Flux/Starfall.cpp', 'Source/Flux/StarfallTest.cpp', 'Source/Flux/Starfall.h', 'Previews/Starfall.md', 'Rounds/Starfall.md',
            'Art/Carillon.blend', 'Art/RelicGallery.blend', 'Art/Carillon.md', 'Source/Flux/CarillonTrial.cpp', 'Source/Flux/RelicTest.cpp', 'Source/Flux/RelicRack.cpp', 'Relics.md', 'Previews/Carillon.md', 'Rounds/Carillon.md',
            'Art/Slipstream.blend', 'Art/Windlass.blend', 'Art/Slipstream.md', 'Source/Flux/WindlassTrial.cpp', 'Source/Flux/PathTest.cpp', 'Source/Flux/SlipstreamTrial.cpp', 'Rounds/VerifySlipstream.py', 'Rounds/VerifySlipstreamMaps.py', 'Paths.md', 'Previews/Slipstream.md', 'Rounds/Slipstream.md',
            'Art/Glassworks.blend', 'Art/Regalia.blend', 'Art/Nightglass.blend', 'Art/NightglassTile.py', 'Art/NightglassMaterial.py', 'Content/Finish/M_Nightglass.uasset', 'Content/Finish/T_Nightglass.uasset', 'Source/Flux/NightglassTrial.cpp', 'Source/Flux/NightglassRender.cpp', 'Source/Flux/NightglassFireTest.cpp', 'Glassworks.md', 'Previews/Nightglass.md', 'Rounds/Nightglass.md',
            'Art/Longreach.blend', 'Art/Longreach.md', 'Rounds/Atlas.py', 'Rounds/AtlasTest.py', 'Source/Flux/Longreach.cpp', 'Source/Flux/FieldOrders.cpp', 'Source/Flux/WindwayTrial.cpp', 'Source/Flux/LongreachTrial.cpp', 'Previews/Longreach.md', 'Rounds/Longreach.md',
            'Art/PrismMount.blend', 'Art/Prismforge.blend', 'Art/PrismSeat.py', 'Source/Flux/PrismForge.cpp', 'Source/Flux/PrismMountTest.cpp', 'Source/Flux/PrismHardware.cpp', 'Content/Portraits/Prism8.png', 'Previews/Prismforge.md', 'Rounds/Prismforge.md',
            'Art/Raincatcher.blend', 'Art/Rootwake.blend', 'Art/RootCheck.py', 'Source/Flux/Cultivar.cpp', 'Source/Flux/Raincatcher.cpp', 'Content/Portraits/Relic15.png', 'Rounds/VerifyRootwake.py', 'Rounds/VerifyRootwakeMaps.py', 'Previews/Rootwake.md', 'Rounds/Rootwake.md',
            'Art/Ironwork.blend', 'Art/Crucible.blend', 'Source/Flux/Quickdraw.cpp', 'Source/Flux/ServiceTrial.cpp', 'Source/Flux/FieldOpsTrial.cpp', 'Rounds/VerifyFoundry.py', 'Rounds/VerifyFoundryMaps.py', 'Previews/Ironwork.md', 'Rounds/Ironwork.md',
            'Art/Lens.blend', 'Art/LensQA.py', 'Source/Flux/LensCasting.cpp', 'Source/Flux/Technique.cpp', 'Source/Flux/GauntletTrial.cpp', 'Source/Flux/DepthTrial.cpp', 'Previews/Lens.md', 'Rounds/Lens.md',
            'Art/Whitecap.blend', 'Art/Sounder.blend', 'Art/WhitecapQA.py', 'Rounds/VerifyWhitecapPilot.py', 'Source/Flux/WhitecapTrial.cpp', 'Source/Flux/SurveyTrial.cpp', 'Content/Models/white_theodolite.tri', 'Previews/Whitecap.md', 'Rounds/Whitecap.md',
            'Art/Lodestar.blend', 'Art/LodestarQA.py', 'Art/LodestarStudio.py', 'Source/Flux/LodestarTrial.cpp', 'Source/Flux/LodestarRender.cpp', 'Source/Flux/LodestarArtTrial.cpp', 'Content/Models/krait_frame.tri', 'Previews/Lodestar.md', 'Rounds/Lodestar.md',
            'Art/Galleria.blend', 'Art/GalleriaQA.py', 'Art/GalleriaContact.py', 'Art/GalleriaCompare.py', 'Source/Flux/Galleria.cpp', 'Source/Flux/DoorPlay.cpp', 'Source/Flux/Strongbox.cpp', 'Content/Finish/M_Galleria.uasset', 'Content/Finish/T_Galleria.uasset', 'Content/Models/gall_locker.tri', 'Previews/Galleria.md', 'Rounds/Galleria.md',
            'Art/Afterimage.blend', 'Art/AfterimageQA.py', 'Art/AfterimageStudio.py', 'Art/AfterimageContact.py', 'Art/EchoPursuit.png', 'Art/FerrisDischarge.png', 'Art/AfterimageBoard.png', 'Content/Portraits/Echo.png', 'Content/Portraits/Ferris.png', 'Source/Flux/AfterCombat.cpp', 'Source/Flux/AfterimageRig.cpp', 'Source/Flux/AfterVisual.cpp', 'Source/Flux/EchoTrial.cpp', 'Source/Flux/CastListTrial.cpp', 'Content/Models/echo_device.tri', 'Content/Models/ferris_saw.tri', 'Previews/Afterimage.md', 'Rounds/Afterimage.md',
            'Art/Beacon.blend', 'Art/BeaconQA.py', 'Art/BeaconStudio.py', 'Art/BeaconCheck.py', 'Art/BeaconHero.png', 'Art/BeaconBoard.png', 'Source/Flux/Lighthouse.cpp', 'Source/Flux/LighthouseTrial.cpp', 'Source/Flux/TitanBeam.cpp', 'Source/Flux/TitanBeamRig.cpp', 'Content/Models/beacon_lamp.tri', 'Art/Battalion.blend', 'Art/BattalionQA.py', 'Source/Flux/DossierHUD.cpp', 'Content/Portraits/Battalion0.png', 'Art/Railhead.blend', 'Art/RailheadQA.py', 'Source/Flux/Railhead.cpp', 'Source/Flux/RailYard.inl', 'Art/Maelstrom.blend', 'Art/MaelQA.py', 'Source/Flux/MaelSpray.h', 'Source/Flux/Riptide.cpp', 'Source/Flux/Tidepool.h', 'Content/Audio/283.pcm', 'Previews/Breakwater.md', 'Rounds/Breakwater.md',
            'Art/Breadcrumb.blend', 'Art/BreadcrumbCheck.py', 'Art/Moonwell.blend', 'Art/MoonCheck.py', 'Art/VanguardElites.blend', 'Art/VanguardCheck.py', 'Source/Flux/BreadcrumbPath.h', 'Source/Flux/Mentor.h', 'Source/Flux/BondPage.inl', 'Source/Flux/MoonEvents.cpp', 'Source/Flux/FluxRibbons.cpp', 'Source/Flux/SigilPage.inl', 'Source/Flux/VanguardRules.h', 'Content/Models/crumb_sill.tri', 'Content/Models/moon_hart_jaw.tri', 'Content/Models/guild_haven_face.tri', 'Content/Portraits/Moonwell2.png', 'Content/Portraits/Vanguard4.png', 'Content/Audio/317.pcm', 'Rounds/TestRibbons.py', 'Rounds/ObserveController.ps1', 'Previews/Pathfinder.md', 'Rounds/Pathfinder.md',
            'Art/Brassline.blend', 'Art/BrasslineQA.py', 'Art/Skyvault.blend', 'Art/SkyvaultQA.py', 'Source/Flux/BrasslineRules.h', 'Source/Flux/BrasslineRender.cpp', 'Source/Flux/BrasslineTrial.cpp', 'Source/Flux/BrassKitTrial.cpp', 'Content/Models/bobbin_frame.tri', 'Content/Models/shrike_frame.tri', 'Content/Portraits/Skyvault3.png', 'Source/Flux/CircuitTrial.cpp', 'Source/Flux/SkyvaultTrial.cpp', 'Source/Flux/HighAir.cpp', 'Source/Flux/SkyDrift.h', 'Content/Audio/349.pcm', 'Previews/Crosswind.md', 'Rounds/Crosswind.md',
            'Art/Crown.blend', 'Art/Solstice.blend', 'Art/SolsticeQA.py', 'Source/Flux/HelioTrial.cpp', 'Source/Flux/CrownBookTrial.cpp', 'Source/Flux/CrownTrial.cpp', 'Source/Flux/HelmLight.cpp', 'Source/Flux/SolKitTrial.cpp', 'Content/Models/deck_kora.tri', 'Content/Models/deck_vale.tri', 'Content/Models/wavecrest.tri', 'Content/Portraits/Kora.png', 'Content/Portraits/Vale.png', 'Content/Portraits/Focus6.png', 'Content/Audio/377.pcm', 'Previews/Solarium.md', 'Rounds/Solarium.md',
            'Art/Argent.blend', 'Art/Cistern.blend', 'Art/ArgentQA.py', 'Art/CisternQA.py', 'Art/T_Argent.tga', 'Art/T_Cistern.tga', 'Content/Finish/M_Argent.uasset', 'Content/Finish/M_Torrent.uasset', 'Content/Finish/M_Cistern.uasset', 'Content/Finish/T_Cistern.uasset', 'Content/Finish/T_Argent.uasset', 'Source/Flux/Cistern.cpp', 'Source/Flux/CisternWater.cpp', 'Source/Flux/Sluice.cpp', 'Source/Flux/Argent.cpp', 'Source/Flux/VaultDesk.cpp', 'Source/Flux/FocusRules.h', 'Content/Models/argent_a_distal.tri', 'Content/Audio/395.pcm', 'Source/Flux/TextureWitness.h', 'Previews/Headwater.md', 'Rounds/Headwater.md',
            'Art/Heirloom.blend', 'Art/HeirloomCheck.py', 'Art/HeirloomStudio.py', 'Source/Flux/HeirloomTrial.cpp', 'Source/Flux/TrainingDesk.cpp', 'Source/Flux/Honors.cpp', 'Source/Flux/FirstLight.cpp', 'Source/Flux/ResumeTrial.cpp', 'Source/Flux/OutputCabinet.cpp', 'Source/Flux/Continuity.cpp', 'Content/Models/heirloom_rose.tri', 'Content/Audio/396.pcm', 'Content/Audio/397.pcm', 'Content/Audio/398.pcm', 'Content/Audio/399.pcm', 'Previews/Heirloom.md', 'Rounds/Heirloom.md',
            'Art/Portraits/Portraits.blend', 'Art/Portraits/Frames.py', 'Art/Courier.blend', 'Art/Concourse.blend', 'Art/Horizon.blend', 'Art/HorizonQA.py', 'Art/T_Lacquer.tga', 'Content/Finish/M_Lacquer.uasset', 'Content/Finish/T_Lacquer.uasset', 'Content/Models/courier_mag.tri', 'Source/Flux/Lacquer.cpp', 'Source/Flux/PortraitTrial.cpp', 'Source/Flux/StudioMotionTrial.cpp', 'Source/Flux/GunplayTrial.cpp', 'Source/Flux/HorizonTrial.cpp', 'Source/Flux/HudLayout.h', 'Source/Flux/ConcourseTrial.cpp', 'Rounds/CheckStudio.py', 'Art/ConcourseCheck.cpp', 'Art/ConcourseMounts.csv', 'Art/CourierReopen.py', 'Previews/Studio.md', 'Rounds/Studio.md',
            'Launch.md', 'Fieldbook.md','Rounds/Launch.md','Previews/Launch.md','Art/HighCourt.blend','Art/Kerbworks.blend',
            'Art/Showcase/Showcase.blend','Art/Showcase/Pennant.ico','Build/Windows/Application.ico','Content/Splash/Splash.png',
            'Rounds/PlayerBook.html.in','Rounds/StartBook.py','Rounds/CheckBook.py','Rounds/CheckDelivery.py','Art/AuditAssets.py',
            'Source/Flux/SpellPairs.h','Start Here.html','Rounds/Editions.py',
            'Art/OculusStudio.blend','Art/OculusQA.py','Art/Journeys.md','Content/Portraits/Journeys.png',
            'Source/Flux/JourneyHub.cpp','Source/Flux/Swarm.cpp','Source/Flux/Stronghold.cpp')
REQUIRED += (
    'Rounds/CheckEndurance.py', 'Rounds/Endurance.py', 'Rounds/CheckSurvey.py', 'Rounds/VerifyJourney.py',
    'Rounds/ExpeditionStudy.cpp', 'Rounds/ReleaseChecks.py', 'Rounds/ReleaseAudit.py',
    'Rounds/ReserveTests/Settlement.inl', 'Rounds/VerifyTogether.py', 'Rounds/ObserveController.ps1', 'Rounds/CheckIdentity.ps1', 'Rounds/ControllerObservation.py',
    'Source/Flux/TraverseTrial.cpp', 'Source/Flux/StormWard.h', 'Source/Flux/WardenCrest.h',
    'Source/Flux/CrestDesk.cpp', 'Source/Flux/CrestLab.cpp', 'Source/Flux/CrestTrial.cpp',
    'Source/Flux/PetLaurel.h', 'Source/Flux/PetDesk.cpp', 'Source/Flux/TalentRules.h',
    'Art/Cistern.py', 'Art/CisternStudio.py', 'Art/CisternStage.py', 'Art/CisternRead.py',
    'Art/CisternRebuild.py', 'Previews/Partners.html', 'Art/partner_planner.py', 'Art/partner_planner_test.py',
)
# The 1.1 authoring and calibration tools are part of the source kit.
# Guard their local dependencies even when a missing script has no Markdown link.
REQUIRED += tuple('Art/'+path for path in """
AfterstormClear.py AfterstormGallery.py AfterstormPlates.py AfterstormProbe.cmd AfterstormProbe.cpp
AfterstormProjection.py AfterstormQA.py AfterstormRaycast.py AfterstormReplay.py AfterstormSamples.z
AfterstormStudio.py Airworks.py AirworksCourt.py AirworksInspect.py AirworksKinetics.inl
AirworksProbe.cmd AirworksProbe.cpp AirworksReadback.inl AirworksSeams.py AirworksStudio.py
AirworksSurvey.py Argent.py ArgentContacts.py AuroraClear.py AuroraFit.py
AuroraForge.py AuroraReplay.py AuroraStage.py BrassParts.py Brassline.py
BrasslineFit.py CaravanCheck.py CaravanContact.py CaravanGuard.py CaravanPoses.py
CaravanProbe.cmd CaravanProbe.cpp CaravanSamples.z CaravanSeams.py CaravanStudio.py
CaravanStudy.py Cartouche.py CartoucheCheck.py CartoucheStudy.py Cistern.py
CisternStage.py CisternStudio.py DenCheck.py DenContact.py DenFigures.py
DenLens.cpp DenPoses.py DenPreview.cmd DenProbe.cmd DenProbe.cpp
DenSamples.z DenSeams.py DenStudio.py DenStudy.py FireflyFigures.py
FireflyFrame.py FireflyGallery.py FireflyMotion.py FireflyPacked.py FireflyRig.py
FireflyStudio.py FoundryParts.py FurnacebackStudio.py GlassFiligree.py GlassFit.py
GlassParts.py GlassTrials.py Glassmakers.py Highline.py HighlineCheck.py
HighlinePose.py HighlineReview.py HighlineRuntimeCheck.py Illuminator.py IlluminatorCheck.py
IlluminatorStudy.py Intaglio.py Kiln.py KilnCheck.py KilnContact.py
KilnDetail.py KilnFigures.py KilnFinish.py KilnFit.py KilnKit.py
KilnLens.cpp KilnMarch.py KilnPoses.py KilnPreview.cmd KilnProbe.cmd
KilnProbe.cpp KilnQA.py KilnSamples.z KilnSeams.py KilnStudio.py
KilnStudy.py Lodestar.py LodestarFit.py LodestarTrim.py Moonsail.py
MoonsailCheck.py MoonsailContact.py MoonsailEnvelope.py MoonsailMotion.py MoonsailPoses.py
MoonsailProbe.cmd MoonsailProbe.cpp MoonsailSamples.z MoonsailSeams.py MoonsailStudio.py
MoonsailStudy.py OculusData.py OculusFit.py OculusGlass.py OculusProbe.py
OculusQA.py OculusStudy.py OculusTrim.py PrismSeat.py Prizewind.py
PrizewindStudy.py Receiver.py ReceiverFinish.py ReceiverKit.py ReceiverPose.py
ReceiverStudy.py RivetFit.py SkyTithe/Native.cpp SkyTithe/Survey.py Spellhand.py
SpellhandFit.py SpellhandPose.py SpellhandStudio.py SpellhandStudy.py SpellhandSweep.py
SpellhandTiming.cmd SpellhandTiming.cpp SpellhandTiming.z StormPennantCheck.py StormPennants.py
TallyFigures.py TallyFit.py TallyGallery.py TallyInspect.py TallyLens.cmd
TallyLens.cpp TallyLens.py TallyMotion.csv TallyPose.py TallyProbe.cmd
TallyProbe.cpp TallyProjection.py TallySeat.py TallyStudio.py Triptych.py
TriptychFit.py Vector.py VectorQA.py
""".split())
REQUIRED += tuple(key+'/'+name+'.md' for _,name,_ in PAGES for key in ('Rounds','Previews'))


REQUIRED += ( 'Art/CombatParts.py', 'Content/Models/CombatParts.ffg',
             'Source/Flux/Standard.cpp','Source/Flux/StandardTrial.cpp','Art/Standards.blend',
             'Source/Flux/BlastCue.h','Source/Flux/HarborRun.cpp','Source/Flux/EclipseTest.cpp',
             'Rounds/NotePlayer.py','Rounds/NotePlayer.css','Rounds/NotePlayer.js','Rounds/NoteStage.js','Rounds/CheckNotePlayer.py',
             'Rounds/CrewTours.py','Rounds/ReleaseChecks.py','Rounds/ReleaseSummary.py',
             'Source/Flux/FieldSuit.cpp','Art/FieldSuit.blend','Art/FieldSuitCycle.z',
             'Source/Flux/ArmorShop.cpp','Source/Flux/AttireCombat.cpp','Previews/Armorer.html',
             'Rounds/HighwaterNotes.py','Rounds/HighwaterNotes.html.in','Rounds/CheckHighwaterNotes.py','Previews/Highwater.html','Rounds/CheckPlanners.py',
             'Source/Flux/SignatureMoments.h','Source/Flux/ReelTrial.cpp','Source/Flux/MoonBondTrial.cpp','Source/Flux/BondTrial.cpp',
             'Source/Flux/FieldGalleryTrial.cpp','Source/Flux/DemoReel.cpp','Art/ClassesMedia.js',
             'Source/Flux/VocationEchoFX.cpp','Source/Flux/VocationEchoes.inl','Source/Flux/VocationMap.inl',
             'Previews/Classes.html','Previews/Expedition.html','Rounds/ExpeditionBook.py','Rounds/ExpeditionBook.html.in',
             'Rounds/CheckExpeditionBook.py','Rounds/CheckPreviewLinks.py','Rounds/StageReels.py','Rounds/ClassFilms.py','Rounds/PreviewParity.py','Art/Classes.js',
             'Previews/Contacts.html','Previews/Gunsmith.html','Art/Standards.py','Art/CheckScenes.py','Rounds/Wildcoast.md',
             'Source/Flux/CombatParts.cpp', 'Source/Flux/CombatParts.h',
             'Rounds/VerifyIndigo.py','Rounds/IndigoChecks.inl')


REQUIRED += ('Source/Flux/WardenBoard.cpp','Source/Flux/WardenBoardTrial.cpp',
             'Source/Flux/Highcourt.cpp','Source/Flux/HighcourtRules.h','Source/Flux/Highcourt.h',
             'Art/HighcourtArt.blend','Art/Operators48.blend','Art/HighcourtPortraits.tsv',
             'Art/WardenStudy.cpp','Art/WardenBook.py','Art/WardenBook.html.in','Art/WardenBoard.js',
             'Art/WardenBookTest.py','Art/WardenCueQA.py','Art/DepartureQA.py','Rounds/WardenStudy.json','Rounds/WardenFilms.py',
             'Previews/Wardens.html','Previews/EdgeArts.html','Rounds/PilotFilms.py')


REQUIRED += ('Rounds/HighwaterFrames.py','Rounds/HighwaterFrames.json',
             'Rounds/FarShoreNotes.py','Rounds/FarShoreNotes.html.in','Previews/FarShore.html',
             'Rounds/CheckDeckDrill.py','Previews/DeckDrill.html','Rounds/HighwaterUpgrade.py',
             'Rounds/FarShoreFrames.py','Rounds/FarShoreFrames.json','Rounds/ShoreFilms.py','Rounds/CheckShoreFilms.py',
             'Previews/ScopeNorth130.png','Previews/ScopeEast130.png','Previews/ScopeFixedEast130.png',
             'Previews/FarShoreTitle130.png','Previews/Hangar130.png','Previews/Slots130.png','Previews/Erase130.png',
             'Rounds/BreakshoreBanks.py','Rounds/BreakshoreBanksStudy.cpp','Rounds/DocklightStudy.cpp','Previews/ShoreChart.html',
             'Art/Docklight.py','Art/Docklight.blend','Source/Flux/Docklight.h','Source/Flux/Docklight.inl',
             'Source/Flux/SaltprintTrial.inl','Rounds/BreakshoreTracks.py','Rounds/BreakshoreTracksStudy.cpp',
             'Content/Models/docklight_foot.tri','Content/Models/docklight_drum.tri','Content/Models/docklight_cage.tri',
             'Content/Models/docklight_vane.tri','Content/Models/docklight_finial.tri',
             'Rounds/CheckWovenScene.py','Rounds/PadCutStudy.cpp',
             'Rounds/ShoreChart.py','Rounds/ShoreChart.html.in','Rounds/ShoreChart.js','Rounds/ShoreChart.css','Rounds/ShoreChartProbe.cpp','Rounds/CheckShoreChart.py','Rounds/CheckShoreChart.js',
             'Rounds/PortableTextures.py','Rounds/TextureDelivery.json')
REQUIRED += ('Previews/HighwaterTitle121.png','Previews/Slots121.png','Previews/Erase121.png')
REQUIRED += ('Art/ImpactCueQA.py','Source/Flux/ImpactCue.h','Source/Flux/ImpactCueTrial.cpp',
             'Source/Flux/ImpactCueTests.cpp','Rounds/CheckVerifyRecovery.py','Previews/ScopeFixedEast121.png',
             'Art/BoldMapQA.py','Previews/ScopeBoldEast121.png','Previews/CabinetComfort121.png',
             'Previews/ImpactBolt121.png','Previews/ImpactShield121.png','Previews/ImpactGuard121.png',
             'Previews/ImpactDefeat121.png')
REQUIRED += ('Art/ScopeMapQA.py','Previews/ScopeEast121.png',
             'Source/Flux/ScopeMap.cpp','Source/Flux/ScopeMap.h',
             'Source/Flux/ScopeGoals.cpp','Source/Flux/ScopeGoals.h',
             'Previews/ScopeNorth121.png','Previews/ScopeNotices121.png')
REQUIRED += ('Art/Skystep.blend','Art/Skystep.py','Art/SkystepSigns.py',
             'Source/Flux/Skystep.cpp','Source/Flux/Skystep.h','Source/Flux/SkystepFilm.h',
             'Source/Flux/SkystepCorridors.cpp','Source/Flux/SkystepCorridors.h',
             'Source/Flux/SkystepTrial.cpp','Source/Flux/SkyRangeTrial.cpp',
             'Rounds/SkyGuide.py','Rounds/SkyFilms.py','Rounds/CheckSkyGuide.py',
             'Previews/Skystep.html','Previews/SkystepRun121.mp4','Previews/SkyRange121.mp4',
             'Previews/SkystepApproach121.png','Previews/SkyRangeLaunch121.png',
             'Previews/SkyRangeClear121.png','Art/WildhuntForge.blend','Art/WildhuntForge.py')


REQUIRED += ('Art/ArsenalTideFit.py','Art/ArsenalTide.md','Rounds/ArsenalFeel.py',
             'Source/Flux/WingMap.h','Rounds/WingMapTest.cpp','Rounds/CheckShoreDuets.py',
             'Rounds/BreakshoreSignals.json','Previews/NacreGuard130.png',
             'Previews/NacreReplay130.png','Previews/SkipAmmo130.png',
             'Source/Flux/LifelineDepth.inl','Source/Flux/LifelineTactics.h',
             'Source/Flux/ArsenalDraw.cpp','Source/Flux/ArsenalBudget.h')
REQUIRED += tuple('Rounds/'+path for path in """
BreakshoreReadStudy.cpp BreakshoreReadStudy.cmd BreakshoreReadFrame.py OutlandsLines.py
CoastalTours.py ShoreMotion.cpp ShoreAudit.cpp TidepoolTest.cpp LifelineCheck.py
LifelineDepth.ps1 LifelineTours.py LifelineArmor.py VerifyGearBudget.ps1 GearRehearsalProbe.cpp
CombatGaugeTest.cpp FairwindTest.cpp SaltwaterTest.cpp SpindriftTest.cpp SailMotionTest.cpp LifelineBriefing.py
BreakshoreCrossing.py BreakshoreCrossingStudy.cpp OperatorPortraits.py
""".split())
REQUIRED += tuple('Art/'+path for path in """
LacquerTile.py LacquerBake.py T_Lacquer.tga BreakshoreCrestStudio.py ShoreVoices.py
ShoreStudio.py BakeShore.py ShorePets.py ShorePoses.z Tidepool.py Fairwind.py
FairwindMaterial.py Lagoon.py LagoonMaterial.py CoastalGraph.py SpindriftMaterial.py CheckFinish.py MainsailMaterial.py HighSeasForge.py HighSeasStudio.py
LifelineBatch.py Operators60.py Operators60Motion.py Frontier.md CrewWall.ps1 Keelworks.py Founders.py Keelworks.blend KeelAudit.py OperatorRigStudy.cpp
""".split())
REQUIRED += tuple('Source/Flux/'+path for path in """
BreakshoreReadArt.h BreakshoreReadRules.h BreakshoreReads.cpp BreakshoreReads.h
BreakshoreReadTrial.cpp BreakshoreSea.cpp SurfContact.h Saltwater.h SurfTrial.cpp Spindrift.h ChannelLife.cpp
BreakshorePostPath.h SailMotion.h Mainsail.h Mainsail.cpp MainsailTrial.cpp
ChannelLife.h TidepoolMotion.h Fairwind.cpp FairwindRules.h CombatGauges.h Outlands.cpp
OutlandsCamera.cpp OutlandsDispatch.cpp OutlandsLinePilot.inl OutlandsLineTrial.inl
OutlandsLines.h OutlandsHUD.cpp OutlandsTrial.cpp OutlandsWorld.cpp Lifeline.cpp
LifelineArmor.cpp LifelineArt.cpp LifelineConvoy.cpp LifelineHarbor.cpp LifelineHUD.cpp
LifelineSignals.cpp LifelineTeam.cpp LifelineTrial.cpp OperatorWall.cpp OperatorWall.h KeelModels.inl KeelMotion.inl BreakshoreCrossing.h BreakshoreCrossingTrial.cpp
""".split())
REQUIRED += tuple('Content/Portraits/'+path for path in """
Frontier.png CrewWall.png HighSeasGlyphs.png HighSeasMarks.png
""".split())

REQUIRED += ('Source/Flux/BreakshoreMerit.h','Source/Flux/BreakshoreMeritTrial.cpp',
             'Source/Flux/ShoulderKit.h','Source/Flux/ShoulderKit.cpp','Source/Flux/ShoulderKitTrial.cpp')
REQUIRED += tuple('Source/Flux/'+f for f in """
Deckhands.h DeckhandsSoles.inl DeckhandsTrim.inl DeckhandsTrial.cpp BraceReview.cpp PilotBrace.h SwarmFlow.h OutlandsPicket.h OutlandsPicket.inl OutlandsMarkers.h
BreakshoreBankRules.h BreakshoreBanks.h BreakshoreBanks.cpp BreakshoreBanksTrial.cpp
OperatorWake.cpp OperatorWake.h OperatorWakeRules.h
BreakshoreSignals.cpp BreakshoreSignals.h BreakshoreSignalsRules.h BreakshoreSignalsTrial.cpp
""".split())
REQUIRED += tuple('Art/'+f for f in ('Deckhands.py','DeckhandsStudio.py','DeckhandsAudit.py','Deckhands.blend'))
REQUIRED += tuple('Rounds/'+f for f in """
DeckhandsProbe.cpp DeckhandsProbe.cmd Deckhands.md PilotBraceStudy.cpp PilotBraceStudy.py SwarmGateStudy.cpp PicketStudy.cpp MarkerStudy.cpp
BreakshoreSignals.py BreakshoreSignalsStudy.cpp
""".split())
REQUIRED += ('Rounds/KeelGestureTest.cpp','Rounds/BreakshoreMeritStudy.cmd','Rounds/BreakshoreMeritStudy.cpp',
             'Rounds/ProfileCampaign.ps1','Rounds/PlayMetrics.py','Rounds/RecordTake.py',
             'Rounds/PilotRoll.py','Rounds/FrameReview.py','Rounds/BreakshoreMeritCheck.py',
             'Rounds/FrameTable.py','Rounds/FrameTable.html.in','Rounds/CheckFrameTable.py',
             'Rounds/AuroraTrips.py','Rounds/CheckAuroraTrips.py','Rounds/FieldTrials.py',
             'Rounds/LifelineVoyage.py','Rounds/LifelineVoyageTest.py')
REQUIRED += ('Previews/LifelineBriefing.html', 'Content/Finish/M_Mainsail.uasset', 'Content/Finish/M_Spindrift.uasset')
REQUIRED += ('Rounds/PortableReadback.py','Rounds/PortableReadback.json')
REQUIRED += ('Rounds/PartnerFilms.py','Art/PartnerMedia.js','Art/PartnerBrowserTest.py',
             'Rounds/OutlandsLanes.py','Rounds/OutlandsLanes.inl','Rounds/OutlandsDepth.inl','Rounds/Escort/Shoulders.inl')
REQUIRED += ('Rounds/OpeningStudy.py','Rounds/OpeningStudy.json',
             'Rounds/OpeningGuide.py','Rounds/OpeningGuide.html.in',
             'Rounds/CheckOpeningGuide.py','Previews/FirstSector.html',
             'Rounds/CheckCheckpoint.py','Previews/Checkpoint.html',
             'Rounds/Bearings.py','Rounds/Bearings.html.in','Rounds/BearingsPad.js',
             'Rounds/BearingsModel.js','Rounds/CheckBearings.py','Previews/Bearings.html')

REQUIRED += tuple(f'Content/Models/outlands_yard_{i:02d}.tri' for i in range(50))
REQUIRED += ('Art/OutlandsYard.py','Art/OutlandsYard.blend','Rounds/OutlandsYardCheck.py',
             'Rounds/TideTours.py','Rounds/CheckTideTours.py','Rounds/OutlandsYardStudy.cpp','Source/Flux/OutlandsYard.h','Source/Flux/OutlandsYard.inl',
             'Source/Flux/OutlandsLesson.inl','Source/Flux/OutlandsDepth.inl','Source/Flux/OutlandsWaves.h','Source/Flux/OutlandsWave.inl','Source/Flux/OutlandsWaveTest.inl',
             'Source/Flux/OutlandsWaveHUD.inl','Source/Flux/OutlandsDockTrial.inl',
             'Source/Flux/OutlandsTraining.inl','Source/Flux/OutlandsDockHUD.inl','Source/Flux/OutlandsCraft.inl',
             'Source/Flux/OutlandsRoll.h','Source/Flux/OutlandsRoll.inl','Source/Flux/OutlandsRollTrial.inl')


def project_file(folder, name):
    # GitHub keeps its own README and ignore rules. /restore places the two
    # original project files under Docs/Project, without changing their links.
    target = folder / name
    if name not in ('README.md', '.gitignore'):
        return target
    originals = folder / 'Docs' / 'Project'
    overlay = originals / name
    if not (originals / 'README.md').is_file() or not (originals / '.gitignore').is_file():
        return target
    if overlay.is_symlink() or folder.resolve() not in overlay.resolve().parents:
        raise ValueError('Unexpected project overlay ' + name)
    return overlay


def enumerate_files():
    files = {x: project_file(ROOT, x) for x in ROOT_FILES}
    for base in ROOT_DIRS:
        for f in (ROOT / base).rglob('*'):
            rel = f.relative_to(ROOT)
            if len(rel.parts) > 2 and rel.parts[1].casefold().startswith(PROBE_DIRS.get(base, ())):
                continue
            if not f.is_file() or f.suffix.lower() in EXCLUDED:
                continue
            if any(x.casefold() in {'saved', 'intermediate', 'savegames', '__pycache__', '.git', 'node_modules'} for x in rel.parts):
                continue
            if f.is_symlink() or ROOT not in f.resolve().parents:
                raise ValueError('Archive path escapes project ' + str(f))
            files[rel.as_posix()] = f
    return files


def check_files(files):
    from ClassFilms import delivery_files
    from PilotFilms import operator_files
    from PartnerFilms import partner_files
    from WardenFilms import warden_files
    import StageReels
    reels = {'Content/Reels/'+key+'.ffr' for group in StageReels.LAYOUT for key in StageReels.expected(group)}
    selected = {key for key in files if key.startswith('Content/Reels/') and key.lower().endswith('.ffr')}
    if selected != reels:
        raise ValueError('Unexpected recording set in source '+str(sorted(selected ^ reels)[:5]))
    for p in (delivery_files(ROOT/'Previews'/'ClassesMedia', ROOT)
              +operator_files(ROOT/'Previews'/'CrewMedia',ROOT)
              +partner_files(ROOT/'Previews'/'PartnerMedia',ROOT)
              +warden_files(ROOT/'Previews'/'WardenMedia',ROOT)):
        if p.relative_to(ROOT).as_posix() not in files:
            raise ValueError('Recording not selected for source '+p.name)
    from FarShoreNotes import MOVIES, edition, MARKDOWN
    release = edition((ROOT/MARKDOWN).read_text(encoding='utf-8-sig'))[0] == 'Release changelog'
    if release:
        # Regenerated pages can be wrong even when every file is present.
        # Compare the same HTML that the player and a fresh checkout will use.
        import FarShoreNotes, SceneGallery, StartBook
        if files['Previews/FarShore.html'].read_bytes()!=FarShoreNotes.render(ROOT)[0].encode('utf8'):
            raise ValueError('Outdated illustrated notes. Run python -B Rounds/FarShoreNotes.py')
        if files['Previews/Gallery.html'].read_text(encoding='utf8')!=SceneGallery.render(ROOT):
            raise ValueError('Outdated gallery. Run python -B Rounds/SceneGallery.py')
        StartBook.build(ROOT,files['Start Here.html'],check=True)
        import FrameTable
        if 'Rounds/FrameTable.json' not in files:
            raise ValueError('Missing portable profile table')
        timings=FrameTable.published()
        import FieldTrials
        if not {'Rounds/AuroraTrips.json','Rounds/LifelineVoyage.json'}<=files.keys():
            raise ValueError('Missing route studies')
        editor = timings['sourceSha256']['UnrealEditor-Flux.dll']
        FieldTrials.portable(editor)
        from FlightPairs import read as flight_pairs, PUBLIC
        import json
        if not {'Rounds/FlightPairs.py','Rounds/FlightPairs.json','Rounds/CheckFlightDeck.py',
                'Rounds/CoastalPages.py','Rounds/CheckCleanBuild.ps1','Art/StudioViewportQA.py',
                'Art/FieldSuitCheck.py','Art/HangarFraming.py'}<=files.keys():
            raise ValueError('Missing handbook or installation checks')
        if json.loads(PUBLIC.read_bytes())['module'] != editor or sum(map(len,flight_pairs())) != 480:
            raise ValueError('Incorrect operator evidence in the handbook')
    if MOVIES or release:
        import ShoreFilms
        highlights = ShoreFilms.verify()
        if 'Rounds/ShoreFilms.json' not in files:
            raise ValueError('Missing native film index')
        expected = {'Previews/'+r['file'] for r in highlights.values()}
        actual = {p for p in files if re.fullmatch(r'Previews/Shore-.*-130\.mp4',p,re.I)}
        if expected != actual:
            raise ValueError('Unexpected 1.3 highlight set '+str(sorted(expected ^ actual)))
    errors = []
    for n in REQUIRED:
        if n not in files:
            errors.append('Required file missing ' + n)
    for n, f in files.items():
        if not f.is_file():
            errors.append('Missing project file ' + n)
            continue
        if f.suffix.lower()=='.py':
            try:
                compile(f.read_bytes(),n,'exec')
            except (SyntaxError, ValueError) as exc:
                errors.append(f'{n} - {exc}')
        if f.suffix != '.md':
            continue
        for link in re.findall(r'\]\(([^)]+)\)', f.read_text(encoding='utf-8-sig')):
            if link.startswith(('http:', 'https:', '#', 'mailto:')):
                continue
            dest = ((ROOT / n).parent / unquote(link.split('#')[0])).resolve()
            if ROOT not in dest.parents or dest.relative_to(ROOT).as_posix() not in files:
                errors.append(n + ' -> ' + link)
    if len({n.casefold() for n in files}) != len(files):
        errors.append('Case-insensitive name collision')
    if errors:
        raise RuntimeError('\n'.join(errors))


def desktop_config(src):
    # A mobile file server writes a per-project connection token during local editing.
    # Leave the author's editor configuration alone. This distribution targets Windows.
    out = []
    mobile = False
    for line in src.splitlines(keepends=True):
        if line.strip().startswith('['):
            mobile = line.strip().casefold() == '[/script/androidfileservereditor.androidfileserverruntimesettings]'
        if not mobile:
            out.append(line)
    result = ''.join(out)
    if re.search(r'(?im)^\s*SecurityToken\s*=', result):
        raise ValueError('Unexpected access token in configuration')
    return result


def portable_bytes(name, src):
    # Do not change the artist's source. Remove only deployment-irrelevant
    # local configuration and Blender workspace/output history in the ZIP.
    if name == 'Config/DefaultEngine.ini':
        return desktop_config(src.read_text(encoding='utf-8-sig')).encode('utf-8')
    if src.suffix.lower()=='.uasset':
        from PortableTextures import export_texture
        return export_texture(src)
    if src.suffix.lower()=='.blend':
        from PortableScenes import portable_scene
        return portable_scene(src)
    return None


def bundle(dest, files):
    if dest.name.casefold()==('Fluxfall-'+VERSION+'-Source.zip').casefold():
        from FarShoreNotes import require_release
        require_release()
    if dest.suffix.lower() != '.zip' or dest.parent.resolve() != ROOT:
        raise ValueError('Choose a project-root .zip')
    temp = dest.with_suffix('.zip.part')
    with zipfile.ZipFile(temp, 'w', zipfile.ZIP_DEFLATED, compresslevel=5) as z:
        for n in sorted(files):
            content = portable_bytes(n, files[n])
            if content is not None:
                z.writestr(n, content)
            else:
                z.write(files[n], n)
    with zipfile.ZipFile(temp) as z:
        for n in z.namelist():
            if n.casefold().endswith('.ini') and re.search(rb'(?im)^\s*SecurityToken\s*=', z.read(n)):
                raise ValueError('Unexpected access token in ' + n)
        if set(z.namelist()) != set(files) or z.testzip() is not None:
            raise RuntimeError('Source archive integrity check failed')
        for n in files:
            if n.casefold().endswith('.sav') or '..' in Path(n).parts or n.startswith('/'):
                raise RuntimeError('Untrusted archive entry ' + n)
    temp.replace(dest)
    with dest.open('rb') as stream:
        h = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    Path(str(dest) + '.sha256').write_text(h.hexdigest() + '  ' + dest.name + '\n')
    print(f'{len(files)} entries / {dest.stat().st_size} bytes / {h.hexdigest()}')


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('--out', type=Path, default=ROOT/('Fluxfall-'+VERSION+'-Source.zip'))
    cli.add_argument('--audit', action='store_true')
    opts = cli.parse_args()
    sources = enumerate_files()
    check_files(sources)
    print('Verified source selection and local guide links')
    if not opts.audit:
        bundle(opts.out, sources)

