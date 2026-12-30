"""Build the offline First Sector class finder from verified opening runs.

    python -B Rounds/OpeningGuide.py
    python -B Rounds/OpeningGuide.py --data Saved/Release13/StudyLab/Draft.json --out Saved/Release13/StudyUI/FirstSector.html

Use the same page beside Classes.html and CrewMedia/ in either installation.
Draft results stay inside Saved. No editor, web server or network is required.
"""
import argparse
import base64
import io
import json
import os
from pathlib import Path
import re
import tempfile

from PIL import Image

from OpeningStudy import planner, validate
from ReleaseChecks import check


ROOT = Path(__file__).resolve().parents[1]
PREVIEWS = ROOT / "Previews"
DEFAULT = PREVIEWS / "FirstSector.html"
DATA = Path(__file__).with_name("OpeningStudy.json")
TEMPLATE = Path(__file__).with_name("OpeningGuide.html.in")


def portrait(name):
    """Pack the original operator art at native resolution, preserving alpha."""
    check(re.fullmatch(r"[A-Z]+", name), "invalid pilot name")
    path = ROOT / "Content" / "Portraits" / (name.title() + ".png")
    encoded = io.BytesIO()
    with Image.open(path) as image:
        check(image.format == "PNG" and min(image.size) >= 600, f"missing portrait detail for {name}")
        image.save(encoded, format="WEBP", quality=88, method=3)
    return "data:image/webp;base64," + base64.b64encode(encoded.getvalue()).decode("ascii")


def symbols():
    """Reuse the planner's class crests and exact path icons, without scripts or links."""
    source = (PREVIEWS / "Classes.html").read_text(encoding="utf-8")
    found = re.findall(r'<symbol id="((?:crest|power)\d+)" viewBox="0 0 128 128">(.*?)</symbol>', source, re.S)
    expected = {f"crest{i}" for i in range(96)} | {f"power{i}" for i in range(288)}
    check(len(found) == len(expected) and {key for key, _ in found} == expected, "missing class art")
    # The native exporter emits only closed, filled polygons.
    polygons = re.compile(r'(?:\s*<polygon fill="#[\dA-Fa-f]{6}" stroke="#[\dA-Fa-f]{6}" '
                          r'stroke-width="[\d.]+" stroke-linejoin="round" paint-order="stroke" '
                          r'points="[-\d., ]+"/>)+\s*')
    result = []
    for key, shape in found:
        check(polygons.fullmatch(shape), "unsupported class art " + key)
        result.append(f'<symbol id="{key}" viewBox="0 0 128 128">{shape}</symbol>')
    return "\n".join(result)


def load_catalog():
    """Only ship the fields needed for a first skill and one compatible gear example."""
    crew = planner("Crew.html", "const crew=")
    data = planner("Classes.html", "const data=")
    check(len(crew) == 48 and len(data["roles"]) == 96, "incomplete build catalog")
    check(data["levels"][0]["paths"] == ["0"*i + "1" + "0"*(17-i) for i in range(3)],
          "first skill order changed")
    for i in range(len(crew)):
        clip = PREVIEWS / "CrewMedia" / f"pilot{i:02}.mp4"
        check(clip.is_file() and clip.stat().st_size > 2400, f"missing operator clip {clip.name}")
    classes = []
    for role in data["roles"]:
        kit = role["kit"]
        check(re.fullmatch(r"#[\da-fA-F]{6}", role["color"]), "invalid class accent")
        classes.append(dict(
            style=role["style"], summary=role["summary"], color=role["color"],
            gear=[kit["guns"][0], kit["melee"][0], kit["plate"], kit["spells"][0]],
            lanes=[dict(name=lane["name"], first=role["nodes"][k]["name"], tone=lane["cast"]["tone"])
                   for k, lane in enumerate(role["lanes"])],
        ))
    return dict(classes=classes, powers=[c["power"] for c in crew]), [portrait(c["name"]) for c in crew]


def embed(value):
    # JSON script bodies are raw text. In particular, never allow an end tag.
    return json.dumps(value, separators=(",", ":"), allow_nan=False).replace("<", r"\u003c")


def render(payload):
    validate(payload)
    rows = payload["rows"]
    check(len(rows) == 288 and (payload["draft"] or all(r["metrics"] for r in rows)),
          "publish only complete opening runs")
    catalog, portraits = load_catalog()
    html = TEMPLATE.read_text(encoding="utf-8")
    for key, replacement in (("SYMBOLS", symbols()), ("PORTRAITS", embed(portraits)),
                             ("CATALOG", embed(catalog)), ("STUDY", embed(payload))):
        marker = "@@" + key + "@@"
        check(html.count(marker) == 1, "missing template marker " + key)
        html = html.replace(marker, replacement)
    check(len(set(portraits)) == 48 and html.rstrip().endswith("</html>"), "incomplete opening guide")
    return html


def publish(path, payload):
    target = path.resolve()
    check(not path.is_symlink() and target.suffix.lower() == ".html", "choose an HTML output file")
    if payload["draft"]:
        check(target.is_relative_to((ROOT / "Saved").resolve()), "drafts must stay inside Saved")
    page = render(payload).encode("utf-8")
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=target.parent, prefix=target.name + ".", delete=False) as f:
        stage = Path(f.name)
        try:
            f.write(page)
            f.flush()
            os.fsync(f.fileno())
            f.close()
            check(stage.read_bytes() == page, "incomplete staged page")
            stage.replace(target)
        finally:
            stage.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, default=DATA)
    parser.add_argument("--out", type=Path, default=DEFAULT)
    args = parser.parse_args()
    try:
        payload = json.loads(args.data.read_text(encoding="utf-8-sig"))
        publish(args.out, payload)
    except (ValueError, OSError, LookupError, TypeError) as error:
        parser.error(str(error))
    count = sum(row["metrics"] is not None for row in payload["rows"])
    print("DRAFT" if payload["draft"] else "PASS", f"First Sector | {count}/288 results | {args.out}")


if __name__ == "__main__":
    main()
