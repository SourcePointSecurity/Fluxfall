"""Model and audit the Wildhunt armor mechanisms.

Run python -B Art/WildhuntForge.py --write after changing a casting.
Without arguments this compares the native table to the source models.
Uses the same closed lofts and coordinate system as the original bodies.
After running WildhuntForgeStudio.py in Blender, --publish copies the portable
scene and its unmodified still to Art and Previews. --check-scene verifies them.
Use --captures path/to/Saved/Screenshots on a 16:9 -FluxHunt -FluxShots
render to check projected warning colors and release changes with Pillow.
"""
from pathlib import Path
from collections import Counter
from math import radians, cos, sin, sqrt, pi
import sys
sys.dont_write_bytecode = True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Wildhunt as w

HERE = Path(__file__).resolve().parent
TABLE = HERE.parent/'Source/Flux/WildhuntForge.inl'
COATS = dict(black=0x111a2d, iron=0x42556b, steel=0xb2c2ce, pearl=0xdbe4ea, brass=0xe8ac50,
             oxide=0xa24d27, blue=0x2857c6, navy=0x15276b, lime=0x9abf33, leaf=0x495d24,
             wine=0x442259, iris=0x9745ca, bone=0xe9d3a7, ice=0x80e6ff,
             tell=0xff3886, chip=0x171923, cut=0xe08b44, ember=0xff6233)
ORDER = ('Kite','Shoulder','Helm','Sickle','Fang','Brake','Shutter')
WEAR = ('chip','cut','ember')


def panel(color,x,depth,outline,edge=.11):
    """Broad burnished front, sharp shoulder line, narrower back."""
    y,z = [sum(axis)/len(axis) for axis in zip(*outline)]
    w.loft('Fluted plate',color,[[(x+dx*depth,y+(u-y)*s,z+(v-z)*s) for u,v in outline]
           for dx,s in ((-.5,.86),(-.29,1),(.2,1),(.5,1-edge))])


def stud(x,y,z,r,trim='brass',center='black'):
    w.hub('black',(x,y,z),r,r*.6,10)
    w.hub(trim,(x+.34*r,y,z),r*.82,r*.18,10)
    w.hub(center,(x+.5*r,y,z),r*.48,r*.23,6)


def slash(x,y0,z0,y1,z1,width):
    """Steel beneath a diagonal spall. This layer is revealed on damage."""
    size = max(1e-4,((y1-y0)**2+(z1-z0)**2)**.5)
    a,b = width*(z1-z0)/size,width*(y0-y1)/size
    p,q = y0*.63+y1*.37,z0*.63+z1*.37
    for j,(pig,shrink) in enumerate((('chip',1.),('cut',.65),('ember',.24))):
        outline = [(y0,z0),(p+a*shrink,q+b*shrink),(y1,z1),(p-a*shrink,q-b*shrink)]
        w.plate(pig,x+j*.125,.14,outline,shrink=.99)


def tooth(points,base,face,edge='steel'):
    """A tapered cross section runs along a curved trajectory."""
    rings=[]
    for x,y,z,width,half in points:
        rings.append([(x+u*half,y+v*width,z) for u,v in
                      ((-.82,-.63),(0,-1),(.8,-.61),(1,.1),(.68,.66),(-.13,1),(-.9,.62))])
    w.loft('Forged spine',base,rings)
    for j,(a,b) in enumerate(zip(points,points[1:])):
        x,y,z,r,d = a
        l,m,n,s,e = b
        w.beam(face,(x+d,y,z),(l+e,m,n),r*.38,max(.28,s*.38),5)
        if j+2<len(points):
            w.beam(edge,(x+d*.5,y+.76*r,z),(l+e*.5,m+.76*s,n),min(1.15,r*.2),min(.83,s*.2),5)


