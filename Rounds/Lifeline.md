# Lifeline implementation and regression

[Player guide](../Lifeline.md) · [Field walkthrough](../Previews/Lifeline.md)

## What to run

Use a development build for all game replays. The first four checks work without Unreal. Run commands from the project root. The scripted pilots use synthetic input. They do not exercise a physical Xbox controller.

| Question | Check | What to look for |
| --- | --- | --- |
| Can each rescue branch reach a legal departure? | `python -B Rounds/LifelineCheck.py` | The live campaign, squad and convoy rules compile as C++17 and report `PASS`. |
| Are the squad meshes and their colors intact? | `python -B Rounds/LifelineArmor.py` | Six complete operators, all three firearms and the material section counts. |
| Can the full-tour checker distinguish a true extraction from an incomplete run? | `python -B Rounds/LifelineTours.py --self-test` | Valid and deliberately altered receipts are classified correctly. |
| Does the offline briefing match the playable route deck? | [Briefing generator](LifelineBriefing.py) | Run python -B Rounds/LifelineBriefing.py --check and optionally add --browser. |
| Does the radio route a held stick and a D-pad input to the intended teammate? | [Scripted replay](../Source/Flux/LifelineTrial.cpp) | Verify the finished log with `--tactics --convoy --controls --roles assigned`. |
| Do the later routes still support rescuing, defending and boarding? | [Map sweep](LifelineCheck.py) or [depth run](LifelineDepth.ps1) | The sweep checks placement and state changes. The depth pilot actually fights through a full stage. |
| Can every starting operator survive the opener? | [Coastal tours](CoastalTours.py) with `--route 3` | Review 60 independent receipts and their retries. Keep the launch seed with each profile. |

## Offline stage planner

[Open the stage briefing](../Previews/LifelineBriefing.html). It covers the opening 120 stages and the next veteran circuit. The page is read-only, needs no server and has no access to game state. It shows the chapter, condition, route choices and radio and boarding times. The roster, Warden and chapter upgrade require a separate reveal. Every new stage hides those details again.

Run **python -B Rounds/LifelineBriefing.py --check** to detect stale content. Use **--write** to regenerate the page after changing the rules or labels. The generator compiles a temporary C++17 probe against the same campaign, deck, pressure, convoy and accounting headers as the game. It samples 512 seeds per stage to confirm cell and non-cell times, checks every depot and crew payout against the independent depth rules and reads names and chapter labels from the game HUD and campaign files. Only chapter finales have a fixed commander.

The optional bank calculator uses the live Tier, Next, BankCap and Bump rules and the rank labels in the extraction report. It estimates the fewest depots needed to reach the next rank while keeping the player's prism and crew assumptions.

Adding **--browser** exercises all route choices in offline Chromium with Playwright. It checks totals, bank thresholds, route suggestions, stage wrapping, resets, opt-in reveals, keyboard access, network isolation and widths from 320 to 1920 pixels. Use **--path** with a staged copy of the HTML to check the exact output outside the source tree.

## How a sortie works

The [campaign](../Source/Flux/LifelineCampaign.h) defines the chapter, circuit, patrol and Warden family. The [deck](../Source/Flux/LifelineDeck.h) determines the physical district. The [run](../Source/Flux/Lifeline.cpp) owns three operators, the current objectives, the escort and the lift. Each operator has a separate target, ammunition, position, cooldowns and order timer. The [team simulation](../Source/Flux/LifelineTeam.cpp) keeps those values current even when an operator leaves the camera view.

The [radio](../Source/Flux/LifelineSignals.cpp) separates the person addressed from the action selected. The [tactical rules](../Source/Flux/LifelineTactics.h) keep paid support available to the whole squad. The [HUD](../Source/Flux/LifelineHUD.cpp) shows the active command, duration, charges, map and alternate rescue. For a manual check, aim at an open point, order the medic to hold, order a close guard from the breacher and mark a live enemy for the scout. Hit the mark while the post is still active. Check that only the scout returns to formation. Recall the whole team and check that all three assignments clear.

