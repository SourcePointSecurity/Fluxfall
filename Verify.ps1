param([string[]]$Only = @(), [switch]$IsolatedLogic)
# VerifyTogether.py only delegates ordinary, headless FluxTrial cases. The
# renderer, automation and checkpoint sequence stay on the primary process.
if ($IsolatedLogic) {
    if (!$Only.Count) { throw 'Explicit test IDs required for an isolated worker.' }
    $privateRoot = Join-Path $PSScriptRoot ('Saved/Verification/Logic/' + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $privateRoot -ErrorAction Stop | Out-Null
}
$failedChecks = [Collections.Generic.List[string]]::new()
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
New-Item -ItemType Directory -Force Saved/Verification | Out-Null
$engine = "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
function Invoke-FluxCheck([string]$Name, [string]$Flags, [string[]]$Patterns) {
    if ($Only.Count -and $Only -notcontains $Name) { return }
    try {
    $log = Join-Path $PSScriptRoot "Saved/Verification/$Name.log"
    # Only the interactive Editor should start its optional MCP listener.
    # This command line override is scoped to each test process.
    # Keep XInput hardware separate from synthesized sticks and disconnects.
    # Rounds/ObserveController.ps1 deliberately uses the real device instead.
    $argsText = '"{0}\Flux.uproject" -game -Multiprocess -NoGamepad -DisablePlugins=XInputDevice -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False -NullRHI -NoSound -NoLiveCoding -unattended -NoSplash -abslog="{1}" {2}' -f $PSScriptRoot,$log,$Flags
    if ($Name -eq 'SoundMixCheck' -and $Flags.Contains('-DeterministicAudio')) {
        $argsText = $argsText.Replace('-NoSound ','')
    }
    # The surface trial inspects the compiled Workshop material and linear texture.
    # Give it a real (offscreen) renderer, including the plain-material control.
    if ($Flags -match '(?:^| )-Flux(?:BreakshoreTrial|BreakshoreFauna|Cistern|Outlands|Lifeline|Hunt|Salvage|SkystepView|SkyRange|ScopeMap|Rainfront|Highcourt|PeakFaces|Wardens|Operators48|Atelier|Armature|Classes96|CapeFlight|Mech|Partners|Roost|PetEscort|RuneArms|TrainingMap|Crownfall|Tideplate|LootLens|SpellVerses|Fieldcraft|SaltVow|GunLegacy|Mantles|WeaponFinder|Hearts|EdgeArts|Archipelago|SpellEvolution|Isles|Glasswing|WildDuets|Captains|Species|ArmorShop|Wildcoast|PathActions|GuideGallery|Tailor|ClassDesk|Powers|PathViews|TrainSlot|LessonDesk|DeckReview|GardenTrial|CharmRigCheck|Keepsakes|Recasts|StudioTrial|BondArts|BenchEvents|SoundCheck|BenchTrial|WorkshopTrial|Glass|KitBag|RangeHouse|EdgeTrial|Canticles|Highwater|Causeway|Companions|LaunchGate|SurfaceTrial|Starfall|Panorama|Argent|Portraits|PairLens|FieldKit|Impact|Regalia|Journey|Stronghold|SwarmRun|Optics|Furnace|Glasshouse|Garden|SummitDuel|SummitKit|SummitWorld|DungeonReplay|VaultWorld|AuroraArms|AuroraArt|BreezeTrial|Zenith|Vigil|BuildGuide|Rescue|Wayfinder|LightTrial|Cabinet|Tandem|TandemMark|AetherGuard|Tithe|Wake|FieldNotes|Pilgrimage|Motes|BeaconGame|BeaconArt|Signal|Relay|Caravan|CaravanArt|Arsenal|HuntGuide|PetEscort|Roost|PetMenu|BossPact|Brands|ThunderRun|Furnaceback|Rayvolt|Weatherline|BrandCharm|Intaglio|SimpleDrops|Stormfront|ArmoryMouse|Atlas|Breakaway|Draft|Airworks|AfterstormGuns|Armorer|Convergence|Reserve|Traverse|Trailhead|PetPair|Crest|Talent|Sunprint|Court|Cartouche|Prizewind|Spillway|Illuminator|Sunforge|AirGate|Moonsail|MoonsailVisual|Observatory|ObservatoryQuiet|PetMatch|Firefly|Pairings|PassageProof|Spellhand|SignalViews|Loom|RivetArt|MachinedArt|EstuaryPlay|BasinViews|Rehearsal|Patterns|OperaPlay|TheatreViews|Departures|Filigree|FocusHUD|PassagePlay|PassageViews|PassageMetal|RedoubtPlay|WatchViews|RedoubtArt|Stitch|Witness|Compass|Confluence|Windstep|ImpactCue|Blindside|Pursuit|ZephyrViews|Gyres|Welcome|Encore|Skyline|Strata)(?: |$)') {
        $argsText = $argsText.Replace('-NullRHI','-windowed -ResX=1280 -ResY=720 -NoVSync -FluxPace=60')
        # A test-only adapter override lets the render queue run on the
        # integrated GPU when the discrete GPU is busy with another job.
        if ($env:FLUX_TEST_ADAPTER) {
            if ($env:FLUX_TEST_ADAPTER -notmatch '^[0-9]{1,2}$') {throw 'Use a numeric FLUX_TEST_ADAPTER index.'}
            $argsText += ' -graphicsadapter=' + $env:FLUX_TEST_ADAPTER
        }
    }
    if ($IsolatedLogic) {
        if (!$argsText.Contains(' -NullRHI ') -or $Flags -notmatch '(?:^| )-FluxTrial(?: |$)' -or $Flags -match '-FluxResume') {
            throw 'Only non-rendering FluxTrial checks can be delegated.'
        }
        $argsText += ' -UserDir="{0}/" -NoP4' -f $privateRoot.Replace('\','/')
    }
    if (!$IsolatedLogic -and $env:FLUX_CAPTURE_GROUP -and $Name -ne 'ExitReplayCheck' -and $Flags.Contains('-RenderOffscreen')) {
        if ($env:FLUX_CAPTURE_GROUP -notmatch '^[A-Za-z0-9_-]{1,38}$') {throw 'Invalid capture group.'}
        $captureRoot = Join-Path $PSScriptRoot ("Saved/Verification/Visuals/" + $env:FLUX_CAPTURE_GROUP + "/" + $Name)
        New-Item -ItemType Directory -Force -Path $captureRoot -ErrorAction Stop | Out-Null
        $argsText += ' -UserDir="{0}/" -NoP4' -f $captureRoot.Replace('\','/')
        if ($env:FLUX_CAPTURE_SHOTS -eq '1' -and $argsText.Contains(' -NullRHI ')) {
            throw "Screenshot capture requires an offscreen renderer for $Name. Check the renderer selector."
        }
        if ($env:FLUX_CAPTURE_SHOTS -eq '1' -and !$Flags.Contains('-FluxShots')) { $argsText += ' -FluxShots' }
        # Alternate sizes are for isolated visual checks only. The complete
        # release gate continues to use its own standard 720p reference.
        if ($Only.Count -and $env:FLUX_CAPTURE_SIZE -and $argsText.Contains('-ResX=1280 -ResY=720')) {
            if ($env:FLUX_CAPTURE_SIZE -notmatch '^(1280x720|1600x900|1920x1080|1600x1200|2560x1440|1680x720|3440x1440)$') {throw 'Unknown visual test dimensions.'}
            $captureSize = $env:FLUX_CAPTURE_SIZE -split 'x'
            $argsText = $argsText.Replace('-ResX=1280 -ResY=720', ('-ResX={0} -ResY={1}' -f $captureSize[0],$captureSize[1]))
        }
    }
    if ($Name -eq 'ExitReplayCheck') {
        # Only this replay exercises a disk round trip. Multiprocess disables
        # config writes unless explicitly enabled. Give it a private user root
        # even when the verifier selects it as its only case on the main worker.
        if (!$IsolatedLogic) {
            $settingsRoot = Join-Path $PSScriptRoot ('Saved/Verification/Preferences/' + [Guid]::NewGuid().ToString('N'))
            New-Item -ItemType Directory -Path $settingsRoot -ErrorAction Stop | Out-Null
            $argsText += ' -UserDir="{0}/" -NoP4' -f $settingsRoot.Replace('\','/')
        }
        $argsText += ' -MultiprocessSaveConfig'
    }
    $process = Start-Process -WindowStyle Hidden -FilePath $engine -ArgumentList $argsText -PassThru
    $process.WaitForExit()
    $process.Refresh()
    if ($process.ExitCode -ne 0) { throw "Unreal exited with $($process.ExitCode). See $log" }
    $outputText = Get-Content -LiteralPath $log -Raw
    if ($outputText -match "Result=\{Fail|Fatal error:|Ensure condition failed|mesh .* : 0 sections|Failed to compile Material|doesn.t have a valid ShaderMap|LogNiagara: Error:|LogShaderCompilers: Error:|MaterialShaderMap is null") { throw "Failure in $log" }
    if ($Name -eq 'AutomationCheck') {
        # Require each registered case by full path, even when one name prefixes another.
        $seenPaths = @([regex]::Matches($outputText, 'Result=\{Success\}[^\r\n]+Path=\{(Flux\.[^}]+)\}') | ForEach-Object { $_.Groups[1].Value })
        $registeredPaths = @(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'Source/Flux') -File | Where-Object { $_.Extension -in '.cpp','.inl','.h' } | ForEach-Object {
            $code = [IO.File]::ReadAllText($_.FullName)
            [regex]::Matches($code,'IMPLEMENT_(?:SIMPLE|COMPLEX|CUSTOM_SIMPLE)_AUTOMATION_TEST\(\s*\w+\s*,\s*"(Flux\.[^"]+)"') | ForEach-Object { $_.Groups[1].Value }
        })
        $absent = @($registeredPaths | Where-Object { $seenPaths -cnotcontains $_ })
        if ($registeredPaths.Count -eq 0 -or $absent.Count) { throw ('Incomplete Unreal automation suite. Missing ' + ($absent -join ', ')) }
    }
    foreach ($pattern in $Patterns) {
        # The optional high-resolution field guide captures each of the three map
        # angles. A standard verification pass still requires zero screenshot writes.
        if ($Flags.Contains('-FluxScopeMap') -and $argsText.Contains('-FluxShots') -and $pattern.StartsWith('ScopeMap complete PASS')) {
            $pattern = $pattern.Replace('views=0','views=3')
        }
        if ($outputText -notmatch $pattern) { throw "Missing result $pattern in $log" }
    }
    Write-Output "$Name passed"
    } catch {
        $failedChecks.Add($Name)
        Write-Warning "$Name failed. $_"
    }
}
Invoke-FluxCheck "AutomationCheck" '-FluxAutomation -ForceLogFlush -ExecCmds="Automation RunTests Flux." -TestExit="Automation Test Queue Empty"' @('Result=\{Success\}.*Flux.Release.FiveJourneys','Result=\{Success\}.*Flux.Release.LoadoutPreservation','LoadoutPreservation PASS sample=0 profiles=50 checkpoints=100','Result=\{Success\}.*Flux.Arena.Nav','Result=\{Success\}.*Flux.Classes.Evolutions','Result=\{Success\}.*Flux.Arena.DriftPlate','Result=\{Success\}.*Flux.Arcanum.Progression','Result=\{Success\}.*Flux.Progression','Result=\{Success\}.*Flux.Skills','Result=\{Success\}.*Flux.Campaign.Schedule','Result=\{Success\}.*Flux.Loot','Result=\{Success\}.*Flux.Crew.Builds','Result=\{Success\}.*Flux.Arena.DistrictBoss','Result=\{Success\}.*Flux.Ascension','Result=\{Success\}.*Flux.Arena.Elevation','Result=\{Success\}.*Flux.Mastery','Result=\{Success\}.*Flux.Arena.Tactics','Result=\{Success\}.*Flux.EclipseLoot','Result=\{Success\}.*Flux.Arcanum.Progression\}','Result=\{Success\}.*Flux.Arcanum.Reactions','Result=\{Success\}.*Flux.Arcanum.Accounting','Result=\{Success\}.*Flux.Arcanum.SweptContact','Result=\{Success\}.*Flux.Breakline.Timing','Result=\{Success\}.*Flux.BreaklineLoot','Result=\{Success\}.*Flux.Tempest.Progression','Result=\{Success\}.*Flux.Tempest.LegacyAndArrays','Result=\{Success\}.*Flux.Tempest.ClaimBoundaries','Result=\{Success\}.*Flux.Tempest.ResearchAndArmory','Result=\{Success\}.*Flux.Highline.Crew','Result=\{Success\}.*Flux.Highline.Hands','Result=\{Success\}.*Flux.VectorLoot','Result=\{Success\}.*Flux.Vector.Machines','Result=\{Success\}.*Flux.Vector.Ballistics','Result=\{Success\}.*Flux.Wildhunt.Rituals','Result=\{Success\}.*Flux.Drift.Hunts','Result=\{Success\}.*Flux.Proofroom.Score','Result=\{Success\}.*Flux.Proofroom.Lanes','Result=\{Success\}.*Flux.Arena.Relayfall','Result=\{Success\}.*Flux.Salvage.Persistence','Result=\{Success\}.*Flux.Salvage.Routing','Result=\{Success\}.*Flux.Sightline.Radial','Result=\{Success\}.*Flux.Sightline.Response','Result=\{Success\}.*Flux.Arena.Fathom','Result=\{Success\}.*Flux.Loadout.Persistence','Result=\{Success\}.*Flux.Loadout.Roster','Result=\{Success\}.*Flux.Kiln.Catalog','Result=\{Success\}.*Flux.Kiln.Rewards','Result=\{Success\}.*Flux.Kiln.Temper','Result=\{Success\}.*Flux.Kiln.Mechanisms','Result=\{Success\}.*Flux.Kiln.Mechanics','Result=\{Success\}.*Flux.Arena.Undertow','Result=\{Success\}.*Flux.Armor.Persistence','Result=\{Success\}.*Flux.Armor.Effects','Result=\{Success\}.*Flux.Starfall.Intercept','Result=\{Success\}.*Flux.Starfall.Crew','Result=\{Success\}.*Flux.Wardens.Carillon','Result=\{Success\}.*Flux.Carillon.Relics.Persistence','Result=\{Success\}.*Flux.Carillon.Relics.Effects','Result=\{Success\}.*Flux.Movement.Windlass','Result=\{Success\}.*Flux.Slipstream.Paths.Persistence','Result=\{Success\}.*Flux.Slipstream.Clearance','Result=\{Success\}.*Flux.Slipstream.Paths.Windows','Result=\{Success\}.*Flux.Nightglass.Glassworks.Catalog','Result=\{Success\}.*Flux.Nightglass.Glassworks.Contact','Result=\{Success\}.*Flux.Weapons.Nightglass','Result=\{Success\}.*Flux.Longreach.FieldOrders.Policy','Result=\{Success\}.*Flux.Longreach.FieldOrders.Pressure','Result=\{Success\}.*Flux.Arena.Windway','Result=\{Success\}.*Flux.Prismforge.Policy','Result=\{Success\}.*Flux.Prismforge.Persistence','Result=\{Success\}.*Flux.Prismforge.Seats','Result=\{Success\}.*Flux.Wardens.Rootwake','Result=\{Success\}.*Flux.Rootwake.Cultivar.Grafts','Result=\{Success\}.*Flux.Rootwake.Cultivar.Save','Result=\{Success\}.*Flux.Ironwork.Quickdraw.Slots','Result=\{Success\}.*Flux.Ironwork.Quickdraw.Pointer','Result=\{Success\}.*Flux.Operations.Foundry','Result=\{Success\}.*Flux.Ironwork.Service','Result=\{Success\}.*Flux.Lens.Techniques.Profile','Result=\{Success\}.*Flux.Lens.Techniques.Combat','Result=\{Success\}.*Flux.Lens.Sigils','Result=\{Success\}.*Flux.Arena.Whitecap','Result=\{Success\}.*Flux.Whitecap.Soundings.Profile','Result=\{Success\}.*Flux.Whitecap.Soundings.Scan','Result=\{Success\}.*Flux.Lodestar.Arsenal.Catalog','Result=\{Success\}.*Flux.Lodestar.Arsenal.Conduit','Result=\{Success\}.*Flux.Weapons.Lodestar','Result=\{Success\}.*Flux.Lodestar.Art','Result=\{Success\}.*Flux.AI.Doorways','Result=\{Success\}.*Flux.Galleria.Strongbox.Profile','Result=\{Success\}.*Flux.Galleria.Strongbox.Alignment','Result=\{Success\}.*Flux.Afterimage.Builds.Profile','Result=\{Success\}.*Flux.Crew.Afterimage.Combat','Result=\{Success\}.*Flux.Wardens.TitanBeam','Result=\{Success\}.*Flux.Lighthouse.FirstCampaign','Result=\{Success\}.*Flux.Battalion.Motion','Result=\{Success\}.*Flux.Battalion.SupportLine','Result=\{Success\}.*Flux.Battalion.Dossier.Profile','Result=\{Success\}.*Flux.Battalion.Dossier.Navigation','Result=\{Success\}.*Flux.Arena.Railhead','Result=\{Success\}.*Flux.Wardens.Maelstrom','Result=\{Success\}.*Flux.Maelstrom.Spray','Result=\{Success\}.*Flux.Maelstrom.Sockets','Result=\{Success\}.*Flux.Tidepool.Progression','Result=\{Success\}.*Flux.Production.PadRoute','Result=\{Success\}.*Flux.Signal.Discovery','Result=\{Success\}.*Flux.Signal.Controls','Result=\{Success\}.*Flux.Tidepool.Timing','Result=\{Success\}.*Flux.Moonwell.Bonds','Result=\{Success\}.*Flux.Navigation.Breadcrumbs','Result=\{Success\}.*Flux.Breadcrumbs.Mentor','Result=\{Success\}.*Flux.Moonwell.Ribbons','Result=\{Success\}.*Flux.Moonwell.Matrices','Result=\{Success\}.*Flux.Moonwell.Pack','Result=\{Success\}.*Flux.Vanguard.Telegraphs','Result=\{Success\}.*Flux.Vanguard.Sigils','Result=\{Success\}.*Flux.Vanguard.Appointments','Result=\{Success\}.*Flux.Vanguard.Matrices','Result=\{Success\}.*Flux.Brassline.Motions','Result=\{Success\}.*Flux.Weapons.Brassline','Result=\{Success\}.*Flux.Brassline.Arsenal','Result=\{Success\}.*Flux.Skyvault.Circuit','Result=\{Success\}.*Flux.Skyvault.Kites','Result=\{Success\}.*Flux.Arena.Skyvault','Result=\{Success\}.*Flux.Solstice.Effects','Result=\{Success\}.*Flux.Crew.Helio','Result=\{Success\}.*Flux.Solstice.Builds.Profile','Result=\{Success\}.*Flux.Crown.Spells','Result=\{Success\}.*Flux.Crown.Effects','Result=\{Success\}.*Flux.Arcanum.Crown','Result=\{Success\}.*Flux.Arena.Cistern','Result=\{Success\}.*Flux.Cistern.Water','Result=\{Success\}.*Flux.Cistern.Valves','Result=\{Success\}.*Flux.Argent.Vault','Result=\{Success\}.*Flux.Sightline.Focus','Result=\{Success\}.*Flux.Launch.Continuity','Result=\{Success\}.*Flux.Launch.Sustain','Result=\{Success\}.*Flux.Launch.Training','Result=\{Success\}.*Flux.Production.Output','Result=\{Success\}.*Flux.Launch.Cabinet','Result=\{Success\}.*Flux.Heirloom.Honors','Result=\{Success\}.*Flux.Heirloom.Transit','Result=\{Success\}.*Flux.Studio.PortraitMotion','Result=\{Success\}.*Flux.Studio.Contact','Result=\{Success\}.*Flux.Studio.Gunplay','Result=\{Success\}.*Flux.Launch.CombatHUD','Result=\{Success\}.*Flux.Launch.SpellPairs','Result=\{Success\}.*Flux.Studio.Impact','Result=\{Success\}.*Flux.Studio.RailSoles','Result=\{Success\}.*Flux.Combat.BoltPath','Result=\{Success\}.*Flux.Launch.Rejoin','Result=\{Success\}.*Flux.Journey.SeparateProfiles','Result=\{Success\}.*Flux.Outrider.Swarm','Result=\{Success\}.*Flux.Outrider.Stronghold','Result=\{Success\}.*Flux.Journey.Optics','Result=\{Success\}.*Flux.Furnace.Garden','Result=\{Success\}.*Flux.Furnace.Pilots','Result=\{Success\}.*Flux.Arena.Glasshouse','Result=\{Success\}.*Flux.Summit.Duel','Result=\{Success\}.*Flux.Summit.Progress','Result=\{Success\}.*Flux.Arena.Summit','Result=\{Success\}.*Flux.Aurora.Checkpoints','Result=\{Success\}.*Flux.Aurora.ReceiverMotion','Result=\{Success\}.*Flux.Aurora.Mechanics','Result=\{Success\}.*Flux.Aurora.Rewards','Result=\{Success\}.*Flux.Arena.Breeze','Result=\{Success\}.*Flux.Arena.Vaults','Result=\{Success\}.*Flux.Zenith.Ranks','Result=\{Success\}.*Flux.Zenith.ScoredKeeps','Result=\{Success\}.*Flux.Zenith.BuildGuide','Result=\{Success\}.*Flux.Expedition.DeadLetter','Result=\{Success\}.*Flux.Aperture.Wayfinder','Result=\{Success\}.*Flux.Tandem.Stages','Result=\{Success\}.*Flux.Aether.GuardMatrices','Result=\{Success\}.*Flux.Aether.Bursts','Result=\{Success\}.*Flux.Aether.Wakecraft','Result=\{Success\}.*Flux.Expedition.SkyTithe','Result=\{Success\}.*Flux.Aether.Guide','Result=\{Success\}.*Flux.Beacon.Ledger','Result=\{Success\}.*Flux.Beacon.Receiver','Result=\{Success\}.*Flux.Arena.Signal','Result=\{Success\}.*Flux.Rivet.SpellLoom','Result=\{Success\}.*Flux.Rivet.ReceiverMotion','Result=\{Success\}.*Flux.Arena.Estuary','Result=\{Success\}.*Flux.Estuary.Garden','Result=\{Success\}.*Flux.Estuary.Ledger','Result=\{Success\}.*Flux.Rehearsal.Practice','Result=\{Success\}.*Flux.Rehearsal.Semaphore','Result=\{Success\}.*Flux.Palimpsest.Patterns','Result=\{Success\}.*Flux.Opaline.Departures','Result=\{Success\}.*Flux.Opaline.Orchestra','Result=\{Success\}.*Flux.Opaline.Playbill','Result=\{Success\}.*Flux.Arena.Theatre','Result=\{Success\}.*Flux.Filigree.Sets','Result=\{Success\}.*Flux.Filigree.SightFocus','Result=\{Success\}.*Flux.Traverse.Tickets','Result=\{Success\}.*Flux.Passages.Custodians','Result=\{Success\}.*Flux.Arena.Passage','Result=\{Success\}.*Flux.Redoubt.Cadence','Result=\{Success\}.*Flux.Redoubt.Treasury','Result=\{Success\}.*Flux.Redoubt.Machines','Result=\{Success\}.*Flux.Arena.Watch','Result=\{Success\}.*Flux.Prism.TriggerCredit','Result=\{Success\}.*Flux.Prism.Crossstitch','Result=\{Success\}.*Flux.Witness.Optics','Result=\{Success\}.*Flux.Compass.Departures','Result=\{Success\}.*Flux.Confluence.Banking','Result=\{Success\}.*Flux.Windstep.AirControl','Result=\{Success\}.*Flux.Arena.ArrivalsAndLeaps','Result=\{Success\}.*Flux.Arena.Blindside','Result=\{Success\}.*Flux.Pursuit.Contact','Result=\{Success\}.*Flux.Arena.Zephyr','Result=\{Success\}.*Flux.Zephyr.Receipts','Result=\{Success\}.*Flux.Lighthouse.JourneySwitch','Result=\{Success\}.*Flux.Expedition.Encore.GuardAndSpend','Result=\{Success\}.*Flux.Parallax.Passing')
Invoke-FluxCheck "InsideCheck" '-FluxTrial -FluxInteriors -RenderOffscreen -UseFixedTimeStep -FPS=60' @('InsideTest complete PASS views=24 rooms=25 props=117')
Invoke-FluxCheck "ParallaxCheck" '-FluxTrial -FluxEncore -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Encore complete PASS views=5')
Invoke-FluxCheck "SkylineCheck" '-FluxTrial -FluxSkyline -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Skyline complete PASS classic=0 views=11')
Invoke-FluxCheck "SkylineOldCheck" '-FluxTrial -FluxSkyline -RenderOffscreen -ClassicSkyline -UseFixedTimeStep -FPS=60' @('Skyline complete PASS classic=1 views=11')
Invoke-FluxCheck "StrataCheck" '-FluxTrial -FluxStrata -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Strata complete PASS rooms=4 checks=[0-9]+ views=0 climates=15 classic=0')
Invoke-FluxCheck "StrataOldCheck" '-FluxTrial -FluxStrata -RenderOffscreen -ClassicStrato -UseFixedTimeStep -FPS=60' @('Strata complete PASS rooms=4 checks=[0-9]+ views=0 climates=15 classic=1')
Invoke-FluxCheck "WelcomeCheck" '-FluxTrial -FluxWelcome -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Welcome complete PASS views=11')
Invoke-FluxCheck "ZephyrCheck" '-FluxTrial -FluxZephyrViews -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Zephyr complete PASS maps=12 ramps=[0-9]+ pads=[0-9]+ flights=13 second=1 sections=[0-9]+ views=13')
Invoke-FluxCheck "GyresCheck" '-FluxTrial -FluxGyres -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gyres complete PASS cases=12 checks=[0-9]+ shots=0')
Invoke-FluxCheck "ImpactCueCheck" '-FluxTrial -FluxImpactCue -FluxSiege -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ImpactCue complete PASS bolt=1 turn=1 shield=1 protected=2 defeat=1 redeploy=1 views=4','CombatGauge PASS ammo=low reload=X barrier=1 critical=1 refill=1')
Invoke-FluxCheck "VantageCheck" '-FluxTrial -FluxBlindside -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Blindside complete PASS checks=[0-9]+ views=0')
Invoke-FluxCheck "PursuitCheck" '-FluxTrial -FluxPursuit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Pursuit complete PASS classic=0 views=8 checks=[0-9]+ tiers=[0-9]+')
Invoke-FluxCheck "PursuitOldCheck" '-FluxTrial -FluxPursuit -RenderOffscreen -ClassicPursuit -UseFixedTimeStep -FPS=60' @('Pursuit complete PASS classic=1 views=8 checks=[0-9]+ tiers=[0-9]+')
Invoke-FluxCheck "WindstepCheck" '-FluxTrial -FluxWindstep -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Windstep complete PASS cycles=5 checks=[0-9]+ views=0 plain=0 quiet=0')
Invoke-FluxCheck "WindstepQuietCheck" '-FluxTrial -FluxWindstep -RenderOffscreen -ClassicAirware -UseFixedTimeStep -FPS=60' @('Windstep complete PASS cycles=5 checks=[0-9]+ views=0 plain=0 quiet=1')
Invoke-FluxCheck "WindstepPlainCheck" '-FluxTrial -FluxWindstep -RenderOffscreen -ClassicWindstep -UseFixedTimeStep -FPS=60' @('Windstep complete PASS cycles=5 checks=[0-9]+ views=0 plain=1 quiet=0')
Invoke-FluxCheck "ConfluenceCheck" '-FluxTrial -FluxConfluence -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Confluence complete PASS tests=[0-9]+ views=0')
Invoke-FluxCheck "CompassCheck" '-FluxTrial -FluxCompass -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Compass complete PASS tests=[0-9]+ views=0')
Invoke-FluxCheck "PrismCheck" '-FluxTrial -FluxStitch -RenderOffscreen -UseFixedTimeStep -FPS=60' @('StitchTrial complete PASS checks=[0-9]+ shots=0')
Invoke-FluxCheck "WitnessCheck" '-FluxTrial -FluxWitness -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Witness complete PASS views=21 checks=[0-9]+')
Invoke-FluxCheck "WitnessOldCheck" '-FluxTrial -FluxWitness -RenderOffscreen -ClassicWitness -UseFixedTimeStep -FPS=60' @('Witness complete PASS views=21 checks=[0-9]+')
Invoke-FluxCheck "RedoubtCheck" '-FluxTrial -FluxRedoubtPlay -RenderOffscreen -Watch=0 -UseFixedTimeStep -FPS=60' @('RedoubtPlay complete PASS site=0 commander=6 checks=[0-9]+ views=0')
Invoke-FluxCheck "Redoubt1Check" '-FluxTrial -FluxRedoubtPlay -RenderOffscreen -Watch=1 -UseFixedTimeStep -FPS=60' @('RedoubtPlay complete PASS site=1 commander=12 checks=[0-9]+ views=0')
Invoke-FluxCheck "Redoubt2Check" '-FluxTrial -FluxRedoubtPlay -RenderOffscreen -Watch=2 -UseFixedTimeStep -FPS=60' @('RedoubtPlay complete PASS site=2 commander=18 checks=[0-9]+ views=0')
Invoke-FluxCheck "Watch0Check" '-FluxTrial -FluxWatchViews -RenderOffscreen -Watch=0 -UseFixedTimeStep -FPS=60' @('WatchViews complete PASS cut=0 views=9 checks=[0-9]+ jumps=2 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Watch1Check" '-FluxTrial -FluxWatchViews -RenderOffscreen -Watch=1 -UseFixedTimeStep -FPS=60' @('WatchViews complete PASS cut=1 views=9 checks=[0-9]+ jumps=2 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Watch2Check" '-FluxTrial -FluxWatchViews -RenderOffscreen -Watch=2 -UseFixedTimeStep -FPS=60' @('WatchViews complete PASS cut=2 views=9 checks=[0-9]+ jumps=2 floors=2 chase=1 restore=1')
Invoke-FluxCheck "RedoubtArtCheck" '-FluxTrial -FluxRedoubtArt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('RedoubtArt complete PASS views=16 checks=[0-9]+')
Invoke-FluxCheck "TraverseCheck" '-FluxTrial -FluxPassagePlay -RenderOffscreen -PassagePick=0 -UseFixedTimeStep -FPS=60' @('PassagePlay complete PASS area=0 shots=0 phases=3 relays=1 guards=13 cuts=2 checks=[0-9]+')
Invoke-FluxCheck "Traverse1Check" '-FluxTrial -FluxPassagePlay -RenderOffscreen -PassagePick=1 -UseFixedTimeStep -FPS=60' @('PassagePlay complete PASS area=1 shots=0 phases=3 relays=3 guards=13 cuts=2 checks=[0-9]+')
Invoke-FluxCheck "Traverse2Check" '-FluxTrial -FluxPassagePlay -RenderOffscreen -PassagePick=2 -UseFixedTimeStep -FPS=60' @('PassagePlay complete PASS area=2 shots=0 phases=3 relays=1 guards=13 cuts=2 checks=[0-9]+')
Invoke-FluxCheck "Passage0Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=0 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=0 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Passage1Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=1 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=1 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Passage2Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=2 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=2 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Passage3Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=3 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=3 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Passage4Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=4 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=4 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Passage5Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=5 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=5 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Passage6Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=6 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=6 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Passage7Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=7 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=7 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "Passage8Check" '-FluxTrial -FluxPassageViews -RenderOffscreen -Passage=8 -UseFixedTimeStep -FPS=60' @('PassageViews complete PASS cut=8 views=9 checks=[0-9]+ gate=1 floors=2 chase=1 restore=1')
Invoke-FluxCheck "MetalPassageCheck" '-FluxTrial -FluxPassageMetal -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PassageMetal complete PASS classic=0 checks=[0-9]+ views=5')
Invoke-FluxCheck "MetalBasicCheck" '-FluxTrial -FluxPassageMetal -RenderOffscreen -ClassicPassageMetal -UseFixedTimeStep -FPS=60' @('PassageMetal complete PASS classic=1 checks=[0-9]+ views=5')
Invoke-FluxCheck "FiligreeCheck" '-FluxTrial -FluxFiligree -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FiligreeTrial complete PASS checks=[0-9]+ shots=0 locks=')
Invoke-FluxCheck "FocusHUDCheck" '-FluxTrial -FluxFocusHUD -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FocusHUD complete PASS')
Invoke-FluxCheck "OpalineCheck" '-FluxTrial -FluxOperaPlay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('OperaPlay complete PASS guards=[0-9]+ gates=3 chimes=3 phases=3 cuts=[1-9][0-9]* shots=0')
Invoke-FluxCheck "Theatre0Check" '-FluxTrial -FluxTheatreViews -Theatre=0 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('TheatreViews complete PASS variant=0 views=16 checks=[0-9]+ gates=3 floors=3 chase=1 restore=1')
Invoke-FluxCheck "Theatre1Check" '-FluxTrial -FluxTheatreViews -Theatre=1 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('TheatreViews complete PASS variant=1 views=16 checks=[0-9]+ gates=3 floors=3 chase=1 restore=1')
Invoke-FluxCheck "Theatre2Check" '-FluxTrial -FluxTheatreViews -Theatre=2 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('TheatreViews complete PASS variant=2 views=16 checks=[0-9]+ gates=3 floors=3 chase=1 restore=1')
Invoke-FluxCheck "DeparturesCheck" '-FluxTrial -FluxDepartures -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Departures complete PASS tests=[0-9]+ views=0')
Invoke-FluxCheck "PalimpsestCheck" '-FluxTrial -FluxPatterns -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PatternsTrial complete PASS checks=[0-9]+ views=0')
Invoke-FluxCheck "RehearsalCheck" '-FluxTrial -FluxRehearsal -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Rehearsal complete PASS checks=49 views=0')
Invoke-FluxCheck "RehearsalPlainCheck" '-FluxTrial -FluxRehearsal -RenderOffscreen -ClassicSemaphore -UseFixedTimeStep -FPS=60' @('Rehearsal complete PASS checks=49 views=0')
Invoke-FluxCheck "EstuaryCheck" '-FluxTrial -FluxEstuaryPlay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('EstuaryPlay complete PASS guards=21 guardians=3 coils=3')
Invoke-FluxCheck "BasinRouteCheck" '-FluxTrial -FluxBasinViews -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BasinViews complete PASS views=19 .*ramps=11 controller=4 chase=1')
Invoke-FluxCheck "RivetCheck" '-FluxTrial -FluxLoom -RenderOffscreen -UseFixedTimeStep -FPS=60' @('LoomTrial complete PASS')
Invoke-FluxCheck "CaptainCheck" '-FluxTrial -FluxCaptains -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Captains complete PASS issued=3 signals=4 breaks=6 defeats=3 parts=3 armor=3 counters=6')
Invoke-FluxCheck "ShoulderCheck" '-FluxTrial -FluxRivetArt -FluxShoulder -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Shoulder complete PASS checks=[1-9]\d* families=168 live=168 sights=18 reloads=23 wheels=19 contacts=[1-9]\d* cases=[1-9]\d* peak=[1-9]\d* views=46')
Invoke-FluxCheck "RivetActionCheck" '-FluxTrial -FluxRivetArt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('RivetArt complete PASS .*families=168 .*frames=20 classic=0')
Invoke-FluxCheck "RivetOldCheck" '-FluxTrial -FluxRivetArt -RenderOffscreen -ClassicAction -UseFixedTimeStep -FPS=60' @('RivetArt complete PASS .*families=168 .*frames=20 classic=1')
Invoke-FluxCheck "MachinedCheck" '-FluxTrial -FluxMachinedArt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('MachinedArt complete PASS classic=0 photos=19')
Invoke-FluxCheck "MachinedOldCheck" '-FluxTrial -FluxMachinedArt -RenderOffscreen -ClassicMachined -UseFixedTimeStep -FPS=60' @('MachinedArt complete PASS classic=1 photos=19')
Invoke-FluxCheck "BeaconCheck" '-FluxTrial -FluxBeaconGame -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BeaconGame complete PASS triggers=11 notes=9 bells=4 phases=3')
Invoke-FluxCheck "SignalViewsCheck" '-FluxTrial -FluxSignalViews -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SignalViews complete PASS views=13 .*ramps=5 controller=2 chase=1')
Invoke-FluxCheck "BeaconArtCheck" '-FluxTrial -FluxBeaconArt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BeaconArt complete PASS .*views=15')
Invoke-FluxCheck "BeaconIronCheck" '-FluxTrial -FluxBeaconArt -RenderOffscreen -ClassicSights -UseFixedTimeStep -FPS=60' @('BeaconArt complete PASS .*views=15')
Invoke-FluxCheck "AetherCheck" '-FluxTrial -FluxAetherGuard -RenderOffscreen -UseFixedTimeStep -FPS=60' @('AetherGuard complete PASS views=21')
Invoke-FluxCheck "AetherOldCheck" '-FluxTrial -FluxAetherGuard -RenderOffscreen -ClassicLieutenants -UseFixedTimeStep -FPS=60' @('AetherGuard complete PASS views=21')
Invoke-FluxCheck "SkyTitheCheck" '-FluxTrial -FluxTithe -RenderOffscreen -UseFixedTimeStep -FPS=60' @('TitheTrial complete PASS')
Invoke-FluxCheck "WakeCheck" '-FluxTrial -FluxWake -RenderOffscreen -UseFixedTimeStep -FPS=60' @('WakeTrial complete PASS')
Invoke-FluxCheck "FieldNotesCheck" '-FluxTrial -FluxFieldNotes -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FieldNotes complete PASS')
Invoke-FluxCheck "PilgrimageCheck" '-FluxTrial -FluxPilgrimage -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Pilgrimage complete PASS .*wardenWave=4')
Invoke-FluxCheck "PadKeepCheck" '-FluxTrial -FluxPilgrimage -FluxPadOnlyKeep -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Pilgrimage pad PASS buttons=[0-9]+ axes=[0-9]+ castMask=3','Pilgrimage complete PASS .*wardenWave=4')
Invoke-FluxCheck "MotesCheck" '-FluxTrial -FluxMotes -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Motes complete PASS classic=0 views=10 loaded=20')
Invoke-FluxCheck "MotesClassicCheck" '-FluxTrial -FluxMotes -RenderOffscreen -ClassicMotes -UseFixedTimeStep -FPS=60' @('Motes complete PASS classic=1 views=10 loaded=0')
Invoke-FluxCheck "TandemCheck" '-FluxTrial -FluxTandem -RenderOffscreen -TandemZone=0 -UseFixedTimeStep -FPS=60' @('TandemTrial complete PASS zone=0 classic=0')
Invoke-FluxCheck "TandemRef0Check" '-FluxTrial -FluxTandem -RenderOffscreen -TandemZone=0 -ClassicCourt -UseFixedTimeStep -FPS=60' @('TandemTrial complete PASS zone=0 classic=1')
Invoke-FluxCheck "Tandem1Check" '-FluxTrial -FluxTandem -RenderOffscreen -TandemZone=1 -UseFixedTimeStep -FPS=60' @('TandemTrial complete PASS zone=1 classic=0')
Invoke-FluxCheck "TandemRef1Check" '-FluxTrial -FluxTandem -RenderOffscreen -TandemZone=1 -ClassicCourt -UseFixedTimeStep -FPS=60' @('TandemTrial complete PASS zone=1 classic=1')
Invoke-FluxCheck "Tandem2Check" '-FluxTrial -FluxTandem -RenderOffscreen -TandemZone=2 -UseFixedTimeStep -FPS=60' @('TandemTrial complete PASS zone=2 classic=0')
Invoke-FluxCheck "TandemRef2Check" '-FluxTrial -FluxTandem -RenderOffscreen -TandemZone=2 -ClassicCourt -UseFixedTimeStep -FPS=60' @('TandemTrial complete PASS zone=2 classic=1')
Invoke-FluxCheck "TandemMarkCheck" '-FluxTrial -FluxTandemMark -RenderOffscreen -UseFixedTimeStep -FPS=60' @('TandemMark complete PASS')
Invoke-FluxCheck "ApertureCheck" '-FluxTrial -FluxWayfinder -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Wayfinder complete PASS')
Invoke-FluxCheck "SanctumCheck" '-FluxTrial -FluxVaultWorld -RenderOffscreen -FluxSanctumViews -UseFixedTimeStep -FPS=60' @('VaultWorld complete PASS maps=9 views=21.*controller=3')
Invoke-FluxCheck "SanctumRefCheck" '-FluxTrial -FluxVaultWorld -RenderOffscreen -FluxSanctumViews -ClassicSanctums -UseFixedTimeStep -FPS=60' @('VaultWorld complete PASS maps=9 views=21.*controller=3')
Invoke-FluxCheck "Optical11Check" '-FluxTrial -FluxLightTrial -RenderOffscreen -FluxAperture -FluxGrade=1 -FluxEdges=1 -UseFixedTimeStep -FPS=60' @('FluxLight complete PASS mask=7 shots=10')
Invoke-FluxCheck "AutoScaleCheck" '-FluxTrial -FluxLightTrial -RenderOffscreen -FluxAperture -FluxGrade=2 -FluxAutoScale=60 -UseFixedTimeStep -FPS=60' @('AutoScale PASS target=60','FluxLight complete PASS mask=7 shots=10')
Invoke-FluxCheck "Optical33Check" '-FluxTrial -FluxLightTrial -RenderOffscreen -FluxAperture -FluxGrade=3 -FluxEdges=3 -UseFixedTimeStep -FPS=60' @('FluxLight complete PASS mask=7 shots=10')
Invoke-FluxCheck "ZenithCheck" '-FluxTrial -FluxZenith -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Zenith complete PASS')
Invoke-FluxCheck "VigilCheck" '-FluxTrial -FluxVigil -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Vigil complete PASS .*roles=7')
Invoke-FluxCheck "BuildGuideCheck" '-FluxTrial -FluxBuildGuide -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BuildGuide complete PASS')
Invoke-FluxCheck "RescueCheck" '-FluxTrial -FluxRescue -RenderOffscreen -UseFixedTimeStep -FPS=60' @('RescueTrial complete PASS')
Invoke-FluxCheck "AuroraCheck" '-FluxTrial -FluxDungeonReplay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('DungeonReplay complete PASS clears=4 chambers=12')
Invoke-FluxCheck "VaultWorldCheck" '-FluxTrial -FluxVaultWorld -RenderOffscreen -UseFixedTimeStep -FPS=60' @('VaultWorld complete PASS maps=9 views=21.*controller=3')
Invoke-FluxCheck "AuroraArmsCheck" '-FluxTrial -FluxAuroraArms -RenderOffscreen -UseFixedTimeStep -FPS=60' @('AuroraArms complete PASS')
Invoke-FluxCheck "AuroraArtCheck" '-FluxTrial -FluxAuroraArt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('AuroraArt complete PASS .*classic=0')
Invoke-FluxCheck "AuroraIronsCheck" '-FluxTrial -FluxAuroraArt -RenderOffscreen -ClassicSights -UseFixedTimeStep -FPS=60' @('AuroraArt complete PASS .*classic=1')
Invoke-FluxCheck "BreezeCheck" '-FluxTrial -FluxBreezeTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BreezeTrial complete PASS mode=2 views=8')
Invoke-FluxCheck "BreezeLowCheck" '-FluxTrial -FluxBreezeTrial -RenderOffscreen -FluxWeather=1 -UseFixedTimeStep -FPS=60' @('BreezeTrial complete PASS mode=1 views=8')
Invoke-FluxCheck "BreezeOriginalCheck" '-FluxTrial -FluxBreezeTrial -RenderOffscreen -ClassicBreeze -UseFixedTimeStep -FPS=60' @('BreezeTrial complete PASS mode=0 views=8')
Invoke-FluxCheck "SummitCheck" '-FluxTrial -FluxSummitDuel -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SummitDuel complete PASS zones=3 views=24')
Invoke-FluxCheck "SummitKitCheck" '-FluxTrial -FluxSummitKit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SummitKit complete PASS')
Invoke-FluxCheck "SummitWorldCheck" '-FluxTrial -FluxSummitWorld -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SummitWorld complete PASS maps=6 views=12.*controller=3')
Invoke-FluxCheck "SummitBasicCheck" '-FluxTrial -FluxSummitDuel -RenderOffscreen -BasicRailArt -UseFixedTimeStep -FPS=60' @('SummitDuel complete PASS zones=3 views=24')
Invoke-FluxCheck "CaravanCheck" '-FluxTrial -FluxCaravan -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Caravan PASS scenes=7 checks=[1-9]\d* views=12 credits=3 writes=0 natural=[1-9]\d* rejected=[1-9]')
Invoke-FluxCheck "CaravanArtCheck" '-FluxTrial -FluxCaravanArt -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('CaravanVisual complete PASS views=18 checks=[1-9]')
Invoke-FluxCheck "ArsenalCheck" '-FluxTrial -FluxArsenal -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Arsenal complete PASS checks=[1-9]\d* views=9')
Invoke-FluxCheck "HuntGuideCheck" '-FluxTrial -FluxHuntGuide -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('HuntGuide complete PASS checks=[1-9]\d* views=6 profiles=1')
Invoke-FluxCheck "PairingsCheck" '-FluxTrial -FluxPairings -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Pairings complete PASS tests=[1-9]\d* views=6')
Invoke-FluxCheck "SpellhandCheck" '-FluxTrial -FluxSpellhand -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxSpellhand complete PASS classic=0 .*views=15')
Invoke-FluxCheck "OldSpellhandCheck" '-FluxTrial -FluxSpellhand -ClassicSpellhand -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxSpellhand complete PASS classic=1 .*views=15')
Invoke-FluxCheck "PassageProofCheck" '-FluxTrial -FluxPassageProof -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PassageProof PASS seed=758 .*guards=9 notes=9 verses=3 .*frameId=415 wave=5')
Invoke-FluxCheck "PetEscortCheck" '-FluxTrial -FluxPetEscort -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('PetEscort complete PASS checks=[1-9]\d* views=18 species=5 strikes=5 far=5 walk=5 slope=[1-9]\d*/[1-9]\d*/[1-9]\d* tickUs=[\d.]+ peakQueries=\d+ saves=0')
Invoke-FluxCheck "RoostCheck" '-FluxTrial -FluxRoost -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Roost complete PASS views=18 rigs=6 checks=[1-9]\d* poseUs=')
Invoke-FluxCheck "PetMenuCheck" '-FluxTrial -FluxPetMenu -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('PetMenu complete PASS checks=[1-9]\d* views=9 pets=5 saves=0')
Invoke-FluxCheck "BossPactCheck" '-FluxTrial -FluxBossPact -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('BossPact complete PASS checks=[1-9]\d* views=16 sectors=4 zones=\d+ peak=[1-5] damage=1 evades=2 breaks=3 payouts=4 saves=0')
Invoke-FluxCheck "BrandsCheck" '-FluxTrial -FluxBrands -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Brands complete PASS checks=\d+ views=7 brands=2 volleys=2 occluded=1 swaps=2 saves=0')
Invoke-FluxCheck "ThunderRunCheck" '-FluxTrial -FluxThunderRun -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('ThunderRun PASS checks=\d+ scenes=5 views=8 claims=3 modes=3 retry=1 reset=1 writes=0')
Invoke-FluxCheck "FurnacebackCheck" '-FluxTrial -FluxFurnaceback -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Furnaceback PASS views=12 checks=\d+')
Invoke-FluxCheck "RayvoltCheck" '-FluxTrial -FluxRayvolt -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Rayvolt PASS views=18 checks=\d+')
Invoke-FluxCheck "WeatherlineCheck" '-FluxTrial -FluxWeatherline -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Weatherline PASS checks=\d+ visits=4 views=11')
Invoke-FluxCheck "BrandCharmCheck" '-FluxTrial -FluxBrandCharm -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('BrandCharm complete PASS families=168 checks=[0-9]+ views=6 saves=0')
Invoke-FluxCheck "IntaglioCheck" '-FluxTrial -FluxIntaglio -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Intaglio complete PASS checks=[0-9]+ views=5 receivers=62 peak=4 simple=0 saves=0')
Invoke-FluxCheck "SimpleDropsCheck" '-FluxTrial -FluxIntaglio -SimpleDrops -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Intaglio complete PASS checks=[0-9]+ views=5 receivers=62 peak=0 simple=1 saves=0')
Invoke-FluxCheck "StormfrontCheck" '-FluxTrial -FluxStormfront -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Stormfront PASS fights=2 checks=[0-9]+ views=8 writes=0')
Invoke-FluxCheck "ArmoryMouseCheck" '-FluxTrial -FluxArmoryMouse -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('ArmoryMouse complete PASS checks=[0-9]+ views=6 clicks=[0-9]+ saves=0')
Invoke-FluxCheck "AtlasCheck" '-FluxTrial -FluxAtlas -FluxAtlasSurface -FluxAtlasRidge -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Atlas complete PASS classic=0 weather=2 views=14')
Invoke-FluxCheck "BreakawayCheck" '-FluxTrial -FluxBreakaway -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots -PackAudit' @('Breakaway PASS classic=0 cases=3 checks=\d+ views=6 writes=0')
Invoke-FluxCheck "DraftCheck" '-FluxTrial -FluxDraft -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Draft PASS classic=0 weather=2 stages=3 views=9 fixtures=[0-9]+ checks=[0-9]+ saves=0')
Invoke-FluxCheck "AirworksCheck" '-FluxTrial -FluxAirworks -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Airworks PASS frames=9 classic=0')
Invoke-FluxCheck "AfterstormGunsCheck" '-FluxTrial -FluxAfterstormGuns -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('AfterstormGuns complete PASS views=24 assertions=[0-9]+ classic=0')
Invoke-FluxCheck "ArmorShopCheck" '-FluxTrial -FluxArmorShop -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ArmorShop complete PASS','pilots=60 models=320 sets=20')
Invoke-FluxCheck "ArmorerCheck" '-FluxTrial -FluxArmorer -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Armorer complete PASS checks=[0-9]+ views=15 clicks=[0-9]+ saves=0')
Invoke-FluxCheck "ConvergenceCheck" '-FluxTrial -FluxConvergence -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Convergence PASS fights=3 paid=2 replay=1 abort=1')
Invoke-FluxCheck "ReserveCheck" '-FluxTrial -FluxReserve -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Reserve complete PASS checks=[0-9]+ views=6')
Invoke-FluxCheck "LongExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots' @('Traverse complete PASS districts=8 layouts=8 .* keeps=2 .*saves=0')
Invoke-FluxCheck "TockExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -TraverseCount=16 -TraversePairs -TraversePartner=5 -TraverseOperator=21 -TraverseSetback=2 -TraverseReverse -TraverseInvert' @('Traverse rest wave=2 kills=[1-9]','Traverse defeat wave=2 ','Traverse start wave=2 .*attempt=2 ','Traverse paired wave=','Traverse complete PASS districts=16 layouts=16 .* keeps=4 .*saves=0 invert=1 .*paired=1 .*partner=5 operator=21 setback=2 reverse=1')
Invoke-FluxCheck "NoriExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -TraverseCount=12 -TraversePairs -TraversePartner=3 -TraverseOperator=19 -TraverseSetback=3 -TraverseInvert' @('Traverse rest wave=3 kills=[1-9]','Traverse defeat wave=3 ','Traverse start wave=3 .*attempt=2 ','Traverse paired wave=','Traverse complete PASS districts=12 layouts=12 .* keeps=3 .*saves=0 invert=1 .*paired=1 .*partner=3 operator=19 setback=3 reverse=0')
Invoke-FluxCheck "CirrusExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -TraverseCount=12 -TraversePairs -TraversePartner=4 -TraverseOperator=20 -TraverseSetback=5 -TraverseReverse' @('Traverse rest wave=5 kills=[1-9]','Traverse defeat wave=5 ','Traverse start wave=5 .*attempt=2 ','Traverse paired wave=','Traverse complete PASS districts=12 layouts=12 .* keeps=3 .*saves=0 invert=0 .*paired=1 .*partner=4 operator=20 setback=5 reverse=1')
Invoke-FluxCheck "GasketExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -TraverseCount=12 -TraversePairs -TraversePartner=2 -TraverseOperator=18 -TraverseSetback=6' @('Traverse rest wave=6 kills=[1-9]','Traverse defeat wave=6 ','Traverse start wave=6 .*attempt=2 ','Traverse paired wave=','Traverse complete PASS districts=12 layouts=12 .* keeps=3 .*saves=0 invert=0 .*paired=1 .*partner=2 operator=18 setback=6 reverse=0')
Invoke-FluxCheck "TrailheadCheck" '-FluxTrial -FluxTrailhead -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Trailhead complete PASS checks=40 views=7')
Invoke-FluxCheck "PetPairCheck" '-FluxTrial -FluxPetPair -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('PetPair complete PASS checks=[0-9]+ views=23 pets=20 abilities=60 saves=0')
Invoke-FluxCheck "CrestCheck" '-FluxTrial -FluxCrest -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Crest complete PASS checks=[1-9][0-9]+ views=4 writes=0')
Invoke-FluxCheck "TalentCheck" '-FluxTrial -FluxTalent -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Talent complete PASS checks=[0-9]+ views=14 trees=6 jumps=12 saves=0')
Invoke-FluxCheck "SunprintCheck" '-FluxTrial -FluxSunprint -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Sunprint complete PASS checks=[0-9]+ views=10')
Invoke-FluxCheck "CourtCheck" '-FluxTrial -FluxCourt -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Court PASS rooms=[0-9]+ checks=[0-9]+ appearances=[0-9]+ kinds=[0-9a-f]+ masks=4 views=17 writes=0')
Invoke-FluxCheck "CartoucheCheck" '-FluxTrial -FluxCartouche -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Cartouche complete PASS scenes=16 views=8 peak=[0-9]+')
Invoke-FluxCheck "PrizewindCheck" '-FluxTrial -FluxPrizewind -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Prizewind complete PASS keep=3 views=12 checks=')
Invoke-FluxCheck "SpillwayCheck" '-FluxTrial -FluxSpillway -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Spillway PASS classic=0 checks=[0-9]+ perfect=1 silver=1 views=8 writes=0')
Invoke-FluxCheck "IlluminatorCheck" '-FluxTrial -FluxIlluminator -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('FluxIlluminator PASS old=0 checks=[0-9]+ views=9')
Invoke-FluxCheck "SunforgeCheck" '-FluxTrial -FluxSunforge -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Sunforge complete PASS checks=\d+ views=6 peak=480 dropped=\d+ frames=\d+')
Invoke-FluxCheck "AirGateCheck" '-FluxTrial -FluxAirGate -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('AirGate complete PASS checks=\d+ views=3 buttons=3 retry=1 pet=40 prizes=1 writes=1')
Invoke-FluxCheck "MoonsailCheck" '-FluxTrial -FluxMoonsail -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Moonsail PASS checks=\d+ boss=\d+ losses=1 payloads=\d+ phases=7 shots=\d+ moved=[\d.]+ breaks=\d+ fight=[\d.]+ paid=8 writes=2')
Invoke-FluxCheck "MoonsailVisualCheck" '-FluxTrial -FluxMoonsailVisual -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('MoonsailVisual complete PASS views=13 checks=\d+')
Invoke-FluxCheck "ObservatoryCheck" '-FluxTrial -FluxObservatory -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Observatory complete PASS quiet=0 parts=\d+ sections=\d+ triangles=\d+ cues=4 views=8 checks=\d+')
Invoke-FluxCheck "ObservatoryQuietCheck" '-FluxTrial -FluxObservatory -FluxSkylineQuiet -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Observatory complete PASS quiet=1 parts=\d+ sections=\d+ triangles=\d+ cues=4 views=8 checks=\d+')
Invoke-FluxCheck "PetMatchCheck" '-FluxTrial -FluxPetMatch -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('PetMatch complete PASS checks=[1-9]\d* views=6 species=5 contact=7 cover=1 handoff=1')
Invoke-FluxCheck "FireflyCheck" '-FluxTrial -FluxFirefly -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Firefly complete PASS checks=[1-9]\d* views=9')
Invoke-FluxCheck "FurnaceCheck" '-FluxTrial -FluxFurnace -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Furnace complete PASS')
Invoke-FluxCheck "GlasshouseCheck" '-FluxTrial -FluxGlasshouse -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Glasshouse complete PASS maps=12.*tax=1 escape=1')
Invoke-FluxCheck "GardenCheck" '-FluxTrial -FluxGarden -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Garden complete PASS')
Invoke-FluxCheck "OutriderCheck" '-FluxTrial -FluxJourney -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Journey complete PASS modes=5 views=15')
Invoke-FluxCheck "SkyRangeCheck" '-FluxTrial -FluxSkyRange -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SkyRange complete PASS','SkyRange motion PASS jumps=5 landed=5 targets=3 repeat=1 outOfOrder=1 direct=5 score=4/4 elapsed=10.0 reset=1 cleanup=1 profile=unchanged views=0','SkyRange clock PASS','SkyRange chord PASS light=0.30 desk=1 deep=0.75 bench=1 score=unchanged')
Invoke-FluxCheck "Skystep0Check" '-FluxTrial -FluxSkystep -SkyRoute=0 -FluxSkystepView -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Skystep complete PASS mode=0 flights=3 pads=[1-9]\d* jumps=[1-9]\d* docks=\d+ claims=7 persisted=7 cleanup=3 checks=[1-9]\d* views=0')
Invoke-FluxCheck "Skystep1Check" '-FluxTrial -FluxSkystep -SkyRoute=1 -RenderOffscreen -UseFixedTimeStep -FPS=30' @('Skystep complete PASS mode=1 flights=3 pads=[1-9]\d* jumps=[1-9]\d* docks=\d+ claims=7 persisted=7 cleanup=3 checks=[1-9]\d* views=0')
Invoke-FluxCheck "Skystep2Check" '-FluxTrial -FluxSkystep -SkyRoute=2 -RenderOffscreen -UseFixedTimeStep -FPS=90' @('Skystep complete PASS mode=2 flights=3 pads=[1-9]\d* jumps=[1-9]\d* docks=\d+ claims=7 persisted=7 cleanup=3 checks=[1-9]\d* views=0')
Invoke-FluxCheck "GunLegacyCheck" '-FluxTrial -FluxGunLegacy -RenderOffscreen -UseFixedTimeStep -FPS=60' @('GunLegacy complete PASS controls=11 forms=12 schools=8 denied=3 range=2 checks=[1-9]\d* views=0')
Invoke-FluxCheck "MantlesCheck" '-FluxTrial -FluxMantles -RenderOffscreen -UseFixedTimeStep -FPS=30' @('VictoryMantles complete PASS sets=5 actions=10 views=9 checks=[1-9]\d*')
Invoke-FluxCheck "SaltVowCheck" '-FluxTrial -FluxSaltVow -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SaltVow complete PASS seats=8 captains=8 locks=8 counters=32 contacts=8 dodges=8 small=8 blocked=8 dry=8 reports=8 views=20')
Invoke-FluxCheck "FieldcraftCheck" '-FluxTrial -FluxFieldcraft -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Fieldcraft complete PASS groups=3 choices=30 hits=6 safety=5 range=2 controls=7 checks=[1-9]\d* views=14 writes=0')
Invoke-FluxCheck "LootLensCheck" '-FluxTrial -FluxLootLens -RenderOffscreen -UseFixedTimeStep -FPS=60' @('LootPriorities complete PASS paid=2 quiet=1 controls=9 views=9 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "SpellVersesCheck" '-FluxTrial -FluxSpellVerses -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SpellVerses complete PASS controls=13 forms=16 denied=7 range=2 extra=3 checks=[1-9]\d* views=0')
Invoke-FluxCheck "RuneArmsCheck" '-FluxTrial -FluxRuneArms -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Runearms complete PASS modes=8 casts=15 pulses=7 blocks=3 lamps=1 drag=1 retire=14 views=0 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "TrainingMapCheck" '-FluxTrial -FluxTrainingMap -RenderOffscreen -UseFixedTimeStep -FPS=60' @('TrainingMap complete PASS checks=[1-9]\d* views=8 visits=29 writes=0')
Invoke-FluxCheck "CrownfallCheck" '-FluxTrial -FluxCrownfall -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Crownfall complete PASS routes=6 hunts=12 coasts=6 gates=12 warnings=12 crits=18 interrupts=6 dodges=6 payouts=6 quiet=6 retire=6 views=30 saves=0 checks=[1-9]\d*')
Invoke-FluxCheck "TideplateCheck" '-FluxTrial -FluxTideplate -FluxTideSurvey -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Tideplate complete PASS shaded=1 models=171 checks=[1-9]\d* views=9')
Invoke-FluxCheck "TideplateFlatCheck" '-FluxTrial -FluxTideplate -ClassicTideplate -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Tideplate complete PASS shaded=0 models=3 checks=[1-9]\d* views=9')
Invoke-FluxCheck "PartnersCheck" '-FluxTrial -FluxPartners -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Partners complete PASS checks=[1-9]\d* views=5 contacts=8 blocked=7 writes=0')
Invoke-FluxCheck "PartnerViewCheck" '-FluxTrial -FluxPetEscort -FluxPartnerView -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PetEscort complete PASS checks=[1-9]\d* views=18 species=5 strikes=5 far=5 walk=5 slope=[1-9]\d*/[1-9]\d*/[1-9]\d* tickUs=[\d.]+ peakQueries=\d+ saves=0')
Invoke-FluxCheck "ShoreTracksCheck" '-FluxTrial -FluxPetEscort -FluxShoreTracks -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ShoreTracks complete PASS walkers=5 pairs=5 faded=5 photos=5 writes=0 checks=[1-9]\d* boots=[1-9]\d* paws=[1-9]\d* peak=[1-9]\d*')
Invoke-FluxCheck "ShoreEscortCheck" '-FluxTrial -FluxPetEscort -FluxShoreEscort -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PetEscort complete PASS checks=[1-9]\d* views=33 species=10 strikes=10 far=10 walk=10 slope=[1-9]\d*/[1-9]\d*/[1-9]\d* tickUs=[\d.]+ peakQueries=\d+ saves=0')
Invoke-FluxCheck "PartnerStudioCheck" '-FluxTrial -FluxRoost -FluxPartnerStudio -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Roost complete PASS views=45 rigs=15 checks=[1-9]\d* poseUs=')
Invoke-FluxCheck "PartnerStudioBaseCheck" '-FluxTrial -FluxRoost -FluxPartnerStudio -FluxShots -ClassicPartners -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Roost complete PASS views=45 rigs=15 checks=[1-9]\d* poseUs=')
Invoke-FluxCheck "CapeFlightCheck" '-FluxTrial -FluxCapeFlight -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('CapeFlight complete PASS checks=[1-9]\d* capes=12 casts=13 primers=10 ring=319 blocked=1 cloth=[1-9]\d* shaded=1 views=25 saves=0')
Invoke-FluxCheck "CapeFlightFlatCheck" '-FluxTrial -FluxCapeFlight -FluxShots -PlainCapeFlight -RenderOffscreen -UseFixedTimeStep -FPS=60' @('CapeFlight complete PASS checks=[1-9]\d* capes=12 casts=13 primers=10 ring=319 blocked=1 cloth=[1-9]\d* shaded=0 views=25 saves=0')
Invoke-FluxCheck "MechCheck" '-FluxTrial -FluxMech -FluxSiege -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Mech complete PASS binds=5 walls=5 interrupts=5 telegraphs=15 attacks=15 deaths=5 debris=5 hits=[1-9]\d* frames=[1-9]\d* checks=[1-9]\d* views=20 quiet=0')
Invoke-FluxCheck "MechQuietCheck" '-FluxTrial -FluxMech -FluxSiege -FluxShots -FluxQuietContacts -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Mech complete PASS binds=5 walls=5 interrupts=5 telegraphs=15 attacks=15 deaths=5 debris=0 hits=[1-9]\d* frames=[1-9]\d* checks=[1-9]\d* views=20 quiet=1')
Invoke-FluxCheck "RainfrontCheck" '-FluxTrial -FluxRainfront -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Rainfront complete PASS biomes=10 entries=10 reactions=30 blocked=10 old=10 retries=10 motion=40 shaded=1 views=20 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "RainfrontFlatCheck" '-FluxTrial -FluxRainfront -PlainRainfront -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Rainfront complete PASS biomes=10 entries=10 reactions=30 blocked=10 old=10 retries=10 motion=40 shaded=0 views=20 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "WardensCheck" '-FluxTrial -FluxWardens -RenderOffscreen -UseFixedTimeStep -FPS=60' @('WardenBoard complete PASS first=0 duels=72 summits=12 effects=54 retries=72 films=72 views=12 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "PeakFacesCheck" '-FluxTrial -FluxPeakFaces -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PeakFaces complete PASS duels=12 tickets=12 reloads=12 paid=12 medals=9 previews=12 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "HighcourtCheck" '-FluxTrial -FluxHighcourt -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Highcourt complete PASS foes=54 signatures=54 guards=54 impacts=54 counters=54 wins=54 phases=162 panels=54 armor=54 pieces=1231 moving=54 live=9 views=108 folds=54 probes=[1-9]\d* finishes=54 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "Operators48Check" '-FluxTrial -FluxOperators48 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Operators48 complete PASS operators=38 textures=7 surfaces=[1-9]\d* controls=19 casts=114 hits=[1-9]\d* guards=93 walls=38 armed=114 actions=114 pauses=114 views=11 checks=[1-9]\d*')
Invoke-FluxCheck "SequenceViewsCheck" '-FluxTrial -FluxClasses96 -FluxSequenceViews -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('SequenceViews complete PASS views=8 beats=3 writes=0')
Invoke-FluxCheck "Classes96Check" '-FluxTrial -FluxClasses96 -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Classes96 complete PASS checks=[1-9]\d* views=6 roles=97 plans=873 previews=4171 hits=[1-9]\d* blocked=1 writes=0 chains=72')
Invoke-FluxCheck "AllPinsCheck" '-FluxTrial -FluxPathCasts -FluxAllPins -RenderOffscreen -UseFixedTimeStep -FPS=30' @('PathCasts complete PASS casts=2160 natural=2160 main=2160 focus=2160\b.*missed=0')
Invoke-FluxCheck "AtelierCheck" '-FluxTrial -FluxAtelier -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Atelier complete PASS first=67 models=101 shots=[1-9]\d* special=101 reloads=101 issued=[1-9]\d* settled=[1-9]\d* sweeps=[1-9]\d* bounces=[1-9]\d* surfaces=[1-9]\d* checks=[1-9]\d* views=24 shaded=1')
Invoke-FluxCheck "AtelierFlatCheck" '-FluxTrial -FluxAtelier -AtelierGallery -ClassicAtelier -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Atelier complete PASS first=67 models=101 shots=0 special=0 reloads=0 issued=0 settled=0 sweeps=0 bounces=0 surfaces=0 checks=[1-9]\d* views=8 shaded=0')
Invoke-FluxCheck "ArmatureCheck" '-FluxTrial -FluxArmature -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Armature Rasp FANG PASS pet=14 tree=0 scale=0.22','Armature complete PASS start=12 items=216 links=[1-9]\d* forms=36 ordinary=288 walls=18 echoes=18 contacts=18 passes=[1-9]\d* blocks=1 layouts=7 checks=[1-9]\d* views=0 shaded=1')
Invoke-FluxCheck "ArmatureFlatCheck" '-FluxTrial -FluxArmature -ClassicArmature -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Armature Rasp FANG PASS pet=14 tree=0 scale=0.22','Armature complete PASS start=12 items=216 links=[1-9]\d* forms=36 ordinary=288 walls=18 echoes=18 contacts=18 passes=[1-9]\d* blocks=1 layouts=7 checks=[1-9]\d* views=0 shaded=0')
Invoke-FluxCheck "WeaponFinderCheck" '-FluxTrial -FluxWeaponFinder -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('WeaponFinder complete PASS guns=1400 filters=7 visits=6 replay=2 checks=[1-9]\d* views=8 writes=0')
Invoke-FluxCheck "HeartsCheck" '-FluxTrial -FluxHearts -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Hearts complete PASS hearts=3 moves=6 inputs=7 checks=[1-9]\d* contacts=[1-9]\d* views=10 writes=0')
Invoke-FluxCheck "EdgeArtsCheck" '-FluxTrial -FluxEdgeArts -RenderOffscreen -UseFixedTimeStep -FPS=60' @('EdgeArts complete PASS forms=60 guard=1 counters=1 finishes=1 paid=61 normal=182 layouts=7 clicks=4 checks=[1-9]\d* shots=0')
Invoke-FluxCheck "SpellEvolutionCheck" '-FluxTrial -FluxSpellEvolution -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SpellEvolution complete PASS schools=8 forms=16 links=8 controls=10 range=2 checks=[1-9]\d* views=0')
Invoke-FluxCheck "ArchipelagoCheck" '-FluxTrial -FluxArchipelago -RenderOffscreen -UseFixedTimeStep -FPS=30' @('Archipelago complete PASS models=6 views=24 shots=[1-9]\d* techniques=[1-9]\d* checks=[1-9]\d*')
Invoke-FluxCheck "IslesRunCheck" '-FluxTrial -FluxHarborRun -FluxSiege -FluxIslesRun -FluxRoute=1 -FluxHarborClass=0 -FluxHarborWorld=775 -FluxHarborShift=1 -RenderOffscreen -UseFixedTimeStep -FPS=30' @('IslesRun complete PASS rooms=4 guardians=2 breaks=[2-6] level=[1-9]\d* class=[1-9]\d* xp=[1-9]\d* guns=[1-9]\d* shots=[1-9]\d* kills=[1-9]\d* deaths=\d+ writes=0')
Invoke-FluxCheck "IslesDrakeCheck" '-FluxTrial -FluxHarborRun -FluxSiege -FluxIslesRun -FluxRoute=1 -FluxHarborClass=19 -FluxHarborWorld=2518 -FluxHarborShift=0 -RenderOffscreen -UseFixedTimeStep -FPS=30' @('IslesRun complete PASS rooms=4 guardians=2 breaks=[2-6] level=[1-9]\d* class=[1-9]\d* xp=[1-9]\d* guns=[1-9]\d* shots=[1-9]\d* kills=[1-9]\d* deaths=\d+ writes=0')
Invoke-FluxCheck "IslesCheck" '-FluxTrial -FluxIsles -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Isles complete PASS maps=12 guardians=12 breaks=36 releases=36 awards=12 wardens=6 bridges=68 views=15 checks=[1-9]\d*')
Invoke-FluxCheck "GlasswingCheck" '-FluxTrial -FluxGlasswing -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=30' @('Glasswing complete PASS species=2 seats=2 parts=44 samples=48 counters=8 contacts=2 drops=2 studies=2 views=12 checks=[1-9]\d*')
Invoke-FluxCheck "WildDuetsCheck" '-FluxTrial -FluxWildDuets -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('WildDuets complete PASS pairs=24000 pets=20 controls=21 range=2 checks=[1-9]\d* views=20')
Invoke-FluxCheck "StrongholdCheck" '-FluxTrial -FluxStronghold -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Stronghold complete PASS checks=40 views=0')
Invoke-FluxCheck "SwarmRunCheck" '-FluxTrial -FluxSwarmRun -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SwarmRun complete PASS')
Invoke-FluxCheck "OpticsCheck" '-FluxTrial -FluxOptics -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Optics complete PASS legacy=0 families=168 powers=336 fired=3 views=24')
Invoke-FluxCheck "OldOpticsCheck" '-FluxTrial -FluxOptics -ClassicSights -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Optics complete PASS legacy=1 families=168 powers=336 fired=3 views=24')
Invoke-FluxCheck "LaunchCheck" '-FluxTrial -FluxPairLens -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PairLens complete PASS views=0')
Invoke-FluxCheck "CompanionsCheck" '-FluxTrial -FluxCompanions -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Companions complete PASS checks=[1-9]\d* views=4 pets=20')
Invoke-FluxCheck "SoundMixCheck" '-FluxTrial -FluxSoundCheck -DeterministicAudio -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxSoundCheck complete PASS','missed=0','clipped=0')
Invoke-FluxCheck "SpellGardenCheck" '-FluxTrial -FluxGardenTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('GardenTrial complete PASS')
Invoke-FluxCheck "SpellDeskCheck" '-FluxTrial -FluxSpellDesk -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SpellDesk complete PASS')
Invoke-FluxCheck "PetTrainingCheck" '-FluxTrial -FluxPetTraining -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxPetTraining echo PASS pet=19 tree=1','FluxPetTraining PASS checks=[0-9]+ views=4 routes=60 saves=0')
Invoke-FluxCheck "KeepsakeCheck" '-FluxTrial -FluxKeepsakes -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Keepsakes complete PASS')
Invoke-FluxCheck "ReceiverCharmsCheck" '-FluxTrial -FluxCharmRigCheck -RenderOffscreen -UseFixedTimeStep -FPS=60' @('CharmRig complete PASS checks=[1-9]\d* families=168 finishes=[1-9]\d* ADS=[1-9]\d* shots=[1-9]\d* views=11')
# Use the production reinforcement schedule in all three modes. These are
# input-driven first sectors, separate from the accelerated route checks.
Invoke-FluxCheck "HarborCampaignCheck" '-FluxTrial -FluxHarborRun -FluxRoute=0 -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=30' @('HarborRun enter route=0 .*pet=3 wave=1','HarborRun duel .*windows=[1-9].*flanks=[1-9].*tells=[1-9]','HarborRun complete PASS clear route=0 .*wave=2 .*boss=1 .*pet=3 contacts=[1-9][0-9]* answers=[1-9]')
Invoke-FluxCheck "HarborExpeditionCheck" '-FluxTrial -FluxHarborRun -FluxRoute=1 -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=30' @('HarborRun enter route=1 .*pet=4 wave=1','HarborRun duel .*windows=[1-9].*flanks=[1-9].*tells=[1-9]','HarborRun complete PASS clear route=1 .*wave=2 .*boss=1 .*pet=4 contacts=[1-9][0-9]* answers=[1-9]')
Invoke-FluxCheck "HarborSwarmCheck" '-FluxTrial -FluxHarborRun -FluxRoute=2 -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=30' @('HarborRun enter route=2 .*pet=5 wave=1','HarborRun duel .*windows=[1-9].*flanks=[1-9].*tells=[1-9]','HarborRun complete PASS clear route=2 .*wave=2 .*boss=1 .*pet=5 contacts=[1-9][0-9]* answers=[1-9]')
Invoke-FluxCheck "CrossrailCheck" '-FluxTrial -FluxCrossrail -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=30' @('Crossrail complete PASS plans=12 routes=36 sweeps=108 choices=24 contacts=12 views=5 legacy=12')
Invoke-FluxCheck "ShellBeastsCheck" '-FluxTrial -FluxShellBeasts -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ShellBeasts complete PASS modes=2 seats=6 parts=40 views=6 bolts=5 staggers=6')
Invoke-FluxCheck "ThreadGateCheck" '-FluxTrial -FluxThreadGate -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ThreadGate complete PASS contracts=2 gates=6 walks=4 triggerRuns=6 views=6 replayPay=0')
Invoke-FluxCheck "ConvoyGiantsCheck" '-FluxTrial -FluxConvoyGiants -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ConvoyGiants complete PASS routes=2 parts=42 views=6 breaks=4 releases=2 replayPay=0')
Invoke-FluxCheck "PressureworksCheck" '-FluxTrial -FluxPressureworks -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Pressureworks complete PASS routes=3 machines=3 views=6 triggers=3 contacts=3 slams=1 banks=[1-3] friendly=0')
Invoke-FluxCheck "HammerworksCheck" '-FluxTrial -FluxHammerworks -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Hammerworks complete PASS layouts=3 swings=9 enemyFirst=3 blocked=3 heavy=3 impacts=3 views=6 extraXP=0')
Invoke-FluxCheck "GlassMarshalCheck" '-FluxTrial -FluxGlassMarshal -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('GlassMarshal complete PASS contracts=2 stages=6 parts=36 samples=12 views=8 folds=3 cuts=3 split=1 replayPay=0')
Invoke-FluxCheck "SignalWorksCheck" '-FluxTrial -FluxSignalWorks -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SignalWorks complete PASS roles=11 views=22 releases=36 bolts=54 blasts=36 melee=30 tiers=66 wrecks=22 .*classic=0')
Invoke-FluxCheck "RivetMotionCheck" '-FluxTrial -FluxRivetMotion -RenderOffscreen -UseFixedTimeStep -FPS=60' @('RivetMotion complete PASS roles=11 frames=1276 launches=8 airborne=8 land=8 dodge=14 wrecks=8')
Invoke-FluxCheck "RivetGuardCheck" '-FluxTrial -FluxRivetGuard -RenderOffscreen -UseFixedTimeStep -FPS=60' @('RivetGuard complete PASS roles=11 outfits=44 views=22 checks=330 classic=0')
Invoke-FluxCheck "WakeEnginesCheck" '-FluxTrial -FluxWakeEngines -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('WakeEngines complete PASS routes=2 stages=6 parts=70 views=12 shots=3 parries=1 blocked=2 replayPay=0')
Invoke-FluxCheck "RecastsCheck" '-FluxTrial -FluxRecasts -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Recasts complete PASS')
Invoke-FluxCheck "GearStudioCheck" '-FluxTrial -FluxTailor -FluxGearStudio -FluxGearCatalog -RenderOffscreen -UseFixedTimeStep -FPS=60' @('GearStudio complete PASS checks=[0-9]+ guns=1400 models=168 melee=360 plateViews=20 saves=0')
Invoke-FluxCheck "GunsmithStudioCheck" '-FluxTrial -FluxStudioTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BenchStudio complete PASS')
Invoke-FluxCheck "BondArtsCheck" '-FluxTrial -FluxBondArts -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BondArts complete PASS checks=[1-9]\d* pets=20 views=21')
Invoke-FluxCheck "PartEffectsCheck" '-FluxTrial -FluxBenchEvents -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BenchEvents complete PASS')
Invoke-FluxCheck "PathChordCheck" '-FluxTrial -FluxChordTest -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ChordTest complete PASS')
Invoke-FluxCheck "MasteryDeskCheck" '-FluxTrial -FluxClassDesk -FluxMasteryDesk -FluxVerifyEchoes -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ClassDesk complete PASS')
Invoke-FluxCheck "SecondCastCheck" '-FluxTrial -FluxPathCasts -FluxEchoes -RenderOffscreen -UseFixedTimeStep -FPS=30' @('PathCasts complete PASS casts=1800 natural=1800 main=1800 focus=1800','missed=0')
Invoke-FluxCheck "PathFormsCheck" '-FluxTrial -FluxPathCasts -FluxForms -RenderOffscreen -UseFixedTimeStep -FPS=30' @('PathCasts complete PASS casts=720 natural=720 main=720 focus=720','missed=0')
Invoke-FluxCheck "WeakspotCheck" '-FluxTrial -FluxSpecies -FluxWeakspot -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Weakspot complete PASS shapes=468 rays=1872 wings=208 lenses=65 backs=65 shields=65 assist=10 shots=5 grenades=5 spells=10')
Invoke-FluxCheck "PathCastsCheck" '-FluxTrial -FluxPathCasts -FluxPathViews -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PathCasts complete PASS casts=360 natural=360 main=360 focus=360')
Invoke-FluxCheck "ClassPowersCheck" '-FluxTrial -FluxPowers -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ClassPowers complete PASS casts=120 natural=120 shots=120')
Invoke-FluxCheck "ClassLabCheck" '-FluxTrial -FluxProofroom -FluxClassLab -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ClassLab complete PASS')
Invoke-FluxCheck "BranchDeskCheck" '-FluxTrial -FluxClassDesk -FluxBranchDesk -FluxVerifyForms -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ClassDesk complete PASS')
Invoke-FluxCheck "PreviewLibraryCheck" '-FluxTrial -FluxClassDesk -FluxActionLibrary -RenderOffscreen -UseFixedTimeStep -FPS=30' @('PreviewLibrary complete PASS clips=5160 markers=5160 chords=120 keys=120 clicks=120')
Invoke-FluxCheck "ClassDeskCheck" '-FluxTrial -FluxClassDesk -FluxReelTest -FluxVerifySkillMedia -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ClassDesk complete PASS','Class player precision PASS speeds=3 drift=1 neutral=1 framekeys=2 ends=2 draft=unchanged','Class player reconnect PASS pending=cancelled held=ignored neutral=armed focus=restored')
Invoke-FluxCheck "BenchCheck" '-FluxTrial -FluxBenchTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BenchTrial complete PASS')
Invoke-FluxCheck "FittingsCheck" '-FluxTrial -FluxWorkshopTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('WorkshopRig complete PASS')
Invoke-FluxCheck "KitBagCheck" '-FluxTrial -FluxKitBag -RenderOffscreen -UseFixedTimeStep -FPS=60' @('KitBag complete PASS')
Invoke-FluxCheck "GlassCheck" '-FluxTrial -FluxGlass -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Glass complete PASS')
Invoke-FluxCheck "EdgeCheck" '-FluxTrial -FluxEdgeTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('EdgeTrial complete PASS')
Invoke-FluxCheck "RangeHouseCheck" '-FluxTrial -FluxRangeHouse -RenderOffscreen -UseFixedTimeStep -FPS=60' @('RangeHouse complete PASS')
Invoke-FluxCheck "CanticlesCheck" '-FluxTrial -FluxCanticles -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Canticles complete PASS')
Invoke-FluxCheck "HighwaterCheck" '-FluxTrial -FluxHighwater -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Highwater complete PASS')
Invoke-FluxCheck "CausewayCheck" '-FluxTrial -FluxCauseway -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Causeway complete PASS districts=18 charges=54 old=18 views=3')
Invoke-FluxCheck "TrainSlotCheck" '-FluxTrial -FluxTrainSlot -RenderOffscreen -UseFixedTimeStep -FPS=60' @('TrainSlot complete PASS')
Invoke-FluxCheck "LessonDeskCheck" '-FluxTrial -FluxLessonDesk -FluxVerifyLessons -RenderOffscreen -UseFixedTimeStep -FPS=60' @('LessonDesk complete PASS', 'opened=31 media=1')
Invoke-FluxCheck "ReadCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxReadTrial -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('ReadTrial complete PASS signs=6 crowd=4 heavy=3 compact=2 blocks=1 bosses=3 hits=3 sections=1 peak=152 views=15 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "OutlandsLineCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxOutlandsLine -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('FluxLine complete PASS checks=[1-9]\d* stamps=5 trips=4 ferry=1 detour=1 recovery=1 saved=1 Xbox=1')
Invoke-FluxCheck "LinePlayCheck" '-FluxTrial -FluxSiege -FluxHarborRun -FluxRoute=4 -FluxHarborClass=97 -FluxHarborWorld=75037 -FluxLinePlay -RenderOffscreen -UseFixedTimeStep -FPS=30' @('FluxLinePlay complete PASS hero=37 class=97 seed=75037 stamps=5 crossings=4 ferries=1 metres=\d+\.\d+ seconds=\d+\.\d+ kills=[1-9]\d* deaths=[0-2] shots=[1-9]\d* cover=\d+\.\d+ writes=0')
Invoke-FluxCheck "OperatorWallCheck" '-FluxTrial -FluxDeck -FluxDeckReview -FluxDeckWall -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('OperatorWall complete PASS portraits=60 clips=60 views=8 xbox=1 stick=1 mouse=1 keyboard=1 isolated=1 deployed=58')
Invoke-FluxCheck "KeelworksCheck" '-FluxTrial -FluxDeck -FluxDeckReview -FluxDeckKeels -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots' @('Keelworks complete PASS founders=12 clips=36 meshes=684 shaded=[1-9]\d* shots=37 zoom=1 equipped=11')
Invoke-FluxCheck "DeckhandsCheck" '-FluxTrial -FluxDeck -FluxDeckReview -FluxDeckHands -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots' @('Deckhands complete PASS pilots=10 legacy=0 clips=30 meshes=570 coated=[1-9]\d* shots=31 zoom=1 still=1 equipped=21')
Invoke-FluxCheck "DeckhandsClassicCheck" '-FluxTrial -FluxDeck -FluxDeckReview -FluxDeckHands -ClassicDeckhands -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots' @('Deckhands complete PASS pilots=10 legacy=1 clips=10 meshes=120 coated=[1-9]\d* shots=11 zoom=1 still=0 equipped=21')
Invoke-FluxCheck "SignalsCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxSignalsTrial -NoSound -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('SignalsTrial complete PASS modes=3 tactics=2 blinks=3 occupied=3 interrupted=3 lines=3 cuts=3 writes=0')
Invoke-FluxCheck "SaltprintCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxSaltprintTrial -NoSound -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Saltprint complete PASS trips=30 prints=120 photos=3 writes=0 checks=[1-9]\d* maxQuads=[1-9]\d* maxRays=[1-9]\d*')
Invoke-FluxCheck "BanksCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxBanksTrial -NoSound -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('BanksTrial complete PASS classic=0 coasts=30 habitats=3 contacts=30 recovered=30 meshes=30 photos=9 writes=0')
Invoke-FluxCheck "ClassicBanksCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxBanksTrial -ClassicBanks -NoSound -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('BanksTrial complete PASS classic=1 coasts=3 habitats=3 contacts=0 recovered=0 meshes=0 photos=9 writes=0')
Invoke-FluxCheck "LanceOrderCheck" '-FluxTrial -FluxTest -FluxLifeline -FluxLanceShots -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('LifelineTrial lance PASS wave=1 preview=1 ready=1 stick=1 spent=2 pulses=3 hits=3 writes=0','LifelineTrial berth PASS overlap=1 cleared=1 docked=1 launch=1','LifelineTrial complete PASS')
Invoke-FluxCheck "CoverRollCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxCoverRoll -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('FluxCoverRoll complete PASS pad=1 keyboard=1 transfers=2 late=1 poses=[1-9]\d* frames=[1-9]\d* turn=-?[0-9.]+ leg=[0-9.]+ grip=[0-9.]+ step=[0-9.]+ checks=[1-9]\d*')
Invoke-FluxCheck "CinderCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxDockTrial -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('FluxDock complete PASS reaches=2 transfers=3 waves=3 kills=18 valves=[1-3] paths=3 profile=1 rollback=1 writes=0')
Invoke-FluxCheck "OutlandsYardCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxYardSweep -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('FluxYard complete PASS sites=100 models=50 skills=18 waves=[1-9]\d{2} entrances=[1-9]\d{3} valves=[1-9]\d{2} coasts=[6-9] writes=0')
Invoke-FluxCheck "DocklightCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxDocklight -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Docklight complete PASS posts=3 parts=15 faces=17424 channel=1 loss=1 resumed=1 raised=1 clearance=4 quiet=1 writes=0')
Invoke-FluxCheck "PicketCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxPicket -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('PicketTrial complete PASS crews=4 counters=2 relief=2 silent=1 stronger=1 writes=0')
Invoke-FluxCheck "BraceReviewCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxShoulderKit -FluxBraceReview -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots' @('BraceReview complete PASS classic=0 pilots=60 stances=1440 paired=1260 casts=180 swaps=360 faces=[1-9]\d* min=[0-9.]+ id=\d+ key=\d+ gap=0\.0\d+ blocked=0 near=0 adjustment=[0-9.]+ shots=12 writes=0')
Invoke-FluxCheck "BraceClassicCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxShoulderKit -FluxBraceReview -ClassicSightline -RenderOffscreen -UseFixedTimeStep -FPS=30' @('BraceReview complete PASS classic=1 pilots=60 stances=1440 paired=1260 casts=180 swaps=360 faces=[1-9]\d* min=[0-9.]+ id=\d+ key=\d+ gap=0\.0\d+ blocked=\d+ near=\d+ adjustment=0\.00 shots=0 writes=0')
Invoke-FluxCheck "ShoulderKitCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxShoulderKit -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots' @('ShoulderKit complete PASS mode=4 families=168 changes=8 choices=120 checks=[1-9]\d* rigs=176 parts=[1-9]\d* glass=[1-9]\d* prisms=[1-9]\d* charms=175 muzzles=[1-9]\d* cleaned=[1-9]\d* shots=15 writes=0')
Invoke-FluxCheck "SquadKitCheck" '-FluxTrial -FluxTest -FluxLifeline -FluxShoulderKit -RenderOffscreen -UseFixedTimeStep -FPS=30' @('ShoulderKit complete PASS mode=3 families=168 changes=8 choices=120 checks=[1-9]\d* rigs=176 parts=[1-9]\d* glass=[1-9]\d* prisms=[1-9]\d* charms=175 muzzles=[1-9]\d* cleaned=[1-9]\d* shots=0 writes=0')
Invoke-FluxCheck "MainsailCheck" '-FluxTrial -FluxTest -FluxOutlands -FluxMainsail -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots' @('Mainsail complete PASS designs=20 arts=12 stitch=20 moving=(?:18|19) checks=[1-9]\d* shots=20 writes=0')
Invoke-FluxCheck "MissionCapeCheck" '-FluxTrial -FluxTest -FluxLifeline -FluxMainsail -RenderOffscreen -UseFixedTimeStep -FPS=30' @('Mainsail complete PASS designs=20 arts=12 stitch=20 moving=(?:18|19) checks=[1-9]\d* shots=0 writes=0')
Invoke-FluxCheck "MeritCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxMeritTrial -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('MeritTrial complete PASS modes=3 goals=3 reports=3 payouts=3 caps=2 forfeits=1 retries=1 controls=2 writes=0')
Invoke-FluxCheck "CrossingCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxCrossingTrial -RenderOffscreen -UseFixedTimeStep -FPS=30' @('Crossing complete PASS duels=6 clears=6 rewards=6 coasts=3 repeats=6 writes=0')
Invoke-FluxCheck "OutlandsCheck" '-FluxTrial -FluxTest -FluxOutlands -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('FluxOutlands complete PASS checks=[1-9]\d* sites=4 cleared=1 shores=2 Xbox=1 crews=1 camera=1 freight=1 flank=1 gauges=1')
Invoke-FluxCheck "LifelineSweepCheck" '-FluxTrial -FluxTest -FluxLifeline -FluxAllGuests -FluxLifelineSweep -FluxAssistShots -FluxTenderShots -FluxLifelineBudget -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('LifelineTrial complete PASS','LifelineTrial budget wave=1 baseline=0 parts=57 shadows=57 batched=51','LifelineTrial budget wave=120 baseline=0 parts=57 shadows=57 batched=51','LifelineTrial tour PASS stages=120 fronts=12 shores=3 regular=18 guests=20 life=3','LifelineTrial convoy stops=6 rescued=6 depots=3 variants=7','LifelineTrial paired PASS wave=120 calls=2 spent=3 stabilize=1 pulses=3 disrupt=1')
Invoke-FluxCheck "LiftClassicCheck" '-FluxTrial -FluxTest -FluxLifeline -FluxAllGuests -ClassicLifelineArmor -FluxLifelineBudget -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('LifelineTrial complete PASS','LifelineTrial budget wave=1 baseline=1 parts=57 shadows=57 batched=0')
Invoke-FluxCheck "LifelineCheck" '-FluxTrial -FluxTest -FluxLifeline -FluxAllGuests -FluxTenderShots -FluxLifelineBudget -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('LifelineTrial complete PASS')
Invoke-FluxCheck "FaunaCheck" '-FluxTrial -FluxTest -FluxSiege -FluxBreakshoreFauna -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('BreakshoreFauna complete PASS species=4 covers=4 counters=4 tells=8 attacks=8 deaths=4 views=8 hits=[1-9]\d* triangles=[1-9]\d* checks=[1-9]\d* writes=0')
Invoke-FluxCheck "VistasCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxVistaRoute -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('BreakshoreVista complete PASS districts=20 motion=20 flights=15 coasts=3 peak=[1-9]\d* views=20 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "CrestRigCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxCrestTrial -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('CrestTrial complete PASS foes=6 joints=12 signals=6 tells=6 releases=6 stuns=6 tiers=36 active=4 draws=8 views=12 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "StationCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxStationTrial -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('StationTrial navigation pins=24 transfers=6 pad=2 keyboard=1','StationTrial complete PASS districts=12 modes=7 singles=6 pairs=6 surges=1 cards=7 visible=12 retired=11 views=12 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "SurfCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxSpray -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('SurfTrial complete PASS classic=0 coasts=30 tests=[1-9]\d* channels=[1-9]\d* blocked=30 combos=30 bullets=30 photos=12 writes=0')
Invoke-FluxCheck "DrySurfCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxSpray -ClassicSpray -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('SurfTrial complete PASS classic=1 coasts=3 tests=[1-9]\d* channels=[1-9]\d* blocked=0 combos=0 bullets=3 photos=9 writes=0')
Invoke-FluxCheck "LandmarkCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxLandmarkTrial -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('LandmarkTrial complete PASS models=12 signs=4 districts=16 retired=16 coast=1 sections=2 peak=[1-5]\d{3} views=16 checks=[1-9]\d* writes=0')
Invoke-FluxCheck "BreakshoreCheck" '-FluxTrial -FluxTest -FluxBreakshoreTrial -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Breakshore complete PASS plans=14 relays=56 links=14 legacy=14 retries=14 views=14 checks=[1-9]\d* writes=0','Lagoon contact PASS water=1','Lagoon contact PASS water=2','Lagoon contact PASS water=3')
Invoke-FluxCheck "LaunchGateCheck" '-FluxTrial -FluxLaunchGate -RenderOffscreen -UseFixedTimeStep -FPS=60' @('LaunchGate complete PASS retry=1 writes=0 briefings=2')
Invoke-FluxCheck "PadJourneyCheck" '-FluxTrial -FluxPadJourney -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PadJourney complete PASS checks=25')
Invoke-FluxCheck "RegaliaCheck" '-FluxTrial -FluxRegalia -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Regalia complete PASS classic=0 views=15')
Invoke-FluxCheck "OldRegaliaCheck" '-FluxTrial -FluxRegalia -ClassicRegalia -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Regalia complete PASS classic=1 views=15')
Invoke-FluxCheck "ImpactCheck" '-FluxTrial -FluxImpact -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Impact complete PASS legacy=0')
Invoke-FluxCheck "OldImpactCheck" '-FluxTrial -FluxImpact -ClassicImpact -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Impact complete PASS legacy=1')
Invoke-FluxCheck "BoltPathCheck" '-FluxTrial -FluxBoltPath -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BoltPath complete PASS')
Invoke-FluxCheck "UpgradeCheck" '-FluxTrial -FluxUpgrade' @('FluxUpgrade complete PASS copies=0 modes=5 slots=10 propertyComparisons=[1-9]\d* recoveries=5')
Invoke-FluxCheck "RelayCheck" '-FluxTrial -FluxRelay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxRelay complete PASS checks=\d+ slots=2 losses=3 recovered=3','FluxRelay OK fresh fire on replacement','FluxRelay OK standby cannot hide active pad loss','FluxRelay OK disconnect protects automatic restart','FluxRelay OK reconnected A cannot confirm exit')
Invoke-FluxCheck "ExitReplayCheck" '-FluxTrial -FluxExitReplay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxExitReplay minimap PASS absent=rotate malformed=rotate reload=north compact=1 sight=0 flash=50','FluxExitReplay bold map PASS absent=off malformed=off independent=1 reload=on','FluxExitReplay settings persisted across cache reload','FluxExitReplay complete PASS dispatching desktop exit')
Invoke-FluxCheck "SurgeCheck" '-FluxTrial -FluxSurge -RenderOffscreen -UseFixedTimeStep -FPS=30' @('FluxSurge complete PASS maps=30')
Invoke-FluxCheck "GuideGalleryCheck" '-FluxTrial -FluxGuideGallery -RenderOffscreen -UseFixedTimeStep -FPS=60' @('GuideGallery complete PASS classes=120 paths=360 enemies=15','changed=0')
Invoke-FluxCheck "SpeciesCheck" '-FluxTrial -FluxSpecies -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Species complete PASS kinds=5 attacks=10 interrupts=5 deaths=5 flights=2')
Invoke-FluxCheck "SpeciesQuietCheck" '-FluxTrial -FluxSpecies -FluxSiege -FluxQuietContacts -RenderOffscreen -UseFixedTimeStep -FPS=30' @('Species complete PASS kinds=5 attacks=10 interrupts=5 deaths=5 flights=2')
Invoke-FluxCheck "ArrivalCheck" '-FluxTrial -FluxArrivals -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Arrivals complete PASS samples=240','turned=1 released=1')
Invoke-FluxCheck "MovementCheck" '-FluxTrial -FluxMovement -FluxSiege -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Movement complete PASS district')
Invoke-FluxCheck "OpeningWavesCheck" '-FluxTrial -FluxSiege -FluxOpening -RenderOffscreen -UseFixedTimeStep -FPS=30' @('FluxOpening complete PASS maps=60')
Invoke-FluxCheck "OpeningCheck" '-FluxTrial -FluxOpening -RenderOffscreen -UseFixedTimeStep -FPS=30' @('FluxOpening complete PASS maps=60')
Invoke-FluxCheck "SignalCheck" '-FluxTrial -FluxSignal -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxSignal complete PASS checks=\d+ losses=3 recovered=2','FluxSignal OK small inverted stick','FluxSignal OK unchanged player and combat','FluxSignal OK normal upward look')
Invoke-FluxCheck "RejoinCheck" '-FluxTrial -FluxRejoin -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Rejoin complete PASS checks=26 interruptions=6')
Invoke-FluxCheck "FieldKitCheck" '-FluxTrial -FluxFieldKit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FieldKit complete PASS classic=0 views=5')
Invoke-FluxCheck "OldFieldKitCheck" '-FluxTrial -FluxFieldKit -ClassicFieldKit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FieldKit complete PASS classic=1 views=5')
Invoke-FluxCheck "StudioCheck" '-FluxTrial -FluxPortraits -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Portraits complete PASS operators=60 classic=0')
Invoke-FluxCheck "OldStudioCheck" '-FluxTrial -FluxPortraits -ClassicPortraits -ClassicLacquer -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Portraits complete PASS operators=60 classic=1')
Invoke-FluxCheck "MotionCheck" '-FluxTrial -FluxMotionAudit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('MotionAudit complete PASS classic=0')
Invoke-FluxCheck "OldMotionCheck" '-FluxTrial -FluxMotionAudit -ClassicCombatMotion -RenderOffscreen -UseFixedTimeStep -FPS=60' @('MotionAudit complete PASS classic=1')
Invoke-FluxCheck "GunplayCheck" '-FluxTrial -FluxGunplay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gunplay complete PASS classic=0')
Invoke-FluxCheck "OldGunplayCheck" '-FluxTrial -FluxGunplay -ClassicGunplay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gunplay complete PASS classic=1')
Invoke-FluxCheck "ConcourseCheck" '-FluxTrial -FluxConcourse -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Concourse complete PASS classic=0 frames=16')
Invoke-FluxCheck "OldConcourseCheck" '-FluxTrial -FluxConcourse -ClassicConcourse -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Concourse complete PASS classic=1 frames=16')
Invoke-FluxCheck "PlazaCheck" '-FluxTrial -FluxHorizon -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Horizon complete PASS classic=0 views=17')
Invoke-FluxCheck "OldHorizonCheck" '-FluxTrial -FluxHorizon -ClassicHorizonKit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Horizon complete PASS classic=1 views=17')
Invoke-FluxCheck "ScopeMapCheck" '-FluxTrial -FluxCombatHUD -FluxScopeMap -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=0','ScopeMap view=0','ScopeMap view=1','ScopeMap view=2')
Invoke-FluxCheck "ScopeMapFixedCheck" '-FluxTrial -FluxCombatHUD -FluxScopeMap -FluxScopeFixed -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=0','ScopeMap view=0','ScopeMap view=1','ScopeMap view=2','ScopeFixed view=0','ScopeFixed view=1','ScopeFixed view=2')
Invoke-FluxCheck "ScopeBoldCheck" '-FluxTrial -FluxCombatHUD -FluxScopeMap -FluxScopeBold -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=0','ScopeMap view=0','ScopeMap view=1','ScopeMap view=2')
Invoke-FluxCheck "ScopeBoldFixedCheck" '-FluxTrial -FluxCombatHUD -FluxScopeMap -FluxScopeBold -FluxScopeFixed -RenderOffscreen -UseFixedTimeStep -FPS=60' @('ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=0','ScopeMap view=0','ScopeMap view=1','ScopeMap view=2','ScopeFixed view=0','ScopeFixed view=1','ScopeFixed view=2')
Invoke-FluxCheck "CombatHUDCheck" '-FluxTrial -FluxCombatHUD -RenderOffscreen -UseFixedTimeStep -FPS=60' @('CombatHUD complete PASS')
Invoke-FluxCheck "LacquerCheck" '-FluxTrial -FluxSurfaceTrial -FluxCoats -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SurfaceTrial complete PASS rigs=168 views=15 plain=0')
Invoke-FluxCheck "OldLacquerCheck" '-FluxTrial -FluxSurfaceTrial -ClassicLacquer -FluxCoats -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SurfaceTrial complete PASS rigs=168 views=15 plain=0')
Invoke-FluxCheck "HeirloomCheck" '-FluxTrial -FluxHeirloom -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Heirloom complete PASS classic=0')
Invoke-FluxCheck "OldChestCheck" '-FluxTrial -FluxHeirloom -RenderOffscreen -ClassicChest -UseFixedTimeStep -FPS=60' @('Heirloom complete PASS classic=1')
Invoke-FluxCheck "OptionsCheck" '-FluxTrial -FluxCabinet -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Cabinet OK R3 previews north up','Cabinet OK N previews rotating minimap','Cabinet OK range minimap click changes only the temporary HUD','Cabinet OK restore range settings','Cabinet OK L3 previews bold map independently','Cabinet OK H previews standard map','Cabinet OK bold map click targets only its row','Cabinet OK range bold map is temporary','Cabinet OK restore bold map after range','Cabinet OK campaign bold map pending','Cabinet OK discard campaign bold map','Cabinet complete PASS')
Invoke-FluxCheck "TrainingCheck" '-FluxTrial -FluxTraining -UseFixedTimeStep -FPS=60' @('Training complete PASS')
Invoke-FluxCheck "HonorsCheck" '-FluxTrial -FluxHonors -UseFixedTimeStep -FPS=60' @('Honors complete PASS')
Invoke-FluxCheck "FirstLightCheck" '-FluxTrial -FluxFirstLight -RenderOffscreen -UseFixedTimeStep -FPS=30' @(
  'FirstLight practice isolation PASS',
  'FirstLight menu return PASS',
  'FirstLight retry PASS elapsed=2\.\d+ wave=1',
  'FirstLight drop .*new=1',
  'FirstLight district boss wave=1 type=',
  'FirstLight district boss wave=2 type=',
  'FirstLight district boss wave=3 type=',
  'FirstLight warden wave=4 type=32',
  'FirstLight finish .*wave=5 .*boss=1',
  'FirstLight complete PASS seed=757 wardenWave=4'
)
Invoke-FluxCheck "HeadwaterCheck" '-FluxTrial -FluxCistern -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Cistern complete PASS maps=10')
Invoke-FluxCheck "SluiceCheck" '-FluxTrial -FluxSluice -UseFixedTimeStep -FPS=60' @('Sluice complete PASS')
Invoke-FluxCheck "ArgentCheck" '-FluxTrial -FluxArgent -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gauntlets complete PASS classic=0 views=21')
Invoke-FluxCheck "OldArgentCheck" '-FluxTrial -FluxArgent -ClassicArgent -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gauntlets complete PASS classic=0 views=21')
Invoke-FluxCheck "VaultCheck" '-FluxTrial -FluxVault -UseFixedTimeStep -FPS=60' @('Vault complete PASS')
Invoke-FluxCheck "FocusCheck" '-FluxTrial -FluxFocus -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Focus complete PASS')
Invoke-FluxCheck "SolariumCheck" '-FluxTrial -FluxHelio -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Helio complete PASS')
Invoke-FluxCheck "SolKitCheck" '-FluxTrial -FluxSolKit -UseFixedTimeStep -FPS=60' @('SolKit complete PASS')
Invoke-FluxCheck "CrownCheck" '-FluxTrial -FluxCrown -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Crown complete PASS')
Invoke-FluxCheck "CrownBookCheck" '-FluxTrial -FluxCrownBook -UseFixedTimeStep -FPS=60' @('CrownBook complete PASS')
Invoke-FluxCheck "CrosswindCheck" '-FluxTrial -FluxBrassline -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Brassline complete PASS shots=8')
Invoke-FluxCheck "BrassKitCheck" '-FluxTrial -FluxBrassKit -UseFixedTimeStep -FPS=60' @('BrassKit complete PASS')
Invoke-FluxCheck "BrassArtCheck" '-FluxTrial -FluxBrassArt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BrassArt complete PASS')
Invoke-FluxCheck "SkyvaultCheck" '-FluxTrial -FluxSkyvault -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Skyvault complete PASS districts=24 doors=144 arcs=192 landings=2')
Invoke-FluxCheck "CircuitCheck" '-FluxTrial -FluxCircuit -UseFixedTimeStep -FPS=60' @('Circuit complete PASS')
Invoke-FluxCheck "PathfinderCheck" '-FluxTrial -FluxBreadcrumbs -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Breadcrumbs complete PASS mode=guided')
Invoke-FluxCheck "OldRouteCheck" '-FluxTrial -FluxBreadcrumbs -RenderOffscreen -ClassicGuidance -ClassicWaymarks -UseFixedTimeStep -FPS=60' @('Breadcrumbs complete PASS mode=classic')
Invoke-FluxCheck "MentorCheck" '-FluxTrial -FluxMentor -UseFixedTimeStep -FPS=60' @('Mentor complete PASS')
Invoke-FluxCheck "MoonPackCheck" '-FluxTrial -FluxPack -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Pack complete PASS')
Invoke-FluxCheck "MoonVisualCheck" '-FluxTrial -FluxMoonVisual -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxMoonVisual complete PASS views=14')
Invoke-FluxCheck "ClassicWolvesCheck" '-FluxTrial -FluxMoonVisual -RenderOffscreen -ClassicWolves -UseFixedTimeStep -FPS=60' @('FluxMoonVisual complete PASS views=1 ')
Invoke-FluxCheck "BondCheck" '-FluxTrial -FluxBond -UseFixedTimeStep -FPS=60' @('Bond complete PASS')
Invoke-FluxCheck "VanguardCheck" '-FluxTrial -FluxVanguard -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Vanguard sector=7 wide=2 trade=3 duplicate=0','Vanguard sector=7 wide=1 trade=4 duplicate=0','Vanguard sector=7 wide=0 trade=1 duplicate=0','Vanguard complete PASS mode=active')
Invoke-FluxCheck "ClassicPatrolCheck" '-FluxTrial -FluxVanguard -RenderOffscreen -ClassicPatrol -UseFixedTimeStep -FPS=60' @('Vanguard sector=7 wide=2 trade=0 duplicate=0','Vanguard sector=7 wide=1 trade=0 duplicate=0','Vanguard sector=7 wide=0 trade=0 duplicate=0','Vanguard complete PASS mode=classic')
Invoke-FluxCheck "VanguardVisualCheck" '-FluxTrial -FluxVanguardVisual -RenderOffscreen -UseFixedTimeStep -FPS=60' @('VanguardVisual complete PASS views=28')
Invoke-FluxCheck "SigilCheck" '-FluxTrial -FluxSigil -UseFixedTimeStep -FPS=60' @('Sigil complete PASS')
Invoke-FluxCheck "BreakwaterCheck" '-FluxTrial -FluxTitanBeam -RenderOffscreen -UseFixedTimeStep -FPS=60' @('TitanBeam complete PASS mode=beacon')
Invoke-FluxCheck "ClassicTitanCheck" '-FluxTrial -FluxTitanBeam -RenderOffscreen -ClassicTitan -UseFixedTimeStep -FPS=60' @('TitanBeam complete PASS mode=classic')
Invoke-FluxCheck "GuideCheck" '-FluxTrial -FluxGuide -UseFixedTimeStep -FPS=60' @('Lighthouse complete PASS views=0')
Invoke-FluxCheck "BattalionCheck" '-FluxTrial -FluxBattalion -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Battalion complete PASS legacy=0 views=18')
Invoke-FluxCheck "OldBattalionCheck" '-FluxTrial -FluxBattalion -RenderOffscreen -LegacyBattalion -UseFixedTimeStep -FPS=60' @('Battalion complete PASS legacy=1 views=18')
Invoke-FluxCheck "FlankCheck" '-FluxTrial -FluxFlank -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Flank complete PASS mode=cooperative')
Invoke-FluxCheck "ClassicFlankCheck" '-FluxTrial -FluxFlank -RenderOffscreen -ClassicFlank -UseFixedTimeStep -FPS=60' @('Flank complete PASS mode=classic')
Invoke-FluxCheck "DossierCheck" '-FluxTrial -FluxDossier -UseFixedTimeStep -FPS=60' @('Dossier complete PASS')
Invoke-FluxCheck "RailheadCheck" '-FluxTrial -FluxRailhead -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Railhead complete PASS districts=24 doors=288 stops=48')
Invoke-FluxCheck "MaelstromCheck" '-FluxTrial -FluxMaelstrom -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Maelstrom complete PASS mode=riptide')
Invoke-FluxCheck "OldMaelCheck" '-FluxTrial -FluxMaelstrom -RenderOffscreen -LegacyMael -UseFixedTimeStep -FPS=60' @('Maelstrom complete PASS mode=classic')
Invoke-FluxCheck "MaelVisualCheck" '-FluxTrial -FluxMaelVisual -RenderOffscreen -UseFixedTimeStep -FPS=60' @('MaelVisual complete PASS legacy=0 views=18')
Invoke-FluxCheck "OldMaelVisualCheck" '-FluxTrial -FluxMaelVisual -RenderOffscreen -LegacyMael -UseFixedTimeStep -FPS=60' @('MaelVisual complete PASS legacy=1 views=18')
Invoke-FluxCheck "PadRouteCheck" '-FluxTrial -FluxPadCheck -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxPadCheck synthetic complete PASS')
Invoke-FluxCheck "TidepoolCheck" '-FluxTrial -FluxTidepool -UseFixedTimeStep -FPS=60' @('Tidepool complete PASS')
Invoke-FluxCheck "AfterimageCheck" '-FluxTrial -FluxEchoes -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Echoes complete PASS')
Invoke-FluxCheck "CastListCheck" '-FluxTrial -FluxCastList -UseFixedTimeStep -FPS=60' @('CastList complete PASS views=0')
Invoke-FluxCheck "GalleriaCheck" '-FluxTrial -FluxGalleria -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Galleria complete PASS classic=0 views=15')
Invoke-FluxCheck "ClassicGalleriaCheck" '-FluxTrial -FluxGalleria -RenderOffscreen -ClassicBuildings -UseFixedTimeStep -FPS=60' @('Galleria complete PASS classic=1 views=15')
Invoke-FluxCheck "TacticsCheck" '-FluxTrial -FluxTactics -UseFixedTimeStep -FPS=60' @('Tactics complete PASS classic=0')
Invoke-FluxCheck "ClassicTacticsCheck" '-FluxTrial -FluxTactics -ClassicTactics -UseFixedTimeStep -FPS=60' @('Tactics complete PASS classic=1')
Invoke-FluxCheck "CabinetCheck" '-FluxTrial -FluxGallerySalvage -UseFixedTimeStep -FPS=60' @('Cabinet complete PASS views=0')
Invoke-FluxCheck "LodestarCheck" '-FluxTrial -FluxLodestar -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Lodestar complete PASS')
Invoke-FluxCheck "LodestarArtCheck" '-FluxTrial -FluxLodestarArt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('LodestarArt complete PASS views=25')
Invoke-FluxCheck "LodestarKitCheck" '-FluxTrial -FluxLodestarKit -UseFixedTimeStep -FPS=60' @('LodestarKit complete PASS views=0')
Invoke-FluxCheck "WhitecapCheck" '-FluxTrial -FluxWhitecap -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Whitecap complete PASS districts=16 ice=32 doors=64 beacons=32 shots=24')
Invoke-FluxCheck "SoundingsCheck" '-FluxTrial -FluxSoundings -UseFixedTimeStep -FPS=60' @('Soundings complete PASS views=0')
Invoke-FluxCheck "LensCheck" '-FluxTrial -FluxTechniques -UseFixedTimeStep -FPS=60' @('Techniques complete PASS')
Invoke-FluxCheck "GauntletsCheck" '-FluxTrial -FluxGauntlets -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gauntlets complete PASS classic=0 views=21')
Invoke-FluxCheck "OldGauntletsCheck" '-FluxTrial -FluxGauntlets -RenderOffscreen -ClassicGloves -UseFixedTimeStep -FPS=60' @('Gauntlets complete PASS classic=1 views=21')
Invoke-FluxCheck "DepthCheck" '-FluxTrial -FluxDepth -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Depth complete PASS classic=0 views=6')
Invoke-FluxCheck "DepthOldCheck" '-FluxTrial -FluxDepth -RenderOffscreen -ClassicDepth -UseFixedTimeStep -FPS=60' @('Depth complete PASS classic=1 views=6')
Invoke-FluxCheck "IronworkCheck" '-FluxTrial -FluxQuickdraw -UseFixedTimeStep -FPS=60' @('Quickdraw complete PASS')
Invoke-FluxCheck "ServiceCheck" '-FluxTrial -FluxService -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Service complete PASS legacy=0 models=3 views=15')
Invoke-FluxCheck "OldServiceCheck" '-FluxTrial -FluxService -ClassicReceivers -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Service complete PASS legacy=1 models=3 views=15')
Invoke-FluxCheck "FieldOpsCheck" '-FluxTrial -FluxFieldOps -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FieldOps complete PASS')
Invoke-FluxCheck "RootwakeCheck" '-FluxTrial -FluxRootwake -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Rootwake complete PASS shots=12')
Invoke-FluxCheck "HarvestCheck" '-FluxTrial -FluxRootwake -FluxHarvest -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Harvest complete PASS views=3')
Invoke-FluxCheck "CultivarCheck" '-FluxTrial -FluxCultivar -UseFixedTimeStep -FPS=60' @('Cultivar complete PASS')
Invoke-FluxCheck "PrismforgeCheck" '-FluxTrial -FluxPrism -UseFixedTimeStep -FPS=60' @('Prismforge complete PASS views=6')
Invoke-FluxCheck "MountsCheck" '-FluxTrial -FluxMounts -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Mounts complete PASS legacy=0 families=168 slides=4 views=12')
Invoke-FluxCheck "OldMountsCheck" '-FluxTrial -FluxMounts -RenderOffscreen -ClassicReceivers -UseFixedTimeStep -FPS=60' @('Mounts complete PASS legacy=1 families=168 slides=3 views=12')
Invoke-FluxCheck "LongreachCheck" '-FluxTrial -FluxLongreach -UseFixedTimeStep -FPS=60' @('Longreach complete PASS views=0 solo=0')
Invoke-FluxCheck "SingleCheck" '-FluxTrial -FluxLongreach -SoloOrders -UseFixedTimeStep -FPS=60' @('Longreach complete PASS views=0 solo=1')
Invoke-FluxCheck "WindwayCheck" '-FluxTrial -FluxWindway -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWindway complete PASS plans=12 lanes=24 trips=15 links=6 brakes=3 blocked=1 doors=72 views=28')
Invoke-FluxCheck "NightglassCheck" '-FluxTrial -FluxNightglass -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Nightglass complete PASS shots=11')
Invoke-FluxCheck "PanoramaCheck" '-FluxTrial -FluxPanorama -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Panorama complete PASS classic=0 views=8')
Invoke-FluxCheck "CloudlessCheck" '-FluxTrial -FluxPanorama -RenderOffscreen -ClearSky -UseFixedTimeStep -FPS=60' @('Panorama complete PASS classic=0 views=8')
Invoke-FluxCheck "HorizonCheck" '-FluxTrial -FluxPanorama -RenderOffscreen -ClassicHorizon -UseFixedTimeStep -FPS=60' @('Panorama complete PASS classic=1 views=8')
Invoke-FluxCheck "SlipstreamCheck" '-FluxTrial -FluxSlipstream -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Slipstream complete PASS legacy=0 views=11 swaps=24')
Invoke-FluxCheck "SlipOldCheck" '-FluxTrial -FluxSlipstream -RenderOffscreen -LegacySlipstream -UseFixedTimeStep -FPS=60' @('Slipstream complete PASS legacy=1 views=11 swaps=0')
Invoke-FluxCheck "WindlassCheck" '-FluxTrial -FluxWindlass -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Windlass complete PASS shots=10')
Invoke-FluxCheck "WildcoastCheck" '-FluxTrial -FluxWildcoast -RenderOffscreen -UseFixedTimeStep -FPS=48' @('Wildcoast complete PASS districts=24 wells=72 pins=24 drains=24','CoastRun complete PASS maps=24 pve=12 routes=96 rewards=192 retired=47')
Invoke-FluxCheck "PathActionsCheck" '-FluxTrial -FluxPaths -FluxPathActions -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PathActions complete PASS')
Invoke-FluxCheck "PathsCheck" '-FluxTrial -FluxPaths -UseFixedTimeStep -FPS=60' @('Paths complete PASS')
Invoke-FluxCheck "CarillonCheck" '-FluxTrial -FluxCarillon -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Carillon complete PASS shots=10')
Invoke-FluxCheck "RelicsCheck" '-FluxTrial -FluxRelics -UseFixedTimeStep -FPS=60' @('Relics complete PASS')
Invoke-FluxCheck "StarfallCheck" '-FluxTrial -FluxStarfall -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Starfall complete PASS simple=0 views=9')
Invoke-FluxCheck "SimpleCheck" '-FluxTrial -FluxStarfall -RenderOffscreen -SimpleSigils -UseFixedTimeStep -FPS=60' @('Starfall complete PASS simple=1 views=9')
Invoke-FluxCheck "UndertowCheck" '-FluxTrial -FluxUndertow -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxUndertow complete PASS plans=8 halls=16 doors=96 sprints=8 absorbed=32 controls=8 interrupts=8 views=40')
Invoke-FluxCheck "ArmorCheck" '-FluxTrial -FluxArmor -UseFixedTimeStep -FPS=60' @('Armor complete PASS')
Invoke-FluxCheck "AlliesCheck" '-FluxTrial -FluxTailor -FluxAllies -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Allies complete PASS rigs=8 links=69 meshes=138')
Invoke-FluxCheck "GlyphsCheck" '-FluxTrial -FluxTailor -FluxGlyphs -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Glyphs complete PASS centers=360 rings=18')
Invoke-FluxCheck "MedalsCheck" '-FluxTrial -FluxTailor -FluxMedals -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Medals complete PASS classes=120 grades=3 pooled=2 saves=0')
Invoke-FluxCheck "OutfitsCheck" '-FluxTrial -FluxTailor -FluxOutfits -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Outfits complete PASS')
Invoke-FluxCheck "TailorCheck" '-FluxTrial -FluxTailor -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Tailor complete PASS views=14')
Invoke-FluxCheck "KilnCheck" '-FluxTrial -FluxKiln -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Kiln complete PASS scenes=12 frames=10')
Invoke-FluxCheck "GrainCheck" '-FluxTrial -FluxSurfaceTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SurfaceTrial complete PASS rigs=168 views=15 plain=0')
Invoke-FluxCheck "PlainCheck" '-FluxTrial -FluxSurfaceTrial -RenderOffscreen -NoSurfaceFinish -UseFixedTimeStep -FPS=60' @('SurfaceTrial complete PASS rigs=168 views=15 plain=1')
Invoke-FluxCheck "FathomCheck" '-FluxTrial -FluxWeatherTrial -FluxWeather=2 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWeather complete PASS mode=2 shots=9 zones=15')
Invoke-FluxCheck "ArcShowCheck" '-FluxTrial -FluxArcShow -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxArcShow complete PASS')
Invoke-FluxCheck "LoadoutCheck" '-FluxTrial -FluxLoadout -UseFixedTimeStep -FPS=60' @('Loadout complete PASS')
Invoke-FluxCheck "Air1Check" '-FluxTrial -FluxWeatherTrial -FluxWeather=1 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWeather complete PASS mode=1 shots=9 zones=15')
Invoke-FluxCheck "Air0Check" '-FluxTrial -FluxWeatherTrial -FluxWeather=0 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWeather complete PASS mode=0 shots=9 zones=15')
Invoke-FluxCheck "Air3Check" '-FluxTrial -FluxWeatherTrial -FluxWeather=3 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWeather complete PASS mode=3 shots=9 zones=15')
Invoke-FluxCheck "SightlineCheck" '-FluxTrial -FluxSightline -UseFixedTimeStep -FPS=60' @('Sightline complete PASS')
Invoke-FluxCheck "AssemblyCheck" '-FluxTrial -FluxRigTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('AssemblyTrial complete PASS legacy=0 views=10 criticals=3')
Invoke-FluxCheck "LegacyCheck" '-FluxTrial -FluxRigTrial -RenderOffscreen -LegacyRigs -UseFixedTimeStep -FPS=60' @('AssemblyTrial complete PASS legacy=1 views=9 criticals=3')
Invoke-FluxCheck "DeckCheck" '-FluxTrial -FluxDeck -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FlightDeck complete PASS operators=60 views=62')
Invoke-FluxCheck "OperatorReviewCheck" '-FluxTrial -FluxDeck -FluxDeckReview -FluxVerifyCrewMedia -RenderOffscreen -UseFixedTimeStep -FPS=60' @('OperatorReview PASS clips=60 media=1', 'FlightDeck complete PASS operators=60 views=65')
Invoke-FluxCheck "RelayfallCheck" '-FluxTrial -FluxTransit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Relayfall complete PASS views=20 lines=4 bolts=16 bypass=4')
Invoke-FluxCheck "TransitLiteCheck" '-FluxTrial -FluxTransit -RenderOffscreen -LiteTransit -UseFixedTimeStep -FPS=60' @('Relayfall complete PASS views=20 lines=4 bolts=16 bypass=4')
Invoke-FluxCheck "SalvageCheck" '-FluxTrial -FluxSalvage -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Salvage complete PASS','SilverRequest complete PASS families=168 marks=3 target=1399 elite=1')
Invoke-FluxCheck "ProofroomCheck" '-FluxTrial -FluxProofroom -UseFixedTimeStep -FPS=60' @('Proofroom complete PASS')
Invoke-FluxCheck "ReceiverCheck" '-FluxTrial -FluxReceiver -UseFixedTimeStep -FPS=60' @('Receiver complete PASS classic=0 views=8')
Invoke-FluxCheck "HeritageCheck" '-FluxTrial -FluxReceiver -ClassicReceivers -UseFixedTimeStep -FPS=60' @('Receiver complete PASS classic=1 views=8')
Invoke-FluxCheck "LightCheck" '-FluxTrial -FluxLightTrial -RenderOffscreen -FluxLightMask=7 -UseFixedTimeStep -FPS=60' @('FluxLight complete PASS mask=7 shots=10')
Invoke-FluxCheck "DriftCheck" '-FluxTrial -FluxDriftWorld -RenderOffscreen -UseFixedTimeStep -FPS=60' @('DriftWorld complete PASS views=16 plates=20')
Invoke-FluxCheck "DriftHuntCheck" '-FluxTrial -FluxDriftHunt -UseFixedTimeStep -FPS=60' @('DriftHunt complete PASS')
Invoke-FluxCheck "OrreryCheck" '-FluxTrial -FluxOrrery -UseFixedTimeStep -FPS=60' @('Orrery complete PASS')
Invoke-FluxCheck "WildhuntCheck" '-FluxTrial -FluxHunt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('HuntTest complete PASS cases=7 views=6','Wildhunt forge PASS assemblies=3 joints=12 poses=756 clear=1','Wildhunt armor PASS contacts=0 scarred=[1-9]\d* stowed=1')
Invoke-FluxCheck "RitualCheck" '-FluxTrial -FluxRitual -UseFixedTimeStep -FPS=60' @('RitualTest complete PASS')
Invoke-FluxCheck "VectorCheck" '-FluxTrial -FluxVector -UseFixedTimeStep -FPS=60' @('Vector complete PASS')
Invoke-FluxCheck "HighlineCheck" '-FluxTrial -FluxHighline -UseFixedTimeStep -FPS=60' @('Highline complete PASS')
Invoke-FluxCheck "HandCheck" '-FluxTrial -FluxHands -UseFixedTimeStep -FPS=60' @('HandTrial complete PASS')
Invoke-FluxCheck "RampCheck" '-FluxTrial -FluxRampTrial -UseFixedTimeStep -FPS=60' @('RampTrial complete PASS')
Invoke-FluxCheck "TempestCheck" '-FluxTrial -FluxTempest -UseFixedTimeStep -FPS=60' @('Tempest complete PASS')
Invoke-FluxCheck "RouteCheck" '-FluxTrial -FluxRunTrial -UseFixedTimeStep -FPS=60' @('RouteTrial complete PASS')
Invoke-FluxCheck "BreaklineCheck" '-FluxTrial -FluxBreakline -UseFixedTimeStep -FPS=60' @('Breakline complete PASS')
Invoke-FluxCheck "ArcCheck" '-FluxTrial -FluxArc -UseFixedTimeStep -FPS=60' @('FluxArc complete PASS')
Invoke-FluxCheck "EclipseCheck" '-FluxEclipse -UseFixedTimeStep -FPS=60' @('Eclipse complete PASS')
Invoke-FluxCheck "FrontierCheck" '-FluxFrontier -UseFixedTimeStep -FPS=60' @('Frontier complete PASS')
Invoke-FluxCheck "ControllerCheck" '-FluxTest -UseFixedTimeStep -FPS=60' @('combat kills=1 ammo=2\d reload=1\.\d+ x=[1-9]','nova defeats=2 recovery=2\.00/2\.00','spells=10\.97 7\.27 equipped=1 spec=1 yaw=[1-9]','retry HP=135\.0 kills=3','complete sector=2')


