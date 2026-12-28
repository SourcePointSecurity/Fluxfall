"""Original cast parts. Import Galleria polygon helpers without writing to that project."""
import sys
sys.dont_write_bytecode=True
from pathlib import Path
HERE=Path(__file__).resolve().parent
for home in [HERE,HERE.parents[2]/'Galleria'/'Architecture'/'Art']:
    if (home/'Galleria.py').is_file():
        sys.path.insert(0,str(home));break
import Galleria as G
from Galleria import part,models,deck,box,side,face,hub,plate,rim,beam,tris,sides,cross,sub,add,dot,unit,rot,mul,loft
from math import pi,tau,sin,cos
OUT=HERE.parent/'Content'/'Models'
palette=dict(ink='081727',iron='344762',oxide='bc6736',chalk='ebeacf',brass='dba75c',glow='ffb84a',key='fffaff',aqua='56ffef',foam='80d6cb')
def threshold():
    part('crumb_sill')
    deck('ink',0,0,2.97,152,392,1.36,15,'Recessed strike mat')
    for k in sides:
        # Twin high-contrast blocks showing the walkable center. A neutral break separates both directions.
        deck('iron',k*45,0,3.66,36,314,.42,5,'Hardened toe plate')
        box('chalk',k*45,0,3.94,22,297,.62,'Frost edge')
        box('ink',k*45,0,4.32,28,37,.26,'Latch')
        for sign in sides:
            box('ink',k*45,sign*87,4.32,24,11,.26,'Latch')
        box('key',0,k*170,3.68,114,23,.83,'Passage lamp')
        box('glow',0,k*72,3.7,10,84,1,'Twin keys')
    for sign in sides:
        y=sign*219
        # Interior jamb. Limit normal relief to 8cm and physical width to occupied wall face.
        face('ink',-2,y,69,7,31,124,4,'Cast guide')
        box('brass',-5.6,y,23,1,26,27,'Rub plate')
        box('chalk',-5.9,y,76,1,18,60,'Slotted ceramic')
        box('key',-6.2,y,117,1,20,10,'Gate pilot')
        for j in range(1 if sign<0 else 2):
            box('ink',-6.6,y,67+j*17,.7,20,7,'Egress code')
def bearing():
    part('crumb_race')
    # Mounted on the spinning pad, relative Z -0.38. Trim behind the old three radius marks.
    rim('ink',(0,0,-.54),284,45,.50,64,2,label='Capture track')
    rim('ink',(0,0,-.48),86,48,.51,28,2,label='Return track')
    for j in range(12):
        G.basis=tau*j/12
        deck('iron',224,0,-.58,31,46,.55,5,'Crown')
        box('aqua' if j%3==0 else 'brass',224,0,-.2,15,34,.41,'Progress index')
def diamond():
    part('crumb_diamond',pivot=(0,0,-21))
    # Two open half-diamonds bridged by the two short side lamps, repeated in four quadrants.
    # Individual beveled struts have a raised edge key with dark rails on each side.
    for j in range(4):
        G.basis=tau*j/4
        side('ink',83,0,356,26,18,66,5,'Escapement cradle')
        side('brass',84,0,356,29,20,39,4,'Thrust seat')
        side('ink',90,0,356,21,22,33,4,'Socket')
        face('aqua',101,0,356,5,15,28,3,'Post light')
        for k in sides:
            a=(5,0,356+k*82);b=(84,0,356+k*19)
            beam('ink',a,b,13,14,6,'Bowed beam')
            d=unit((63,0,79*k))
            e=add(add(a,mul(sub(b,a),.135)),mul(d,11))
            f=add(sub(b,mul(sub(b,a),.108)),mul(d,11))
            beam('aqua',e,f,5.7,6,5,'Phosphor track')
            # Wrap the edge as a pale side stripe for oblique viewing.
            for s in sides:
                shift=(0,s*10.8,0)
                beam('aqua',add(add(a,mul(sub(b,a),.165)),shift),add(sub(b,mul(sub(b,a),.14)),shift),4.2,4.6,4,'Transmission strip')
    G.basis=0
    for k in sides:
        hub('brass',(0,0,356+83*k),17,21,8,G.Z,'Throat')
        hub('glow',(0,0,356+96*k),10,9,8,G.Z,'Pole light')
def build():
    threshold();bearing();diamond();G.basis=0
    for _,_,verts,_ in models['crumb_diamond']:
        verts[:]=[(x*.86,y*.86,377+(z-377)*.78) for x,y,z in verts]
def faces(name):
    for nameplate,tag,points,polys in models[name]:
        for m,a,b,c in tris([(nameplate,tag,points,polys)]):
            n=unit(cross(sub(c,a),sub(b,a)))
            if name=='crumb_sill':
                if max(p[2] for p in points)<5:
                    if n[2]<.99:continue
                elif n[0]>-.99:continue
            if name=='crumb_race' and n[2]<.99:continue
            yield (m,a,b,c)
def export():
    OUT.mkdir(parents=True,exist_ok=True)
    for name in models:
        rows=[]
        for m,a,b,c in faces(name):
            rows.append(' '.join([*(str(v)for v in bytes.fromhex(palette[m])),*(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)]))
        (OUT/(name+'.tri')).write_bytes(('\n'.join(rows)+'\n').encode('ascii'))
        print(name,len(rows),len(list(tris(models[name]))))
if __name__=='__main__':build();export()


