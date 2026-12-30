# Highwater design notes

## What players asked for

A favorite gun should keep growing alongside an operator. The old Forge, Prism rails, refinements, patterns and class trees already made guns powerful. The missing choices were accessories as long-lived loot, recognizable hardware in first person, efficient ways to compare kit combinations and a place to test them without touching a campaign.

## Reference work

These design references informed the original Fluxfall systems.

- Activision describes limits on attachments, distinct attachment categories and stat tradeoffs. Fluxfall uses ten functional sockets with a two-to-ten point budget. The cost model is specific to this game. Sight color and reticle shape are always free. [Black Ops 6 weapons and loadouts](https://www.callofduty.com/guides/blackops6/pre-game/call-of-duty-guides-black-ops-6-multiplayer-pre-game-weapons-and-loadouts)
- Destiny 2 uses weapon progress to open up choices for crafting and later reshaping. Here mastery and weapon rarity increase the fitting budget. Changing a build is free. Crafting an item or improving its rarity costs springs. [Bungie crafting guide](https://help.bungie.net/hc/en-us/articles/4415502983188-Weapon-Crafting-Guide)
- Bungie's inventory guide describes a vault and character inventory. Fluxfall keeps a separate parts collection for each of its thirty journey slots. A design refers to currently owned parts, so a late upgrade propagates through every saved build within the profile. [Bungie inventory guide](https://help.bungie.net/hc/en-us/articles/360049199931-Destiny-2-Inventory-Management-Postmaster-Vault-and-Character-Inventory)
- Gearbox discusses mixing traits from different weapon makers. In Fluxfall, projectile timing, a weapon's own mechanic and a selected accessory all have separate jobs. For example, a frost receiver chills a target and Split quartz ammunition rewards the next hit. [Gearbox on weapon behaviors](https://blog.playstation.com/2025/04/30/borderlands-4-revealing-vault-hunter-skills-new-planet-kairos-and-more/)
- Equipment rarity and useful combinations can come apart. A common extended magazine may still be better for a specific gun than an expensive top-tier trait. The side-by-side stat table shows the full draft compared with the installed kit. [2K rarity guide](https://playwonderlands.2k.com/game-guide/gear-loot/rarity/)
- 2K describes melee equipment that augments the rest of combat. Bungie describes the tradeoffs between contextual and separate melee inputs. Fluxfall has its own permanent melee rack with family training. A tap always swings, holding is optional, and evading sets up a heavy attack. [2K melee guide](https://playwonderlands.2k.com/game-guide/about/melee/) and [Bungie combat input notes](https://www.bungie.net/7/en/News/article/50519)

## Invariants

- Authorization to install comes from the local profile, its gun ownership, the part bank and the current weapon budget. The range loan flag is transient and stays on a disposable copy. Older profiles gain the starter tools without overwriting their operators.
- Fire control owns trigger accounting. One hit from a delayed projectile uses its original weapon and trait snapshot. Swapping after firing does not transfer recovery to another gun. A shared cooldown limits recovery from pellets and high-rate fire.
- Higher part grades increase positive modifiers. Drawbacks and fitting costs stay fixed. Duplicates give crafting supplies and lower grades cannot downgrade gear. No sale, consumption of a collected part, item capacity or random reroll is required.
- The kit bag preserves references and current ownership. Its gear-only recalls leave spells, class and ability points alone. Full character presets and per-weapon designs remain separate.
- A melee contact is evaluated where the camera is at the animation contact frame. Reach, angle, a collision trace and the target count all apply. Damage stays on the normal boss and loot paths. Reordering an enemy array during a successful hit cannot redirect a second hit.

## How to check

Run the relevant cases in Verify.ps1. The spot checks include memory serialization of the whole bank and malformed builds, controller and mouse replay, visibility through complete swings, first-person fittings on all weapon frames, branch and upgrade inputs, live status combinations, and range entry and exit. Use a private user directory with UnrealEditor-Cmd. Real progress is never a test fixture.
