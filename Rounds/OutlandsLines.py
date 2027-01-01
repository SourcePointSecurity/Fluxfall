"""Verify developer freight receipts without launching a game or touching profiles.

Use --log for the accelerated -FluxOutlands -FluxOutlandsLine integration
trial. Optional --shots checks those eight new pictures. Use --journey to
verify a separate -FluxHarborRun -FluxRoute=4 -FluxLinePlay title playthrough.
"""
import argparse
import hashlib
from pathlib import Path
import re
import struct

from ReleaseChecks import check, decode, ERROR


ROOT = Path(__file__).resolve().parents[1]
SHOTS = ("01Dock", "02Case", "03Core", "04Relay", "05Ferry", "06Storm", "07Quartermaster", "08Complete")
SITES = (12, 17, 22, 27, 32)
FIXTURE = {
    "newly secured line origin": 1, "collect from eligible dock": 3,
    "line on region chart": 3, "local dock accepts shipment": 3,
    "Xbox X collects without reloading": 3, "pickup and reissue have no payout": 3,
    "walkable departure gate": 6, "delivery crossing asks for consent": 6,
    "detour retains stamp and leaves cargo": 2, "physical backtrack to last stamp": 1,
    "line crosses into uncleared district": 4, "freight takes priority at the mast": 4,
    "loose signal on a navigable street": 1, "case must be returned before reward": 3,
    "relay has armed opposition": 1, "relay advances in range": 1,
    "Xbox LT steers the storm light": 1, "storm redirected after held aim": 1,
    "dock mast clears storm sight": 1, "dock mast rises for return": 1,
    "quartermaster at the terminal": 1, "single delivery saved independently": 4,
    "interrupted hostile stop resumes": 1, "terminal cannot pay twice": 1,
    "completed line reinforces revisits": 1, "updated five-stop line on map": 1,
}


def read_log(path):
    text = decode(path.read_bytes())
    check("Log file closed" in text and not ERROR.search(text), "incomplete or failed editor log")
    check(not re.search(r"(?:FluxOutlands|FluxLine\w*|HarborRun)[^\n]*\bFAIL\b", text), "failed playthrough")
    return text


def fixture(text):
    check(text.count("FluxLine complete PASS") == 1, "missing or duplicate freight result")
    proof = re.search(r"FluxLine complete PASS checks=(\d+) stamps=5 trips=4 ferry=1 detour=1 recovery=1 saved=1 Xbox=1\b",text)
    check(proof, "incomplete integration result")
    events = re.findall(r"FluxOutlands PASS (.+?) t=\d+\.\d+", text)
    check(int(proof[1]) == len(events), "wrong number of integration assertions")
    for label, expected in FIXTURE.items():
        check(events.count(label) == expected, f"{label} expected {expected} got {events.count(label)}")
    check(events.index("guardian phases") < events.index("newly secured line origin"), "origin before guardian")
    return len(events)


def journey(text):
    check(text.count("FluxLinePlay complete PASS") == 1, "missing or duplicate title journey")
    result = re.search(r"FluxLinePlay complete PASS hero=(\d+) class=(\d+) seed=(\d+) "
                       r"stamps=5 crossings=4 ferries=1 metres=(\d+\.\d+) seconds=(\d+\.\d+) "
                       r"kills=(\d+) deaths=(\d+) shots=(\d+) cover=(\d+\.\d+) writes=0\b", text)
    check(result, "missing journey statistics")
    hero, role, seed, metres, seconds, kills, deaths, shots, cover = result.groups()
    check(0 <= int(hero) < 60 and int(role) == int(hero)+60 and int(seed) > 0, "wrong build")
    check(480 <= float(metres) and 0 < float(seconds) <= 1200 and 0 <= float(cover) < float(seconds),
          "impossible travel or cover")
    check(min(int(kills),int(shots))>0 and int(deaths) <= 2, "missing fights or unreported defeats")
    check(text.count("HarborRun down ") == int(deaths), "defeat count")
    phases = re.findall(r"FluxLinePlay stop=(\d+) site=(\d+) stamps=(\d+) stage=[01] legs=(\d+) phase=(\d+).*?"
                        r"time=(\d+\.\d+) metres=(\d+\.\d+)", text)
    check(phases, "missing stop receipts")
    path, accepted, labels = [], [], set()
    last_time = last_distance = 0.
    for row in phases:
        step, site, stamps, legs, phase = map(int,row[:5])
        age, distance = map(float,row[5:])
        check(step == legs and step < 5 and site == SITES[step], "out-of-order district or crossing")
        check(stamps in (step,step+1) and last_time <= age and last_distance <= distance, "invalid stamp or travel")
        if not path or site != path[-1]:
            path.append(site)
        if not accepted or accepted[-1] != stamps:
            accepted.append(stamps)
        last_time, last_distance = age, distance
        labels.add((step,phase))
    check(tuple(path) == SITES and accepted == list(range(6)), "incomplete physical route")
    check({(i,2) for i in range(4)} <= labels and
          {(0,1), (1,3), (2,4), (3,5), (4,6), (4,0)} <= labels, "missing stop interaction")
    check(abs(last_time-float(seconds)) < .04 and abs(last_distance-float(metres)) < .2, "terminal timing")
    return dict(hero=int(hero), role=int(role), seed=int(seed), metres=float(metres), seconds=float(seconds),
                kills=int(kills), deaths=int(deaths), shots=int(shots), cover=float(cover))


def captures(folder):
    sizes, seen = set(), set()
    for suffix in SHOTS:
        name = "OutlandsLine"+suffix+".png"
        data = (folder/name).read_bytes()
        check(data.startswith(b"\x89PNG\r\n\x1a\n") and b"IEND" in data[-12:], name+" incomplete PNG")
        dims = struct.unpack(">II",data[16:24])
        check(min(dims) >= 320, name+" dimensions")
        sizes.add(dims)
        seen.add(hashlib.sha256(data).hexdigest())
    check(len(sizes)==1 and len(seen)==len(SHOTS), "missing or duplicate views")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--log",type=Path)
    p.add_argument("--shots",type=Path)
    p.add_argument("--journey",type=Path)
    args = p.parse_args()
    files = ROOT/"Source"/"Flux"
    trial = (files/"OutlandsLineTrial.inl").read_text("utf-8-sig")
    for name in FIXTURE:
        check(f'TEXT("{name}")' in trial, "missing assertion "+name)
    for name in SHOTS:
        check(f'Shot(TEXT("Line{name}"))' in trial, "missing view "+name)
    pilot = (files/"OutlandsLinePilot.inl").read_text("utf-8-sig")+(files/"OutlandsPilot.inl").read_text("utf-8-sig")
    for bypass in ("Replay::","F.Damage(","SetActorLocation(","F.Evade=","F.P->OutlandsLines=","F.Sector("):
        check(bypass not in pilot, "unexpected pilot override "+bypass)
    print("Freight source PASS |",len(FIXTURE),"interaction checks |",len(SHOTS),"planned captures")
    if args.log:
        print("Freight fixture PASS |",fixture(read_log(args.log)),"assertions")
    if args.shots:
        captures(args.shots)
        print("Freight captures PASS |",len(SHOTS),"distinct PNGs")
    if args.journey:
        print("Freight journey PASS |",journey(read_log(args.journey)))


if __name__ == "__main__":
    main()
