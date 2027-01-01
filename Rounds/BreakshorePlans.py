"""Author, measure and verify Fluxfall's Breakshore atlas. No editor needed."""
import argparse
from collections import Counter, deque
from hashlib import blake2s
from pathlib import Path
import re

FLUX = Path(__file__).resolve().parents[1] / "Source/Flux"
TARGET = FLUX / "BreakshorePlans.h"

# Each name identifies one physical plan. The column orders follow the ten
# authored route spines below. The climate controls the existing sky renderer.
BOOKS = [
    ("Sailmaker Strand", 0, "Luffing Row|Canvas Reach|Loose Sheet|Canvas Exchange|Nine Fathoms|Blue Bunting|The Tacking Line|Threadwater|Foremast Fold|The Last Sail"),
    ("Sulphur Barrens", 1, "Umber Pits|Yellow Kiln|Red Salt Road|Chalk Furnace|The Split Flue|Meltpool Bend|Clinker Town|Ashwind Steps|Open Hearth|Molten Terrace"),
    ("Kelp Ice", 2, "Bubble Shelf|Tern Reserve|Icebound Reeds|Rimewash|Glacial Bell|Green Ice Passage|Ribbon Floe|Seafoam Crown|Frostweed Court|The New Thaw"),
    ("Thunder Opera", 3, "Subsonic Hall|Capacitor Keys|The Brass Seats|Storm Recital|Resonance Booth|Ion Balcony|The Black Harp|Lightning Loft|Half Tone|Conducting Ring"),
    ("Pelican Reaches", 0, "Shrimpboat Run|Longbill Docks|Crayfish Pier|Gannet Net|Herring Loop|Catch of Dawn|Trawler Green|Prawn Alley|Cormorant Gate|The Jetty Fair"),
    ("Vermilion Glaze", 1, "Porcelain Channel|Brickdust Arcade|Rouge Terrace|Tilemaker Bank|The Sintered Path|Oxide Market|The Potter Line|Clay Arch|Glaze School|Red Slip Court"),
    ("Night Parliament", 3, "Quiet Vote|Marble Rostrum|The High Bench|Caucus Way|Electric Chamber|The Empty Seat|Oath Exchange|The Silent Bell|Quorum Steps|Blue Petition"),
    ("Shiver Orchards", 2, "Ice Pear Grove|The Snow Pruners|Crown of Pips|Glass Orchard Road|Winter Grafting|Frosted Trellis|Hailstone Press|The Pale Grape|Cider Cellar|Orchard Lantern"),
    ("Spindle Delta", 3, "Delta Loom|The Reed Shuttle|Bobbins Afloat|Rippling Silk|Weaver Landing|Dyewater Locks|Winding Yard|Ochre Spindle|Braided Wharf|The River Warp"),
    ("Radio Heights", 0, "Lost Frequency|Crystal Receiver|The Grey Dial|Wideband Square|Horn Antenna|Carrier Walk|Tuner Hill|Beacon Chorus|Copper Airwaves|Midnight Broadcast"),
]

# Streets drawn between named junctions. One tile is 20 metres. Every spine
# returns to the central junction and at least two paths run out to the edge.
SPINES = [
    ("harbour", "44 14 11 71 74 44", "14 17 77 74", "41 40", "47 48"),
    ("wishbone", "04 84", "24 22 62 64", "24 26 66 64", "22 20", "66 68"),
    ("half moons", "40 48", "42 12 16 46", "43 73 77 47", "12 02", "77 87"),
    ("stepwell", "04 54 52 82", "44 47 17 14", "54 57 77 74 54", "35 32 52", "47 48"),
    ("causeway", "44 41 01", "44 47 87", "11 17 47", "41 71 77", "24 64", "41 40"),
    ("scissor", "04 84", "14 12 42 46 76 74", "24 27 57 51 71 74", "42 40", "27 28"),
    ("delta", "44 42 22 25 65 62 42", "25 27 67 65", "04 24", "64 84", "47 48"),
    ("double lock", "14 74", "34 31 11 17 37 34", "54 51 71 77 57 54", "31 30", "57 58"),
    ("knuckle", "44 41 21 26 76 73 43", "04 24", "46 48", "73 83", "41 61 63"),
    ("fishtail", "40 48", "43 13 16 46", "42 72 75 45", "13 03", "75 85", "16 18"),
]
CELLS = [(x, y) for y in range(9) for x in range(9)]
OPEN = set("S>R@-|")


