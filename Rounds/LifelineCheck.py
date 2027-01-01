"""Compile the actual portable Lifeline rules in a temporary directory.

No Unreal build, game process, test profile or external package is needed.
Use --log to validate the separate -FluxLifeline replay receipt as well.
"""
from __future__ import annotations

import argparse
import math
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Source" / "Flux"

PROBE = r"""
#include "LifelineAudit.h"
#include <cstdio>
int main()
{
    LifelineOps::Audit::FChecks tally;
    const bool passed=LifelineOps::Audit::Verify(tally);
    std::printf("Lifeline rules %s checks=%d plans=%d pairs=%d bosses=%d wins=%d timeouts=%d stages=%d shores=%d enemies=%d reason=%s\n",
        passed?"PASS":"FAIL",tally.Checks,tally.Plans,tally.Pairs,tally.Bosses,tally.Wins,
        tally.Timeouts,tally.Sorties,tally.Shore,tally.Types,tally.Reason);
    return passed?0:1;
}
"""


def latest(paths):
    items = list(paths)
    if not items:
        raise SystemExit("No Windows C++ toolchain. Run in a developer prompt or set CXX.")
    return max(items, key=lambda child: tuple(int(n) for n in re.findall(r"\d+", child.name)))


def compile_probe(folder: Path, src: Path, out: Path):
    env = dict(os.environ)
    compiler = env.get("CXX") or shutil.which("c++") or shutil.which("clang++")
    if compiler and Path(compiler).name.lower() not in {"cl", "cl.exe"}:
        command = [compiler, "-std=c++17", "-O2", "-Wall", "-Wextra", "-pedantic",
                   "-I", str(SOURCE), str(src), "-o", str(out)]
    else:
        cl = compiler or shutil.which("cl")
        if not cl or not env.get("INCLUDE"):
            roots = [Path(os.environ[k]) for k in ("ProgramFiles(x86)", "ProgramFiles") if k in os.environ]
            engine = latest(d for root in roots
                            for d in root.glob("Microsoft Visual Studio/*/*/VC/Tools/MSVC/*")
                            if (d / "bin/Hostx64/x64/cl.exe").is_file())
            sdk = latest(d for root in roots for d in root.glob("Windows Kits/10/Lib/*")
                         if (d / "um/x64/kernel32.lib").is_file())
            bins = engine / "bin/Hostx64/x64"
            cl = str(bins / "cl.exe")
            include = sdk.parents[1] / "Include" / sdk.name
            env["PATH"] = str(bins) + os.pathsep + env["PATH"]
            env["INCLUDE"] = os.pathsep.join(map(str, [engine / "include", include / "ucrt",
                                                       include / "um", include / "shared"]))
            env["LIB"] = os.pathsep.join(map(str, [engine / "lib/x64", sdk / "um/x64", sdk / "ucrt/x64"]))
        command = [cl, "/nologo", "/std:c++17", "/EHsc", "/O2", "/W4", "/WX", "/I" + str(SOURCE),
                   "/Fo" + str(folder / "lifeline.obj"), "/Fe" + str(out), str(src)]
    subprocess.run(command, check=True, cwd=folder, env=env)


