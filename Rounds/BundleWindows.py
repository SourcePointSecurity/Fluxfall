"""Bundle a verified Windows Shipping folder. Run after PackageWindows.ps1."""
from pathlib import Path, PurePosixPath
from urllib.parse import unquote
from zipfile import ZipFile, ZIP_DEFLATED
import argparse, hashlib, re, shutil
from StartBook import build, player, INSTRUCTIONS, PLANNERS

ROOT = Path(__file__).resolve().parents[1]
from Editions import EDITION, VERSION
NAME = 'Fluxfall-'+VERSION
SHIP = "Flux/Binaries/Win64/Flux-Win64-Shipping.exe"
PAK = "Flux/Content/Paks/Flux-Windows.pak"
MANIFEST = "Handbook/Files.sha256"
BLOCK = 1024 * 1024
SKIP = {'.log','.sav','.pdb','.dmp','.bak','.pyc','.tmp','.obj','.part'}
QUICKSTART = rf"""FLUXFALL    /    {VERSION}

1. Extract the complete ZIP to a new folder. Keep Engine and Flux beside Flux.exe.
2. Open Flux.exe. The title lists all three modes.
   Select Campaign, PvE Expedition or Endless Swarm with the arrow keys or D-pad.
   Press A or Enter, then choose a slot. Slot 01 continues your old save.
   Each mode has ten independent slots. Use B or Esc to go back.
   X / Delete opens the delete prompt on an occupied slot. A / Enter cancels.
   Check the slot name before pressing X / Delete again to confirm.
3. Select an operator with the left stick, LB / RB or left and right.
4. Press A or Space to start or resume. Press X or T for the practice range.
   In Expedition, choose a route at the junction and press A or Enter.

CONTROLLER AND EXIT
Click the right stick (R3) or press I on the title to toggle Invert Y.
View / O opens settings. Open Controller Lab with RB / E. Press L3 / C to
measure stick drift. Rest both sticks and confirm with A or Enter to apply.
If the controller disconnects mid-fight, allow it to reconnect. Release A
and the triggers, then press A to resume, or press Enter for keyboard play.
At the title choose Exit Game, then Save & exit. B / Esc opens the same prompt.

Open Start Here.html in your browser for controls, operator cards and searchable
guides. Choose Plan a keep for your next Warden and Prizewind rewards. The six
offline planners are in Handbook. No web connection is needed.

FIRST FIGHT
Move with the left stick or WASD. Turn with the right stick or the mouse.
Hold LT or right mouse to aim. When steady, use L3, T or the wheel to zoom.
Fire with RT or left click. Reload with X or R.
Release LT before using LB for Heal or RB for Nova. Use E / F on the keyboard.
Hold LT and tap LB or RB to cast spells. Use 1 / 2 on the keyboard.
Use D-pad down or Z for your operator power. Give it time to recharge.
Hold LT and tap D-pad up, or press G, to choose your spells.
Open the map with D-pad right or M. Use Menu or Tab to view your weapons.
Open Control Room with View or O. Try X or R there for Audio & Display.

SKILLS AND REWARDS
D-pad up / K opens Skills. Use LT / U for the Build room, RT / P for Pets.
Y / C calls a partner from Pets. L3 / T compares two-branch builds.
Inspect a training path before committing with RT / P in the Build room.
At an unsigned Expedition contract, Menu / M opens the Route Atlas.
From the Atlas use RT / H for Trip finder and R3 / T for Warden crests.

YOUR SAVE
Windows keeps all three sets of checkpoints in %LOCALAPPDATA%\Flux\Saved\SaveGames.
Before upgrading, close the game and back up the entire SaveGames folder.
Do not mix saves from two campaigns. See the Progress and saves section
in the field manual for recovery and for campaigns made in Unreal Editor.

WINDOWS
Requires Windows x64 and a DirectX 12 device with Shader Model 6.
The Visual C++ runtime installer is in Engine\Extras\Redist\en-us.
If a file is missing, extract the entire ZIP again to a new, short folder.
"""

def require(condition, message):
    if not condition:
        raise ValueError(message)

def hash_stream(f):
    h = hashlib.sha256()
    for chunk in iter(lambda: f.read(BLOCK), b''):
        h.update(chunk)
    return h.hexdigest()

def digest(p):
    with p.open('rb') as f:
        return hash_stream(f)

