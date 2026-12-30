# Glassworks 35–36

Duet carries a continuous blue light pipe on the rear face of each sliding upper. One loop passes in front of the other. The crossing, serial 808 and split diamond stay readable in both hands. Hailstone shows a gyroscopic green core through two actual openings in the swinging arms. The rail ends preserve a clear shot and the instrument scale under the rear sight reads over dark and light scenery.

## Socket contract

Coordinates are local centimeters, +X muzzle, +Y right, +Z up. The pitch/yaw/roll convention matches Unreal. All rigid parts share the frame origin except the centered projectile. Each aiming channel passes through Y0 Z11. Hands and pins are separate and retain their own coloring. The two guns have 10 exported meshes in total.

| Model | Tip | Pin | Triangles | Sections |
|---|---|---|---:|---:|
| 35 duet | 30, 0, 2.5 | 0, −2, 0 | 11,972 per hand | 22 per hand |
| 36 hailstone | 68, 0, 1 | 0, −3.15, 0 | 23,624 loaded | 34 loaded |

The counts exclude gloves, sleeves and optional uniform pins. Both rifles and pistols in this project use a shared control group. Place hand_right at (−6,4,−9), unrotated, and hand_trigger relative to that at (7,−0.55,3.2) with Yaw −10° × finger. The bench uses only the complete static _preview.tri. Duet shows one full sidearm in its inventory slot.

### Duet

Use duet_frame, duet_action and duet_mag on both sides. The single left reflection of the complete rig scales Y by −1. The wrist, trigger and mounted badge inherit this. Give each firing hand its own recoil. The slide travels X −3.8 × recoil. Use its ice lamp #50D7FF for the link flash.

The study holds the right pistol at (38,16,−16) with yaw −4° and the left reflected at hip. The aimed right grip is at (38,0,−11) with zero rotation. The left remains low at (36,−18,−16.5) at pitch −2°, yaw 5°, roll −14°. Moving the aimed left side to Y −19 allows more space for independent sway. In the paired reload both firing grips remain seated. Camera-space offset for right is (11×Drop+7×Dip,−3×Dip,6×Dip) with angle offset (2,−10,45) × Dip and analogous reflected left. Delay the left reload by 12% of the cycle.

After the first 6 cm of local ejection the magazines should fall along camera-down. In the unmirrored space, add max(0,−Z−6) × (−sin(p), cos(p)sin(r), 1−cos(p)cos(r)) to the usual magazine translation, where p and r are pitch and roll of the reload tilt. Mirror once with the rest of the left rig. This change avoids crossing the two ejected magazines under inward cant. For optional single-pistol presentation the fallback pair pose is (−5.88,−7.18,−7.93), and the optional hand_load socket (−4.8,−5.8,−15.31) is relative to the detachable magazine.

### Hailstone

Use hailstone_frame, hailstone_mag, hailstone_action plus hailstone_pawl_l, hailstone_pawl_r and hailstone_round. The support hand_cradle sits at (31.75,−8.69,−10.2), zero rotation. Transfer to hand_box at (12,−14.4,−21.5) in magazine space with the existing reload curve. The piston moves X −4.2 × recoil. Each catch swings outward about its post, (42,7×side,1), by yaw 24° × side × recoil, side −1 for L and +1 for R. Translation is post minus rotated post.

The reusable 640-triangle projectile centers on the origin, within 12 cm radius. One signal color #FF3473 satisfies both projectile and finish lamp rules. Retint that light mint #3DF9E8 on the loaded weapon. The assembled preview has the mint color baked. With ammo and recoil k below .48, set the loaded sphere to (49,0,1−11k) at scale .53 × (1−.68×smoothstep(.04,.48,k)). Hide the ball when empty and during early recoil. The compressed refill expands as it rises between the return rails. In flight the world system can independently scale the ball to its full radius.


## Editable source and verification

From Art run `python -B Glassmakers.py` to rebuild the ten .tri files. The original cutwork and profile helpers live in GlassFiligree.py and GlassParts.py. For a self-contained deployment keep these scripts in the same Art folder as the established Highline Python tools, and preserve Content/Models including the 12 badge meshes. Staging can also read Lyra and Beryl from the Starfall authoring folder.

Run Blender 5.3.1 with `-b --factory-startup -t 1 --python-exit-code 1 -P GlassStudio.py` to generate and reopen Glassworks.blend. Passing `-- --verify` rechecks an existing scene. Add `--render` after the separator for transparent Cycles studies. Four 156-frame scenes include a hip/aim/reload study and a separate bench for each family, editable material slots and tagged vertex groups. The mirrored outer empty converts from the game's camera basis into Blender's right-handed view. The game consumes plain local part vertices before that transform. Animation is illustrative. The firing interval, aim transition, magazine handoff and trigger response belong to the live game.

| Check | Measured result |
|---|---|
| GlassFit.py | Reimported all ten meshes, inspected winding, closed edges, duplicates, exact assembled previews, 24 badge mounts, 30 sight rays and sampled glove contact. |
| GlassTrials.py | 960 radial muzzle samples, all 12 finish mask mappings, 55 drum handoff samples, 61 paired rotations and 726 separating-plane samples. |
| GlassClearance.py | No projected cross-material coplanar conflicts above 0.001 cm² in five positions per family. |
| Blender GlassInspect.py -- --islands | 25 travel samples per family. Contacts stayed on slide guides, the sliding sleeve and piston housing or catch pins. The ball was the only separate island in the loaded assembly. |
| Blender GlassStudio.py | Rechecked native vertices and source colors against exported triangles, plus 3,276 moving component transforms in the reopened file. |

Run the three standalone Python tests with `python -B` and NumPy installed. Add `--render` to GlassFit.py for the flat color, side and pose comparisons. Use the same background Blender flags for GlassInspect.py as for the studio. In the sampled firearm grip poses at most 0.6% of firing-glove vertices crossed the shell by over 1 mm along the test axis. Some glove compression and seated mechanical contact are intentional. The paired reload's smallest sampled separating-plane gap was 0.569 cm. With Y −18 on the aimed left pistol, the smallest conservative tilted-plane gap during aimed recoil was 0.109 cm. These offline measurements exclude weapon sway and camera shake. The scene uses 94° horizontal FOV at hip and 76° in aim. The final engine shaders, glows and performance require an Unreal run.


GlassFrames.py checks the ten Pillow-readable final Cycles frames. Both bench views have margins above 18 pixels, and all four grip views clear the precise center. Occupancy over 50% alpha was 12.8% hip and 16.8% aimed for Duet, 13.8% hip and 12.9% aimed for Hailstone. The old flat-color comparisons are compositional references only.