The [rescue rules](../Source/Flux/LifelineRescue.h) and [convoy movement](../Source/Flux/LifelineConvoy.cpp) handle branch selection, contested stops, recovery from a blocked route, travel and boarding. A completed job or a dead Warden alone must never count as a successful extraction. Confirm the final credit against the cargo estimate and check the freight balance after a failed sortie.

## Scripted replay

For a base replay use `-FluxTest -FluxTrial -FluxLifeline -RenderOffscreen -NoGamepad -DisablePlugins=XInputDevice` with an isolated test profile. For every district add `-FluxLifelineSweep -FluxAllGuests`. Collect logs outside the source tree. Example checks for the launcher’s standard verification directory follow.

```powershell
python -B Rounds/LifelineCheck.py --log Saved/Verification/LifelineCheck.log --roles assigned --tactics --convoy --tracking --controls
python -B Rounds/LifelineCheck.py --log Saved/Verification/LifelineSweepCheck.log --roles assigned --tactics --convoy --tracking --controls --require sweep --pressure
```

### Radio checks

Add **--training** to require class XP earned during this deployment, valid class rank, unspent skill and echo points, a clean reset of the deployment tally and retention of earned class XP through a timeout.

Use the replay checker's controls flag to verify that View alone opens and closes Settings. LT plus a quick View tap must let the combat simulation advance on the press frame. Holding the chord enters the radio. The pilot cycles recipients with RB and keeps the shoulder pressed across a release. Spell casts, Nova, blade strikes and ammo must remain unchanged. The chart must still use RB for the campaign.

The same check selects Sky Lances, then disconnects a simulated pad on the tick that releases View and the fire trigger. The radio must close with all three charges intact. After a neutral reconnect the pilot opens the radio again, then interrupts it through the suspended handoff path. Both interruptions must leave the order count, charges and pending strike unchanged. Use synthetic input for this test.

Use `--roles assigned` with the live replay checker to require separate medic, breacher and scout orders, UI priority over a held stick, protected trigger input, release after a kill or timeout and a final squad recall. Use `-ClassicLifelineOrders` on the engine trial and `--roles classic` on the checker to run the six-action radio without individual control.

## Patrols and counterplay

The [pressure rules](../Source/Flux/LifelinePressure.h) leave the opening two districts intact. From district 3, the [live director](../Source/Flux/LifelinePressure.cpp) coordinates flanking troops, Warden links and boarding lanes. It uses weak actor references because a chain reaction can remove and replace a bot slot in the middle of one attack. Marks, stuns, separation and cover interrupt an active guard. The hit handler checks the connection again at impact. A direct critical hit bypasses part of the protection.

The [chart layout](../Source/Flux/LifelineChart.h) preserves the player marker and places each label at the closest free position. The portable checks cover 16 markers together at the center, at all four margins and in all four corners. They check visibility and the no-overlap rule. The same suite runs the learner stick at seven rates from 20 to 120 Hz.

The patrol audit covers 240 route slots. It checks all three roles, the first formation, relief conditions and the seven rates from 20 to 240 Hz. Use `--tracking` on a staged replay for the three scope markers, the address dot and the rescue state. Add `--pressure` on a sweep or tour to verify a real protected impact, same-frame mark, warning before movement, interruption without a free kill and a complete opposing rush into the lift.

Run the same stage, seed, rate and pilot twice with [LifelineDepth.ps1](LifelineDepth.ps1). Use `-ClassicPressure` on one run. The native test switch is `-ClassicLifelinePressure`. The two reports cover the same contract and starting build. The choices of the enemies and the pilot can diverge after first contact. The `LifelineDepth pressure` record separates hits on allies from sampled drops in player health and shield. It counts allied shots by role, ability uses, link time, absorbed damage and boarding attempts that were interrupted or reached the ring. An unresolved rush at the moment of departure can leave the last two totals below the number of attempts. The ordinary mission receipt still decides whether the crew extracted.

