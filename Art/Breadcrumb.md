# Breadcrumbs | relay and doorway art

## What to look for

Open Breadcrumb.blend in Blender 5.3.1. Scene 01 shows the turntable and open four-sided relay diamond over a pale lane. The master and study show four diagonal rods meeting the beacon from different angles. At an axis-aligned view two uprights overlap in the center. At 45° the negative space opens. Scene 02 places the exported sill in a simplified shaded studio. Scene 03 contains the three editable closed assemblies, with named groups per casting and material export IDs. These are CPU-rendered studies, not Unreal captures. In play the mast disappears within 7.5 m for unobstructed close combat, returns beyond 8.55 m and rotates at the existing capture rate. Pad lights still rise toward completion. The map marker uses twin posts and an open diamond on a dark stroke. This is specific to the optional capture site.

An unlit lane can look closed even when its vertical trim glows. The low split tread is a permanent walking cue across real thresholds. The single- and twin-cut ceramic returns are asymmetric so the player can recognize a change of direction. The base is flush visual trim over existing floor meshes. No new collision, occluder, shadow, navigation obstacle, RNG call, lamp, input or save state is added. Doors keep their original width. Windows, chest recesses, open tram awnings and the freight flanks of Line halls receive no walking cue. Shop's offset corner routes use a partial floor-only mark. The long hall variants use their actual room transforms. This identifies real openings without promising a route beyond the threshold. Pathfinding and guidance overlays are separate.

## Integration

Apply Waymarks.patch over the staged Maelstrom/Riptide review with Railhead's RailYard.inl present. The patch modifies Galleria.cpp, Galleria.h, RelaySite.cpp and RailYard.inl, and adds BreadcrumbMarks.inl and BreadcrumbSites.inl. It can follow the route patch. Do not replace the whole of RelaySite.cpp. Install Content/Models/crumb_sill.tri, crumb_race.tri and crumb_diamond.tri together. No new material is needed. Missing M_Galleria retains the original geometry. The existing Galleria parser rejects out-of-envelope, degenerate, or wrong-length geometry. Both relay additions are omitted if either file fails. -ClassicWaymarks turns off these landmarks and restores the original chart glyph, while -ClassicBuildings suppresses the entrance treatment independently.

All geometry uses centimeters, +Z up. The horizontal sill extends 76 cm either side of the wall centerline at Z3.65 to Z4.45. It is divided at Z5 from the inner wall art so each part can use different offsets. For example, wall-mounted trim shifts to the real inside face and the footplate stretches to the opening. Returns are no more than 6.95 cm from the inner face and clear the aperture by at least 3.5 cm. The 280 triangle race and 1,040 triangle diamond are added as sections 4 and 5 of the original rotating Disc, which owns lifetime and transform. The added dark layer lives below the radius marks. The symbol's slanted edge lamps use #56FFEF. #FFFAFF picks up the kit's signature and #FFB84A is a soft ivory key. In deep shade the #EBEACF ceramic parts use A39, approximately .306 times base RGB in emissive contribution, keeping teeth visible without dynamic lights. Existing colors, 150 cm UV scale and the original building rendering pipeline are retained.

## Reproduction

Use the original Galleria.py, GalleriaPlanes.py, GalleriaQA.py and GalleriaLayout.py, plus their installed game assets. Python needs NumPy and Pillow for projection tests. GalleriaQA must point to the installed district source when reproducing the counts in a project tree.

~~~powershell
python -B Art/Breadcrumb.py
python -B Art/BreadcrumbLayout.py
python -B Art/BreadcrumbCheck.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/BreadcrumbStudio.py -- --render
blender -b Art/Breadcrumb.blend -t 1 --python-exit-code 1 -P Art/BreadcrumbRead.py
~~~

If the geometry changes, update the three expected face counts and bounds in the loader and readback test. Source triangles hidden in the floor and wall are removed from the runtime art. The open .tri surfaces need the underlying room. All closed master parts stay in the Blender workshop.

## Verification and limits

* 65 authored gate placements, including asymmetric and mirrored exits, passed the aperture checks. Source and readback agree to .00051 cm. No duplicate triangles or conflicting painted planes were detected in the three kits. Blender re-open checks covered 1,528 master vertices, material IDs, the 72 mounted triangles and 121 synchronized rotation samples.
* The offline 104-plan parcel estimator used 1,408 layout samples. Peak 92 marked openings, 6,264 additional threshold triangles and 72,644 triangles across the estimated trimmed building batches. These are conservative art-planning measurements from the level tables, not runtime frame timings or a whole-district triangle count. See BreadcrumbCost.csv. Stamps use the existing exterior batches. Separate rail ticket halls have no Galleria batch so each gets one small component, at most two per sampled layout.
* Projecting at horizontal 94° on 1280 × 720 from a 166 cm camera at 31 relative angles per distance gives 56–72 × 64–65 px at 15 m, 28–36 × 33 px at 30 m and 14–18 × 17 px at 60 m. The final model cleared a central 20 × 20 px reticle in this level-camera sweep. The 7 m case is a conservative geometry-only check with the symbol forced visible. The game hides it there. Fog, ADS, camera pitch, room geometry, color grading and combat effects can change these results.
* Remaining integration checks are the existing Galleria, light, relay, Railhead and navigation trials, with identical seeds for -ClassicWaymarks and current. Check the first capture at ~7 m for the high-contrast pad, then walk out past 8.55 m and inspect through 15–60 m at snow, night, storm and doorway angles. Verify the upper marker disappears approaching the pad, both projected world art and ground plate rotate coherently and the entire assembly vanishes after capture. Existing through-wall clipping rules apply. No Unreal run was performed during this art stage.
