"""Portable export and alpha checks. Under Blender checks editable scene instances."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Focus import *
from WildhuntQA import read,facing_x
if 'bpy' in sys.modules:
    import bpy
    for i in range(1,5):
        root=bpy.data.objects['focus'+str(i)]
        assert sum(sum(len(f.vertices)-2 for f in o.data.polygons) for o in root.children)==len(read(root.name))
    print('Four editable Focus meshes match deployed triangle counts.')
else:
    from PIL import Image
    # Test mount depth relative to the original telemetry panel.
    data=(OUT/'sleeve_left.tri').read_text().splitlines()
    def radial(v):
        q=sub(v,P)
        return dot(q,W),dot(q,V),dot(q,U)
    top=-999
    for l in data:
        t=l.split()
        pts=[radial(tuple(map(float,t[j:j+3]))) for j in (3,6,9)]
        top=max(top,facing_x(*pts,0,0))
    print('Cuff surface',top)
    for i in range(1,5):
        rows=read('focus'+str(i))
        coords=[radial(v) for c,*pts in rows for v in pts]
        low,high=min(x for x,*_ in coords),max(x for x,*_ in coords)
        assert low<top<high and low>1.30 and high<3.4
        assert all(abs(y)<3.2 and abs(z)<2.92 for x,y,z in coords)
        image=Image.open(OUT.parent/'Portraits'/('Focus%d.png'%i))
        assert image.mode=='RGBA' and image.size==(512,512)
        alpha=image.getchannel('A')
        x0,y0,x1,y1=alpha.point(lambda x:255 if x>127 else 0).getbbox()
        assert min(x0,y0,512-x1,512-y1)>20
        filled=sum(alpha.histogram()[192:])/(512**2)
        assert .22<filled<.69
        print('depth',low,high,'coverage',round(filled,3))

