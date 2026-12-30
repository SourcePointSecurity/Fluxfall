# Traverse

[Player guide](../Traverse.md) · [In-game gallery](../Previews/Traverse.md) · [Field research](ExpeditionDesign.md)

Each of the three destinations has a separate patrol layout, route conditions, movement cue and Custodian. The nine site checks inspect ground samples, moving gates, a pursuit between floors and restoration of the previous arena. The material pair compares four unlockable finishes under two surface settings.

The three order trials start at a prepared sector-five junction. Each trial watches both solo attacks, interrupts a paired attack and checks the objective after the first and second hits. They use controller and keyboard events to choose a reward, operate the relays and collect the order. They move the operator to test positions, accelerate damage and apply direct interrupts to check a guarded gate, a defeat, an exit at the chest, the three phases and a single receipt. These scenarios test transitions and rewards. They do not measure fight duration or difficulty.

Blender checks reopen the saved [Custodians](../Art/Custodians.md) and compare joint transforms, masks and mesh exports. Run Art/Passages/Sweep.py in the saved Passages.blend scene to check moving parts and read back the exported geometry.

Capture.ps1 -TraverseOnly collects 151 frames across 14 offscreen sessions. Verify.ps1 includes TraverseCheck, Traverse1Check, Traverse2Check, Passage0Check, Passage1Check, Passage2Check, Passage3Check, Passage4Check, Passage5Check, Passage6Check, Passage7Check, Passage8Check, MetalPassageCheck, MetalBasicCheck and Flux.Traverse.Tickets, Flux.Passages.Custodians, Flux.Arena.Passage.
