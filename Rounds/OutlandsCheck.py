"""Read-only Outlands source/asset checks and optional packaged replay verification.

Run from anywhere with Python 3.10+. No game launch, profile access or build is
performed here. Pass --log to require a passing developer replay and --shots
to inspect its PNG output. See Outlands.md for the game arguments.
"""

from __future__ import annotations

import argparse
import hashlib
import math
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "Source" / "Flux"
MODELS = ROOT / "Content" / "Models"
STRINGS = re.compile(r'TEXT\("([a-z0-9_]+)"\)')
EXPECTED = ("01Field", "02Atlas", "03District", "04Cover", "05Guardian",
            "06Crossing", "07Arrival", "08Restored", "09Stormreach", "10Landing",
            "11Rivals", "12Jam", "13Cargo", "14Chase", "15Critical", "16Reload",
            "17Follow", "18North", "19Compact", "20Incoming", "21Tuck",
            "22CapeReady", "23CapeCast", "24Spells")


def require(ok: bool, text: str) -> None:
    if not ok:
        raise SystemExit("Outlands FAIL " + text)


def source(name: str) -> str:
    return (SRC / name).read_text(encoding="utf-8-sig")


def model(key: str) -> None:
    path = MODELS / f"{key}.tri"
    require(path.is_file() and path.stat().st_size > 64, f"missing mesh {key}")
    with path.open("r", encoding="ascii") as asset:
        entry = asset.readline().split()
    require(len(entry) == 12 and all(math.isfinite(float(token)) for token in entry),
            f"bad first triangle in {key}")


def assets() -> tuple[int, int]:
    pieces = set()
    for block in ("AfterimageMotion", "SolsticeMotion", "FurnaceMotion",
                  "FireflyMotion", "SunprintMotion", "OperatorModels"):
        pieces.update(key for key in STRINGS.findall(source(f"{block}.inl"))
                      if not key.startswith("suit_"))
    founders = set(STRINGS.findall(source("KeelModels.inl")))
    require(len(founders) == 252 and all(
        len([part for part in founders if part.startswith(f"keel{i:02d}_")]) == 21
        for i in range(12)), "incomplete founder rigs")
    pieces.update(founders)
    for operator in ("vega", "moss", "lux", "flint", "nyx", "sol", "rook",
                     "iris", "tern", "briar", "lyra", "beryl"):
        pieces.update(f"deck_{operator}_{joint}"
                      for joint in ("head", "chest", "left", "right", "tool"))
    pieces.update(STRINGS.findall(source("OutlandsWorld.cpp")))
    for key in sorted(pieces):
        model(key)
    book = source("Finish.h").split("inline const TCHAR* Model(int Id)", 1)[1]
    guns = set(STRINGS.findall(book.split("return Models[", 1)[0]))
    require(len(guns) >= 168, "weapon family table unexpectedly short")
    for key in sorted(guns):
        model(f"{key}_preview")
    return len(pieces), len(guns)


