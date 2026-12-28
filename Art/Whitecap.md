# Whitecap · Arctic structures

The four kits use +X outward, +Y right and +Z up. Measurements are centimeters. Load white_FAMILY_ASSET.tri using the existing district parser. Color bytes are sRGB. #FFFAFF is the lamp mask, #FFB84A the active thermal switch. Both are distinct from fixed paint. Use shared parsed geometry and animate only the rotor transform.

| Districts | Family | Landmark | Close triangles | Far triangles | Minimum projected overlap |
|---|---|---|---:|---:|---:|
| 64–67 | floe | Iceharrow salvage crane | 7,546 | 904 | 95.13% |
| 68–71 | aurora | Quiet Array radio dish | 8,792 | 1,336 | 95.71% |
| 72–75 | rift | Cinderhead drilling machine | 8,348 | 1,548 | 95.22% |
| 76–79 | kites | Wind Herald sail carousel | 7,844 | 1,212 | 95.03% |

Mount base on the floor. Attach rotor at (0,0,470) and yaw around local Z. Keep this transform when replacing both pieces with base_lo and rotor_lo. Each kit fits a 350 cm radius and 920 cm height, with a physical gap at the rotating race. Floe displays its truss most clearly starting around 35° off axis. Use slow rotation between cold fronts, speeding up into the event. Keep the same phase across LOD transitions.

The secondary meshes seat against a wall at X0. Portal fits X0..90, Y±335 and Z0..410 with |Y|≤245 clear through Z315. The separate white_rib.tri fits X±18 Y±310 and Z0..360, clear over |Y|≤250 through Z290. Facade fits X0..110 Y±320 Z0..570. Story panels fit X0..88 Y±230 Z0..300. Console is floor-centered, radius ≤48, height ≤144 with a switch lamp on the front centered near (33,0,110). District code owns solid volumes, sounds, particles, visibility and interaction.

The four panels story0..story3 within each kit are indexed by district modulo four. Harbor panels show wheel, lanterns, narwhal and salvage hooks. Observatory panels show triangulation, optics, archive reels and signal traces. Geothermal panels show a heat seam, hot castings, twin cutters and a steam organ. Wind station panels show a wind sock, kites, competition sled and radial vane. Each uses between one and four light bars for secondary identification.

## Source and checks

Whitecap.blend contains an editable gallery with both mesh tiers and a second scene named Whitecap | Cold front. The latter uses four camera cuts over 240 frames at 24 fps. Studio floors, plinths, lighting and cameras are presentation aids and are excluded from exports. Whitecap0.png through Whitecap3.png are Cycles stills. WhitecapStudy, WhitecapKit and WhitecapStories use a CPU rasterizer for form and color review. WhitecapLOD compares projected coverage at 94° horizontal FOV from 33.6, 41.1, 53.8 and 68.6 m.

Run from a scratch copy containing Art and Content. Use Python with Pillow and NumPy and Blender 5.3.1.

```powershell
python -B Art/Whitecap.py
python -B Art/WhitecapQA.py
python -B Art/WhitecapPlanes.py
python -B Art/WhitecapLOD.py
python -B Art/WhitecapStudy.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/WhitecapStudio.py -- --render
```

The scene builder runs WhitecapContact before saving and reopens the resulting scene. With --check it skips regeneration. All 45 files matched 75,366 exported triangles, vertex winding and color bytes. The checks covered 1,928 sampled rotor transforms, 192 projected LOD comparisons, closed directed edges, nondegeneracy, swatch limits, connected assemblies, cross-color coplanar overlap, switch bounds, and clipping whole triangles against both walk-through apertures. The checks are offline geometry tests. They do not measure GPU time or runtime collision.
