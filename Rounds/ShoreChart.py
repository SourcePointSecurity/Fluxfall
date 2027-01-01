"""Build the self-contained Outlands chart from the live field and profile rules.

python -B Rounds/ShoreChart.py --write
python -B Rounds/ShoreChart.py                # compile the portable export and compare bytes
python -B Rounds/CheckShoreChart.py --browser # add local browser and virtual pad tests
"""
from __future__ import annotations

import argparse
import json
import math
import os
from pathlib import Path
import re
import subprocess
import tempfile

from LifelineCheck import ROOT, SOURCE, compile_probe

HERE = Path(__file__).resolve().parent
OUTPUT = ROOT / "Previews/ShoreChart.html"
SCRATCH = ROOT / "Saved/HighSeas/ShoreChart"
TRIPS = HERE / "AuroraTrips.json"


def field_strings(file: str, function: str, count: int, array: str | None = "Names"):
    text = (SOURCE / file).read_text(encoding="utf-8-sig")
    body = text.split(function + "(", 1)[1].split("\n}", 1)[0]
    if array:
        body = body.split("* " + array + "[]=", 1)[1].split("};", 1)[0]
    labels = re.findall(r'TEXT\("([^"\\]*)"\)', body)
    assert len(set(labels)) == len(labels) == count, (function, labels)
    return labels


def labels():
    def names(function, count, array="Names"):
        return field_strings("Outlands.cpp", function, count, array)

    game = (SOURCE / "Outlands.cpp").read_text(encoding="utf-8-sig")
    private = (SOURCE / "OutlandsPrivate.h").read_text(encoding="utf-8-sig")
    school = (SOURCE / "OutlandsDockHUD.inl").read_text(encoding="utf-8-sig")
    live = (SOURCE / "OutlandsDirector.cpp").read_text(encoding="utf-8-sig")
    def strings(text, start, end, count):
        values = re.findall(r'TEXT\("([^"\\]+)"\)', text.split(start,1)[1].split(end,1)[0])
        assert len(values) == count, (start,values)
        return values

    # Read both branches of the field's name lookup. Do not infer a shore
    # from translated HUD button text or assume a second alphabet of tiles.
    reaches = strings(game,"const TCHAR* ReachName(","}",2)[::-1]
    shores = strings(game,"const TCHAR* ShoreName(","}",4)
    assert reaches == ["Lantern Coast","Cinder Sound"] and len(set(shores)) == 4
    paths = strings(private,"const TCHAR* DockName(","}",3)
    perks = strings(school,"const TCHAR* Perks","};",18)
    final = re.search(r'F\.BossType\s*=\s*S\.Challenge\s*\?\s*(\d+)\s*:\s*BossAt\(',live)
    assert final, "Check the stronghold and ordinary guardian assignments"
    return {
        "reaches": reaches,
        "shores": shores[2:],
        "otherShores": shores[:2],
        "names": names("AreaName", 50),
        "otherNames": names("CinderName", 50),
        "finalHost": int(final[1]),
        "techniques": [paths[-1], *paths[:2]],
        "perks": [perks[i:i+6] for i in range(0,18,6)],
        "directions": names("DirectionName", 4, "WayNames"),
        "jobs": names("JobName", 8),
        "hints": names("JobHint", 8, "Hints"),
        "targets": names("FString TargetName", 8, "Targets"),
        "lines": field_strings("OutlandsDispatch.cpp", "LineName", 10),
        "specialties": field_strings("Progress.cpp", "UFluxSave::SpecName", 3, None),
    }


def run_probe():
    SCRATCH.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="atlas_", dir=SCRATCH) as folder:
        work = Path(folder)
        binary = work / ("ShoreChartProbe.exe" if os.name == "nt" else "ShoreChartProbe")
        compile_probe(work, HERE / "ShoreChartProbe.cpp", binary)
        return subprocess.run([binary], cwd=work, stdout=subprocess.PIPE, check=True,
                              text=True, encoding="ascii").stdout.splitlines()


