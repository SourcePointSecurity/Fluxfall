"""Validate Lifeline gameplay receipts produced by the fresh-operator runs.

Use --logs Saved/... for a completed set of Crew00.log through Crew59.log.
Use --self-test for parser checks without launching Unreal or touching profiles.
The common tour runner handles the editor, signed-off roster and build checks.
"""
from __future__ import annotations

import argparse
import collections
from pathlib import Path
import re


def _require(condition, detail):
    if not condition:
        raise ValueError("Lifeline tour " + detail)


def _mix(value):
    value &= 0xffffffff
    value = ((value ^ (value >> 16)) * 0x7feb352d) & 0xffffffff
    value = ((value ^ (value >> 15)) * 0x846ca68b) & 0xffffffff
    return value ^ (value >> 16)


def _plan(layout, losses, classic=False):
    # Independent replay of the signed layout, contract draw and retry count.
    salt = _mix(layout ^ _mix(1 + 0xff736) ^ _mix(losses))
    a = salt % 4
    b = (a + 1 + (salt // 4) % 3) % 4
    intercept = (5, 6, 11, 12)[_mix(salt + 91) % 4]
    return salt, f"{a},{b}", intercept, (263 if 1 in (a, b) else 245) + (0 if classic else 151)


def _record(line):
    pairs = re.findall(r"(?:^| )(\w+)=([^ ]+)", line)
    data = dict(pairs)
    _require(bool(data) and len(data) == len(pairs), "missing or repeated fields")
    if " district=" in line:
        data["district"] = line.split(" district=", 1)[1].strip()
    return data


def _events(text):
    tags = ("sortie", "split", "loss", "receipt")
    found = []
    for line in text.splitlines():
        if "LifelineHarbor " in line:
            name, _, payload = line.split("LifelineHarbor ", 1)[1].partition(" ")
            if name in tags:
                found.append((name, _record(payload)))
        elif "HarborRun journey PASS " in line:
            found.append(("finish", _record(line.split("HarborRun journey PASS ", 1)[1])))
    return found


def verify_receipt(text, row):
    """Return extra statistics for one complete selected operator, else raise ValueError."""
    try:
        return _verify_receipt(text, row)
    except (KeyError, IndexError, TypeError) as error:
        raise ValueError(f"Lifeline tour missing or invalid field {error}") from error


def _verify_receipt(text, row):
    hero, career, lane, world = (int(row[k]) for k in ("hero", "id", "branch", "world"))
    _require(row["mode"] == 3 and 0 <= hero < 60 and career == hero and lane == hero % 3 and
             0 < world < 2**31 - 1, "roster")
    _require("HarborRun journey FAIL" not in text and "HarborRun complete FAIL" not in text,
             "failed game")
    classic = "-ClassicLifelineRoute" in text
    events = _events(text)
    stops = int(not classic)
    depots = stops * (hero % 2)
    grants = depots * 23
    _require(len(events) >= 7 and events[-2][0] == "receipt" and events[-1][0] == "finish" and
             sum(tag == "finish" for tag, _ in events) == 1, "missing or repeated completion")
    receipt, end = events[-2][1], events[-1][1]
    for field, expected in (("hero", hero), ("class", career), ("branch", lane), ("seed", world),
                            ("route", 3), ("boarded", 1), ("writes", 0)):
        _require(int(end[field]) == expected, "mismatched " + field)
    elapsed = float(end["time"])
    deaths = int(end["deaths"])
    _require(14 <= elapsed < 1184 and int(end["kills"]) >= 1 and deaths >= 0, "game totals")
    losses, attempt, stage = 0, 0, -1
    prev_time, previous_budget, prev_cost = -1., 0., 0.
    location, jobs, boss, budget = "", "", -1, 0
    for tag, data in events[:-2]:
        _require(int(data["hero"]) == hero, "mixed evidence")
        if tag == "sortie":
            _require(losses == attempt and int(data["attempt"]) == attempt + 1, "attempt order")
            attempt += 1
            layout = int(data["layout"])
            # The first draw is inland. Subsequent retries preserve its terrain.
            _require((layout & 0xffffffff) == ((world + 7919) & 0xffffffff), "opening layout")
            salt, jobs, boss, budget = _plan(layout, losses, classic)
            _require((int(data["seed"]), data["jobs"], int(data["warden"]), float(data["budget"])) ==
                     (salt, jobs, boss, budget), "seeded contract")
            if not location:
                location = data["district"]
            _require(location and location == data["district"], "changed terrain")
            previous_budget, stage, prev_cost = budget, -1, 0.
            applied = False
        elif tag == "split":
            _require(attempt > losses, "split outside a sortie")
            current = int(data["stage"])
            stamp, left, cost = map(float, (data["elapsed"], data["remaining"], data["hold"]))
            if current >= 2 and left > previous_budget and not applied:
                previous_budget += grants
                applied = True
            _require(stage <= current <= min(stage + 1, 3) and current >= 0 and
                     prev_time <= stamp <= elapsed and 0 < left <= previous_budget and
                     prev_cost <= cost <= 14 and (cost == 0 or current == 3), "stage progression")
            _require(0 <= int(data["active"]) <= 3 and int(data["revives"]) >= 0, "squad totals")
            stage, previous_budget, prev_time, prev_cost = current, left, stamp, cost
        elif tag == "loss":
            _require(attempt == losses + 1 and int(data["stage"]) == stage and
                     int(data["reason"]) in (2, 3, 4), "unmatched loss")
            losses += 1
        else:
            raise ValueError("Lifeline tour extra completion")
    _require(stage == 3 and attempt == int(receipt["attempt"]) == deaths + 1 == losses + 1,
             "missing jobs, intercept, lift or retry")
    _require(int(receipt["hero"]) == hero and int(receipt["jobs"]) == 2 and
             int(receipt["intercept"]) == 1 and float(receipt["lift"]) == 14, "incomplete mission")
    saved = int(receipt["saved"])
    freight = int(receipt["freight"])
    _require(1 <= saved == int(end["objectives"]) <= 3, "nobody boarded")
    tender = [_record(line.split("LifelineHarbor tender ", 1)[1]) for line in text.splitlines()
              if "LifelineHarbor tender " in line]
    _require(len(tender) == 1 and int(tender[0]["hero"]) == hero, "tender roster")
    skim = {k: int(tender[0][k]) for k in ("stops", "rescued", "depots", "docked", "recoveries")}
    meters = float(tender[0]["meters"])
    _require(skim["stops"] == skim["rescued"] == skim["docked"] == stops and skim["depots"] == depots
             and 0 <= skim["recoveries"] <= elapsed / 2.75, "unresolved rescue or depot choice")
    _require((5 < meters <= 4.26 * elapsed) if stops else meters == 0, "invalid skiff distance")
    _require(freight - depots - int(saved == 3) in (4, 7), "incorrect delivery")
    budget += grants
    remaining, contested = float(receipt["remaining"]), float(receipt["contested"])
    _require(0 < remaining <= previous_budget and 0 <= contested <= budget - remaining and
             budget - remaining <= elapsed + 2, "lift timing")
    extras = {k: int(receipt[k]) for k in ("squadFire", "squadKills", "revives", "shots", "support")}
    _require(min(extras.values()) >= 0 and extras["shots"] > 0 and extras["squadFire"] > 0,
             "no live shots")
    partner = [_record(line.split("LifelineHarbor partner ", 1)[1]) for line in text.splitlines()
               if "LifelineHarbor partner " in line]
    _require(len(partner) == 1 and int(partner[0]["hero"]) == hero and int(partner[0]["pet"]) == 2,
             "missing or incorrect permanent partner")
    follower = {k: int(partner[0][k]) for k in ("visible", "contacts", "assists", "replies")}
    _require(min(follower.values()) >= 0 and follower["visible"] <= 1, "invalid partner counters")
    return dict(jobs=jobs, warden=boss, saved=saved, freight=freight, remaining=remaining,
                contested=contested, attempts=attempt, terrain=location, meters=meters, **skim, **extras, **follower)


def _self_test():
    # In-memory parser fixtures only. No game receipts are created on disk.
    row = dict(mode=3, id=7, hero=7, branch=1, world=784)
    lines = []
    for index in (0, 1):
        key, pair, boss, total = _plan(8703, index)
        lines.append(f"LifelineHarbor sortie hero=7 attempt={index + 1} seed={key} layout=8703 "
                     f"jobs={pair} warden={boss} budget={total}.0 district=Open Yard")
        for stage in range(1 if not index else 4):
            lines.append(f"LifelineHarbor split hero=7 stage={stage} elapsed={index * 22 + stage * 12} "
                         f"remaining={total - stage * 12} hold=0.00 active=3 revives=0")
        if not index:
            lines.append("LifelineHarbor loss hero=7 reason=3 stage=0")
    lines.extend(["LifelineHarbor tender hero=7 stops=1 rescued=1 depots=1 meters=145.62 recoveries=1 docked=1",
                  "LifelineHarbor partner hero=7 pet=2 visible=1 contacts=12 assists=6 replies=3",
                  "LifelineHarbor receipt hero=7 attempt=2 jobs=2 intercept=1 lift=14.00 contested=1.26 "
                  "saved=3 revives=1 squadFire=34 squadKills=8 shots=76 support=2 freight=6 remaining=340.45",
                  "HarborRun journey PASS route=3 hero=7 class=7 branch=1 seed=784 time=101.34 kills=16 "
                  "objectives=3 boarded=1 deaths=1 writes=0"])
    sample = "\n".join(lines)
    parsed = verify_receipt(sample, row)
    _require(parsed["saved"] == 3 and parsed["attempts"] == 2 and parsed["terrain"] == "Open Yard", "self test")
    cases = [sample + "\n" + lines[-1], sample + "\nHarborRun journey FAIL isolation route=3"]
    cases += [sample.replace(a, b, 1) for a, b in (
        ("layout=8703", "layout=8702"), ("jobs=", "jobs=9,"), ("warden=", "warden=99"),
        ("stage=2", "stage=0"), ("attempt=2", "attempt=3"), ("deaths=1", "deaths=0"),
        ("saved=3", "saved=0"), ("squadFire=34", "squadFire=0"), ("intercept=1", "intercept=0"),
        ("lift=14.00", "lift=13.99"), ("shots=76", "shots=0"), ("writes=0", "writes=1"),
        ("class=7", "class=8"), ("seed=784 ", "seed=705 "), ("freight=6", "freight=5"),
        ("depots=1", "depots=0"), ("rescued=1", "rescued=0"), ("docked=1", "docked=0"),
        ("meters=145.62", "meters=0"), ("recoveries=1", "recoveries=47"), ("stops=1", "stops=99"),
        ("branch=1", "branch=0"), ("time=101.34", "time=nan"), ("remaining=340.45", "remaining=0"),
        ("pet=2", "pet=0"), ("visible=1", "visible=2"), ("contacts=12", "contacts=-1"),
        ("revives=1 ", "revives=-1 "), ("boarded=1", "boarded=0"), ("kills=16", "kills=0"))]
    for i, changed in enumerate(cases):
        try:
            verify_receipt(changed, row)
        except ValueError:
            continue
        raise ValueError(f"Parser accepted invalid sample {i}")
    print(f"Lifeline parser PASS valid=1 rejected={len(cases)}")


def audit(folder):
    all_runs, worlds = [], set()
    for hero in range(60):
        path = folder / f"Crew{hero:02}.log"
        raw = path.read_bytes()
        text = raw.decode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig")
        match = re.search(r"-FluxHarborWorld=(\d+)\b", text)
        _require(match is not None, f"missing campaign seed in {path.name}")
        world = int(match.group(1))
        _require("-NoGamepad" in text and "-FluxHarborRun" in text and "Log file closed" in text,
                 f"launch or shutdown of {path.name}")
        row = dict(mode=3, hero=hero, id=hero, branch=hero % 3, world=world)
        try:
            all_runs.append(verify_receipt(text, row))
        except ValueError as error:
            raise ValueError(f"{path.name} {error}") from error
        worlds.add(world)
    print(f"Lifeline tours PASS operators={len(all_runs)} seeds={len(worlds)} "
          f"districts={len(set(run['terrain'] for run in all_runs))}")
    for item in ("jobs", "warden", "saved"):
        print(item, dict(sorted(collections.Counter(run[item] for run in all_runs).items())))
    print("retries", sum(run["attempts"] - 1 for run in all_runs))
    for item in ("revives", "squadFire", "squadKills", "shots", "support", "freight",
                 "visible", "contacts", "assists", "replies"):
        print(item, sum(run[item] for run in all_runs))
    _require(all(run["visible"] == 1 for run in all_runs), "one or more partner rigs never appeared")
    _require(all(sum(run[k] for run in all_runs) > 0 for k in ("contacts", "assists", "replies")),
             "missing partner action coverage")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--logs", type=Path)
    cli.add_argument("--self-test", action="store_true")
    args = cli.parse_args()
    if not args.logs and not args.self_test:
        cli.error("Choose --self-test or --logs")
    if args.self_test:
        _self_test()
    if args.logs:
        audit(args.logs)
