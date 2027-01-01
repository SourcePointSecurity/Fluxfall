"""Produce the class gear reference from the native planner catalog."""
from pathlib import Path
import argparse
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Art"))
from classes import BINARY, catalog


def alternatives(items):
    return ", ".join(items[:-1]) + ("," if len(items) > 2 else "") + " or " + items[-1]


def build(probe=BINARY):
    data = catalog(probe)
    body = """# Class XP and equipment matches

On the operator screen, press **Start / C**. In the Armory or Skills, press **Y / C**. Pick a class, then **Y / G** switches between its signature power and equipment matches. Mint text shows which of your equipped items match the highlighted class. Press **Start / F** to equip it.

In the [offline class planner](Previews/Classes.html), choose **Gear matches** or press **G**. On a controller, hold **View** and tap **X**. Select the categories you plan to equip to see the matching damage, armor benefit and crest cooldown at your chosen class rank. Press **Y** to match all four. The preview leaves your training code and game save unchanged.

## Earn class ranks

Each save slot tracks its own experience for all 120 classes. Change classes freely. Your training and class rank are still there when you come back. A gear preset can switch classes and restore a training plan, but it never overwrites earned class XP.

Each ordinary defeat gives the active class 5 XP. Elite variants give 10 and Wardens give 55. Takedowns during your class power are worth 2 extra. Practice grants no permanent progress. A new class reaches rank 2 at 60 XP and rank 3 at 143 XP. The cap is rank 30.

Train a class with points earned through operator levels, plus one point at class ranks **3, 6, 10, 15 and 21**. Each class has a 20-point limit. Rank points let a favorite class reach that limit sooner. Refunding a skill keeps the points in the same class.

## Match your kit

You can use any item with any class. Each category below can contribute one match. One matching spell is enough for the spell category. The damage bonus only affects matching weapons and spells. A matching plate reduces incoming damage.

| Class rank | Matching damage | Matching plate |
| --- | --- | --- |
| 1 | Base damage | Base protection |
| 2–7 | +3% | -2% damage taken |
| 8–15 | +5% | -3% damage taken |
| 16–24 | +7% | -4% damage taken |
| 25–30 | +9% | -5% damage taken |

Any two matches activate your class crest starting at rank 5. It shortens the class cooldown by 3% at rank 5, 6% at rank 15 and 9% at rank 30. The signature also gains 4%, 8%, 12% and 16% strength at ranks 4, 12, 20 and 30, even without a match.

**Example** Choose Paladin, put on Ballast and carry a shotgun. At class rank 8, the shotgun gets 5% more damage, Ballast reduces incoming damage by 3%, and Altar shield shortens your class cooldown by 3%. Switching to a rifle keeps the same benefits.

## Match list

The tables follow the five sheets in **Classes**. Each class has four compatible melee families. Any listed family counts as one match. A second compatible weapon in the same category gives no extra crest credit.

"""
    sheets = data["studio"]
    for index, role in enumerate(data["roles"]):
        tab, cell = divmod(index, sheets["size"])
        if not cell:
            if tab:
                body += "\n"
            body += "### " + sheets["sheets"][tab] + "\n\n"
            body += "| Class | Firearms | Melee | Armor | Spells | Crest |\n"
            body += "| --- | --- | --- | --- | --- | --- |\n"
        kit = role["kit"]
        body += "| " + " | ".join((role["name"], alternatives(kit["guns"]), alternatives(kit["melee"]),
                                  kit["plate"], alternatives(kit["spells"]), kit["crest"])) + " |\n"
    body += """
## Find a match

Rifles include carbines and burst rifles. Marksman weapons include long rifles and rails. Special covers harpoons, bank discs and Shiver blades. Energy includes beams, coils, staves, casters, torches and Gannet arcs.

Read about the [class skill trees](Classes.md), plan a [Gunsmith loadout](Gunsmith.md) or try your skills at the [Practice Range](RangeHouse.md).
"""
    return body


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", type=Path, default=BINARY)
    parser.add_argument("--out", type=Path, default=ROOT / "ClassGear.md")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    result = build(args.probe)
    if args.check:
        if args.out.read_text(encoding="utf-8-sig") != result:
            raise SystemExit(f"Rebuild {args.out.name} with Rounds/ClassGear.py")
    else:
        args.out.write_text(result, encoding="utf8")
    print("Class gear reference OK", len(result.splitlines()), "lines")
