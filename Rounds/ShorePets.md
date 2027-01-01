# Shore companion checks

[Play guide](../ShorePets.md) · [Assist examples](../Previews/ShorePets.md) · [Interactive planner](../Previews/Partners.html)

## Reproduce a pairing

Run the following checks from the project directory on Windows with the project’s C++ tools, Python, FFmpeg, Playwright and a local browser. The motion pass uses the authored hinge positions and the exported Blender pose stream. The planner comparison runs native game rules alongside the browser calculations.

```powershell
python -B Art/BakeShore.py
python -B Art/partner_planner_test.py --native
python -B Art/PartnerBrowserTest.py --screens
python -B Rounds/PartnerFilms.py --decode
python -B Rounds/CheckShoreDuets.py
```

Each of 20 companions has three paths with five nodes. The partner skill test walks 720 builds and 7,200 links. The separate [duet rule](../Source/Flux/WildDuetRules.h) covers signatures and three choices on every one of 120 classes, including their alternate forms. [CheckShoreDuets.py](CheckShoreDuets.py) compares the field guide with the 20 move names, 24 new signature requirements and their actual rewards.

## Watch the body and the target

Build the editor module first. This selection uses test profiles, synthetic controller input and offscreen rendering. Use the controller separately to judge grip and timing.

```powershell
python -B Rounds/VerifyTogether.py --workers 1 --only ShoreEscortCheck ShoreTracksCheck BondArtsCheck PetTrainingCheck WildDuetsCheck
```

- **Escort** checks visible joints, range and the switch between two mesh resolutions. Watch feet on the ground and the idle and attack poses of each partner. The [companion track checks](Breakshore.md#companion-tracks) compare the moving feet with marks left on the ground.
- **Shore tracks** follows Nacre, Skip, Chit, Pogo and Burr out of the water beside a traveler. Look for [two distinct trails across the damp sand](Breakshore.md#walking-out-of-the-shallows). The companion's smaller prints should dry sooner.
- **Bond Arts** checks all 20 special moves. Confirm that ordinary, blocked and follow-up effects award the expected number of charge marks.
- **Training** checks all 60 techniques. Check Rasp’s melee credit and Burr’s delayed echo. A follow-up must not steal the next assist.
- **Duets** checks 24,000 pet and power combinations. Verify that a paid attack cannot trigger a second reward and that changing profiles clears the opening.

## Rebuild the source media

[ShorePets.py](../Art/ShorePets.py) defines the ten rigs and [ShoreStudio.py](../Art/ShoreStudio.py) builds the Blender scene. Re-export only after changing the source rigs. Preserve the old species IDs. [PartnerFilms.py](PartnerFilms.py) builds the twenty partner and eight spell examples from the game's own recording files. Run it with `--build --decode` after replacing the source reels, then rebuild the browser planner with [partner_planner.py](../Art/partner_planner.py).
