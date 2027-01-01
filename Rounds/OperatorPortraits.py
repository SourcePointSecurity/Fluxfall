"""Use the field roster's native portrait files in the offline playbooks."""
import base64
import io
from pathlib import Path
import re

from PIL import Image, ImageChops


def roster_art(root, names):
    root = Path(root)
    panel = (root / "Source/Flux/CrewPanel.cpp").read_text(encoding="utf-8-sig")
    declaration = panel.split("UTexture2D* Picture(", 1)[1].split("Files[]={", 1)[1].split("};", 1)[0]
    files = re.findall(r'TEXT\("([A-Za-z0-9_]+\.png)"\)', declaration)
    names = list(names)
    if len(names) != 60 or len(set(names)) != 60 or len(files) != len(names):
        raise ValueError("Expected the complete 60-operator portrait table")
    directory = root / "Content/Portraits"
    installed = {p.name for p in directory.iterdir() if p.is_file()}
    result = {}
    for index, (name, filename) in enumerate(zip(names, files)):
        expected = ("Keel" if index < 12 else "") + name.title() + ".png"
        if not re.fullmatch("[A-Z]+", name) or filename != expected or filename not in installed:
            raise ValueError(f"Portrait {index + 1} must resolve to {expected}")
        result[name] = directory / filename
    return result


def portrait(path):
    """Encode the original framing and alpha once for a self-contained page."""
    encoded = io.BytesIO()
    with Image.open(path) as image:
        if image.format != "PNG" or min(image.size) < 600 or "A" not in image.getbands():
            raise ValueError(f"Invalid operator portrait {path.name}")
        image.save(encoded, format="WEBP", quality=88, method=3)
    return "data:image/webp;base64," + base64.b64encode(encoded.getvalue()).decode("ascii")


def verify_portrait(path, embedded):
    """Compare the decoded silhouette against the native transparent image."""
    tag = "data:image/webp;base64,"
    if not embedded.startswith(tag):
        raise ValueError(f"Missing inline portrait for {path.name}")
    data = base64.b64decode(embedded[len(tag):], validate=True)
    with Image.open(path) as native, Image.open(io.BytesIO(data)) as page:
        if (page.format != "WEBP" or page.size != native.size or "A" not in page.getbands()
                or ImageChops.difference(native.getchannel("A"), page.getchannel("A")).getbbox()):
            raise ValueError(f"Portrait mismatch for {path.name}")