def score(index, purpose, cell):
    word = f"Breakshore.1/{index}/{purpose}/{cell}".encode("ascii")
    return blake2s(word, digest_size=8).digest()


def streets(course):
    net = set()
    for line in SPINES[course][1:]:
        corners = [tuple(map(int, s)) for s in line.split()]
        for (a, b), (u, v) in zip(corners, corners[1:]):
            assert (a == u) != (b == v)
            for y in range(min(b, v), max(b, v) + 1):
                for x in range(min(a, u), max(a, u) + 1):
                    net.add((x, y))
    return net | {(3, 4), (4, 3), (5, 4), (4, 5)}


def chart(index):
    course, zone = divmod(index, 10)
    net = streets(course)
    # Keep the forward route open to the sea, with different shoreline
    # footprints for sandbars, offshore pontoons and braided channels.
    if zone in (0, 4, 8):
        net.update((x, 4) for x in range(5, 9))
        spread = {0: 2, 4: 3, 8: 1}[zone]
        net.update((8, y) for y in range(4 - spread, 5 + spread))
        if zone == 8:
            net.update(((7, 3), (7, 5)))
    grid = {(x, y): ("|" if (x + 1, y) not in net and (x, y + 1) in net else "-")
            if (x, y) in net else "." for x, y in CELLS}
    grid[4, 4], grid[5, 4] = "S", ">"

    def choose(tag, cells):
        assert cells, (index, tag)
        return min(cells, key=lambda pt: score(index, tag, pt))

    # Each quadrant offers an objective with both a route to the next pad
    # and an overlook off the main spine. Relays are placed on open streets.
    quadrants = [(1, 1), (-1, 1), (-1, -1), (1, -1)]
    for u, v in quadrants:
        grid[4 + u * 2, 4 + v * 2] = "@"
        candidates = [(x, y) for x, y in CELLS if u * (x - 4) > 0 and v * (y - 4) > 0
                      and 2 <= abs(x - 4) + abs(y - 4) <= 5 and grid[x, y] in "-|"]
        if not candidates:
            candidates = [(x, y) for x, y in CELLS if u * (x - 4) > 0 and v * (y - 4) > 0
                          and grid[x, y] == "." and any((x + a, y + b) in net for a, b in
                                                        [(1, 0), (-1, 0), (0, 1), (0, -1)])]
        grid[choose("relay", candidates)] = "R"

    # Three complete crossing ramps and two roofed halls, on disjoint land.
    # A different landing approach is used in the two outer wings.
    for n, (symbol, dx, dy) in enumerate([("F", 1, 0), ("B", 0, 1),
                                         ("F", 1, 0) if (course + zone) % 2 else ("B", 0, 1),
                                         ("P", 1, 0), ("P", 1, 0)]):
        pairs = [(x, y) for x, y in CELLS if grid[x, y] == "." and grid.get((x + dx, y + dy)) == "."]
        preferred = [(x, y) for x, y in pairs if
                     (y <= 3 if n in (0, 3) else y >= 5 if n in (1, 4) else 1 <= y <= 7)]
        x, y = choose(n, preferred or pairs)
        grid[x, y] = symbol
        grid[x + dx, y + dy] = symbol.lower()

    for tag in "MA":
        for u, v in quadrants:
            available = [p for p in CELLS if grid[p] == "."]
            preferred = [(x, y) for x, y in available if u * (x - 4) > 0 and v * (y - 4) > 0]
            grid[choose(tag, preferred or available)] = tag

    for n, tag in enumerate("HVHVHVHVQTTDLL"):
        lots = [p for p in CELLS if grid[p] == "."]
        if not lots and n >= 8:
            break
        grid[choose(30 + n, lots)] = tag
    fill = ["ALooHL", "LTTDQV", "AooLLV", "LDAATH", "TDDoVA",
            "VDDLHT", "QQHVAL", "ooAVHo", "VLDTLo", "TQHLLA"][zone]
    for point in CELLS:
        if grid[point] == ".":
            grid[point] = fill[score(index, "lot", point)[0] % len(fill)]
    return tuple("".join(grid[x, y] for x in range(9)) for y in range(9))


