# Xbox weapon feedback

Use the controller vibration setting to choose the strength or turn it off. The sound, hit marker, animation and damage cues work independently. The settings apply to the standard combat layout and both alternate melee layouts.

## Firearms

Pull **RT** in the range. Fire a short carbine burst, switch to a scattergun, then try a slow precision receiver. A shot starts with a short high-frequency click. The lower motor carries the weight of the weapon. Pellet count, time between shots and the receiver’s usual recoil affect that pulse. The final round in a multi-round magazine adds a sharper click. A loaded gun still uses its normal charging cues.

The [Ropewalk and Icehouse receivers](../../Art/ArsenalTide.md) add a separate sound in the final fifth of an unsuppressed magazine. You can hear that warning with vibration turned off.

## Melee

On the default layout, press **R3** while facing an enemy. Try a foil, then a hammer or an impact shunt. A heavy swing carries more low-frequency weight. A counter adds a quick click. A sweep across several targets produces one main impact.

A clean miss is silent on the controller. A confirmed wall tap feels light, a machine contact has a short pulse, and a deflection gives a sharper answer. The [melee guide](Edges.md) covers the three equipment pages and attack layouts.

## Changing devices

A mouse attack or keyboard **X** takes over immediately. After the controller reconnects, let go of the triggers and strike buttons once before pressing again. The game cancels its active weapon pulses on a disconnect, loss of focus or sector reset.

## Verification

Run this offline from the project directory.

~~~powershell
python -B Rounds\ArsenalFeel.py
~~~

The probe reads the live firing intervals and pellet counts, checks both motor envelopes for every gun and melee style, then simulates overlapping inputs and reconnection. The matching Unreal automation is **Flux.Arsenal.Atelier.ControllerFeedback**. The native firing and melee trials check that simulated actions never start physical motors. Feeling the pulse on a particular controller is a separate hands-on check.

The design follows Microsoft's guidance on [configurable vibration and non-haptic cues](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/110). The implementation uses [Unreal dynamic force feedback](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/Game/Feedback/PlayDynamicForceFeedback) with independent, cancellable motor actions.
