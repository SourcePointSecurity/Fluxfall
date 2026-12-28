# Trip finder checks

From the project root, run the following command with Python 3.10+ and a C++20 compiler. The Windows version uses a Visual Studio 2022 x64 developer prompt or the standard Desktop C++ Build Tools installation.

~~~powershell
python -B Rounds/TrailheadTests/Check.py .
~~~

An optional --report argument accepts a folder for Trailhead.txt. The test compiles the project headers into a temporary executable, runs it and removes temporary files. It needs neither Unreal nor saved journeys.

## What the runs mean

- **102,400 eligibility scenarios** combine 25 unsigned junctions from sectors 1 to 97 with 4,096 synthetic combinations of clear counts, option availability and saved state for each. The test confirms that open rows appear exactly once and locked options stay hidden. It also checks reward priority and stamp status.
- **15,552 rank-nine comparisons** fix an unsigned sector 37 with all three Summits, no parked trips and no unpaid parcels. The test enumerates 216 possible combinations of solo Summit progress, a complete 24-round Confluence cycle with seed 757, and each of the three first stamps. The preexisting Atlas suggestion happens to lead to a finishing stamp in 3,440 cases. The finder shows both remaining activities in its initial seven rows in all 15,552. This measures visibility in a model. It does not estimate what any player will choose or enjoy.
- Additional checks cover every possible scored keep objective mask, attainable next score thresholds, wrapping, mixed button presses, held triggers, recentering and invalid stick samples.

A passing run prints **Trip finder PASS 5378006 checks.** The development automation test **Flux.Expedition.TripFinder.Index** covers missing arrays, stale tickets, first-sector restrictions, overlapping milestones and read-only preview behavior with a transient profile.

For a development build use **-FluxTrial -FluxTrailhead -RenderOffscreen -NoGamepad -FluxShots**. The trial uses the synthetic profile selector, visits all 13 destination rows, opens and cancels each desk and checks for changes to the unsigned contract, weapon and ticket. A preparation step constructs real checkpoint records and settles one Lighthouse voyage in memory. The expected marker is **Trailhead complete PASS checks=40 views=7**. Captures are TrailheadAtlas, First, Ready, Saved, Polaris, Aurora and Watch with the same Trailhead prefix. The view count also tracks checkpoints without -FluxShots.