def integration() -> None:
    for filename, hooks in {
        "Field.h": ("FOutlands Outlands;",),
        "Field.cpp": ("Outlands.Reset(", "Outlands.Plan(", "Outlands.Card(",
                      "Outlands.Begin(", "Outlands.Frame(", "Outlands.MapInput(",
                      "Outlands.Traverse(", "Outlands.Move(", "Outlands.Trial("),
        "CameraClearance.cpp": ("Outlands.Camera(",),
        "Encounter.cpp": ("Outlands.Protected(", "Outlands.Step(", "JourneyId==FluxJourney::Outlands)Outlands.Steer(",
                          "Path(this,Sensor,P->JourneyId==FluxJourney::Outlands?Outlands.RangedTarget(",
                          "AimMark=P->JourneyId==FluxJourney::Outlands?Outlands.RangedTarget(", "B.Lock=AimMark+Offset;"),
        "Interface.cpp": ("Outlands.Draw(",),
        "Rejoin.cpp": ("Outlands.Reset(",),
        "Progress.h": ("OutlandsSite", "OutlandsTaken", "OutlandsSeen",
                       "OutlandsSalvage", "OutlandsCycle", "OutlandsJobs", "OutlandsRivals"),
        "OutlandsRoute.cpp": ("Path.Build(Nav,", "FBreadcrumbPath::Straight(", "Route.Steps=MoveTemp(",
                              "void TrackStreet(", "ReadStreets(F,S.Street", "ReadStreets(F,S.Preview"),
        "ScopeMap.cpp": ('#include "OutlandsRadar.inl"',),
        "OutlandsRadar.inl": ("ScopeMap::Geography(", "ScopeMap::Hazards(", "ScopeMap::Cut(",
                              "Applied.NorthUp", "Applied.BoldMap", "Applied.Compact", "Compass.Player("),
        "Outlands.cpp": ("Traveller=MoveTemp(S.Rig)", "Traveller.CanTravel(F)",
                         "FJourneyPass Pass(F)", "Pass.Arrive(F)", "Owner.Reset()", "Slot!=P.ProfileSlot",
                         "Source!=F.P.Get()", "F.Waymarks.Meter.Progress=FMath::Clamp(Charge,"),
        "OutlandsRig.cpp": ("IsAnySimulatingPhysics()", "Body->Fits(*F.P)", "Body->Tip=FVector::ZeroVector"),
        "OutlandsHUD.cpp": ("ReadClass(F)", "FluxMastery::Cost(", "FluxMastery::Target(",
                            "Meter.Full(P.Level)", "LT + Y / 3", "Call.Ratio()", "Call.CD/",
                            "ReadCape(F)", "Weave.Rest-F.Age", "Hold B / CTRL", "Cloth.Holding",
                            "ReadSpells(F)", "F.SpellAim", "Follow.Matches(Id,F.P->Hero)",
                            "SpellTiles(Spells,Start)", "LT + RB / 2", "LT + LB / 1",
                            "CombatGauges::Vitals(", "CombatGauges::Weapon(", "S.Freight.MetresToExit()",
                            "Page.RailCue();", "S.Street.Bearing(I,Here)", "INCOMING"),
        "OutlandsPilot.inl": ("FiringLane(F,Goal,", "HarborRun shelter", "Run.BracedKills", "Run.Seconds+=Dt;",
                              "HarborRun wall abandon", "HarborRun wall A gap", "S.RailApproach", "CheckFace(F,Facing.Vector()).Low()",
                              "Run.Tries<2"),
        "OutlandsCamera.cpp": ("S.Rival.Block()", "FOutlands::Dodge(", "FOutlands::PetLane()", "FOutlands::RangedTarget("),
        "OutlandsPressure.cpp": ("Candidate.Build(", "Side.Alert=", "FBreadcrumbPath::Straight(", "void FOutlands::Steer("),
        "OutlandsFreight.inl": ("StartFreight(", "Load.Next", "Finish(false)", "Finish(true)"),
        "OutlandsDirector.cpp": ('#include "OutlandsRival.inl"', "RivalWatch(", "GuardShare("),
        "OutlandsRival.inl": ("Clock.Interrupt()", "FinishCrew(", "F.P->OutlandsRivals|="),
    }.items():
        content = source(filename)
        for hook in hooks:
            require(hook in content, f"{filename} missing {hook}")
    core = source("Field.cpp")
    require(core.index("Outlands.Plan(") < core.index("Outlands.Card(") <
            core.index("Outlands.Begin("), "wrong world binding order")
    require(core.index("Outlands.MapInput(") < core.index("Outlands.Traverse(") <
            core.index("Outlands.Move("), "wrong input order")