Compare the two generated folders with `python -B Rounds/LifelineCheck.py --compare-depth <control> <live>`. For one district, give the two individual log files. The checker accepts earlier control measurements from before the pressure update. It rejects mixed stages, changed launch conditions, different starting profiles and a missing pressure record in the live run. Each pair shows the control first and the live run second. The Warden column spans initial sighting to unlock. Contested seconds count only while the player is aboard.

## Squad rendering

Each ally wears a full articulated suit. The runtime draws one shared clothing material per moving armor piece and keeps separate facial and weapon surfaces. The medic, breacher and scout retain all 57 moving components and their shadows. Out-of-view poses can update less often. Movement, weapon cooldowns, target selection and treatment still run each simulation tick. A shot always updates its muzzle position first.

## Full mission pilots

Run `./Rounds/LifelineDepth.ps1 -Stage 10,45,120 -Seed 757` in PowerShell. Repeat with `-Lean` or `-Drift` for matched comparisons. The runner keeps separate editor settings for each district and writes the logs under `Saved/Verification/Depth/`. The [pilot](../Source/Flux/LifelineDepth.inl) enrolls the normal starter before applying the simulated career.

A **depth run** tests one live mission with a new in-memory profile. Add `-FluxTest -FluxTrial -FluxLifeline -FluxLifelineDepth=60 -FluxLifelineDepthSeed=757 -NoGamepad -DisablePlugins=XInputDevice -RenderOffscreen -NullRHI -UseFixedTimeStep -FPS=30` to the non-shipping test launch. Use 1 through 120 for the opening circuit or 121 through 240 to play the same stage numbers on the next veteran circuit. The simulated career gives the starter weapon a share of earned XP and spends ordinary skill points. The pilot has the standard permanent pet and keeps the rest of the starting kit.

Use `-FluxLifelineLean` to halve estimated lifetime kills and use a smaller share of XP for the gun. Use `-FluxLifelineDrift` independently to test slower steering and delayed retargeting. Compare the same district and seed. Once deployed, the pilot receives no artificial healing, travel or objective completions. The test ends at extraction, defeat, 1,175 simulation seconds or nine minutes of wall time.

Check each closed log with `python -B Rounds/LifelineCheck.py --depth-log <log>`. Repeat the flag for several logs. A passing receipt confirms a valid outcome and unchanged storage. Inspect `result` for an actual lift or defeat. Compare escorted distance, longest stall, time with low health, revives, contest time, team kills and freight. These are simulated controller runs. They cannot estimate how long a new player spends reading the map or deciding which route to take.

### Paired support

At stage 11, personal Close Guard on the medic enables triage with a paid Field Kit. Personal focus on the scout enables limited guidance with a paid Sky Lances call on the same actor. The breacher can add disruption at short range against a linked Warden. [Portable gates](../Source/Flux/LifelineAssist.h) and [live assistance](../Source/Flux/LifelineAssist.cpp) preserve the normal charges and three pulses. Use -ClassicLifelineAssists in a development build for comparison.

The [stage 120 rehearsal](../Source/Flux/LifelineAssistTrial.inl) runs during the existing route tour and sweep after the rendering budget sample. It uses the command handler for individual orders and synthetic Xbox controls for both paid calls. Add -FluxShots and -FluxAssistShots to record the two wheel previews. Use **--assists** on the replay log to require the contact revive, direct Warden hit, one disruption, fixed remaining pulses and cooldown check. Omit this flag for the short replay and classic comparisons.

### Beginner controls and natural losses

Run a short ramp on the same seed, then change only the starting career. A second seed helps separate a difficult layout from a persistent balance issue.

~~~powershell
./Rounds/LifelineDepth.ps1 -Learner -Stage 1,3,5,10,45,120 -Seed 757
./Rounds/LifelineDepth.ps1 -Learner -Lean -Stage 45,120 -Seed 757
~~~