def catalogue():
    atlas = labels()
    ports, paths, cycles, orders, lines, rewards, guards, ranks = [], [], [], [], [], [], [], []
    bosses = field_strings("Campaign.h","const TCHAR* Name",36)
    roster = (SOURCE / "HighcourtRules.h").read_text(encoding="utf-8-sig")
    cards = re.findall(r'\{(\d+),"([^"]+)",EKind::',roster.split("FCard Cards[]={",1)[1].split("};",1)[0])
    assert len(cards) == 54, "Check guardian variants"
    other, tides, families, craft = [], [], {}, []
    districts = [[],[]]
    holds = [{},{}]
    transfers = []
    for row in run_probe():
        key, *fields = row.split()
        if key == "board":
            width, shore, count, home, zones, last = map(int, fields)
            assert (width, shore, count, home, zones, last) == (5, 25, 50, 12, 9, 10000)
            atlas.update(width=width, shore=shore, count=count, home=home, zones=zones, last=last)
        elif key == "port":
            index, risk, fort, line, stop, *ways = map(int, fields[:-1])
            assert index == len(ports) and len(ways) == 4
            assert re.fullmatch(r"[0123]{9}", fields[-1])
            ports.append(dict(risk=risk, citadel=bool(fort), line=line, stop=stop, neighbors=ways, water=fields[-1]))
        elif key == "route":
            start, end, ferry = map(int, fields[:3])
            assert start * count + end == len(paths)
            transfers.append(ferry)
            paths.append("" if fields[3] == "-" else fields[3])
        elif key == "guard":
            safe, watchers, per_mille = map(int, fields)
            if watchers == 0:
                assert len(guards) == safe
                guards.append([])
            assert len(guards[-1]) == watchers
            guards[-1].append(per_mille)
        elif key == "orders":
            assert re.fullmatch(r"[0-7]{50}", fields[0])
            cycles.append(fields[0])
        elif key == "cinderOrders":
            assert re.fullmatch(r"[0-7]{50}",fields[0])
            other.append(fields[0])
        elif key == "cinderPort":
            index, water = fields
            assert int(index) == len(tides) and re.fullmatch(r"[0123]{9}",water)
            tides.append(water)
        elif key == "family":
            host, *forms = map(int,fields)
            assert str(host) not in families and len(forms) == 3
            assert all(int(cards[i][0]) == host for i in forms)
            families[str(host)] = [bosses[host].title(), *(cards[i][1] for i in forms)]
        elif key == "wardens":
            reach,index,*occupants = map(int,fields)
            assert index == len(districts[reach])
            districts[reach].append(dict(hosts=occupants))
        elif key == "defense":
            reach,index,later,final,lead,*groups=map(int,fields)
            info = holds[reach] if final else districts[reach][index]
            assert not final or index == atlas["home"]
            assert info.setdefault("lead",lead) == lead
            assert later == len(info.setdefault("numbers",[]))
            info["numbers"].append(groups)
        elif key == "recovery":
            atlas["breather"]=int(fields[0])
        elif key == "craft":
            level, threshold, *cooldown=map(int,fields)
            assert level == len(craft)+1 and len(cooldown)==3
            craft.append(dict(xp=threshold,delay=cooldown))
        elif key == "order":
            index, sequence, channel = map(int, fields)
            assert index == len(orders)
            orders.append(dict(sequence=bool(sequence), centiseconds=channel))
        elif key == "reward":
            index, xp, alloy = map(int, fields)
            assert index == len(rewards)
            rewards.append([xp, alloy])
        elif key == "line":
            index, *stops, shield = map(int, fields)
            assert index == len(lines) and len(stops) == 5
            lines.append(dict(stops=stops, shield=shield, resume=[]))
        elif key == "resume":
            index, stamps, dock = map(int, fields)
            assert len(lines[index]["resume"]) == stamps
            lines[index]["resume"].append(dock)
        elif key == "rank":
            index, level, target, next_level, *gifts = map(int, fields)
            assert index == len(ranks) and len(gifts) == 30
            ranks.append(dict(level=level, target=target, next=next_level,
                              gifts=[gifts[i:i+5] for i in range(0, 30, 5)]))
        else:
            raise ValueError(row)
    atlas.update(ports=ports, paths=paths, rotations=cycles, orders=orders, freight=lines,
                 rewards=rewards, guard=guards, ranks=ranks, otherRotations=other, otherWater=tides,
                 families=families, defenses=districts, strongholds=holds, craft=craft)
    verify(atlas, transfers)
    return atlas


