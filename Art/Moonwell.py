"""Moonwell. Original closed castings made from anatomical sections and tapered ribbon lofts."""
import sys, math
from pathlib import Path
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
for home in [HERE,HERE.parents[2]/'Galleria'/'Architecture'/'Art']:
    if (home/'Galleria.py').is_file():
        sys.path.insert(0,str(home));break
import Galleria as g
from Galleria import part,models,box,side,face,hub,plate,rim,beam,tris,sides,cross,sub,add,dot,unit,rot,mul,loft,band,X,Y,Z
from math import pi,tau,sin,cos,radians
OUT=HERE.parent/'Content'/'Models'
names=('wolf','guard','hart')
titles=('Spirit Wolf','Shield Hound','Rift Hart')
keys='ink shade coat fur crest pale edge trim spirit rune eye'.split()
palette=('0a142b 182649 2a487a 477fba 88cdf8 d3efff 1c838a daa357 46bedc fff0ff ff355c',
         '191728 322838 5e3b3e 9e5947 d99555 fee4b3 225259 d0a05c 65c7bc fff0ff ff355c',
         '150f31 2a204f 563675 8751ab c699f7 eadfff 6b3889 d0a667 a789ff fff0ff ff355c')
def colors(i,preview=False):
    result=dict(zip(keys,palette[i].split()))
    if preview:result.update(rune='87ffe0',eye=('53ecf2','ffbb5f','d799ff')[i])
    return result
joints=('rump','heart','neck','skull','jaw','ear','ear','brush','tip')+('shoulder','wrist','pad')*2+('haunch','hock','pad')*2
folded=(0,1,3,7,9,10,12,13,15,16,18,19)
def filename(i,k,low):
    return 'moon_'+names[i]+'_'+joints[k]+('_lo' if low else '')
def cut(tags,polys):
    for j in range(len(tags)):
        label,old,pts,fs=polys[j]
        polys[j]=(label,tags[j],pts,fs)
def section(m,rows,n,title='Contour',axis=0):
    # ordered major axis, two center offsets and radii
    rings=[]
    for x,y,z,w,h in rows:
        ring=[]
        for k in range(n):
            a=tau*k/n
            u=y+cos(a)*w;v=z+sin(a)*h
            ring.append((x,u,v) if axis==0 else (u,v,x) if axis==2 else (u,x,v))
        rings.append(ring)
    loft(title,m,rings)
def plumes(m,path,n=6,title='Guard hair'):
    # Path holds x y z and transverse diameter radius.
    d=unit(sub(path[-1][:3],path[0][:3]))
    u=unit(cross(d,Z if abs(d[2])<.8 else Y));v=cross(d,u)
    loft(title,m,[[add(p[:3],add(mul(u,cos(k*tau/n)*p[3]),mul(v,sin(k*tau/n)*p[3]*.82))) for k in range(n)] for p in path])
def quill(m,a,b,r=2,title='Lock'):
    plumes(m,[(*a,r),(*add(mul(a,.53),mul(b,.47)),r*.79),(*b,.17)],5,title)
def cone(m,p,d,r,end=.25,n=6,title='Ferrule'):
    beam(m,p,add(p,d),r,end,n,title)
def ring(m,p,r,w,h,n=12):
    rim(m,p,r,w,h,n,1,label='Rivet surround')
def fascia(m,path,r):
    for a,b in zip(path,path[1:]):beam(m,a,b,r,n=5,label='Inlaid conduit')
def guardbadge(s,x,y,z,r,low):
    # High-contrast wing chevron over shield. Both sides independent of local armor paint.
    y*=s
    band('ink',y,2,[(x-1.03*r,z+.66*r),(x-r,z-.31*r),(x,z-1.26*r),(x+r,z-.31*r),(x+1.03*r,z+.66*r)],'Moonwatch enamel')
    for h in sides:
        band('rune',y+s*1.28,1,[(x+h*r*.07,z-.77*r),(x+h*r*.08,z-.10*r),(x+h*.89*r,z+.44*r),(x+h*.72*r,z-.23*r)],'Friend chevron')
    if not low:
        band('rune',y+s*1.3,.86,[(x,z+.04*r),(x+.24*r,z+.32*r),(x,z+.6*r),(x-.24*r,z+.32*r)],'Guiding star')
