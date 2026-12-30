# Galleria architectural field kit

Four original relief systems reuse the arena's occupied façades. The physical shells, floor heights, text labels, furniture, cover, sky and moving screens remain authoritative. Each side of a doorway has different information. The larger panel shows the work performed here, the paired bay carries an icon and a row of service louvers, and a matching display identifies the room from within. An upward arrow and one to four pips mark the exit.

| Family | Primary use | Street and interior landmarks | Presence across district variants |
|---|---|---|---:|
| Zenith | Control, research | Brass solar fan, stepped graphs, altitude computer | 59 |
| Kiln | Repair, terminals | Diagonal slats, orange switchgear, compressor manifold | 79 |
| Haven | Medical | Bright gasket, cyan cylinders, heartbeat monitor and vial rack | 42 |
| Arbour | Stores | Scalloped shades, seed packets, climbing vines | 51 |

The function determines each small building's design. Large regional halls pick up their district's visual language. Seven independent modules per family cover pier, canopy trim, auxiliary service bay, interior display, sill, direction marker and upper windows. Eleven shell variants support different door spacing, asymmetrical passages and elevation. Upper-storey rails follow the stepped roof at their actual height. The four pairs in GalleriaBoard.png are Cycles lighting studies against a common comparison shell. In game, repair stations retain their offset entry plan and existing lettering. These plates are intended for art review. The in-engine capture trial uses the actual layouts.

## Art sources and runtime

Galleria.blend contains the component workshop, four animated lighting studies and a separate Dual display scene. In the four studies, frames 1, 54, 79 and 120 show approach, threshold, turn and interior display. The master scene uses the game axes and centimeters. A Blender camera looking along −X has the opposite screen handedness from Unreal. Front-facing game assets have +X outward, +Y across the wall and +Z up. The locker faces the player at +X and carries a gold tray at Y+59 for Find and a cyan one at Y−59 for Tune. It spans 228 cm × 69 cm, rests at Z0 and ends at Z84, with weapon anchors at Z114.

The Blender workshop preserves complete closed castings with tagged vertex groups. The 28 wall exports remove buried backfaces and flatten the side faces of fine printed appliqués. Together they contain 4,365 rendered triangles from 13,244 master triangles. Their final wall-facing form is intentionally open. Use the loader only on backed surfaces. The 1,952-triangle gall_locker is separately closed, includes both lit trays and is owned by the treasure interaction. It does not enter the architecture batching pass.

GalleriaLayout.py emits GalleriaSites.inl. Each row gives the module, wall normal in quarter turns, XYZ attachment, finished width and height, normal depth multiplier, interior cull flag and relative-to-roof Z flag. No random draws or runtime triggers are used. Data is batched into one exterior component and at most one interior component for each building. The small transit canopy needs just one. The unchanged original façade serves as the distant representation. Exterior cull distance is 68.5 m plus the component radius. Interior cull distance is 35.5 m plus radius. No cast shadows, additional lights, collisions, overlap events, nav contributions, scene ticks or render-thread rebuild loops are required.

All colors in the files are sRGB bytes. The runtime decodes these into linear RGB packed directly into FColor, preserving alpha as the material control. #FFFAFF selects the kit's light color at alpha 160/255. #FFB84A gives a warm white wayfinding key at 112/255. Unlit trim uses zero alpha. M_Galleria is opaque with emissive contribution 2 × vertex RGB × alpha. UV0 tiles once every 150 cm on a local tangent plane. Flat normals use the inverted Unreal winding and the tangent basis is built after nonuniform scaling. Reuse only occurs for consecutive fan triangles sharing both the plane and color. Missing material falls back to the original building and an invalid individual model is omitted. The FSite metadata returned by Galleria::Probe is present in both modes for indoor interactions. Consume or copy it before the next sector change.

## Installation and repeatable checks

Use Source/Flux/Galleria.cpp, Galleria.h, GalleriaSites.inl, GalleriaTrial.cpp, Content/Models/gall_*.tri and the project's Finish/M_Galleria. Galleria.patch adds the arena and trial hooks on the frozen Lodestar baseline. GalleriaPatch.py in staging is an insertion-only patch builder, not a game dependency. The art scripts expect the Art, Content/Models and Source/Flux sibling layout. The placement tests read Arena.cpp and the Yard fragments in the source tree, with a fallback to the frozen baseline in staging.

~~~text
python -B Art/Galleria.py
python -B Art/GalleriaLocker.py
python -B Art/GalleriaLayout.py
python -B Art/GalleriaPlanes.py
python -B Art/GalleriaQA.py --report
python -B Art/GalleriaProjection.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/GalleriaStudio.py -- --render
python -B Art/GalleriaCompare.py --board
~~~

Add --verify after -- to reopen an existing master without regeneration. Use --render only when the comparison images are needed. The board step uses Pillow. Keep manual sculpt revisions in a separate Blender file before regeneration.

## Results

The source and export checks reject disconnected assemblies, degenerate faces, conflicting paint planes and export drift. Reopening the master verified the 28 architectural modules, materials and 13,244 source triangles. A total of 240 independent window and entrance envelope checks found an initial Drift side-panel conflict. Moving those panels away from the outer passage resolved it. All final opening checks passed. The projected depth of trim below 302 cm is at most 16.69 cm from its mounting plane. Door strips and the sight-bearing openings remain uncovered. Depth-compressed weapon rendering and in-game actor clearance still need visual review on the integrated game.

Geometry and parser simulations checked 568 module-role placements, 91,644 transformed triangles and 103,680 reused vertex references. A sweep over the actual 80 parcel tables, varying the applicable climate, flip and quarter-turn options, checked 1,360 configurations. The busiest layout had 66,716 installed triangles and 60 registered components, before camera or distance culling. GalleriaBudgets.csv lists the high-water marks per district. Under a representative default orientation and climate, the 80 plans contain 1,183 dressed sites. They include 383 control/clinic/store rooms, 349 repair shops, 164 terminals, 163 transit awnings, 27 rail halls, 25 atriums, 12 Drift stations, 16 Tide halls, 12 Wind halls, 16 main hangars and 16 depots. These are placement counts and calculated draw ceilings, not GPU timings.

The isolated development capture trial takes -FluxTest -FluxTrial -FluxGalleria -RenderOffscreen -FluxShots, then the same flags with -ClassicBuildings. The two runs use the disposable test profile and collect 15 views each. Run python -B Art/GalleriaCompare.py enhanced.log legacy.log to compare plan, wave, map/objective fingerprint, RNG, camera and role populations. The trial verifies setup, component registration, nav and collision flags, normal and tangent health, presence of lit surfaces, section/triangle ceilings and stale component disposal on sector changes. It is supplied for integration. The art staging process does not start Unreal or write campaign data.

## Design references

The physical openings were used as kit metrics before detailing, following the iterative kit testing described by [Joel Burgess and Nathan Purkeypile](https://www.gamedeveloper.com/design/skyrim-s-modular-approach-to-level-design). Interior and exterior groups use separate size-aware thresholds informed by [Epic's distance culling guidance](https://dev.epicgames.com/documentation/unreal-engine/cull-distance-volumes-in-unreal-engine?lang=en-US). Grouping nearby trim by building keeps section counts low while preserving a simpler distant silhouette, applying the batching principle described in [Epic's hierarchical LOD documentation](https://dev.epicgames.com/documentation/unreal-engine/world-partition-hierarchical-level-of-detail-in-unreal-engine). This runtime constructs its own geometry and does not require a World Partition bake.

