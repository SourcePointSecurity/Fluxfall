# Fluxfall art kit

Open `Props.blend` for the interactive objects, `Bestiary.blend` for the seven enemy designs and `Arsenal.blend` for the seven weapon families plus the original Sentinel prototype. The source files open in Blender 5.3 with their preview cameras active. The gloves are hidden in the arsenal display. Use Alt+H in the viewport to reveal them.

Open `Vanguard.blend` and `Sovereigns.blend` for the eight additional animated enemies. Press Space over their timelines to inspect the 48-frame loops. `Foundry.blend` contains the six additional weapon families and `Operators.blend` contains Vega, Moss and Lux portraits. The matching first-person wrist and receiver badges have identity transforms relative to each weapon.

The [Forge expansion](../Rounds/Forge.md) adds three portraits in `Outriders.blend`, eight enemies in `Ironclad`, `Blackout`, `Vigil`, `Hydra` and `Regent`, and five weapon families in `Siege` and `Tempest`. The generated `ForgeReview.blend` reconstructs the new models from the shipped triangles.

[Eclipse art](../Rounds/EclipseArt.md) adds the flying Eclipse and armored Citadel bosses, the Rook and Iris portraits in `Pathfinders.blend`, four animated weapons in `Helix.blend`, and a brazier and dish in `Signal.blend`. [EclipseReview.png](EclipseReview.png) shows a reconstruction from exported triangles.

[Arcanum artwork](../Rounds/ArcanumArt.md) adds a seven-part spectral wolf, an open spell tome with a floating seal, a rotating fireball mantle and a faceted ice shard. Play `Arcanum.blend` for the source animation. [ArcReview.png](ArcReview.png) displays the reconstructed triangle assets at frame 7.

## Rebuilding

Run from the project root in PowerShell. Save any manual edits under another name first. The Blender commands regenerate the source scenes, meshes, and renders.

```powershell
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' --background --factory-startup -P Art/build.py
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' --background --factory-startup -P Art/bestiary.py
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' --background --factory-startup -P Art/props.py
$blender = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
& $blender --background --factory-startup -P Art/expansion.py -- 6
& $blender --background --factory-startup -P Art/expansion.py -- 7
& $blender --background --factory-startup -P Art/foundry.py
& $blender --background --factory-startup -P Art/operators.py
& $blender --background --factory-startup -P Art/gear.py
& $blender --background --factory-startup -P Art/crew.py
foreach ($round in 33..37) { & $blender --background --factory-startup -P Art/legion.py -- $round }
foreach ($round in 38..39) { & $blender --background --factory-startup -P Art/forge.py -- $round }
& $blender --background --factory-startup -P Art/crew.py -- eclipse
& $blender --background --factory-startup -P Art/eclipse.py -- eclipse
& $blender --background --factory-startup -P Art/eclipse.py -- citadel
& $blender --background --factory-startup -P Art/eclipse_arms.py
& $blender --background --factory-startup -P Art/signal_props.py
& $blender --background --factory-startup --python-exit-code 1 -P Art/pose_check.py
& $blender --background --factory-startup --python-exit-code 1 -P Art/roundtrip.py -- eclipse
& $blender --background --factory-startup --python-exit-code 1 -P Art/arcanum.py
& $blender --background --factory-startup --python-exit-code 1 -P Art/arc_review.py
python Art/validate.py
& $blender --background --factory-startup -P Art/roundtrip.py
```

These steps rebuild the early packs. For the full collection, start with the [artist index](ArtistIndex.md). In Far Shore, `validate.py` expects 10,829 exported meshes. It checks geometry and color ranges, with additional checks for winding, foot height, prop envelopes, spell sizes, emissive colors, Arcanum triangle budgets and magazine placement. The three legacy Sentinel exports remain for reference.

## Mesh interface

Every line in a `Content/Models/*.tri` file specifies three sRGB channels from 0 to 255 followed by three XYZ positions in centimeters. Forward is +X and up is +Z. Winding is reversed on Blender export for Unreal. Flat face normals use the cross product of the third vertex offset from the first with the second vertex offset from the first.

The first seven enemies have three exports each. The eighteen additional enemies have a fourth export named `_core` at offset (30, 0, 45) relative to the torso. Append `_body`, `_arm` or `_leg` to the prefix below. Unreal places five rigid parts per original enemy and six per additional enemy using one copy of the arm and leg mesh on each side. The torso origin sits 85 cm off the floor. Both legs swing about (0, ±17, 0) and arms about (0, ±36, 53) relative to the torso. The drone uses the same pivots.