The learner pilot uses the actual right-stick axes with the normal controller filter. Its [stick policy](../Source/Flux/LifelineLearner.h) limits travel to 84%, waits 320 ms before firing at a new target and aims at the body first on ordinary enemies. It uses the starter gun, healing, Nova and an emergency field kit. It does not automate skill chains, lead moving targets or directly set the camera. It still knows the route, can react to danger zones and alternates depot choices. Treat these as repeatable stress cases, with no claim that the times predict human performance.

The engine switch is -FluxLifelineLearner. Choose either -Learner or -Drift. The lighter career and classic-pressure comparison can run with either. A control record counts direct camera updates, raw right-stick samples, firing and advanced button combinations. A retention record checks the bank, stage number, losses, owned guns, weapon mastery and player XP at settlement. A natural defeat can pass the test only when it keeps all field progress, grants zero extraction rewards and records exactly one loss. The runner checks the isolated settings directory for unwanted profile files.

### Veteran circuits

Run **./Rounds/LifelineDepth.ps1 -Learner -Lean -Stage 121,125,180,239,240 -Seed 757** to stress the restart, the fifth mission, a midpoint commander, a field Warden and the final commander with a lighter career. Omit **-Lean** to compare a normally equipped pilot. The second circuit retains all twelve upgrades and starts under full pressure with six pickups.

The **LifelineDepth circuit** record identifies tour, page, upgrades, initial and remaining rescues, the Warden outcome and health, allied kills and revivals. The three role values follow medic, breacher and scout order. A 2 means standing, 1 means down and 0 means lost. Review these alongside the loss and retention records, especially on under-equipped runs. Winning requires a defeated Warden and a real extraction.

### Return route comparison

Use **-RescuePilot** on one copy of a matched depth run. The default pilot starts protecting the lift as soon as the Warden falls. The rescue variant continues helping fallen squadmates within 8.4 m on the return journey. Once both the pilot and the tender arrive inside the ring, both variants keep their rescue targets within 3.55 m of its center. This switch changes test inputs only.

The **LifelineDepth approach** record gives the pilot policy, frames spent seeking help targets on the return trip, standing crew after the Warden and on arrival, revivals between those moments, and the capture mask. A crew value of -1 means that checkpoint was never reached. Compare two matched log folders with **python -B Rounds/LifelineCheck.py --compare-return CONTROL RESCUE**. The checker rejects different seeds, frame rates, gear, controls and rendering modes.

The **LifelineDepth deck** record measures time on the lift. Divide **overlap** by **aim** for the share of aimed or firing time when a nearby ally crossed the shot line. This estimate uses a 48 cm radius within 6.85 m of the eye and counts each frame once. It cannot tell whether a shot actually hit anything. Divide **outside** by **roleSeconds** for the fraction of combined standing crew time spent beyond the ring. Both measures exclude crew helping a casualty or holding a designated post. Skip ratios with zero denominators. **sides** counts breacher crossings beyond an 85 cm margin on each side of the approach line.

Add **-Shots** to render offscreen at 1920 × 1080. For example, **./Rounds/LifelineDepth.ps1 -Stage 121 -Seed 757 -Learner -RescuePilot -Shots** captures the Warden, return, a casualty, arrival, a contested lift, the final approach and the debrief when those events occur. Check the isolated Stage121/Saved/Screenshots directory. The pilot sends neutral input while waiting up to 1.25 seconds for the final image. The reported mission time stops at the result. Without **-Shots**, the runner keeps its usual NullRHI mode. All runs disable physical controller input.

### Lift visibility and radio lesson

Run both halves with the same editor, seed, stages, gear, camera, frame rate and rendering mode. Save the folders printed at launch. Each comparison accepts two matching folders or two individual stage logs. A matching seed gives the same contract. Movement and fighting may diverge before the lift, so compare several runs.

~~~powershell
./Rounds/LifelineDepth.ps1 -Learner -RescuePilot -Stage 121,125 -Seed 757 -ClassicStance
./Rounds/LifelineDepth.ps1 -Learner -RescuePilot -Stage 121,125 -Seed 757
python -B Rounds/LifelineCheck.py --compare-stances CLASSIC EASED

