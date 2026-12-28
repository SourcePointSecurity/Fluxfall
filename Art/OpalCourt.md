# Opaline • The Flooded Theatre

Choirmother wears a ridged shell fan that folds like paper at each change of act. Her two arms end in revolving decorated batons. The luminous heart under her beak is a separate object behind two sliding shutters. The lower silhouette is a curling sea horse tail, with six linked segments and a separate fluke. Coralline's front claws raise before a rush. Bellfin's mantle swells, the fins sweep and a trio of bubbles spits toward the locked position. Their luminous faces are interruptible.

## Integration

Apply OpalCourt.patch to an LF Rivet checkout after TideGarden.patch. Stage.py rebuilds and smoke tests this combination in a private staging tree. Copy all 34 Content/Models/opal_*.tri assets. The parent module supplies F.Opera.Active(), F.Opera.Hard(), the area, the arrival points ahead of Nav.OnFloor, the run lifecycle and sounds 616–637. No new global types, external art dependencies or save changes. Flux.Opaline.Orchestra is the editor or commandlet automation test, compiled only with WITH_DEV_AUTOMATION_TESTS. The integration owner runs Unreal.

* Opera active with HasBoss and explicit F.AddBot(35) uses B.CrownFight->Cantor and the CrownFight clock. Check B.CrownFight->Regalia and B.CrownRig->Part[1] to require the full art set. The ordinary Summit visual shell is available for missing parts. Damage samples use the new sockets even during animation. The two hand centers are slots 1 and 2 and the core is slot 0. The old extra near-core hit test is disabled. Standard HP multiplies the campaign-scaled boss by 1.4, Hard by 1.82. Each impact stops at the next threshold of 68%, 33% or death.
* Explicit F.AddBot(0) and F.AddBot(1) only in Opera try to bind B.Chorus. Part[1] is the face. Impact goes through Wildhunt::Sample slot 3 and the normal damage path. A critical shot interrupts the windup or an unfinished volley. Missing parts leave the normal enemies usable. Bellfin uses three stock bolts at intervals of 170 ms. Clear residual F.Bolts and recycle their Orbs in the owner's act transition. All other delayed attacks live on the hostile. The owner handles repositioning stuck enemies and preventing respawn outside the current act.
* The clock has no immunity prerequisite. Breaking gold batons removes the matching side. Breaking all lit batons opens the pearl, as does surviving a major. Exposed damage gets the ordinary +46%. Wind locks after the first 21%. The first act delivers one impact, the second repeats, the third answers again. Consecutive blasts are 1.13s apart, or 1.01s on Hard, with a 122 ms active interval. The next footprint appears as soon as the previous one closes. Riptide uses an angled stripe, escapable by jumping. Duet uses a diamond that turns through a right angle, escapable by diagonal movement. Refrain hits out to 181 cm and then leaves a safe center within 111 cm, then repeats. These tests use the locked floor, check the path to the actual strike and reject unreachable walls, elevation and dodges. The boss is planted and can only begin an attack in clear sight within 64 m.
* Audio 616 entry, 617 single, 618 duet, 619 refrain, 620–622 corresponding pulses, 623 baton break, 624 pearl, 625 act change, 626 death, 627 answering beat. Coralline 628–632 and Bellfin 633–637 each use arrival, prepare, release, terminal attack and death. Audio is registered separately.

## Reproduction

Work from a project root on Windows with Blender 5.3, Python, NumPy, Pillow and MSVC available. The included samples allow rebuilding the Blender scene without a compiler. The C++ batch also looks in the original relative Rivet staging folder during development, or uses the checkout's Source/Flux headers. Set the BLENDER environment variable to the full executable path.

```powershell
python -B Art/OpalForge.py --generate-header
Art/OpalProbe.cmd
python -B Art/OpalPlanes.py
python -B Art/OpalCheck.py
python -B Art/OpalRead.py --distance
python -B Art/OpalGallery.py --warnings
& $env:BLENDER -b -t 1 --factory-startup --python-exit-code 1 -P Art/OpalContact.py -P Art/OpalSight.py -- --strict
& $env:BLENDER -b -t 1 --factory-startup --python-exit-code 1 -P Art/OpalStudio.py
& $env:BLENDER -b Art/OpalCourt.blend -t 1 --python-exit-code 1 -P Art/OpalReopen.py
& $env:BLENDER -b Art/OpalCourt.blend -t 1 --python-exit-code 1 -P Art/OpalCinema.py -- 0.290 1.290 2.290 0.332 1.332 2.332
python -B Art/OpalGallery.py
```

The 360-frame 30 fps study compresses three poses and their transitions. The six original CPU Cycles proofs precede small tail and stance refinements. OpalRead.png and OpalDistance.png use the final vertex stream. The shaded renders include procedural finish variations. The game uses RailArt, M_Galleria, and separate lamps. The material fallback individually binds colors so it costs more draw calls.

The boss has 33,290 triangles in 32 parts and 38 normal sections. Coralline has 5,458 triangles and Bellfin has 3,308, each with 12 parts and 13 normal sections. The sweeps measured boss radius 334.34 cm and maximum height 653.12 cm, Coralline 107.39 cm with claws and 205.95 cm high, Bellfin 91.82 cm and 194.66 cm. All meshes are nonblocking. The actor shader fallback costs up to 174, 57 and 35 sections respectively.

Native and portable checks covered 56,808 pose states, 5,400 simulated boss sequences, 1,080 controller paths after 300 ms of reaction at 305 cm/s on open level terrain, and 4,800 add attack sequences. Peak 70 of 96 pooled strips. Blender found connected assemblies over eight poses each. 3,540 sight samples from ±27 degrees at 4.35–64.99 m saw at least 59 of 81 central rays on the open heart, 77 on each baton, 40 and 67 on the adds, with no sampled closed-center leaks. Adapter probes use stand-ins for world geometry and UE types. They do not test real frame cost, physical controller input, or the integrated level.
