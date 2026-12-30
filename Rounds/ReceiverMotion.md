# First-person receiver motion

The player can compare the changes in the Practice Range. Try a short burst from the Kestrel, a single shot from the Courier, then a belt-fed Ox. Watch the support elbow, the difference between the outgoing and returning magazine, and the direction of the loose links. Fire a few rounds with a wheel gun and reload to see the brass release during the turn.

## Runtime order

1. The existing weapon logic chooses a shot, samples the muzzle and applies gameplay recoil. FRivetAction::Press records the accepted shot and firing hand. These callbacks include the special receiver families.
2. AField applies the stock kick and sight correction. FRivetAction::Carry then adds a receiver-local transform. The maximum alignment weight reaches zero at 84% aim, before the lens seats. The applied transform feeds the sight, glove and sleeve rigs without turning the camera or aiming a projectile.
3. FFluxHandRig blends the service, reload, cast and support poses. The firing elbow compresses, the support elbow follows the feed and the finger relaxes between impulses. The palm stays on the coupled socket throughout the seated interval.
4. FRivetAction::Step advances the mechanical cycle, moves the port and ejects spent pieces. The existing world sweeps and impact sounds share the same bounded display pool.

## Motion profiles

Source/Flux/ReceiverMotion.h contains 61 authored profiles. Each chooses an action, return duration, stock travel, rise, wrist roll, reload cant, feed arc and throw speed. The profiles span 13 action families.

| Action | Presentation |
| --- | --- |
| Carrier | Small return kick and counter-torque on closing |
| Slide | Stronger forward snap and short recovery |
| Pump | Secondary pull followed by a latch near the end of the stroke |
| Belt | Heat-sensitive rise and delayed torque |
| Bolt | Lift, draw and a late forward catch |
| Wheel | Strong rise followed by a counter-rotation |
| Field | Damped electrical oscillation |
| Rotor | Heat-dependent rolling vibration |
| Pressure | Follow-through as gas escapes |
| Cord | Rapid unloading and a smaller returning vibration |
| Twin | Torsion changes sign with the firing hand |
| Petal | Delayed opening and closing impulse |
| Tube | Heavy rearward pressure with a late return |

The torsion spring integrates its damped solution directly over the frame interval. Impulses are bounded, and a hitch over 150 ms discards the transient. Trigger impulses and elapsed time remain independent of render frequency. Reduced motion disables the extra shoulder and wrist sweep. The Kestrel preserves its existing first-frame stock travel.

Gunplay::Feed applies a curved offset to 26 detachable families only after the latch clears. The loaded and empty paths use the same exact endpoints. The two arcs differ where there is free space. Gunplay and HandRig both retain the original seated poses so authored anchors stay in sync with the contents of the magazine.

## Cases and exhaust

RivetCycle.h supplies the launch impulse from a cosmetic sequence independent of world and loot randomization. Belt links spin faster and fall below the brass. Hulls turn end over end. Thermal vents keep their pressure or elemental effects. Spent case orientation follows a local quaternion integrating angular velocity. Contact reduces spin and the final rotation eases onto the measured surface normal. Fragments near the eye or over an aimed target remain hidden.

The wheel feeds on models 7, 54 and 58 retain up to six cases and release them at normalized reload times beginning at 35%. A long frame releases all newly crossed chambers. An interrupted reload retains any unextracted cases on the current gun, and a same-gun finish refresh preserves that count. The display pool remains capped at 16 items.

## Validation

Build Rounds/ReceiverMotionProbe.cpp with a C++17 compiler and Source/Flux on the include path. The strict MSVC run covered 61 unique pose signatures, 13 actions, 11 sample rates from 20 through 240 Hz, 1,356,762 poses, 26,026 detachable feed samples and 62,464 simulated launch inputs. Across those sequences the maximum additive displacement was 2.182 cm and maximum roll was 16.660 degrees. The largest measured spring excursion was 1.176 degrees.

Flux.Studio.ReceiverAndWrist and Flux.Rivet.ReceiverMotion provide engine-side checks. The dedicated offscreen replay uses the isolated range loan under -FluxTrial -FluxRivetArt -FluxShoulder -NoGamepad -RenderOffscreen. It exercises trigger reports on all 61 families, six sight holds, seven feed cycles and all three retained-case releases. Add -FluxShots for review frames. Use dedicated temporary profile storage and a fixed 60 Hz simulation.

Shoulder24 completed 6,962 checks across all 61 live receiver families. Six sight holds, seven reloads, 282 support hand contacts and three retained-case extractions passed. The replay launched 82 spent pieces with 11 live at peak and captured 21 review frames.

See the [Gunsmith release notes](Gunsmith.md), [implementation notes](GunsmithExpansion.md) and [player guide](../Gunsmith.md).
