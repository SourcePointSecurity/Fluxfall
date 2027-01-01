# Outlands replay and route checks

[Player guide](../Outlands.md) · [Screens](../Previews/Outlands.md)

## Street access and input

Run the following from the project root on a Windows development machine.

```powershell
Rounds\OutlandsFeel.cmd
python -B Rounds/OutlandsLanes.py
python -B Rounds/OutlandsYardCheck.py
python -B Rounds/VerifyEscorts.py
```

The [controller check](../Source/Flux/OutlandsFeelTests.cpp) exercises stick response, shoulder travel and input thresholds from 20 to 144 Hz. The lane check uses the arena generator and analytic collision boxes. It draws each of 450 layouts once per reach across nine regions. It checks 44,100 ordered trips between different districts and all ten freight lines on each map. The two maps give 900 layout visits. The underlying street catalogue still has 450 layouts. Check connected arrivals and routes back to every neighboring gate. The escort check also switches shoulders at rest and in motion, testing companion clearance against each camera.

The lane check also samples 480 departures from the first two lamps at four walking offsets across 60 starts. It verifies that both segments of a path around a corner lead to the suggested stance. These counts describe available positions. Use the Xbox tours below to measure actual use.

Run Unreal tests `Flux.Outlands.Atlas`, `Flux.Outlands.Yard` and `Flux.Outlands.ControllerResponse` alongside these probes. Use rendered passes to assess occlusion and camera clearance in the actual scene.

## Two reaches

For every run choose an unused folder name under Saved. `--run` creates the folder. Reuse it for `--check`. The two-shore pilot follows real orders with simulated controller input and rate-limited aim. It takes no shortcuts through the objective masks or damage system.

```powershell
python -B Rounds/TideTours.py --run --out Saved/TwoShores
python -B Rounds/TideTours.py --check --out Saved/TwoShores
python -B Rounds/CheckTideTours.py --out Saved/TwoShores
```

Add `--only 0,37` to all three commands for a short smoke test. The last command challenges the reader with 27 altered copies of each log in memory, then checks that the originals retain their checksums. The full test starts each operator on Lantern Coast, lights three lamps, repels two waves, defeats the guardian and learns a second path on the map. The pilot sails to Cinder Sound, shoots the three reactors in Marrow Kilns, repels three waves, defeats the next guardian and sails home. Check the separate XP balances, rank increases, active technique and both dock records. These round trips use disposable in-memory profiles. The independent storage tests cover reloading and recovery.

In the [Blender workshop](../Art/OutlandsYard.py), each of ten building designs has five silhouettes. The exporter supplies 50 landmark meshes. The asset check exercises the placement rules on 70,000 combinations of slot and seed. The lane probe tests access and analytic camera paths. Confirm appearance separately in the Unreal renders.

## Short development replays

`CoverRollCheck` tests a controller roll, keyboard return and a late obstacle. `CinderCheck` tests travel, canceling a choice, restoring the two maps, taking a valve and camera clearance at both a mast and a brazier. The school captures show three animated diagrams, with a stationary frame when motion or flashes are reduced. `OutlandsYardCheck` visits 100 districts, exercises all six ranks of three skills and checks the approach plans for regular and final defenses. It plans entrances without playing out those battles. A sprint through a planned entrance can buy one new 0.9-second warning while the remaining line stays in place.


Use an isolated profile with `-FluxTest -FluxTrial -FluxOutlands -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxShots`. Save the log and screenshots. Repeat in another directory with `-FluxOutlandsLine`. Use the corresponding paths in place of the names below.

```powershell
python -B Rounds/OutlandsCheck.py --log Field.log --shots FieldShots --measure
python -B Rounds/OutlandsLines.py --log Line.log --shots LineShots
```

The [first replay](../Source/Flux/OutlandsTrial.cpp) tests district orders and guardians, transport in both directions, both camera views, a rival encounter and the recovery of a moving cache. A temporary rail and bulkhead allow repeatable frontal blocks, blocked vaults and exits from cover while aiming. The SDR check measures health loss, shield, low ammunition and reload progress in captures 15 and 16.

