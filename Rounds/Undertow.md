# Undertow • work 661–700

[Play and fitting gallery](../Previews/Undertow.md) · [Interactive district atlas](../Previews/Atlas.html) · [Armor guide](../README.md) · [Previous release](Kiln.md)

Two players in the same corridor can make different use of the current. With Skiff, dash onto a live strip and sprint down the center while it catches incoming bolts. With Ballast, stop by an open firing slit and aim. The shutter changes sides when the surge ends. Both builds have a reason to track the arrows.

| Work | Changes |
| --- | --- |
| 661–664 | Eight street plans, sixteen principal halls and four machinery themes. An older campaign keeps its map selection sequence. |
| 665–668 | Pressure cycle, timed shutters and accessible side routes. The shutter only blocks shooting through its opening. |
| 669–672 | Direction-sensitive sprint boost, hostile bolt absorption, once-per-pulse stagger and visible map state. |
| 673–676 | Blender rotor assemblies, pressure gates, nozzles, two detail tiers and a different sculpted relief in each district. |
| 677–680 | Six permanent armor sets. Each has ten ranks, two alternative linings and a distinct guard condition. |
| 681–684 | Parts awarded on campaign clears, targeted orders, upgrade quotes and safeguards against overfilling an armor set. |
| 685–688 | Loadout comparison, equipment recovery after recall, guard capacity and visibility in combat. |
| 689–692 | Detailed plate meshes, portrait rendering, rotation and worn previews with no charge for trying on equipment. |
| 693–696 | Current ambience, vent and armor effects, lamp and shutter synchronization, and local lighting for the doorway reliefs. |
| 697–700 | Paired light checks, controller playback, delivery and recovery tests, geometry sweeps and route atlas generation. |

## District tests

The native survey checked 480 sectors for the current selection and replayed the same interval with five earlier selection rules. In the current version it checked 54,960 routes, 4,067,224 wall and opening samples and 2,400 objective return paths. The separate focused survey found 59 Undertow sectors in that interval. The atlas uses the first visit to each new district for seed 757.

The Unreal run measured a sprint speed of 1,060 cm/s before entering a live current and 1,653.6 cm/s during the ride. On each of the eight rides four incoming projectiles were stopped, one ground enemy was staggered, and removing the sprint input ended the ride. The controller test completed before the camera moved to the interior detail views.

## Art and inspection

The first captures showed that the wall reliefs lost their silhouettes in the darker rooms. A small offset light now picks out each raised design. All eight positions were captured again at the same angle. The light has a short cutoff and casts no shadows. The title preview and fitting room reuse the same six plate assets. The controller trial inspects each plate, rotates the view, tries it on and checks the original equipment, currency and combat camera on the way back.

[Architecture study](../Art/Undertow.md) · [Plate study](../Art/Tailor.png) · [Fitting tests](../Art/TailorFit.png)


## Release validation

Unreal 5.9 Editor and x64 Shipping compiled. All 48 automation cases and 44 other Unreal scenarios passed. The map survey covered 480 maps, 52 plans, 6,933 rooms, 521 atriums and 2,400 sites. Endurance reached sector 17 with 321 kills, four wardens and 79 guns. The gallery has 61 final captures. Mesh validation covered 478 files and 1,301,978 triangles. The Windows executables, archive, redistributable and 605 required resources passed inspection. Inputs were simulated in the editor. The standalone stayed closed and both original saves retained their hashes.