| Prefix | Visual identity | Suggested motion |
| --- | --- | --- |
| charger | Horned orange mask, hooked claws | Lean and reach on impact |
| ranged | Violet rangefinder, twin rail cannons | Stabilize aim and pulse arms on recoil |
| tank | Gold armor, paired rotary guns | Short heavy steps |
| drone | Green ducted rotors, jet pods | Spin arms in yaw, tilt jets in pitch |
| assassin | Split crimson cowl, crossed scabbards | Sweep blades out and back in |
| titan | Brass furnace, spiked hammer fists | Wind up both fists before a slam |
| seraph | White porcelain, six wings, halo | Hover while raising both cannons |
| warden | Cobalt shields | Brace before impact |
| hornet | Gold fins and twin missile pods | Roll wings in opposition |
| reaper | Violet cowl and curved paired blades | Lift and swing |
| medic | Green cross and filter tanks | Aim emitters toward allies |
| kraken | Coiled tentacles and teal carapace | Alternate claws |
| pharaoh | Sun disk and gold scepters | Raise both staffs |
| forge | Ember chimneys and drills | Wind up drill arms |
| oracle | Floating orbital rings | Hover with circling core |
| bastion | Turquoise shield rails | Brace and tilt |
| scorpion | Overhead stinger | Reach with pincers |
| specter | Hood and floating talons | Roll arms and drift |
| sapper | Six exposed charges | Recoil and recover |
| monk | Prayer beads and open palms | Raise both hands |
| wasp | Four turbines | Roll paired turbines |
| hydra | Three cobra heads | Pitch both launchers |
| regent | Crown and twin swords | Sweep blades forward |
| eclipse | Mechanical solar moth | Mirror negative-side arm in local Y and roll both wings in opposition |
| citadel | Copper-plated fortress | Raise both heavy rams and flare the guard open |

Weapon meshes include fixed hand poses and armored sleeves. The fifteen additional weapons plus the rifle, SMG, LMG, sniper and AK use separate `_mag` exports in weapon-local space. Attach the magazine with zero relative transform before applying a reload offset. The pistol and shotgun have integral magazines. Each `_preview` mesh includes ammunition hardware and omits the gloves. No meshes require a skeletal rig.

The five interactive objects use a floor-centered origin. Fuel and frost cylinders have a 42 cm radius and 115 cm height. The reactor has a 45 cm radius and 160 cm height. The medical cache measures 80 × 60 × 55 cm. The four-sided symbols indicate each gameplay effect from any approach.

The last nine families add a separate moving carriage. Attach `_action` to the weapon at identity and slide it backward along X, then return it to zero. The preview already includes this geometry.

| Family | Stroke in centimeters | Hardware |
| --- | ---: | --- |
| Lance | 6 | Paired illuminated charging rails |
| Hammer | 4.5 | Side pistons |
| Fang | 3 | Ejection slide and handle |
| Cannon | 5 | Twin recoil pistons |
| Prism | 6 | Three luminous conductor sleeves |
| Vortex | 5 | Twin stator rails |
| Breaker | 7 | Pump and dual pistons |
| Needle | 6 | Split recoil carriage |
| Cyclone | 3 | Six barrels, additional roll around local X |


## Wildhunt

[Wildhunt.blend](Wildhunt.blend) pairs with Wildhunt.py, WildhuntQA.py and WildhuntSceneQA.py. Inspect [the three silhouettes](Wildhunt.png), then compare them to the [encounter captures](../Previews/Wildhunt.md). Focus.blend, Focus.py and FocusIcons.py author the four [focus emblems](FocusStudy.png). FocusQA.py checks wrist presentation.

WorkshopTile.py generates T_Workshop.tga. WorkshopMaterial.py builds the linear texture and material in a clean Unreal project. It protects existing assets. WorkshopQA.py --full verifies the source tile, projection and tangent construction. Keep authored material assets under Content/Finish for the Windows cook.

## Drift

[Drift.blend](Drift.blend) holds the station assets. [Orrery.blend](Orrery.blend) holds the boss. DriftQA.py and OrreryQA.py inspect the Blender exports and the targeting paths. See the [four landmarks](Drift.png), [celestial mechanism](Orrery.png) and [game captures](../Previews/Drift.md).
