"""Bundle a verified Windows Shipping folder. Run after PackageWindows.ps1."""
from pathlib import Path, PurePosixPath
from urllib.parse import unquote
from zipfile import ZipFile, ZIP_DEFLATED
import argparse, hashlib, re, shutil
from StartBook import build, player, INSTRUCTIONS, PLANNERS

ROOT = Path(__file__).resolve().parents[1]
from Editions import EDITION, VERSION
from ClassFilms import delivery_files
NAME = 'Fluxfall-'+VERSION
SHIP = "Flux/Binaries/Win64/Flux-Win64-Shipping.exe"
PAK = "Flux/Content/Paks/Flux-Windows.pak"
MANIFEST = "Handbook/Files.sha256"
BLOCK = 1024 * 1024
SKIP = {'.log','.sav','.pdb','.dmp','.bak','.pyc','.tmp','.obj','.part'}
QUICKSTART = rf"""FLUXFALL    /    {VERSION}

START A GAME
1. Extract the full ZIP to a new folder. Keep Engine and Flux beside Flux.exe.
   Open Flux.exe. Use the D-pad or arrow keys to choose Campaign, PvE Expedition,
   Endless Swarm, Outlands or Lifeline. Press A or Enter.
2. Choose one of ten slots per mode. The three original modes keep your slots.
   Press A or Enter to select. Press B or Esc to go back to mode select.
   On an occupied slot, X / Delete opens the deletion prompt. A / Enter cancels.
   Check the slot name before pressing X / Delete again to confirm deletion.
3. Pick an operator with the left stick, LB / RB or the left and right arrows.
   Press A or Space to deploy. Keep RT released while browsing. Pulling it
   also deploys. In Expedition, choose a route at the junction and press
   A or Enter.

Buttons below list controller / keyboard. L3 and R3 mean click the left or
right stick. Menu is the Start button.

OUTLANDS
Light three lamps, then stand on the pad at Compass Dock until the warning.
Defeat two waves and the guardian to unlock Aurora Post and Cinder Sound.
You can explore through a blue arch earlier. Press A / Space at a wall to
take cover. Aim to peek, release to tuck in. Tap A / Space while moving
forward to vault. From cover, release aim and fire, point at a nearby wall
and tap B / Ctrl to roll across a clear gap. Release LT and open the map
with D-pad right / M. Track a district and confirm at a crossing.
On the map press View / H to train Slipstream, Breakwater or Arc Lamp.
Press L3 / G on the region map to sail between reaches after a victory.

CAMERA IN OUTLANDS AND LIFELINE
In third person, tap X while aiming or hit Left Alt to switch shoulders.
Hold LT + X or press F6 to change between first and third person.

LIFELINE
Fight alongside three allies. Hold LT and tap View, or tap Y on the keyboard,
to send a team ping. This clears individual orders. Release LT first if you
want View to open the Control Room instead. On the ground, hold
LT + View or hold Y on the keyboard to open the radio. Choose an order with
the right stick or mouse and release to issue it. B / Esc cancels.
Stay near an injured ally to revive them. Complete both jobs, rescue the crew,
escort the tender and take down the Warden. Keep yourself and the tender in
the windlift ring. Your loose cargo only counts if you make it out on the lift.

PRACTICE
At mode select, X / T opens the Practice Range with a loan kit. To train
with a copy of a saved build, press Y / R, choose a slot and press A / Enter.
At the range desk, browse weapons with LB and RB or Q and E. Pick a lane
with up and down. Use left and right to set distance where available.
At this desk, Menu / C opens Class Lab. With a loan kit, R3 / G opens
Spell Garden. Press A / Enter to begin a drill.
On the range, release LT and press D-pad right / M to reopen the desk.
At the desk, View / Backspace leaves the range.

For a boss duel, press Y / G at operator selection. From Gauntlet Skills,
press B, X, then Y on the controller or Esc, R, then C on the keyboard.
Pick a boss with up / down and a form with left / right. R3 / H plays its film.
Press A / Enter to fight. The Gauntlet uses a separate loan kit.

CONTROLLER AND EXIT
At mode select, R3 / I toggles Invert Y. View / O opens the Control Room.
Press RB / E for Controller Lab, then L3 / C to measure stick drift.
Rest both sticks. Press A / Enter to apply the result.
After a disconnect, let the pad reconnect, release A and both triggers,
then tap A to resume. Press Enter to continue with the keyboard.
From the Armory, View / Backspace returns to the title. At mode select,
press B / Esc to open the exit prompt, then A / Enter for Save & exit.

MINIMAP AND ROUTES
The top-right minimap rotates with your aim by default. Open the Control Room
with View / O, then press X / R for Audio & display.
  R3 / N switches between rotating and north up.
  L3 / H toggles Bold map for larger, higher-contrast enemy markers.
Use either setting or both. Press A / Enter to apply or B / Esc to cancel.
In combat, release LT and press D-pad right / M for the full map.
On an ordinary district map, R3 / N cycles available climbs. L3 / T clears
a climb pin or cycles routes. Outlands and Lifeline have their own maps.
At an unsigned Expedition contract, Menu / M opens the Route Atlas.
From the Atlas, RT / H opens Trip finder and R3 / T opens Warden crests.

FIRST FIGHT
Move with the left stick or WASD. Look with the right stick or mouse.
Hold LT or right mouse to aim. When steady, use L3, T or the wheel to zoom.
Fire with RT or left click. Reload with X / R. Tap Y / Q to cycle weapons.
Press R3 / X for melee with the default layout. Use Menu / Tab for the Armory.
Release LT for Heal (LB / E) or Nova (RB / F). Use D-pad down / Z for your
operator power. Hold LT and tap LB or RB to cast spells, or press 1 or 2.
Hold LT and tap D-pad up, or press G, to choose spells.
Hold LT and tap Y, or press 3, to cast your class signature. To use a trained
path, release LT and hold Y while tapping LB, X or RB. On the keyboard,
press 4, 5 or 6.

SKILLS AND GEAR
Release LT before opening Skills (D-pad up / K) or Crew (D-pad left / H).
From Skills, use LT / U for the Build room or RT / P for Pets.
In the Build room, preview a path and press RT / P to apply your changes.
In Pets, Y / C calls or dismisses the selected pet. L3 / T compares pet builds.
In Crew, press L3 / O for Armor. On the Armor list,
R3 / I opens the full-body fitting. RT / G opens the Armor Shop from the list.
In the shop, rotate with the right stick or drag. R3 / Z toggles a close-up.

CLASS PREVIEWS
At mode select, press L3 / L for Field Guide and find Class powers. To edit a
class, press Menu / C at operator selection or Y / C in the Armory or Skills.
Press A / Enter to open a tree. On a skill, A / Enter adds it to your draft.
Press Menu / F to apply your changes and equip the class.

In Class powers or a class tree, hold Y and tap LB, X or RB to preview a path.
On the keyboard, press 4, 5 or 6. In the tree, L3 / J previews the highlighted
skill. B / Esc closes a preview without spending points.
  During a path or skill preview, use up and down to compare 11 skills.
  Switch forms with LT and RT or Q and E. R3 / P returns to the path action.
  View / 3 shows the signature. Pick a path again to compare skills.
  RB / V pauses at the recorded effect. Menu / K cycles normal, half and
  quarter speed. Move the right stick left or right to seek. At quarter speed,
  D-pad left / right steps one frame.

OFFLINE GUIDES
Open Start Here.html for controls, operator cards and searchable guides.
Choose Plan your next keep for Warden and Prizewind rewards. Use the
Planning tools section to try builds offline. In Handbook/Classes.html,
press 4, 5 or 6 to watch a class action.
Release Notes.html shows the new abilities in action. For Expedition builds
and gear suggestions, open PvE/Playbook.html.
  Handbook/FirstSector.html compares 360 runs across the three original modes.
  Handbook/Bearings.html has 12 minimap drills. In the drills, use D-pad up
  or N to switch views.
  Handbook/Highlights/Skystep.html shows two slow-motion jump lessons.
  Open Handbook/Highlights/DeckDrill.html to practice Xbox combinations.
  Handbook/Wardens.html lets you study a boss and try a drill.
  Handbook/LifelineBriefing.html previews the 120 stages and veteran circuit.
  Handbook/ShoreChart.html maps 100 Outlands districts and ten ferries.
  In Handbook/Partners.html, press R3 / J to watch a pet assist.
Keep ClassesMedia, CrewMedia, PartnerMedia and WardenMedia beside the pages.

YOUR SAVE
Find your saves in %LOCALAPPDATA%\Flux\Saved\SaveGames.
Before upgrading, close the game and back up the entire SaveGames folder.
Open Handbook/Checkpoint.html to make and verify a ZIP of selected checkpoints.
It runs offline and leaves the files you select untouched.
Do not mix saves from two campaigns. See Progress and saves in the field manual
for recovery and for campaigns made in Unreal Editor.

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

def planner_payload(src):
    """Windows keeps the curated gallery in Start Here beside the handbook."""
    body=src.read_bytes()
    if src.name=='Armorer.html':
        key=b'href="Gallery.html"'
        require(body.count(key)==1,'Unexpected Armorer gallery navigation')
        body=body.replace(key,b'href="../Start%20Here.html#gallery"')
    return body


def guides(root, folder):
    from BundleSource import project_file
    dest = folder / 'Handbook'
    dest.mkdir(parents=True, exist_ok=True)
    for _, name, _ in INSTRUCTIONS:
        page = name + '.md'
        body = player(page, project_file(root, page).read_text(encoding='utf-8-sig'))
        # The HTML handbook embeds a curated gallery. The original frame sets
        # and development notes are distributed with the source archive.
        body = re.sub(r'\[[^\]\n]+\]\(Previews/'+re.escape(page)+r'\)',
                      '[Browse the game gallery](Start%20Here.html#gallery)', body)
        body = body.replace('](Start%20Here.html', '](../Start%20Here.html')
        # Start Here embeds each chapter illustration. The Markdown copy
        # also needs the matching PNG beside it at its original relative URL.
        illustration = 'Previews/' + name + '.png'
        if '](' + illustration + ')' in body:
            picture = dest / illustration
            require(picture.resolve().is_relative_to(dest.resolve()), 'Illustration outside handbook')
            picture.parent.mkdir(exist_ok=True)
            shutil.copyfile(root / illustration, picture)
        (dest / page).write_text(body, encoding='utf8')
    for name in PLANNERS:
        src=root/'Previews'/(name+'.html')
        target=dest/src.name
        target.write_bytes(planner_payload(src))
    # This viewer accompanies the planners and links to the same clips.
    for page in ('FirstSector.html','Checkpoint.html','Bearings.html'):
        shutil.copyfile(root/'Previews'/page,dest/page)
    movie_dest=dest/'ClassesMedia'
    movie_dest.mkdir(exist_ok=True)
    for clip in delivery_files(root/'Previews'/'ClassesMedia', root):
        shutil.copyfile(clip,movie_dest/clip.name)
    delivery_files(movie_dest, root)
    from PilotFilms import operator_files
    crew_dest=dest/'CrewMedia'
    crew_dest.mkdir(exist_ok=True)
    for clip in operator_files(root/'Previews'/'CrewMedia',root):
        shutil.copyfile(clip,crew_dest/clip.name)
    operator_files(crew_dest,root)
    from PartnerFilms import partner_files
    partner_dest=dest/'PartnerMedia'
    partner_dest.mkdir(exist_ok=True)
    for clip in partner_files(root/'Previews'/'PartnerMedia',root):
        shutil.copyfile(clip,partner_dest/clip.name)
    partner_files(partner_dest,root)
    from WardenFilms import warden_files
    warden_dest=dest/'WardenMedia'
    warden_dest.mkdir(exist_ok=True)
    for clip in warden_files(root/'Previews'/'WardenMedia',root):
        shutil.copyfile(clip,warden_dest/clip.name)
    warden_files(warden_dest,root)
    from FarShoreNotes import build as make_notes
    make_notes(root,folder/'Release Notes.html',windows=True)
    require((folder/'Release Notes.html').is_file(),'Missing release notes')
    from ExpeditionBook import build as make_playbook
    playbook=folder/'PvE'/'Playbook.html'
    playbook.parent.mkdir(exist_ok=True)
    make_playbook(root,playbook,windows=True)
    require(playbook.is_file(),'Missing Expedition playbook')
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
            start=link==(folder/'Start Here.html').resolve()
            require((start or link.is_relative_to(dest.resolve())) and link.is_file(), f'{page.name} -> {target}')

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
    if out.name.casefold()==(NAME+'-Windows-x64.zip').casefold():
        from FarShoreNotes import require_release
        require_release()
    collect(folder)
    guides(ROOT, folder)
    archive(folder, out)