def rump(i,l):
    section('coat',[(-21,0,4,4,5),(-14,0,1,13,13),(0,0,0,16,16),(14,0,2,13,11),(24,0,3,9,10)],6 if l else 12,'Pelvis')
    if l:return
    for s in sides:
        sidecoat='crest' if i!=1 else 'edge'
        for k in range(3):
            plumes(('fur','coat',sidecoat)[k],[(9-k*3,s*(8+k*2),11-k*4,6),(-4-k*3,s*(12+k*1.5),10-k*4,5),(-18-k*2,s*(14+k),8-k*5,.2)],6,'Hip folds')
        for k in range(2):
            quill('trim' if k==0 else 'spirit',(-1,13*s,12-5*k),(-14,17*s,7-6*k),1.6)
    if i==1:
        for k in range(3):
            section('trim' if k==1 else 'edge',[(-16+k*10,0,10,8,6),(-8+k*10,0,11,12,8),(-5+k*10,0,9,11,6)],8,'Articulated back')
def chest(i,l):
    y=20 if i==1 else 15
    section('coat',[(-32,0,3,8,9),(-15,0,2,13,14),(1,0,0,y-1,19),(15,0,1,y,21),(24,0,4,y*.75,17),(30,0,9,5,6)],6 if l else 12,'Rib cage')
    section('pale',[(-12,0,-8,6,6),(10,0,-14,10,9),(22,0,-9,9,8),(31,0,0,4,5)],5 if l else 10,'Ruff')
    for s in sides:
        if i==1:
            band('edge',s*18,14,[(-9,10),(0,25),(14,28),(26,18),(27,1),(11,-12),(-6,-9)],'Aegis',.89)
            if not l:
                band('trim',s*25.1,2,[(-6,11),(1,23),(14,26),(24,16),(24,1),(10,-10),(-4,-8)],'Brass binding')
                band('edge',s*26.2,1.2,[(-4,11),(2,21),(14,24),(22,16),(22,2),(10,-8),(-2,-6)],'Verdigris')
                for k in range(3):
                    side('trim',1+k*7,s*20,22+k,5,8,7,1,'Castellated spine')
                    hub('ink',(3+7*k,s*27,17),1.66,1.2,8,Y)
                    hub('pale',(3+7*k,s*27.7,17),.89,1,6,Y)
                for k in range(3):
                    quill('trim' if k==0 else 'edge',(0,s*21,14-k*6),(-15-k*2,s*25,20-k*7),4.6,'Shield skirt')
            guardbadge(s,10,27.5,6,9,l)
        else:
            if i==0:
                for k in range(2 if l else 5):
                    plumes(('crest','fur','fur','crest','coat')[k],[(20,s*8,13-k*4,7),(6,s*14,17-k*5,6),(-15-k*2,s*(14+k),24-k*8,.18)],4 if l else 7,'Mantle')
            else:
                plumes('crest',[(24,6*s,8,8),(8,13*s,17,7),(-14,10*s,37,.2)],5 if l else 8,'Lunar feather')
                if not l:
                    for k in range(3):
                        plumes(['edge','fur','trim'][k],[(12,11*s,10-k*4,5),(-5,13*s,11-k*5,5),(-30,12*s,21-k*8,.18)],6,'Folded wing')
            band('trim',s*16,4,[(-2,10),(5,17),(18,15),(23,6),(16,-5),(6,-9)],'Mantle clasp')
            guardbadge(s,11,19.95,6,8.4,l)
        if not l:
            for k in range(3):
                quill('pale' if k!=1 else 'crest',(25,s*(5+k*2),3-k*4),(25-k*3,s*(6+k*2),-13-k*6),3.9)
            fascia('trim',[(-9,12*s,10),(-7,15*s,3),(-1,s*14,-7),(4,s*7,-18)],1.5)
def neck(i,l):
    h=19 if i==2 else 12
    section('fur',[(0,0,0,12,14),(8,0,h*.44,14,15),(17,0,h*.85,11,12),(21,0,h,8,8)],7 if l else 12,'Cervical arch')
    if not l:
        for s in sides:
            for k in range(3):
                quill(('crest','pale','fur')[k],(15,s*7,h+5-5*k),(-6,s*(11+k),h+16-k*8),5)
            plumes('trim',[(15,8*s,h+3,2),(8,14*s,h*.6,2.6),(13,10*s,-5,2.2),(19,0,-8,3)],7,'Gorget')
        for s in sides:beam('trim',(13,8*s,-3),(18,0,-4),1.8,2.4,6,'Anchor')
        hub('trim',(17,0,-4),5.65,4.5,10,X)
        hub('ink',(19,0,-4),5,2.8,10,X)
        hub('rune',(20.8,0,-4),3.5,1,6,X)