def kite():
    # The two hinged bevels form a split crest around the existing projector.
    w.part('Kite')
    panel('black',1,6,[(-5,-18),(5,-28),(10,-6),(10,14),(5,25),(-5,16)])
    panel('blue',4.4,2.2,[(-4,-16),(4,-24),(8,-6),(8,12),(5,22),(-3,13)])
    w.plate('pearl',5.8,.8,[(-2,-9),(4,-20),(6,-8),(2,-3)])
    w.plate('tell',6.25,.65,[(1,-9),(4,-16),(4,-10),(2,-7)])
    tooth([(-.5,3,8,7,5),(-1,6,21,7,4.7),(-3,10,32,5.1,3.4),
           (-5,10,40,3,2.2),(-9,6,48,.54,.6)],'iron','steel','brass')
    w.beam('tell',(4.7,2,11),(1.4,7,27),1.2,.5,5)
    stud(6.1,2.5,0,6.4,'brass','tell')
    for k in range(3):
        w.beam('brass',(6.3,3,-5-k*2.3),(6.3,6,-4-k*2.3),.57,n=4)
    slash(6.1,.5,13,6.1,8,1.25)


def shoulder():
    w.part('Shoulder')
    panel('black',5,20,[(-19,-4),(-13,15),(1,24),(16,17),(22,-2),(14,-11),(-6,-10)])
    panel('steel',14,7,[(-17,1),(-11,14),(1,21),(15,15),(19,-1),(11,-7),(-5,-6)])
    panel('navy',18,3,[(-14,4),(-8,13),(0,18),(13,12),(16,1),(5,-3),(-6,-2)])
    w.plate('blue',20,2,[(-11,5),(0,16),(11,10),(14,3),(2,0)])
    for i in range(3):
        w.plate('brass',21.1,.65,[(2+i*3,4),(i*3,9),(1.7+i*3,10),(3.8+i*3,5)])
    stud(20,-5,6,4,'steel','tell')
    for n in range(2):
        y=7+n*9
        tooth([(-1,y,6,6,5),(-4,y+2,18-5*n,4.3,3.6),
               (-10,y+7,34-6*n,.68,.72)],'black','blue','steel')
    w.beam('steel',(-6,17,-2),(12,17,-2),3.2,2.5,8)
    slash(21.5,-7,11,4,4,1.5)


def helm():
    w.part('Helm')
    # Cheek guards leave a clear recess for the original command visor.
    for s in (-1,1):
        panel('navy',11,8,[(s*y,z) for y,z in ((12,-5),(17,-14),(23,-4),(22,5),(14,9))])
        w.plate('steel',15.8,1,[(s*y,z) for y,z in ((14,-4),(17,-11),(21,-3),(20,2))])
        tooth([(-4,s*17,-3,4,6),(-6,s*19,8,4.5,5.4),(-11,s*22,16,3,4),
               (-20,s*26,29,.65,.9)],'black','brass','blue')
        w.beam('iron',(4,s*15,-7),(7,s*12,-17),2,1,6)
        w.beam('blue',(18.4,s*16,8),(18.2,s*9,5),2.5,1.32,5)
    panel('steel',-2,17,[(-11,7),(-7,16),(0,24),(7,16),(11,7)])
    panel('blue',6,4,[(-7,8),(0,21),(7,8),(0,5)])
    w.plate('brass',8.5,1,[(-3,11),(0,17),(3,11),(0,8)])
    w.beam('tell',(9.1,0,10),(9.1,0,14),1,.45,5)
    slash(8.55,-5,10,-.7,14,1.1)


def sickle():
    # Protective chitin around the mortar cup swings clear at full draw.
    w.part('Sickle')
    tooth([(-2,0,-6,7.9,7.1),(0,2,9,9.8,8.1),(2,9,23,10.5,7.2),
           (6,15,36,7.8,6.1),(11,15,47,4.3,4.8),(14,10,58,.8,.6)],
          'leaf','lime','bone')
    panel('black',9,3,[(-5,1),(-3,15),(6,24),(12,13),(6,1)])
    panel('lime',11,2.1,[(-4,4),(-1,15),(6,21),(10,14),(6,3)])
    w.beam('tell',(12.8,6,19),(14.7,11,31),1.9,1.12,5)
    w.beam('tell',(14.7,11,31),(16.1,13,43),1.12,.46,5)
    for k in range(3):
        y,z = 6+k*5,9+k*9
        w.beam('black',(-1,y,z),(-6,y+12,z+8),4.5,1,6)
        w.beam('bone',(-5,y+10,z+7),(-8,y+14,z+11),1.6,.32,5)
    stud(11.3,1.3,5,6.3,'oxide','tell')
    for j in range(2):
        w.beam('steel',(12.4,-1+j*3,11),(12.4,2+j*3,16),.63,n=4)
    slash(12.72,-.3,15,7,11,1.6)