def collect(folder):
    base = folder.resolve()
    files = {}
    aliases = set()
    for f in sorted(folder.rglob('*')):
        require(not f.is_symlink() and f.resolve().is_relative_to(base), str(f))
        if not f.is_file():
            continue
        key = f.relative_to(folder).as_posix()
        path = PurePosixPath(key)
        require(path.suffix.lower() not in SKIP and not any(
            k.lower() in {'saved','savegames','__pycache__','.git','intermediate'} for k in path.parts
        ), f'Unwanted deployment file {key}')
        require(key.casefold() not in aliases, f'Duplicate path {key}')
        require(not any(c in key for c in '\r\n:'), f'Unexpected filename {key}')
        files[key] = f
        aliases.add(key.casefold())
    return files

def guides(root, folder):
    dest = folder / 'Handbook'
    dest.mkdir(parents=True, exist_ok=True)
    for _, name, _ in INSTRUCTIONS:
        page = name + '.md'
        body = player(page, (root / page).read_text(encoding='utf-8-sig'))
        # The HTML handbook embeds a curated gallery. The original frame sets
        # and development notes are distributed with the source archive.
        body = re.sub(r'\[[^\]\n]+\]\(Previews/'+re.escape(page)+r'\)',
                      '[Browse the game gallery](Start%20Here.html#gallery)', body)
        body = body.replace('](Start%20Here.html', '](../Start%20Here.html')
        (dest / page).write_text(body, encoding='utf8')
    for name in PLANNERS:
        shutil.copyfile(root / 'Previews' / (name + '.html'), dest / (name + '.html'))
    build(root, folder / 'Start Here.html', True)
    (folder / 'Start Here.txt').write_text(QUICKSTART, encoding='utf8')
    for page in dest.glob('*.md'):
        for k in re.findall(r'\]\(([^)]+)\)', page.read_text(encoding='utf-8-sig')):
            if k.startswith(('http:', 'https:', '#', 'mailto:')):
                continue
            resolved = (page.parent / unquote(k.split('#')[0])).resolve()
            require(resolved.is_relative_to(folder.resolve()) and resolved.is_file(), f'{page.name} -> {k}')
    for page in dest.glob('*.html'):
        for target in re.findall(r'href=["\']([^"\']+\.html)(?:#[^"\']*)?["\']', page.read_text(encoding='utf-8-sig')):
            link = (dest / unquote(target)).resolve()
            require(link.is_relative_to(dest.resolve()) and link.is_file(), f'{page.name} -> {target}')

def check_target(folder):
    for name in ['Flux.exe', SHIP, PAK, 'Engine/Extras/Redist/en-us/vc_redist.x64.exe', 'NOTICES.txt']:
        require((folder / name).is_file(), f'Missing {name}')
    require(SHIP.replace('/','\\').encode('utf-16le') in (folder / 'Flux.exe').read_bytes(),
            'Launcher does not point to Shipping')

def archive(folder, out):
    check_target(folder)
    files = collect(folder)
    hashes = {k:digest(v) for k,v in files.items() if k != MANIFEST}
    table = ''.join(f'{h}  {k}\n' for k,h in hashes.items()).encode('utf8')
    index = folder / MANIFEST
    index.write_bytes(table)
    files[MANIFEST] = index
    hashes[MANIFEST] = digest(index)
    temp = out.with_suffix('.zip.part')
    with ZipFile(temp,'w',ZIP_DEFLATED,compresslevel=3) as z:
        for k, file in files.items():
            z.write(file,NAME+'/'+k)
    with ZipFile(temp) as z:
        require(z.namelist()==[NAME+'/'+k for k in files], 'Unexpected Windows archive paths')
        for k, signature in hashes.items():
            with z.open(NAME+'/'+k) as f:
                require(hash_stream(f)==signature, f'Bytes changed while archiving {k}')
        require(z.read(NAME+'/'+MANIFEST)==table, 'Installed checksums missing')
    temp.replace(out)
    final = digest(out)
    Path(str(out)+'.sha256').write_text(final+'  '+out.name+'\n',encoding='ascii')
    print(len(files),'files checked by name, CRC and SHA-256',out.stat().st_size,'bytes')
    print(final)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--folder', type=Path, default=ROOT/'Releases'/EDITION/'Windows')
    parser.add_argument('--out', type=Path, default=ROOT/(NAME+'-Windows-x64.zip'))
    opt=parser.parse_args()
    folder=opt.folder.resolve()
    out=opt.out.resolve()
    require(out.suffix.lower()=='.zip' and not out.is_relative_to(folder),'Choose a ZIP outside the deployment folder')
    check_target(folder)
    collect(folder)
    guides(ROOT, folder)
    archive(folder, out)

