"""Verify animated and exported equipment. Pass --blender to also reopen the original .blend."""
import argparse, math, sys, os, shutil, subprocess
from pathlib import Path
from PIL import Image
import GardenArt as G
from Crown import tris
A=Path(__file__).resolve().parent
C=A.parent/'Content'
def test(ok,why):
    if not ok: raise SystemExit('Garden verification failed, '+why)
def export():
    total=0
    for key,primitives in G.build().items():
        mesh=(C/'Models'/(key+'.tri')).read_text('ascii').splitlines()
        faces=list(tris(primitives))
        test(len(mesh)==len(faces),key+' triangle count')
        low=1e12
        for i,(line,(surface,a,b,c)) in enumerate(zip(mesh,faces)):
            raw=line.split()
            where=key+' line '+str(i+1)
            test(len(raw)==12 and bytes(map(int,raw[:3]))==bytes.fromhex(G.palette(key)[surface]),where+' pigment')
            coords=tuple(map(float,raw[3:]))
            test(all(math.isfinite(x) and abs(x-y)<.000051 for x,y in zip(coords,a+b+c)),where+' vertex mismatch')
            u,v,w=coords[:3],coords[3:6],coords[6:]
            n=G.cross(G.sub(v,u),G.sub(w,u))
            low=min(low,math.sqrt(sum(c*c for c in n)))
        test(low>1e-6,key+' collapsed export')
        print('%-24s %4d faces  smallest double area %.7f'%(key,len(mesh),low))
        total+=len(mesh)
    test(total==14444,'export inventory')
    for n in (7,8):
        with Image.open(C/'Portraits'/('Focus%d.png'%n)) as src:
            test(src.mode=='RGBA' and src.size==(768,768),'focus resolution or alpha')
            alpha=src.getchannel('A')
            a,b,r,d=alpha.getbbox()
            test(min(a,b,768-r,768-d)>5 and min(r-a,d-b)>520,'focus crop')
            test(alpha.getextrema()==(0,255),'focus opacity')
            print('Focus',n,'pixels',a,b,r,d)
    print('Garden export PASS 9 meshes %d faces 2 portraits'%total)
def reopen():
    root=Path(os.environ.get('ProgramFiles',r'C:\Program Files'))/'Blender Foundation'
    options=[os.environ.get('BLENDER'),shutil.which('blender'),*sorted(root.glob('Blender 5*/blender.exe'),reverse=True)]
    blender=next((x for x in options if x and Path(x).is_file()),None)
    test(blender,'set BLENDER to the Blender 5 executable')
    result=subprocess.run([str(blender),'-b','-t','2','--factory-startup','--disable-autoexec',str(A/'Garden.blend'),'--python-exit-code','1','-P',str(A/'GardenReopen.py')],capture_output=True)
    full=(result.stdout+result.stderr).decode(errors='replace')
    print(full)
    test(not result.returncode and 'Garden source PASS' in full,'Blender source')
if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--blender',action='store_true')
    opts=cli.parse_args()
    export()
    if opts.blender:reopen()