def fang():
    w.part('Fang')
    panel('black',2,10,[(-5,-6),(-2,7),(7,12),(13,7),(12,-4),(3,-11)])
    panel('lime',7,4,[(-2,-3),(1,6),(7,10),(11,6),(10,-3),(4,-8)])
    # Hooked blades travel forward and curl inward, below the weak point.
    route=[(4,5,-1,6.3),(11,8,-6,5),(19,4,-12,3.7),(24,-4,-16,2.7),(29,-13,-14,.6)]
    for j,(a,b) in enumerate(zip(route,route[1:])):
        w.beam('iron' if j<2 else 'bone',a[:3],b[:3],a[3],b[3],7)
        w.beam('oxide' if j<2 else 'steel',(a[0],a[1]+a[3]*.6,a[2]+a[3]*.6),
               (b[0],b[1]+b[3]*.6,b[2]+b[3]*.6),a[3]*.37,b[3]*.37,5)
    w.beam('black',(7,5,3),(23,7,-4),3.7,.66,6)
    w.beam('lime',(6,7,4),(21,9,-2),2,.45,5)
    stud(9.8,4,4,4.4,'bone','tell')
    slash(10.4,4,-3,9,2,1.36)


def brake():
    w.part('Brake')
    # Three separate quills leave sky between their leading edges.
    for j,(reach,rise) in enumerate(((39,37),(53,12),(47,-12))):
        x=-3+j*3.2
        y=reach
        z=rise
        w.beam('black',(x-1,0,0),(x-14,y,z),5.9,1.12,7)
        w.beam('iris',(x+3,4,2),(x-11,y,z),2.8,.78,6)
        w.beam('steel',(x+1,11,2+rise*.22),(x-7,y-2,z+3),1.8,.6,5)
        w.beam('tell' if j==1 else 'ice',(x-2,y*.69,z*.69),(x-10,y+3,z+1),1.46,.26,5)
        for k in (0,1):
            t=.33+.17*k
            w.beam('wine',(x-3,y*t,z*t),(x-11,y*t+8,z*t-8),3.6,1,5)
    panel('iron',4,8,[(-7,-5),(3,-13),(17,-9),(22,7),(8,13),(-6,7)])
    panel('iris',9,4,[(-4,-4),(6,-10),(15,-6),(18,6),(6,10),(-3,4)])
    stud(11,3,0,8,'steel','tell')
    w.beam('black',(12,12,-5),(12,16,5),1.1,n=5)
    slash(12.25,7,7,16,2,1.4)


def shutter():
    # Kept outside the optical bore in every state, including recoil.
    w.part('Shutter')
    def race(m,x,r,t,d,a,b,n):
        w.rim(m,(x,0,0),r,t,d,n,arc=(radians(a),radians(b)))
    race('black',0,26.5,9.1,9.1,-77,77,14)
    race('steel',4.4,25,6,2.4,-75,75,14)
    race('wine',5.9,24,4,1.1,-69,69,12)
    for a in (-64,-18,28):
        race('tell',6.9,23,1.9,.9,a,a+33,4)
    for i in range(3):
        ang=radians((i-1)*48)
        y,z=25*cos(ang),25*sin(ang)
        w.beam('iris',(-9,y,z),(5,y,z),4.6,3.8,7)
        stud(6,y,z,3.5,'iron','steel')
    w.beam('iron',(-15,18,0),(-3,25,0),3,n=7)
    slash(7.6,19,-6,23,-14,1.35)


def build():
    for make in (kite,shoulder,helm,sickle,fang,brake,shutter):
        make()