def replay(path: Path) -> None:
    text = path.read_text(encoding="utf-8-sig", errors="replace")
    require("FluxOutlands FAIL" not in text, "gameplay assertion in log")
    require(not re.search(r"Fatal error:|Assertion failed:|Ensure condition failed:", text),
            "engine error in log")
    done = re.search(r"FluxOutlands complete PASS checks=(\d+) sites=4 cleared=1 shores=2 Xbox=1 crews=1 camera=1 freight=1 flank=1 gauges=1", text)
    require(done is not None and int(done[1]) >= 143, "replay incomplete")
    marks = re.findall(r"FluxOutlands waymark ([^\r\n]*)", text)
    require(marks == ["full=24 spent=1 restored=0 ferry=6 isolated=1"],
            "waymark lost, duplicated or transferred to an unrelated deployment")
    cape = re.findall(r"FluxOutlands cape art=(\d+) casts=(\d+) seconds=([\d.]+) shield=([\d.]+)", text)
    require(len(cape)==1 and cape[0][:2]==("4","1") and 11<float(cape[0][2])<=12 and float(cape[0][3])>=.15,
            "Sun guard cast, timer or shield is missing")
    spells = re.findall(r"FluxOutlands spells left=(\d+) right=(\d+) mana=([\d.]+) after=([\d.]+) "
                        r"timers=([\d.]+)/([\d.]+)",text)
    require(len(spells)==1 and spells[0][:2]==("1","1"),"both starter spells must cast exactly once")
    start,after,left,right=map(float,spells[0][2:])
    require(0<=after<start and left>0 and right>left,"spell cooldowns or mana costs missing")
    rides = re.findall(r"FluxOutlands passenger site=(\d+) hero=(\d+) keel=(\d) joints=(\d+) clear=(\d)", text)
    require([tuple(map(int, row)) for row in rides] == [(13,48,0,19,1),(12,48,0,19,1),(27,0,1,19,1)],
            "missing operator, incorrect rig or obstructed view after travel")
    rank = re.search(r"FluxOutlands rank=3 classxp=(\d+) progress=([\d.]+) skill=1 echo=1", text)
    require(rank is not None and 143<int(rank[1])<253 and abs((int(rank[1])-143)/110-float(rank[2]))<.001,
            "rank bar must reflect the class XP received at the third rank")
    rails = re.findall(r"FluxOutlands rail type=(\d+) body=([\d.]+) aim=([\d.]+) clear=(\d) track=(\d)", text)
    require([(row[0],row[3],row[4]) for row in rails] == [("1","1","1"),("3","1","1"),("1","0","1")],
            "wrong gunner, skirmisher or tall-wall trajectory")
    for _,body,aim,clear,_ in rails:
        lift = float(aim)-float(body)
        require(20 < lift < 60 if clear=="1" else abs(lift)<.2, "shot misses the exposed point")
    radar=re.findall(r"FluxOutlands radar north=(\d) bold=(\d) compact=(\d) heading=(\d+) hazards=(\d+) "
                     r"legs=(\d+) tris=(\d+) clip=(\d)",text)
    require([row[:3] for row in radar]==[("0","0","0"),("1","0","0"),("1","1","1")],
            "missing or reordered map mode")
    for row in radar:
        heading,hazards,legs,triangles,clipped=map(int,row[3:])
        require(60<=heading<=70 and hazards>=1 and legs>=1 and triangles>=24 and clipped==1,
                "radar outside expected bounds")
    for milestone in ("connected launch district", "operator and shoulder", "atlas",
                      "local map", "walking route preview preserves field guidance", "Xbox rival route preview",
                      "frontal protection only", "vault landing",
                      "guardian clear of scenery", "field body, weapon and materials",
                      "guardian phases", "district remains explorable",
                      "class mastery near third rank", "guardian awards class promotion and two point types",
                      "reject changed class finish dye and fallen rig", "gate retains operator rig and sightline",
                      "class promotion survives crossing once", "fast travel reuses healthy rig",
                      "operator change invalidates travel rig", "reset releases prior actor and equips Vega",
                      "class promotion expires without duplicate XP", "ferry retains Vega rig and sightline",
                      "reset releases hidden ferry actor", "crossing requires consent", "safe backtracking",
                      "travel pass cannot replay or cross profiles slots and regions",
                      "waymark keeps one full charge through east gate", "Xbox heal spends charge on shelter",
                      "fast travel never restores spent waymark", "boss credits six waymark marks",
                      "ferry transfers partial charge unchanged", "fresh deployment clears waymark charge",
                      "no cape action on a plain outfit", "equip sun guard and invalidate the previous outfit",
                      "equipped cape shows its hold gesture", "Xbox tap evades without consuming the cape",
                      "Xbox hold begins a cape gesture", "Xbox hold casts sun guard and shows live recovery",
                      "change recovering cape", "changed cape retains the cooldown", "unequip removes the cape cue",
                      "Xbox LT shows both spells in cover", "release LT restores support controls in cover",
                      "starter pair and visible spell target", "displayed costs match the spellbook",
                      "empty mana dims both spells", "Xbox LT LB spends mana on lightning only",
                      "Xbox LT RB adds fireball and keeps separate timers",
                      "release LT restores heal and nova after both casts",
                      "Xbox trigger to Stormreach", "Xbox board ferry",
                      "opposite ferry and retained waypoint", "Xbox hold changes perspective",
                      "Xbox optional rival marker", "rival tracking",
                      "captain and escort at restored site", "Xbox cover blocks rival signal",
                      "jam holds timer and cracks shield", "secured cargo keeps dock and wave",
                      "rival save in memory", "rival claim restored and shared with neighbors",
                      "no duplicate rival payout", "swept shoulder in tight space",
                      "blocked vault retains cover", "disconnect ignores release and turn",
                      "Xbox shoulder aim in tight space", "deliberate stick pull exits cover",
                      "Xbox quick turn keeps true shot path", "Xbox stops on neutral",
                      "Faro assists on first deployment", "Xbox side entry", "restored service without new blockers",
                      "Xbox adjoining rails without gap protection", "open lane releases cover",
                      "home patrol exemption", "optional freight on a connected street", "Xbox selects guarded cache",
                      "Xbox commissions cargo patrol", "moving guard follows street", "moving cargo and trackable escape",
                      "escaped cargo leaves regular cache", "unclaimed freight can be replayed", "second cargo intercept",
                      "cargo returns to original cache", "bonus cargo paid once", "normal and bonus cache claims restored",
                      "cache cannot be farmed", "cover flank gives warning", "flank respects warning interval",
                      "flank uses walkable side lane", "leaving cover cancels flank", "cargo shows time and route left",
                      "visible health and shield loss", "last fifth warning", "Xbox reload progress",
                      "loss history expires and magazine fills", "neutral dodge retreats from cover",
                      "boxed dodge chooses open side", "aimed retreat restores ordinary dodge",
                      "Xbox aimed cover before dodge", "Xbox neutral B retreats while aimed",
                      "Xbox aimed cover against bulkhead", "Xbox neutral B sidesteps blocked retreat",
                      "follow radar routes to marked crossing", "north radar rotates player and cone",
                      "compact bold radar keeps hazards", "radar pauses under region chart",
                      "paused preview leaves street route untouched", "radar returns to marked crossing",
                      "low cover hides a tucked chest", "peek leaves melee targeting unchanged",
                      "gunner fires at exposed chest above rail", "Xbox release ducks under live shot",
                      "skirmisher fires at the same opening", "holding aim leaves the chest exposed",
                      "tall cover occludes the standing chest", "tall wall stops bolt and Xbox A releases",
                      "low wall approach on the landing street", "visible target offers a clear route to cover"):
        require("FluxOutlands PASS " + milestone in text, f"missing {milestone}")
    camera = re.search(r"FluxOutlands camera corner=([\d.]+)cm ads=([\d.]+)deg turn=([\d.]+)deg drift=([\d.]+)deg", text)
    require(camera is not None, "no camera report")
    radius, fov, yaw, drift = map(float, camera.groups())
    require(0 < radius < 230 and 25 < fov < 80 and 8 < yaw < 158 and drift < .2, "camera outside trial bounds")