def antler(s,l):
    path=[(-1,6*s,10,3.3),(-4,12*s,21,3),(-16,18*s,31,2.7),(-22,24*s,43,2.35),(-35,29*s,56,.4)]
    plumes('trim',path,4 if l else 8,'Rift antler')
    for k,(x,y,z,r) in enumerate(path[1:-1]):
        tip=(x+9+k*2,y+s*(3+2*k),z+10+k*4)
        plumes('spirit' if k==1 else 'pale',[(x,y,z,r),(x+5,y+s*4,z+5,r*.7),(*tip,.2)],4 if l else 6,'Prong')
        if not l:
            cone('edge',(x,y,z-1),(-2,1.5*s,2),r*1.38,r*1.41,8)
            quill('rune',(x+4,y+s*4,z+4),(tip[0]+1,tip[1],tip[2]+2),1.1,'Spark')
    if not l:
        quill('trim',(-21,s*23,40),(-42,s*27,42),2.7,'Hind tine')
        quill('rune',(-27,s*26,47),(-37,s*30,58),1.3,'Star')
def ear(i,l):
    h=(18,16,20)[i];tilt=(-6,-11,-14)[i];w=7 if i!=2 else 5
    rows=[(-2,0,0,4,w*.69),(h*.3,-2,0,3.7,w),(h*.72,tilt*.63,0,2.7,w*.63),(h,tilt,0,.65,.49)]
    section('shade',rows,4 if l else 8,'Pinna',2)
    if not l:
        section('spirit' if i!=1 else 'trim',[(h*.08,3,0,1.2,w*.55),(h*.32,1.7,0,.95,w*.66),(h*.81,tilt*.7+1,0,.6,.55)],5,'Ear light',2)
        quill('crest',(-3,0,1),(tilt-1,0,h+2),3.7)
def skull(i,l):
    wide=i==1;hart=i==2
    w=14 if wide else 11;sn=22 if wide else 27
    section('fur',[(-12,0,1,6,6),(-7,0,1,w-.3,11),(3,0,2,w+.7,11),(10,0,1,w*.78,8),(14,0,0,6,5)],7 if l else 14,'Cranium')
    section('pale',[(6,0,-.8,8,5),(11,0,-1,w*.73,5.3),(sn-4,0,-2,6.4 if wide else 5.6,4.8),(sn,0,-2,5,3)],6 if l else 12,'Snout')
    section('ink',[(sn-3,0,.1,5.4,2.5),(sn+.6,0,.05,5,2.9),(sn+1.6,0,-.2,3,2)],6 if l else 10,'Nose')
    if not l:
        for s in sides:
            plumes('shade',[(sn-2,2.8*s,1,1.1),(sn+.1,3*s,1,.94),(sn+.7,2*s,.1,.42)],5,'Nostril')
            for j in range(3):
                hub('shade',(sn-9+j*1.9,(5.9-j*.12)*s,-2+j*.43),.61,1.2,5,Y)
        plumes('coat',[(7,0,6,4.6),(13,0,3.1,3.5),(sn-2,0,1.1,1.5)],7,'Nasal stripe')
    for s in sides:
        if hart:antler(s,l)
        # Recessed eyes sweep back under the temple and face partly forward.
        plumes('ink',[(2,s*(w+.25),4,3.9),(8,s*w,2.9,3.4),(12,s*(w-3.5),1.6,1.6)],5 if l else 9,'Orbital socket')
        plumes('eye',[(2,s*(w+3.5),4.7,.7),(7,s*(w+2.9),3.4,2.55),(11.6,s*(w-.81),2.4,.66)],4 if l else 8,'Spirit eye')
        plumes('trim' if wide else 'crest',[(13,s*(w-4),4.6,1.76),(7,s*(w+.2),6.8,2.7),(-5,s*(w+1.4),10,.33)],4 if l else 8,'Brow')
        if not l:
            beam('ink',(7,s*(w+5.05),2.1),(7,s*(w+5.13),4.51),.38,.27,5,'Iris')
            hub('pale',(7.76,s*(w+5.27),4.28),.44,.44,5,Y,'Glimmer')
            for k in range(3):
                plumes(('pale','crest','fur')[k],[(8,s*(w-3),-1-k*2,3.6),(0,s*w,-1-k,3.8),(-13-k*2,s*(w+4),5-k*6,.14)],6,'Ruff')
            fascia('spirit',[(9,(w+1)*s,-1),(4,(w+3.7)*s,-3),(1,(w+4)*s,-2)],.8)
            if not hart:
                cone('pale',(sn-8,s*4.75,-4.4),(1,0,-4.45),1.43,.13,6,'Canine')
                cone('pale',(sn-4.5,s*4.3,-4.3),(-.4,0,-2.8),1,.14,5,'Canine')
    if wide:
        section('edge',[(-13,0,6,9,8),(-5,0,7,16,10),(7,0,8,13,7),(14,0,7,3,1.8)],6 if l else 12,'Bastion cap')
        for s in sides:
            hub('trim',(-5,s*14,4),5,3,8,Y)
            if not l:
                ring('ink',(-5,s*16,4),4,1.3,1)
                hub('rune',(-5,s*16.5,4),2,1,6,Y)
        side('trim',-3,0,16,21,4,6,2,'Keeled brow')
    else:
        plumes('pale' if hart else 'crest',[(12,0,6,2),(1,0,11,4.7),(-13,0,15,.5)],5 if l else 8,'Forelock')
    # Third point on the friendly chevron remains visible from straight ahead.
    plate('rune',12,.93,[(0,5.6),(2,8),(0,11),(-2,8)],'Forehead star')
    if l:
        for s in sides:
            cone('crest',(-3,s*7,7),((-5,-11,-14)[i],s*6,(19,16,21)[i]),5.8,.53,5,'Ears')
        section('coat',[(4,0,-5,7,5),(15,0,-7,6,4),(sn,0,-7,3,2)],5,'Jaw')