./Rounds/LifelineDepth.ps1 -Learner -RescuePilot -Lean -Stage 121,180 -Seed 757
./Rounds/LifelineDepth.ps1 -Learner -RescuePilot -Lean -Stage 121,180 -Seed 757 -CoachLances
python -B Rounds/LifelineCheck.py --compare-lances CONTROL TAUGHT
~~~

**-ClassicStance** passes **-ClassicLifelineStance**. The **LifelineDepth posture** record compares potential sightline overlap for the old stance and the displayed pose on the same frames. Both estimates use the same 174 cm standing height and the rig's 37 cm hip travel. They approximate a teammate's silhouette. Check the rendered view to see the actual helmet, weapon and camera offset. **peeking** totals crew time when a blocked muzzle requested a higher stance. The shot still requires a clear path.

**-CoachLances** passes **-FluxLifelineCoachLances** and requires **-Learner**. A visible intruder, two charges and a ready strike are required for the actionable tip. Six contested seconds unlock it. A brief handoff between intruders hides the tip without resetting progress. Stepping off the lift or clearing the ring for a full second resets the delay. A preview of up to 2.5 seconds lets the player aim while waiting for the second charge or the support cooldown. The preview cannot spend the 4.5-second ready hint. Revives and rush warnings interrupt both. They resume after 0.85 quiet seconds. A paid lance on the lift ends both hints.

**LanceOrderCheck** holds a single durable enemy inside the opening lift. This private rehearsal starts with one charge and a cooling strike. The normal timers and synthetic LT, View and right-stick events must produce one paid call. Each pulse records real HP loss on the designated enemy before any other actor can attack. The rehearsal ends before a payout. In normal learner runs a viable opportunity may never occur, even after a long contest.

The operator and tender start at the very same point. The test requires a floor marker during overlap, a continuous slide to a reachable berth at least 2.11 m away, an unobstructed breacher flank and uninterrupted boarding eligibility. A blocked route must never push the player, teleport the tender or advance the winch. Check **18-Standby**, **19-Lances** and **20-Launch** for the two-charge prompt, the unobstructed sightline and the first verified impact. The rehearsal uses the production formation, camera and strike logic.

~~~powershell
python -B Rounds/LifelineCheck.py --lance-log Saved/Verification/LanceOrderCheck.log
~~~

The coached pilot needs 0.4 seconds of uninterrupted reading and a normal thumbstick aim at an intruder. It tries the ordinary LT, View and right-stick gesture at most once. Immediate health needs still come first. The **LifelineDepth lesson** record reports visible frames and seconds, attempts, frames with the wedge selected, paid calls and pulses delivered. **covers** means the selected blast radius includes the center of the ring in plan view. It does not imply a hit. Zero seconds means there was no opportunity. If the wheel opened but the call failed, compare **selected** and **calls**.

### Every operator

A separate fresh-profile test starts at the title screen with a new operator and the default permanent partner. The shared HarborRun controller selects Lifeline and hands off at 16 seconds. The pilot uses simulated Xbox inputs and a turn-limited camera to complete the two jobs, navigate the rescue, intercept the Warden and board. Even-numbered pilots take the direct route. Odd-numbered pilots choose a depot on the map. It can lose an attempt and retry. The game records team members brought home separately from actual revives.
* Run `python -B Rounds/LifelineTours.py --self-test` to exercise the receipt parser. Run `python -B Rounds/LifelineTours.py --logs <folder>` on a complete 60-operator set. It checks the seeded contract, tender distance, chosen rescue, boarding, phase order, real shots, retries, partner rig presence, extraction, freight and absence of profile writes. It also totals squad and partner contributions.

## Rendering checks

[The batch builder](../Art/LifelineBatch.py) calls [LacquerBake](../Art/LacquerBake.py) in squad mode. It reuses the installed 4096 × 4096 clothing weave. Authoring an absent material with the Unreal PythonScript commandlet requires rendering and must finish with `LIFELINE WEAR PASS M_LifelineWear`. The builder refuses to overwrite existing content. The shipped material needs no rebuilding.

