"""Highline support. Reuses the portable geometry helpers beside Highline.py under Art."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
BASE=Path(__file__).resolve().parent
sys.path.insert(0,str(BASE if (BASE/'Highline.py').exists() else BASE.parent/'Hands'))
from Highline import *
DEST=BASE if BASE.name!='Art' else SRC
HANDS=BASE.parent/'Hands' if BASE.name!='Art' else SRC
old='vega moss lux flint nyx sol rook iris'.split()
PALETTE.update(white=(222,236,234),sea=(26,119,155),orange=(255,97,26),
               sage=(106,171,121),amber=(255,181,43),plum=(85,43,96),ivory=(206,218,173))
def pin(name):
    rows=data(name)
    # Existing patches are two separate assemblies in weapon space. Keep only the
    # receiver, with no changes to the old local coordinates or colors.
    zs=lambda row:tuple(float(row.split()[i]) for i in (5,8,11))
    assert all(min(zs(row))>0 or max(zs(row))<0 for row in rows)
    result=[row for row in rows if min(zs(row))>0]
    assert 0<len(result)<len(rows)
    (DEST/(name+'_pin.tri')).write_bytes(b'\n'.join(result)+b'\n')
def disc(label,mat,p,r,h,n=12,axis=Z):
    beam(label,mat,sub(p,mul(axis,h/2)),add(p,mul(axis,h/2)),r,None,n)
def mark(mat,x,points):
    shape('Insignia',mat,[[(t,y,z) for y,z in points] for t in (x,x-.11)])
def badge(name):
    start(name,lambda p:add(p,(-7.7,-5.72,3.13)))
    tern=name=='tern'
    color='sea' if tern else 'plum'
    border='white' if tern else 'sage'
    # Offset mounting tongue reaching the receiver flank.
    panel('Saddle','rubber',(.93,1.97,-.14),Y,Z,6.13,3.34,1.62,.47)
    panel('Shoulder',border,(.53,1.35,0),Y,Z,4.37,3.62,.78,.45)
    for dx,r,h,m in [(.10,2.46,.58,border),(-.30,2.28,.34,'rubber'),(-.49,2.08,.16,color)]:
        disc('Rim',m,(dx,0,0),r,h,12 if tern else 6,X)
    if tern:
        for s in (-1,1):
            mark('orange',-.6,[(s*.15,-.76),(s*1.94,.57),(s*1.75,.95),(s*.2,.39)])
            mark('orange',-.6,[(s*.42,-1.16),(s*1.59,-.32),(s*1.68,.09),(s*.42,-.75)])
        mark('white',-.74,[(0,-1.26),(.43,.05),(0,1.45),(-.43,.05)])
        mark('orange',-.86,[(0,-.1),(.21,.37),(0,.92),(-.21,.37)])
    else:
        for i in range(6):
            t=i*tau/6
            def spot(y,z):return y*cos(t)-z*sin(t),y*sin(t)+z*cos(t)
            mark('sage',-.60,[spot(.53,0),spot(1.03,-.4),spot(1.6,0),spot(1.03,.4)])
            disc('Contact','amber',(-.68,*spot(1.69,0)),.143,.18,6,X)
        disc('Pollen','amber',(-.69,0,0),.56,.23,6,X)
        disc('Node','plum',(-.83,0,0),.24,.13,6,X)
def body():
    start('kite_body')
    def skin(label,mat,rings):
        shape(label,mat,[[(r*cos(i*tau/12),r*sin(i*tau/12),z) for i in range(12)] for z,r in rings])
    skin('Seed chamber','rubber',[(-11,3),(-7,8),(0,10),(4,9),(8,6)])
    skin('Glazed hull','sage',[(-8,6),(-4,10),(-2,10.5)])
    for z,r,h,c in [(-10,4,3,'plum'),(-11.48,3.4,.73,'amber'),(-12.1,2.7,.83,'light'),(-1,10.12,1,'plum'),(4.33,9.88,1.05,'ivory'),(5.38,8.6,.99,'plum'),(6.4,7.4,1.37,'sage'),(7.17,6.2,.53,'amber')]:
        disc('Band',c,(0,0,z),r,h,12)
    skin('Dome','plum',[(7.42,5.51),(9.84,4.2),(10.45,2.7)])
    disc('Locator','light',(0,0,10.51),1.86,.64,8)
    # Sensor mask, green visor and twin focus emitters.
    for x,r,h,c in [(9.07,4.53,3.44,'rubber'),(11,3.86,1.6,'ivory'),(12.08,3.11,1.21,'plum'),(12.84,2.51,.57,'light'),(13.32,1.47,.54,'rubber'),(13.71,.8,.36,'amber')]:
        disc('Aperture',c,(x,0,-2.47),r,h,12,X)
    for s in [-1,1]:
        beam('Feeler','plum',(-1,4*s,7.3),(-6,s*8,15.1),.74,.43,6)
        disc('Beacon','light',(-6,8*s,15.23),.92,1.54,8)
        disc('Ear','sage',(6,8*s,1.32),2.64,3,8,Y)
        disc('Ear','amber',(6,9.66*s,1.32),1.49,.79,8,Y)
    for i in range(3):
        a=60+120*i
        def p(x,y,z):return spin((x,y,z),(0,a,0))
        # Rear and side inset field petals with vent louvers.
        shape('Sepal','plum',[[p(x,y,z) for y,z in rounded(0,z0,w,h,b)] for x,z0,w,h,b in [(6,1,10,8,1.43),(12,2.5,8,6,1.33),(15,6.4,2.3,2.2,.63)]])
        beam('Vein','sage',p(10,0,1),p(15.1,0,7.6),2.55,.54,6)
        for k in range(3):
            x=11+k*.77;z=3+k*.85
            line('ivory',p(x,-2.19,z),p(x,2.19,z),.28,5)
        disc('Spore','amber',p(13,0,4.1),1.25,1.22,6,p(1,0,0))
        beam('Bearing','rubber',p(5,0,-5),p(12,0,-8),1.87,1.36,7)
        beam('Fang','sage',p(12,0,-8),p(14,0,-13.73),1.52,.15,5)
def arm():
    start('kite_arm')
    # One wing module. The central pitch bearing is the component pivot.
    for length,r,c in [(7,3.31,'rubber'),(7.6,2.63,'sage'),(8.1,1.73,'amber'),(8.47,.89,'plum')]:
        disc('Hinge',c,(0,0,0),r,length,8,Y)
    shape('Tendon','plum',[[(x,y,z) for y,z in rounded(0,h,w,d,.48)] for x,h,w,d in [(0,0,4.4,3.7),(8,3.2,3.73,3.31),(17,2.46,4.61,3.39),(23,.22,3.62,2.84)]])
    for s in [-1,1]:
        for p,q,r,c in [((0,s*1.96,0),(9,s*1.81,3),.68,'ivory'),((9,s*1.81,3),(18,s*2.21,1.1),.48,'amber')]:
            line(c,p,q,r,6)
        # Two articulated-looking, layered lanceolate leaves.
        def leaf(x,y,z,w,d):
            return [(x,s*(y+t),z+v) for t,v in [(0,-d),(-w,0),(-.22*w,d),(.67*w,.74*d),(w,0)]]
        shape('Flight petal','sage',[leaf(3,2,1.23,1,1.67),leaf(10,4,4.83,3.29,1.81),leaf(18,5,6.37,3.39,1.39),leaf(26,4.72,7.33,.42,.24)])
        beam('Bark','ivory',(5,s*2.69,3.91),(17,s*5.22,7.65),.74,.46,5)
        beam('Tip','amber',(17,s*5.22,7.65),(26,s*4.72,7.4),.49,.14,5)
        for i in range(3):
            line('plum',(10+i*2,s*3.89,6.57+i*.25),(12+i*2,s*6.91,5.79+i*.32),.26,4)
    for z,r,h,c in [(1.32,4.45,3.29,'rubber'),(2.97,4.81,1.1,'ivory'),(3.86,3.6,.77,'sage'),(-.43,4.52,1.31,'plum'),(-1.52,3.79,1.02,'amber'),(-2.61,3.31,1.44,'rubber'),(-3.72,2.61,1.18,'light')]:
        disc('Emitter',c,(22,0,z),r,h,10)
    disc('Pilot','light',(22,0,4.31),1.53,.4,8)
def create():
    for n in old:pin(n)
    badge('tern');badge('briar');body();arm()
    for n,parts in library.items():
        rows=[]
        for m,a,b,c in triangles(parts):
            color=' '.join(str(i) for i in PALETTE[m])
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+c+b)
            rows.append(f'{color} {coords}\n')
        (DEST/(n+'.tri')).write_bytes(''.join(rows).encode('ascii'))
        print(n,len(rows),len(set(c for _,c,*_ in parts)))
def hinge(i):
    yaw=120*i
    return spin((10,0,1),(0,yaw,0)),yaw
if __name__=='__main__':create()