This replay places the active class one XP below rank 3 before the guardian falls. The takedown should award a skill point and an echo point. Capture 07 checks the promotion strip after crossing. The log checks its fraction against the XP remaining above the 143 XP threshold and the 110 XP needed for rank 4. Verify that traveling again leaves the XP unchanged and the notice expires.

Use the default operator models. The test checks that Aris keeps the same body and weapon through the east gate and fast travel home. It changes the operator to Vega, checks that her predecessor disappears and follows her across the ferry in capture 10. The three arrival records check the operator, sightline and rig, including all 18 joints and the gun. Changes to class, finish, dye or life state must prevent reuse. Switching out of shoulder view and resetting must also release the previous actor.

The isolated replay temporarily sets the operator to level 5 and grants the regular first Waymark. The meter should be full in capture 07. The pilot presses LB to spend it on Heal, travels home and checks that the charge remains spent. Capture 10 should show six marks out of 24 after a ferry trip. The replay rejects repeated transfers, other slots, other regions and a new profile with the same seed. It then restores the original level and verifies a fresh deployment starts empty.

Captures 17 through 19 hold the same heading, nearby blast and marked crossing while switching from follow to north up and then to compact mode with increased contrast. Compare the player arrow and street footprints. The hazard ring and route should stay readable. The replay checks the clipped triangle bounds and verifies that moving the paused district map cursor leaves the live route unchanged.

Captures 20 and 21 show an incoming shot and the result of releasing LT before it hits. The fixture fires three ordinary enemy bolts at the same position. Releasing aim should block the first shot. Holding aim over the rail should cost health or shield. A tall wall should stop the final bolt with no damage and no active block. The log records each target height, line of sight and initial trajectory. The SDR check distinguishes the amber warning from the green block message.

Captures 22 and 23 cover the Sun guard cue. The replay adds one cape to its temporary bag and equips it. Tapping B should evade without using the cape. After the fixture shortens the ordinary dodge recovery, holding B should produce exactly one cast, a 16% shield and the start of a 12-second cape cooldown. Switching to Ice petals preserves the recovery. Removing the cape clears the cue.

Compare the mana row in capture 20 with the support controls in 21. In capture 24, LT and both bumpers cast Chain Lightning and Fireball at a stationary foe. Verify one cast per slot, a smaller mana bar and separate timers. Releasing LT must restore Heal and Nova without using either.

The [delivery replay](../Source/Flux/OutlandsLineTrial.inl) places the player at pads and accelerates combat. Check the C4 detour, interrupted shipment, return to the last stamped mast, four forward crossings, ferry and stored arrival shield. Inspect the eight freight images. A case is collected with **X / R** on the District map without consuming a reload.

To check the [published gallery](../Previews/Outlands.md), add `--gallery <freight screenshot directory>` to the Outlands check with `--shots <main screenshot directory>`. Supply the directories used to publish both replays. All 16 images must match the original PNGs byte for byte.

## Full movement and combat

Run [the controller route](../Source/Flux/OutlandsLinePilot.inl) in the isolated [HarborRun](../Source/Flux/HarborRun.cpp) test environment. Use `-FluxTrial -FluxSiege -FluxHarborRun -FluxRoute=4 -FluxHarborClass=97 -FluxHarborWorld=75037 -FluxLinePlay`. Check the result with `python -B Rounds/OutlandsLines.py --journey Journey.log`. The pilot starts at the title, walks the streets and fights on normal timers. Its Xbox inputs and bounded camera turns are scripted.

To list the separate opening tours, run `python -B Rounds/CoastalTours.py --route 4`. Use `--run --out Saved/OutlandsTours` with an installed editor module. Retain that output and verify it with `--check --out Saved/OutlandsTours`. Each of the 60 pilots must light all three lamps, repel two waves, beat the guardian and cross east to Evenfall. Compare time behind cover with ammunition spent, block events and fights. An entry alone does not establish an exchange of fire. Kills recorded while sheltered can include help from a companion.