def check_replay(log: Path, required: str | None = None, armor: str | None = None, tactics: bool = False, convoy: bool = False, roles=None, pressure=False, tracking=False, controls=False, training=False, assists=False):
    data = log.read_bytes()
    body = data.decode("utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8", errors="replace")
    failures = ("LifelineTrial complete FAIL", "Fatal error:", "Assertion failed:", "Ensure condition failed:")
    if any(word in body for word in failures):
        raise SystemExit("Lifeline replay contains an error.")
    match = re.search(r"LifelineTrial complete PASS t=[0-9.]+ checks=(\d+) shots=(\d+) "
                      r"squadFire=(\d+) hits=(\d+) freight=(\d+) losses=(\d+)", body)
    if not match:
        raise SystemExit("Missing Lifeline replay receipt.")
    checks, photos, shots, hits, cargo, losses = map(int, match.groups())
    if checks < 77 or shots < 3 or hits < 1 or cargo < 7 or losses != 1:
        raise SystemExit(f"Incomplete replay evidence: {match[0]}")
    if body.count("LifelineTrial OK Xbox ") < 11 or body.count("LifelineTrial OK living regular body") < 20:
        raise SystemExit("Incomplete Xbox and patrol evidence")
    if "LifelineTrial OK all 38 non-boss dispatches" not in body or body.count("LifelineTrial OK ordinary body and pose") != 18:
        raise SystemExit("Incomplete ordinary dispatch and pose evidence")
    if "Lifeline guest " in body and " kept regular " in body:
        raise SystemExit("A specialist fell back to an ordinary body")
    for result in ["turn keeps overwatch station", "simultaneous lift triage", "both evacuees recovered once"]:
        if "LifelineTrial OK " + result not in body:
            raise SystemExit("Missing extraction evidence for " + result)
    if assists:
        stages = ["Xbox paired kit preview", "team guard cannot claim personal triage",
                  "ordered medic sees fallen breacher",
                  "paired field kit stabilizes once without auto revive",
                  "medic finishes paired rescue at contact", "Xbox paired lance preview",
                  "paired support retains live commander", "Warden in scout and player sight",
                  "team focus cannot claim personal guidance",
                  "scout and breacher ready at linked commander", "aid overrides paired disruption",
                  "three paid pulses bound to scout focus", "moving strike follows the original actor",
                  "first impact disrupts linked Warden", "later impacts stay fixed without another disruption",
                  "cooldown cannot start another guided strike"]
        evidence = ["LifelineTrial OK " + event for event in stages]
        evidence.append("LifelineTrial paired PASS wave=120 calls=2 spent=3 stabilize=1 pulses=3 disrupt=1")
        places = [body.find(event) for event in evidence]
        if (places != sorted(places) or any(body.count(event)!=1 for event in evidence) or
                any(toggle in body for toggle in ("-ClassicLifelineOrders", "-ClassicLifelinePressure",
                                                  "-ClassicLifelineAssists"))):
            raise SystemExit("Missing or out-of-order paired support rehearsal")
        print("Lifeline paired support PASS Xbox / paid kit / triage / tracked lances / disruption")
    if training:
        events = ["class progress and unspent points", "class credit resets per sortie",
                  "timeout keeps earned class XP"]
        if any(body.count("LifelineTrial OK " + event) != 1 for event in events):
            raise SystemExit("Missing extraction, fresh sortie or timeout class credit")
        rows = re.findall(r"FluxLifeline training xp=(\d+) rank=(\d+) skill=(\d+) echo=(\d+)\b", body)
        if len(rows) != 1:
            raise SystemExit("Missing unique class XP and unspent points")
        xp, rank, skill, echo = map(int, rows[0])
        if not (xp > 0 and 1 <= rank <= 30 and 0 <= skill <= 20 and 0 <= echo <= 10):
            raise SystemExit("Out-of-range class progress")
        print(f"Lifeline training PASS xp={xp} rank={rank} skill={skill} echo={echo}")
    if controls:
        actions = ["plain View opens settings", "plain View closes settings",
                   "sky lances selected before synthetic disconnect", "disconnected View cancels without payment",
                   "neutral controller can immediately reopen radio", "suspended handoff discards the armed radio",
                   "fresh radio after neutral cancels without payment",
                   "Xbox tap first frame advances combat", "Xbox LT + View tap pings",
                   "Xbox D-pad rotates wheel", "Xbox B cancels without spending",
                   "Xbox right stick and A commit lances once", "Xbox release commits field kit once"]
        if "-ClassicLifelineOrders" not in body:
            actions[7:7] = ["early number selects radio before spell", "keyboard hold posts without casting",
                            "Xbox RB on View release stays with radio"]
            actions.extend(["Xbox early role input owns D-pad and trigger",
                            "Xbox RB opens medic while holding View", "Xbox second recipient and stick",
                            "Xbox held RB resumes without a cast nova swing or shot",
                            "Xbox release guards with breacher alone"])
        actions.append("Xbox RB opens campaign")
        positions = [body.find("LifelineTrial OK " + action) for action in actions]
        if min(positions) < 0 or positions != sorted(positions) or any(
                body.count("LifelineTrial OK " + action) != 1 for action in actions):
            raise SystemExit("Missing or unordered View, combat, radio or campaign evidence")
        print("Lifeline controls PASS settings / quick tap / hold / cancel / spend / RB / chart")
    if tracking:
        items = ["fallen squad bearing and safe slots", "revival clears map warning",
                 "settlement closes all squad markers"]
        if "-ClassicLifelineOrders" not in body:
            items.append("only the addressed role has a marker")
        if any(body.count("LifelineTrial OK " + event) != 1 for event in items):
            raise SystemExit("Missing squad tracking evidence")
        print("Lifeline bearings PASS positions / aid / assignment / receipt")
    if pressure:
        markers = re.findall(r"LifelineTrial pressure PASS guards=([1-4]) critical=1 cut=1 repelled=1 crossed=1", body)
        tests = ["live Warden links", "critical penetration through active guards", "live shielded impact",
                 "same-frame mark opens shield", "boarding gives an approach warning",
                 "warning does not advance the attacker", "mark stops charge without an automatic kill",
                 "unopposed charge crosses the lift"]
        if ("-ClassicLifelinePressure" in body or len(markers) != 1 or "LifelineTrial tour PASS" not in body or
            any(body.count("LifelineTrial OK " + event) != 1 for event in tests)):
            raise SystemExit("Missing live link or boarding counter evidence")
        print("Lifeline pressure PASS guards=" + markers[0], "critical / link cut / warning / interrupt / crossing")
    if roles:
        old = "-ClassicLifelineOrders" in body
        note = "LifelineTrial roles PASS recipients=3 post=1 guard=1 focus=1 trigger=0 support=2"
        if old != (roles == "classic") or body.count(note) != int(not old):
            raise SystemExit("Missing or mixed role order evidence")
        if not old:
            events = ["Xbox early role input owns D-pad and trigger", "Xbox A posts only the medic",
                      "Xbox second recipient and stick", "Xbox D-pad overrides held stick until neutral",
                      "Xbox release guards with breacher alone", "Xbox Up wraps to scout",
                      "Xbox scout focus preserves separate personal orders", "only the defeated focus is released",
                      "individual expiry returns to squad order"]
            if any(body.count("LifelineTrial OK " + event) != 1 for event in events) or (
                    body.count("LifelineTrial OK new team order reunites squad") != 3):
                raise SystemExit("Incomplete individual squad commands")
        print("Lifeline radio PASS", roles)
    if tactics:
        events = ["fresh Lifeline partner enrolled", "visible permanent partner beside three allies",
                  "operator recovered", "roaming cover clears recovered sightline",
                  "explicit hold overrides roaming cover", "both evacuees recovered once"]
        positions = [body.find("LifelineTrial OK " + event) for event in events]
        if min(positions) < 0 or positions != sorted(positions):
            raise SystemExit("Missing or out-of-order operator, partner and post-revive checks")
        print("Lifeline tactics PASS partner / operator recovery / sightline / player order / simultaneous aid")
    tour = re.search(r"LifelineTrial tour PASS stages=(15|120) fronts=12 shores=3 regular=18 guests=20 life=3", body)
    if required and (not tour or int(tour[1]) != (120 if required == 'sweep' else 15)):
        raise SystemExit("Missing required tour or full sweep receipt")
    if convoy:
        events = ["distinct depot selection", "Xbox map opens on direct route", "Xbox X selects guarded depot",
                  "Xbox B keeps depot selection", "tender holds the intercept", "committed rescue cannot switch",
                  "rescue and resupply", "warden unlocks lift", "contested lift paused", "bank and progress"]
        times = [body.find("LifelineTrial OK " + event) for event in events]
        if cargo < 8 or min(times) < 0 or times != sorted(times):
            raise SystemExit("Missing direct, depot, guard, rescue or lift evidence")
        if tour:
            stages = [int(v) for v in re.findall(r"LifelineTrial stage=(\d+) district=", body)]
            if body.count("LifelineTrial OK reachable direct and depot routes") != sum(map(depth_stops, stages)):
                raise SystemExit("Missing connected choice of camps")
            for event in ("threat cannot trigger winch", "blocked path winch preserves rescue",
                          "tender follows a live path", "six rescues and three depot rewards"):
                if "LifelineTrial OK " + event not in body:
                    raise SystemExit("Missing late rescue evidence for " + event)
            if "LifelineTrial convoy stops=6 rescued=6 depots=3 variants=7" not in body:
                raise SystemExit("Missing six-stop rescue receipt")
        print("Lifeline convoy PASS route / Xbox depot / escort / lift")
    if tour:
        seen = [tuple(map(int, row)) for row in re.findall(
            r"LifelineTrial stage=(\d+) district=(\d+) coast=(\d+) local=(\d+) guest=(\d+) risk=(\d+)", body)]
        size = int(tour[1])
        if len(seen) != size + 1 or seen[-1] != seen[-2] or seen[-1][0] != 120:
            raise SystemExit("Failed final checkpoint replay")
        visits = seen[:-1]
        if len({v[1] for v in visits}) != size or len({v[0] for v in visits}) != size:
            raise SystemExit("The campaign repeated a district or stage")
        if size == 120 and [v[0] for v in visits] != list(range(1, 121)):
            raise SystemExit("The full sweep skipped a stage")
        if [v[0] for v in visits if v[5] == 3] != list(range(10, 121, 10)):
            raise SystemExit("Chapter finale risk is inconsistent")
        if [sum(v[2] == k for v in visits) for k in (1, 2, 3)] != [10 if size == 120 else 1] * 3:
            raise SystemExit("Unexpected coastal distribution")
        if size == 120 and len({v[4] for v in visits}) != 20:
            raise SystemExit("A guest was missing from the scheduled patrols")
        print(tour[0])
    if armor:
        rows = re.findall(
            r"LifelineTrial budget wave=(\d+) baseline=(\d+) parts=(\d+) shadows=(\d+) batched=(\d+) "
            r"sections=(\d+) faces=(\d+) lamps=(\d+) poses=(\d+) skipped=(\d+) poseMS=([\d.]+) fire=(\d+)", body)
        if [int(row[0]) for row in rows] != ([1, 120] if tour else [1]):
            raise SystemExit("Missing or duplicate squad performance sample")
        for row in rows:
            wave, classic, parts, shadows, joints, sections, faces, lamps, poses, skipped = map(int, row[:10])
            valid = (parts == shadows == 57 and poses > 0 and int(row[11]) > 0 and faces > 70000)
            if armor == 'classic':
                valid &= classic == 1 and not joints and sections > 410
            else:
                valid &= classic == 0 and joints == 51 and sections <= 145 and lamps > 0
            if not valid:
                raise SystemExit(f"Unexpected {armor} squad geometry or activity at stage {wave}")
            print(f"Squad wave={wave} parts={parts} sections={sections} faces={faces} poses={poses} "
                  f"skipped={skipped} poseMS={row[10]} shots={row[11]}")
    print(match[0])


