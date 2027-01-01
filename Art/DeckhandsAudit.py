"""Check ten full figures, 70 deck-only meshes and the optional rendered Xbox trials."""
from pathlib import Path
from hashlib import sha256
import argparse
import re
import subprocess
import sys
import numpy as np
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Deckhands as D

ROOT=D.ROOT
OUT=ROOT/'Saved/HighSeas/Deckhands'
TRI=re.compile(rb'(?:\d{1,3} ){3}(?:-?\d{1,3}(?:\.\d{1,3})? ){8}-?\d{1,3}(?:\.\d{1,3})?')
FULL=(17012,18538,22200,19680,24382,22264,21124,28884,28776,24568)
BUST=(10708,12642,15656,14120,18074,15864,14988,22692,20864,18344)


def inspect():
    D.save(False)
    names=set()
    shoes=set()
    count=added=0
    for i,name in enumerate(D.NAMES):
        pal={tuple(bytes.fromhex(c)) for c in D.palette(i).values()}
        faces=0
        for j in range(12,19):
            path=D.OUT/(D.key(i,j)+'.tri')
            raw=path.read_bytes()
            rows=raw.splitlines()
            assert path.name not in names and len(raw)<1<<20 and len(rows)==len(set(rows)),path
            names.add(path.name)
            assert all(TRI.fullmatch(r) for r in rows),path
            data=np.fromstring(raw.decode('ascii'),sep=' ').reshape(-1,12)
            rgb=data[:,:3].astype('int32')
            colors=set(map(tuple,rgb))
            assert 4<=len(colors) and colors<=pal,path
            p=data[:,3:].reshape(-1,3,3)
            normal=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
            assert np.min(np.sum(normal*normal,axis=1))>1.e-8 and np.abs(p).max()<80,path
            prior='stand' if j==18 else D.PARTS[j-12]
            old=np.loadtxt(D.IN/(name+'_'+prior+'.tri'))
            assert len(data)>len(old)+80 and np.max(abs(old-data[:len(old)]))<.00051,path
            if j in (14,17):
                assert abs(p[:,:,2].min()-old[:,5::3].min())<.00051,path
                assert p[len(old):,:,2].min()>p[:,:,2].min()+.38,path
                shoes.add(sha256(p.tobytes()).digest())
            if j==18:
                assert p[:,:,2].max()==-49.,path
                assert np.max(abs(p[:,:,1]))>(57 if i==4 else 32),path
            faces+=len(data)
            added+=len(data)-len(old)
        legacy=[D.IN/('deck_'+name+'.tri')]
        legacy.extend(D.IN/(name+'_'+stem+'.tri') for stem in D.G.joints[1:12])
        assert faces+sum(len(f.read_bytes().splitlines()) for f in legacy)==FULL[i],name
        count+=faces
    assert len(names)==70 and len(shoes)==20 and count==69992 and added==27144
    assert {f.name for f in D.OUT.glob('*_snd_*.tri')}==names
    assert (D.HERE/'Deckhands.blend').stat().st_size>1_000_000
    print('Deckhands PASS pilots=10 limbs=60 platforms=10 shoes=20 faces=227428 new=27144')


def receipt(text,classic=False):
    assert not re.search(r'Deckhands FAIL|FlightDeck FAIL|LogTemp: Error:|Fatal error:',text)
    patterns=r'Deckhands pilot=(\d+) mode=(\d+) legacy=(\d+) faces=(\d+) weave=(\d+) legs=(\d+) head=([\d.]+) left=([\d.]+) right=([\d.]+) tool=([\d.]+)'
    rows=re.findall(patterns,text)
    expected=[(i,k) for i in range(12,22) for k in range(1 if classic else 3)]
    assert [(int(i),int(k))for i,k,*_ in rows]==expected,'missing, duplicate or misordered clips'
    coated=0
    for row in rows:
        i,k,legacy,faces,weave,legs=map(int,row[:6])
        head,left,right,tool=map(float,row[6:])
        assert legacy==int(classic) and faces==(BUST if classic else FULL)[i-12],row
        assert weave>30 and legs<=weave and (legs==0 if classic else legs>=12),row
        assert 0<head<min(left,right) and tool>0,row
        coated+=weave
    active=re.findall(r'Deckhands motion pilot=(\d+) cast=([\d.]+) step=([\d.]+) device=([\d.]+)',text)
    assert [int(a[0])for a in active]==([] if classic else list(range(12,22)))
    for i,cast,step,tool in active:
        assert float(cast)>8. and float(step)>20. and float(tool)>8.,i
    total=len(rows)
    marker=(f'Deckhands complete PASS pilots=10 legacy={int(classic)} clips={total} '
            f'meshes={total*(12 if classic else 19)} coated={coated} shots={total+1} '
            f'zoom=1 still={int(not classic)} equipped=21')
    assert text.count('Deckhands complete')==1 and text.count(marker)==1,marker
    return total


def images(folder,classic=False):
    from PIL import Image
    needed=['Deckhands%02d%s'%(i,phase) for i in range(12,22)
            for phase in (['Classic'] if classic else ['Stand','Cast','Step'])]
    needed.append('DeckhandsClassicLook' if classic else 'DeckhandsLook')
    digest=set()
    dims=None
    for stem in needed:
        path=folder/(stem+'.png')
        with Image.open(path) as picture:
            w,h=picture.size
            u=min(w/1280,h/720)
            assert u>=.5 and (not dims or picture.size==dims),path
            dims=picture.size
            x=(w-1280*u)/2
            y=(h-720*u)/2
            box=(round(x+808*u),round(y+132*u),round(x+1093*u),round(y+571*u))
            pixels=np.asarray(picture.crop(box).convert('RGB'))
            assert float(pixels.std())>9 and np.percentile(pixels,99)>70,path
            digest.add(sha256(pixels.tobytes()).digest())
    assert len(digest)==len(needed),'repeated capture'
    return len(needed)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native',action='store_true')
    parser.add_argument('--blender',type=Path)
    parser.add_argument('--gallery',action='store_true',help='compare the two published views with --shots')
    for prefix in ('','classic-'):
        parser.add_argument('--'+prefix+'log',type=Path)
        parser.add_argument('--'+prefix+'shots',type=Path)
    args=parser.parse_args()
    if args.gallery and not args.shots:
        parser.error('--gallery requires --shots')
    inspect()
    if args.native or args.blender:
        subprocess.run([str(ROOT/'Rounds/DeckhandsProbe.cmd'),'--poses',str(OUT/'Deckhands.poses')],
                       cwd=ROOT,check=True)
    if args.blender:
        subprocess.run([str(args.blender),'-b','--factory-startup','--threads','2','--python-exit-code','1',
                        '--python',str(D.HERE/'DeckhandsStudio.py'),'--','--check','--contact','--full','--strict'],
                       cwd=ROOT,check=True)
    for classic,log,folder in ((False,args.log,args.shots),(True,args.classic_log,args.classic_shots)):
        if log:
            frames=receipt(log.read_text('utf-8-sig',errors='replace'),classic)
            print('Deckhands receipt PASS classic=%d clips=%d'%(classic,frames))
        if folder:
            shots=images(folder,classic)
            print('Deckhands gallery PASS classic=%d views=%d'%(classic,shots))
    if args.gallery:
        root=ROOT/'Previews'
        text=(root/'Operators60.md').read_text('utf-8')
        for name in ('Deckhands12Stand.png','Deckhands16Step.png'):
            assert text.count(']('+name+')')==1 and (args.shots/name).read_bytes()==(root/name).read_bytes(),name
        print('Deckhands guide PASS views=2')


if __name__=='__main__':
    main()