* Run `python -B Rounds/LifelineArmor.py` to inspect the six character rigs, three gun assemblies, garment colors and section counts. This source check cannot measure GPU frame time.
* Add **--compare** followed by the batched and classic screenshot folders to compare the eight shared frames from two synchronized rehearsals. The optional comparison uses Pillow and NumPy. It reports mean absolute RGB error and the percentage of pixels differing by more than 12 in any channel.
* Add **--tactics** to the LifelineCheck log command for explicit evidence of a live Gasket rig, operator rescue, sightline clearance, a player-issued hold and two simultaneous treatments.
* Use **-FluxLifelineBudget** on a rendered rehearsal for a count of components, sections, triangles, lamps and CPU pose time during the first exchange. A tour or sweep samples the last stage too. Add **-ClassicLifelineArmor** to compare the original material bindings. Pass **--armor batched** or **--armor classic** to the log checker for the corresponding evidence.

## Warden arrival

On a delayed Warden district with a selected Highcourt form, the game remembers the host and waits for the gameplay screen. It requests the signal material, the Highcourt material, the shared plate and one elemental foil. The sector owns this asynchronous request. A separate worker builds the selected armor panels using only private CPU buffers. The game thread still creates all components and materials. Changing sectors cancels outstanding work. A late request falls back to building the missing set on the game thread, which can still stall. Missing materials, invalid texture sizes and malformed panels produce warnings. The original 18 host forms need no Highcourt overlay. A cleared Outlands site makes no request, apart from the final defense at Home.

Run the portable check from the project root. It compiles the production selection and queue methods against a simulated streamable manager, checking all 450 districts, the 54 overlay cards, legacy and signed routes, interrupted requests and Home. This verifies decisions and references. Only real editor traces measure timing.

~~~powershell
python -B Rounds/LifelineHitches.py --check
./Rounds/ProfileCampaign.ps1 -Scenario Lifeline -Quality Auto60 -ClassicCourtLookahead
./Rounds/ProfileCampaign.ps1 -Scenario Lifeline -Quality Auto60
python -B Rounds/LifelineHitches.py --compare CONTROL_DIRECTORY PREPARED_DIRECTORY
./Rounds/ProfileCampaign.ps1 -Scenario Lifeline -Quality Auto60 -ClassicCourtMesh
python -B Rounds/LifelineHitches.py --compare-mesh SURFACE_DIRECTORY PREPARED_DIRECTORY
~~~

Use two fresh editor processes with the same renderer, adapter, resolution and fixed rate. Keep capture jobs serial. Repeat for Campaign, Expedition, Swarm and Outlands. Pair `Trace.log` files or their directories in control-first order even when reversing launch order. The comparison checks route completion, stage, seed, host, armor identity, triangles, parts, handle readiness and all four resolved references. The `FluxCourtPlan` receipt records the pre-request memory state. On `FluxCourtFit` the ready mask uses bits 1, 2, 4 and 8 for signal, material, plate and foil. Check both the reveal frame and the one-second neighborhood, then the request frame and following second for displaced work. A streaming flush log records the frame of the wait and cannot identify its package by itself.

**-ClassicCourtLookahead** disables both jobs. **-ClassicCourtMesh** keeps the material request active while the game thread builds the panels. The **--compare-mesh** check requires all four assets ready in both captures, the same number of panels and successful use of the complete prepared set. Unreal automation **Flux.Lifeline.Extraction** checks cancellation before and after publication, all 54 overlay forms, and per-vertex parity with the synchronous decoder on the four forms used in these five timings.

The first paired runs isolated material loading before the CPU worker was added. Each row represents one offscreen editor run per setting on the same PC with Auto60 at 1920 × 1080 and 30 simulated updates per second. Values are wall-clock milliseconds. The wave change is a separate transition later in the recording.

