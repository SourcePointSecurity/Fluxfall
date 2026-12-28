# Reserve test guide

Run these from the root of an extracted Fluxfall source build. The first command checks individual rules. The second includes the full economy replay. Python 3.10+ and a C++20 toolchain are sufficient. On Windows, run in an x64 developer prompt or install Visual Studio 2022 Build Tools with desktop C++ support. The Windows run uses MSVC. Other platforms use the local C++ compiler.

~~~powershell
python -B Rounds/ReserveTests/Check.py .
python -B Rounds/ReserveTests/Check.py . --full
~~~

Append `--report "C:\Temp\ReserveReport"` to keep the small CSV summaries, the test log and normalized input hashes. Temporary files include an executable, extracted source functions and a roughly 80 MB CSV. The script removes them when finished. It reads the project's C++ files. It does not start Unreal, load a journey, need game binaries or touch save slots.

For verification in Unreal, the development automation tests are **Flux.Expedition.Reserve.Choices** and **Flux.Expedition.Reserve.Credit**. The second checks a transient memory save and reload. The isolated controller trial takes **-FluxTrial -FluxReserve -RenderOffscreen -NoGamepad -FluxShots**. It uses a test journey, steps between fabricated checkpoints and calls the game's damage function to finish the warden. Expect **Reserve complete PASS checks=20 views=6**. The six captures are Offer, Choice, Pin, Map, Award and Full.

## What the checks cover

- **Test.cpp** checks all 22,440 XP balances up to the last training threshold, 1,000 rotating offers, every possible position of an unpinned alternative, no-alternative inventories, cancel, pin cycling, malformed choices, caps and mode boundaries. The 480-item fixture tests the selector alone. Live Expedition eligibility is checked separately.
- **Extract.py** reads the current C++ catalog, pure headers and production functions including Kill, Advance, RollLoot, GunLevel, ArtBudget, SpellMK, TrekPay, the Vigil award and FStronghold::Finish. Source assertions stop the probe if a checked dependency changes.
- **Recovery.inl** drives the production Finish guard through 30,720 rejected calls. Cases include death, zero HP, uncleared rooms, pending or wrong rooms, inactive play, practice, the range and the other two journeys. It repeats 768 valid credits using pre-credit and paid copies of the native fixture. Actual save serialization is covered separately by the engine test.
- **Settlement.inl** exercises the current Warden rewards separately so the historical progression controls remain comparable. Across 504 cases it checks the boss payout, the post-kill death guard, the elite reward stamp on retry, and the final Reserve and crest balances after clearing the escorts. It uses the production RegularWarden, BossPact reward, Prizewind arming, Encore and crest rules. The matrix includes 252 Prizewind milestones, all three tools, initial and completed crest rows, and 504 scored-route exclusions. Only the standard reward exclusions are measured in the scored copy. Economy.cpp tests the separate Vigil award.
- **Economy.cpp** supplies minimal container and random stream adapters, the event order and hypothetical loadout rules. Renderer, actor, Vault display and unrelated repair calls are substitutes. This is a reward model. It does not measure player skill, wall time, retention, difficulty or whole-game save safety.
- **Report.py** checks the 50 original columns from 230,400 control keeps against a pre-Reserve trace digest. It separately compares progression and award columns unaffected by reserve training against their controls for each of 115,200 opted-in route keeps. The three treatment paths must also satisfy the XP arithmetic at every clear. Changing the game's balance can intentionally invalidate this historical comparison. Inspect the affected rule and recompute a justified baseline before updating the reference.

## Assumptions

The historical CSV paths isolate Reserve and leave out BossPact bonuses, Prizewind and crest settlement. The separate settlement checks begin with a full eligible inventory and a signed Reserve contract. They simulate hit, travel, clear and death events in memory, including a retry with the same performance. The fixture substitutes simple activity flags, text and sound adapters for Unreal scene state.

Each of 64 seeds (757 plus 104,729 times its index) runs nine paths through sector 2,400. There are 600 keeps per path, 345,600 across all simulations. The fixture starts with the Kestrel AR and P9 Courier. Three dungeon signatures stay gated in this main-route simulation, leaving 477 general weapons in 57 families. The last general model variant unlocks at operator level 974.

Four sectors form a keep. Each district uses the opening schedule where applicable and the normal district boss. Scored captains replace a normal spawn. Fast wardens account for the boss and three supports. Long wardens use all available supports up to 16 total kills, including the boss. The two support-count assumptions test different pacing and level trajectories. Two casts from each of two schools per sector stand in for spell use. The Kestrel earns all direct kill XP throughout. Optional district events, hunts, side destinations, chests, bounties, orders, retries and unmodeled build bonuses are excluded. The recovery cases run separately. Timers and physical hit registration are outside the model.

| Path | Contract and policy |
|---|---|
| Discovery | Three seals, fast warden. Sign standard Discovery every keep. |
| Long | Zero seals, long warden. Sign standard Discovery. |
| Mastery | Three seals. Train the starting rifle. |
| Vigil | Mastery plus perfect Watch, then perfect Overcurrent. Use the highest unlocked Tempest and focus the rifle. |
| Portfolio | Same scoring and Tempest, train the first owned alternate below MK 40, no duplicate focus. |
| Forge | As Vigil. From MK 12 spend each available 240 Alloy on 1,200 training XP for the rifle until signature tier 16. This is a spending bound. |
| Rotate | As Discovery. When available, choose the first Reserve suggestion. No pins. |
| Pinned | As Rotate, with the P9 pinned. Take the first choice after the P9 graduates. |
| Unsealed | As Long. Choose the first Reserve suggestion. |

## Reference results

Values are medians across the 64 synthetic profiles. MK 7 earns five points on the weapon training board. MK 20 unlocks an eighth point, enough for a legal finish. At MK 45 all ten points are available. They are distinct from the older fifteen weapon arts, complete at MK 40. No points are spent by Reserve.

| Path | Guns owned at sector 300 | At least MK 7 | At least MK 20 | Rifle MK | Alloy |
|---|---:|---:|---:|---:|---:|
| Discovery | 469 | 2 | 1 | 178 | 34,172 |
| Rotate | 469 | 64 | 1 | 178 | 34,172 |
| Pinned | 469 | 39 | 2 | 178 | 34,172 |
| Long | 476 | 1 | 1 | 179 | 32,210 |
| Unsealed | 476 | 2 | 1 | 179 | 32,210 |

Across the opted-in paths there were **113,626 distinct Reserve grants**. In 496 cases an ordinary weapon became available and was still awarded alongside the extra XP. Ordinary Discovery exhausted the then-eligible pool at all simulated signings from sector 41 onward. New guns continued to enter the pool as the operator leveled. Median completion of the 477 general guns was sector 321 on the fast route.

The advantage is deliberately concentrated at low MK. The rotating route reached a median of eight MK 20+ guns by sector 2,400. Directing scored Mastery awards to the next underdeveloped gun reached 37. Existing mastery challenges keep value over long runs. Across both Discovery and Rotate, the starter rifle still reached the same MK 521 and signature tier 15 at sector 2,400.

Results.csv gives checkpoint medians. Offers.csv reports percentages per eligible four-sector interval. The empty column indicates no eligible missing gun at signing. Fresh means a new gun at settlement. Upgrade counts base or scored quality and trait improvements. Weapon XP, reserve training and level-only changes do not count as trait upgrades. Zero in an event-sector column indicates the threshold has yet to be reached.
