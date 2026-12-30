# Highwater checks

[Player guide](../Highwater.md) · [Screens](../Previews/Highwater.md)

## Four families, 32 weapons

[Catalog](../Source/Flux/HighwaterCatalog.inl) appends weapons without reassigning the previous IDs. [Cycle rules](../Source/Flux/HighwaterCycle.h) implement the carbine chain, repeat hit, charged lane and delayed shot. Check the [weapon tests](../Source/Flux/HighwaterTests.cpp) and [input replay](../Source/Flux/HighwaterTrial.cpp) for reset conditions, hit caps and progression.

The [receiver test](../Source/Flux/ShoulderTrial.cpp) covers these models alongside the other 57. [Moving parts](ReceiverMotion.md) and [Gunsmith](Gunsmith.md) explain the attachment checks. Inspect sourced and loaned inventory independently.