def jaw(i,l):
    end=18 if i==1 else 22
    section('coat',[(-6,0,0,8,5),(2,0,-2,8,6),(9,0,-3,6,4),(end,0,-3,4,2)],9,'Mandible')
    section('pale',[(3,0,-5,6,4),(11,0,-5,6.2,2.9),(end+.2,0,-4,3,1.8)],8,'Chin')
    section('ink',[(5,0,1,5,1),(12,0,-.7,5,1.25),(end-.5,0,-1,3,.9)],8,'Tongue')
    if i!=2:
        for s in sides:cone('pale',(end-3,s*3.8,-3),(.43,0,3.77),.9,.1)
def brush(i,l):
    end=(24,24,14)[i]
    w=(7,5,4.5)[i]
    tip=(29,17,13)[i]
    rows=[(4,0,0,5,5),(-9,0,0,w,w),(-end,0,0,w,w+1)]
    if l:rows.extend([(-end-tip*.54,0,-.24*tip,w,w),(-end-tip,0,-tip*.28,.33,.4)])
    section('fur',rows,5 if l else 10,'Tail root')
    if not l:
        for s in sides:quill('crest',(-1,s*2,1),(-end-2,s*(w+.6),4),3)
        if i==1:
            for k in range(3):
                section('edge',[(-k*7-4,0,1,7,8),(-k*7-10.2,0,1,6,7)],8,'Tail link')
def tailtip(i,l):
    tip=(29,17,13)[i];w=(7.2,8.4,4.7)[i]
    section('crest',[(4,0,0,w*.67,w*.7),(-4,0,0,w,w+2),(-tip*.62,0,1,w*.8,w),(-tip,0,2,.8,.7)],10,'Brush end')
    for j in range(3):
        a=(j-1)*w
        plumes(('spirit','pale','spirit')[j],[(0,a*.5,4,3),(-tip*.55,a*.9,4,3.2),(-tip,a*.83,3+j*3,.23)],6,'Sparks')
    if i==1:ring('trim',(-8,0,0),10,1.8,6)
