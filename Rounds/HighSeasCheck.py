"""Read-only checks for High Seas art, mechanics, planner and optional live game logs."""
import argparse

from pathlib import Path
from hashlib import sha256
import base64
import re
import sys

import numpy as np

ROOT=Path(__file__).resolve().parents[1]
ART=ROOT/'Art'
sys.path.insert(0,str(ART))
from HighSeas import BOOK,SRC
import HighSeasCatalog
import HighSeasGuide
import HighSeasSigns
import HighSeasForge
import HighSeasSounds
import ClassesCinema


def glyph_format(path, rgb, xyz):
    """Check the stricter RailArt path before a floating-point reader can hide bad tokens."""
    raw=path.read_bytes()
    assert 0<len(raw)<=1024*1024 and len(rgb)<=9300,path.name
    assert not re.search(rb'[^0-9.\- \r\n\t]',raw),path.name
    number=re.compile(rb'-?[0-9]+(?:\.[0-9]{1,3})?')
    tokens=raw.split()
    assert len(tokens)==12*len(rgb) and all(number.fullmatch(v) for v in tokens),path.name
    moving=(rgb==(255,53,92)).all(axis=1)
    fixed=(rgb==(255,240,255)).all(axis=1)
    assert moving.any() and ((rgb[:,0]!=255)|moving|fixed).all(),path.name
    points=xyz.astype(np.float32)
    normals=np.cross(points[:,2]-points[:,0],points[:,1]-points[:,0])
    assert ((normals*normals).sum(axis=1)>=np.float32(1e-9)).all(),path.name


def pieces():
    """Validate every face in the same coordinate order used by the game loader."""
    pins=[int(q) for q in re.findall(r'\d+', (SRC/'VocationSeasPins.inl').read_text())]
    assert len(pins)==24
    geometry=set()
    rows=0
    for index in range(96):
        name='calling'+str(96+index) if index<24 else 'glyph_'+str(288+index-24)
        path=ROOT/'Content/Models'/(name+'.tri')
        data=np.loadtxt(path)
        assert data.shape[1]==12 and 75<len(data)<5200 and np.isfinite(data).all(),name
        rgb=data[:,:3]
        assert np.min(rgb)>=0 and np.max(rgb)<=255 and np.all(rgb==np.floor(rgb)),name
        xyz=data[:,3:].reshape(-1,3,3)
        if index<24:
            assert pins[index]==len(data),name
        else:
            glyph_format(path,rgb,xyz)
        assert np.abs(xyz).max()<60,name
        normal=np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0])
        assert np.linalg.norm(normal,axis=1).min()>.00014,name
        geometry.add(xyz.tobytes())
        rows+=len(data)
    assert len(geometry)==96
    assert (ART/'HighSeas.blend').stat().st_size>100000
    print('PASS',len(geometry),'distinct 3D pieces,',rows,'nondegenerate faces')


def planner():
    wasm=ClassesCinema.unpack()
    page=(ROOT/'Previews/Classes.html').read_bytes()
    assert base64.b64encode(wasm) in page,'rebuild Classes.html after rebuilding the preview renderer'
    skills=[]
    chains=[]
    for c in BOOK:
        assert c.name.encode() in page
        for r in c.routes:
            for name in (r.art,r.reply,r.end):
                skills.append(name.casefold())
                assert name.encode() in page,name
            chains.append((r.second,r.third))
            assert r.second!=r.third
    assert len(set(skills))==len(skills)==216
    assert len(set(chains))==len(chains)==72
    steps={a for p in chains for a in p}
    assert len(steps)==12
    for file in ('VocationSeasCast.inl','VocationSeasPreview.inl'):
        source=(SRC/file).read_text()
        for step in steps:
            assert re.search('case \\w+::'+step+':',source), (step,file)
    print('PASS 216 named actions, 72 ordered pairs, 12 simulated and playable move types')
    print('PASS planner renderer and current native source digest')


def replay(path):
    text=path.read_text(encoding='utf-8-sig',errors='replace')
    assert not re.search(r'Classes96 (?:complete )?FAIL|Fatal error:|Assertion failed:|Ensure condition failed:',text)
    result=re.search(r'Classes96 complete PASS checks=(\d+) views=6 roles=97 plans=873 previews=4171 hits=(\d+) blocked=1 writes=0 chains=72',text)
    assert result and int(result[1])>=6000 and int(result[2])>=97
    print('PASS in-game 97 signature sequences, 72 High Seas chains,',result[1],'checks')


def casts(path):
    """Full, standard 360-action playback. Forms, echoes and films have other counts."""
    text=path.read_text(encoding='utf-8-sig',errors='replace')
    assert not re.search(r'PathCasts (?:complete )?FAIL|Fatal error:|Assertion failed:|Ensure condition failed:',text)
    assert text.count('PathCasts complete PASS')==1
    result=re.search(r'PathCasts complete PASS casts=360 natural=360 main=360 focus=360 impacts=360 '
                     r'contacts=(\d+) counter=(\d+) missed=0 keys=\d+ views=(\d+) checks=(\d+) all=0 chains=72\b',text)
    assert result and int(result[1])>=360 and int(result[2])>=1 and int(result[4])>=3600
    print('PASS in-game 360 casts, 72 High Seas chains,',result[1],'contacts,',result[4],'checks')


def captures(folder):
    """Verify the central action strip in 1280x720 SDR reference captures."""
    from PIL import Image
    images=set()
    glyphs=set()
    bright=[]
    for index in range(288,360):
        with Image.open(folder/f'Path{index:03}.png') as im:
            assert im.size==(1280,720),'use reference 1280x720 SDR captures'
            frame=np.asarray(im.convert('RGB'))
        glyph=frame[519:546,474:512]
        caption=frame[520:545,511:745]
        assert (glyph.max(axis=2)>179).sum()>75 and (caption.max(axis=2)>179).sum()>110,index
        images.add(sha256(frame.tobytes()).digest())
        glyphs.add(sha256(glyph.tobytes()).digest())
        # Flag broad flashes for inspection while allowing thin, bright
        # projectiles. This measures one frame of each action, not its peak.
        view=frame[120:500,344:942]
        bright.append((float((view.max(axis=2)>236).mean()),index))
    assert len(images)==len(glyphs)==72,'duplicate High Seas shot or action badge'
    peak,index=max(bright)
    assert peak<.20,('review bright area at Path',index,peak)
    print(f'PASS 72 High Seas frames with distinct badge crops, brightest area {peak:.1%} on Path{index}')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--log',type=Path)
    parser.add_argument('--automation',type=Path)
    parser.add_argument('--casts',type=Path,help='full -FluxPathCasts log')
    parser.add_argument('--shots',type=Path,help='1280x720 SDR -FluxPathCasts capture folder')
    args=parser.parse_args()
    if not __debug__:
        raise SystemExit('Run without -O so that the checks remain enabled')
    HighSeasCatalog.write(True)
    HighSeasGuide.write(True)
    pieces()
    planner()
    HighSeasSigns.check(False)
    HighSeasSounds.verify(False)
    HighSeasForge.forge(True)
    if args.log:
        replay(args.log)
    if args.casts:
        casts(args.casts)
    if args.shots:
        captures(args.shots)
    if args.automation:
        text=args.automation.read_text(encoding='utf-8-sig',errors='replace')
        assert re.search(r'Test Completed\. Result=\{Success\} .*Path=\{Flux.Classes.HighSeas\}',text)
        print('PASS Flux.Classes.HighSeas')


if __name__=='__main__':
    main()
