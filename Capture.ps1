param([string[]]$OnlyShot=@(),[ValidateSet(720,768,800,900,1080,1200,1440,2160)][int]$ReviewHeight=720,[ValidateRange(0,4096)][int]$ReviewWidth=0,[switch]$DistrictOnly,[switch]$GalleryOnly,[switch]$FrontierOnly,[switch]$EclipseOnly,[switch]$ArcOnly,[switch]$BreaklineOnly,[switch]$TempestOnly,[switch]$HighlineOnly,[switch]$VectorOnly,[switch]$WildhuntOnly,[switch]$DriftOnly,[switch]$ProofroomOnly,[switch]$RelayfallOnly,[switch]$SightlineOnly,[switch]$FathomOnly,[switch]$KilnOnly,[switch]$UndertowOnly,[switch]$StarfallOnly,[switch]$CarillonOnly,[switch]$SlipstreamOnly,[switch]$NightglassOnly,[switch]$LongreachOnly,[switch]$PrismforgeOnly,[switch]$RootwakeOnly,[switch]$IronworkOnly,[switch]$LensOnly,[switch]$WhitecapOnly,[switch]$LodestarOnly,[switch]$GalleriaOnly,[switch]$AfterimageOnly,[switch]$BreakwaterOnly,[switch]$PathfinderOnly,[switch]$CrosswindOnly,[switch]$SolariumOnly,[switch]$HeadwaterOnly,[switch]$HeirloomOnly,[switch]$StudioOnly,[switch]$LaunchOnly,[switch]$OutriderOnly,[switch]$FurnaceOnly,[switch]$SummitOnly,[switch]$AuroraOnly,[switch]$ZenithOnly,[switch]$ApertureOnly,[switch]$TandemOnly,[switch]$AetherOnly,[switch]$BeaconOnly,[switch]$RivetOnly,[switch]$EstuaryOnly,[switch]$RehearsalOnly,[switch]$PalimpsestOnly,[switch]$OpalineOnly,[switch]$FiligreeOnly,[switch]$TraverseOnly,[switch]$RedoubtOnly,[switch]$PrismOnly,[switch]$CompassOnly,[switch]$ConfluenceOnly,[switch]$WindstepOnly,[switch]$VantageOnly,[switch]$ZephyrOnly,[switch]$WelcomeOnly,[switch]$ParallaxOnly)
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
$standardWidth = [int]($ReviewHeight * 16 / 9)
if (!$ReviewWidth) { $ReviewWidth = $standardWidth }
if ($ReviewWidth -lt 960 -or ($ReviewWidth / $ReviewHeight) -lt 1.24 -or ($ReviewWidth / $ReviewHeight) -gt 2.50) {
    throw 'Use a viewport between 5:4 and 5:2 with a width of at least 960.'
}
$work = Join-Path $PSScriptRoot 'Saved'
$location = ''
if ($ReviewHeight -ne 720 -or $ReviewWidth -ne 1280) {
    if (!($PSBoundParameters.Keys | Where-Object { $_.EndsWith('Only') })) {
        throw 'Select a section with a switch such as -BreakwaterOnly for a review.'
    }
    $suffix = if ($ReviewWidth -eq $standardWidth) { "$ReviewHeight" } else { "${ReviewWidth}x$ReviewHeight" }
    $isolated = Join-Path $work "Review$suffix"
    $work = Join-Path $isolated 'Saved'
    $location = ' -UserDir="{0}/"' -f $isolated.Replace('\','/')
}
New-Item -ItemType Directory -Force (Join-Path $work 'Verification') | Out-Null
$engine = "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
function Invoke-FluxCapture([string]$Id, [string]$Flags, [string[]]$Files) {
    if ($OnlyShot.Count -and $OnlyShot -notcontains $Id) {return}
    $log = Join-Path $work "Verification/$Id.log"
    $argsText = '"{0}\Flux.uproject" -game -Multiprocess -NoGamepad -DisablePlugins=XInputDevice -unattended -NoSplash -UseFixedTimeStep -FPS=60 -windowed -ResX={3} -ResY={4} -RenderOffscreen -NoSound -NoLiveCoding -abslog="{1}" {2}' -f $PSScriptRoot,$log,$Flags,$reviewWidth,$ReviewHeight
    if ($Id -eq 'FirstLightShots') { $argsText = $argsText.Replace('-FPS=60','-FPS=30') }
    $argsText += $location
    $start = Get-Date
    $process = Start-Process -WindowStyle Hidden -FilePath $engine -ArgumentList $argsText -PassThru
    $process.WaitForExit()
    $process.Refresh()
    if ($process.ExitCode -ne 0) { throw "Unreal exited with $($process.ExitCode). See $log" }
    $outputText = Get-Content -LiteralPath $log -Raw
    if ($outputText -notmatch "complete PASS" -or $outputText -match "Ensure condition failed|Fatal error:|mesh .* : 0 sections|Failed to compile Material|doesn.t have a valid ShaderMap|LogNiagara: Error:|LogShaderCompilers: Error:|MaterialShaderMap is null") { throw "Capture failed in $log" }
    foreach ($file in $Files){
        $shot = Get-Item -LiteralPath (Join-Path $work "Screenshots/$file.png")
        $reader = [System.IO.File]::OpenRead($shot.FullName)
        try {
            $header = New-Object byte[] 24
            if ($reader.Read($header,0,24) -ne 24) { throw "Truncated image for $file" }
            $size = ([int]$header[18] * 256 + [int]$header[19]),([int]$header[22] * 256 + [int]$header[23])
            if ($header[0] -ne 137 -or $size[0] -ne $reviewWidth -or $size[1] -ne $ReviewHeight) {
                throw "Bad capture dimensions for $file. Found $($size[0]) by $($size[1])."
            }
        } finally { $reader.Dispose() }
        if ($shot.LastWriteTime -lt $start) { throw "Missing fresh screenshot for $file" }
    }
    Write-Output "$Id passed"
}
if ($TempestOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "TempestShots" "-FluxTrial -FluxTempest -FluxShots" @("TempestSchedule","TempestBounty","TempestLower","TempestResearch","TempestWorkshop","TempestCarapace","TempestRam","TempestCore","TempestCrosscut","TempestNimbus","TempestInterrupt","TempestBolts","TempestCrown","TempestFront","TempestMap","TempestFork","TempestPad")
    if($TempestOnly){return}
}
if ($HighlineOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "HighlineShots" "-FluxTrial -FluxHighline -FluxShots" @("HighlineTern","HighlineTernBuild","HighlineLift","HighlineLanding","HighlineBriar","HighlineBriarBuild","HighlineKite","HighlineShock","HighlineShell")
    Invoke-FluxCapture "HandShots" "-FluxTrial -FluxHands -FluxShots" @("GripTern","GripTrigger","GripRelease","GripInsert","GripHeal","GripNova","GripBriar")
    Invoke-FluxCapture "VistaShots" "-FluxTrial -FluxVista -FluxShots" @("Highline32Overview","Highline32Approach","Highline32Deck","Highline33Overview","Highline33Approach","Highline33Deck","Highline34Overview","Highline34Approach","Highline34Deck","Highline35Overview","Highline35Approach","Highline35Deck")
    if($HighlineOnly){return}
}
if ($VectorOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "VectorShots" "-FluxTrial -FluxVector -FluxShots" @("VectorRecurve","VectorRampart","VectorCharge","VectorDynamo","VectorSkipper","VectorPins")
    Invoke-FluxCapture "InsideShots" "-FluxTrial -FluxInteriors -FluxShots" @("Vector24Street","Vector24Inside","Vector24Detail","Vector25Street","Vector25Inside","Vector25Detail","Vector26Street","Vector26Inside","Vector26Detail","Vector27Street","Vector27Inside","Vector27Detail","Vector28Street","Vector28Inside","Vector28Detail","Vector29Street","Vector29Inside","Vector29Detail","Vector30Street","Vector30Inside","Vector30Detail","Vector31Street","Vector31Inside","Vector31Detail")
    if($VectorOnly){return}
}
if ($WildhuntOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "WildhuntShots" "-FluxTrial -FluxHunt -FluxShots" @("HuntPrismTell","HuntPrismRelease","HuntWeevilTell","HuntWeevilRelease","HuntSentryTell","HuntSentryRelease")
    Invoke-FluxCapture "RitualShots" "-FluxTrial -FluxRitual -FluxShots" @("RitualTrack","RitualEarned","RitualLoadout","RitualPanel","RitualFork","RitualStar","RitualTrap","RitualBurst","RitualSquall","RitualSwap","RitualWolf","RitualBell")
    Invoke-FluxCapture "PlainShots" "-FluxTrial -FluxSurfaceTrial -NoSurfaceFinish -FluxShots" @("Plain00","Plain06","Plain19","Plain26","Plain28","Plain29","Plain30","Plain31","Plain32","Plain33","Plain34","Plain35","Plain36","Plain37","Plain38")
    Invoke-FluxCapture "GrainShots" "-FluxTrial -FluxSurfaceTrial -FluxShots" @("Grain00","Grain06","Grain19","Grain26","Grain28","Grain29","Grain30","Grain31","Grain32","Grain33","Grain34","Grain35","Grain36","Grain37","Grain38")
    if($WildhuntOnly){return}
}
if ($DriftOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "DriftShots" "-FluxTrial -FluxDriftWorld -FluxShots" @("Drift36Approach","Drift36Raised","Drift36Station","Drift36Inside","Drift37Approach","Drift37Raised","Drift37Station","Drift37Inside","Drift38Approach","Drift38Raised","Drift38Station","Drift38Inside","Drift39Approach","Drift39Raised","Drift39Station","Drift39Inside")
    Invoke-FluxCapture "OrreryShots" "-FluxTrial -FluxOrrery -FluxShots" @("OrreryApproach","OrreryCrossfire","OrreryFan","OrreryTell","OrreryHorizon","OrreryOrbit","OrreryGlint","OrreryBroken")
    Invoke-FluxCapture "TrailShots" "-FluxTrial -FluxDriftHunt -FluxShots" @("TrailMark","TrailMap","TrailBrief","TrailGold")
    if($DriftOnly){return}
}
if ($ProofroomOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "ProofroomShots" "-FluxTrial -FluxProofroom -FluxShots" @("ProofEntry","ProofDesk","ProofRange","ProofCompare","ProofCluster")
    Invoke-FluxCapture "Light0Shots" "-FluxTrial -FluxLightTrial -FluxLightMask=0 -FluxShots" @("Light0Snow","Light0Relay","Light0Nimbus","Light0Core","Light0Plant","Light0Wall","Light0Copper","Light0Skyline","Light0Night","Light0Overlook")
    Invoke-FluxCapture "Light1Shots" "-FluxTrial -FluxLightTrial -FluxLightMask=1 -FluxShots" @("Light1Snow","Light1Relay","Light1Nimbus","Light1Core","Light1Plant","Light1Wall","Light1Copper","Light1Skyline","Light1Night","Light1Overlook")
    Invoke-FluxCapture "Light2Shots" "-FluxTrial -FluxLightTrial -FluxLightMask=2 -FluxShots" @("Light2Snow","Light2Relay","Light2Nimbus","Light2Core","Light2Plant","Light2Wall","Light2Copper","Light2Skyline","Light2Night","Light2Overlook")
    Invoke-FluxCapture "Light4Shots" "-FluxTrial -FluxLightTrial -FluxLightMask=4 -FluxShots" @("Light4Snow","Light4Relay","Light4Nimbus","Light4Core","Light4Plant","Light4Wall","Light4Copper","Light4Skyline","Light4Night","Light4Overlook")
    Invoke-FluxCapture "Light7Shots" "-FluxTrial -FluxLightTrial -FluxLightMask=7 -FluxShots" @("Light7Snow","Light7Relay","Light7Nimbus","Light7Core","Light7Plant","Light7Wall","Light7Copper","Light7Skyline","Light7Night","Light7Overlook")
    Invoke-FluxCapture "ReceiverShots" "-FluxTrial -FluxReceiver -FluxShots" @("ReceiverKestrel","ReceiverImpact","ReceiverAim","ReceiverCourier","ReceiverLock","ReceiverExchange","ReceiverChamber","ReceiverSight")
    Invoke-FluxCapture "HeritageShots" "-FluxTrial -FluxReceiver -ClassicReceivers -FluxShots" @("HeritageKestrel","HeritageImpact","HeritageAim","HeritageCourier","HeritageLock","HeritageExchange","HeritageChamber","HeritageSight")
    if($ProofroomOnly){return}
}
if ($RelayfallOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "RelayfallShots" "-FluxTrial -FluxTransit -FluxShots" @("Relay40Approach","Relay40Shield","Relay40Station","Relay40Turn","Relay40Inside","Relay41Approach","Relay41Shield","Relay41Station","Relay41Turn","Relay41Inside","Relay42Approach","Relay42Shield","Relay42Station","Relay42Turn","Relay42Inside","Relay43Approach","Relay43Shield","Relay43Station","Relay43Turn","Relay43Inside")
    Invoke-FluxCapture "SalvageShots" "-FluxTrial -FluxSalvage -FluxShots" @("SalvageGuide","SalvageOffer","SalvageReserve","SalvageReceipt","SalvageVeteran")
    Invoke-FluxCapture "TransitLiteShots" "-FluxTrial -FluxTransit -LiteTransit -FluxShots" @("Lite40Approach","Lite40Shield","Lite40Station","Lite40Turn","Lite40Inside","Lite41Approach","Lite41Shield","Lite41Station","Lite41Turn","Lite41Inside","Lite42Approach","Lite42Shield","Lite42Station","Lite42Turn","Lite42Inside","Lite43Approach","Lite43Shield","Lite43Station","Lite43Turn","Lite43Inside")
    if($RelayfallOnly){return}
}
if ($SightlineOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "SightlineShots" "-FluxTrial -FluxSightline -FluxShots" @("SightlineClassic","SightlineLab","SightlineAim")
    Invoke-FluxCapture "AssemblyShots" "-FluxTrial -FluxRigTrial -FluxShots" @("RigVanguardRun","RigVanguardWind","RigVanguardStrike","RigLancerRun","RigLancerWind","RigLancerStrike","RigBulwarkRun","RigBulwarkWind","RigBulwarkStrike","RigFormation")
    Invoke-FluxCapture "LegacyShots" "-FluxTrial -FluxRigTrial -LegacyRigs -FluxShots" @("LegacyVanguardRun","LegacyVanguardWind","LegacyVanguardStrike","LegacyLancerRun","LegacyLancerWind","LegacyLancerStrike","LegacyBulwarkRun","LegacyBulwarkWind","LegacyBulwarkStrike")
    Invoke-FluxCapture "DeckShots" "-FluxTrial -FluxDeck -FluxShots" @("DeckVEGA","DeckMOSS","DeckLUX","DeckFLINT","DeckNYX","DeckSOL","DeckROOK","DeckIRIS","DeckTERN","DeckBRIAR","DeckLYRA","DeckBERYL","DeckECHO","DeckFERRIS","DeckKORA","DeckVALE","DeckDetail","DeckDeployed")
    if($SightlineOnly){return}
}
if ($FathomOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "FathomShots" "-FluxTrial -FluxWeatherTrial -FluxWeather=2 -FluxShots" @("Weather2Snow","Weather2Relay","Weather2Copper","Weather2Spore","Weather2Storm","Weather2Ripples","Weather2Door","Weather2Interior","Weather2Shelter")
    Invoke-FluxCapture "ArcShowShots" "-FluxTrial -FluxArcShow -FluxShots" @("FathomVoltPalm","FathomVoltWorld","FathomPyrePalm","FathomPyreWorld","FathomRimePalm","FathomRimeWorld","FathomPackPalm","FathomPackWorld","FathomUndertidePalm","FathomMoonGatePalm")
    Invoke-FluxCapture "LoadoutShots" "-FluxTrial -FluxLoadout -FluxShots" @("LoadoutCompare","LoadoutRanks","LoadoutReplace","LoadoutBlocked","LoadoutCrew")
    Invoke-FluxCapture "Air1Shots" "-FluxTrial -FluxWeatherTrial -FluxWeather=1 -FluxShots" @("Weather1Snow","Weather1Relay","Weather1Copper","Weather1Spore","Weather1Storm","Weather1Ripples","Weather1Door","Weather1Interior","Weather1Shelter")
    Invoke-FluxCapture "Air0Shots" "-FluxTrial -FluxWeatherTrial -FluxWeather=0 -FluxShots" @("Weather0Snow","Weather0Relay","Weather0Copper","Weather0Spore","Weather0Storm","Weather0Ripples","Weather0Door","Weather0Interior","Weather0Shelter")
    Invoke-FluxCapture "Air3Shots" "-FluxTrial -FluxWeatherTrial -FluxWeather=3 -FluxShots" @("Weather3Snow","Weather3Relay","Weather3Copper","Weather3Spore","Weather3Storm","Weather3Ripples","Weather3Door","Weather3Interior","Weather3Shelter")
    if($FathomOnly){return}
}
if ($KilnOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "KilnShots" "-FluxTrial -FluxKiln -FluxShots" @("KilnBeat","KilnMeter","KilnLock","KilnBelt","KilnFans","KilnChoke","KilnTriple","KilnPitch","KilnFuse","KilnCarry")
    if($KilnOnly){return}
}
if ($UndertowOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "UndertowShots" "-FluxTrial -FluxUndertow -FluxShots" @("Undertow44Charge","Undertow44Lane","Undertow44Drive","Undertow44Relief","Undertow44Roof","Undertow45Charge","Undertow45Lane","Undertow45Drive","Undertow45Relief","Undertow45Roof","Undertow46Charge","Undertow46Lane","Undertow46Drive","Undertow46Relief","Undertow46Roof","Undertow47Charge","Undertow47Lane","Undertow47Drive","Undertow47Relief","Undertow47Roof","Undertow48Charge","Undertow48Lane","Undertow48Drive","Undertow48Relief","Undertow48Roof","Undertow49Charge","Undertow49Lane","Undertow49Drive","Undertow49Relief","Undertow49Roof","Undertow50Charge","Undertow50Lane","Undertow50Drive","Undertow50Relief","Undertow50Roof","Undertow51Charge","Undertow51Lane","Undertow51Drive","Undertow51Relief","Undertow51Roof")
    Invoke-FluxCapture "ArmorShots" "-FluxTrial -FluxArmor -FluxShots" @("ArmorQuote","ArmorSkiff","ArmorDash","ArmorCompare","ArmorLantern","ArmorBrace","ArmorDelivery")
    Invoke-FluxCapture "TailorShots" "-FluxTrial -FluxTailor -FluxShots" @("TailorTitle","TailorPlate1","TailorWear1","TailorPlate2","TailorWear2","TailorPlate3","TailorWear3","TailorPlate4","TailorWear4","TailorPlate5","TailorWear5","TailorPlate6","TailorWear6","TailorRack")
    if($UndertowOnly){return}
}
if ($StarfallOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "StarfallShots" "-FluxTrial -FluxStarfall -FluxShots" @("StarLoom","StarMarks","StarVolley","StarGrace","StarReturn","StarWard","StarAbsorb","StarPulse","StarRecover")
    Invoke-FluxCapture "SimpleShots" "-FluxTrial -FluxStarfall -SimpleSigils -FluxShots" @("SimpleLoom","SimpleMarks","SimpleVolley","SimpleGrace","SimpleReturn","SimpleWard","SimpleAbsorb","SimplePulse","SimpleRecover")
    if($StarfallOnly){return}
}
if ($CarillonOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "CarillonShots" "-FluxTrial -FluxCarillon -FluxShots" @("CarillonArrival","CarillonDownbeat","CarillonToll","CarillonPendulum","CarillonBell1","CarillonBell2","CarillonBell3","CarillonBroken","CarillonMidnight","CarillonCollapse")
    Invoke-FluxCapture "RelicsShots" "-FluxTrial -FluxRelics -FluxShots" @("RelicTarget","RelicClaim","RelicChime","RelicChallenge","RelicLoan")
    if($CarillonOnly){return}
}
if ($SlipstreamOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "SlipstreamShots" "-FluxTrial -FluxSlipstream -FluxShots" @("SlipWisp","SlipReaper","SlipHornet","SlipWasp","SlipMiddle","SlipLong","SlipWind","SlipStrike","SlipHurt","SlipStun","SlipCrowd")
    Invoke-FluxCapture "SlipOldShots" "-FluxTrial -FluxSlipstream -LegacySlipstream -FluxShots" @("SlipOldWisp","SlipOldReaper","SlipOldHornet","SlipOldWasp","SlipOldMiddle","SlipOldLong","SlipOldWind","SlipOldStrike","SlipOldHurt","SlipOldStun","SlipOldCrowd")
    Invoke-FluxCapture "WindlassShots" "-FluxTrial -FluxWindlass -FluxShots" @("WindlassAssist","WindlassPlaza","WindlassBlocked","WindlassLock","WindlassTow","WindlassApex","WindlassClaim","WindlassDistrict","WindlassDrop","WindlassDodge")
    Invoke-FluxCapture "PathsShots" "-FluxTrial -FluxPaths -FluxShots" @("PathsLocked","PathsCrossfire","PathsOpening","PathsReady","PathsRelease","PathsFinish","PathsBeryl")
    if($SlipstreamOnly){return}
}
if ($NightglassOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "NightglassShots" "-FluxTrial -FluxNightglass -FluxShots" @("GlassDuet","GlassLeft","GlassSkipGuide","GlassSkip","GlassDraw","GlassBlades","GlassShatter","GlassCrown","GlassLattice","GlassProof","GlassForge")
    Invoke-FluxCapture "PanoramaShots" "-FluxTrial -FluxPanorama -FluxShots" @("NightglassHalcyon","NightglassHalcyonAlt","NightglassBellows","NightglassBellowsAlt","NightglassCirrus","NightglassCirrusAlt","NightglassGarland","NightglassGarlandAlt")
    Invoke-FluxCapture "CloudlessShots" "-FluxTrial -FluxPanorama -ClearSky -FluxShots" @("ClearHalcyon","ClearHalcyonAlt","ClearBellows","ClearBellowsAlt","ClearCirrus","ClearCirrusAlt","ClearGarland","ClearGarlandAlt")
    Invoke-FluxCapture "HorizonShots" "-FluxTrial -FluxPanorama -ClassicHorizon -FluxShots" @("ClassicHalcyon","ClassicHalcyonAlt","ClassicBellows","ClassicBellowsAlt","ClassicCirrus","ClassicCirrusAlt","ClassicGarland","ClassicGarlandAlt")
    if($NightglassOnly){return}
}
if ($LongreachOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "LongreachShots" "-FluxTrial -FluxLongreach -FluxShots" @("OrderCrossfire","OrderRout","OrderScreen","OrderShock","OrderRelay","OrderContact")
    Invoke-FluxCapture "WindwayShots" "-FluxTrial -FluxWindway -FluxShots" @("Reach52Street","Reach52Works","Reach53Street","Reach53Works","Reach54Street","Reach54Works","Reach55Street","Reach55Works","Reach56Street","Reach56Works","Reach57Street","Reach57Works","Reach58Street","Reach58Works","Reach59Street","Reach59Works","Reach60Street","Reach60Works","Reach61Street","Reach61Works","Reach62Street","Reach62Works","Reach63Street","Reach63Works","Reach52Launch","Reach53Link","Reach54Brake","Reach55Pad")
    if($LongreachOnly){return}
}
if ($PrismforgeOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "PrismforgeShots" "-FluxTrial -FluxPrism -FluxShots" @("PrismFirst","PrismTarget","PrismFavorite","PrismBrace","PrismDiscovery","PrismTandem")
    Invoke-FluxCapture "MountsShots" "-FluxTrial -FluxMounts -FluxShots" @("MountHip","MountAim","MountScope","MountPump","MountLink","MountRecurve","MountCadence","MountDuet","MountCrown","MountDrop","MountStudio","MountClean")
    Invoke-FluxCapture "OldMountsShots" "-FluxTrial -FluxMounts -ClassicReceivers -FluxShots" @("MountOldHip","MountOldAim","MountOldScope","MountOldPump","MountOldLink","MountOldRecurve","MountOldCadence","MountOldDuet","MountOldCrown","MountOldDrop","MountOldStudio","MountOldClean")
    if($PrismforgeOnly){return}
}
if ($RootwakeOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "RootwakeShots" "-FluxTrial -FluxRootwake -FluxShots" @("WakeRise","WakeNectar","WakeStrafe","WakeRoot","WakeShears","WakeCrest","WakeFray","WakeCut","WakeEye","WakeOvergrow","WakeCollapse","WakeShed")
    Invoke-FluxCapture "CultivarShots" "-FluxTrial -FluxCultivar -FluxShots" @("CultivarAmber","CultivarPair","CultivarPlant","CultivarBloom","CultivarHarvest","CultivarGauntlet")
    Invoke-FluxCapture "HarvestShots" "-FluxTrial -FluxRootwake -FluxHarvest -FluxShots" @("HarvestReach","HarvestGate","HarvestClaim")
    if($RootwakeOnly){return}
}
if ($IronworkOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "IronworkShots" "-FluxTrial -FluxQuickdraw -FluxShots" @("QuickSetup","QuickExchange","QuickWheel","QuickRecall")
    Invoke-FluxCapture "ServiceShots" "-FluxTrial -FluxService -FluxShots" @("ServiceReedHip","ServiceReedSight","ServiceReedShot","ServiceReedDrop","ServiceReedFeed","ServiceOxHip","ServiceOxSight","ServiceOxShot","ServiceOxDrop","ServiceOxFeed","ServiceKiteHip","ServiceKiteSight","ServiceKiteShot","ServiceKiteDrop","ServiceKiteFeed")
    Invoke-FluxCapture "OldServiceShots" "-FluxTrial -FluxService -ClassicReceivers -FluxShots" @("ServiceOldReedHip","ServiceOldReedSight","ServiceOldReedShot","ServiceOldReedDrop","ServiceOldReedFeed","ServiceOldOxHip","ServiceOldOxSight","ServiceOldOxShot","ServiceOldOxDrop","ServiceOldOxFeed","ServiceOldKiteHip","ServiceOldKiteSight","ServiceOldKiteShot","ServiceOldKiteDrop","ServiceOldKiteFeed")
    Invoke-FluxCapture "FieldOpsShots" "-FluxTrial -FluxFieldOps -FluxShots" @("FoundryGuard","FoundryAbandon","FoundryApproach","FoundrySiphon","FoundryVent","FoundryOffer","FoundryBank","FoundryStoke","FoundryRupture","FoundryFinal","FoundryJackpot")
    Invoke-FluxCapture "BenchShots" "-FluxTrial -FluxSurfaceTrial -ServiceBench -FluxShots" @("Bench02","Bench03","Bench04")
    Invoke-FluxCapture "OldBenchShots" "-FluxTrial -FluxSurfaceTrial -ServiceBench -ClassicReceivers -FluxShots" @("BenchOld02","BenchOld03","BenchOld04")
    if($IronworkOnly){return}
}
if ($LensOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "LensShots" "-FluxTrial -FluxTechniques -FluxShots" @("LensBoard","LensCharged","LensCrossfire","LensSanctuary","LensParallax")
    Invoke-FluxCapture "GauntletsShots" "-FluxTrial -FluxGauntlets -FluxShots" @("Gauntlet0Meter","Gauntlet0Reload","Gauntlet0Cast","Gauntlet0Twin","Gauntlet0TwinCast","Gauntlet0Pair","Gauntlet1Meter","Gauntlet1Reload","Gauntlet1Cast","Gauntlet1Twin","Gauntlet1TwinCast","Gauntlet1Pair","Gauntlet2Meter","Gauntlet2Reload","Gauntlet2Cast","Gauntlet2Twin","Gauntlet2TwinCast","Gauntlet2Pair","Gauntlet0Glance","Gauntlet1Glance","Gauntlet2Glance")
    Invoke-FluxCapture "OldGauntletsShots" "-FluxTrial -FluxGauntlets -ClassicGloves -FluxShots" @("GauntletOld0Meter","GauntletOld0Reload","GauntletOld0Cast","GauntletOld0Twin","GauntletOld0TwinCast","GauntletOld0Pair","GauntletOld1Meter","GauntletOld1Reload","GauntletOld1Cast","GauntletOld1Twin","GauntletOld1TwinCast","GauntletOld1Pair","GauntletOld2Meter","GauntletOld2Reload","GauntletOld2Cast","GauntletOld2Twin","GauntletOld2TwinCast","GauntletOld2Pair","GauntletOld0Glance","GauntletOld1Glance","GauntletOld2Glance")
    Invoke-FluxCapture "DepthShots" "-FluxTrial -FluxDepth -FluxShots" @("DepthOpen","DepthHip","DepthAim","DepthPair","DepthLong","DepthReset")
    Invoke-FluxCapture "DepthOldShots" "-FluxTrial -FluxDepth -ClassicDepth -FluxShots" @("DepthOldOpen","DepthOldHip","DepthOldAim","DepthOldPair","DepthOldLong","DepthOldReset")
    if($LensOnly){return}
}
if ($WhitecapOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "WhitecapShots" "-FluxTrial -FluxWhitecap -FluxShots" @("Whitecap64","Whitecap65","Whitecap66","Whitecap67","Whitecap68","Whitecap69","Whitecap70","Whitecap71","Whitecap72","Whitecap73","Whitecap74","Whitecap75","Whitecap76","Whitecap77","Whitecap78","Whitecap79","WhitecapMap","WhitecapDash","WhitecapBrake","WhitecapWarning","WhitecapFront","WhitecapShelter","WhitecapCharge","WhitecapCarry")
    Invoke-FluxCapture "SoundingsShots" "-FluxTrial -FluxSoundings -FluxShots" @("SoundingsMap","SoundingsSite","SoundingsTurn","SoundingsCalibration","SoundingsBanked")
    if($WhitecapOnly){return}
}
if ($LodestarOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "LodestarShots" "-FluxTrial -FluxLodestar -FluxShots" @("LodeSundog","LodePrism","LodeChasm","LodeFrost","LodeSeed","LodeBud","LodeBloom","LodeKrait","LodeArc")
    Invoke-FluxCapture "LodestarArtShots" "-FluxTrial -FluxLodestarArt -FluxShots" @("RigSundogHip","RigSundogSight","RigSundogFlash","RigSundogCycle","RigSundogRelease","RigSundogFeed","RigChasmHip","RigChasmSight","RigChasmPrime","RigChasmFlash","RigChasmCycle","RigChasmRelease","RigChasmFeed","RigBellvineHip","RigBellvineSight","RigBellvineFlash","RigBellvineCycle","RigBellvineRelease","RigBellvineFeed","RigKraitHip","RigKraitSight","RigKraitFlash","RigKraitCycle","RigKraitRelease","RigKraitFeed")
    Invoke-FluxCapture "LodestarKitShots" "-FluxTrial -FluxLodestarKit -FluxShots" @("LodestarRequest","LodestarFirst","LodestarConduit","LodestarPolaris","LodestarResearch")
    if($LodestarOnly){return}
}
if ($GalleriaOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "GalleriaShots" "-FluxTrial -FluxGalleria -FluxShots" @("GalleriaExchange","GalleriaFieldClinic","GalleriaStores","GalleriaRepair","GalleriaClock","GalleriaCompressor","GalleriaTriage","GalleriaSapling","GalleriaTerminal","GalleriaAtrium","GalleriaDrift","GalleriaLine","GalleriaTide","GalleriaDrive","GalleriaHangar")
    Invoke-FluxCapture "ClassicGalleriaShots" "-FluxTrial -FluxGalleria -ClassicBuildings -FluxShots" @("ClassicGalleriaExchange","ClassicGalleriaFieldClinic","ClassicGalleriaStores","ClassicGalleriaRepair","ClassicGalleriaClock","ClassicGalleriaCompressor","ClassicGalleriaTriage","ClassicGalleriaSapling","ClassicGalleriaTerminal","ClassicGalleriaAtrium","ClassicGalleriaDrift","ClassicGalleriaLine","ClassicGalleriaTide","ClassicGalleriaDrive","ClassicGalleriaHangar")
    Invoke-FluxCapture "TacticsShots" "-FluxTrial -FluxTactics -FluxShots" @("TacticsSight","TacticsTell","TacticsRelief","TacticsCover","TacticsBreak","TacticsCross")
    Invoke-FluxCapture "ClassicTacticsShots" "-FluxTrial -FluxTactics -ClassicTactics -FluxShots" @("ClassicTacticsSight","ClassicTacticsTell","ClassicTacticsRelief","ClassicTacticsCover","ClassicTacticsBreak","ClassicTacticsCross")
    Invoke-FluxCapture "CabinetShots" "-FluxTrial -FluxGallerySalvage -FluxShots" @("GalleryTreasureMap","GalleryFind","GalleryTaking","GalleryReceipt","GalleryTune","GalleryTuneReceipt")
    if($GalleriaOnly){return}
}
if ($AfterimageOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "AfterimageShots" "-FluxTrial -FluxEchoes -FluxShots" @("EchoMemory","EchoRun","EchoFire","EchoCross","EchoShoulder","FerrisLock","FerrisClose","FerrisLaunch","FerrisHop","FerrisReturn","FerrisHome","FerrisCatch")
    Invoke-FluxCapture "CastListShots" "-FluxTrial -FluxCastList -FluxShots" @("CastEchoTalents","CastEchoStyle","CastEchoPath","CastFerrisStyle","CastFerrisTalents","CastFerrisPath")
    if ($AfterimageOnly) {Invoke-FluxCapture "AfterDeckShots" "-FluxTrial -FluxDeck -FluxShots" @("DeckVEGA","DeckMOSS","DeckLUX","DeckFLINT","DeckNYX","DeckSOL","DeckROOK","DeckIRIS","DeckTERN","DeckBRIAR","DeckLYRA","DeckBERYL","DeckECHO","DeckFERRIS","DeckKORA","DeckVALE","DeckDetail","DeckDeployed");return}
}
if ($BreakwaterOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "BreakwaterShots" "-FluxTrial -FluxTitanBeam -FluxShots" @("BeaconRise","BeaconAcquire","BeaconFracture","BeaconHammer","BeaconEvade","BeaconSweep","BeaconFork","BeaconChoke","BeaconFall","BeaconDrill")
    Invoke-FluxCapture "ClassicTitanShots" "-FluxTrial -FluxTitanBeam -ClassicTitan -FluxShots" @("BeaconBefore","BeaconBeforeLock")
    Invoke-FluxCapture "GuideShots" "-FluxTrial -FluxGuide -FluxShots" @("GuideTitle","GuideFirstContact","GuideMagic","GuideProgress","GuideDeployment","GuideControls")
    Invoke-FluxCapture "BattalionShots" "-FluxTrial -FluxBattalion -FluxShots" @("BattalionSentinel","BattalionHarvester","BattalionMender","BattalionBastion","BattalionScorpion","BattalionSapper","BattalionMonk","BattalionMiddle","BattalionLong","BattalionWind","BattalionStrike","BattalionHurt","BattalionStun","BattalionWindB","BattalionStrikeB","BattalionHurtB","BattalionStunB","BattalionCrowd")
    Invoke-FluxCapture "OldBattalionShots" "-FluxTrial -FluxBattalion -LegacyBattalion -FluxShots" @("BattalionOldSentinel","BattalionOldHarvester","BattalionOldMender","BattalionOldBastion","BattalionOldScorpion","BattalionOldSapper","BattalionOldMonk","BattalionOldMiddle","BattalionOldLong","BattalionOldWind","BattalionOldStrike","BattalionOldHurt","BattalionOldStun","BattalionOldWindB","BattalionOldStrikeB","BattalionOldHurtB","BattalionOldStunB","BattalionOldCrowd")
    Invoke-FluxCapture "FlankShots" "-FluxTrial -FluxFlank -FluxShots" @("FlankShift","FlankDisrupt","FlankRepair","FlankMortar","FlankCharge","FlankSeal","FlankStamp","FlankAid")
    Invoke-FluxCapture "ClassicFlankShots" "-FluxTrial -FluxFlank -ClassicFlank -FluxShots" @("ClassicFlankShift","ClassicFlankDisrupt","ClassicFlankRepair","ClassicFlankMortar","ClassicFlankCharge","ClassicFlankSeal","ClassicFlankStamp","ClassicFlankAid")
    Invoke-FluxCapture "DossierShots" "-FluxTrial -FluxDossier -FluxShots" @("DossierMap","DossierSentinel","DossierSentry","DossierStudy")
    Invoke-FluxCapture "RailheadShots" "-FluxTrial -FluxRailhead -FluxShots" @("Railhead80","Railhead81","Railhead82","Railhead83","Railhead84","Railhead85","Railhead86","Railhead87","Railhead88","Railhead89","Railhead90","Railhead91","Railhead92","Railhead93","Railhead94","Railhead95","Railhead96","Railhead97","Railhead98","Railhead99","Railhead100","Railhead101","Railhead102","Railhead103","RailSwitchMap","RailWarning","RailContact","RailReturn","RailStagger")
    Invoke-FluxCapture "MaelstromShots" "-FluxTrial -FluxMaelstrom -FluxShots" @("MaelUndertow","MaelHalfRow","MaelPool","MaelKrakenExposed","MaelCrest","MaelTrident","MaelSafeLane","MaelFan","MaelHydraExposed","MaelChorus")
    Invoke-FluxCapture "OldMaelShots" "-FluxTrial -FluxMaelstrom -LegacyMael -FluxShots" @("MaelOldKraken","MaelOldHydra")
    Invoke-FluxCapture "MaelVisualShots" "-FluxTrial -FluxMaelVisual -FluxShots" @("MaelKrakenRest","MaelKrakenStride","MaelKrakenCharge","MaelKrakenCross","MaelKrakenChorus","MaelKrakenFire","MaelKrakenBroken","MaelKrakenOpen","MaelKrakenFar","MaelHydraRest","MaelHydraStride","MaelHydraCharge","MaelHydraCross","MaelHydraChorus","MaelHydraFire","MaelHydraBroken","MaelHydraOpen","MaelHydraFar")
    Invoke-FluxCapture "OldMaelVisualShots" "-FluxTrial -FluxMaelVisual -LegacyMael -FluxShots" @("MaelOldKrakenRest","MaelOldKrakenStride","MaelOldKrakenCharge","MaelOldKrakenCross","MaelOldKrakenChorus","MaelOldKrakenFire","MaelOldKrakenBroken","MaelOldKrakenOpen","MaelOldKrakenFar","MaelOldHydraRest","MaelOldHydraStride","MaelOldHydraCharge","MaelOldHydraCross","MaelOldHydraChorus","MaelOldHydraFire","MaelOldHydraBroken","MaelOldHydraOpen","MaelOldHydraFar")
    Invoke-FluxCapture "TidepoolShots" "-FluxTrial -FluxTidepool -FluxShots" @("TideEarn","TideRipple","TideReady","TideBurst","TideTrio","TidePulse")
    # PadCheck owns the input trial. FluxDeck also enables its live selection model for these views.
    Invoke-FluxCapture "PadRouteShots" "-FluxTrial -FluxPadCheck -FluxDeck -FluxShots" @("PadCheckTitle","PadCheckRoom","PadCheckAbsent","PadCheckLab","PadCheckAssigned","PadCheckDisconnect")
    if($BreakwaterOnly){return}
}
if ($PathfinderOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "PathfinderShots" "-FluxTrial -FluxBreadcrumbs -FluxShots" @("RouteShort","RouteDoor","RouteMap","RouteStrongbox","RouteApproach","RouteOffer","RouteFork","RouteGateA","RouteGateB","RouteLast")
    Invoke-FluxCapture "OldRouteShots" "-FluxTrial -FluxBreadcrumbs -ClassicGuidance -ClassicWaymarks -FluxShots" @("RouteOldShort","RouteOldDoor","RouteOldMap")
    Invoke-FluxCapture "MentorShots" "-FluxTrial -FluxMentor -FluxShots" @("MentorPromotion","MentorLastStep","MentorArts","MentorBook","MentorSpells","MentorGrowth")
    Invoke-FluxCapture "MoonPackShots" "-FluxTrial -FluxPack -FluxShots" @("PackPoint","PackScent","PackWatch","PackRiposte","PackRush","PackHart")
    Invoke-FluxCapture "MoonVisualShots" "-FluxTrial -FluxMoonVisual -FluxShots" @("MoonLegacy","MoonWolfIdle","MoonWolfStride","MoonWolfWind","MoonWolfDistance","MoonShieldIdle","MoonShieldStride","MoonShieldWind","MoonShieldDistance","MoonHartIdle","MoonHartStride","MoonHartWind","MoonHartDistance","MoonTrio")
    Invoke-FluxCapture "BondShots" "-FluxTrial -FluxBond -FluxShots" @("MoonwellWolf","MoonwellTrack","MoonwellFind","MoonwellLockedGift","MoonwellRiposte","MoonwellSpellbook","MoonwellHart")
    Invoke-FluxCapture "VanguardShots" "-FluxTrial -FluxVanguard -FluxShots" @("PatrolLens","PatrolLoom","PatrolThread","PatrolKilnback","PatrolCrest","PatrolHaven","PatrolRescue","PatrolZenith","PatrolDive")
    Invoke-FluxCapture "VanguardVisualShots" "-FluxTrial -FluxVanguardVisual -FluxShots" @("Vanguard1Host","Vanguard1Watch","Vanguard1Walk","Vanguard1Tell","Vanguard1Cast","Vanguard1Broken","Vanguard1Far","Vanguard2Host","Vanguard2Watch","Vanguard2Walk","Vanguard2Tell","Vanguard2Cast","Vanguard2Broken","Vanguard2Far","Vanguard3Host","Vanguard3Watch","Vanguard3Walk","Vanguard3Tell","Vanguard3Cast","Vanguard3Broken","Vanguard3Far","Vanguard4Host","Vanguard4Watch","Vanguard4Walk","Vanguard4Tell","Vanguard4Cast","Vanguard4Broken","Vanguard4Far")
    Invoke-FluxCapture "SigilShots" "-FluxTrial -FluxSigil -FluxShots" @("VanguardFind","VanguardFurnace","VanguardLoom","VanguardEquipped","VanguardHaven","VanguardZenith","VanguardPrimed","VanguardProc")
    if($PathfinderOnly){return}
}
if ($CrosswindOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "CrosswindShots" "-FluxTrial -FluxBrassline -FluxShots" @("BrassThread","BrassDrum","BrassPierce","BrassGroup","BrassHarmony","BrassGyro","BrassFuse","BrassAirburst")
    Invoke-FluxCapture "BrassKitShots" "-FluxTrial -FluxBrassKit -FluxShots" @("BrasslineDrill","BrasslineBank","BrasslineTemper","BrasslineBobbin","BrasslineRatchet","BrasslineAccord","BrasslineShrike")
    Invoke-FluxCapture "BrassArtShots" "-FluxTrial -FluxBrassArt -FluxShots" @("RigBobbinReady","RigBobbinZoom","RigBobbinFlash","RigBobbinReturn","RigBobbinDrop","RigBobbinExchange","RigBobbinLoad","RigRatchetReady","RigRatchetZoom","RigRatchetFlash","RigRatchetReturn","RigRatchetDrop","RigRatchetExchange","RigRatchetLoad","RigAccordReady","RigAccordZoom","RigAccordFlash","RigAccordReturn","RigAccordDrop","RigAccordExchange","RigAccordLoad","RigShrikeReady","RigShrikeZoom","RigShrikeFlash","RigShrikeReturn","RigShrikeDrop","RigShrikeExchange","RigShrikeLoad")
    Invoke-FluxCapture "SkyvaultShots" "-FluxTrial -FluxSkyvault -FluxShots" @("Skyvault104","Skyvault105","Skyvault106","Skyvault107","Skyvault108","Skyvault109","Skyvault110","Skyvault111","Skyvault112","Skyvault113","Skyvault114","Skyvault115","Skyvault116","Skyvault117","Skyvault118","Skyvault119","Skyvault120","Skyvault121","Skyvault122","Skyvault123","Skyvault124","Skyvault125","Skyvault126","Skyvault127","SkyFlightMap","SkyTakeoff","SkyCrest","SkyGlide","SkyArrival")
    Invoke-FluxCapture "CircuitShots" "-FluxTrial -FluxCircuit -FluxShots" @("SkyCircuitMap","SkyCircuitFinish","SkyKite","SkyPearlLocked","SkyPearl","SkyPear","SkyInk")
    if($CrosswindOnly){return}
}
if ($SolariumOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "SolariumShots" "-FluxTrial -FluxHelio -FluxShots" @("HelioIncoming","HelioPerfect","HelioFull","HelioArc","HelioDuel","HelioLane","HelioPulse","HelioThrough","HelioCurrents","HelioWide")
    Invoke-FluxCapture "SolKitShots" "-FluxTrial -FluxSolKit -FluxShots" @("CastKoraTalents","CastKoraStyle","CastKoraPath","CastValeStyle","CastValeTalents","CastValePath")
    Invoke-FluxCapture "CrownShots" "-FluxTrial -FluxCrown -FluxShots" @("CrownTrough","CrownGather","CrownBreaker","CrownOrbit","CrownLaunch","CrownReturn","CrownRanked","CrownUndercurrent","CrownWard","CrownBifurcate","CrownTwin","CrownEclipse")
    Invoke-FluxCapture "CrownBookShots" "-FluxTrial -FluxCrownBook -FluxShots" @("CrownUndertide","CrownHunt","CrownMoonWard","CrownHalo")
    Invoke-FluxCapture "SunDeckShots" "-FluxTrial -FluxDeck -FluxShots" @("DeckVEGA","DeckMOSS","DeckLUX","DeckFLINT","DeckNYX","DeckSOL","DeckROOK","DeckIRIS","DeckTERN","DeckBRIAR","DeckLYRA","DeckBERYL","DeckECHO","DeckFERRIS","DeckKORA","DeckVALE","DeckDetail","DeckDeployed")
    Invoke-FluxCapture "CrownPalmShots" "-FluxTrial -FluxArcShow -FluxShots" @("FathomVoltPalm","FathomVoltWorld","FathomPyrePalm","FathomPyreWorld","FathomRimePalm","FathomRimeWorld","FathomPackPalm","FathomPackWorld","FathomUndertidePalm","FathomMoonGatePalm")
    if($SolariumOnly){return}
}
if ($HeadwaterOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "HeadwaterShots" "-FluxTrial -FluxCistern -FluxShots" @("Cistern128","Cistern129","Cistern130","Cistern131","Cistern132","Cistern133","Cistern134","Cistern135","Cistern136","Cistern137","CisternLanding","CisternApron")
    Invoke-FluxCapture "SluiceShots" "-FluxTrial -FluxSluice -FluxShots" @("SluiceLower","SluiceUpper","SluiceIntake","SluiceAscent","SluiceGilded","SluicePearl","SluiceClock")
    Invoke-FluxCapture "ArgentShots" "-FluxTrial -FluxArgent -FluxShots" @("Argent0Meter","Argent0Reload","Argent0Cast","Argent0Twin","Argent0TwinCast","Argent0Pair","Argent0Glance","Argent1Meter","Argent1Reload","Argent1Cast","Argent1Twin","Argent1TwinCast","Argent1Pair","Argent1Glance","Argent2Meter","Argent2Reload","Argent2Cast","Argent2Twin","Argent2TwinCast","Argent2Pair","Argent2Glance")
    Invoke-FluxCapture "OldArgentShots" "-FluxTrial -FluxArgent -ClassicArgent -FluxShots" @("ArgentLens0Meter","ArgentLens0Reload","ArgentLens0Cast","ArgentLens0Twin","ArgentLens0TwinCast","ArgentLens0Pair","ArgentLens0Glance","ArgentLens1Meter","ArgentLens1Reload","ArgentLens1Cast","ArgentLens1Twin","ArgentLens1TwinCast","ArgentLens1Pair","ArgentLens1Glance","ArgentLens2Meter","ArgentLens2Reload","ArgentLens2Cast","ArgentLens2Twin","ArgentLens2TwinCast","ArgentLens2Pair","ArgentLens2Glance")
    Invoke-FluxCapture "VaultShots" "-FluxTrial -FluxVault -FluxShots" @("VaultStart","VaultFamilies","VaultRecent","VaultInspect")
    Invoke-FluxCapture "FocusShots" "-FluxTrial -FluxFocus -FluxShots" @("FocusClassic","FocusRadial","FocusAim","FocusCharge")
    if($HeadwaterOnly){return}
}
if ($HeirloomOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "HeirloomShots" "-FluxTrial -FluxHeirloom -FluxShots" @("HeirloomApproach","HeirloomLatch","HeirloomOpen","HeirloomReward","HeirloomClear")
    Invoke-FluxCapture "OldChestShots" "-FluxTrial -FluxHeirloom -ClassicChest -FluxShots" @("HeirloomClassicApproach","HeirloomClassicLatch","HeirloomClassicOpen","HeirloomClassicReward","HeirloomClassicClear")
    Invoke-FluxCapture "OptionsShots" "-FluxTrial -FluxCabinet -FluxShots" @("CabinetRoom","CabinetComfort","CabinetDisplay","CabinetRange")
    Invoke-FluxCapture "TrainingShots" "-FluxTrial -FluxTraining -FluxShots" @("TrainingForge","TrainingQuote","TrainingReview")
    Invoke-FluxCapture "HonorsShots" "-FluxTrial -FluxHonors -FluxShots" @("HonorsGoals","HonorsArmory","HonorsCollection")
    Invoke-FluxCapture "FirstLightShots" "-FluxTrial -FluxFirstLight -FluxShots" @("FirstLightSkill","FirstLightDown","FirstLightEarned","FirstLightWarden","FirstLightVictory")
    if($HeirloomOnly){return}
}
if ($StudioOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "StudioShots" "-FluxTrial -FluxPortraits -FluxShots" @("StudioVEGA","StudioMOSS","StudioLUX","StudioFLINT","StudioNYX","StudioSOL","StudioROOK","StudioIRIS","StudioTERN","StudioBRIAR","StudioLYRA","StudioBERYL","StudioECHO","StudioFERRIS","StudioKORA","StudioVALE","StudioArrival","StudioOrbit","StudioStatic","StudioFitted","StudioFittedSide")
    Invoke-FluxCapture "OldStudioShots" "-FluxTrial -FluxPortraits -ClassicPortraits -ClassicLacquer -FluxShots" @("LegacyStudioVEGA","LegacyStudioMOSS","LegacyStudioLUX","LegacyStudioFLINT","LegacyStudioNYX","LegacyStudioSOL","LegacyStudioROOK","LegacyStudioIRIS","LegacyStudioTERN","LegacyStudioBRIAR","LegacyStudioLYRA","LegacyStudioBERYL","LegacyStudioECHO","LegacyStudioFERRIS","LegacyStudioKORA","LegacyStudioVALE","LegacyStudioArrival","LegacyStudioOrbit","LegacyStudioStatic","LegacyStudioFitted","LegacyStudioFittedSide")
    Invoke-FluxCapture "MotionShots" "-FluxTrial -FluxMotionAudit -FluxShots" @("MotionReady","MotionReport","MotionSight","MotionMagazine","MotionStep","MotionReverse","MotionPlant")
    Invoke-FluxCapture "OldMotionShots" "-FluxTrial -FluxMotionAudit -ClassicCombatMotion -FluxShots" @("LegacyMotionReady","LegacyMotionReport","LegacyMotionSight","LegacyMotionMagazine","LegacyMotionStep","LegacyMotionReverse","LegacyMotionPlant")
    Invoke-FluxCapture "GunplayShots" "-FluxTrial -FluxGunplay -FluxShots" @("GunplayARLift","GunplayARTrack","GunplayARKick","GunplayARPull","GunplayARSeat","GunplayARRack","GunplayP9Lift","GunplayP9Track","GunplayP9Kick","GunplayP9Pull","GunplayP9Seat","GunplayP9Rack")
    Invoke-FluxCapture "OldGunplayShots" "-FluxTrial -FluxGunplay -ClassicGunplay -FluxShots" @("OldGunplayARLift","OldGunplayARTrack","OldGunplayARKick","OldGunplayARPull","OldGunplayARSeat","OldGunplayARRack","OldGunplayP9Lift","OldGunplayP9Track","OldGunplayP9Kick","OldGunplayP9Pull","OldGunplayP9Seat","OldGunplayP9Rack")
    Invoke-FluxCapture "ConcourseShots" "-FluxTrial -FluxConcourse -FluxShots" @("ConcourseOptics","ConcourseClinic","ConcourseGrow","ConcourseRepair","ConcourseWindow","ConcourseStorefront","ConcourseGardenHall","ConcourseGardenStreet","ConcourseScrapHall","ConcourseScrapStreet","ConcourseArchive","ConcourseArchiveStreet","ConcourseIndex","ConcourseLensHall","ConcourseLensStreet","ConcourseReturn")
    Invoke-FluxCapture "OldConcourseShots" "-FluxTrial -FluxConcourse -ClassicConcourse -FluxShots" @("ClassicConcourseOptics","ClassicConcourseClinic","ClassicConcourseGrow","ClassicConcourseRepair","ClassicConcourseWindow","ClassicConcourseStorefront","ClassicConcourseGardenHall","ClassicConcourseGardenStreet","ClassicConcourseScrapHall","ClassicConcourseScrapStreet","ClassicConcourseArchive","ClassicConcourseArchiveStreet","ClassicConcourseIndex","ClassicConcourseLensHall","ClassicConcourseLensStreet","ClassicConcourseReturn")
    Invoke-FluxCapture "PlazaShots" "-FluxTrial -FluxHorizon -FluxShots" @("HorizonArrival","HorizonFlight","HorizonTreads","HorizonIce","HorizonFloe","HorizonTransit","HorizonCoupler","HorizonCopper","HorizonBellows","HorizonLeaves","HorizonTickets","HorizonShields","HorizonRotor","HorizonOffset","HorizonStation","HorizonArchive","HorizonReturn")
    Invoke-FluxCapture "OldHorizonShots" "-FluxTrial -FluxHorizon -ClassicHorizonKit -FluxShots" @("ClassicHorizonKitArrival","ClassicHorizonKitFlight","ClassicHorizonKitTreads","ClassicHorizonKitIce","ClassicHorizonKitFloe","ClassicHorizonKitTransit","ClassicHorizonKitCoupler","ClassicHorizonKitCopper","ClassicHorizonKitBellows","ClassicHorizonKitLeaves","ClassicHorizonKitTickets","ClassicHorizonKitShields","ClassicHorizonKitRotor","ClassicHorizonKitOffset","ClassicHorizonKitStation","ClassicHorizonKitArchive","ClassicHorizonKitReturn")
    Invoke-FluxCapture "CombatHUDShots" "-FluxTrial -FluxCombatHUD -FluxShots" @("HudLayout","HudCompact","HudRouting","HudFull")
    Invoke-FluxCapture "LacquerShots" "-FluxTrial -FluxSurfaceTrial -FluxCoats -FluxShots" @("Lacquer00","Lacquer06","Lacquer19","Lacquer26","Lacquer28","Lacquer29","Lacquer30","Lacquer31","Lacquer32","Lacquer33","Lacquer34","Lacquer35","Lacquer36","Lacquer37","Lacquer38")
    Invoke-FluxCapture "OldLacquerShots" "-FluxTrial -FluxSurfaceTrial -ClassicLacquer -FluxCoats -FluxShots" @("Coarse00","Coarse06","Coarse19","Coarse26","Coarse28","Coarse29","Coarse30","Coarse31","Coarse32","Coarse33","Coarse34","Coarse35","Coarse36","Coarse37","Coarse38")
    if($StudioOnly){return}
}
if ($LaunchOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "LaunchShots" "-FluxTrial -FluxPairLens -FluxShots" @("PairLensBefore","PairLensCompare","PairLensSwap","PairLensCrown","PairLensBuild")
    Invoke-FluxCapture "RegaliaShots" "-FluxTrial -FluxRegalia -FluxShots" @("RegaliaSunIdle","RegaliaSunTell","RegaliaSunCast","RegaliaSunCameo","RegaliaSunRange","RegaliaForgeIdle","RegaliaForgeTell","RegaliaForgeCast","RegaliaForgeCameo","RegaliaForgeRange","RegaliaOracleIdle","RegaliaOracleTell","RegaliaOracleCast","RegaliaOracleCameo","RegaliaOracleRange")
    Invoke-FluxCapture "OldRegaliaShots" "-FluxTrial -FluxRegalia -ClassicRegalia -FluxShots" @("ClassicRegaliaSunIdle","ClassicRegaliaSunTell","ClassicRegaliaSunCast","ClassicRegaliaSunCameo","ClassicRegaliaSunRange","ClassicRegaliaForgeIdle","ClassicRegaliaForgeTell","ClassicRegaliaForgeCast","ClassicRegaliaForgeCameo","ClassicRegaliaForgeRange","ClassicRegaliaOracleIdle","ClassicRegaliaOracleTell","ClassicRegaliaOracleCast","ClassicRegaliaOracleCameo","ClassicRegaliaOracleRange")
    Invoke-FluxCapture "ImpactShots" "-FluxTrial -FluxImpact -FluxShots" @("ImpactStance","ImpactHit","ImpactRecover","ImpactTransfer","ImpactPlant","ImpactRest","ImpactSquad","ImpactDeck","ImpactClimb","ImpactRamp","ImpactMiddle","ImpactDistant","ImpactCalm","ImpactBrow","ImpactCrest","ImpactEntry","ImpactToe")
    Invoke-FluxCapture "OldImpactShots" "-FluxTrial -FluxImpact -ClassicImpact -FluxShots" @("OldImpactStance","OldImpactHit","OldImpactRecover","OldImpactTransfer","OldImpactPlant","OldImpactRest","OldImpactSquad","OldImpactDeck","OldImpactClimb","OldImpactRamp","OldImpactMiddle","OldImpactDistant","OldImpactCalm","OldImpactBrow","OldImpactCrest","OldImpactEntry","OldImpactToe")
    Invoke-FluxCapture "FieldKitShots" "-FluxTrial -FluxFieldKit -FluxShots" @("FieldKitReturn","FieldKitAwning","FieldKitFoundry","FieldKitGloaming","FieldKitBank")
    Invoke-FluxCapture "OldFieldKitShots" "-FluxTrial -FluxFieldKit -ClassicFieldKit -FluxShots" @("ClassicFieldKitReturn","ClassicFieldKitAwning","ClassicFieldKitFoundry","ClassicFieldKitGloaming","ClassicFieldKitBank")
    if($LaunchOnly){return}
}
if ($OutriderOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "OutriderShots" "-FluxTrial -FluxJourney -FluxShots" @("JourneyTitle","JourneyCampaign","JourneyExpedition","JourneyFence","JourneySwarm","JourneySwarmCrew","JourneyDrop","JourneyRecall","JourneyTrekCrew","JourneyRestored","JourneyHome")
    Invoke-FluxCapture "StrongholdShots" "-FluxTrial -FluxStronghold -FluxShots" @("TrekDiscovery","TrekMastery","TrekChart","TrekBreach","TrekPaid","TrekRestart","TrekForecast","TrekConditions")
    Invoke-FluxCapture "SwarmRunShots" "-FluxTrial -FluxSwarmRun -FluxShots" @("SwarmFront","SwarmDressing","SwarmCharge","SwarmDistrictBoss","SwarmClear","SwarmRetry","SwarmWarden","SwarmTether","SwarmVictory")
    Invoke-FluxCapture "OpticsShots" "-FluxTrial -FluxOptics -FluxShots" @("Optics00Hip","Optics00Aim","Optics00Boost","Optics00Fire","Optics01Aim","Optics01Boost","Optics01Fire","Optics02Aim","Optics02Boost","Optics05Aim","Optics05Boost","Optics05Fire","Optics20Aim","Optics20Boost","Optics26Aim","Optics26Boost","Optics33Aim","Optics33Boost","Optics37Aim","Optics37Boost","Optics43Aim","Optics43Boost","Optics46Aim","Optics46Boost")
    Invoke-FluxCapture "OldOpticsShots" "-FluxTrial -FluxOptics -ClassicSights -FluxShots" @("OldOptics00Hip","OldOptics00Aim","OldOptics00Boost","OldOptics00Fire","OldOptics01Aim","OldOptics01Boost","OldOptics01Fire","OldOptics02Aim","OldOptics02Boost","OldOptics05Aim","OldOptics05Boost","OldOptics05Fire","OldOptics20Aim","OldOptics20Boost","OldOptics26Aim","OldOptics26Boost","OldOptics33Aim","OldOptics33Boost","OldOptics37Aim","OldOptics37Boost","OldOptics43Aim","OldOptics43Boost","OldOptics46Aim","OldOptics46Boost")
    if($OutriderOnly){return}
}
if ($FurnaceOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "FurnaceShots" "-FluxTrial -FluxFurnace -FluxShots" @("FurnaceJuno","FurnaceCrosscut","FurnaceSpin","FurnaceCairn","FurnacePunch","FurnaceSkyfall","FurnaceTremor","FurnaceBreak","FurnaceBarrage")
    Invoke-FluxCapture "GlasshouseShots" "-FluxTrial -FluxGlasshouse -FluxShots" @("Glasshouse138","Glasshouse139","Glasshouse140","Glasshouse141","Glasshouse142","Glasshouse143","Glasshouse144","Glasshouse145","Glasshouse146","Glasshouse147","Glasshouse148","Glasshouse149","GlasshouseReady","GlasshouseVent","GlasshouseHigh","GlasshouseVolley")
    Invoke-FluxCapture "GardenShots" "-FluxTrial -FluxGarden -FluxShots" @("GardenSow","GardenHedge","GardenCatch","GardenPrism","GardenIris","GardenRay","GardenThornwake","GardenFurrow","GardenFirst","GardenAfter","GardenAuto","GardenNova","GardenMoss","GardenSunLens","GardenDaybreak")
    Invoke-FluxCapture "CrownHandsShots" "-FluxTrial -FluxArcShow -FluxShots" @("FathomThornwakePalm","FathomSunLensPalm")
    Invoke-FluxCapture "NewDeckShots" "-FluxTrial -FluxDeck -FluxShots" @("DeckJUNO","DeckCAIRN")
    Invoke-FluxCapture "NewStudioShots" "-FluxTrial -FluxPortraits -FluxShots" @("StudioJUNO","StudioCAIRN")
    Invoke-FluxCapture "NewStaticShots" "-FluxTrial -FluxPortraits -ClassicPortraits -ClassicLacquer -FluxShots" @("LegacyStudioJUNO","LegacyStudioCAIRN")
    if($FurnaceOnly){return}
}
if ($SummitOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "SummitShots" "-FluxTrial -FluxSummitDuel -FluxShots" @("Duel0Arrival","Duel0Mark","Duel0Break","Duel0Shift","Duel0Partial","Duel0Warning","Duel0Surge","Duel0Core","Duel1Arrival","Duel1Mark","Duel1Break","Duel1Shift","Duel1Partial","Duel1Warning","Duel1Surge","Duel1Core","Duel2Arrival","Duel2Mark","Duel2Break","Duel2Shift","Duel2Partial","Duel2Warning","Duel2Surge","Duel2Core")
    Invoke-FluxCapture "SummitKitShots" "-FluxTrial -FluxSummitKit -FluxShots" @("PeakPreview","PeakTarget","PeakMap","PeakSeals","PeakPrize","PeakApex")
    Invoke-FluxCapture "SummitWorldShots" "-FluxTrial -FluxSummitWorld -FluxShots" @("SummitWorld0","SummitWorld1","SummitWorld2","SummitWorld3","SummitWorld4","SummitWorld5","SummitSeal0","SummitSeal1","SummitSeal2","SummitPass3","SummitPass4","SummitPass5")
    if($SummitOnly){return}
}
if ($AuroraOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "AuroraShots" "-FluxTrial -FluxDungeonReplay -FluxShots" @("DungeonRoutes","DungeonVeteran","DungeonHonours","DungeonBore","DungeonLocks","DungeonMap","DungeonRetry","DungeonResume","DungeonRoom0","DungeonRoom1","DungeonRoom2","DungeonRoom3","DungeonRoom4","DungeonRoom5","DungeonRoom6","DungeonRoom7","DungeonRoom8","DungeonHold0","DungeonHold1","DungeonHold2","DungeonPrize0","DungeonPrize1","DungeonPrize2","DungeonPrize3")
    Invoke-FluxCapture "VaultWorldShots" "-FluxTrial -FluxVaultWorld -FluxShots" @("VaultThreshold0","VaultOverlook0","VaultThreshold1","VaultOverlook1","VaultCoffer1","VaultThreshold2","VaultOverlook2","VaultThreshold3","VaultOverlook3","VaultThreshold4","VaultOverlook4","VaultCoffer4","VaultThreshold5","VaultOverlook5","VaultThreshold6","VaultOverlook6","VaultThreshold7","VaultOverlook7","VaultCoffer7","VaultThreshold8","VaultOverlook8")
    Invoke-FluxCapture "AuroraArmsShots" "-FluxTrial -FluxAuroraArms -FluxShots" @("AuroraSunspoke","AuroraTapper","AuroraHeat","AuroraLockwing","AuroraVault","AuroraArms","AuroraPerks")
    Invoke-FluxCapture "AuroraArtShots" "-FluxTrial -FluxAuroraArt -FluxShots" @("RigSunspokeReady","RigSunspokeAim","RigSunspokeBoost","RigSunspokeFlash","RigSunspokeReturn","RigSunspokeDrop","RigSunspokeExchange","RigSunspokeLoad","RigTapperReady","RigTapperAim","RigTapperBoost","RigTapperFlash","RigTapperReturn","RigTapperDrop","RigTapperExchange","RigTapperLoad","RigCounterflowReady","RigCounterflowAim","RigCounterflowBoost","RigCounterflowFlash","RigCounterflowReturn","RigCounterflowDrop","RigCounterflowExchange","RigCounterflowLoad","RigLongspurReady","RigLongspurAim","RigLongspurBoost","RigLongspurFlash","RigLongspurReturn","RigLongspurDrop","RigLongspurExchange","RigLongspurLoad","RigLockwingReady","RigLockwingAim","RigLockwingBoost","RigLockwingFlash","RigLockwingReturn","RigLockwingDrop","RigLockwingExchange","RigLockwingLoad","RigTineReady","RigTineAim","RigTineBoost","RigTineFlash","RigTineReturn","RigTineDrop","RigTineExchange","RigTineLoad")
    Invoke-FluxCapture "AuroraIronsShots" "-FluxTrial -FluxAuroraArt -ClassicSights -FluxShots" @("IronSunspokeReady","IronSunspokeAim","IronSunspokeBoost","IronSunspokeFlash","IronSunspokeReturn","IronSunspokeDrop","IronSunspokeExchange","IronSunspokeLoad","IronTapperReady","IronTapperAim","IronTapperBoost","IronTapperFlash","IronTapperReturn","IronTapperDrop","IronTapperExchange","IronTapperLoad","IronCounterflowReady","IronCounterflowAim","IronCounterflowBoost","IronCounterflowFlash","IronCounterflowReturn","IronCounterflowDrop","IronCounterflowExchange","IronCounterflowLoad","IronLongspurReady","IronLongspurAim","IronLongspurBoost","IronLongspurFlash","IronLongspurReturn","IronLongspurDrop","IronLongspurExchange","IronLongspurLoad","IronLockwingReady","IronLockwingAim","IronLockwingBoost","IronLockwingFlash","IronLockwingReturn","IronLockwingDrop","IronLockwingExchange","IronLockwingLoad","IronTineReady","IronTineAim","IronTineBoost","IronTineFlash","IronTineReturn","IronTineDrop","IronTineExchange","IronTineLoad")
    Invoke-FluxCapture "BreezeShots" "-FluxTrial -FluxBreezeTrial -FluxShots" @("Breeze2OpticVane","Breeze2OpticStep","Breeze2KilnVane","Breeze2KilnStep","Breeze2FrostVane","Breeze2FrostStep","Breeze2QuayVane","Breeze2QuayStep")
    Invoke-FluxCapture "BreezeLowShots" "-FluxTrial -FluxBreezeTrial -FluxWeather=1 -FluxShots" @("Breeze1OpticVane","Breeze1OpticStep","Breeze1KilnVane","Breeze1KilnStep","Breeze1FrostVane","Breeze1FrostStep","Breeze1QuayVane","Breeze1QuayStep")
    Invoke-FluxCapture "BreezeOriginalShots" "-FluxTrial -FluxBreezeTrial -ClassicBreeze -FluxShots" @("Breeze0OpticVane","Breeze0OpticStep","Breeze0KilnVane","Breeze0KilnStep","Breeze0FrostVane","Breeze0FrostStep","Breeze0QuayVane","Breeze0QuayStep")
    if($AuroraOnly){return}
}
if ($ZenithOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "ZenithShots" "-FluxTrial -FluxZenith -FluxShots" @("ZenithJourney","ZenithCatchup","ZenithClaim","ZenithApex")
    Invoke-FluxCapture "VigilShots" "-FluxTrial -FluxVigil -FluxShots" @("VigilJunction","VigilLocked","VigilOffer","VigilCaptain0","VigilCaptain1","VigilCaptain2","VigilExposed","VigilAward","VigilRecord")
    Invoke-FluxCapture "BuildGuideShots" "-FluxTrial -FluxBuildGuide -FluxShots" @("BuildPacks","BuildChanges","BuildBoss","BuildConfirm")
    Invoke-FluxCapture "RescueShots" "-FluxTrial -FluxRescue -FluxShots" @("LetterCourier","LetterStop","LetterStandard","LetterLock","LetterRush","LetterOffline")
    Invoke-FluxCapture "GlassFocusShots" "-FluxTrial -FluxAuroraArt -FluxShots" @("RigSunspokeReady","RigSunspokeAim","RigSunspokeBoost","RigSunspokeFlash","RigSunspokeReturn","RigSunspokeDrop","RigSunspokeExchange","RigSunspokeLoad","RigTapperReady","RigTapperAim","RigTapperBoost","RigTapperFlash","RigTapperReturn","RigTapperDrop","RigTapperExchange","RigTapperLoad","RigCounterflowReady","RigCounterflowAim","RigCounterflowBoost","RigCounterflowFlash","RigCounterflowReturn","RigCounterflowDrop","RigCounterflowExchange","RigCounterflowLoad","RigLongspurReady","RigLongspurAim","RigLongspurBoost","RigLongspurFlash","RigLongspurReturn","RigLongspurDrop","RigLongspurExchange","RigLongspurLoad","RigLockwingReady","RigLockwingAim","RigLockwingBoost","RigLockwingFlash","RigLockwingReturn","RigLockwingDrop","RigLockwingExchange","RigLockwingLoad","RigTineReady","RigTineAim","RigTineBoost","RigTineFlash","RigTineReturn","RigTineDrop","RigTineExchange","RigTineLoad")
    if($ZenithOnly){return}
}
if ($ApertureOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "ApertureShots" "-FluxTrial -FluxWayfinder -FluxShots" @("AtlasFirst","AtlasSignature","AtlasLocks","AtlasParcel","AtlasReturn","AtlasPeak")
    Invoke-FluxCapture "SanctumShots" "-FluxTrial -FluxVaultWorld -FluxSanctumViews -FluxShots" @("SanctumThreshold0","SanctumOverlook0","SanctumThreshold1","SanctumOverlook1","SanctumCoffer1","SanctumThreshold2","SanctumOverlook2","SanctumThreshold3","SanctumOverlook3","SanctumThreshold4","SanctumOverlook4","SanctumCoffer4","SanctumThreshold5","SanctumOverlook5","SanctumThreshold6","SanctumOverlook6","SanctumThreshold7","SanctumOverlook7","SanctumCoffer7","SanctumThreshold8","SanctumOverlook8")
    Invoke-FluxCapture "SanctumRefShots" "-FluxTrial -FluxVaultWorld -FluxSanctumViews -ClassicSanctums -FluxShots" @("SanctumRefThreshold0","SanctumRefOverlook0","SanctumRefThreshold1","SanctumRefOverlook1","SanctumRefCoffer1","SanctumRefThreshold2","SanctumRefOverlook2","SanctumRefThreshold3","SanctumRefOverlook3","SanctumRefThreshold4","SanctumRefOverlook4","SanctumRefCoffer4","SanctumRefThreshold5","SanctumRefOverlook5","SanctumRefThreshold6","SanctumRefOverlook6","SanctumRefThreshold7","SanctumRefOverlook7","SanctumRefCoffer7","SanctumRefThreshold8","SanctumRefOverlook8")
    Invoke-FluxCapture "ApertureDisplayShots" "-FluxTrial -FluxCabinet -FluxShots" @("CabinetEdges","CabinetLight")
    Invoke-FluxCapture "Optical00Shots" "-FluxTrial -FluxLightTrial -FluxAperture -FluxGrade=0 -FluxEdges=0 -FluxShots" @("Aperture00Snow","Aperture00Relay","Aperture00Nimbus","Aperture00Core","Aperture00Plant","Aperture00Wall","Aperture00Copper","Aperture00Skyline","Aperture00Night","Aperture00Overlook")
    Invoke-FluxCapture "Optical11Shots" "-FluxTrial -FluxLightTrial -FluxAperture -FluxGrade=1 -FluxEdges=1 -FluxShots" @("Aperture11Snow","Aperture11Relay","Aperture11Nimbus","Aperture11Core","Aperture11Plant","Aperture11Wall","Aperture11Copper","Aperture11Skyline","Aperture11Night","Aperture11Overlook")
    Invoke-FluxCapture "Optical20Shots" "-FluxTrial -FluxLightTrial -FluxAperture -FluxGrade=2 -FluxEdges=0 -FluxShots" @("Aperture20Snow","Aperture20Relay","Aperture20Nimbus","Aperture20Core","Aperture20Plant","Aperture20Wall","Aperture20Copper","Aperture20Skyline","Aperture20Night","Aperture20Overlook")
    Invoke-FluxCapture "Optical30Shots" "-FluxTrial -FluxLightTrial -FluxAperture -FluxGrade=3 -FluxEdges=0 -FluxShots" @("Aperture30Snow","Aperture30Relay","Aperture30Nimbus","Aperture30Core","Aperture30Plant","Aperture30Wall","Aperture30Copper","Aperture30Skyline","Aperture30Night","Aperture30Overlook")
    Invoke-FluxCapture "Optical33Shots" "-FluxTrial -FluxLightTrial -FluxAperture -FluxGrade=3 -FluxEdges=3 -FluxShots" @("Aperture33Snow","Aperture33Relay","Aperture33Nimbus","Aperture33Core","Aperture33Plant","Aperture33Wall","Aperture33Copper","Aperture33Skyline","Aperture33Night","Aperture33Overlook")
    if($ApertureOnly){return}
}
if ($TandemOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "TandemShots" "-FluxTrial -FluxTandem -TandemZone=0 -FluxShots" @("Tandem0Locked","Tandem0Board","Tandem0Flight","Tandem0Finch","Tandem0Link","Tandem0Court1","Tandem0Cradle","Tandem0Court2","Tandem0Latch","Tandem0Court3","Tandem0Award")
    Invoke-FluxCapture "TandemRef0Shots" "-FluxTrial -FluxTandem -TandemZone=0 -ClassicCourt -FluxShots" @("TandemRef0Locked","TandemRef0Board","TandemRef0Flight","TandemRef0Finch","TandemRef0Link","TandemRef0Court1","TandemRef0Cradle","TandemRef0Court2","TandemRef0Latch","TandemRef0Court3","TandemRef0Award")
    Invoke-FluxCapture "Tandem1Shots" "-FluxTrial -FluxTandem -TandemZone=1 -FluxShots" @("Tandem1Locked","Tandem1Board","Tandem1Flight","Tandem1Finch","Tandem1Link","Tandem1Court1","Tandem1Cradle","Tandem1Court2","Tandem1Latch","Tandem1Court3","Tandem1Award")
    Invoke-FluxCapture "TandemRef1Shots" "-FluxTrial -FluxTandem -TandemZone=1 -ClassicCourt -FluxShots" @("TandemRef1Locked","TandemRef1Board","TandemRef1Flight","TandemRef1Finch","TandemRef1Link","TandemRef1Court1","TandemRef1Cradle","TandemRef1Court2","TandemRef1Latch","TandemRef1Court3","TandemRef1Award")
    Invoke-FluxCapture "Tandem2Shots" "-FluxTrial -FluxTandem -TandemZone=2 -FluxShots" @("Tandem2Locked","Tandem2Board","Tandem2Flight","Tandem2Finch","Tandem2Link","Tandem2Court1","Tandem2Cradle","Tandem2Court2","Tandem2Latch","Tandem2Court3","Tandem2Award")
    Invoke-FluxCapture "TandemRef2Shots" "-FluxTrial -FluxTandem -TandemZone=2 -ClassicCourt -FluxShots" @("TandemRef2Locked","TandemRef2Board","TandemRef2Flight","TandemRef2Finch","TandemRef2Link","TandemRef2Court1","TandemRef2Cradle","TandemRef2Court2","TandemRef2Latch","TandemRef2Court3","TandemRef2Award")
    Invoke-FluxCapture "TandemMarkShots" "-FluxTrial -FluxTandemMark -FluxShots" @("TandemMark0Cast","TandemMark1Cast","TandemMark2Cast","TandemMark3Cast","TandemMark3Feed","TandemMark4Cast","TandemMark4Feed","TandemMark5Cast","TandemMark5Feed")
    if($TandemOnly){return}
}
if ($AetherOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "AetherShots" "-FluxTrial -FluxAetherGuard -FluxShots" @("Aether1Guild","Aether1Watch","Aether1Walk","Aether1Tell","Aether1Cast","Aether1Broken","Aether1Far","Aether2Guild","Aether2Watch","Aether2Walk","Aether2Tell","Aether2Cast","Aether2Broken","Aether2Far","Aether3Guild","Aether3Watch","Aether3Walk","Aether3Tell","Aether3Cast","Aether3Broken","Aether3Far")
    Invoke-FluxCapture "AetherOldShots" "-FluxTrial -FluxAetherGuard -ClassicLieutenants -FluxShots" @("AetherOld1Guild","AetherOld1Watch","AetherOld1Walk","AetherOld1Tell","AetherOld1Cast","AetherOld1Broken","AetherOld1Far","AetherOld2Guild","AetherOld2Watch","AetherOld2Walk","AetherOld2Tell","AetherOld2Cast","AetherOld2Broken","AetherOld2Far","AetherOld3Guild","AetherOld3Watch","AetherOld3Walk","AetherOld3Tell","AetherOld3Cast","AetherOld3Broken","AetherOld3Far")
    Invoke-FluxCapture "SkyTitheShots" "-FluxTrial -FluxTithe -FluxShots" @("TitheArrival","TitheOffer","TitheChest","TitheRunA","TitheRunB","TitheWard","TitheSignal","TitheInterrupt","TithePrize","TitheDodge")
    Invoke-FluxCapture "WakeShots" "-FluxTrial -FluxWake -FluxShots" @("WakeChoice","WakeFound","WakeWorn","WakeTrail","WakeMaster")
    Invoke-FluxCapture "FieldNotesShots" "-FluxTrial -FluxFieldNotes -FluxShots" @("Guide00","Guide01","Guide02","Guide03","Guide04","Guide05")
    Invoke-FluxCapture "PilgrimageShots" "-FluxTrial -FluxPilgrimage -FluxShots" @("PilgrimageMode","PilgrimageMoss","PilgrimageOffer","PilgrimageEarned","PilgrimageDown","PilgrimageWarden","PilgrimageVictory","PilgrimageReturn","PilgrimageWear")
    Invoke-FluxCapture "MotesShots" "-FluxTrial -FluxMotes -FluxShots" @("Motes00","Motes01","Motes02","Motes03","Motes04","Motes05","Motes06","Motes07","Motes08","Motes09")
    Invoke-FluxCapture "MotesClassicShots" "-FluxTrial -FluxMotes -ClassicMotes -FluxShots" @("MotesClassic00","MotesClassic01","MotesClassic02","MotesClassic03","MotesClassic04","MotesClassic05","MotesClassic06","MotesClassic07","MotesClassic08","MotesClassic09")
    if($AetherOnly){return}
}
if ($BeaconOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "BeaconShots" "-FluxTrial -FluxBeaconGame -FluxShots" @("SignalLocked","SignalBoard","SignalConfirm","SignalArrival","SignalFloors","SignalResume","SignalDeath","SignalKeeper","SignalClaim","SignalAward","SignalOwned","SignalVeteran","SignalGuard0","SignalChart0","SignalCode0","SignalVerse0","SignalExpose0","SignalGuard1","SignalChart1","SignalCode1","SignalVerse1","SignalExpose1","SignalGuard2","SignalChart2","SignalCode2","SignalVerse2","SignalExpose2")
    Invoke-FluxCapture "SignalViewsShots" "-FluxTrial -FluxSignalViews -FluxShots" @("SignalHarbour","SignalGate","SignalGarden","SignalWreck","SignalLocker","SignalArches","SignalCloister","SignalBridge","SignalBelow","SignalCrown","SignalBeam","SignalLantern","SignalReturn")
    Invoke-FluxCapture "BeaconArtShots" "-FluxTrial -FluxBeaconArt -FluxShots" @("BeaconArt415Stock","BeaconArt415Fitted","BeaconArt415Aim","BeaconArt415Cycle","BeaconArt415Exchange","BeaconArt431Stock","BeaconArt431Fitted","BeaconArt431Aim","BeaconArt431Cycle","BeaconArt431Exchange","BeaconArt447Stock","BeaconArt447Fitted","BeaconArt447Aim","BeaconArt447Cycle","BeaconArt447Exchange")
    Invoke-FluxCapture "BeaconIronShots" "-FluxTrial -FluxBeaconArt -ClassicSights -FluxShots" @("BeaconIron415Stock","BeaconIron415Fitted","BeaconIron415Aim","BeaconIron415Cycle","BeaconIron415Exchange","BeaconIron431Stock","BeaconIron431Fitted","BeaconIron431Aim","BeaconIron431Cycle","BeaconIron431Exchange","BeaconIron447Stock","BeaconIron447Fitted","BeaconIron447Aim","BeaconIron447Cycle","BeaconIron447Exchange")
    if($BeaconOnly){return}
}
if ($RivetOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "RivetShots" "-FluxTrial -FluxLoom -FluxShots" @("LoomFirst","LoomLocked","LoomPrimed","LoomRelease","LoomMix","LoomSet")
    Invoke-FluxCapture "RivetActionShots" "-FluxTrial -FluxRivetArt -FluxShots" @("RivetNew00Cycle","RivetNew02Cycle","RivetNew05Cycle","RivetNew06Cycle","RivetNew07Cycle","RivetNew08Cycle","RivetNew09Cycle","RivetNew10Cycle","RivetNew10Floor","RivetNew11Cycle","RivetNew12Cycle","RivetNew24Cycle","RivetNew31Cycle","RivetNew31Floor","RivetNew35Cycle","RivetNew40Cycle","RivetNew44Cycle","RivetNew48Cycle","RivetNew50Cycle","RivetNew52Cycle")
    Invoke-FluxCapture "RivetOldShots" "-FluxTrial -FluxRivetArt -ClassicAction -FluxShots" @("RivetOld00Cycle","RivetOld02Cycle","RivetOld05Cycle","RivetOld06Cycle","RivetOld07Cycle","RivetOld08Cycle","RivetOld09Cycle","RivetOld10Cycle","RivetOld10Floor","RivetOld11Cycle","RivetOld12Cycle","RivetOld24Cycle","RivetOld31Cycle","RivetOld31Floor","RivetOld35Cycle","RivetOld40Cycle","RivetOld44Cycle","RivetOld48Cycle","RivetOld50Cycle","RivetOld52Cycle")
    Invoke-FluxCapture "MachinedShots" "-FluxTrial -FluxMachinedArt -FluxShots" @("MachinedNew05Sight","MachinedNew05Hip","MachinedNew05Cycle","MachinedNew06Sight","MachinedNew06Hip","MachinedNew06Cycle","MachinedNew07Sight","MachinedNew07Hip","MachinedNew07Cycle","MachinedNew07Exchange","MachinedNew08Sight","MachinedNew08Hip","MachinedNew08Cycle","MachinedNew09Sight","MachinedNew09Hip","MachinedNew09Cycle","MachinedNew12Sight","MachinedNew12Hip","MachinedNew12Cycle")
    Invoke-FluxCapture "MachinedOldShots" "-FluxTrial -FluxMachinedArt -ClassicMachined -FluxShots" @("MachinedOld05Sight","MachinedOld05Hip","MachinedOld05Cycle","MachinedOld06Sight","MachinedOld06Hip","MachinedOld06Cycle","MachinedOld07Sight","MachinedOld07Hip","MachinedOld07Cycle","MachinedOld07Exchange","MachinedOld08Sight","MachinedOld08Hip","MachinedOld08Cycle","MachinedOld09Sight","MachinedOld09Hip","MachinedOld09Cycle","MachinedOld12Sight","MachinedOld12Hip","MachinedOld12Cycle")
    if($RivetOnly){return}
}
if ($EstuaryOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "EstuaryShots" "-FluxTrial -FluxEstuaryPlay -FluxShots" @("EstuaryAtlas","EstuaryBoard","EstuaryChoice","EstuaryArrival","EstuaryMap","EstuaryPin","EstuaryStart0","EstuaryVista0","EstuaryRain","EstuaryGuardian0","EstuaryThreat0","EstuaryExpose0","EstuaryChest0","EstuaryRetry","EstuaryPaid0","EstuaryStart1","EstuaryHeroic","EstuaryVista1","EstuaryPollen","EstuaryGuardian1","EstuaryThreat1","EstuaryExpose1","EstuaryChest1","EstuaryReceipt","EstuarySaved","EstuaryPaid1","EstuaryStart2","EstuaryVista2","EstuaryCoil","EstuaryGuardian2","EstuaryThreat2","EstuaryExpose2","EstuaryChest2","EstuaryPaid2","EstuaryAll","EstuaryFinish","EstuaryNext")
    Invoke-FluxCapture "BasinRouteShots" "-FluxTrial -FluxBasinViews -FluxShots" @("BasinEstuary","BasinPier","BasinBeds","BasinPunt","BasinRush","BasinCascade","BasinHerbarium","BasinReward","BasinArcade","BasinCellar","BasinCourier","BasinHoney","BasinPress","BasinLinks","BasinCoil","BasinStorm","BasinKite","BasinSpur","BasinHome")
    if($EstuaryOnly){return}
}
if ($RehearsalOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "RehearsalShots" "-FluxTrial -FluxRehearsal -FluxShots" @("RehearsalEntry","RehearsalDesk","RehearsalSeal","RehearsalSealSnap","RehearsalCounter","RehearsalCompare","RehearsalCrossfire","RehearsalArrows","RehearsalRepair","RehearsalChain","RehearsalLoom")

    if($RehearsalOnly){return}
}
if ($PalimpsestOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "PalimpsestShots" "-FluxTrial -FluxPatterns -FluxShots" @("PatternsArmory","PatternsFirst","PatternsLocked","PatternsMaster","PatternsCatch","PatternsPassage","PatternsMove")

    if($PalimpsestOnly){return}
}
if ($OpalineOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "OpalineShots" "-FluxTrial -FluxOperaPlay -FluxShots" @("OperaDesk","OperaSecond","OperaJetty","OperaFloor","OperaPearl","OperaChime0","OperaGate0","OperaWardrobe","OperaCharge","OperaGate1","OperaReturn","OperaLoft","OperaChime1","OperaChime2","OperaGate2","OperaShell","OperaWarning","OperaHeart","OperaVerse1","OperaVerse2","OperaEncore","OperaBelow","OperaOffers","OperaChoice","OperaReview","OperaRevisit","OperaPaid","OperaVeteran")
    Invoke-FluxCapture "Theatre0Shots" "-FluxTrial -FluxTheatreViews -Theatre=0 -FluxShots" @("TheatreQuay0","TheatreReef0","TheatreTickets0","TheatreLock0","TheatreDressing0","TheatreMasks0","TheatreWires0","TheatreGrid0","TheatreTrap0","TheatreStage0","TheatreBoxes0","TheatreOverture0","TheatreUnlatch0","TheatreCoda0","TheatreEncore0","TheatrePursuit0")
    Invoke-FluxCapture "Theatre1Shots" "-FluxTrial -FluxTheatreViews -Theatre=1 -FluxShots" @("TheatreQuay1","TheatreReef1","TheatreTickets1","TheatreLock1","TheatreDressing1","TheatreMasks1","TheatreWires1","TheatreGrid1","TheatreTrap1","TheatreStage1","TheatreBoxes1","TheatreOverture1","TheatreUnlatch1","TheatreCoda1","TheatreEncore1","TheatrePursuit1")
    Invoke-FluxCapture "Theatre2Shots" "-FluxTrial -FluxTheatreViews -Theatre=2 -FluxShots" @("TheatreQuay2","TheatreReef2","TheatreTickets2","TheatreLock2","TheatreDressing2","TheatreMasks2","TheatreWires2","TheatreGrid2","TheatreTrap2","TheatreStage2","TheatreBoxes2","TheatreOverture2","TheatreUnlatch2","TheatreCoda2","TheatreEncore2","TheatrePursuit2")
    Invoke-FluxCapture "DeparturesShots" "-FluxTrial -FluxDepartures -FluxShots" @("DepartureAtlas","DepartureFirst","DepartureHelp","DepartureLock","DeparturePrep","DepartureEncore")
    if($OpalineOnly){return}
}
if ($FiligreeOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "FiligreeShots" "-FluxTrial -FluxFiligree -FluxShots" @("FiligreeEntry","FiligreeFind","FiligreeStudy","FiligreeReward","FiligreePairs","FiligreeGreave","FiligreeFull","FiligreeLock","FiligreeIgnition")
    Invoke-FluxCapture "FocusHUDShots" "-FluxTrial -FluxFocusHUD -FluxShots" @("FocusDraft","FocusHip","FocusOriginal","FocusClean","FocusNotices","FocusBoth","FocusTight","FocusReturn")
    if($FiligreeOnly){return}
}
if ($TraverseOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "TraverseShots" "-FluxTrial -FluxPassagePlay -PassagePick=0 -FluxShots" @("Traverse0Board","Traverse0Focus","Traverse0Arrival","Traverse0Secret","Traverse0Charge","Traverse0Relay0","Traverse0Relay1","Traverse0Relay2","Traverse0Gate","Traverse0Retry","Traverse0Shell","Traverse0Warning0","Traverse0Core","Traverse0Phase1","Traverse0Phase2","Traverse0Chest","Traverse0Resume","Traverse0Order","Traverse0Review","Traverse0Paid")
    Invoke-FluxCapture "Traverse1Shots" "-FluxTrial -FluxPassagePlay -PassagePick=1 -FluxShots" @("Traverse1Board","Traverse1Focus","Traverse1Arrival","Traverse1Secret","Traverse1Charge","Traverse1Relay0","Traverse1Relay1","Traverse1Relay2","Traverse1Gate","Traverse1Retry","Traverse1Shell","Traverse1Warning0","Traverse1Core","Traverse1Phase1","Traverse1Phase2","Traverse1Chest","Traverse1Resume","Traverse1Order","Traverse1Review","Traverse1Paid")
    Invoke-FluxCapture "Traverse2Shots" "-FluxTrial -FluxPassagePlay -PassagePick=2 -FluxShots" @("Traverse2Board","Traverse2Focus","Traverse2Arrival","Traverse2Secret","Traverse2Charge","Traverse2Relay0","Traverse2Relay1","Traverse2Relay2","Traverse2Gate","Traverse2Retry","Traverse2Shell","Traverse2Warning0","Traverse2Core","Traverse2Phase1","Traverse2Phase2","Traverse2Chest","Traverse2Resume","Traverse2Order","Traverse2Review","Traverse2Paid")
    Invoke-FluxCapture "Passage0Shots" "-FluxTrial -FluxPassageViews -Passage=0 -FluxShots" @("PassageStart0","PassageTransit0","PassageStreet0","PassageSecret0","PassageGate0","PassageIcon0","PassageShutter0","PassagePrize0","PassagePursuit0")
    Invoke-FluxCapture "Passage1Shots" "-FluxTrial -FluxPassageViews -Passage=1 -FluxShots" @("PassageStart1","PassageTransit1","PassageStreet1","PassageSecret1","PassageGate1","PassageIcon1","PassageShutter1","PassagePrize1","PassagePursuit1")
    Invoke-FluxCapture "Passage2Shots" "-FluxTrial -FluxPassageViews -Passage=2 -FluxShots" @("PassageStart2","PassageTransit2","PassageStreet2","PassageSecret2","PassageGate2","PassageIcon2","PassageShutter2","PassagePrize2","PassagePursuit2")
    Invoke-FluxCapture "Passage3Shots" "-FluxTrial -FluxPassageViews -Passage=3 -FluxShots" @("PassageStart3","PassageTransit3","PassageStreet3","PassageSecret3","PassageGate3","PassageIcon3","PassageShutter3","PassagePrize3","PassagePursuit3")
    Invoke-FluxCapture "Passage4Shots" "-FluxTrial -FluxPassageViews -Passage=4 -FluxShots" @("PassageStart4","PassageTransit4","PassageStreet4","PassageSecret4","PassageGate4","PassageIcon4","PassageShutter4","PassagePrize4","PassagePursuit4")
    Invoke-FluxCapture "Passage5Shots" "-FluxTrial -FluxPassageViews -Passage=5 -FluxShots" @("PassageStart5","PassageTransit5","PassageStreet5","PassageSecret5","PassageGate5","PassageIcon5","PassageShutter5","PassagePrize5","PassagePursuit5")
    Invoke-FluxCapture "Passage6Shots" "-FluxTrial -FluxPassageViews -Passage=6 -FluxShots" @("PassageStart6","PassageTransit6","PassageStreet6","PassageSecret6","PassageGate6","PassageIcon6","PassageShutter6","PassagePrize6","PassagePursuit6")
    Invoke-FluxCapture "Passage7Shots" "-FluxTrial -FluxPassageViews -Passage=7 -FluxShots" @("PassageStart7","PassageTransit7","PassageStreet7","PassageSecret7","PassageGate7","PassageIcon7","PassageShutter7","PassagePrize7","PassagePursuit7")
    Invoke-FluxCapture "Passage8Shots" "-FluxTrial -FluxPassageViews -Passage=8 -FluxShots" @("PassageStart8","PassageTransit8","PassageStreet8","PassageSecret8","PassageGate8","PassageIcon8","PassageShutter8","PassagePrize8","PassagePursuit8")
    Invoke-FluxCapture "MetalPassageShots" "-FluxTrial -FluxPassageMetal -FluxShots" @("MetalPassageLocked","MetalPassageCable","MetalPassageRain","MetalPassageSun","MetalPassageStar")
    Invoke-FluxCapture "MetalBasicShots" "-FluxTrial -FluxPassageMetal -ClassicPassageMetal -FluxShots" @("MetalBasicLocked","MetalBasicCable","MetalBasicRain","MetalBasicSun","MetalBasicStar")
    if($TraverseOnly){return}
}
if ($RedoubtOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "RedoubtShots" "-FluxTrial -FluxRedoubtPlay -Watch=0 -FluxShots" @("Redoubt0Departures","Redoubt0Pick","Redoubt0Review","Redoubt0Fortify","Redoubt0Built","Redoubt0Resume","Redoubt0Ready","Redoubt0Map","Redoubt0Counter","Redoubt0Fall","Redoubt0Line","Redoubt0Hit","Redoubt0Held","Redoubt0Repair","Redoubt0Briefing","Redoubt0Commander","Redoubt0Bank","Redoubt0Home")
    Invoke-FluxCapture "Redoubt1Shots" "-FluxTrial -FluxRedoubtPlay -Watch=1 -FluxShots" @("Redoubt1Departures","Redoubt1Pick","Redoubt1Review","Redoubt1Fortify","Redoubt1Built","Redoubt1Resume","Redoubt1Ready","Redoubt1Map","Redoubt1Counter","Redoubt1Fall","Redoubt1Line","Redoubt1Hit","Redoubt1Held","Redoubt1Repair","Redoubt1Briefing","Redoubt1Commander","Redoubt1Bank","Redoubt1Early","Redoubt1Home")
    Invoke-FluxCapture "Redoubt2Shots" "-FluxTrial -FluxRedoubtPlay -Watch=2 -FluxShots" @("Redoubt2Departures","Redoubt2Pick","Redoubt2Review","Redoubt2Fortify","Redoubt2Built","Redoubt2Resume","Redoubt2Ready","Redoubt2Map","Redoubt2Counter","Redoubt2Fall","Redoubt2Line","Redoubt2Hit","Redoubt2Held","Redoubt2Repair","Redoubt2Briefing","Redoubt2Commander","Redoubt2Bank","Redoubt2Home")
    Invoke-FluxCapture "Watch0Shots" "-FluxTrial -FluxWatchViews -Watch=0 -FluxShots" @("WatchCenter0","WatchArch0","WatchStep0","WatchWheel0","WatchLaunch0","WatchCourt0","WatchKey0","WatchPad0","WatchPursuit0")
    Invoke-FluxCapture "Watch1Shots" "-FluxTrial -FluxWatchViews -Watch=1 -FluxShots" @("WatchCenter1","WatchArch1","WatchStep1","WatchWheel1","WatchLaunch1","WatchCourt1","WatchKey1","WatchPad1","WatchPursuit1")
    Invoke-FluxCapture "Watch2Shots" "-FluxTrial -FluxWatchViews -Watch=2 -FluxShots" @("WatchCenter2","WatchArch2","WatchStep2","WatchWheel2","WatchLaunch2","WatchCourt2","WatchKey2","WatchPad2","WatchPursuit2")
    Invoke-FluxCapture "RedoubtArtShots" "-FluxTrial -FluxRedoubtArt -FluxShots" @("RedoubtEngine","RedoubtCritical","RedoubtPad","RedoubtSentry1","RedoubtSentry2","RedoubtSentry3","RedoubtKick","RedoubtCoil1","RedoubtCoil2","RedoubtCoil3","RedoubtLure1","RedoubtLure2","RedoubtLure3","RedoubtConsole","RedoubtLocked","RedoubtUnlocked")
    if($RedoubtOnly){return}
}
if ($PrismOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "PrismShots" "-FluxTrial -FluxStitch -FluxShots" @("StitchPrime","StitchLine","StitchCut")
    Invoke-FluxCapture "WitnessShots" "-FluxTrial -FluxWitness -FluxShots" @("Witness0Face","Witness0Tell","Witness0Cut","Witness1Face","Witness1Tell","Witness1Cut","Witness2Face","Witness2Tell","Witness2Cut","Witness3Face","Witness3Tell","Witness3Cut","Witness4Face","Witness4Tell","Witness4Cut","Witness5Face","Witness5Tell","Witness5Cut","Witness6Face","Witness6Tell","Witness6Cut")
    Invoke-FluxCapture "WitnessOldShots" "-FluxTrial -FluxWitness -ClassicWitness -FluxShots" @("WitnessOld0Face","WitnessOld0Tell","WitnessOld0Cut","WitnessOld1Face","WitnessOld1Tell","WitnessOld1Cut","WitnessOld2Face","WitnessOld2Tell","WitnessOld2Cut","WitnessOld3Face","WitnessOld3Tell","WitnessOld3Cut","WitnessOld4Face","WitnessOld4Tell","WitnessOld4Cut","WitnessOld5Face","WitnessOld5Tell","WitnessOld5Cut","WitnessOld6Face","WitnessOld6Tell","WitnessOld6Cut")
    if($PrismOnly){return}
}
if ($CompassOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "CompassShots" "-FluxTrial -FluxCompass -FluxShots" @("CompassFirst","CompassOption","CompassGear","CompassSaved")

    if($CompassOnly){return}
}
if ($ConfluenceOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "ConfluenceShots" "-FluxTrial -FluxConfluence -FluxShots" @("ConfluenceStart","ConfluenceMarked","ConfluencePaid","ConfluenceNext")

    if($ConfluenceOnly){return}
}
if ($WindstepOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "WindstepShots" "-FluxTrial -FluxWindstep -FluxShots" @("Windstep0Ready","Windstep0Push","Windstep0Fire","Windstep0Skills","Windstep1Ready","Windstep1Push","Windstep1Fire","Windstep1Skills","Windstep2Ready","Windstep2Push","Windstep2Fire","Windstep2Skills")
    Invoke-FluxCapture "WindstepQuietShots" "-FluxTrial -FluxWindstep -ClassicAirware -FluxShots" @("WindstepQuiet0Ready","WindstepQuiet0Push","WindstepQuiet0Fire","WindstepQuiet0Skills","WindstepQuiet1Ready","WindstepQuiet1Push","WindstepQuiet1Fire","WindstepQuiet1Skills","WindstepQuiet2Ready","WindstepQuiet2Push","WindstepQuiet2Fire","WindstepQuiet2Skills")
    if($WindstepOnly){return}
}
if ($VantageOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "VantageShots" "-FluxTrial -FluxBlindside -FluxShots" @("BlindsideApproach","BlindsideQuiet","BlindsideClosing","BlindsideTurn")
    Invoke-FluxCapture "PursuitShots" "-FluxTrial -FluxPursuit -FluxShots" @("Pursuit0Advance","Pursuit0Tell","Pursuit0Contact","Pursuit0Hurt","Pursuit4Advance","Pursuit4Tell","Pursuit4Contact","Pursuit4Hurt")
    Invoke-FluxCapture "PursuitOldShots" "-FluxTrial -FluxPursuit -ClassicPursuit -FluxShots" @("PursuitOld0Advance","PursuitOld0Tell","PursuitOld0Contact","PursuitOld0Hurt","PursuitOld4Advance","PursuitOld4Tell","PursuitOld4Contact","PursuitOld4Hurt")
    if($VantageOnly){return}
}
if ($ZephyrOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "ZephyrShots" "-FluxTrial -FluxZephyrViews -FluxShots" @("Zephyr150","Zephyr151","Zephyr152","Zephyr153","Zephyr154","Zephyr155","Zephyr156","Zephyr157","Zephyr158","Zephyr159","Zephyr160","Zephyr161","ZephyrLift")
    Invoke-FluxCapture "GyresShots" "-FluxTrial -FluxGyres -FluxShots" @("Gyres0Map","Gyres0Lift","Gyres0Set","Gyres0Leap","Gyres0Crossed","Gyres1Map","Gyres1Lift","Gyres1Set","Gyres1Leap","Gyres1Crossed","Gyres2Map","Gyres2Lift","Gyres2Set","Gyres2Leap","Gyres2Crossed")
    if($ZephyrOnly){return}
}
if ($WelcomeOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "WelcomeShots" "-FluxTrial -FluxWelcome -FluxShots" @("WelcomeTitle","WelcomeGuide","WelcomeBoard","WelcomeDistrict","WelcomeWarden","WelcomeReward","WelcomeAtlas","WelcomeLoadouts","WelcomeLoom")

    if($WelcomeOnly){return}
}
if ($ParallaxOnly -or !$PSBoundParameters.Count) {
    Invoke-FluxCapture "ParallaxShots" "-FluxTrial -FluxEncore -FluxShots" @("EncoreOpening","EncoreMap","EncoreReady","EncoreHeld","EncoreHit")
    Invoke-FluxCapture "SkylineShots" "-FluxTrial -FluxSkyline -FluxShots" @("SkylineExpedition","SkylineTidewing","SkylineRookery","SkylineLifeline","SkylineBellgarden","SkylineTidewingPort","SkylineRookeryPort","SkylineLifelinePort","SkylineBellgardenPort","SkylineStill","SkylineCampaign")
    Invoke-FluxCapture "SkylineOldShots" "-FluxTrial -FluxSkyline -ClassicSkyline -FluxShots" @("ClassicSkylineExpedition","ClassicSkylineTidewing","ClassicSkylineRookery","ClassicSkylineLifeline","ClassicSkylineBellgarden","ClassicSkylineTidewingPort","ClassicSkylineRookeryPort","ClassicSkylineLifelinePort","ClassicSkylineBellgardenPort","ClassicSkylineStill","ClassicSkylineCampaign")
    Invoke-FluxCapture "StrataShots" "-FluxTrial -FluxStrata -FluxShots" @("Strata0Entry","Strata0Relief","Strata0Motion","Strata1Entry","Strata1Relief","Strata1Motion","Strata2Entry","Strata2Relief","Strata2Motion","Strata3Entry","Strata3Relief","Strata3Motion")
    Invoke-FluxCapture "StrataOldShots" "-FluxTrial -FluxStrata -ClassicStrato -FluxShots" @("StrataOld0Entry","StrataOld0Relief","StrataOld0Motion","StrataOld1Entry","StrataOld1Relief","StrataOld1Motion","StrataOld2Entry","StrataOld2Relief","StrataOld2Motion","StrataOld3Entry","StrataOld3Relief","StrataOld3Motion")
    if($ParallaxOnly){return}
}
if (!$GalleryOnly -and !$DistrictOnly -and !$FrontierOnly -and !$EclipseOnly -and !$ArcOnly) {
    $newShots=@("LineBurst","LineBreach","LineImpact","LineIon","LineHook","LineRelay","LineMap","LineRumble","LineReward")
    foreach($id in 22..25){$newShots+="LineStudio$id"}
    foreach($id in 24..31){$newShots+="LineDistrict$id"; $newShots+="LineAtrium$id"}
    Invoke-FluxCapture "BreaklineShots" "-FluxTrial -FluxBreakline -FluxShots" $newShots
    if($BreaklineOnly){return}
}
if (!$GalleryOnly -and !$DistrictOnly -and !$FrontierOnly -and !$EclipseOnly) {
    Invoke-FluxCapture "ArcShots" "-FluxTrial -FluxArc -FluxShots" @("ArcBolt","ArcFire","ArcBook","ArcPack","ArcIce","ArcWolf","ArcTome")
    if ($ArcOnly) { return }
}
if (!$GalleryOnly -and !$DistrictOnly) {
    Invoke-FluxCapture "EclipseShots" "-FluxEclipse -FluxShots" @("Rook","Iris","Aegis","Tidal","Eclipse","Citadel","Fault","Umbra","Engraving","WeaponArts","Arms18","Arms19","Arms20","Arms21","Vista1","Vista2","Vista3","Vista4","Vista5","Vista6","Vista7","Vista8")
    if ($EclipseOnly) { return }
    $shots = @("Calibration","Doctrines","Forge","Enamel","Ascension","FLINT","NYX","SOL","Power3","Power4","Power5")
    foreach ($type in 15..22) { $shots += "Contact$type"; $shots += "Blast$type" }
    Invoke-FluxCapture "FrontierShots" "-FluxFrontier -FluxShots" $shots
}
if (!$GalleryOnly -and !$FrontierOnly) {
    Invoke-FluxCapture "DistrictShots" "-FluxExpedition -FluxShots" @("Collection","Operator","District","Controls","Inside","Warden1","Warden2","Warden3","Warden4","Strike1","Strike2","Strike3","Strike4")
}
if (!$DistrictOnly -and !$FrontierOnly) {
    Invoke-FluxCapture "GalleryShots" "-FluxGallery" @("Deploy","Armory","Gunner","Medic","Arcanist","Capstone","Zone1","Zone2","Zone3","Zone4","MOLTEN TITAN","THE SERAPH","Hazard0","Hazard1","Enrage0","Enrage1")
}
