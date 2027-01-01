# Enemy tactics checks

[Player guide](../Contacts.md) · [Screens](../Previews/Contacts.md)

## Encounter integration

[Arrival rules](../Source/Flux/FieldLife.cpp) keep species appointments separate from normal infantry. [Contact logic](../Source/Flux/FieldContacts.cpp) samples volatile rig positions so the visible lens, wings and bodies, including transitions, participate in combat. [Input trial](../Source/Flux/FieldContactsTrial.cpp) uses five actual spawns with live attacks, interrupts and defeats.

Run SpeciesCheck and SpeciesQuietCheck for full and reduced visual effects. WeakspotCheck tests aimed contact, assist, shapes, casts and projectiles. Verify the guide videos independently with python -B Rounds/StageReels.py --thorough --only foe. The [offline guide](../Previews/Contacts.html) is independent of game saves.

## New species and armored ranks

BreakshoreFauna checks four new rigs in the field. CrestTrial exercises six older enemy types at every detail tier, checks the exposed eye against its real hit volume and places nine contenders under the four-rig budget. Each active crest uses two extra components and no local lights. GuideGalleryCheck visits all 15 entries in the game.

Run `Rounds\BreakshoreCrestStudy.cmd` for the portable pose and clearance replay. [Editable Blender rigs](../Art/BreakshoreCrest.blend) and [their generator](../Art/BreakshoreCrestStudio.py) use the same source geometry as [the game](../Source/Flux/BreakshoreCrestData.inl).

## Specter and Sapper counters

The [projection](../Source/Flux/BreakshoreSignals.cpp) can replace an even-numbered attack starting at zero. It only accepts ordinary, naturally scheduled enemies from district four of Campaign, PvE Expedition and Endless Swarm. Earlier saved districts finish on their prior rules. Special rigs, bosses, explicit overrides, unseen launches, occupied landings and active hazards keep the existing attack. Use `-ClassicSignals` to disable these two alternatives.

The existing controllers assign the attack first. [Support fire](../Source/Flux/SupportLine.cpp) can reserve the new salvo only when it has already authorized three rings. One- and two-ring limits stay in force. A signaled attack extends the danger reservation. The line cannot turn with the player once marked. A successful disarm leaves the center ring in place. The blast sizes, strength, bolt speed and recovery times are unchanged.

Only one projection can be active. The striped pad, diamond, crosses and arrows share one procedural mesh section. The section uses the existing vertex color material and no tick, lights, shadows or collision. A cut replaces its geometry once. A successful landing defense, interruption, defeat or release destroys the mark. The caption and timer use the larger single-line captain slot and require a clear view.

Run `python -B Rounds/BreakshoreSignals.py` for a [standalone survey](BreakshoreSignalsStudy.cpp). It uses the same [pad and line rules](../Source/Flux/BreakshoreSignalsRules.h) and navigation grid as the game. Three 450-district rotations covered 4,152 player positions including 1,350 constrained and 102 elevated starts. The survey found 64,310 landing plans and 181,400 salvos with routes out. A plan counts only after passing the terrain checks. Unavailable alternatives leave the regular enemy attack intact.

The survey checked 771,720 fast dashes and 2,948,520 escape walks at twelve update rates from 12 to 240 Hz. It allowed 0.33 seconds for reaction, acceleration from rest to a conservative 310 cm/s aimed walk and 35 cm of extra travel. The smallest margins were 0.137 seconds to contest a pad and 0.480 seconds to reach safety before a blast. The survey models the enemy and terrain in isolation. Dynamic objects, character sweeps and sight are checked separately in the game.

Run SignalsCheck, then `python -B Rounds/BreakshoreSignals.py --log Saved/Verification/SignalsCheck.log`. The [editor trial](../Source/Flux/BreakshoreSignalsTrial.cpp) starts two coastal districts and one inland district with disposable profiles. It draws stock host IDs from the current roster, suppresses optional body substitutions and places the casts in clear lanes. It tests an unchecked blink, entry with the real capsule sweep, critical interruption, a full salvo and a disarm in each mode. Negative cases introduce a physical wall, an existing stun, a protected spawn, reserved shots and ineligible attacks.

For the same replay, pass `--frames` and the original Screenshots directory to `BreakshoreSignals.py`. The reader checks the left-side landing stripes, the countdown, contrast of all nine captions and retirement of the Specter marker. It compares the line and disarm views at two projected arc locations. Only the outer ring should vanish. A gold exclamation point crossing the end of the timer also fails the test.

The three-mode replay passed 5,397 checks. It recorded 15 casts, 18 impacts and three bolts, with a peak of 648 triangles for the shared warning marks. No profile writes occurred.

An earlier camera angle left only 35–37% of the landing samples clear. A duplicate warning symbol also crossed the timer. The updated camera frames the pad on the open side. The generic warning yields to the named timer whenever that caption is visible. In the twelve new captures, 94.4% of the landing samples were cyan in each mode, all nine captions cleared the timer and the lowest sampled contrast ratio was 10.77 to 1. At least 91.7% of the outer arc samples changed on disarm and at least 99.3% of the middle samples stayed in place. These results apply to the replay camera and its lighting.

## Practicing counters offline

