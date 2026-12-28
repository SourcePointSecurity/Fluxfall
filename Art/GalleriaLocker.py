
"""Dedicated progression display. Dimensions in centimeters at UE scale 1."""
from Galleria import *
from GalleriaPlanes import check
import Galleria as g
palette={'ink':'0d1c29','deep':'263548','paint':'405466','metal':'8c9eaa','glint':'e6dbca','ochre':'b26325','glow':'ffb84a','mint':'61c5ff','blue':'207688'}
def make():
    part('gall_locker')
    deck('ink',0,0,9,64,220,12,11)
    deck('deep',0,0,42,60,211,61,8)
    deck('paint',0,0,66,66,222,12,11)
    deck('ink',0,0,73,68,228,8,13)
    box('ink',30.11,0,42,4,14,51)
    face('metal',32,0,43,3,11,31,4)
    face('ink',33.49,0,43,2,6,16,2)
    for s in sides:
        y=59*s
        paint='ochre' if s>0 else 'blue';c='glow' if s>0 else 'mint'
        for side in sides:
            deck('ink',20*side,91*s,4,27,37,8,6)
            deck('paint',19*side,93*s,8.1,28,39,7,6)
            box('metal',side*26,s*104,41,9,10,54)
        face('ink',28.8,y,39,6,95,44,6)
        face(paint,31,y,40,3.8,86,31,5)
        face('ink',32.7,y,41,2,50,24,4)
        for k in sides:
            face('metal',32.31,y+k*32,39,3.1,12,26,3)
            box('deep',33.8,y+k*32,40,1.7,5,16)
            box(c,34.49,y+k*32,41,.94,3,9)
        # One side has a suspended diamond, one a three-band tuning fork.
        if s==1:
            for d in sides:
                line(c,34.11,(y-10,41),(y,41+d*8),2.9,1.35)
                line(c,34.14,(y,41+d*8),(y+10,41),2.9,1.35)
            hub('glint',(34.17,y,41),2.3,1.22,5)
        else:
            for j in range(3):
                box(c,34.3,y+(j-1)*6,41,1.31,3,(10,16,7)[j])
        face('deep',33.43,y,66,2.91,81,7,2.3)
        box(c,34.71,y,66,.57,61,2.4)
        deck(paint,0,y,77,56,99,4,10)
        deck('ink',0,y,79,48,93,3.7,8)
        for k in sides:
            box('metal',k*21,y,81,4.3,67,3.2)
            box(c,k*21,y,82.8,2.9,60,1.92)
            box('paint',k*13,y+38*k,81,13,8,6)
            box('metal',k*12,y-38*k,81,12,8,6)
        rim('metal',(0,y,80.82),16,3.11,2,16,2)
        rim(c,(0,y,81.62),11,1.91,2,16,2)
        hub('paint',(0,y,81),7.11,2.6,10,Z)
        hub(c,(0,y,82.3),3.61,2,8,Z)
    return models['gall_locker']
def export():
    v=make();flags=check(v);assert not flags,flags
    rows=[]
    for m,a,b,c in tris(v):
        color=' '.join(str(q) for q in bytes.fromhex(palette[m]))
        xyz=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
        rows.append(color+' '+xyz)
    vs=[v for _,*t in tris(v)for v in t]
    print('gall_locker',len(rows),[(min(q),max(q))for q in zip(*vs)])
    assert all(abs(x)<=35 and abs(y)<=114 and 0<=z<=84 for x,y,z in vs)
    assert all(all(v[1]*s>0 for v in tri) for s,signal in ((1,'glow'),(-1,'mint')) for m,*tri in tris(v)if m==signal)
    (OUT/'gall_locker.tri').write_bytes(('\n'.join(rows)+'\n').encode('ascii'))
if __name__=='__main__':export()

