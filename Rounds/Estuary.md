# Estuary

[Player guide](../Estuary.md) · [In-game gallery](../Previews/Estuary.md) · [Field research](ExpeditionDesign.md)

The open region uses one continuous layout with eleven ramps, a courier gondola and three linked wards. The Atlas preserves the main Expedition contract. Each sealed chest remembers the seed, circuit, ward, difficulty and exact gun. A separate payment consumes the ticket once. The board compares the three offers together, preserving an unclaimed chest before choosing the remaining guns. It favors distinct weapons, then new items, then the ward’s specialty and new families. The ledger checks 160 combinations of player level, seed, circuit and claim status as well as missing and stale records, capped experience, repeated claims and upgrades.

EstuaryPlay uses controller and keyboard events for the Atlas, local map and travel. It fires at live coils, checks the Heroic ward and tests a death and a return from the junction with unopened rewards. It stages positions, damage and interrupts for repeatability. BasinViews separately drives the player across the elevation changes and back and checks a pursuer for clipping or relocation.

The Blender sources are Art/Estuary/Estuary.blend and Art/TideWardens.blend. The 68 environment meshes and 45 guardian parts use the same attachment and motion conventions as the runtime. Art/TideCheck.py reads back the mesh and pose data. Run Art/TideReopen.py with the warden scene open in Blender to compare joint and lamp channels.

Capture.ps1 -EstuaryOnly collects 56 frames across 2 offscreen sessions. Verify.ps1 includes EstuaryCheck, BasinRouteCheck and Flux.Arena.Estuary, Flux.Estuary.Garden, Flux.Estuary.Ledger.
