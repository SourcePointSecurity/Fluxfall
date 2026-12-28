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
    # Keep XInput hardware separate from synthesized sticks and disconnects.
    # Rounds/ObserveController.ps1 deliberately uses the real device instead.
    $argsText = '"{0}\Flux.uproject" -game -Multiprocess -NoGamepad -DisablePlugins=XInputDevice -NullRHI -NoSound -NoLiveCoding -unattended -NoSplash -abslog="{1}" {2}' -f $PSScriptRoot,$log,$Flags
    # The surface trial inspects the compiled Workshop material and linear texture.
    # Give it a real (offscreen) renderer, including the plain-material control.
    if ($Flags -match '(?:^| )-Flux(?:LaunchGate|SurfaceTrial|Starfall|Panorama|Argent|Portraits|PairLens|FieldKit|Impact|Regalia|Journey|Stronghold|SwarmRun|Optics|Furnace|Glasshouse|Garden|SummitDuel|SummitKit|SummitWorld|DungeonReplay|VaultWorld|AuroraArms|AuroraArt|BreezeTrial|Zenith|Vigil|BuildGuide|Rescue|Wayfinder|LightTrial|Cabinet|Tandem|TandemMark|AetherGuard|Tithe|Wake|FieldNotes|Pilgrimage|Motes|BeaconGame|BeaconArt|Signal|Relay|Caravan|CaravanArt|Arsenal|HuntGuide|PetEscort|Roost|PetMenu|BossPact|Brands|ThunderRun|Furnaceback|Rayvolt|Weatherline|BrandCharm|Intaglio|SimpleDrops|Stormfront|ArmoryMouse|Atlas|Breakaway|Draft|Airworks|AfterstormGuns|Armorer|Convergence|Reserve|Traverse|Trailhead|PetPair|Crest|Talent|Sunprint|Court|Cartouche|Prizewind|Spillway|Illuminator|Sunforge|AirGate|Moonsail|MoonsailVisual|Observatory|ObservatoryQuiet|PetMatch|Firefly|Pairings|PassageProof|Spellhand|SignalViews|Loom|RivetArt|MachinedArt|EstuaryPlay|BasinViews|Rehearsal|Patterns|OperaPlay|TheatreViews|Departures|Filigree|FocusHUD|PassagePlay|PassageViews|PassageMetal|RedoubtPlay|WatchViews|RedoubtArt|Stitch|Witness|Compass|Confluence|Windstep|Blindside|Pursuit|ZephyrViews|Gyres|Welcome|Encore|Skyline|Strata)(?: |$)') {
        $argsText = $argsText.Replace('-NullRHI','-windowed -ResX=1280 -ResY=720 -NoVSync')
    }
    if ($IsolatedLogic) {
        if (!$argsText.Contains(' -NullRHI ') -or $Flags -notmatch '(?:^| )-FluxTrial(?: |$)' -or $Flags -match '-FluxResume') {
            throw 'Only non-rendering FluxTrial checks can be delegated.'
        }
        $argsText += ' -UserDir="{0}/" -NoP4' -f $privateRoot.Replace('\','/')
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
        if ($outputText -notmatch $pattern) { throw "Missing result $pattern in $log" }
    }
    Write-Output "$Name passed"
    } catch {
        $failedChecks.Add($Name)
        Write-Warning "$Name failed. $_"
    }
}
Invoke-FluxCheck "AutomationCheck" '-FluxAutomation -ForceLogFlush -ExecCmds="Automation RunTests Flux." -TestExit="Automation Test Queue Empty"' @('Result=\{Success\}.*Flux.Arena.Nav','Result=\{Success\}.*Flux.Arena.DriftPlate','Result=\{Success\}.*Flux.Arcanum.Progression','Result=\{Success\}.*Flux.Progression','Result=\{Success\}.*Flux.Skills','Result=\{Success\}.*Flux.Campaign.Schedule','Result=\{Success\}.*Flux.Loot','Result=\{Success\}.*Flux.Crew.Builds','Result=\{Success\}.*Flux.Arena.DistrictBoss','Result=\{Success\}.*Flux.Ascension','Result=\{Success\}.*Flux.Arena.Elevation','Result=\{Success\}.*Flux.Mastery','Result=\{Success\}.*Flux.Arena.Tactics','Result=\{Success\}.*Flux.EclipseLoot','Result=\{Success\}.*Flux.Arcanum.Progression\}','Result=\{Success\}.*Flux.Arcanum.Reactions','Result=\{Success\}.*Flux.Arcanum.Accounting','Result=\{Success\}.*Flux.Arcanum.SweptContact','Result=\{Success\}.*Flux.Breakline.Timing','Result=\{Success\}.*Flux.BreaklineLoot','Result=\{Success\}.*Flux.Tempest.Progression','Result=\{Success\}.*Flux.Tempest.LegacyAndArrays','Result=\{Success\}.*Flux.Tempest.ClaimBoundaries','Result=\{Success\}.*Flux.Tempest.ResearchAndArmory','Result=\{Success\}.*Flux.Highline.Crew','Result=\{Success\}.*Flux.Highline.Hands','Result=\{Success\}.*Flux.VectorLoot','Result=\{Success\}.*Flux.Vector.Machines','Result=\{Success\}.*Flux.Vector.Ballistics','Result=\{Success\}.*Flux.Wildhunt.Rituals','Result=\{Success\}.*Flux.Drift.Hunts','Result=\{Success\}.*Flux.Proofroom.Score','Result=\{Success\}.*Flux.Proofroom.Lanes','Result=\{Success\}.*Flux.Arena.Relayfall','Result=\{Success\}.*Flux.Salvage.Persistence','Result=\{Success\}.*Flux.Salvage.Routing','Result=\{Success\}.*Flux.Sightline.Radial','Result=\{Success\}.*Flux.Sightline.Response','Result=\{Success\}.*Flux.Arena.Fathom','Result=\{Success\}.*Flux.Loadout.Persistence','Result=\{Success\}.*Flux.Loadout.Roster','Result=\{Success\}.*Flux.Kiln.Catalog','Result=\{Success\}.*Flux.Kiln.Rewards','Result=\{Success\}.*Flux.Kiln.Temper','Result=\{Success\}.*Flux.Kiln.Mechanisms','Result=\{Success\}.*Flux.Kiln.Mechanics','Result=\{Success\}.*Flux.Arena.Undertow','Result=\{Success\}.*Flux.Armor.Persistence','Result=\{Success\}.*Flux.Armor.Effects','Result=\{Success\}.*Flux.Starfall.Intercept','Result=\{Success\}.*Flux.Starfall.Crew','Result=\{Success\}.*Flux.Wardens.Carillon','Result=\{Success\}.*Flux.Carillon.Relics.Persistence','Result=\{Success\}.*Flux.Carillon.Relics.Effects','Result=\{Success\}.*Flux.Movement.Windlass','Result=\{Success\}.*Flux.Slipstream.Paths.Persistence','Result=\{Success\}.*Flux.Slipstream.Clearance','Result=\{Success\}.*Flux.Slipstream.Paths.Windows','Result=\{Success\}.*Flux.Nightglass.Glassworks.Catalog','Result=\{Success\}.*Flux.Nightglass.Glassworks.Contact','Result=\{Success\}.*Flux.Weapons.Nightglass','Result=\{Success\}.*Flux.Longreach.FieldOrders.Policy','Result=\{Success\}.*Flux.Longreach.FieldOrders.Pressure','Result=\{Success\}.*Flux.Arena.Windway','Result=\{Success\}.*Flux.Prismforge.Policy','Result=\{Success\}.*Flux.Prismforge.Persistence','Result=\{Success\}.*Flux.Prismforge.Seats','Result=\{Success\}.*Flux.Wardens.Rootwake','Result=\{Success\}.*Flux.Rootwake.Cultivar.Grafts','Result=\{Success\}.*Flux.Rootwake.Cultivar.Save','Result=\{Success\}.*Flux.Ironwork.Quickdraw.Slots','Result=\{Success\}.*Flux.Ironwork.Quickdraw.Pointer','Result=\{Success\}.*Flux.Operations.Foundry','Result=\{Success\}.*Flux.Ironwork.Service','Result=\{Success\}.*Flux.Lens.Techniques.Profile','Result=\{Success\}.*Flux.Lens.Techniques.Combat','Result=\{Success\}.*Flux.Lens.Sigils','Result=\{Success\}.*Flux.Arena.Whitecap','Result=\{Success\}.*Flux.Whitecap.Soundings.Profile','Result=\{Success\}.*Flux.Whitecap.Soundings.Scan','Result=\{Success\}.*Flux.Lodestar.Arsenal.Catalog','Result=\{Success\}.*Flux.Lodestar.Arsenal.Conduit','Result=\{Success\}.*Flux.Weapons.Lodestar','Result=\{Success\}.*Flux.Lodestar.Art','Result=\{Success\}.*Flux.AI.Doorways','Result=\{Success\}.*Flux.Galleria.Strongbox.Profile','Result=\{Success\}.*Flux.Galleria.Strongbox.Alignment','Result=\{Success\}.*Flux.Afterimage.Builds.Profile','Result=\{Success\}.*Flux.Crew.Afterimage.Combat','Result=\{Success\}.*Flux.Wardens.TitanBeam','Result=\{Success\}.*Flux.Lighthouse.FirstCampaign','Result=\{Success\}.*Flux.Battalion.Motion','Result=\{Success\}.*Flux.Battalion.SupportLine','Result=\{Success\}.*Flux.Battalion.Dossier.Profile','Result=\{Success\}.*Flux.Battalion.Dossier.Navigation','Result=\{Success\}.*Flux.Arena.Railhead','Result=\{Success\}.*Flux.Wardens.Maelstrom','Result=\{Success\}.*Flux.Maelstrom.Spray','Result=\{Success\}.*Flux.Maelstrom.Sockets','Result=\{Success\}.*Flux.Tidepool.Progression','Result=\{Success\}.*Flux.Production.PadRoute','Result=\{Success\}.*Flux.Signal.Discovery','Result=\{Success\}.*Flux.Signal.Controls','Result=\{Success\}.*Flux.Tidepool.Timing','Result=\{Success\}.*Flux.Moonwell.Bonds','Result=\{Success\}.*Flux.Navigation.Breadcrumbs','Result=\{Success\}.*Flux.Breadcrumbs.Mentor','Result=\{Success\}.*Flux.Moonwell.Ribbons','Result=\{Success\}.*Flux.Moonwell.Matrices','Result=\{Success\}.*Flux.Moonwell.Pack','Result=\{Success\}.*Flux.Vanguard.Telegraphs','Result=\{Success\}.*Flux.Vanguard.Sigils','Result=\{Success\}.*Flux.Vanguard.Appointments','Result=\{Success\}.*Flux.Vanguard.Matrices','Result=\{Success\}.*Flux.Brassline.Motions','Result=\{Success\}.*Flux.Weapons.Brassline','Result=\{Success\}.*Flux.Brassline.Arsenal','Result=\{Success\}.*Flux.Skyvault.Circuit','Result=\{Success\}.*Flux.Skyvault.Kites','Result=\{Success\}.*Flux.Arena.Skyvault','Result=\{Success\}.*Flux.Solstice.Effects','Result=\{Success\}.*Flux.Crew.Helio','Result=\{Success\}.*Flux.Solstice.Builds.Profile','Result=\{Success\}.*Flux.Crown.Spells','Result=\{Success\}.*Flux.Crown.Effects','Result=\{Success\}.*Flux.Arcanum.Crown','Result=\{Success\}.*Flux.Arena.Cistern','Result=\{Success\}.*Flux.Cistern.Water','Result=\{Success\}.*Flux.Cistern.Valves','Result=\{Success\}.*Flux.Argent.Vault','Result=\{Success\}.*Flux.Sightline.Focus','Result=\{Success\}.*Flux.Launch.Continuity','Result=\{Success\}.*Flux.Launch.Sustain','Result=\{Success\}.*Flux.Launch.Training','Result=\{Success\}.*Flux.Production.Output','Result=\{Success\}.*Flux.Launch.Cabinet','Result=\{Success\}.*Flux.Heirloom.Honors','Result=\{Success\}.*Flux.Heirloom.Transit','Result=\{Success\}.*Flux.Studio.PortraitMotion','Result=\{Success\}.*Flux.Studio.Contact','Result=\{Success\}.*Flux.Studio.Gunplay','Result=\{Success\}.*Flux.Launch.CombatHUD','Result=\{Success\}.*Flux.Launch.SpellPairs','Result=\{Success\}.*Flux.Studio.Impact','Result=\{Success\}.*Flux.Studio.RailSoles','Result=\{Success\}.*Flux.Combat.BoltPath','Result=\{Success\}.*Flux.Launch.Rejoin','Result=\{Success\}.*Flux.Journey.SeparateProfiles','Result=\{Success\}.*Flux.Outrider.Swarm','Result=\{Success\}.*Flux.Outrider.Stronghold','Result=\{Success\}.*Flux.Journey.Optics','Result=\{Success\}.*Flux.Furnace.Garden','Result=\{Success\}.*Flux.Furnace.Pilots','Result=\{Success\}.*Flux.Arena.Glasshouse','Result=\{Success\}.*Flux.Summit.Duel','Result=\{Success\}.*Flux.Summit.Progress','Result=\{Success\}.*Flux.Arena.Summit','Result=\{Success\}.*Flux.Aurora.Checkpoints','Result=\{Success\}.*Flux.Aurora.ReceiverMotion','Result=\{Success\}.*Flux.Aurora.Mechanics','Result=\{Success\}.*Flux.Aurora.Rewards','Result=\{Success\}.*Flux.Arena.Breeze','Result=\{Success\}.*Flux.Arena.Vaults','Result=\{Success\}.*Flux.Zenith.Ranks','Result=\{Success\}.*Flux.Zenith.ScoredKeeps','Result=\{Success\}.*Flux.Zenith.BuildGuide','Result=\{Success\}.*Flux.Expedition.DeadLetter','Result=\{Success\}.*Flux.Aperture.Wayfinder','Result=\{Success\}.*Flux.Tandem.Stages','Result=\{Success\}.*Flux.Aether.GuardMatrices','Result=\{Success\}.*Flux.Aether.Bursts','Result=\{Success\}.*Flux.Aether.Wakecraft','Result=\{Success\}.*Flux.Expedition.SkyTithe','Result=\{Success\}.*Flux.Aether.Guide','Result=\{Success\}.*Flux.Beacon.Ledger','Result=\{Success\}.*Flux.Beacon.Receiver','Result=\{Success\}.*Flux.Arena.Signal','Result=\{Success\}.*Flux.Rivet.SpellLoom','Result=\{Success\}.*Flux.Rivet.ReceiverMotion','Result=\{Success\}.*Flux.Arena.Estuary','Result=\{Success\}.*Flux.Estuary.Garden','Result=\{Success\}.*Flux.Estuary.Ledger','Result=\{Success\}.*Flux.Rehearsal.Practice','Result=\{Success\}.*Flux.Rehearsal.Semaphore','Result=\{Success\}.*Flux.Palimpsest.Patterns','Result=\{Success\}.*Flux.Opaline.Departures','Result=\{Success\}.*Flux.Opaline.Orchestra','Result=\{Success\}.*Flux.Opaline.Playbill','Result=\{Success\}.*Flux.Arena.Theatre','Result=\{Success\}.*Flux.Filigree.Sets','Result=\{Success\}.*Flux.Filigree.SightFocus','Result=\{Success\}.*Flux.Traverse.Tickets','Result=\{Success\}.*Flux.Passages.Custodians','Result=\{Success\}.*Flux.Arena.Passage','Result=\{Success\}.*Flux.Redoubt.Cadence','Result=\{Success\}.*Flux.Redoubt.Treasury','Result=\{Success\}.*Flux.Redoubt.Machines','Result=\{Success\}.*Flux.Arena.Watch','Result=\{Success\}.*Flux.Prism.TriggerCredit','Result=\{Success\}.*Flux.Prism.Crossstitch','Result=\{Success\}.*Flux.Witness.Optics','Result=\{Success\}.*Flux.Compass.Departures','Result=\{Success\}.*Flux.Confluence.Banking','Result=\{Success\}.*Flux.Windstep.AirControl','Result=\{Success\}.*Flux.Arena.Blindside','Result=\{Success\}.*Flux.Pursuit.Contact','Result=\{Success\}.*Flux.Arena.Zephyr','Result=\{Success\}.*Flux.Zephyr.Receipts','Result=\{Success\}.*Flux.Lighthouse.JourneySwitch','Result=\{Success\}.*Flux.Expedition.Encore.GuardAndSpend','Result=\{Success\}.*Flux.Parallax.Passing')
Invoke-FluxCheck "InsideCheck" '-FluxTrial -FluxInteriors -RenderOffscreen -UseFixedTimeStep -FPS=60' @('InsideTest complete PASS views=24 rooms=25 props=117')
Invoke-FluxCheck "ParallaxCheck" '-FluxTrial -FluxEncore -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Encore complete PASS views=5')
Invoke-FluxCheck "SkylineCheck" '-FluxTrial -FluxSkyline -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Skyline complete PASS classic=0 views=11')
Invoke-FluxCheck "SkylineOldCheck" '-FluxTrial -FluxSkyline -RenderOffscreen -ClassicSkyline -UseFixedTimeStep -FPS=60' @('Skyline complete PASS classic=1 views=11')
Invoke-FluxCheck "StrataCheck" '-FluxTrial -FluxStrata -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Strata complete PASS rooms=4 checks=[0-9]+ views=0 climates=15 classic=0')
Invoke-FluxCheck "StrataOldCheck" '-FluxTrial -FluxStrata -RenderOffscreen -ClassicStrato -UseFixedTimeStep -FPS=60' @('Strata complete PASS rooms=4 checks=[0-9]+ views=0 climates=15 classic=1')
Invoke-FluxCheck "WelcomeCheck" '-FluxTrial -FluxWelcome -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Welcome complete PASS views=9')
Invoke-FluxCheck "ZephyrCheck" '-FluxTrial -FluxZephyrViews -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Zephyr complete PASS maps=12 ramps=[0-9]+ pads=[0-9]+ flights=13 second=1 sections=[0-9]+ views=13')
Invoke-FluxCheck "GyresCheck" '-FluxTrial -FluxGyres -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gyres complete PASS cases=12 checks=[0-9]+ shots=0')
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
Invoke-FluxCheck "RehearsalCheck" '-FluxTrial -FluxRehearsal -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Rehearsal complete PASS checks=[0-9]+ views=0')
Invoke-FluxCheck "RehearsalPlainCheck" '-FluxTrial -FluxRehearsal -RenderOffscreen -ClassicSemaphore -UseFixedTimeStep -FPS=60' @('Rehearsal complete PASS checks=[0-9]+ views=0')
Invoke-FluxCheck "EstuaryCheck" '-FluxTrial -FluxEstuaryPlay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('EstuaryPlay complete PASS guards=21 guardians=3 coils=3')
Invoke-FluxCheck "BasinRouteCheck" '-FluxTrial -FluxBasinViews -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BasinViews complete PASS views=19 .*ramps=11 controller=4 chase=1')
Invoke-FluxCheck "RivetCheck" '-FluxTrial -FluxLoom -RenderOffscreen -UseFixedTimeStep -FPS=60' @('LoomTrial complete PASS')
Invoke-FluxCheck "RivetActionCheck" '-FluxTrial -FluxRivetArt -RenderOffscreen -UseFixedTimeStep -FPS=60' @('RivetArt complete PASS .*families=57 .*frames=20 classic=0')
Invoke-FluxCheck "RivetOldCheck" '-FluxTrial -FluxRivetArt -RenderOffscreen -ClassicAction -UseFixedTimeStep -FPS=60' @('RivetArt complete PASS .*families=57 .*frames=20 classic=1')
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
Invoke-FluxCheck "BrandCharmCheck" '-FluxTrial -FluxBrandCharm -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('BrandCharm complete PASS families=57 checks=[0-9]+ views=6 saves=0')
Invoke-FluxCheck "IntaglioCheck" '-FluxTrial -FluxIntaglio -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Intaglio complete PASS checks=[0-9]+ views=5 receivers=62 peak=4 simple=0 saves=0')
Invoke-FluxCheck "SimpleDropsCheck" '-FluxTrial -FluxIntaglio -SimpleDrops -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Intaglio complete PASS checks=[0-9]+ views=5 receivers=62 peak=0 simple=1 saves=0')
Invoke-FluxCheck "StormfrontCheck" '-FluxTrial -FluxStormfront -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Stormfront PASS fights=2 checks=[0-9]+ views=8 writes=0')
Invoke-FluxCheck "ArmoryMouseCheck" '-FluxTrial -FluxArmoryMouse -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('ArmoryMouse complete PASS checks=[0-9]+ views=6 clicks=[0-9]+ saves=0')
Invoke-FluxCheck "AtlasCheck" '-FluxTrial -FluxAtlas -FluxAtlasSurface -FluxAtlasRidge -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Atlas complete PASS classic=0 weather=2 views=14')
Invoke-FluxCheck "BreakawayCheck" '-FluxTrial -FluxBreakaway -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots -PackAudit' @('Breakaway PASS classic=0 cases=3 checks=\d+ views=6 writes=0')
Invoke-FluxCheck "DraftCheck" '-FluxTrial -FluxDraft -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Draft PASS classic=0 weather=2 stages=3 views=9 fixtures=[0-9]+ checks=[0-9]+ saves=0')
Invoke-FluxCheck "AirworksCheck" '-FluxTrial -FluxAirworks -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Airworks PASS frames=9 classic=0')
Invoke-FluxCheck "AfterstormGunsCheck" '-FluxTrial -FluxAfterstormGuns -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('AfterstormGuns complete PASS views=24 assertions=[0-9]+ classic=0')
Invoke-FluxCheck "ArmorerCheck" '-FluxTrial -FluxArmorer -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Armorer complete PASS checks=[0-9]+ views=15 clicks=[0-9]+ saves=0')
Invoke-FluxCheck "ConvergenceCheck" '-FluxTrial -FluxConvergence -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Convergence PASS fights=3 paid=2 replay=1 abort=1')
Invoke-FluxCheck "ReserveCheck" '-FluxTrial -FluxReserve -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Reserve complete PASS checks=[0-9]+ views=6')
Invoke-FluxCheck "LongExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots' @('Traverse complete PASS districts=8 layouts=8 .* keeps=2 .*saves=0')
Invoke-FluxCheck "TockExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -TraverseCount=16 -TraversePairs -TraversePartner=5 -TraverseOperator=21 -TraverseSetback=2 -TraverseReverse -TraverseInvert' @('Traverse rest wave=2 kills=[1-9]','Traverse defeat wave=2 ','Traverse start wave=2 .*attempt=2 ','Traverse paired wave=','Traverse complete PASS districts=16 layouts=16 .* keeps=4 .*saves=0 invert=1 .*paired=1 .*partner=5 operator=21 setback=2 reverse=1')
Invoke-FluxCheck "NoriExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -TraverseCount=12 -TraversePairs -TraversePartner=3 -TraverseOperator=19 -TraverseSetback=3 -TraverseInvert' @('Traverse rest wave=3 kills=[1-9]','Traverse defeat wave=3 ','Traverse start wave=3 .*attempt=2 ','Traverse paired wave=','Traverse complete PASS districts=12 layouts=12 .* keeps=3 .*saves=0 invert=1 .*paired=1 .*partner=3 operator=19 setback=3 reverse=0')
Invoke-FluxCheck "CirrusExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -TraverseCount=12 -TraversePairs -TraversePartner=4 -TraverseOperator=20 -TraverseSetback=5 -TraverseReverse' @('Traverse rest wave=5 kills=[1-9]','Traverse defeat wave=5 ','Traverse start wave=5 .*attempt=2 ','Traverse paired wave=','Traverse complete PASS districts=12 layouts=12 .* keeps=3 .*saves=0 invert=0 .*paired=1 .*partner=4 operator=20 setback=5 reverse=1')
Invoke-FluxCheck "GasketExpeditionCheck" '-FluxTrial -FluxTraverse -RenderOffscreen -UseFixedTimeStep -FPS=30 -TraverseCount=12 -TraversePairs -TraversePartner=2 -TraverseOperator=18 -TraverseSetback=6' @('Traverse rest wave=6 kills=[1-9]','Traverse defeat wave=6 ','Traverse start wave=6 .*attempt=2 ','Traverse paired wave=','Traverse complete PASS districts=12 layouts=12 .* keeps=3 .*saves=0 invert=0 .*paired=1 .*partner=2 operator=18 setback=6 reverse=0')
Invoke-FluxCheck "TrailheadCheck" '-FluxTrial -FluxTrailhead -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('Trailhead complete PASS checks=40 views=7')
Invoke-FluxCheck "PetPairCheck" '-FluxTrial -FluxPetPair -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots' @('PetPair complete PASS checks=[0-9]+ views=8 pets=5 abilities=15 saves=0')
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
Invoke-FluxCheck "OutriderCheck" '-FluxTrial -FluxJourney -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Journey complete PASS modes=3 views=11')
Invoke-FluxCheck "StrongholdCheck" '-FluxTrial -FluxStronghold -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Stronghold complete PASS checks=40 views=0')
Invoke-FluxCheck "SwarmRunCheck" '-FluxTrial -FluxSwarmRun -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SwarmRun complete PASS')
Invoke-FluxCheck "OpticsCheck" '-FluxTrial -FluxOptics -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Optics complete PASS legacy=0 families=57 powers=114 fired=3 views=24')
Invoke-FluxCheck "OldOpticsCheck" '-FluxTrial -FluxOptics -ClassicSights -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Optics complete PASS legacy=1 families=57 powers=114 fired=3 views=24')
Invoke-FluxCheck "LaunchCheck" '-FluxTrial -FluxPairLens -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PairLens complete PASS views=0')
Invoke-FluxCheck "LaunchGateCheck" '-FluxTrial -FluxLaunchGate -RenderOffscreen -UseFixedTimeStep -FPS=60' @('LaunchGate complete PASS')
Invoke-FluxCheck "PadJourneyCheck" '-FluxTrial -FluxPadJourney -RenderOffscreen -UseFixedTimeStep -FPS=60' @('PadJourney complete PASS checks=25')
Invoke-FluxCheck "RegaliaCheck" '-FluxTrial -FluxRegalia -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Regalia complete PASS classic=0 views=15')
Invoke-FluxCheck "OldRegaliaCheck" '-FluxTrial -FluxRegalia -ClassicRegalia -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Regalia complete PASS classic=1 views=15')
Invoke-FluxCheck "ImpactCheck" '-FluxTrial -FluxImpact -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Impact complete PASS legacy=0')
Invoke-FluxCheck "OldImpactCheck" '-FluxTrial -FluxImpact -ClassicImpact -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Impact complete PASS legacy=1')
Invoke-FluxCheck "BoltPathCheck" '-FluxTrial -FluxBoltPath -RenderOffscreen -UseFixedTimeStep -FPS=60' @('BoltPath complete PASS')
Invoke-FluxCheck "UpgradeCheck" '-FluxTrial -FluxUpgrade' @('FluxUpgrade complete PASS copies=0 modes=3 slots=6 propertyComparisons=[1-9]\d* recoveries=3')
Invoke-FluxCheck "RelayCheck" '-FluxTrial -FluxRelay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxRelay complete PASS checks=\d+ slots=2 losses=3 recovered=3','FluxRelay OK fresh fire on replacement','FluxRelay OK standby cannot hide active pad loss','FluxRelay OK disconnect protects automatic restart','FluxRelay OK reconnected A cannot confirm exit')
Invoke-FluxCheck "ExitReplayCheck" '-FluxTrial -FluxExitReplay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxExitReplay settings persisted across cache reload','FluxExitReplay complete PASS dispatching desktop exit')
Invoke-FluxCheck "SurgeCheck" '-FluxTrial -FluxSurge -RenderOffscreen -UseFixedTimeStep -FPS=30' @('FluxSurge complete PASS maps=30')
Invoke-FluxCheck "OpeningCheck" '-FluxTrial -FluxOpening -RenderOffscreen -UseFixedTimeStep -FPS=30' @('FluxOpening complete PASS maps=60')
Invoke-FluxCheck "SignalCheck" '-FluxTrial -FluxSignal -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxSignal complete PASS checks=\d+ losses=3 recovered=2','FluxSignal OK small inverted stick','FluxSignal OK unchanged player and combat','FluxSignal OK normal upward look')
Invoke-FluxCheck "RejoinCheck" '-FluxTrial -FluxRejoin -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Rejoin complete PASS checks=26 interruptions=6')
Invoke-FluxCheck "FieldKitCheck" '-FluxTrial -FluxFieldKit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FieldKit complete PASS classic=0 views=5')
Invoke-FluxCheck "OldFieldKitCheck" '-FluxTrial -FluxFieldKit -ClassicFieldKit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FieldKit complete PASS classic=1 views=5')
Invoke-FluxCheck "StudioCheck" '-FluxTrial -FluxPortraits -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Portraits complete PASS operators=22 classic=0')
Invoke-FluxCheck "OldStudioCheck" '-FluxTrial -FluxPortraits -ClassicPortraits -ClassicLacquer -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Portraits complete PASS operators=22 classic=1')
Invoke-FluxCheck "MotionCheck" '-FluxTrial -FluxMotionAudit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('MotionAudit complete PASS classic=0')
Invoke-FluxCheck "OldMotionCheck" '-FluxTrial -FluxMotionAudit -ClassicCombatMotion -RenderOffscreen -UseFixedTimeStep -FPS=60' @('MotionAudit complete PASS classic=1')
Invoke-FluxCheck "GunplayCheck" '-FluxTrial -FluxGunplay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gunplay complete PASS classic=0')
Invoke-FluxCheck "OldGunplayCheck" '-FluxTrial -FluxGunplay -ClassicGunplay -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Gunplay complete PASS classic=1')
Invoke-FluxCheck "ConcourseCheck" '-FluxTrial -FluxConcourse -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Concourse complete PASS classic=0 frames=16')
Invoke-FluxCheck "OldConcourseCheck" '-FluxTrial -FluxConcourse -ClassicConcourse -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Concourse complete PASS classic=1 frames=16')
Invoke-FluxCheck "PlazaCheck" '-FluxTrial -FluxHorizon -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Horizon complete PASS classic=0 views=17')
Invoke-FluxCheck "OldHorizonCheck" '-FluxTrial -FluxHorizon -ClassicHorizonKit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Horizon complete PASS classic=1 views=17')
Invoke-FluxCheck "CombatHUDCheck" '-FluxTrial -FluxCombatHUD -RenderOffscreen -UseFixedTimeStep -FPS=60' @('CombatHUD complete PASS')
Invoke-FluxCheck "LacquerCheck" '-FluxTrial -FluxSurfaceTrial -FluxCoats -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SurfaceTrial complete PASS rigs=57 views=15 plain=0')
Invoke-FluxCheck "OldLacquerCheck" '-FluxTrial -FluxSurfaceTrial -ClassicLacquer -FluxCoats -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SurfaceTrial complete PASS rigs=57 views=15 plain=0')
Invoke-FluxCheck "HeirloomCheck" '-FluxTrial -FluxHeirloom -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Heirloom complete PASS classic=0')
Invoke-FluxCheck "OldChestCheck" '-FluxTrial -FluxHeirloom -RenderOffscreen -ClassicChest -UseFixedTimeStep -FPS=60' @('Heirloom complete PASS classic=1')
Invoke-FluxCheck "OptionsCheck" '-FluxTrial -FluxCabinet -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Cabinet complete PASS')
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
Invoke-FluxCheck "VanguardCheck" '-FluxTrial -FluxVanguard -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Vanguard complete PASS mode=active')
Invoke-FluxCheck "ClassicPatrolCheck" '-FluxTrial -FluxVanguard -RenderOffscreen -ClassicPatrol -UseFixedTimeStep -FPS=60' @('Vanguard complete PASS mode=classic')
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
Invoke-FluxCheck "MountsCheck" '-FluxTrial -FluxMounts -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Mounts complete PASS legacy=0 families=57 slides=4 views=12')
Invoke-FluxCheck "OldMountsCheck" '-FluxTrial -FluxMounts -RenderOffscreen -ClassicReceivers -UseFixedTimeStep -FPS=60' @('Mounts complete PASS legacy=1 families=57 slides=3 views=12')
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
Invoke-FluxCheck "PathsCheck" '-FluxTrial -FluxPaths -UseFixedTimeStep -FPS=60' @('Paths complete PASS')
Invoke-FluxCheck "CarillonCheck" '-FluxTrial -FluxCarillon -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Carillon complete PASS shots=10')
Invoke-FluxCheck "RelicsCheck" '-FluxTrial -FluxRelics -UseFixedTimeStep -FPS=60' @('Relics complete PASS')
Invoke-FluxCheck "StarfallCheck" '-FluxTrial -FluxStarfall -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Starfall complete PASS simple=0 views=9')
Invoke-FluxCheck "SimpleCheck" '-FluxTrial -FluxStarfall -RenderOffscreen -SimpleSigils -UseFixedTimeStep -FPS=60' @('Starfall complete PASS simple=1 views=9')
Invoke-FluxCheck "UndertowCheck" '-FluxTrial -FluxUndertow -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxUndertow complete PASS plans=8 halls=16 doors=96 sprints=8 absorbed=32 controls=8 interrupts=8 views=40')
Invoke-FluxCheck "ArmorCheck" '-FluxTrial -FluxArmor -UseFixedTimeStep -FPS=60' @('Armor complete PASS')
Invoke-FluxCheck "TailorCheck" '-FluxTrial -FluxTailor -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Tailor complete PASS views=14')
Invoke-FluxCheck "KilnCheck" '-FluxTrial -FluxKiln -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Kiln complete PASS scenes=12 frames=10')
Invoke-FluxCheck "GrainCheck" '-FluxTrial -FluxSurfaceTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('SurfaceTrial complete PASS rigs=57 views=15 plain=0')
Invoke-FluxCheck "PlainCheck" '-FluxTrial -FluxSurfaceTrial -RenderOffscreen -NoSurfaceFinish -UseFixedTimeStep -FPS=60' @('SurfaceTrial complete PASS rigs=57 views=15 plain=1')
Invoke-FluxCheck "FathomCheck" '-FluxTrial -FluxWeatherTrial -FluxWeather=2 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWeather complete PASS mode=2 shots=9 zones=15')
Invoke-FluxCheck "ArcShowCheck" '-FluxTrial -FluxArcShow -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxArcShow complete PASS')
Invoke-FluxCheck "LoadoutCheck" '-FluxTrial -FluxLoadout -UseFixedTimeStep -FPS=60' @('Loadout complete PASS')
Invoke-FluxCheck "Air1Check" '-FluxTrial -FluxWeatherTrial -FluxWeather=1 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWeather complete PASS mode=1 shots=9 zones=15')
Invoke-FluxCheck "Air0Check" '-FluxTrial -FluxWeatherTrial -FluxWeather=0 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWeather complete PASS mode=0 shots=9 zones=15')
Invoke-FluxCheck "Air3Check" '-FluxTrial -FluxWeatherTrial -FluxWeather=3 -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FluxWeather complete PASS mode=3 shots=9 zones=15')
Invoke-FluxCheck "SightlineCheck" '-FluxTrial -FluxSightline -UseFixedTimeStep -FPS=60' @('Sightline complete PASS')
Invoke-FluxCheck "AssemblyCheck" '-FluxTrial -FluxRigTrial -RenderOffscreen -UseFixedTimeStep -FPS=60' @('AssemblyTrial complete PASS legacy=0 views=10 criticals=3')
Invoke-FluxCheck "LegacyCheck" '-FluxTrial -FluxRigTrial -RenderOffscreen -LegacyRigs -UseFixedTimeStep -FPS=60' @('AssemblyTrial complete PASS legacy=1 views=9 criticals=3')
Invoke-FluxCheck "DeckCheck" '-FluxTrial -FluxDeck -RenderOffscreen -UseFixedTimeStep -FPS=60' @('FlightDeck complete PASS operators=22 views=24')
Invoke-FluxCheck "RelayfallCheck" '-FluxTrial -FluxTransit -RenderOffscreen -UseFixedTimeStep -FPS=60' @('Relayfall complete PASS views=20 lines=4 bolts=16 bypass=4')
Invoke-FluxCheck "TransitLiteCheck" '-FluxTrial -FluxTransit -RenderOffscreen -LiteTransit -UseFixedTimeStep -FPS=60' @('Relayfall complete PASS views=20 lines=4 bolts=16 bypass=4')
Invoke-FluxCheck "SalvageCheck" '-FluxTrial -FluxSalvage -UseFixedTimeStep -FPS=60' @('Salvage complete PASS')
Invoke-FluxCheck "ProofroomCheck" '-FluxTrial -FluxProofroom -UseFixedTimeStep -FPS=60' @('Proofroom complete PASS')
Invoke-FluxCheck "ReceiverCheck" '-FluxTrial -FluxReceiver -UseFixedTimeStep -FPS=60' @('Receiver complete PASS classic=0 views=8')
Invoke-FluxCheck "HeritageCheck" '-FluxTrial -FluxReceiver -ClassicReceivers -UseFixedTimeStep -FPS=60' @('Receiver complete PASS classic=1 views=8')
Invoke-FluxCheck "LightCheck" '-FluxTrial -FluxLightTrial -RenderOffscreen -FluxLightMask=7 -UseFixedTimeStep -FPS=60' @('FluxLight complete PASS mask=7 shots=10')
Invoke-FluxCheck "DriftCheck" '-FluxTrial -FluxDriftWorld -RenderOffscreen -UseFixedTimeStep -FPS=60' @('DriftWorld complete PASS views=16 plates=20')
Invoke-FluxCheck "DriftHuntCheck" '-FluxTrial -FluxDriftHunt -UseFixedTimeStep -FPS=60' @('DriftHunt complete PASS')
Invoke-FluxCheck "OrreryCheck" '-FluxTrial -FluxOrrery -UseFixedTimeStep -FPS=60' @('Orrery complete PASS')
Invoke-FluxCheck "WildhuntCheck" '-FluxTrial -FluxHunt -UseFixedTimeStep -FPS=60' @('HuntTest complete PASS cases=7')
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

Invoke-FluxCheck "SurveyCheck" '-FluxExpedition -FluxSurvey -UseFixedTimeStep -FPS=60' @('FluxSurvey PASS maps=1296 plans=165.*caches=10368 wardens=324 sites=6480')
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