def packed():
    out=['// Generated by Art/WildhuntForge.py --write. Points are local hundredths of a centimetre.',
         '#pragma once','namespace WildhuntVisual::Forge','{',
         'enum class EPart : uint8 {'+','.join(ORDER)+'};',
         'struct FPoint {int16 X,Y,Z;};',
         'struct FTri {uint16 A,B,C;uint8 Paint;};',
         'struct FCasting {int First,Count;};',
         'static constexpr unsigned Coats[]={'+','.join(f'0x{v:06x}' for v in COATS.values())+'};',
         'static constexpr int Signal='+str(list(COATS).index('tell'))+',Scuff='+str(list(COATS).index('chip'))+';']
    points={}
    faces=[]
    ranges=[]
    counts=[]
    for key in ORDER:
        start=len(faces)
        edges=Counter()
        volume=0.
        glow=damage=0
        for coat,*triangle in w.tris(w.models[key]):
            p=[tuple(round(v*100) for v in point) for point in triangle]
            assert max(abs(a) for v in p for a in v)<12000
            a,b,c=p
            normal=w.cross(w.sub(c,a),w.sub(b,a))
            assert w.dot(normal,normal)>0, (key,p)
            volume+=w.dot(a,normal)
            edges.update(((a,b),(b,c),(c,a)))
            ids=[points.setdefault(v,len(points)) for v in p]
            faces.append(tuple(ids+[list(COATS).index(coat)]))
            glow+=coat=='tell'
            damage+=coat in WEAR
        assert volume>0 and glow and damage
        assert all(edges[a,b]==edges[b,a] for a,b in edges)
        ranges.append((start,len(faces)-start))
        counts.append(ranges[-1][1])
    assert len(points)<65536
    totals=(2*counts[0]+sum(counts[1:3]),2*sum(counts[3:5]),2*sum(counts[5:]))
    assert 1500<=min(totals)<=max(totals)<=3300,totals
    for label,rows in (('FPoint Points',list(points)),('FTri Faces',faces),('FCasting Layout',ranges)):
        out.append('static constexpr '+label+'[]={' )
        for i in range(0,len(rows),6):
            out.append(' '+''.join('{'+','.join(map(str,row))+'},' for row in rows[i:i+6]))
        out.append('};')
    out.extend(('}',''))
    print('WildhuntForge sealed castings PASS',len(points),'points',len(faces),'faces',totals,'triangles per enemy')
    return '\n'.join(out)


FAMILIES = (('Kite','Kite','Shoulder','Helm'),('Sickle','Sickle','Fang','Fang'),
            ('Brake','Brake','Shutter','Shutter'))
JOINTS = (('shield','shield','cannon','core'),('pod','pod','body','body'),
          ('left','right','core','core'))


def move(kind,i,c,k=0,h=0,wave=0,flutter=0,wear=0):
    """Local hinge transform used for the bounded chassis study."""
    s=1 if i%2 else -1
    if kind=='Kite':
        arc=-13+(7 if i else 33)*c
        return (36.5+c,-6+s*(23+c),1+3*c),(4*c-6*k,s*(4+5*c),s*(arc-6*h+3*wear)),s
    if kind=='Shoulder':
        return (-6-1.5*k,10+2.3*c,12+3.2*c+wave-2*k),(-8+11*c+7*k,-4+7*wave,3+17*c+3*h+8*wear),1
    if kind=='Helm':
        return (-1-k,0,1+2.8*c-.9*h),(2+9*c-6*h,1.6*wave,1.2*wave-4*wear),1
    if kind=='Sickle':
        return (-23,s*(24+2*c),6+c-1.4*k),(3+6*c+6*k,-s*(9*c+2*wave),s*(-8+48*c+7*k+2.7*wave-7*wear)),s
    if kind=='Fang':
        return (36+4*c,s*(22+1.5*wave),-2+2*c),(-5+19*c+3*wave-5*k,s*(-9+31*c+3*wave-5*h),s*(5-9*c+4*h)),s
    if kind=='Brake':
        return (-8,s*26,7+2*c),(4*flutter-7*k,s*(9-18*c+4*flutter),s*(22-41*c-4*flutter+13*k+5*wear)),s
    return (30+7*c-6*k,s*(6.4*(1-c)+1.8*k),0),(0,0,s*(19*(1-c)+8*k)),s


