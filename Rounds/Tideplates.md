# Tideplate checks

[Player guide](../Tideplates.md) · [Screens](../Previews/Tideplates.md)

## Coverage

Run both [Flux.Gunsmith.Tideplate tests](../Source/Flux/TideplateTests.cpp). SlotLedger checks independent ownership and a temporary loan. FitAndControls checks all 134 receiver families. Each seal belongs on the frame and preview. Check that the magazine and moving action remain clear and that a locked preview leaves the equipped paint intact.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/TideplateTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxTideplate -FluxTideSurvey` to the game launch. Add `-FluxShots` for captures.

Expect 137 inspections in the survey, one per family plus three collector guns. Check the nine views, including a locked seal, the ultrawide pointer preview, zoom and a fired round. Replace `-FluxTideSurvey` with `-ClassicTideplate` for the three-gun check of static seals. On both paths, leaving the range must restore the original character and equipped finish.
