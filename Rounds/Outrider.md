# Outrider

[Three ways to play](../Outrider.md) · [Journey, scope and swarm gallery](../Previews/Outrider.md) · [Optical sight construction](../Art/Oculus.md)

The opening sequence now stores independent Campaign, PvE Expedition and Endless Swarm profiles. The editor test switches among them and checks confirmations, rapid inputs and restoration. The Expedition test exercises both approaches to a keep and retains the chosen reward after a retry. The swarm script reaches a district boss and a warden. The optics tests fire from aim, change power and compare with the original models.

Use Verify.ps1 for the complete editor suite. Capture.ps1 -OutriderOnly recreates the offscreen gallery. Run python -B Rounds/StartBook.py to rebuild the handbook. The guide, installer and ZIP scripts share the version and new chapter list in Rounds/Editions.py. See [delivery checks](Launch.md) for packaging steps.

## Save handling

Keep the complete SaveGames directory together. The test journeys use disposable profiles. Recovery checks operate on a separate sandbox and never start the standalone.


## Release validation

Unreal Editor completed 163 checklist entries, including 148 automation cases. A separate capture pass recorded 74 frames across five sessions. The controls were exercised through simulated input. The sight alignment sweep covered 1,920 samples.

The asset audit counted 1,588 meshes and 3,605,195 triangles. Both ZIPs passed their delivery checks and the offline handbook loaded correctly. The Windows Shipping executable stayed closed. The original campaign files matched their saved hashes.