def upper(i,l,f):
    w=(8 if f else 10)+(1.1 if i==1 else -.9 if i==2 else 0)
    b=-1 if f else 1
    section('coat' if f else 'fur',[(5,0,0,5,6),(-5,b,0,w,w*.86),(-22,2*b,0,w*.85,w*.64),(-33,0,0,5.7,5.2)],6 if l else 10,'Scapula' if f else 'Thigh',2)
    if not l:
        for s in sides:
            plumes('crest',[(0,5*s,1,4),(b*3,w*s*.72,-9,4.5),(b*7,w*s*.57,-24,.24)],6,'Mantle scales')
            quill('trim',(2,w*s*.73,-13),(b*7,w*.6*s,-25),1.3)
        section('edge' if i!=1 else 'trim',[(-27,b,0,7,6),(-30,0,0,6,5.75)],9,'Tendon band',2)
def lower(i,l,f):
    bend=-1 if f else -6
    section('shade',[(4,0,0,4,4),(0,0,0,5.9,5.5),(-16,bend,0,4.8,4.1),(-29,-2,0,3,3),(-34,0,0,4,4)],5 if l else 9,'Carpus' if f else 'Hock',2)
    if l:
        section('pale',[(-31,0,0,3.5,3.5),(-36,1.35,0,4.35,4.25),(-38,1,0,2.7,3.2)],5,'Pastern',2)
        return
    section('edge', [(-12,bend,0,5,5),(-17,bend,0,5.6,5),(-26,-2,0,4,4)],8,'Cuff',2)
    section('spirit',[(-18,bend,0,5.75,5.12),(-21,bend*.74,0,5.3,5.05)],9,'Pulse strip',2)
    for s in sides:
        quill('trim',(0,4*s,-1),(bend+4,5*s,-17),1.67)
    if not f:quill('crest',(-7,0,-13),(-15,0,-10),3)
def pad(i,l):
    # Sole is exactly local Z -8. Toe gap is explicit in the hart's cloven hoof.
    w=(6.2,7.4,4.5)[i]
    section('ink' if i==2 else 'coat',[(4,-1,0,4,4),(0,0,0,5,w),(-5,2,0,7,w+.35),(-7.87,2,0,6,w)],8,'Metacarpal',2)
    for n in ([0,1] if i==2 else [-1,0,1]):
        y=(n-.5)*4 if i==2 else n*w*.59
        z=7 if n==0 else 6
        section('trim' if i==2 else 'pale',[(-1,z-1,y,2,1.7),(-5,z,y,4,2.1),(-8,z,y,4,1.98)],7,'Toe',2)
        cone('ink',(z+1,y,-5),(5,0,-1),1.3,.11,5,'Claw')
def stag(l):
    # Continuous bridge from forehead to an inclined narrow velvet nose.
    section('fur',[(-13,0,4,5,8),(-5,0,4,10,12),(2,0,3,10,12),(8,0,2,8,10),(16,0,-1,5.6,7),(25,0,-6,5.8,5.3),(31,0,-8.1,4,3.3)],7 if l else 14,'Hart forehead')
    section('pale',[(3,0,-2,6,6),(15,0,-4.2,5.9,5.3),(22,0,-6,6.1,4),(30,0,-9,4.8,3.3)],5 if l else 10,'Ivory muzzle')
    section('ink',[(26.5,0,-6,5.35,3.4),(29,0,-6.6,5.7,3.6),(32,0,-7.5,3.7,2.6)],6 if l else 10,'Soft muzzle')
    for s in sides:
        antler(s,l)
        # Round mobile eyes set laterally, away from the nose.
        hub('ink',(5,9*s,3.3),4.65,3.8,8 if l else 14,Y)
        hub('eye',(5.8,11.2*s,3.5),3.23,1.4,7 if l else 12,Y)
        plumes('pale',[(9,7*s,6,1.3),(4,10*s,8.6,2.1),(-4,11*s,8.8,.48)],4 if l else 7,'Velvet brow')
        if not l:
            hub('shade',(6,12*s,3.8),1.91,.55,10,Y)
            hub('pale',(6.77,12.33*s,4.66),.75,.36,8,Y)
            plumes('crest',[(15,s*4.7,-2,1.6),(7,8*s,-1,2.8),(-3,9*s,-5,.41)],7,'Velvet')
            plumes('ink',[(19,4.5*s,-8.8,.44),(25,s*5.9,-9.4,.61),(30,s*4.38,-10.2,.41)],5,'Smile')
            hub('shade',(29,5.65*s,-6),1.02,.78,9,Y)
            for j in range(3):
                hub('pale',(-4+4*j,10.2*s,1-j*1.3),.92-.16*j,.64,6,Y)
            cone('trim',(-2,6*s,10),(0,1.5*s,5),3.55,4,10,'Root')
            quill('pale',(-7,8*s,10),(-19,9*s,25),4)
            plumes('trim',[(-11,14*s,26,2.12),(-21,21*s,29,1.86),(-31,29*s,28,.1)],6,'Bloom branch')
            cone('rune',(-12,s*16,29),(9,s*10,11),1.6,.23)
        if l:cone('crest',(-4,s*7,8),(-14,s*11,17),6,.45,5,'Long ear')
    plumes('trim',[(18,0,4,.4),(5,0,13,3.7),(-11,0,22,.4)],5 if l else 8,'Signet')
    plumes('rune',[(13,0,7,.38),(8,0,12,2.2),(4,0,16,.26)],5,'Lode')
    if l:section('pale',[(4,0,-5,6,3),(20,0,-7,4,3),(29,0,-11,3,2)],5,'Chin')
