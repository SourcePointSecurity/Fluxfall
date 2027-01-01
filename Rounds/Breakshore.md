# Breakshore implementation and regression

[Player guide](../Breakshore.md) · [Atlas](../Previews/Atlas.html) · [Warden drills](../Previews/Wardens.html) · [Armorer](../Previews/Armorer.html)

## District identity and migration

The first 350 IDs retain their original names and layouts. [The draw](../Source/Flux/BreakshoreRules.h) inserts two new plans into each group of nine and passes a compressed draw number into the existing Rainfront shuffle. The compressed number only selects a plan. The stage seed continues to control combat, cache order and construction. The first three draws remain intact.

An existing unfinished contract can keep its previous selector. `BreakshoreWave` pins a fresh sector and the corresponding Warden rotation. Signed Summit routes keep their accepted stamp. Old medal bits and the first 54 rehearsal numbers retain their meaning. The [save tests](../Source/Flux/BreakshoreTrial.cpp) use in-memory serialization, and the runtime trial checks a pinned sector, a fresh version and a retry.

The new plans use ten regional palettes and ten street arrangements. Each has two halls, three upper routes, four pavilions, four masts and four relays. The [generator](BreakshorePlans.py) checks unique titles, connected open lots and loops. Each coastal region has ten maps. Sailmaker Strand starts at ID 350, Pelican Reaches at 354 and Spindle Delta at 358. Add ten to reach the next variant. With seed 757 the first three coastal draws are Winding Yard in sector 4, Loose Sheet in sector 12 and Catch of Dawn in sector 30. The fixed shoreline camera uses Luffing Row, ID 350, in sector 101.

## Coast routes in five modes