def shots(folder: Path) -> None:
    sizes = set()
    distinct = set()
    for name in EXPECTED:
        path = folder / ("Outlands" + name + ".png")
        require(path.is_file(), f"missing screenshot {name}")
        with path.open("rb") as picture:
            header = picture.read(24)
        require(header.startswith(b"\x89PNG\r\n\x1a\n"), f"invalid PNG {name}")
        dimensions = struct.unpack(">II", header[16:24])
        require(min(dimensions) >= 320, f"invalid dimensions {name}")
        sizes.add(dimensions)
        distinct.add(hashlib.sha256(path.read_bytes()).digest())
    require(len(sizes) == 1, "screenshots changed resolution mid-run")
    require(len(distinct) == len(EXPECTED), "duplicate screenshot")


def gallery(field: Path, freight: Path) -> None:
    """Check the source guide against two unedited developer replays."""
    root = ROOT / "Previews"
    article = (root / "Outlands.md").read_text("utf-8")
    marked = re.findall(r"!\[[^\]]+\]\(([^)]+)\)",article)
    routes = ("03District","04Cover","05Guardian","07Arrival","10Landing","14Chase",
              "15Critical","17Follow","18North","20Incoming","23CapeCast","24Spells")
    lines = ("01Dock","05Ferry","06Storm","08Complete")
    expected = {"Outlands"+n+".png":field for n in routes}
    expected.update({"OutlandsLine"+n+".png":freight for n in lines})
    require(sorted(marked)==sorted(expected), "missing or repeated guide images")
    for name,folder in expected.items():
        reference = (folder/name).read_bytes()
        require(reference.startswith(b"\x89PNG\r\n\x1a\n") and
                (root/name).read_bytes()==reference, "guide image differs from capture "+name)
    print(f"Outlands gallery PASS | {len(expected)} exact captures")


