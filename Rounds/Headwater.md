# Headwater • Runtime and test guide

[Field instructions](../Headwater.md) · [District and inventory gallery](../Previews/Headwater.md) · [Solarium tests](Solarium.md)

## Waterworks

The ten reservoir layouts have upper and lower floors, ramp transitions and two usable routes through each valve encounter. The first occupancy check takes the player's floor into account. The tall clock and gate models share the same waterworks material. District selection preserves the active map of a saved game until the next sector.

The editor survey for this release covers 1,104 seeded districts. It verifies the five relay sites, spawn positions, cache distribution and approach routes. Cistern-specific playthroughs exercise the ramps, pressure pads and pursuit. Use `python -B Rounds/VerifyFrontiers.py 1104 757 fresh` for an independent navigation run. The offline atlas checks pan, zoom, movement between floors and controller navigation.

## Equipment

The Vault records new drops as receipts. Browsing does not consume another loot roll or replace a weapon. The automation test compares two matched profiles across 72 drops and also checks a serialized history. The new Focus option changes aiming response. The radial input path remains independently selectable.

Argent uses an authored 2048-pixel surface. The review script compares 21 rendered poses with the earlier glove treatment and inspects runtime texture binding and residency. It is suitable for identifying a missing texture or incorrect binding. The inspection cannot measure input latency or establish a retail frame rate.

## Reproduction

Use `Verify.ps1` for the complete editor suite. Use `Capture.ps1 -HeadwaterOnly` followed by `python -B Rounds/ReviewMaterials.py Saved --gloves` to check the standard gallery. For 1440p use `Capture.ps1 -HeadwaterOnly -OnlyShot ArgentShots,OldArgentShots,VaultShots -ReviewWidth 2560 -ReviewHeight 1440`. Point the material review at `Saved/Review1440/Saved` for that run.

## Local light studies

The rail displays use local light and a brighter material response to make the housing readable. These pairs show the same two stations under the previous and current treatments.

| Station | Earlier | Current |
| --- | --- | --- |
| 93 | [Blue case](../Previews/LampRail93.png) | [Blue case](../Previews/HeadwaterRail93.png) |
| 99 | [Gold case](../Previews/LampRail99.png) | [Gold case](../Previews/HeadwaterRail99.png) |


## Release validation

This release passed all 128 entries in the editor checklist. The automation entry exercised 128 cases. The ten reservoir maps covered 159 pads, 33 ramps and two pursuit routes. The district survey covered 1,104 seeded maps and 138 plans. The offline model check found 1,429 meshes with 3,261,353 triangles.

The [Solarium](../Previews/Solarium.md) and [Headwater](../Previews/Headwater.md) galleries contain 101 verified 1280 × 720 frames. Separate glove comparisons checked 21 pairs each at 720p and 1440p. The two failed fixtures from the first run were corrected. The retreat test now checks the landing area for the full move, and the spell test reads actual mana costs.

The Windows Shipping target compiled. Package checks cover the launcher, target architecture, cooked content, archive integrity and asset hashes. The editor exercises ran in disposable profiles. The standalone game stayed closed and both campaign checkpoints matched their original hashes.