"""Inspect the current Fluxfall Windows deployment as data. Does not launch any binaries."""
from pathlib import Path
from Editions import EDITION
from hashlib import sha256
from struct import unpack_from
import argparse, re, mmap, sys
from BundleWindows import check_target, collect, digest, MANIFEST, SHIP, planner_payload

ROOT = Path(__file__).resolve().parents[1]

def check(value, error):
    if not value:
        raise ValueError(error)

def icon_parts(icon):
    src=icon.read_bytes()
    reserved,kind,count=unpack_from('<HHH',src)
    check(reserved==0 and kind==1 and 1<=count<=32,'Invalid source icon')
    images={}
    for j in range(count):
        w,h,_,_,_,_,length,pos=unpack_from('<BBBBHHII',src,6+16*j)
        check(pos+length<=len(src) and w==h and length>12,'Invalid icon entry')
        images[w or 256]=src[pos:pos+length]
    check(set(images)=={16,24,32,48,64,128,256},'Unexpected icon dimensions')
    return images

def artwork(folder):
    logo=ROOT / 'Build/Windows/Application.ico'
    image=ROOT / 'Content/Splash/Splash.png'
    check(digest(image)==digest(ROOT/'Art/Showcase/Splash1200.png'),'Unexpected source splash')
    check(digest(image)==digest(folder/'Flux/Content/Splash/Splash.png'),'Missing splash or changed bytes')
    check(digest(logo)==digest(ROOT/'Art/Showcase/Pennant.ico'),'Unexpected launcher icon')
    parts=icon_parts(logo)
    for rel in ('Flux.exe', SHIP):
        with (folder/rel).open('rb') as f, mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as data:
            check(data[:2]==b'MZ', 'Not a Windows PE '+rel)
            p=unpack_from('<I',data,60)[0]
            check(data[p:p+4]==b'PE\x00\x00' and unpack_from('<H',data,p+4)[0]==0x8664,
                  'Wrong Windows architecture '+rel)
            matches=[size for size,x in parts.items() if data.find(x)>=0]
            print(rel, 'x64. Embedded source icon images by size', matches)
            check(len(matches)==len(parts),'Source icon missing in '+rel)
    print('Blender splash and source icon verified')

def verify(folder):
    from ClassFilms import delivery_files
    from PartnerFilms import partner_files
    from PilotFilms import operator_files
    from WardenFilms import warden_files
    check((folder/'PvE'/'Playbook.html').is_file(),'Missing PvE playbook')
    movies=delivery_files(folder/'Handbook'/'ClassesMedia', ROOT)
    for family,checker in [('Crew',operator_files),('Partner',partner_files),('Warden',warden_files)]:
        films=checker(folder/'Handbook'/(family+'Media'),ROOT)
        print(sum(item.suffix.lower()=='.mp4' for item in films),'verified movies for',family)
    check((folder/'Release Notes.html').is_file(),'Missing release notes')
    from StartBook import PLANNERS, UTILITIES
    for page in (s+'.html' for s in (*PLANNERS,*UTILITIES)):
        tool=folder/'Handbook'/page
        check(tool.is_file() and tool.read_bytes()==planner_payload(ROOT/'Previews'/page),'Missing or stale page '+page)
    for name in ('DeckDrill.html','Skystep.html','SkystepRun121.mp4','SkyRange121.mp4','ImpactShield130.png',
                 'ImpactBolt130.png','ImpactGuard130.png','ImpactDefeat130.png','ScopeFixedEast130.png',
                 'ScopeBoldEast130.png','Docklight130.png','PetTracks130.png','LanceLaunch130.png'):
        resource=folder/'Handbook/Highlights'/name
        check(resource.is_file() and digest(resource)==digest(ROOT/'Previews'/name),'Missing or stale highlight '+name)
    import FarShoreNotes
    FarShoreNotes.require_release()
    body, extras=FarShoreNotes.render(ROOT,windows=True)
    check((folder/'Release Notes.html').read_bytes()==body.encode('utf8'),'Release notes changed')
    for name in extras:
        path=folder/'Handbook/Highlights'/name
        check(path.is_file() and digest(path)==digest(ROOT/'Previews'/name),'Stale supplementary file '+name)
    print(sum(item.suffix.lower()=='.mp4' for item in movies),'offline class movies verified')
    files=collect(folder)
    expected={}
    for row in (folder / MANIFEST).read_text(encoding='utf-8-sig').splitlines():
        result=re.fullmatch(r'([0-9a-f]{64})  (.+)',row)
        check(result and result[2] not in expected,'Unexpected checksum entry')
        expected[result[2]]=result[1]
    check(set(expected)==set(files)-{MANIFEST},'Folder contents have changed since packaging')
    for name, h in expected.items():
        check(digest(files[name])==h, 'Checksum mismatch in '+name)
    print(len(expected),'Windows file hashes match')
    return expected

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path,nargs='?',default=ROOT/'Releases'/EDITION/'Windows')
    parser.add_argument('--pre-bundle',action='store_true',help='Only inspect the launcher, splash and game files')
    args=parser.parse_args()
    folder=args.folder.resolve()
    check_target(folder)
    artwork(folder)
    if not args.pre_bundle:
        verify(folder)
    print('PASS static deployment inspection')