def measure(folder: Path) -> None:
    """Check actual SDR gauge pixels at the reference layout. Requires Pillow."""
    from PIL import Image
    def picture(name):
        with Image.open(folder / ("Outlands" + name + ".png")) as pic:
            require(pic.width >= 960 and pic.height >= 540, "measure at 960x540 or larger")
            return pic.convert("RGB")
    def sample(pic, left, bottom, width, color):
        unit = min(pic.width / 1280, pic.height / 720)
        x = round(left * unit) + (pic.width if left < 0 else 0)
        y = pic.height - round(bottom * unit)
        n = round(width * unit)
        hits = sum(max(abs(a - b) for a,b in zip(pic.getpixel((x+i,y)),color)) < 18
                   for i in range(n))
        return hits/n
    normal, hurt, reload = map(picture, ("01Field", "15Critical", "16Reload"))
    green = sample(normal,42,75,291,(111,252,216))
    red = sample(hurt,42,75,291,(255,124,97))
    loss = sample(hurt,42,75,291,(255,196,97))
    shield = sample(hurt,42,84,291,(216,246,255))
    rounds = sample(hurt,-308,37,266,(255,199,95))
    cycling = sample(reload,-308,37,266,(114,230,255))
    mastery = sample(picture("07Arrival"),42,37,291,(111,252,216))
    require(.025<mastery<.98, "third rank class progress after crossing")
    # The center tray follows the horizontal midpoint on ultrawide displays.
    # The outer health / weapon gauges stay anchored to their own edges.
    def tray(name, x, y, span, rgb):
        pic=picture(name)
        center=pic.width/(2*min(pic.width/1280,pic.height/720))
        return sample(pic,center+x,y,span,rgb)
    signature = tray("01Field",147,77,141,(114,230,255))
    ready = tray("07Arrival",-276,80,191,(255,199,95))
    spent = tray("08Restored",-276,80,191,(255,199,95))
    ferry = tray("10Landing",-276,80,191,(114,230,255))
    equipped = tray("22CapeReady",-80,80,222,(111,252,216))
    cooldown = tray("23CapeCast",-80,80,222,(114,230,255))
    require(equipped>.95 and cooldown>.95, "equipped cape readiness or cooldown cue")
    mana = [tray(name,-276,80,191,(114,230,255)) for name in ("20Incoming","21Tuck","24Spells")]
    require(mana[0]>.95 and mana[1]<.05 and .25<mana[2]<.91,
            "spell tray must appear on LT, disappear on release and reflect spent mana")
    print(f"Outlands skills SDR PASS | cape {equipped:.1%} | recovery {cooldown:.1%} | mana after both casts {mana[2]:.1%}")
    require(signature>.95 and ready>.95 and spent<.05 and .21<ferry<.29,
            "signature or Waymark progress on first entry, crossing or ferry")
    print(f"Outlands abilities SDR PASS | signature {signature:.1%} | ready {ready:.1%} | spent {spent:.1%} | ferry {ferry:.1%}")
    require(green>.95 and .02<red<.32, "critical health indicator")
    require(.04<loss<.48 and .05<shield<.19, "damage and shield history")
    require(.01<rounds<.22 and .05<cycling<.95, "last-fifth indicator and reload progress")
    require(sample(reload,42,75,291,(255,196,97))<.015, "stale loss history")
    print("Outlands SDR PASS |", *(f"{k} {v:.1%}" for k,v in
          zip(("HP","loss","shield","ammo","reload","mastery"),(red,loss,shield,rounds,cycling,mastery))))
    # Read the inset only. Do not count the view heading or any text
    # outside the clipped map. A fresh blast and eastbound travel are
    # held across the three captures while map preferences change.
    def inset(pic):
        unit=min(pic.width/1280,pic.height/720)
        x=pic.width-114*unit
        return pic.crop((round(x-77*unit),round(52*unit),round(x+77*unit),round(182*unit)))
    def signals(box):
        amber,cyan=0,0
        pixels = box.get_flattened_data() if hasattr(box,"get_flattened_data") else box.getdata()
        for r,g,b in pixels:
            amber+=int(r>207 and g>114 and g<213 and b+39<g)
            cyan+=int(g>198 and b>168 and r+38<g)
        return amber,cyan
    from PIL import ImageChops
    following,fixed,compact=[inset(picture(name)) for name in ("17Follow","18North","19Compact")]
    colors=[signals(box) for box in (following,fixed,compact)]
    area=following.width*following.height
    require(all(warm>area*.0009 and cool>area*.002 for warm,cool in colors),
            "radar hazard or route missing")
    def changed(left,right):
        hist=ImageChops.difference(left,right).convert("L").histogram()
        return sum(hist[16:])/area
    turn,bold=changed(following,fixed),changed(fixed,compact)
    require(turn>.03 and bold>.025,"inset did not respond to rotation or contrast")
    print(f"Outlands radar SDR PASS | rotated {turn:.1%} | compact bold {bold:.1%} | hazard, route pixels {colors}")
    def response(name):
        pic = picture(name)
        scale = min(pic.width/1280,pic.height/720)
        x,y = pic.width*.5,pic.height
        box = pic.crop((round(x-178*scale),round(y-125*scale),round(x+178*scale),round(y-105*scale)))
        return tuple(value/(box.width*box.height) for value in signals(box))
    warning,block = response("20Incoming"),response("21Tuck")
    require(warning[0] > .015 and warning[0] > warning[1]*2 and block[1] > .015 and block[1] > block[0]*2,
            "missing rail warning or block feedback")
    print(f"Outlands cover SDR PASS | warning {warning[0]:.1%} | block {block[1]:.1%}")


def main() -> None:
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--log", type=Path)
    cli.add_argument("--shots", type=Path)
    cli.add_argument("--gallery", type=Path, metavar="LINE_SHOTS",
                     help="use --shots and the supplied freight folder to verify the published images")
    cli.add_argument("--measure",action="store_true",help="verify HUD gauges, radar and cover feedback (SDR captures, Pillow)")
    args = cli.parse_args()
    if args.measure and not args.shots:
        cli.error("--measure requires --shots")
    if args.gallery and not args.shots:
        cli.error("--gallery requires --shots")
    body, guns = assets()
    integration()
    print(f"Outlands source PASS | {body} operator/prop meshes | {guns} weapon keys")
    if args.log:
        replay(args.log)
        print("Outlands replay PASS")
    if args.shots:
        shots(args.shots)
        print(f"Outlands captures PASS | {len(EXPECTED)} PNGs")
        if args.measure:
            measure(args.shots)
        if args.gallery:
            gallery(args.shots,args.gallery)


if __name__ == "__main__":
    main()