def verify(a, transfers):
    n = a["count"]
    width = a["width"]
    ports, paths = a["ports"], a["paths"]
    assert len(paths) == n * n and len(ports) == n
    assert len(set(a["rotations"])) == 32 and len(a["orders"]) == 8
    assert len({row[:2] for row in a["rotations"]}) == 32
    assert len(a["freight"]) == 10 and len(a["ranks"]) == 50 and len(a["guard"]) == 5
    assert [sum(column) for column in zip(*a["rewards"])] == [420, 170]
    assert a["guard"][-1][-1] == 320 and sum(p["citadel"] for p in ports) == 8
    assert a["names"][12] == "Compass Dock" and a["lines"][4] == "Aurora Post"
    assert a["freight"][4]["stops"] == [12, 17, 22, 27, 32]
    assert paths[12 * n + 32] == "2262" and paths[32 * n + 12] == "0400"
    assert all(row[12] == "0" and row[37] == "7" for row in a["rotations"])
    assert len(set(a["names"]+a["otherNames"]))==100 and a["otherNames"][12]=="Marrow Kilns"
    assert len(a["otherRotations"])==32 and len(set(a["otherRotations"]))==32
    assert len({row[:2] for row in a["otherRotations"]})==32
    for base,industrial in zip(a["rotations"],a["otherRotations"]):
        assert industrial==base[:12]+"2"+base[13:37]+"3"+base[38:]
    assert len(a["otherWater"])==50 and a["last"]==10000
    for i,tide in enumerate(a["otherWater"]):
        # The Cinder permutation moves the original coast two tiles west.
        # Even the last region keeps the four-step offset in its tide cycle.
        reference=ports[i-i%width+(i%width+2)%width]["water"]
        assert tide==reference[4:]+reference[:4]
    assert len(a["families"])==15 and all(len(set(f))==4 for f in a["families"].values())
    assert a["finalHost"]==32 and a["families"]["32"][0]=="Brambleheart"
    assert len(a["defenses"])==len(a["strongholds"])==2 and a["breather"]==2000
    for reach,rows in enumerate(a["defenses"]):
        assert len(rows)==n
        for site,data in enumerate([*rows,a["strongholds"][reach]]):
            final=site==n
            if not final:
                assert sorted(data["hosts"])==sorted(map(int,a["families"]))
                if reach:
                    hosts=a["defenses"][0][site]["hosts"]
                    assert data["hosts"]==hosts[7:]+hosts[:7]
            assert data["lead"]==(2350 if final else 2250 if reach else 3000 if site==a["home"] else 2650)
            assert len(data["numbers"])==2
            for later,sizes in enumerate(data["numbers"]):
                risk=0 if final else ports[site]["risk"]
                count=5 if final else 2+(risk>=1)+(risk>=4)+bool(reach or later)
                assert sizes==[min(12,4+i+(risk+1)//2+reach+later+3*final) for i in range(count)]
    assert a["techniques"]==["Slipstream","Breakwater","Arc Lamp"]
    assert [b["xp"] for b in a["craft"]]==[0,200,650,1650,4100,9000]
    for k,row in enumerate(a["craft"]):
        assert row["delay"]==[base-(2000 if k>=4 else 0) for base in [7000,10000,9000]]
    for line, data in enumerate(a["freight"]):
        stops = data["stops"]
        assert data["resume"] == [stops[0], *stops[:4], -1] and data["shield"] == 120
        assert all((ports[p]["line"], ports[p]["stop"]) == (line, j) for j, p in enumerate(stops))

    def distance(x, y):
        return abs(x % width - y % width) + abs(x // width - y // width)

    # Independent tie-break and geometry checks against all directional paths.
    all_ferries = set()
    for start in range(n):
        for goal in range(n):
            route = paths[start * n + goal]
            assert len(route) == distance(start, goal)
            at, boat = start, -1
            for encoded in route:
                code = int(encoded)
                neighbors = ports[at]["neighbors"]
                good = [p for p in neighbors if p >= 0 and distance(p, goal) < distance(at, goal)]
                step = neighbors[code % 4]
                assert step == min(good, key=lambda p: ports[p]["risk"])
                assert distance(at, step) == 1
                assert (code >= 4) == (at // a["shore"] != step // a["shore"])
                if code >= 4:
                    assert boat < 0
                    boat = at
                    all_ferries.add((at, step))
                at = step
            assert at == goal and boat == transfers[start * n + goal]
    assert all_ferries == {(a, b) for j in range(20, 25) for a, b in [(j, j+5), (j+5, j)]}


def observed_walk(atlas, path=TRIPS):
    """Embed only a verified cohort's count and post-guardian distance range.

    AuroraTrips --check --publish owns native log verification. Here we check
    the public receipt's structure and compatibility with this chart, without
    requiring private evidence or allowing log content into the HTML.
    """
    if path is None or not path.exists():
        return None
    try:
        return cohort_range(atlas,json.loads(path.read_text(encoding="utf-8")))
    except (KeyError,TypeError,IndexError,OverflowError,ValueError) as error:
        raise ValueError("Invalid Aurora Post report. Verify all 60 journeys before publishing.") from error


def cohort_range(atlas,result):
    def require(condition):
        if not condition:
            raise ValueError("Incompatible Aurora Post receipt")
    def number(value):
        return type(value) in (float,int) and math.isfinite(value)
    def digest(value):
        return isinstance(value,str) and re.fullmatch("[a-f0-9]{64}",value)
    line = atlas["ports"][atlas["home"]]["line"]
    sites = atlas["freight"][line]["stops"]
    require(result["schema"] == 1 and result["route"] == atlas["lines"][line] and result["sites"] == sites)
    require(all(digest(result[k]) for k in ("editorSha256","editorExeSha256","runnerSha256")))
    distances, hashes = [], set()
    rows = result["runs"]
    require(isinstance(rows,list) and len(rows) == 60)
    phases = [[0,1,2],[3,7,2],[4,2],[5,7,2],[6,7,0]]
    for i, row in enumerate(rows):
        require((row["hero"],row["id"],row["branch"],row["world"],row["mode"]) ==
                (i,i+60,i%3,75000+i,4))
        require(row["status"]=="pass" and row["writes"] == 0 and
                (row["stamps"],row["crossings"],row["ferries"]) == (5,4,1))
        require(digest(row["sha256"]) and row["sha256"] not in hashes)
        hashes.add(row["sha256"])
        d, elapsed = row["metres"], row["seconds"]
        require(number(d) and number(elapsed) and 0<elapsed<=1184.01 and 480<=d<=elapsed*46.5+.65)
        stops = row["stops"]
        require([s["site"] for s in stops] == sites and stops[0]["arrivalMetres"] == 0)
        previous,clock = -1.,0.
        for stop,sequence in zip(stops,phases):
            require(stop["phases"] == sequence)
            a,b = stop["arrivalMetres"],stop["stampMetres"]
            arrived,paid = stop["arrivalSeconds"],stop["stampSeconds"]
            require(number(a) and number(b) and previous<a<=b)
            require(number(arrived) and number(paid) and clock<arrived<paid<=elapsed)
            previous,clock = b,paid
        require(previous == d and clock == elapsed)
        distances.append(d)
    totals = result["totals"]
    require([totals[k] for k in ("operators","stamps","crossings","ferries","writes","metres")] ==
            [60,300,240,60,0,round(sum(distances),2)])
    return dict(samples=len(distances),low=min(distances),high=max(distances))


def render(atlas=None, *, report=TRIPS):
    source = (HERE / "ShoreChart.html.in").read_text(encoding="utf-8")
    data = catalogue() if atlas is None else dict(atlas)
    data.pop("auroraWalk",None)
    observed = observed_walk(data,report)
    if observed is not None:
        data["auroraWalk"] = observed
    embedded = json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace("<", r"\u003c")
    for marker, body in [
        ("@@RULES@@", embedded),
        ("@@STYLE@@", (HERE / "ShoreChart.css").read_text(encoding="utf-8")),
        ("@@APP@@", (HERE / "ShoreChart.js").read_text(encoding="utf-8")),
    ]:
        assert source.count(marker) == 1
        source = source.replace(marker, body.strip())
    return (source.strip() + "\n").encode("utf-8")


def check(write=False):
    expected = render()
    if write:
        OUTPUT.write_bytes(expected)
    if OUTPUT.read_bytes() != expected:
        raise SystemExit("Chart needs regeneration. Run python -B Rounds/ShoreChart.py --write")
    print(f"PASS Shore Chart / {len(expected):,} bytes / two 50-district atlases / 2,500 routes each / "
          "5 ferries per atlas / 64 job patterns / 20 lines / 100 guardian assignments / "
          "204 wave plans / three Dockcraft paths / 50 Waymark tiers including locked")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true", help="replace Previews/ShoreChart.html")
    check(parser.parse_args().write)
