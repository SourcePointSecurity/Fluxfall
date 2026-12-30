# Fluxfall | Frontiers

This update covers 40 feature and testing rounds. The teams developed the features in parallel and shared integration builds. The numbered rounds describe work on individual features, with checks at the component and project level. They are not 40 standalone releases.

| Rounds | Work |
| --- | --- |
| [21–30](Frontiers.md) | District geometry, navigation, lighting and weather |
| [31–40](Forge.md) | Blender characters, enemies, weapons, animations and validation |
| [41–50](Ascension.md) | Crafting, signatures, advanced progression, menus and save compatibility |
| 51–60 | Combat, material rendering, controls, integration and final testing |

[Previous development cycle](Integration.md) · [Field guide](../README.md) · [Playtest record](../Previews/Playtest.md)

## 51 · Make room for the new crew

Expanded the crew roster from three to six, preserving the original campaign IDs and talent positions. Each operator gets a portrait, a first-person insignia, two three-node paths, two ranks per node and a budget of nine personal points. The six operators can pair with any of the three specializations.

The crew automation checks prerequisites, six independent builds, rank limits and reset behavior. The new Frontier test also opens each new crew page and checks that the rendered badge contains geometry.

## 52 · Add three different combat loops

Flint starts a close-range ignition and applies more burns with bullets. Nyx accelerates through a fight, reloads, briefly resists damage and marks visible targets. Sol periodically targets the nearest visible opponent with three converging beams. Personal talents affect duration, reach, recharge, control and damage.

The controller trial activates each operator against a high-health target. It checks burn damage, phase protection and marking, and Sol's barrier and damage. The test serializes all three builds together with a finish, two sockets, an advanced skill and a contract stamp.

## 53 · Make the enemy silhouette useful

Bastion protects its body, Scorpion rushes, Specter blinks and cloaks, Sapper predicts movement, Monk tethers and Wasp launches predictive bursts. The core stays visible on cloaked Specters. Foes get individual articulated windups and recovery poses. A blue trail signals faster movement, violet signals rapid attacks and orange identifies plated armor.

The eight new enemy rigs have independent attacks, including the bosses. The trial stages one at a time and tests the effects they produce. The review caught a guard animation that hid the Bastion's head and a timer shared with elite effects. Both were adjusted.

## 54 · Make two more boss encounters

The Hydra sends divergent volleys and delayed area strikes. The Regent advances staggered ranks of blasts with an opening the player can cross. Both change attacks at half health. Each group of eight campaign sectors now contains all eight boss identities in shuffled order.

The campaign schedule test checks 200 seeds over 800 sectors each. The world review also caught melee traces and blast markers that assumed flat ground. The added elevation test checks marker height and impact origin on raised surfaces. The 120-sector survey checks the active or pending encounter at the start of each sector.

## 55 · Tie cosmetics to exploration and play

Each sector offers an optional contract. Completing one pays 35 Alloy, 12 seconds of haste and a permanent stamp toward the nine earned finishes. The first three finishes are free. A completed sector contract cannot pay again during a retry. Defeating a warden early leaves sufficient reinforcements for the six-kill objective.

The test crosses the reward threshold, attempts another event and rebuilds the sector. It checks the currency, stamp, finish eligibility and one-reward rule. Campaign drops are stored automatically. A secondary boss drop gets its own world label.

## 56 · Texture the models

The shader uses locally projected UVs, brushed grain, fine cuts, metallic response, painted panels and eleven optional motifs. The generated material lives in Content/Finish. The editable graph generator is [coat_material.py](../Art/coat_material.py). [Epic's mesh API](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ProceduralMeshComponent/UProceduralMeshComponent/CreateMeshSection/2?application_version=5.5) informed the UV input for the runtime triangle loader.

The Unreal asset-authoring commandlet saved the material graph without rendering. The separate offscreen run exercised it in the actual game renderer. The controller test checks applied and locked finishes independently. The 2D stat-card illustrations show the base model colors. Finish Studio and first-person gameplay show the chosen finish.

## 57 · Inspect weapons on a controller

LT or U opens the highlighted weapon in Finish Studio. Rotate with the right stick or A and D. A or Enter equips an unlocked finish. A corner projection test found that some weapons clipped during rotation. A new camera fit uses the rotated box, field of view and aspect ratio. The design review checked all 18 models over 58,320 poses at three aspect ratios. The studio uses a separate backdrop to make outlines and paint easier to see.

## 58 · Add mechanical recoil and reactive effects

The five new gun families have moving bolts, rails, cylinders or sleeves, with a 3–6 cm stroke. Recoil, recovery, magazine travel, view sway, shell tumbling, short muzzle lights and impact fragments respond to the action. Energy weapons fire a radial pulse instead of ejecting brass. Pellets hitting the same target together display a combined total.

[Epic's real-time effects guidance](https://dev.epicgames.com/documentation/unreal-engine/scalability-and-best-practices-for-niagara?lang=en-US) informed the decision to reuse short-lived render components and limit new particle bursts. The game uses a custom component pool of up to 192 idle parts. The test checks shot consumption, particle creation, nonzero slide travel and pool recovery.

## 59 · Integrate and retest

The Forge, Ascension, Finish Studio and campaign screens share the armory selection. The controller scenario fits two chips, applies a skin, attempts to apply a locked finish, purchases an advanced rank and returns to combat. It stages the new enemy roster and all five gun families. A separate trial equips the full catalog and exercises the original capstones.

Build review found naming collisions with Unreal class members, a component pointer type mismatch and incomplete test log output. The code uses distinct names and explicit component types. The automation runner flushes log events before exit. The scripts reject missing results, failed tests and missing mesh sections.

## 60 · Local delivery

The release contains the development project, Unreal source, material, Blender scenes, model exports, validation scripts, preview frames and manuals. The game is deliberately left closed. Only automated, isolated test sessions run during verification. The source archive excludes saves, temporary logs, editor caches and binaries.

See [the test record](../Previews/Playtest.md) for verified coverage and remaining limitations. The optional Unity geometry reader was retested separately. Gameplay remains in Unreal.