| Mode | Form | Reveal, ordinary → prepared | Full armor fit, ordinary → prepared | Wave change, ordinary → prepared |
| --- | ---: | ---: | ---: | ---: |
| Campaign | 26 | 42.87 → 31.70 | 29.89 → 13.00 | 40.77 → 42.65 |
| Expedition | 50 | 58.40 → 39.63 | 35.80 → 18.52 | 46.14 → 47.03 |
| Swarm | 14 | 63.79 → 41.85 | 38.75 → 16.29 | 48.63 → 40.88 |
| Outlands | 36 | 56.03 → 39.21 | 35.09 → 18.76 | 17.73 → 17.60 |
| Lifeline | 36 | 50.56 → 41.11 | 29.82 → 20.40 | 30.24 → 38.79 |

All five control reveals triggered a streaming flush. All five prepared reveals found four assets resident with no flush. The average improvement for these arrivals was 15.67 ms. This comparison does not predict a whole-game frame rate or a general transition improvement. Four later Outlands site transitions still cost 141–197 ms in the prepared run, including the work of rebuilding each site.

### Armor panels

The second set of matched runs kept the four finish assets resident in both processes. The control used **-ClassicCourtMesh**. The change moves the selected armor file reads, triangle conversion, UVs and normals off the game thread. The two processes had identical piece and triangle counts. The Unreal check compared 171,846 vertices with the direct path on forms 14, 26, 36 and 50. It also verified the authored counts of all 54 forms and cancellation before and after a job published its data.

| Mode | First reveal, direct → worker | Armor fit, direct → worker | Next wave, direct → worker |
| --- | ---: | ---: | ---: |
| Campaign | 21.98 → 14.01 | 11.53 → 3.59 | 44.04 → 43.31 |
| Expedition | 36.98 → 25.06 | 17.71 → 6.24 | 44.17 → 41.46 |
| Swarm | 40.50 → 28.81 | 15.24 → 4.42 | 40.50 → 42.19 |
| Outlands | 39.79 → 26.25 | 17.62 → 6.14 | 17.44 → 17.75 |
| Lifeline | 41.65 → 25.88 | 18.14 → 6.66 | 28.49 → 29.07 |

On this run the mean first reveal fell from 36.18 to 24.01 ms. Across the five routes, 25 frames between submission and reveal exceeded 33.3 ms in the control and 20 did so with the worker. The initial scene still took substantially longer and the four later Outlands site changes took 128–192 ms with the worker. The two tables use different fresh runs. Their improvements should not be added.

### Underlying bodies

Lifeline, Outlands and Swarm can also prepare the exact base files of the beacon, Rootwake, Carillon and Orrery rigs. The [shared finale lists](../Source/Flux/DistrictWarm.cpp) contain 35 files across those four binders. The active Warden needs at most eleven. Campaign and Expedition retain their existing budget. A body job publishes independently of the armor and can only supply a requested name to the matching principal actor, district, journey and profile. A missing, interrupted or late job uses the standard shape decoder at the point of demand.

~~~powershell
./Rounds/ProfileCampaign.ps1 -Scenario Swarm -Quality Auto60 -ClassicCourtHost
./Rounds/ProfileCampaign.ps1 -Scenario Swarm -Quality Auto60
python -B Rounds/LifelineHitches.py --compare-host PANELS_DIRECTORY PREPARED_DIRECTORY
~~~

Repeat for **Lifeline** and **Outlands**. Both captures must use the same number of uncached shapes and have the armor ready. **FluxCourtBody** lists the total keys, files sent to the worker, actual cold requests and successful transfers. Another scene object can load a shape between request and reveal, so the number of cold requests can be smaller than the number queued. **bindMs** covers the time from entering the hostile body binder to the start of the armor fit, including setup that remains on the game thread.

The following editor runs compare only base file preparation. Both sides had all four materials resident and used the prepared panels. Each route ran once per setting at 1920 × 1080, Auto60 quality and 30 simulation steps per second. All times are measured milliseconds. The Warden appeared at full internal resolution in every run.

