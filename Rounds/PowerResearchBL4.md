# Skill trees and controller readability

First-party design notes reviewed on December 28, 2026. These sources document design choices and reported fixes. They do not establish which classes are most popular. The proposals below are specific to Fluxfall.

## What the developers changed

- The original design gives a class three choices of active ability. Passive branches, augments and capstones adjust how a build works. [Gearbox creative director on skill design](https://blog.playstation.com/2025/04/30/borderlands-4-revealing-vault-hunter-skills-new-planet-kairos-and-more/)
- A later class removes conventional capstones. Investment across its three trees earns extra modifier slots. The player can manage the amount of randomness while the basic cast stays useful. [Gearbox character designer on alternative progression](https://blog.playstation.com/?p=416687)
- One balance pass moved a key retargeting effect from a modifier into the base ability and gave the freed modifier a different purpose. [January 2026 balance notes](https://support.borderlands.com/hc/en-us/articles/48589379180051-Borderlands-4-Major-Update-Notes-January-29-2026)
- A later character offers three distinct combat loops. One spreads an affliction on defeat, another creates a single decoy and a third ties a decaying resource to a companion. The same release raised the level cap and addressed controller focus after loading. [September 2026 update](https://support.borderlands.com/hc/en-us/articles/55222770907539-Borderlands-4-Version-1-10-September-10-2026)
- Specializations extend progression into endgame. [2K endgame overview](https://newsroom.2k.com/news/borderlandsr-4-unveils-endgame-and-post-launch-roadmap-details)
- Accessibility options include menu text sizes, controller and keyboard remapping, camera motion controls and damage number visibility. [Official accessibility guide](https://support.borderlands.com/hc/en-us/articles/44680805240979-Borderlands-4-Accessibility-Settings-and-Options)
- The team added scrolling for long descriptions, made boss markers track active effects and kept inputs usable during videos. [April 2026 interface changes](https://support.borderlands.com/hc/en-us/articles/51249593802899-Borderlands-4-Version-1-6-April-30-2026)
- The team later clarified additive versus multiplied damage, corrected controller hints and cleared stored damage when changing an augment. [October 2026 corrections](https://support.borderlands.com/hc/en-us/articles/56652595228051-Borderlands-4-Version-1-11-October-22-2026)

## What Fluxfall already offers

Each of 22 operators has a six-skill personal tree with two progression lines and up to two ranks per skill in `Hero.h`. The operator power is separate from the selected class. Each of 23 classes has a signature, three simultaneously accessible path powers, 18 skills, an exclusive apex and an independent XP track. Each trained node can act as the pin for the power in its column. Leaving a branch on automatic selection follows the deepest trained node.

The first point at operator level 1 opens one branch. Levels 2 and 3 make opening the other two possible. Class ranks 3, 6, 10, 15 and 21 can also contribute up to five points within the shared 20-point class cap. A row-five bridge needs a row-two investment elsewhere. One apex can open on point 12. Existing legal combinations, saved pins, per-class XP, ranged loans and operator talents should survive any addition.

## Recommended order

1. **Make a one-point decision easy to see.** Label the current and proposed changes for both the always-on skill and its cast effect. In `VocationView.cpp`, the passive description uses the next rank while the focus uses the owned rank. For a two-rank node this can show two different ranks without identifying either. Derive a legal trial with `FluxClasses::Learn`. Resolve the active pin before and after and state when another trained node will keep the pin. Preserve the separate preview for an untrained node.
2. **Show the reason for the lock.** Light the exact parent and the other-branch row-two options for a blocked bridge. Report the remaining earlier points, the active competing apex and both next earning opportunities. The header already shows operator level and class rank. `FClassDesk::Cost` only reports operator level on its point-shortage line. Use one helper for both. Never promise a new point at the cap.
3. **Prototype a horizontal alternative to an apex in the Class Lab.** Require 11 points in earlier rows, a learned bridge, and a learned second-row skill in all three paths. Make the twelfth point choose either a normal apex or a single cross-branch interaction. For example, after evading with a trained movement path, the next trained ward placed within 3 seconds can also protect a companion already in range. Consume the effect once, give it a 9-second recovery and never let secondary effects retrigger it. The numbers are experiment parameters. Test alongside the best existing one-apex build. Keep this opt-in and separate from stored rank bits until it has a versioned migration.
4. **Keep core abilities satisfying without a modifier.** Exercise a single root against a lone boss, an open pack and an empty lane. For powers that depend entirely on kills, consider a smaller once-per-cast fallback when hitting a boss. Pinning should reward a deliberate change of tactics. Exclude extra rank XP, free kills and proc feedback loops from fallback events.
5. **Let the existing tools teach it.** Keep the current LT + Y signature, held Y branch bank and operator hotkey. Use the existing L3 / J skill reel and RB / V jump-to-effect inside the viewer. On the skill page show a phrase such as “On first hit” beside the effect, place the inactive pin in a hollow marker and label the active one. For controller users, show any long explanation in a stable, manually scrollable panel with a close action. Keep motion optional and display enemy effect icons only while they apply.

## Checks before shipping

- Sweep all 23 classes, 414 skills and 690 rank effects. Confirm next-rank text and post-apply results agree, including untrained, pinned elsewhere, capped and auto-selected cases.
- Exercise the first three unlocks, every class rank milestone, exact point 12 and cap 20. Verify a prerequisite refund forecasts every removed rank and pin. Confirm malformed saves normalize to a legal tree without creating points.
- Compare A and B in the Class Lab with the same weapon, target layout and class rank. Track damage, active uptime, mana, survival and companion contribution. Require the source operator to remain unchanged after the loan.
- During a cast, switch class or equipment, refund a pin, enter a new level and reconnect a controller. Reject stale proc charges, duplicate rewards, free cooldown resets and hidden input changes. Check 1280 × 720, larger text, reduced motion and a missing clip.

