# Forge rounds 31â€“40

I planned two operator passes, three paired threat passes, two boss studies, two firearm passes and an integration check. For silhouettes that read at a distance, I paired large shapes with local detail around the face, weapon or core. Chamfers catch highlights on hard surfaces. [Blender bevel guide](https://docs.blender.org/manual/en/5.0/modeling/meshes/editing/edge/bevel.html) Workbench cavity shading helps check inset faces and overlapping plates during review. [Blender Workbench options](https://docs.blender.org/manual/en/5.0/render/workbench/options.html)

## Tests planned before modeling

| Round | Deliverable | Acceptance check |
| --- | --- | --- |
| 31 | Flint, Nyx, Sol | Compare the three helmets and inspect 672 Ã— 768 portrait framing. |
| 32 | Hero badges | Fit the weapon and wrist mounts and match each chest logo. |
| 33 | Bastion and Scorpion | Check shield and pincer clearance around the core. |
| 34 | Specter and Sapper | Check the floating silhouette against the grounded charge carrier. |
| 35 | Monk and Wasp | Inspect prayer beads, wings and moving arm pivots. |
| 36 | Hydra | Separate three heads in a front view and keep the center open. |
| 37 | Regent | Check crown, armor, weapon pivots and foot contact. |
| 38 | Lance and Hammer | Verify sight clearance and reload geometry for both weapons. |
| 39 | Fang, Cannon, Prism | Verify lengths, hand poses and magazine-free bodies. |
| 40 | Full catalog | Check the ASCII meshes, all portraits and generated motion samples. |

### 31 Â· Operators

I modeled Flint with a plated respirator and horizontal slit visor, Nyx with a hood and raised blade fins, and Sol with an ivory helm, gold sun ring and feathered shoulders. I rendered the [team](../Art/Outriders.png) and inspected all three individual portraits at game size. Each fits inside its 672 Ã— 768 crop. The validator checked the PNG signatures and dimensions of all six operators.

### 32 Â· Badges

I matched the heroes to three distinct chest, wrist and receiver emblems. Flint carries a battlement, Nyx a cyan chevron and Sol an eight-ray sun. The shared right-hand pose supplies the same mount for every family. The three new exports passed wrist and receiver height checks plus triangle validation, bringing the active total to 100.

### 33 Â· Ironclad

I built Bastion with tapered shield rails and Scorpion with a segmented overhead stinger and independently pivoted pincers. Both [attack poses](../Art/Ironclad-pose.png) leave a visible red core. The seven sampled frames passed motion and sole-height checks.

### 34 Â· Blackout

I paired a floating hooded Specter with a grounded Sapper carrying six charges and paired launchers. The first render cropped the top of the Specter's ring, so I widened the camera and [rendered again](../Art/Blackout.png). Both rigs passed seven pose samples. The loader checks treat a flying rig separately from a grounded one.

### 35 Â· Vigil

I built a Monk with beaded armor and ringed palms, and a Wasp with paired wing turbines. I updated the Monk's mask after checking the first render. [The second render](../Art/Vigil.png) separates the forearms from the torso. The six new regular enemies passed five front-facing visibility checks per core in the neutral poses.

### 36 Â· Hydra

I modeled three flared cobra heads on a shared torso, paired pointed launchers and two tail tips. The first review found the fangs hidden behind the jaw, so I moved the fangs forward and [rendered Hydra again](../Art/Hydra.png). The torso and necks move together. The arm pivots, core and feet passed all seven pose samples.

### 37 Â· Regent

I built Regent with a floating crown, paired swords, a layered cloak and six pennants. [The neutral render](../Art/Regent.png) shows the spacing of the sword guards around the weak point. The crown is part of the torso. All 132 active meshes passed the geometry test at this stage. Each of the eight new rigs passed seven animation samples.

### 38 Â· Lance and Hammer

I built the 94 cm Lance with split rails, a folded bipod and a stepped scope. Hammer is a 64 cm twin-barrel shotgun with an exposed hinge, shell rack and removable drum. I reviewed [the two silhouettes](../Art/Siege.png), checked magazine triangles against the bodies and measured the forward extent of each muzzle. The static centerline clears both weapons, using the lower sniper aim offset for Lance.

### 39 Â· Fang, Cannon and Prism

Fang has a folding stock and a curved feed. Cannon has a finned cooling sleeve and visible ammunition belt. Prism has a central cyan emitter and three tapered rails. All three have separate magazine, armory and first-person exports. [Their profile render](../Art/Tempest.png) shows the material contrast. Muzzle lengths of 41, 79 and 71 cm passed the 2 mm tolerance. No magazine triangles were baked into their corresponding bodies.

I also exported five independent moving assemblies. Lance's charging rails, Hammer's side pistons, Fang's bolt, Cannon's recoil cylinders and Prism's conductor sleeves each slide along their weapon's local X axis. Full travel is 6, 4.5, 3, 5 and 6 cm respectively. Each armory preview includes the assembly in its resting position.

### 40 Â· Export verification

I ran `python Art/validate.py` on 153 runtime mesh files totaling 309,540 triangles, including duplicate preview geometry. The three legacy Sentinel meshes remain separate. All checks passed, including six PNG headers, magazine separation, finite coordinates, triangle area, signed volume and 80 front-facing core rays. The Blender generators also sampled seven poses per new rig for 56 total pose checks.

As a separate test, `Art/roundtrip.py` reopens the shipped triangle files, assembles the eight enemy kits at their attachment points, and checks a stationary center aim ray against each of the 18 weapon families and all six hero badges. I sampled each new moving assembly at rest, full stroke and three intermediate offsets. Every ray passed. The validator also checked the action geometry against both the preview and separate ammunition and body files. I reviewed [the round-trip image](../Art/ForgeReview.png), including the corrected Hydra fangs. These tests cover Blender and exported geometry. They do not exercise real-time combat or materials in Unreal.

I also modeled a dedicated [equipment chest](../Art/Gear.png) with armored corner skids, locking bars, handles and cyan stacked-plate marks on the lid and all four faces. The 4,160-triangle export fits the 80 × 60 × 55 cm neutral bounds and sits on the floor. Its 1.5× in-game size is 120 × 90 × 82.5 cm.
