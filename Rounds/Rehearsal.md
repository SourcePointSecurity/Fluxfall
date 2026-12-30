# Rehearsal

[Player guide](../Rehearsal.md) · [In-game gallery](../Previews/Rehearsal.md) · [Field research](ExpeditionDesign.md)

Proofroom uses a disposable copy of an Expedition build. Two recording slots preserve the full kit for a rematch within the current visit. An abandoned attempt leaves the previous result intact. The charge and action logic is shared with field combat. Damage credit stops at remaining health and at the exact end of a round.

The five-second markers show six amber segments and a distinct profile for each action. The artist source is Art/SemaphoreStudy.blend. Art/SemaphoreCheck.py checks timing and readable clearance. One marker can draw up to eight parts. The control case uses -ClassicSemaphore and the original brackets.

The controller trial starts two 35-second runs, checks comparisons, swaps kits, pauses, replays and visits the Loom. It uses a temporary camera to inspect the moving pieces for three of the photographs. Normal play keeps the player's view.

Capture.ps1 -RehearsalOnly collects 11 frames in one offscreen session. Verify.ps1 includes RehearsalCheck, RehearsalPlainCheck and Flux.Rehearsal.Practice, Flux.Rehearsal.Semaphore.