def measure(rows):
    assert len(rows) == 9 and all(len(row) == 9 for row in rows)
    count = Counter("".join(rows))
    assert all(count[c] == n for c, n in zip("S>@RMPp", (1, 1, 4, 4, 4, 2, 2)))
    assert count["F"] + count["B"] == 3 and count["H"] + count["V"] >= 8 and count["A"] >= 4
    assert rows[4][4:6] == "S>"
    for x, y in CELLS:
        if rows[y][x] in "PF":
            assert rows[y][x + 1] == rows[y][x].lower()
        if rows[y][x] == "B":
            assert rows[y + 1][x] == "b"
    distances, queue = {(4, 4): 0}, deque([(4, 4)])
    while queue:
        x, y = queue.popleft()
        for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= a <= 8 and 0 <= b <= 8 and rows[b][a] in OPEN and (a, b) not in distances:
                distances[a, b] = distances[x, y] + 1
                queue.append((a, b))
    assert all((x, y) in distances for x, y in CELLS if rows[y][x] == "R")
    # Street loops can be traversed without passing through any buildings.
    edges = sum((x + dx, y + dy) in distances for x, y in distances for dx, dy in ((1, 0), (0, 1)))
    assert edges >= len(distances)
    return len(distances), edges - len(distances) + 1


def build():
    source = (FLUX / "Arena.cpp").read_text("utf-8-sig")
    table = source[source.index('static const TCHAR* Names[] = { TEXT("Crossroads")'):].split("};", 1)[0]
    titles = {s.casefold() for s in re.findall(r'TEXT\("([^"]+)"\)', table)}
    rain = (FLUX / "RainfrontPlans.h").read_text("utf-8")
    titles.update(s.casefold() for s in re.findall(r'^\s*\{"([^"]+)",\{', rain, re.M))
    assert len(titles) == 350
    plans, records, scores = set(), [], []
    for i in range(100):
        zone, _, names = BOOKS[i % 10]
        name = names.split("|")[i // 10]
        assert 0 < len(name) <= 23 and name.casefold() not in titles, name
        titles.add(name.casefold())
        rows = chart(i)
        if i % 10 in (0, 4, 8):
            assert all(cell in OPEN for cell in rows[4][5:])
            assert all(rows[y][8] in OPEN for y in (3, 4, 5))
        assert rows not in plans
        plans.add(rows)
        try:
            scores.append(measure(rows))
        except AssertionError:
            print(i, zone, name, *rows, sep="\n")
            raise
        records.append('    {"%s",{"%s"}}, // %s / %s' % (name, '","'.join(rows), zone, SPINES[i // 10][0]))
    assert len(titles) == 450 and len(plans) == 100
    print("Breakshore plans PASS. 450 titles, 100 new layouts, 300 elevation routes, "
          "400 accessible relays, minimum %d open lots and %d street loops." %
          (min(x for x, _ in scores), min(y for _, y in scores)))
    return '''#pragma once
// Generated by Rounds/BreakshorePlans.py. Permanent district IDs 350 through 449.
#include "BreakshoreRules.h"

namespace Breakshore
{
struct FMap {const char* Name;const char* Lots[9];};
inline constexpr const char* Names[]={"''' + '","'.join(b[0] for b in BOOKS) + '''"};
inline constexpr int Climate[]={''' + ",".join(str(b[1]) for b in BOOKS) + '''};
inline constexpr FMap Atlas[]={
''' + "\n".join(records) + '''
};
static_assert(sizeof(Atlas)/sizeof(*Atlas)==Extra);
static_assert(sizeof(Names)/sizeof(*Names)==Regions);
static_assert(sizeof(Climate)/sizeof(*Climate)==Regions);
}
'''


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true", help="refresh the generated C++ atlas")
    payload = build().encode("utf-8")
    if parser.parse_args().write:
        TARGET.write_bytes(payload)
    if TARGET.read_bytes() != payload:
        raise SystemExit("Breakshore atlas out of date. Regenerate with --write.")