The [player route table](../Breakshore.md#where-to-find-water) uses the shared Campaign, PvE Expedition and Endless Swarm deck. A Summit or another dedicated venue can replace a numbered draw. A fresh Campaign first draws Breakshore on sector 4. That guarantees a wind relay layout. The starting region depends on the seed.

The [Outlands selector](../Source/Flux/OutlandsCoast.h) deals a sandbar to site 12, an ocean rig to 22 and a delta to 27 in each of the nine regions. The coordinates in the guide are C3, E3 and F3. The [Lifeline selector](../Source/Flux/LifelineDeck.h) puts a coastal map at the third and eighth stops in every chapter and the sixth in even chapters. The first five visits are 3, 8, 13, 16 and 18. Each 120-stage circuit contains all 30 coastal plans.

### Running and soaking

The [relay logic](../Source/Flux/Breakshore.cpp) and [tide checks](../Source/Flux/BreakshoreRules.h) operate at street level. Map indicators and collision tests share the same locations. Require ground contact and exclude riding and tether travel. A bridge or airborne pass gives no boost. [Field movement](../Source/Flux/Field.cpp) calls the shared stage before resolving elemental reactions. Paused menus, training, Expedition selection and Swarm resupply suppress crossing rewards.

| Probe | Positive case | Control |
| --- | --- | --- |
| Wind rings | Enter at 3.46 m/s or faster. Enter a different ready ring within 14 s. | Remaining on the same ring past its 8 s recovery gives no second use. |
| Breaker | Move at 2.44 m/s or faster within 1.75 m of the moving crest. | Stand still at the crest or follow it from too far behind. |
| Buoys | Move through the middle 11.44 m while the rods are high. This uses 57% of the 7.8 s cycle. | Cross the center at phase 0.57 or later. |
| Channel | Run at 2.44 m/s or faster with at least 2.38 m/s and 60% of speed downstream. | Run fast across the arrows or against them. |

The [water state](../Source/Flux/BreakshoreSea.cpp) shares one recovery timer across a district’s lanes. A player who catches a tide and immediately changes lanes cannot claim a second reward until that timer expires. A repeat in the same lane also needs an exit. Each wind relay has its own recovery. Haste keeps whichever duration is longer and leaves steering under player control.

Ground enemies in the shallows retain Soaked for 1.38 s after their last supported sample. A [weapon splash](../Source/Flux/Saltwater.h) checks visible targets within 2.55 m and sets 2.45 s of Soaked. Pellets share a 0.28 s check interval. A [reaction](../Source/Flux/Rainfront.cpp) spends Soaked and starts a 2.37 s lock. Conduct can hop to three neighbors, Rime can stun an ordinary opponent between attacks and Steam can hit two neighbors. A distant storm never calls this weapon splash path.

## Encounters

The catalog has 18 physical Warden rigs and 72 playable encounters. Eighteen additional rivals use six new response families across the established rigs. [HighcourtRules](../Source/Flux/HighcourtRules.h) applies a rigid turn and scale to the same capsule endpoints used to draw the warning and resolve damage. The transformation stops after 60% of the warning. The [counter diagrams](../Source/Flux/BreakshoreCounter.h) exercise actual moves against those marks. See [Warden verification](Wardens.md).

[Slipfin, Embermoth, Rimehorn and Forkfin](../Source/Flux/BreakshoreFaunaRules.h) supplement ordinary contact slots. The first two fly, and the other two stay on the ground. Their shared checks cover eight alternating patterns, blocked lanes, precision breaks, attacks and deaths.

## Atmosphere and scenery

The [forecast](../Source/Flux/BreakshoreWeatherRules.h) is sampled from elapsed simulation time. It changes the wind, cloud cover, fog and sun intensity across the earlier districts as well as the new ones. A single unlit section draws a passing shower, cinders, a polar curtain or a forked storm. The echo arrives after the light. Indoor attenuation uses the field's roof query.

For comparison runs use `-FluxWeather=2` for full weather, `-FluxWeather=1` for sparse or `-FluxWeather=0` to turn off the weather field. Compare the ambient weather separately from the ground signs. `-ClassicSpray` removes interactive water contacts, including the test used to wet soles. `-NoWeatherline` turns off the footprint renderer. Omit both flags for the soak and track checks.

[Gate emblems and passing flights](../Source/Flux/BreakshoreVistas.cpp) share two vertex-colored mesh sections. The earliest 44 districts use explicitly chosen trade emblems. Regional identities carry into the later areas. The four flight types use cloth gliders, tethered baskets, split-tail kites and terns. Every Breakshore coast uses terns, with a lower path over the water. The meshes have no collision, shadows or added local lights. Full and sparse settings update at most 24 and 12 times a second respectively. Reduced motion holds both meshes at their last pose. The gate stops updating beyond its visible range.

The [northern landmarks](../Source/Flux/BreakshoreLandmarkArt.h) use 17 original local models. Twelve skyline shapes correspond to the district emblems. Each of the earlier 350 plans has its own combination of bays, height, span and position along the north wall. The four perimeter crowns use **N**, **E**, **S** and **W** and a distinct orientation mark. Markers stay outside the playable bounds. The cardinal crowns stay below the overhead rail path.

The [runtime assembly](../Source/Flux/BreakshoreLandmarks.cpp) builds one northern section and one section shared by the four gates. Neither ticks, blocks movement, casts shadows or adds a light. Weather off and sparse both use the lighter structures. The original comparison setting, dedicated arenas, offshore scenery, island runs and new Breakshore districts retain their existing silhouettes. Use `-ClassicLandmarks` to disable the additions alone.

Run `Rounds\BreakshoreLandmarks.cmd` to check all 350 districts at four climates and two detail settings. It writes a CSV and inspection sheets to `Saved/Release14/Landmarks`. These views use an orthographic software renderer to check the actual triangles, winding, attachment and sign contrast. The separate Unreal check samples the structures from navigable ground. Its footprint line reports CPU mesh buffer allocations, retained normalized source geometry and construction time. These numbers exclude GPU storage.

The native [armorer checks](Armorer.md) cover all 320 designs. Item IDs 0–255 and the earlier wear bytes are unchanged. The third page uses IDs 256–311 for body pieces and 312–319 for bands. A 64-bit ring mask distinguishes all forty bands.

## Coastal plant motion

The [coastal builder](../Source/Flux/BreakshoreBanks.cpp) places sea oats and succulent rosettes above the wet sand, kelp and limpets beside the offshore fenders, and cattails along the delta boardwalks. The old tall, rigid delta leaves remain available with `-ClassicBanks`. The player’s position, ground contact and velocity drive the stems. A splash pushes only plants attached to that channel. Both impulses use a damped return over 0.76 seconds. Each root stays fixed.

The [placement rules](../Source/Flux/BreakshoreBankRules.h) use the district, channel and bank side. All modes share this stage hook. The scene has one mesh section per coast, no ticking component, collision, navigation data, additional lights or cast shadows. Leaves taper to the resting pose between 20.85 and 29.6 metres. The update cap is 15 Hz. Reduced motion restores the resting shape and stops subsequent uploads. `-FluxWeather=1` reduces density.

Run `python -B Rounds/BreakshoreBanks.py` for the [CPU study](BreakshoreBanksStudy.cpp). It compiles the actual vertex builder, wind and contact code and offshore mooring shapes with a small math adapter. The component stub counts submissions. Rendering, physics and lighting are tested separately. The full study produced 8,181,821 checks. It covered 142 beach channels, 328 rig crossings and 192 delta channels at two densities and twelve rates from 12 through 240 Hz. The mooring test checks each stack against the deck. It catches the original gap of 9.5 cm beneath the striped drums.

The route check uses the underlying deck shared by Campaign, PvE Expedition and Endless Swarm, then tests the Outlands and Lifeline orders independently. All 30 coastal cards appeared once per rotation in each order. Four seeds and two rotations per seed produced 8,160 selections, including 720 coastal visits. These are selector checks. A special mission may reserve a different venue.

| Density | Clumps across 30 maps | Peak vertices per map | Peak triangles per map, both faces | Timed recovery checks |
| --- | ---: | ---: | ---: | ---: |
| Full | 5,592 | 16,974 | 29,280 | 67,104 |
| Sparse | 3,316 | 11,316 | 19,352 | 39,792 |

The tallest tip reached 40.58 cm above ground. A conservative bound puts every vertex at least 34.18 cm outside the wet lane, even under simultaneous peak wind and contact. This bound includes variation in the bank width across each leaf's span. The study checks that roots and limpets never move, the triangle pairs have opposite winding, a brief dash crosses the contact area, and each bent patch settles without a continuing update in the distance.

A wind front crosses the bank. A second, smaller gust reaches the seven leaves in sequence. The two seed heads nod at different phases. The replay measures the tip drift after dividing by the flexibility of each leaf. The smallest difference between adjacent leaves was 1.195 cm and the difference between seed heads was 1.955 cm.

The first version left a visible hexagon beneath each plant. The revised rootlets use the same seven vertices and cover at most 176.11 square centimetres per clump. With the same 5,592 full-density placements, mean area dropped from 1,439.83 to 158.97 square centimetres, a reduction of 88.96%.

Use BanksCheck and ClassicBanksCheck for a paired comparison. Both passes use the same entrance lanes, aiming points and clock steps. The [editor trial](../Source/Flux/BreakshoreBanksTrial.cpp) also checks all 30 full-density layouts, actual mesh positions, near and far motion, seed stability during impulses, disposal between maps and the absence of profile writes. To read the originals and both logs together, run the following in PowerShell, setting the first line to the relevant capture directory.

```powershell
$flight = 'Saved/Verification/Visuals/SixteenA'
python -B Rounds/BreakshoreBanks.py --log Saved/Verification/BanksCheck.log --classic Saved/Verification/ClassicBanksCheck.log --frames "$flight/BanksCheck/Saved/Screenshots" --baseline "$flight/ClassicBanksCheck/Saved/Screenshots"
```

The frame reader compares matching pairs at the same resolution. A change counts when one or more RGB channels differ by at least 32 levels. For each habitat it checks the placement of the upper green or gold leaves before and after a splash, then samples the standing opponent's eye, chest and shoulder. A shift of less than 0.19% of the frame width or a change to 3% of the protected enemy area fails the check. These fixed screen regions cover the replay viewpoints.

The paired run used 1,998 checks on all 30 coasts and 312 checks on the three control maps, with no profile writes. All nine pairs passed at 1920 × 1080. The mean change in the six close views was 3.48%. The smallest measured shift in the upper leaves was 9.63 pixels. At least 99.94% of the enemy region stayed below the change threshold. The minimum observed dry margin was 59.22 cm. The median of the per-map mean CPU times was 0.305 ms per update and the largest mean was 0.470 ms. These timings end at mesh submission. They exclude GPU rendering.

## Companion tracks

[ShoreRig](../Source/Flux/ShoreCompanions.cpp) uses the planted feet from the [same pose](../Source/Flux/ShoreKinematics.h) that places the visible joints. The actor's slope and the ankle's yaw both affect the contact. The [escort](../Source/Flux/PetEscort.cpp) only requests marks for visible, nearby, grounded partners. Each mark keeps the actual companion ID. No extra pose or floor query is needed to get the heel position.

In the first replay, the old selection rule skipped the middle left foot on both six-legged shore companions. [Weatherline](../Source/Flux/WeatherlineKinetics.h) now chooses the eligible foot that has gone longest without a mark. A diagonal pair or tripod can leave at most one mark at each touch. With equal opportunities over 72 touches the study counted 18 marks on every foot of a four-legged rig and 12 on each foot of a six-legged rig.

Run `python -B Rounds/BreakshoreTracks.py` to build the [standalone replay](BreakshoreTracksStudy.cpp). It takes the two heel branches from the project and uses a local transform adapter on a flat or inclined plane. The replay covers standing, walking, sprinting and turns in both directions. It uses full and reduced motion and twelve input rates from 12 to 240 Hz. The simulation follows the game's 50 ms step cap.

The study passed 5,750,878 checks. It replayed 2,400 paths and 885,000 frames, then checked another 240 views of the paired shoreline crossing. It also projected the contact point against all 48 exported pad and claw meshes at both levels of detail. Of 23,904 triangles checked, the lowest surface directly over each point was within 4.2 mm of the ground.

All 11 ground companions printed from every foot. All nine flying companions left the surface clear. Of 31,682 marks, 8,280 landed on wet ground and 4,148 carried moisture onto dry ground. Four sprint runs had a gap beyond the 4.4 metre transfer limit. These were Gasket and Mica at 24 Hz in each motion mode. Each gap cleared the water history.

The [transfer tests](../Source/Flux/WeatherlineMarks.h) also check both feet on a landing. A matching pair uses the same amount of moisture and only one step of wear. Split contacts across dry ground and water work in either order. Snow and hot ground clear the residue. The test also covers changes of owner, jumps in position, unsupported edges and clock resets.

After running PetEscortCheck, PartnerViewCheck and ShoreEscortCheck in the editor, check all three logs together.

```powershell
python -B Rounds/BreakshoreTracks.py --all --logs Saved/Verification/PetEscortCheck.log Saved/Verification/PartnerViewCheck.log Saved/Verification/ShoreEscortCheck.log
```

The three editor runs passed 11,588 checks in 69 views. Together they recorded 179 companion prints. Every one of the 11 walkers left tracks, and all nine flying companions left none. Each contact matched its owner. A frame used at most 12 surface probes. No profile was written.

### Walking out of the shallows

The separate [ShoreTracksCheck](../Source/Flux/PetEscortTrial.cpp) stages the traveler beside each of the five shore walkers at Sailmaker Strand. They cross the same channel at 4.5 m/s. The regular escort tests above cover autonomous movement. This close-up controls the path, heading and camera to keep both sets of tracks visible. It uses the live rig, walking rhythm, joint contacts, floor collision, moisture transfer and rendering code. The test checks that both trails fade, share one mesh section and never block movement.

The plane replay predicts 20 boot prints and 45 companion prints. Ten boot prints and 20 companion prints fall on the dry side. It checks three eye heights and both motion settings across all eight frames of the camera hold. The nearest plant root is at least 66.5 cm from a print's outer edge. Inspect the untouched frames to confirm the dark centers read against the sand. The optional image check estimates local brightness differences around the projected sole positions using Pillow and NumPy. A high difference can also come from an edge or a shadow.

```powershell
python -B Rounds/VerifyTogether.py --workers 1 --only ShoreTracksCheck
python -B Rounds/BreakshoreTracks.py --crossing Saved/Verification/ShoreTracksCheck.log
```

For the image check, append `--frames` with the path to the run’s `ShoreTracksCheck/Saved/Screenshots` directory. The five expected filenames end in `11`, `13`, `15`, `17` and `19` before the PNG extension.

## Field stations

[Fresh orders](../Source/Flux/BreakshorePostRules.h) use the campaign seed, physical wave, journey and Swarm surge. The [placement search](../Source/Flux/BreakshorePosts.cpp) consumes the existing navigation flow without changing combat draws. Candidates need an accessible approach and a real supporting floor. The search excludes bridges, objective entrances, supplies, Skystep routes, relay rings and water controls. Each of the two nonblocking models draws two sections. [The map](../Source/Flux/BreakshorePostHUD.cpp) shares its scale with the rest of the chart.

The encounter owns both posts. Starting another sector releases them and creates a fresh decision. Intermission pauses the old pair until the Swarm clock advances. Taking a perk changes only the current fight. A veteran goal can also qualify for a Spark during normal settlement.

The [chart route](../Source/Flux/Breadcrumbs.cpp) leads to the tested aiming spot, 235 cm in front of the model. A route pin follows the remaining leg only when the player explicitly selected a station. It expires with the timed link, a grant, a new order or a courier race. The map uses the existing floor and path data. The [minimap](../Source/Flux/ScopeGoals.cpp) checks the pin against the current order before displaying it. While a signature is active the minimap keeps the route, but the turn prompt beside the sights yields to the threat.

The portable survey below tests the same candidate draws and navigation checks before the engine's physical floor and obstruction tests. It reserves mission and survey sites, route controls and spawn points. The three campaigns produced 4,050 pairs for Campaign, Expedition and Swarm, including a displaced player start for each Swarm surge tested. Both initial directions and both link directions produced **16,200 routes**, including 11,742 with at least one turn. The longest link measured 71.15 m. Supplies, climb layouts and physical obstructions can change the final selection in Unreal.

Run `python -B Rounds/BreakshoreCrossing.py --station-stress` for another 15 complete rotations. This covers a remote start in Clover Exchange on seed 264100382, wave 402, where a previous route measured 102.03 m. A regular jog would leave 0.19 s to stop and turn after accounting for the final 0.35 s focus. The [placement check](../Source/Flux/BreakshorePostPath.h) now looks for a clear connection within 86 m between the two approaches. It reuses the existing route corners and tries a short list of central intersections. If every opposite-side placement fails on a displaced start, it can also try two well-separated sites on one side. Glass Eclipse exercises this fallback on seeds 245236069 and 320693321.

The extended sweep produced **81,000 routes** with 58,383 turns or indirect approaches and a longest second leg of 79.60 m. Neither run lost a pair or failed to find a route. The measurements include approach and handoff routes in both directions. The 86 m limit applies to handoffs only.

The engine fixture checks both pins on twelve real placements, six timed handoffs and the map controls in three modes. The keyboard and gamepad checks use **Left arrow** and **D-pad left** on the open chart and verify that the timer stays paused. The report includes `StationTrial navigation pins=24 transfers=6 pad=2 keyboard=1`.

Run `Rounds\BreakshorePostStudy.cmd` to replay all six ordered pairs across 360,000 seed and surge combinations. The portable trace covers a single grant, a linked grant, interrupted aim and expiry at 13 rates from 12 through 240 Hz.

## Veteran station goals and district reports

The [station goals](../Source/Flux/BreakshoreMerit.h) follow the first claimed perk. The [shot record](../Source/Flux/ShotMarks.h) follows the trigger through pellets and piercing sweeps. A candidate must match the live enemy actor on the same frame and cause positive health loss after mitigation. The goal records that hit once. Only a real dash starts the Stride window. Taking a hit keeps earlier Guard progress and delays further progress by two seconds.

The completion flag lives on the current field. It survives Swarm resupply and disappears on retry. Settlement follows the existing tier check. It needs a positive bounty for that exact district, charges no cost and grants at most one Spark through the existing wallet cap. A full wallet can leave zero room after the usual bounty. Only the credited amount appears in the report. The normal save operation stores the balance and paid district together.

Run `Rounds\BreakshoreMeritStudy.cmd` to exercise the same rules at 11 frame rates. The standalone study passed 20,163,868 checks over 1,020,600 cases and 1,155 timers. It covers the 450 district positions, six difficulty settings, all three goals, wallet limits, scheduling, immediate tier changes, retries and repeated settlement callbacks.

The [Unreal trial](../Source/Flux/BreakshoreMeritTrial.cpp) stages a live contact, feeds the shot pipeline controlled hits and lets the normal campaign, expedition and swarm clear code settle each district. Separate cases test the wallet at its cap and two Sparks below it, a forfeited bounty and a knockout. The trial uses memory-only profiles. The controller and keyboard sequences check the pause, Training, favorite, resume and skip actions. One clear runs to the end of its original timer without input.

Run `python -B Rounds/BreakshoreMeritCheck.py Saved/Verification/Visuals/TwelveA` after MeritCheck and SurfCheck. The [offline reader](BreakshoreMeritCheck.py) compares reported results with saved frames, checks the text regions for the two station rows and reviews eight status captions across three coastal districts. It reads the original PNGs without resizing. Caption contrast compares the text core with the background between the letters and also checks both outside edges.

The first rendered run passed 1,015 assertions. Six receipts and 15 screenshots covered all three rewards, partial and full wallets, a suspended bounty, training and retry. The eight captions in the same run measured at least 10.36 to 1 against their new backings, up from 1.05 to 1 on the previous capture. These are measurements of the sampled text pixels.

## Terrain and pursuit

Run `python -B Rounds/BreakshoreCrossing.py` from the project root. The [portable survey](BreakshoreCrossingStudy.cpp) compiles the arena and its steering rules with the same adapter as the Atlas. It writes a local executable and a list of natural campaign selectors under `Saved/Release14/BreakshoreCrossing`.

The survey draws a full campaign for each of seeds 757, 1729 and 9115. Each district contributes the start, an objective, a constrained position and a raised route where available. One enemy approaches each point from an independent spawn at 345 cm/s. The steering frequency rotates through 24, 30, 60 and 144 Hz. The survey checks floor transitions and fails if a pursuit stalls or ends farther than 95 cm from the destination.

At each point the survey places one signature for every alternate Warden and health phase. It projects the hazard's settled shape, allows 0.27 s to react and checks the destination plus four offsets of 38 cm. A straight run is tried first. If that needs a sprint or has no clear endpoint, a second search measures turns on the actual navigation grid. These are estimates at constant movement speed. Acceleration, physics and other enemies can change the outcome in play.

The three runs covered **4,152 pursuits and 672,624 attack placements**. All 161 placements where a straight route failed had room for a turn. Of all placements, 156 required sprint speed in this model. The smallest margin at full sprint was 0.102 s. The separate attack clock sweep checks seven signatures per sequence, all three phases, hit and dodge outcomes and nine rates from 12 through 240 Hz. The 17,496 repeats ranged from 5.317 to 8.583 seconds between starts. Each sequence is checked against its own tell, recovery and cooldown, with one simulation step of tolerance per transition.

## Live campaign fights

The [input replay](../Source/Flux/BreakshoreCrossingTrial.cpp) starts a fresh, unsaved level 16 Medic at wave eight for each row. The campaign selector must produce both the named district and the intended Warden. All six layouts must have four relay pads. The three coastal arenas must also have an ocean and channels. Once the sector opens, the pilot turns the view at a bounded rate and sends simulated gamepad movement, aim, trigger, jump, dodge, heal and reload inputs. The pilot has to survive the reinforcements and wait for two signature outcomes. The replay checks the clear, wave advance, single reward and any counter medal. A failed case keeps the whole run from passing even when the pilot can proceed to the next case.

| Case | Seed | District | Warden | Response |
| --- | --- | --- | --- | --- |
| 1 | 215 | Orchid Reactor | Gravemast | Step sideways |
| 2 | 189 | Substation | Lacuna Bell | Close the distance |
| 3 | 153 | Sunken Court | Pendrake | Hit in both halves |
| 4 | 1549 | Threadwater, beach | Backrush | Fall back |
| 5 | 18163 | Shrimpboat Run, ocean rig | Gilt Rook | Move clear and stop |
| 6 | 10480 | Delta Loom, channel | Cinderspire | Leave and return |

Use `-FluxTrial -FluxTest -FluxBreakshoreTrial -FluxCrossingTrial -NoGamepad -NoSound -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxPace=60`. This six-fight trial skips the opening siege. To investigate one case, add `-FluxCrossingCase=4` for example. You can include `-FluxSiege` for a single case to play through its opening waves. Diagnostic runs have a separate completion message.

Review the complete run with `python -B Rounds/BreakshoreCrossing.py --log Saved/Verification/CrossingCheck.log`. Add `--case 4` for a corresponding single-case log. The reader checks the time from one warning to the next and the interval after each release. Ordinary windups and Warden signatures have independent timers. It also checks the attack results against the medal and the starts against the [campaign selectors](../Source/Flux/BreakshoreCrossing.h).

Frame samples begin 1.5 seconds after the Warden arrives and stop at its defeat. The timing log includes the median, p95 and p99 for game, rendering, GPU, calls and primitives. A zero reading means the driver supplied no counter. The game thread includes replay overhead and pacing. The figures describe an offscreen development run and cannot predict console frame rate.

The first complete editor replay passed 11,553 checks over 128.40 simulated seconds. All six fights cleared and paid once. The pilot fired 361 shots, reloaded 20 times, dodged 18 times and countered 12 signatures. Each Warden repeated its signature at least once. Intervals between those warnings ranged from 7.83 to 9.83 seconds including time waiting for a clear lane. The log reader checked 2,606 frame samples. Per-fight p95 draw counts ranged from 960 to 1,308.

## Checks

Run the read-only procedural source comparisons from the project root.

```powershell
python -B Rounds/BreakshorePlans.py
python -B Rounds/BreakshoreSounds.py
python -B Art/BreakshorePlate.py
python -B Art/BreakshorePlateSound.py
python -B Rounds/VerifyFrontiers.py 1296 757 all
python -B Rounds/AtlasTest.py
```

Regenerate the [District Atlas](../Previews/Atlas.html) after changing a street plan, route or north landmark. The optional native dump lets the offline browser check compare every coordinate against the game’s layout functions.

```powershell
python -B Rounds/Atlas.py Saved/Release14/LandmarkAtlas/Native
python -B Rounds/AtlasTest.py Saved/Release14/LandmarkAtlas/Views Saved/Release14/LandmarkAtlas/Native
```

The browser check uses isolated, offline Chromium with hardware acceleration disabled. It checks the bearing and silhouette of each of the 350 landmarks, all 1,400 gate letters and synchronized map scale. Press **G** or **View** twice on a marked district to inspect the north wall and return. In Compare, each gold button locates its own landmark. The 100 Breakshore maps have no north wall structures. Station sites vary between runs and appear on the in-game map.

The Unreal automation prefix is `Flux.Breakshore`. The [verification runner](../Verify.ps1) supplies the common non-shipping arguments and disposable profiles. The trials use `-FluxTrial -FluxTest -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60`. Add `-FluxShots` for visual comparisons.

| Switch | Coverage |
| --- | --- |
| `-FluxBreakshoreTrial` | 14 maps, 56 relays, linked rewards, legacy restoration, retries and all three tides |
| `-FluxBreakshoreTrial -FluxVistaRoute` | 20 districts, all four flight shapes, three coasts, geometry safety and reduced motion |
| `-FluxBreakshoreTrial -FluxCrestTrial` | Six moving armor sets, attack cues, protected sightlines and detail budgets |
| `-FluxBreakshoreTrial -FluxReadTrial` | Six warning shapes, interrupted attacks, heavy fire, real boss damage and [contrast under pressure](Contacts.md) |
| `-FluxBreakshoreTrial -FluxCrossingTrial` | Six campaign fights at 30 Hz, repeat intervals, live inputs, completion and rewards |
| `-FluxBreakshoreTrial -FluxSignalsTrial` | Projected Specter and Sapper attacks, physical cover, counter windows and [independent escape checks](Contacts.md#specter-and-sapper-counters) |
| `-FluxBreakshoreTrial -FluxSpray` | Thirty coasts, target visibility, elemental follow-ups and twelve captures. Add `-ClassicSpray` for three controls and nine views. |
| `-FluxBreakshoreTrial -FluxSaltprintTrial` | Thirty shoreline exits, four drying boot prints per visit and a capture on each type of coast. |
| `-FluxBreakshoreTrial -FluxBanksTrial` | Thirty coasts, wet lane clearance, bend and recovery, static at distance and nine views. Add `-ClassicBanks` for nine matching baseline images. |
| `-FluxBreakshoreTrial -FluxMeritTrial` | Three optional station goals, payout caps, knockout and retry, standard and Swarm reports |
| `-FluxBreakshoreTrial -FluxStationTrial` | Twelve live placements, three original modes, ordinary and linked rewards, protected projectiles, cover, cloak and surge reset |
| `-FluxBreakshoreTrial -FluxLandmarkTrial` | Twelve landmarks, four direction plates, navigation, memory, retired scenery and a coastal exclusion |
| `-FluxBreakshoreFauna -FluxSiege` | Four contacts, cover and precision breaks, eight attacks, eight views |
| `-FluxHighcourt -FluxSiege` | 54 alternate Wardens, 162 phases, 54 counters, 54 wins |
| `-FluxWardens` | 72 real practice fights, retries, medals and films |

The escort and footprint checks use their own dispatch in [Verify.ps1](../Verify.ps1). Use `-FluxPetEscort` for the first five partners. Add `-FluxPartnerView` for the next five or `-FluxShoreEscort` for the final ten. The separate `-FluxPetEscort -FluxShoreTracks -FluxShots` case records [five close-ups](#walking-out-of-the-shallows). Use `-FluxWeatherline` for the four slope, landing and slide tests.

## Design references

The goal for each new counter is a readable first attempt and a useful lesson on retry. Denny Yeh describes how previous fights teach a combined final challenge in [this combat design interview](https://blog.playstation.com/archive/2019/02/01/how-god-of-wars-nine-epic-valkyrie-boss-battles-were-created).

We checked street loops and traversal in the layout before adding decorative landmarks, informed by the designers' account of blockouts in [Lazarus Labs](https://blog.playstation.com/archive/2017/05/12/classic-levels-deconstructed-the-beautiful-brutality-of-dooms-lazarus-labs).

The northern structures follow David Shaver’s example of an object that helps a player regain orientation from several viewpoints. [Invisible Intuition, landmark section](https://www.davidshaver.studionightcap.com/DShaver_Invisible_Intuition_DirectorsCut.pdf#page=92)

Station shapes and direction plates convey their meaning through silhouettes and lettering as well as color. [Xbox Accessibility Guideline 103](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103)

The offshore wave profile uses superposed directional waves with controlled steepness. The underlying approach is described in Mark Finch's [Effective Water Simulation from Physical Models](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models).