| Mode | Base files used | Body setup, direct → worker | First reveal, direct → worker | Next wave, direct → worker |
| --- | ---: | ---: | ---: | ---: |
| Lifeline | 6 of 6 | 15.00 → 10.14 | 32.31 → 22.74 | 29.51 → 31.01 |
| Outlands | 6 of 6 | 13.09 → 9.26 | 26.24 → 23.32 | 17.80 → 17.70 |
| Swarm | 8 of 8 | 20.05 → 15.16 | 28.44 → 23.93 | 40.46 → 41.98 |

The mean Warden frame fell from 29.00 to 23.33 ms. Each body job took 3.72 to 5.37 ms on its worker. The Unreal regression checked all 35 base files, 55,464 faces and 184 sections, including cancellation and stale requests.

Treat these as three individual comparisons. The number of enemies alive at the Lifeline reveal varied from five to seven. The 99th percentile during continuous play went from 9.21 to 8.57 ms in Lifeline, 11.76 to 10.72 in Outlands and 11.28 to 11.91 in Swarm. Continuous play skips the first 30 ticks of a new state or district. The four later Outlands district changes still took 131 to 177 ms with preparation enabled. Evaluate those transitions separately and keep the three Warden experiments separate when reporting gains.

## Coverage and limitations

The live replay also deploys all 18 regular enemy types alongside the 20 guest roles. Add `-FluxAllGuests -FluxLifelineTour` for the 12 chapter finales and the first beach, ocean and channel districts in this save's deck. Replace the tour flag with `-FluxLifelineSweep` for all 120 maps. Both versions test reachable beacons, the four-unit opening patrol, all three shore types, a pinned return to stage 120 and an extra reserve on the next circuit. The finale stages a successful receipt after the last Warden deploys. The earlier replay exercises the actual kill and boarding sequence.

* Run `python Rounds\LifelineCheck.py` to compile the portable production rules in a temporary directory with an installed C++17 compiler. It exercises every direct or depot combination across 240 stages. It also checks 2,160 stage draws across 18 circuits, shore distribution, the 38 patrol entries, 4,096 route plans, all twelve ordered job pairs, fifteen Warden hosts, distinct operator lineups, charge spending, upgrade boundaries and extraction timing from 20 to 240 Hz.
* The Unreal automation test `Flux.Lifeline.Extraction` exercises those rules and an in-memory save round trip.
* In a non-shipping build, add `-FluxTest -FluxTrial -FluxLifeline -RenderOffscreen` to a standard game test launch. Optional `-FluxShots` requests images in the project screenshot directory. The replay uses a test profile, staged positions and scripted damage to exercise live AI, incoming fire, the radio, rescues, job progression, the bonus, a Warden kill, contested and interrupted boarding, two simultaneous revives, a camera turn during overwatch, a win and a timeout. It does not measure player difficulty or full-map travel time.
* The replay injects synthetic Xbox inputs through the player controller for ping, hold, wheel selection, cancellation, a support strike, a field kit, campaign browsing, prism tracking and depot selection. Add `-FluxTenderShots` with `-FluxShots` for skiff and depot images. A private comparison using `-ClassicLifelineRoute` omits the rescue and restores the earlier Warden health. Add `-FluxAllGuests` to require every guest mesh and combat role. A pass ends with `LifelineTrial complete PASS`. Verify its log with `python Rounds\LifelineCheck.py --log <path>`. Use `--convoy` to require the Xbox rescue. The extended test also validates each alternative camp, protects a stalled tender in combat, recovers a blocked path and runs all six final pickups. Add `--require sweep` or `--require tour` to require the corresponding extended replay. The portable check alone cannot verify rendering, physical controller input or the Unreal replay.
* For manual play, check both cameras, the LT + View and plain View distinction, keyboard and stick selection, low-health rescues, the detour toggle, an obstructed dish, a stacked district and map markers at 1280×720. Return to the gate and reload the same profile to verify cargo and rank. A separate mode or empty slot must be unchanged.