def stag_jaw():
    section('crest',[(-5,0,2,6,5),(5,0,-1,5,4),(19,0,-6,4,2.2),(27,0,-7,3.55,1.7)],8,'Chin')
    section('shade',[(12,0,-3,4,2),(20,0,-5,4,2),(26.7,0,-5,2.5,1)],7,'Tongue')
def hoof():
    section('trim',[(4,0,0,3,3),(.5,0,0,5,4.33),(-3,1,0,4.83,4.13)],9,'Coronet',2)
    for sign in sides:
        section('ink',[(-1,1,sign*1.6,4,2.24),(-4,2,sign*2.16,5.5,1.95),(-8,3,sign*2.42,6,1.99)],8,'Cloven heel',2)
        section('pale',[(-2,4,sign*2,1.8,1),(-6,6.95,sign*2.24,2,1.68),(-7.98,7.45,sign*2.65,1.82,1.48)],7,'Cloven toe',2)
def adapt(i,k,l):
    # Smaller brisket, longer neck and loose dorsal mane. Scale taper around each bone pivot.
    if i!=2:return
    if k==1:
        for j in range(3 if not l else 1):
            plumes('spirit' if j==1 else 'crest',[(20-j*5,0,17,5-j*.25),(9-j*6,0,24,5-j*.25),(-4-j*8,0,31-j*3,.12)],5,'Dorsal fan')
    if k==3 or k==4:return
    for label,tag,p,fs in g.current:
        if k in (0,1,2):
            p[:]=[(x,.84*y,z)for x,y,z in p]
        if k==5:
            p[:]=[(x,y*1.09,z*1.14)for x,y,z in p]
        if k>8 and k%3!=2:
            p[:]=[(x*(.76 if k%3==1 else .92),y*.78,z)for x,y,z in p]

def build():
    for i in range(3):
        for l in [False,True]:
            for k in (folded if l else range(21)):
                name=filename(i,k,l)
                if name in models:continue
                part(name)
                if i==2 and k==3:stag(l)
                elif i==2 and k==4:stag_jaw()
                elif i==2 and k%3==2 and k>8:hoof()
                elif k<9:(rump,chest,neck,skull,jaw,ear,ear,brush,tailtip)[k](i,l)
                elif k%3==2:pad(i,l)
                else:(upper if k%3==0 else lower)(i,l,k<15)
                if k==1 and l:
                    section('fur',[(11,0,6,14,14),(23,0,11,14,14),(34,0,20,10,10)],6,'Neck')
                adapt(i,k,l)
def export():
    OUT.mkdir(exist_ok=True,parents=True)
    for name,parts in models.items():
        c=colors(names.index(name.split('_')[1]))
        rows=[]
        for tag,a,b,d in tris(parts):
            rows.append(' '.join([*[str(q)for q in bytes.fromhex(c[tag])],*[f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+d]]))
        (OUT/(name+'.tri')).write_bytes(('\n'.join(rows)+'\n').encode('ascii'))
    print(len(models),'meshes')
    for i in range(3):
        for l in (False,True):
            print(names[i],'far' if l else 'near',sum(len(list(tris(models[filename(i,k,l)])))for k in (folded if l else range(21))))
if __name__=='__main__':build();export()