Invoke-FluxCheck "DistrictCheck" '-FluxExpedition -UseFixedTimeStep -FPS=60' @('Expedition complete PASS')
Invoke-FluxCheck "ExpansionCheck" '-FluxTrial -UseFixedTimeStep -FPS=60' @('FluxTrial complete PASS')
Invoke-FluxCheck "EnduranceCheck" '-FluxTrial -FluxEndurance -UseFixedTimeStep -FPS=60' @('FluxEndurance PASS wave=17 kills=\d+ bosses=4')

Invoke-FluxCheck "SurveyCheck" '-FluxExpedition -FluxSurvey -UseFixedTimeStep -FPS=60' @('FluxSurvey PASS maps=1360 plans=453.*caches=10880 wardens=340 sites=6800')
# Single logical ticket with three fresh serial launches. No save backups or directory cleanup.
function Invoke-ResumeSequence {
    $Only = @() # Local only. The caller already selected the aggregate ticket.
    $key = [guid]::NewGuid().ToString("N").ToUpperInvariant()
    $known = @{}
    $firstLayout = $null
    $firstHash = $null
    $firstPrize = $null
    $record = @()
    $folder = Join-Path $PSScriptRoot "Saved/Verification/Resume-$key"
    try {
        if (Test-Path -LiteralPath $folder) { throw 'Ticket collision' }
        foreach ($stage in 'Writer','Reader','Repair') {
            $name = "Resume$stage" + 'Check'
            $expectedWrites = if ($stage -eq 'Reader') { 0 } elseif ($stage -eq 'Writer') { 2 } else { 1 }
            $pattern = "ResumeTrial $stage complete PASS key=$key pid=(\d+) revision=2 writes=$expectedWrites district=(.+) layout=(-?\d+)"
            $reward = 'ResumeTrial cache PASS gun=(\d+) grade=([2-9]) honor=2 claims=5'
            $checks = @($pattern,$reward)
            if ($stage -eq 'Writer') { $checks += 'ResumeTrial death restart PASS elapsed=2\.\d+ hp=[1-9].* kills=17 claims=5' }
            $before = $failedChecks.Count
            $summary = Invoke-FluxCheck $name "-FluxTrial -FluxResume -FluxResumeStage=$stage -FluxResumeKey=$key -RenderOffscreen" $checks
            if ($failedChecks.Count -ne $before) { throw "$stage failed" }
            $output = Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot "Saved/Verification/$name.log")
            if ($output -match 'ResumeTrial FAILED' -or $output -notmatch $pattern) { throw "Invalid $stage output" }
            $processId = $Matches[1]
            $layout = $Matches[2] + ':' + $Matches[3]
            if ($output -notmatch $reward) { throw "Missing initial cache record $stage" }
            $prize = "$($Matches[1])/$($Matches[2])"
            if ($stage -eq 'Writer') { $firstPrize = $prize }
            if ($firstPrize -cne $prize) { throw "Collected gun or grade changed on $stage" }
            $record += "$stage pid=$processId layout=$layout gun/grade=$prize $summary"
            if ($known.ContainsKey($processId)) { throw "Repeated PID $processId" }
            $known[$processId] = $true
            $odd = (Get-FileHash -LiteralPath (Join-Path $folder 'odd.bin')).Hash
            $length = (Get-Item -LiteralPath (Join-Path $folder 'even.bin')).Length
            if ($stage -eq 'Writer') { $firstLayout = $layout; $firstHash = $odd }
            if ($firstLayout -cne $layout -or $firstHash -cne $odd) { throw "Sector or surviving checkpoint changed during $stage" }
            if (($stage -eq 'Reader' -and $length -ne 1) -or ($stage -ne 'Reader' -and $length -le 1)) { throw "Unexpected file length on $stage" }
        }
        $record += "ResumeCheck passed key=$key layout=$firstLayout gun/grade=$firstPrize"
        $record | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'Saved/Verification/ResumeCheck.log') -Encoding utf8
        Write-Output $record[-1]
    } catch {
        $failedChecks.Add('ResumeCheck')
        Write-Warning "ResumeCheck failed. $_"
    }
}
if (!$Only.Count -or $Only -contains 'ResumeCheck') { Invoke-ResumeSequence }
if ($failedChecks.Count) { throw ("Unreal checks failed on " + ($failedChecks -join ", ")) }
