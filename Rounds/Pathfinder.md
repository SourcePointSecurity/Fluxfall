# Pathfinder • Routes, companions and patrols

[Player guide](../Pathfinder.md) · [Views and comparisons](../Previews/Pathfinder.md) · [Crosswind release checks](Crosswind.md)

## 1381–1420 • Breadcrumbs

The guidance system traces the walkable route to the next target. It chooses a useful turn if the destination is occluded, and backs out of the aiming area when the player enters combat. Compare the indoor turn, fork and map in the gallery. Run the trial with the older guidance switches to compare the same destinations without the new route overlay and marks.

The art checks use 65 mounted gates. They also test the perspective of the sill, race and diamond over 1,408 projections. The in-engine scenario checks both branches of a relay, doors, caches and changing a pin. A second test earns a point, identifies a page that can spend it and opens the field guide. This caught two differences between the development input handler and play. Enter now confirms a menu choice even in a disposable trial and the scripted return from the armory uses the same back steps as a player.

## 1421–1460 • Moonwell

[Companion models](../Art/Moonwell.md) include three distinct close and distant assemblies. The close versions use 6,474 triangles for Spirit Wolf, 7,486 for Shield Hound and 7,230 for Rift Hart. Their cheaper counterparts range from 1,272 to 1,508. The model check covers handedness of the surface tangents and compares animated anchors with independently computed positions.

Use the Pack trial for interception, bite, pursuit, rush and mana behavior. The Bond trial tests tracking marks, locked gifts, switching a form and returning to the spellbook. The visual sweep compares the old wolf with each form standing, running, winding up and farther from the camera. Legacy saves retain their companion choices when restoring builds that predate Moonwell.

## 1461–1500 • Vanguard

[Four patrols](../Art/Vanguard.md) have different ways to influence nearby opponents. A fence, moving wave, heal and dive all need visible warnings. The warning checks cover 11,712 phase samples, clipping in narrow lanes and a hard limit on concurrent geometry. Camera projections measure shape separation at 30 metres. The geometry checks include each near model and its distance version.

The patrol trial exercises active and original encounters. The visual sweep tests the four hosts through an attack, a broken part and a distant pose. The sigil checks cover learning the reward, comparing it with another catalyst, equipping it and triggering the effect. The effects depend on successful actions after a cast. A missed condition consumes time without discarding the window.

## Reproduce

Use a built Development Editor and a disposable profile. From the project directory run the following checks.

~~~powershell
python -B Art/BreadcrumbCheck.py
python -B Art/MoonCheck.py
python -B Art/VanguardCheck.py
python -B Rounds/TestRibbons.py
.\Capture.ps1 -PathfinderOnly
.\Verify.ps1
~~~

The [gallery](../Previews/Pathfinder.md) contains 91 frames from nine offscreen sessions. The full test set includes two more comparison scenarios without screenshots. Pathfinder and Crosswind share a Windows package so the campaign, guidance and loot checks see the same 128 district plans.