def apply(point,pos,rot,sign=1):
    x,y,z=point
    pitch,yaw,roll=map(radians,rot)
    y*=sign
    y,z=y*cos(roll)+z*sin(roll),z*cos(roll)-y*sin(roll)
    x,z=x*cos(pitch)-z*sin(pitch),z*cos(pitch)+x*sin(pitch)
    x,y=x*cos(yaw)-y*sin(yaw),y*cos(yaw)+x*sin(yaw)
    return x+pos[0],y+pos[1],z+pos[2]


def clearance(key,verts,faces):
    """Distance to the actual projected triangles, including their edges.

    Clip behind the end of the mortar deck or the upper helmet rim before
    checking the corresponding axial opening. A sliver across the center
    would be missed by a vertex-only clearance estimate.
    """
    rr=1e12
    level=25. if key=='Sickle' else 10. if key=='Helm' else None
    if key=='Sickle':
        pts=[(x+26,y,z) for x,y,z in verts]
    else:
        offset=6 if key=='Kite' else 0
        pts=[(y+offset,z,x) for x,y,z in verts]
    for i,j,k in faces:
        poly=[pts[i],pts[j],pts[k]]
        if level:
            if all(p[2]<level for p in poly):
                continue
            ring=[]
            for (x,y,z),(a,b,c) in zip(poly,poly[1:]+poly[:1]):
                if z>=level:
                    ring.append((x,y,z))
                if (c>=level)!=(z>=level):
                    t=(level-z)/(c-z)
                    ring.append((x+(a-x)*t,y+(b-y)*t,level))
            poly=ring
        positive=negative=False
        for (x,y,_),(a,b,_) in zip(poly,poly[1:]+poly[:1]):
            cross=x*b-y*a
            positive|=cross>1e-9
            negative|=cross<-1e-9
            dx,dy=a-x,b-y
            t=min(1,max(0,-(x*dx+y*dy)/max(1e-12,dx*dx+dy*dy)))
            rr=min(rr,(x+t*dx)**2+(y+t*dy)**2)
        if positive!=negative:
            return 0.
    return sqrt(rr)


def study():
    samples=0
    points={}
    faces={}
    for key in ORDER:
        indices={}
        faces[key]=[tuple(indices.setdefault(tuple(round(v*100)*.01 for v in p),len(indices)) for p in tri)
                    for _,*tri in w.tris(w.models[key])]
        points[key]=list(indices)
    gap={key:1e6 for key in ('Kite','Shutter','Sickle','Fang','Helm')}
    for kind,keys in enumerate(FAMILIES):
        for i,key in enumerate(keys):
            for tick in range(21):
                c=tick/20
                for stage in range(3):
                    k,h=int(stage==1),int(stage==2)
                    loc=move(key,i,c,k,h,stage-1,stage-1,c)
                    local=[apply(p,*loc) for p in points[key]]
                    samples+=1
                    if key in ('Kite','Shutter','Sickle','Helm'):
                        gap[key]=min(gap[key],clearance(key,local,faces[key]))
                    if key=='Fang':
                        gap[key]=min(gap[key],min(apply(p,(-1.6*k,0,39.5-3*k),(-4*k,0,5*h))[2] for p in local))
    print('WildhuntForge pose study',samples,'clearance cm', {a:round(b,2) for a,b in gap.items()})
    assert samples==756 and gap['Kite']>12 and gap['Shutter']>12
    assert gap['Sickle']>13 and gap['Fang']>3 and gap['Helm']>7