Run `python -B Art/contacts.py --check` to verify the one-file viewer. The [exporter](../Art/contacts.py) takes both windups, danger radii, landing and exit points, fuse delays, jog pace and bolt parameters from the game. The [Specter](../Previews/Contacts.html#specter) and [Sapper](../Previews/Contacts.html#sapper) examples use an open lane. Each assumes an accurate hit when the player chooses to fire. They omit camera aim, cover, boosts and the other combatants.

Run `python -B Art/contacts_test.py` in an environment with Playwright and Chromium. With the network and GPU disabled, the test opens both drills at ten viewport sizes. Fifteen response sequences run in both directions at nine update rates from 12 to 240 Hz. The 270 outcomes cover early and late shots, misses, contesting the pad and walking to either marked exit. One case stops just outside the stripes, too close for the flier to land but too far to cancel the bolt or blasts. Separate live tests use a touch target, keyboard, simulated controller, disconnect and held buttons on reconnect. They check playback, reduced motion, cue timing, deep links and restoring the prior frame.

## Clarity under heavy fire

[Threat marks](../Source/Flux/BreakshoreReads.cpp) use the live warning timer and keep their shapes when motion and flashes are reduced. A visible mark needs a clear trace both to the defender and to the proposed drawing position. The renderer tests the eight most urgent candidates, checks both shoulders, reserves the center for aiming and keeps markers apart. A creature’s own attack path, the existing warning sound and field hazards continue independently. Use `-ClassicReads` to compare with the prior presentation.

| Scene | Display budget | What to inspect |
| --- | --- | --- |
| Four committed attackers | Four symbols | Each symbol sits beside its owner. The facing direction and the center sight remain visible. |
| Two ranks and 24 projectiles | Three symbols | A second mark cannot cover the first. A hit flourish yields to a live warning. |
| Same scene with Compact, shake off and Flash at zero | Two symbols | Shapes, dark backing and the timing strip persist. |
| A solid screen, cloak, stun or interruption | No symbol for that attack | The mark retires on the next presentation update. |
| Original, rival and alternate Warden | One pair of shoulder effects at most | A hit must remove health. Armor responds on the 54 decorated forms. Motion off preserves the base pose. |

Run `Rounds\BreakshoreReadStudy.cmd` to exercise the actual mesh generator, monochrome shape differences down to 19 pixels, 52 concurrent threats at 15 rates, repeat hits and joint limits on every decorated form. The draw budget is one section of 152 triangles including unused slots. Updates reuse one component. Empty slots collapse to a point. In an empty encounter the section is hidden. There are no added lights, collision surfaces or independent ticks.

Run `python -B Rounds/VerifyTogether.py --workers 1 --only ReadCheck` with captures enabled. Use the specific screenshots directory of that run for this measurement.

```powershell
python -B Rounds/BreakshoreReadFrame.py Saved/Verification/ReadCheck.log path/to/Screenshots
```

The image check uses the game’s own projections to find the symbols. It compares the 93rd percentile of the center to the median brightness of two dark side strips. The first visual review found a rifle scope and a swinging bell covering part of an otherwise legible cue. The test now samples each border separately for missing backing. The renderer reserves the optic area and projects the mark toward the camera after testing the full sightline.

The same check measures 14 impact strips against their dark outlines using the actual submitted mesh vertices. The three pairs of shots include ordinary, critical and reduced-motion responses. The local regression threshold for cues and strips is 3:1. The check also covers clipping, separation, center clearance and a combined 1.4% area ceiling for warning marks. A sample of screenshots cannot certify all display modes or accessibility needs.

Each captured glyph is matched in grayscale against all six silhouettes exported from the runtime. The intended shape must rank first with a normalized correlation of at least 0.56 and beat the runner-up by at least 0.10. Another pass samples all 54 timing bars against the attack phases in the log. The test keeps the compact and reduced-flash shots in the same comparison.

At 1280 × 720, the 15-view regression measured 18 warnings and 14 hit strips. The lowest contrast was 10.15:1 for a warning and 8.16:1 for an impact strip. All 36 border samples were dark, all 54 timing bars matched and the lowest silhouette correlation was 0.757. The four-sign case occupied 0.594% of the screen in total using conservative bounding squares. The editor recorded 0.069 ms mean and 0.160 ms peak CPU preparation time over 228 post-warmup samples. This measures the cue update alone.

The design uses Microsoft's guidance on [contrast](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/102) and [reinforcing information with symbols and shapes](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103).

## Offline viewer

Use the installed silent local reels. The [converter](BreakshoreContacts.py) keeps all 88 frames of each new clip and the attack frame recorded by the game. Supply a local encoder path when rebuilding the frame cache.

```powershell
python -B Art/contacts.py --encoder Saved/Cut/ffmpeg.exe
python -B Art/contacts.py --check
python -B Art/contacts_test.py
```

The [native study](BreakshoreReadStudy.cpp) writes the six accessible shapes and their three timing phases to a scratch directory. `Rounds\BreakshoreReadStudy.cmd` compares that output to the [stored polygons](BreakshoreSignals.json). The viewer embeds this data and the films in one local file. To refresh the page after a style change, run `python -B Art/contacts.py` to reuse its verified frames.

The isolated browser test decodes 347 studio and 880 gameplay frames. It checks 150 responsive layouts, touch and keyboard navigation, simulated controller reconnection and both possible results for all 15 quiz questions. The warning drill adds 60 views from 320 to 3,840 pixels wide. It checks the actual displayed polygons at 0%, 41%, 42%, 75%, 76% and 100%, quarter-speed playback, motion preferences, quiz isolation and preservation of the current clip.
