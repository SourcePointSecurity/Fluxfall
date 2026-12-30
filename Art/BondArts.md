# Bond Arts

[Companion guide](../Partners.md) · [Offline partner planner](../Previews/Partners.html)

Open BondArts.blend in Blender 5.3. The gallery shows five separate animated emblems, one for each companion. Each object has its own materials, animation and pivot. The game loads the five bond_*.tri meshes in centimeters and places them through BondDisplay.inl. They have no collision or shadows. The companion's own body, ears, crest, gills and wing vanes use BondPose.h so that the motion follows the live attack and ends as soon as an action is interrupted.

Use the following commands at the project root to rebuild the meshes and gallery.

```powershell
python -B Art/BondFigures.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/BondStudio.py -- --preview
```

The gallery script reopens the saved Blender file and checks all five meshes and animation tracks. The optional preview goes to Saved/QACompanions13/BondArts.png.

## Testing

`Flux.Pets.BondArts` checks charge gain, recovery, upgrade rules and animations. `-FluxTrial -FluxBondArts -RenderOffscreen -NoGamepad -FluxShots` uses a transient profile to exercise the R3 swipe, a fitted elemental round, partner assists, a blocking wall, five charged moves, menu pause, changing partners and return to title. The trial creates live hostile projectiles via the ordinary bolt pool and recycles its survivors.

After changing the skills or their text, regenerate and test the offline guide.

```powershell
python -B Art/partner_planner.py
python -B Art/partner_planner_test.py --native
```
