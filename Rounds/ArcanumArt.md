# Arcanum artwork · rounds 181–186

[Arcanum.blend](../Art/Arcanum.blend) is the editable Blender 5.3 source. Play its two-second loop at 24 fps to inspect the wolf gait, turning spell seal, fireball mantle and spinning ice shard. [ArcReview.blend](../Art/ArcReview.blend) reconstructs a stride pose directly from the runtime files. The [review render](../Art/ArcReview.png) uses Workbench colors. In-game emission and additional particles come from the Unreal renderer.

| Round | Goal | Work and verification |
| --- | --- | --- |
| 181 | Give the spectral companion a clear silhouette | Lofted a tapered muzzle, raised ears, deep rib cage, narrow waist and haunches. Added layered blue guard hairs, luminous eyes, ankle bands and shoulder medallions. Moved the near fang outward and exposed more of the eye after reviewing the first render. The five unique wolf meshes total 3,124 triangles. |
| 182 | Articulate the companion about seven pivots | Instanced the two leg designs without mirroring. Keyed diagonal pairs through 22° of travel in each direction, with up to 4 cm of lift. Used the actual lowest rotated vertex to compensate for changing sole height. Added head pitch, torso movement and tail yaw. Checked the saved poses for foot contact, diagonal synchronization, head and tail placement, and loop closure. The assembled wolf uses 3,928 triangles. |
| 183 | Make a recognizable legendary spell pickup | Built an open violet book with layered pages, metallic corners, etched lines, seals and a floating crystal. Two crossed gold frames make the crystal recognizable while rotating. Dropped unnecessary bevels, reducing the book from 1,240 triangles to 1,048. Verified a floor-centered origin and clearance beneath the 214-triangle rune throughout the source animation. |
| 184 | Separate projectile motion from flame rotation | Built a 384-triangle molten sphere with gold seams and six tapered flame ribbons in a separate 456-triangle mantle. The sphere fits a 15 cm radius. Checked the mantle's radial envelope under 22 cm and aft extent at X −44 cm. Verified the two centers coincide for the entire animation. |
| 185 | Keep dense ice storms inexpensive | Replaced layered ridge meshes with eight alternating crystal sectors and six tiny splinters. This retained three color sections and reduced each shard from 284 to 96 triangles. Checked both ends, a 7 cm radial limit and the narrow point at X +28 cm. |
| 186 | Check the exported meshes independently | Reopened the saved source and compared each triangle vertex and its color against the serialized geometry to 0.001 cm. Checked 49 poses including the loop endpoint for all 12 instances. Recreated fresh Blender meshes from the ten files and reviewed their assembled silhouettes. Reframed the camera to keep the entire book in view. The expanded Python validator passed on all 191 active files, totaling 396,912 triangles. |

## Runtime attachments

All positions are centimeters, with +X forward, +Y right and +Z up. The wolf root sits on the ground. Both copies of each leg retain the same handedness. Armor, fur and eye details are part of their parent mesh.

| File | Origin and motion |
| --- | --- |
| `wolf_body.tri` | Root plus (0, 0, 66) |
| `wolf_head.tri` | Body plus (41, 0, 12), pitch to bite or look up |
| `wolf_fore.tri` | Body plus (33, ±14, 0), paired with opposite hind leg |
| `wolf_hind.tri` | Body plus (−34, ±14, 0), soles at local Z −66 |
| `wolf_tail.tri` | Body plus (−46, 0, 7), sweep in yaw |
| `tome.tri` | Centered on lower spine, bottom Z 0 |
| `tome_rune.tri` | Book plus (0, 0, 29), yaw and vertical bob |
| `fireball.tri` and `fireball_mantle.tri` | Shared projectile center, mantle rolls about X |
| `ice_shard.tri` | Centered on flight axis, length 56 cm, point toward +X |

The source loop demonstrates the rigid pivots. Unreal drives movement separately. The checks above cover Blender poses and serialized geometry, without launching Unreal. To rebuild and reproduce them, see [Art/README.md](../Art/README.md).