def sections():
    """Count real source swatches, preserving each original warning channel.

    Confirm the three moving light targets still have one unambiguous
    signal, and give each healthy enemy a section budget no higher than
    that of the original flat-painted rig.
    """
    models=HERE.parent/'Content/Models'
    bodies=('body core leg leg shield cannon','body core leg leg leg leg leg leg pod','body core tail left right')
    focus=('shield','pod','core')
    for n,family in enumerate(w.NAMES):
        prior=base=0
        for part in bodies[n].split():
            data=(models/f'{family}_{part}.tri').read_bytes().splitlines()
            colors={tuple(map(int,line.split()[:3])) for line in data}
            emitters=[(r,g,b) for r,g,b in colors if (r>225 and g<65) or (b>220 and g>180 and r<140)]
            assert len(emitters)<len(colors)
            if part==focus[n]:
                # Fourfold linear emission exceeds 2 at an sRGB value of 188.
                targets=[v for v in emitters if (v[2]>=188 and v[1]>v[0] if n==0 else v[0]>=188 and v[2]>v[1])]
                assert len(targets)==1, (family,targets)
            prior+=len(colors)
            base+=1+len(emitters)
        healthy=base+2*len(FAMILIES[n])
        assert healthy<=prior, (family,prior,healthy)
        print(f'WildhuntForge surfaces PASS {family} original={prior} far={base} healthy={healthy} damaged={healthy+4}')


def check_captures(folder):
    """The three fixed camera views in the existing Unreal HuntTest trial."""
    from PIL import Image
    fixtures=(('Prism',550,342,40,48),('Weevil',665,351,43,27),('Sentry',625,352,24,24))
    for index,(name,x,y,hx,hy) in enumerate(fixtures):
        frames=[]
        for label in ('Tell','Release'):
            with Image.open(folder/f'Hunt{name}{label}.png') as image:
                width,height=image.size
                assert width>=1280 and width*9==height*16, image.size
                rgb=image.load()
                frames.append([rgb[int(i*width/1280),int(j*height/720)][:3]
                               for i in range(x-hx,x+hx) for j in range(y-hy,y+hy)])
        tell,release=frames
        if index==0:
            lit=sum(g>145 and b>170 and b-r>66 for r,g,b in tell)
        elif index==1:
            lit=sum(r>195 and b>140 and r-g>60 and b-g>40 for r,g,b in tell)
        else:
            lit=sum(r>180 and g>100 and r-b>45 and g-b>20 for r,g,b in tell)
        response=sum(sum(abs(v-w) for v,w in zip(a,b))>60 for a,b in zip(tell,release))
        assert lit>65 and response>len(tell)*.05, (name,lit,response)
        print(f'WildhuntForge warning PASS {name} illuminated={lit} changed={response}')


def scene_files(publish):
    """Keep the two packed image references and the render path relative."""
    sys.path.insert(0,str(HERE.parent))
    from Rounds import PortableScenes as portable
    from struct import unpack
    stage=HERE.parent/'Saved/Release13/Atelier53'
    scene=HERE/'WildhuntForge.blend'
    still=HERE.parent/'Previews/WildhuntForge.png'
    blob=portable.portable_scene(stage/'Art'/scene.name if publish else scene)
    # Verify the entire embedded surface, including its alpha wear mask.
    raw=b''.join(portable._unpack(frame,size) for frame,size in portable._frames(blob))
    texture=(HERE/'T_MechPlate.tga').read_bytes()
    assert len(texture)==18+4096*4096*4 and raw.count(texture)==1
    assert raw.count(b'//T_MechPlate.tga')==2
    assert raw.count(b'//Renders/WildhuntForge.png')==1
    assert not portable._USER.search(raw)
    image=(stage/still.name if publish else still).read_bytes()
    assert image[:8]==b'\x89PNG\r\n\x1a\n' and unpack('>II',image[16:24])==(1664,678)
    if publish:
        scene.write_bytes(blob)
        still.write_bytes(image)
    assert scene.read_bytes()==blob==portable.portable_scene(scene)
    assert still.read_bytes()==image
    print('WildhuntForge portable PASS embedded=4096x4096 texture_bytes=%d relative=3 scene=%d still=%d' %
          (len(texture),len(blob),len(image)))


if __name__=='__main__':
    build()
    text=packed()
    study()
    sections()
    if '--write' in sys.argv:
        TABLE.write_text(text,encoding='ascii',newline='\n')
    assert TABLE.read_text(encoding='ascii')==text
    if '--publish' in sys.argv or '--check-scene' in sys.argv:
        scene_files('--publish' in sys.argv)
    if '--captures' in sys.argv:
        check_captures(Path(sys.argv[sys.argv.index('--captures')+1]))