def depth_stops(wave):
    return min(6, 1 + sum(wave >= n for n in (2, 5, 10, 20, 40)) + (wave % 10 == 0))


def depth_risk(wave):
    return 3 if wave % 10 == 0 else 2 if wave % 10 == 5 else 0


def depth_pressure(wave):
    return sum(wave >= n for n in (2, 5, 10, 18, 31))


def depth_profile(wave, lean):
    steps = range(1, wave)
    bank = sum(4 + depth_risk(k) + depth_pressure(k) // 2 + int(not lean) for k in steps)
    kills = sum(48 + 13 * (depth_stops(k) - 1) for k in steps) // (2 if lean else 1)
    mastery = (20 * kills + 35 * bank) // (10 if lean else 3)
    rank = 1 + int((math.sqrt(49 + .4 * mastery) - 7) / 2 + .00000001)
    level, xp = 1, kills * 20
    while True:
        fee = 280 + 40 * min(10, level - 1)
        fee += 20 * (max(0, min(12, (level - 11) // 4)) + max(0, min(8, (level - 59) // 50)))
        if xp < fee:
            break
        xp -= fee
        level += 1
    return bank, rank, level, xp


def check_depth(log, verbose=True):
    raw = log.read_bytes()
    body = raw.decode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig", errors="replace")
    def need(ok, message):
        if not ok:
            raise ValueError(f"{log.name} invalid depth run, {message}")

    need("Log file closed" in body and not any(e in body for e in
         ("LifelineDepth complete FAIL", "Fatal error:", "Assertion failed:", "Ensure condition failed:")), "shutdown")
    launch = re.findall(r"LogInit: Command Line: ([^\r\n]+)", body)
    need(len(launch) == 1, "launch")
    flags = launch[0].split()
    for flag in ("-NoGamepad", "-FluxTrial", "-FluxLifeline", "-RenderOffscreen", "-UseFixedTimeStep"):
        need(flag in flags, flag)
    def argument(name, default=None):
        matches = [int(val.split("=", 1)[1]) for val in flags if val.startswith(name + "=")]
        if not matches and default is not None:
            return default
        need(len(matches) == 1, name)
        return matches[0]

    wave = argument("-FluxLifelineDepth")
    lean, drift = int("-FluxLifelineLean" in flags), int("-FluxLifelineDrift" in flags)
    learner = int("-FluxLifelineLearner" in flags)
    coached = "-FluxLifelineCoachLances" in flags
    need(not (learner and drift), "conflicting controls")
    need(not coached or learner, "the lance lesson is only for the learner")
    need(1 <= wave <= 240, "wave")
    def records(pattern):
        return [dict(re.findall(r"(\w+)=([^\s]+)", row)) for row in
                re.findall("LifelineDepth " + pattern + r" ([^\r\n]+)", body)]
    setups, finals, splits = records("begin"), records("complete PASS"), records("split")
    need(len(setups) == len(finals) == 1 and splits, "single bounded attempt")
    start, end = setups[0], finals[0]
    for info in (start, end):
        need((int(info["wave"]), int(info["lean"]), int(info["drift"])) == (wave, lean, drift), "condition")
    need(int(start["seed"]) == argument("-FluxLifelineDepthSeed", 757), "campaign seed")
    need(tuple(int(start[k]) for k in ("freight", "mk", "level", "xp")) == depth_profile(wave, lean), "progression")
    jobs = tuple(map(int, start["jobs"].split(",")))
    stops = depth_stops(wave)
    budget = 245 - 10 * depth_pressure(wave) + 18 * (1 in jobs) + 14 * (wave % 10 == 0) + 55 + 96 * stops
    hold = 14 + 1.5 * depth_pressure(wave) + (wave % 10 == 0)
    need(len(jobs) == len(set(jobs)) == 2 and set(jobs) <= {0, 1, 2, 3}, "two jobs")
    need(int(start["stops"]) == int(end["stops"]) == stops and float(start["budget"]) == budget and
         float(start["hold"]) == hold and int(end["writes"]) == 0, "contract and isolation")
    elapsed = float(end["elapsed"])
    need(0 < elapsed < 1175, "time limit")
    phase = position = 0
    stamp = -1.
    commits = set()
    for event in splits:
        current, step, now = int(event["phase"]), int(event["stop"]), float(event["t"])
        need(int(event["wave"]) == wave and phase <= current <= phase + 1 and
             stamp <= now <= elapsed and position <= step <= min(position + 1, stops), "split order")
        if int(event["committed"]):
            need(current == 2 and int(event["depot"]) == step % 2 and step < stops, "choice")
            commits.add(step)
        phase, position, stamp = current, step, now
    earned = int(end["freight"])
    rescued, depots = int(end["rescued"]), int(end["depots"])
    need(position <= rescued <= min(stops, position + 1) and depots == rescued // 2, "rescue count")
    spent = budget + 23 * sum(i % 2 for i in commits) - float(end["remaining"])
    need(-.05 <= spent <= elapsed + .5 and 0 <= float(end["contested"]) <= elapsed, "clock")
    need(0 <= float(end["low"]) <= 1 and 0 <= float(end["wounded"]) <= elapsed and
         0 <= float(end["down"]) <= elapsed and 0 <= float(end["meters"]) <= (elapsed + .1) * 4.26,
         "health and distance")
    result = end["result"]
    if result == "lift":
        need(phase == 3 and rescued == stops == len(commits) and float(end["hold"]) == hold, "delivery")
        need(0 <= float(end["fight"]) <= float(end["lift"]) <= float(end["aboard"]) < elapsed, "intercept")
        need(0 <= int(end["saved"]) <= 3 and int(end["kills"]) > 0 and int(end["rounds"]) > 0, "combat")
        base = 4 + depth_pressure(wave) // 2 + depth_risk(wave) + depots + int(end["saved"] == "3")
        need(earned in (base, base + 3), "banked freight")
    else:
        need(result in ("timeout", "wipe", "fall") and earned == 0, "loss forfeits freight")
    controls, gear = records("control"), records("retention")
    # Old controls had neither record. Any new run must include both.
    if learner or controls or gear:
        need(len(controls) == len(gear) == 1, "controller and retention records")
        pilot, loot = controls[0], gear[0]
        keys = ("wave", "learner", "frames", "thumb", "trigger", "turnWrites", "heal", "nova", "combos", "lances")
        c = {k: int(pilot[k]) for k in keys}
        need((c["wave"], c["learner"]) == (wave, learner) and c["frames"] > 0 and
             all(0 <= c[k] <= c["frames"] for k in keys[3:]), "control counters")
        if learner:
            need(c["thumb"] > 0 and c["turnWrites"] == c["combos"] == 0 and
                 c["lances"] <= int(coached), "learner input")
        if result == "lift":
            need(c["trigger"] > 0 and (learner or c["turnWrites"] > 0), "pilot fired")
        gained = int(result == "lift")
        need(int(loot["wave"]) == wave and loot["result"] == result and
             int(loot["bank"]) == int(start["freight"]) + earned and
             int(loot["next"]) == wave + gained and int(loot["losses"]) == 1 - gained, "bank and stage")
        need(int(loot["owned"]) >= int(loot["kept"]) >= 2 and
             (int(end["level"]), int(loot["xp"])) >= (int(loot["priorLevel"]), int(loot["priorXP"])) >=
             (int(start["level"]), int(start["xp"])) and
             int(loot["mk"]) >= int(loot["priorMk"]) >= int(start["mk"]) and
             min(int(loot[k]) for k in ("xp", "priorXP", "load")) >= 0, "gear or XP lost at settlement")
        cargo = int(loot["load"])
        need(cargo <= 7 + depots and int(loot["alloy"]) == 9 * earned + gained * 6 * depth_pressure(wave) and
             int(loot["mastery"]) == 35 * earned + gained * 15 * depth_pressure(wave), "reward ledger")
        if gained:
            need(cargo == earned - depth_risk(wave) - depth_pressure(wave) // 2 - int(end["saved"] == "3"),
                 "cargo components")
        elif result == "timeout":
            need(float(end["remaining"]) == 0, "timeout clock")
        if verbose:
            for label, row in (("controls", pilot), ("retention", loot)):
                print("Lifeline", label, " ".join(f"{k}={v}" for k, v in row.items()))
    approach, moments, deck = records("approach"), records("moment"), records("deck")
    posture, lesson = records("posture"), records("lesson")
    original_pose = "-ClassicLifelineStance" in flags
    if coached or lesson:
        need(len(lesson)==1 and posture and controls and deck, "radio lesson and gameplay receipts")
        q = lesson[0]
        seen, attempts, selected, calls, covers, impacts = (
            int(q[k]) for k in ("frames","attempts","selected","calls","covers","impacts"))
        exposure = float(q["seconds"])
        need(int(q["wave"])==wave and int(q["coached"])==int(coached) and
             0<=seen<=int(controls[0]["frames"]) and 0<=exposure<=min(4.56,float(end["contested"])+.05)
             and abs(exposure*argument("-FPS")-seen)<=1.5+.005*seen, "radio hint exposure")
        need(0<=covers<=calls<=attempts<=int(coached) and 0<=impacts<=3*calls and
             0<=selected<=int(controls[0]["frames"])*attempts and
             (not attempts or exposure>=.39) and (not calls or selected>0) and
             (not learner or calls==int(controls[0]["lances"])) and calls<=int(end["support"]),
             "radio hint, actual wheel selection, paid call and impacts")
        if verbose:
            print("Lifeline lesson", " ".join(f"{k}={v}" for k,v in q.items()))
    recover = "-FluxLifelineRescuePilot" in flags
    photographs = "-FluxLifelineDepthShots" in flags
    if approach or moments or deck or recover or photographs or posture or original_pose:
        need(len(approach)==1 and controls, "return route receipt")
        need(len(deck)==1 and int(deck[0]["wave"])==wave, "lift steering receipt")
        duration, aiming, overlap, duty, outside = (
            float(deck[0][key]) for key in ("seconds","aim","overlap","roleSeconds","outside"))
        changes, arrival = int(deck[0]["sides"]), float(end["aboard"])
        need(0 <= overlap <= aiming <= duration and
             (0 < duration <= elapsed-arrival+.1 if arrival>=0 else duration==0), "aim at lift")
        need(0 <= outside <= duty <= duration*3+.03 and 0 <= changes <= int(controls[0]["frames"]) and
             (duty>0 or not changes) and overlap<=duty, "allies at lift")
        if posture or original_pose:
            need(len(posture)==1 and int(posture[0]["wave"])==wave and
                 int(posture[0]["eased"])==int(not original_pose), "pose comparison receipt")
            original, posed, peeking = (float(posture[0][key]) for key in ("original","posed","peeking"))
            need(0<=original<=overlap and 0<=posed<=overlap and 0<=peeking<=duty and
                 (not original_pose or (original==posed and peeking==0)), "crew shot-line measurements")
            if verbose:
                print("Lifeline posture", " ".join(f"{k}={v}" for k,v in posture[0].items()))
        row = {k:int(v) for k,v in approach[0].items()}
        need((row["wave"],row["rescuePilot"])==(wave,int(recover)), "return policy")
        need(0<=row["frames"]<=int(controls[0]["frames"]) and (recover or not row["frames"]),
             "return pilot help frames")
        need(0<=row["rescues"]<=int(end["revives"]) and
             (float(end["lift"])>=0 or row["rescues"]==row["frames"]==0),
             "return aid accounting")
        for event,field in (("lift","departure"),("aboard","contact")):
            need((0<=row[field]<=3) if float(end[event])>=0 else row[field]==-1, "squad at "+field)
        need(bool(moments)==photographs and (not photographs or "-NullRHI" not in flags),
             "rendered mode")
        labels = ("Intercept","Return","Aid","Board","Pressure","Final","Debrief")
        mask = 0
        last = -1.
        for moment in moments:
            i = int(moment["id"])
            when = float(moment["t"])
            need(1<=i<=7 and int(moment["wave"])==wave and max(0,last)<=when<=elapsed+.01,
                 "capture time")
            need(moment["name"]==f"LifelineDepth-{i:02d}-{labels[i-1]}.png" and not (mask & 1<<(i-1)),
                 "capture filename and uniqueness")
            last=when
            mask |= 1<<(i-1)
        need(row["shots"]==mask and (not photographs or
             (moments[-1]["id"]=="7" and abs(last-elapsed)<.01)), "capture inventory and debrief")
        if verbose:
            print("Lifeline deck", " ".join(f"{k}={v}" for k,v in deck[0].items()))
            print("Lifeline approach", " ".join(f"{k}={v}" for k,v in row.items()))
    circuit = records("circuit")
    if circuit or controls or wave > 120:
        need(len(circuit) == 1 and controls, "circuit record")
        detail = circuit[0]
        round_no, page = divmod(wave - 1, 120)
        reserve = 1 + int(int(start["freight"]) >= 35) + int(wave > 120)
        need(tuple(int(detail[k]) for k in ("wave", "tour", "page", "upgrades", "reserve")) ==
             (wave, round_no + 1, page + 1, min((wave - 1) // 10, 12), reserve), "veteran upgrades")
        need(0 <= int(detail["left"]) <= reserve, "operator rescue budget")
        roles, kills, aid = [tuple(map(int, detail[k].split(","))) for k in ("roles", "kills", "aided")]
        need(len(roles) == len(kills) == len(aid) == 3 and set(roles) <= {0, 1, 2} and min(kills + aid) >= 0,
             "three squad roles")
        need(sum(kills) == int(end["squadKills"]) and sum(aid) <= int(end["revives"]) and
             0 <= int(end["saved"]) <= roles.count(2), "squad casualties and contributions")
        stage = "unseen" if float(end["fight"]) < 0 else "defeated" if float(end["lift"]) >= 0 else "engaged"
        left = float(detail["remaining"])
        need(detail["warden"] == stage and math.isfinite(left) and left >= 0 and
             (stage == "engaged" or left == 0) and (result != "lift" or stage == "defeated"), "Warden outcome")
        if verbose:
            print("Lifeline circuit", " ".join(f"{k}={v}" for k, v in detail.items()))
    pressure = records("pressure")
    if pressure or controls or "-ClassicLifelinePressure" in flags:
        need(len(pressure) == 1, "pressure receipt")
        balance = pressure[0]
        grade = 0 if "-ClassicLifelinePressure" in flags else sum(wave >= n for n in (3, 6, 10, 25, 60))
        need(all(math.isfinite(float(value)) and float(value) >= 0 for value in balance.values()), "pressure values")
        count = {key: int(balance[key]) for key in (
            "wave", "grade", "groups", "flanks", "rush", "interrupted", "crossed", "guards", "cuts",
            "hits", "shots", "medic", "breach", "scout", "heals", "stuns", "marks")}
        need(count["wave"] == wave and count["grade"] == grade and
             count["shots"] == sum(count[key] for key in ("medic", "breach", "scout")), "grade and squad totals")
        need(count["interrupted"] + count["crossed"] <= count["rush"] and
             count["guards"] <= (0 if grade == 0 or wave < 5 else 1 if wave < 10 else 4),
             "intercept and boarding state")
        if grade == 0:
            need(not any(float(balance[k]) for k in ("flanks", "rush", "guards", "blockedDamage", "targeted", "links")),
                 "classic pressure contamination")
        if result == "lift":
            boss = float(end["lift"]) - float(end["fight"])
            need(count["groups"] > 0 and count["shots"] > 0 and float(balance["wardMax"]) > 0 and
                 .01 < float(balance["links"]) + float(balance["open"]) <= boss+.15, "measured Warden fight")
        if verbose:
            print("Lifeline pressure", " ".join(f"{k}={v}" for k, v in balance.items()))
    keys = ("wave", "lean", "drift", "result", "elapsed", "rescued", "depots", "meters", "recoveries",
            "stall", "low", "wounded", "down", "revives", "kills", "contested", "level", "freight")
    if verbose:
        print("Lifeline depth receipt PASS", " ".join(f"{key}={end[key]}" for key in keys))
    return start, end, splits


def depth_set(path, baseline, returning=False, variant=None):
    outputs = {}
    for log in sorted(path.glob("Stage*.log")) if path.is_dir() else [path]:
        setup, result, _ = check_depth(log, verbose=False)
        wave = int(setup["wave"])
        if wave in outputs:
            raise ValueError(f"Duplicate stage {wave} in {path}")
        raw = log.read_bytes()
        text = raw.decode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig")
        launch = re.search(r"LogInit: Command Line: ([^\r\n]+)", text)[1]
        classic = "-ClassicLifelinePressure" in launch.split()
        # Historical control logs predate the guard telemetry and switch.
        measured = "LifelineDepth pressure " in text
        change = None
        extras = {}
        if variant:
            change = {"lances":"-FluxLifelineCoachLances", "stances":"-ClassicLifelineStance"}[variant]
            expected = baseline if variant=="stances" else not baseline
            if classic or not measured or expected!=(change in launch.split()):
                raise ValueError(f"Incorrect side of {variant} comparison in {log}")
            if variant=="lances" and "-FluxLifelineLearner" not in launch.split():
                raise ValueError(f"Expected a learner in {log}")
            for section in ("lesson","posture","deck"):
                row=re.findall("LifelineDepth "+section+r" ([^\r\n]+)", text)
                if len(row)!=1:
                    raise ValueError(f"Missing {section} measurements in {log}")
                extras[section]=dict(re.findall(r"(\w+)=([^\s]+)",row[0]))
        elif returning:
            change = "-FluxLifelineRescuePilot"
            if classic or not measured or baseline==("-FluxLifelineRescuePilot" in launch.split()):
                raise ValueError(f"Expected a {'direct' if baseline else 'rescue'} return pilot in {log}")
        elif (baseline and measured and not classic) or (not baseline and (classic or not measured)):
            raise ValueError(f"Expected a {'classic control' if baseline else 'live pressure'} in {log}")
        switches = tuple(sorted(item.casefold() for item in launch.split()
                          if item.startswith("-") and item!=change
                          and not item.casefold().startswith(
                              ("-abslog=", "-userdir=", "-classiclifelinepressure"))))
        if not any(s.startswith("-fps=") for s in switches):
            raise ValueError(f"Missing fixed pilot rate in {log}")
        header = re.search(r"LifelineDepth begin ([^\r\n]+)", text)[1]
        outputs[wave] = switches, header, result, extras
    if not outputs:
        raise ValueError(f"No depth receipts in {path}")
    return outputs


def compare_depth(before, after, returning=False, variant=None):
    classic, live = (depth_set(p,side,returning,variant) for p,side in ((before,True),(after,False)))
    if classic.keys() != live.keys():
        raise ValueError("Choose the same set of stages or pass two individual logs")
    for wave in sorted(classic):
        if classic[wave][:2] != live[wave][:2]:
            raise ValueError(f"Stage {wave} uses a different contract, loadout or launch")
    if variant:
        if variant=="lances":
            print("Learner / taught learner. A blank opportunity is different from a missed call.")
            print("Stage   outcomes     contest s        tip s       attempt  wheel frames   calls   ring   impacts")
        else:
            print("Original / eased crew poses. The height estimate excludes treatment and explicit holds.")
            print("Stage   outcomes     aim s         in line s    old pose s    shown pose s    peek s    ally kills")
        def view(report):
            _,_,end,data=report
            l,p,d = (data[name] for name in ("lesson","posture","deck"))
            if variant=="lances":
                return (end["result"],end["contested"],l["seconds"],l["attempts"],l["selected"],
                        l["calls"],l["covers"],l["impacts"])
            return (end["result"],d["aim"],d["overlap"],p["original"],p["posed"],p["peeking"],end["squadKills"])
        widths = (13,17,12,9,15,8,7,9) if variant=="lances" else (13,14,13,14,16,10,11)
        pairs=[]
        for wave in sorted(live):
            a,b=view(classic[wave]),view(live[wave])
            print(str(wave).rjust(5)+"   "+"".join(f"{n}/{m}".ljust(k) for n,m,k in zip(a,b,widths)).rstrip())
            pairs.append((wave,a,b))
        return pairs
    if returning:
        print("Return route, default / rescue pilot")
        print("Stage   outcome      seconds     near   revives  contested s    time to dock s")
        pairs=[]
        for wave in sorted(live):
            a,b = classic[wave][2],live[wave][2]
            def values(item):
                l,t = float(item["lift"]),float(item["aboard"])
                return item["result"],item["elapsed"],item["saved"],item["revives"],item["contested"],(
                    f'{t-l:.1f}' if t>=l>=0 else "-")
            cells = [f"{n}/{m}".ljust(k) for n,m,k in zip(values(a),values(b),(13,14,7,9,15,12))]
            print(str(wave).rjust(5)+"   "+"".join(cells).rstrip())
            pairs.append((wave,a,b))
        return pairs
    print("Lifeline depth comparison, each pair reads control then live")
    print("Stage   outcome       seconds       boss s      low HP       kills       ally kills    peak     contested s    revives")
    summary = []
    for wave in sorted(classic):
        a, b = classic[wave][2], live[wave][2]
        def row(record):
            boss = float(record["lift"]) - float(record["fight"])
            return (record["result"], f'{float(record["elapsed"]):.1f}',
                    f'{boss:.1f}' if float(record["lift"]) >= 0 and float(record["fight"]) >= 0 else "-",
                    f'{float(record["low"]):.0%}', record["kills"], record["squadKills"], record["peak"],
                    record["contested"], record["revives"])
        widths = (13, 13, 11, 12, 12, 14, 9, 15, 9)
        cells = [f"{x}/{y}".ljust(width) for width, x, y in zip(widths, row(a), row(b))]
        print(str(wave).rjust(5) + "   " + "".join(cells).rstrip())
        summary.append((wave, a, b))
    return summary


def check_lance(log: Path):
    raw = log.read_bytes()
    body = raw.decode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8", errors="replace")
    for failure in ("LifelineTrial complete FAIL", "Fatal error:", "Assertion failed:", "Ensure condition failed:"):
        if failure in body:
            raise ValueError("Lance drill contains " + failure)
    commands = re.findall(r"command line:[^\r\n]+", body, re.I)
    flags = {"-FluxLanceShots", "-FluxShots", "-FluxTest", "-FluxLifeline", "-FluxTrial", "-UseFixedTimeStep"}
    if not any(flags <= set(s.split()) for s in commands):
        raise ValueError("Expected an isolated lift drill with screenshots")
    notes = ("visible strike lane inside lift ring", "lift tender starts under the operator",
             "overlap switches to flat tender marker",
             "reachable tender berth restores the full rig without winching",
             "wait for both lift cooldown and second radio charge",
             "breacher flanks the intruder outside the shot lane",
             "ready hint takes over without spending", "both lance cue captures requested",
             "lift Xbox sector settles before payment",
             "lift Xbox release spends two charges on the indicated intruder",
             "launch frame shows first verified strike", "standby ready and launch captured in order",
             "three lift pulses landed once each before payout")
    previous = -1
    for token in ["LifelineTrial OK " + item for item in notes] + [
            "LifelineTrial berth PASS overlap=1 cleared=1 docked=1 launch=1",
            "LifelineTrial lance PASS wave=1 preview=1 ready=1 stick=1 spent=2 pulses=3 hits=3 writes=0",
            "LifelineTrial complete PASS"]:
        index = body.find(token)
        if body.count(token) != 1 or index <= previous:
            raise ValueError("Missing, repeated or out-of-order drill event " + token)
        previous = index
    berth = re.findall(r"LifelineTrial berth gap=(\d+\.\d+) sliding=0 low=0 arrived=1 recoveries=0\b", body)
    flank = re.findall(r"LifelineTrial berth side=(-?\d+\.\d+) enemy=(\d+\.\d+) crew=(\d+\.\d+)", body)
    if (len(berth) != 1 or len(flank) != 1 or not (211 <= float(berth[0]) <= 450)
            or abs(float(flank[0][0])) < 108 or float(flank[0][1]) < 150):
        raise ValueError("Missing or unsafe tender berth or breacher lane")
    receipt = re.search(r"LifelineTrial complete PASS t=(\d+\.\d+) checks=[1-9]\d* shots=3 "
                        r"squadFire=[1-9]\d* hits=[1-9]\d* freight=0 losses=0\b", body)
    if not receipt or not (10 < float(receipt.group(1)) <= 88):
        raise ValueError("Incomplete lance rehearsal or unexpected result")
    print(f"Lifeline launch drill PASS t={receipt[1]} berth={berth[0]}cm side={flank[0][0]}cm "
          "standby / ready / Xbox / two charges / three impacts")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--lance-log", type=Path, help="Validate one controlled Xbox lift rehearsal")
    cli.add_argument("--require", choices=("tour", "sweep"), help="Require an extended in-engine route receipt")
    cli.add_argument("--armor", choices=("batched", "classic"), help="Require -FluxLifelineBudget geometry and pose samples")
    cli.add_argument("--convoy", action="store_true", help="Require escorted rescue and depot route checks")
    cli.add_argument("--tactics", action="store_true", help="Require the permanent partner and post-revive formation checks")
    cli.add_argument("--roles", choices=("assigned", "classic"), help="Check Xbox recipient selection or opt-out")
    cli.add_argument("--assists", action="store_true", help="Require the stage 120 paired support rehearsal")
    cli.add_argument("--training", action="store_true", help="Verify the class mastery debrief and credit on loss")
    cli.add_argument("--controls", action="store_true", help="Check plain View, continued combat and RB role cycling")
    cli.add_argument("--tracking", action="store_true", help="Verify map roles, assignment marker and aid status")
    cli.add_argument("--pressure", action="store_true", help="Require guard shields and an interrupted boarding charge in a tour or sweep")
    cli.add_argument("--log", type=Path)
    cli.add_argument("--compare-return", nargs=2, type=Path, metavar=("CONTROL", "RESCUE"),
                     help="Compare matched default and rescue-pilot deployments")
    cli.add_argument("--compare-lances", nargs=2, type=Path, metavar=("CONTROL", "TAUGHT"),
                     help="Compare a matched learner and a learner responding to the Sky Lances cue")
    cli.add_argument("--compare-stances", nargs=2, type=Path, metavar=("CLASSIC", "EASED"),
                     help="Compare the original and eased crew poses during the lift")
    cli.add_argument("--compare-depth", nargs=2, type=Path, metavar=("CONTROL", "LIVE"),
                     help="Compare two matched depth folders or two individual receipts")
    cli.add_argument("--depth-log", type=Path, action="append", default=[],
                     help="Validate one complete gameplay attempt including an honest mission loss")
    args = cli.parse_args()
    with tempfile.TemporaryDirectory(prefix="flux-lifeline-") as name:
        folder = Path(name)
        src = folder / "probe.cpp"
        src.write_text(PROBE, encoding="ascii")
        out = folder / ("probe.exe" if os.name == "nt" else "probe")
        compile_probe(folder, src, out)
        subprocess.run([str(out)], check=True, cwd=folder)
    if args.compare_return:
        compare_depth(*args.compare_return, returning=True)
    if args.lance_log:
        check_lance(args.lance_log)
    for key in ("lances","stances"):
        pair = getattr(args, "compare_"+key)
        if pair:
            compare_depth(*pair, variant=key)
    if args.compare_depth:
        compare_depth(*args.compare_depth)
    for log in args.depth_log:
        check_depth(log)
    if args.log:
        check_replay(args.log, args.require, args.armor, args.tactics, args.convoy, args.roles,
                     args.pressure, args.tracking, args.controls, args.training, args.assists)
    elif args.require or args.armor or args.tactics or args.convoy or args.roles or args.pressure or args.tracking or args.controls or args.training or args.assists:
        cli.error("A staged replay check needs --log")


if __name__ == "__main__":
    main()
