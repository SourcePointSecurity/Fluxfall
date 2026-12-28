"""Vector weapon stage. Stock Python builds indexed, editable primitives for Blender and matching runtime triangles."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parent
HANDS=ROOT if (ROOT/'Highline.py').exists() else ROOT.parents[1]/'Highline'/'Hands'
sys.path.insert(0,str(HANDS))
import Highline as hl
from Highline import *
DEST=ROOT if ROOT.name!='Art' else SRC
RIGS=('recurve','rampart','dynamo','skipper')
TIPS=(66,67,64,58)
STROKES=(6,4.5,5,3)
PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in dict(
    black='10151d',graph='283342',steel='73859c',silver='c6d0dc',white='eee9d6',lime='bbdc33',ice='47eaff',
    red='c13a31',clay='85392a',brown='583024',gold='d79d4c',orange='ff9e1d',hot='ff3924',emerald='146560',
    brass='c38140',verdigris='49998d',opal='b49adf',violet='fa37dc',cobalt='2168a5',blue='12395e',coral='ee6648').items()})
sides=(-1,1)
def begin(name,suffix):start(name+'_'+suffix)
def station(mat,rows,label='Extrusion'):
    shape(label,mat,[[(x,y,z) for y,z in rounded(y0,z0,dy,dz,ch)] for x,y0,z0,dy,dz,ch in rows])
def box(mat,x,y,z,w,h,d,b=0,rot=(0,0,0),label='Block'):
    def point(v):return add((x,y,z),spin(v,rot))
    if b==0:
        shape(label,mat,[[point((p,t,u)) for t,u in [(-h/2,-d/2),(h/2,-d/2),(h/2,d/2),(-h/2,d/2)]] for p in [-w/2,w/2]])
    else:
        b=min(w*.39,h*.39,d*.39,b)
        shape(label,mat,[[point((p,t,u)) for t,u in rounded(0,0,h-k,d-k,b*.75)] for p,k in [(-w/2,b),(-w/2+b,0),(w/2-b,0),(w/2,b)]])
def extrusion(mat,verts,a,width,axis=1,draft=1,label='Casting'):
    x0,y0=[sum(v)/len(v) for v in zip(*verts)]
    def p(x,y,q,f):
        x=x0+(x-x0)*f;y=y0+(y-y0)*f
        return [(q,x,y),(x,q,y),(x,y,q)][axis]
    shape(label,mat,[[p(x,y,q,f) for x,y in verts] for q,f in [(a-width/2,1),(a+width/2,draft)]])
def tube(mat,p,r,len_,axis=0,n=12,label='Sleeve'):
    v=mul((X,Y,Z)[axis],len_*.5)
    beam(label,mat,sub(p,v),add(p,v),r,None,n)
def wire(mat,path,r=.14,n=6):
    for a,b in zip(path,path[1:]):beam('Conduit',mat,a,b,r,None,n)
def polar(p,r,t,depth=0,axis=0):
    s,c=sin(radians(t)),cos(radians(t))
    return add(p,((depth,r*c,r*s),(r*c,depth,r*s),(r*c,r*s,depth))[axis])
def arc(mat,p,outer,inside,length,n=16,axis=0,a=0,b=360,lip=0,label='Bearing'):
    # True openings. Only close the two ends on incomplete arcs.
    assert 0<inside<outer and lip<length/2
    closed=b-a==360
    lo,hi=-length/2,length/2
    profile=[(lo,inside),(lo,outer),(hi,outer),(hi,inside)]
    if lip:profile=[(lo,inside),(lo,outer-lip),(lo+lip,outer),(hi-lip,outer),(hi,outer-lip),(hi,inside)]
    m=len(profile)
    pts=[polar(p,r,a+(b-a)*i/n,x,axis) for i in range(n+int(not closed)) for x,r in profile]
    faces=[]
    for i in range(n):
        j=(i+1)%n if closed else i+1
        for k in range(m):
            t=(k+1)%m
            faces.append((i*m+k,j*m+k,j*m+t,i*m+t))
    if not closed:faces.extend([tuple(range(m)),tuple(reversed(range(n*m,(n+1)*m)))])
    vol=sum(dot(pts[f[0]],cross(pts[f[j]],pts[f[j+1]])) for f in faces for j in range(1,len(f)-1))
    assert abs(vol)>1e-7
    hl.active.append((label,mat,pts,[f if vol>0 else f[::-1] for f in faces]))
def bolt(p,normal=Y,r=.39,m='steel'):
    # Recessed dark counterbore, hex head and slot.
    beam('Pocket','black',add(p,mul(normal,-.08)),add(p,mul(normal,.071)),r,None,8)
    beam('Bolt',m,add(p,mul(normal,.061)),add(p,mul(normal,.122)),r*.71,None,6)
    u=X if normal[0]==0 else Y
    panel('Drive','black',add(p,mul(normal,.126)),u,cross(normal,u),r*.78,r*.19,.018,0)
def slant(mat,x,y,z,n,stride,rise,w=.41,angle=24):
    for j in range(n):box(mat,x+j*stride,y,z,w,.082,rise,rot=(angle,0,0),label='Hash')
def scale(mat,x,y,z,count,space,axis=0,w=.1):
    for j in range(count):
        k=.53 if j%4==0 else .28
        if axis==0:box(mat,x,y+j*space,z+k/2,.084,w,k,label='Scale')
        elif axis==1:box(mat,x+j*space,y,z+k/2,w,.084,k,label='Scale')
        else:box(mat,x+j*space,y+k/2,z,w,k,.084,label='Scale')
def number(mat,x,y,z,text,h=.71):
    for j,num in enumerate(text):
        cy=y+(j-(len(text)-1)/2)*h*1.27
        bits=[119,36,93,109,46,107,123,37,127,111][int(num)]
        for k,(a,b,flat) in enumerate([(0,1,1),(-.46,.5,0),(.46,.5,0),(0,0,1),(-.46,-.5,0),(.46,-.5,0),(0,-1,1)]):
            if bits&(1<<k):box(mat,x,cy+a*h,z+b*h,.062,h*(.85 if flat else .17),h*(.175 if flat else .79),label='Digits')
def faceplate(x,y,z,width,height,c,code,h=.57):
    box('steel',x+.36,y,z,1,width+.36,height+.34,.14,label='Widget')
    box('black',x-.12,y,z,.3,width,height,.11,label='Glass')
    number(c,x-.32,y,z,code,h)
    for s in sides:
        bolt((x-.27,y+s*(width*.5-.32),z),(-1,0,0),.19)
def dial(p,r,accent,theta):
    x,y,z=p
    tube('graph',(x+.68,y,z),r*1.04,1.64,0,20)
    arc('steel',p,r,r*.82,.65,20,lip=.12)
    tube('black',(x-.17,y,z),r*.83,.25,0,20)
    for j in range(15):
        a=221-j*18.7
        u=polar(p,r*.69,a,-.346)
        box(accent if j>11 else 'silver',*u,.084,r*(.21 if j%3==0 else .106),.091,rot=(0,0,-a),label='Ticks')
    a=polar(p,r*.61,theta,-.4)
    beam('Needle',accent,(x-.4,y,z),a,.14,.052,5)
    tube('steel',(x-.46,y,z),r*.138,.22,0,8)
def spine(primary,accent,width,vertical=False):
    # The only shared weapon profiles are the standardized grip and safety interface.
    extrusion('graph',[(-5.2,1.21),(1,1),(1,-2.43),(-1.85,-11.84),(-6.7,-11.32),(-4.86,-3.93)],0,4.05,label='Firing grip')
    for s in sides:
        extrusion('black',[(-4.22,-2),(-.55,-2),(-2.71,-10.62),(-5.86,-10.1)],s*2.04,.29)
        for j in range(7):box('graph',-2.66-.32*j,s*2.22,-3.12-1.09*j,2.76,.24,.52,rot=(9,0,0),label='Finger ridges')
        box('graph',-1.51,s*(width-.38),1.3,6.2,1.16,2.86,.34)
        bolt((-3.51,width*s+s*.18,1.23),mul(Y,s),.48)
        tube('black',(-.11,s*(width+.2),1.15),.98,.54,1,12)
        box(primary,.86,s*(width+.53),1.33,2.91,.53,.72,.14,(12,0,0),'Safety')
        box(accent,1.73,s*(width+.812),1.53,.34,.091,.51,rot=(12,0,0))
        for j in range(3):
            box('silver',-1.53+j*.46,s*(width+.25),2.45+j*.045,.21,.11,.36,rot=(24,0,0))
    wire('graph',[(.65,0,-4.96),(4.64,0,-4.93),(5.23,0,-3.93),(5.11,0,.16)],.45)
    wire('steel',[(2.65,0,-.26),(2.08,0,-2.21),(2.94,0,-3.59)],.33)
    box('black',-4.23,0,-11.68,5.76,4.34,1.04,.41)
    if vertical:
        station('graph',[(18.55,0,-6,3.28,7,.63),(20,0,-5.75,4.41,8.6,.61),(23.8,0,-5.44,4.33,9.1,.64),(24.21,0,-5.15,3.68,8.1,.62)],'Front grip')
        box('black',21.3,0,-1.83,7.3,5.01,2.08,.47)
        for s in sides:
            box('black',21.56,s*2.14,-6.1,3.63,.31,6.08,.14,label='Pad')
            for j in range(5):
                box(primary if j==1 else 'steel',21.66,s*2.31,-4.42-.88*j,2.65,.09,.34,rot=(8,0,0))
        box(primary,21.46,0,-10.07,5.91,4.55,1.12,.21)
def shoe(x,w,z=7.51):
    box('graph',x,0,z,4.46,w,1.2,.29)
    box('black',x,0,z+.64,3.84,w+.45,.54,.22)
    for s in sides:
        tube('steel',(x,s*(w*.5+.24),z+.34),.72,.57,1,10)
        bolt((x,s*(w*.5+.54),z+.34),mul(Y,s),.53)
def bead(x,z,accent,y=0):
    box('black',x,y,(z+10.78)*.5,1.15,.69,10.78-z,.16,label='Foresight')
    box(accent,x-.52,y,10.29,.25,.29,.69,.07,label='Tritium')
def trim(m,x,start,n,w,z,tilt=0):
    for i in range(n):
        box(m,x+start*i,0,z,1.03,w,.61,.16,(tilt,0,0),'Mounting rail')
def bumper(x,y,z,w,h,accent,n=6):
    box('black',x,y,z,1.88,w,h,.43,label='Recoil pad')
    for j in range(n):
        box(accent if j==n-2 else 'graph',x-.98,y,z+(j-(n-1)/2)*(h-1)/n,.32,w*.76,.55,.13,label='Bumper')
def side_detail(x,xx,y,z,h,primary,accent):
    for s in sides:
        mid=(x+xx)*.5
        box('black',mid,s*y,z,xx-x,.48,h,.18,label='Recess')
        box(primary,mid,s*(y+.25),z,xx-x-1.15,.43,h-.72,.13,label='Fairing')
        for t in [x+.99,xx-.99]:bolt((t,(y+.46)*s,z),mul(Y,s),.37)
        slant(accent,x+2.11,s*(y+.48),z,3,.84,h*.56,.45)
        box('graph',mid+1.62,s*(y+.49),z,xx-x-8,.11,.96,label='Slot')
        scale('silver',x+6.14,s*(y+.58),z-.25,max(1,int((xx-x-8)/.56)),.56,1)

def recurve():
    # Racing recurve. Open stock, compound wishbones, two ground-facing cam races.
    begin('recurve','frame')
    spine('white','lime',3.06,True)
    station('graph',[(-17,0,2,4.77,5.11,.73),(-6,0,2.74,6.31,7.65,.94),(10,0,2.74,6.52,7.61,.84),(19,0,2.37,5.19,6.59,.64),(29,0,1.08,4.89,3.36,.61)])
    station('white',[(-23,0,3.25,4.6,3.11,.55),(-11,0,4.32,5.66,4.33,.69),(-4,0,4.14,5.82,4.66,.79)])
    bumper(-25.21,0,1.37,5.1,9.15,'lime',7)
    for s in sides:
        wire('steel',[(-24.7,s*1.76,-1.66),(-14.9,s*2.05,-3.66),(-6.6,s*2.08,-.24)],.55)
        wire('lime',[(-24.3,s*2.12,4.12),(-20,s*2.62,4.91),(-9,s*2.81,5.56)],.18)
        for x in [-22,-12,-9]:bolt((x,s*2.68,3.31),mul(Y,s))
    box('black',-16,0,6.01,13,4.22,1.44,.49)
    for i in range(8):
        box('graph',-21.42+i*1.53,0,6.76,.52,3.91,.37,.1)
        box('lime',-21.34+i*1.53,0,6.94,.16,1.28,.11)
    side_detail(-5.93,11.82,3.19,3.79,3.22,'white','lime')
    # Non-occluding racetrack peep and asymmetrical digital windage readout.
    shoe(1.7,5.43,6.93)
    for r,d,m in [(3.18,2.55,'white'),(2.57,2.28,'black'),(2.29,2.08,'lime')]:
        arc(m,(1.66,0,10.97),r,d,1.18 if m!='lime' else .88,22,lip=.082)
    for s in sides:
        box('graph',1.69,s*2.91,9.1,2.17,1.16,3.58,.31,(0,0,s*17))
        box('ice',.51,s*1.88,10.99,.29,.76,.23)
        box('lime',.51,s*1.82,10.02,.29,.52,.12)
    box('graph',1.46,-4.31,7.97,2.66,4.63,2.98,.41)
    faceplate(-.03,-4.27,7.98,4.05,2.33,'ice','06',.73)
    box('graph',1.93,4.89,8.22,2.72,5.13,2.34,.52)
    tube('lime',(.7,4.87,8.22),.58,3.6,1,12)
    for y in [3.25,4.39,5.38,6.43]:tube('black',(.67,y,8.22),.65,.16,1,10)
    tube('silver',(.1,4.86,8.24),.25,.23,0,8)
    # Split launch rail and exposed bolt guide. The arrow travels on the center X line.
    for s in sides:
        station('graph',[(14,2.09*s,2.33,1.82,6.21,.36),(27,2.14*s,1.47,1.73,5.81,.31),(48,2.09*s,1.32,2.07,4.21,.44),(60,1.81*s,1.49,1.54,3.34,.36)])
        wire('silver',[(16,1.52*s,4.77),(28,1.51*s,3.97),(50,1.57*s,3.29),(59,1.42*s,2.56)],.24)
        wire('lime',[(16,3.01*s,4.23),(28,2.96*s,3.54),(45,3.15*s,2.84)],.17)
        for j in range(9):box('black',25.6+j*2.19,2.98*s,1.36,1.09,.28,2.13,rot=(-22,0,0))
        # Laminated recurved shoulder and return limb leave long air gaps.
        def limb(vertices,z,depth,m):extrusion(m,[(x,s*y) for x,y in vertices],z,depth,2,.93,'Limb')
        limb([(43,2),(53,2),(54,7),(52,12),(46,13),(42,7)],1.49,5.04,'graph')
        limb([(45,5),(53,4),(52,11),(47,12)],4.06,1.4,'white')
        for j in range(2):
            d=j*4
            wire('graph',[(47+d,7*s,1.91),(48+d,14*s,1.31),(45+d,22*s,1.57),(38,30*s,2.03)],1.28,8)
            wire('white',[(47+d,7*s,3.02),(48+d,14*s,2.55),(45+d,22*s,2.75),(38,30*s,3.32)],.71,7)
        wire('lime',[(52,7*s,3.42),(52.83,14*s,3.11),(49.67,22*s,3.38),(38,30*s,3.76)],.23)
        beam('Axle','black',(37,30*s,1.21),(42,25*s,1.32),2.19,1.38,7)
        tube('steel',(36,30*s,2.23),1.2,5.97,2)
        for x,y,z in [(46,6,4.81),(51,6,4.83),(49,9.5,4.8)]:bolt((x,s*y,z),Z,.65)
        for j in range(4):
            y=(12+j*1.66)*s
            box('lime' if j==1 else 'black',48.05-j*.44,y,3.21,2.45,.61,.76,.19,(0,-s*14,0),'Bindings')
        # Return cables terminate at a static shoe behind the nock.
        wire('black',[(36,s*30,4.81),(31.31,s*30.15,4.75),(15,s*2.85,4.46)],.185)
        wire('lime',[(31.23,s*30.16,4.92),(14.93,s*2.85,4.63)],.106)
        wire('steel',[(36,s*30,2.31),(41.36,s*30.19,2.61),(34,s*2.61,2.76)],.13)
        box('white',15,s*2.91,4.99,2.48,1.34,2.33,.26)
    box('graph',49,0,5.03,2.39,7.21,1.1,.29)
    for s in sides:
        beam('Arch','white',(49,s*3.13,4.7),(49,s*1.36,11.67),.61,.41,6)
        box('ice',48.52,s*1.54,10.86,.47,.43,1.21,.1)
    bead(49,5.4,'lime')
    begin('recurve','action')
    # Sliding bolt and winged nock with a diamond target point.
    tube('steel',(37.46,0,2.5),.45,47.4,0,10)
    beam('Bodkin','silver',(60,0,2.5),(66,0,2.5),1.01,.07,6)
    for s in sides:
        extrusion('graph',[(59,2.61),(61,4.23),(65,2.64),(61,1.02)],s*.29,.45)
        extrusion('lime',[(16,2.59),(16,5.77),(24,3.12)],s*.47,.29)
        box('white',10.71,3.68*s,1.01,5.14,.98,1.95,.33,label='Nock latch')
        for j in range(4):box('lime',8.9+j*1.12,4.12*s,1.01,.41,.24,1.35,rot=(13,0,0))
    box('black',12.32,0,1.14,3.21,7.43,2.23,.21)
    begin('recurve','mag')
    # Long fletched bolts index from the under-rail cassette.
    station('graph',[(6.5,0,-6.94,4.68,12.72,.47),(8.53,0,-6.76,5.8,14.8,.55),(14.9,0,-6.56,5.76,14.5,.53),(15.34,0,-5.77,4.74,12.91,.51)])
    box('black',10.77,0,-14.07,9.49,6.12,1.52,.33)
    for s in sides:
        box('white',7.5,2.85*s,-8.54,1.84,.51,9.36,.21)
        for j in range(3):
            tube('black',(9.61+j*1.75,2.86*s,-7.19),.61,10.22,2,8)
            tube('lime',(9.61+j*1.75,2.87*s,-10.4),.63,1.34,2,8)
        slant('lime',8.1,3.08*s,-14.1,6,1.03,.79,.48)
    begin('recurve','cam')
    for z,r,inside,d,m in [(.05,5.83,4.59,1.33,'black'),(.8,5.63,4.91,.42,'white'),(1.11,5.52,5.28,.27,'lime')]:
        arc(m,(0,0,z),r,inside,d,20,2)
    for j in range(5):
        a=j*72
        beam('Cam spoke','graph',polar((0,0,.53),1.26,a,axis=2),polar((0,0,.47),4.95,a+24,axis=2),.64,.42,6)
        beam('Cam spoke','white',polar((0,0,1),1.26,a,axis=2),polar((0,0,.85),4.65,a+24,axis=2),.23,.14,5)
    tube('graph',(0,0,.64),1.87,2.93,2,12)
    tube('lime',(0,0,2.12),1.42,.59,2,10)
    bolt((0,0,2.48),Z,.89)
    arc('lime',(0,0,1.29),4.89,3.47,.64,7,2,11,104)
    for j in range(3):bolt(polar((0,0,1.58),4.16,29+j*29,axis=2),Z,.32)

def rampart():
    # Long double gallery slug carrier and exposed folding shell carousel.
    begin('rampart','frame')
    spine('red','gold',3.41)
    station('graph',[(-18,0,2.13,5.85,6.93,.71),(-9,0,2.54,7.36,8.34,1.1),(6,0,2.24,7.42,8.03,1.16),(17,0,2.29,7.36,7.65,.83),(23,0,2.51,6.46,6.84,.72)])
    station('brown',[(-26.16,0,.02,5.33,9.46,.65),(-20,0,1.15,5.47,9.33,.91),(-12,0,2.27,4.94,7.21,.88),(-7,0,2.54,5.8,5.43,.72)])
    bumper(-26.69,0,.3,5.7,10.8,'red',7)
    for s in sides:
        for j in range(4):
            wire('clay',[(-25,s*2.689,-2.45+j*1.44),(-18,s*2.76,-.91+j*1.41),(-12,s*2.49,.73+j*1.25)],.13,5)
        wire('gold',[(-25,s*2.77,2.14),(-18,s*2.91,3.95),(-13,s*2.55,4.83)],.16)
        for j in range(3):
            box('graph',-19.21+j*1.94,s*2.79,1.49,.86,.48,6.89,.17,(-21,0,0),'Keeper')
            bolt((-18.47+j*1.94,s*3.04,3.64),mul(Y,s),.31)
    # Leather cheek comb, raised vent stitches and integral low tang sight.
    station('clay',[(-25,0,4.38,5.35,1.9,.35),(-20,0,5.65,5.64,2.73,.51),(-9.5,0,5.61,5.88,2.84,.49)],'Comb')
    for s in sides:
        wire('brown',[(-24,s*2,5.38),(-20,s*2.1,7.07),(-10,s*2.1,7.13)],.18)
        for j in range(12):box('gold',-19.66+j*.83,s*2.06,7.21,.16,.69,.14,rot=(0,31,0),label='Stitch')
    box('brown',-17.47,0,6.96,4.72,2.72,.27,.12)
    for s in sides:
        wire('gold',[(-19.31,s*.99,7.15),(-17.57,s*.39,7.15),(-15.63,s*1.02,7.15)],.12)
    side_detail(-8.88,8.81,3.65,3.46,4.93,'red','gold')
    for s in sides:
        box('clay',14.7,3.38*s,3.39,12.2,.94,5.34,.38)
        box('black',14.5,3.89*s,3.47,10.23,.29,2.63,.12)
        for j in range(5):
            box('gold',10.45+j*1.93,4.05*s,3.56,1.04,.22,1.8,.08,(18,0,0))
        for j in range(2):bolt((9.3+j*10.53,3.995*s,5.43),mul(Y,s),.34)
        # Drum hinges and folding tie bars.
        tube('graph',(8.61,4.7*s,-.17),1.4,3.2,0,10)
        beam('Tie','steel',(8.92,s*4.5,-.4),(8.9,s*8.48,-5.9),.42,.5,6)
        beam('Tie','graph',(8.9,s*8.48,-5.9),(15.1,s*8.49,-5.9),.62,None,6)
        for x in [9,15]:bolt((x,9.01*s,-5.85),mul(Y,s),.48)
    # Three-spur open notch. The angled emergency lock sits left of the sight.
    shoe(-4.18,6.39,6.97)
    for s in sides:
        extrusion('black',[(s*1.29,7.49),(s*2.14,7.41),(s*3.27,11.75),(s*2.24,11.91)],-4.1,1.58,0,.91)
        wire('silver',[(-4.96,s*1.49,8.32),(-4.96,s*2.23,10.84)],.23)
        box('hot',-4.93,s*2.46,11.21,.18,.62,.44)
        box('gold',-4.86,s*2.14,9.66,.23,.81,.23)
    box('black',-4.7,0,8.28,.62,3.93,.64)
    box('gold',-5.04,0,8.31,.14,1.45,.19)
    # Shell identifiers on the rear panel and shell rack on the operator side.
    box('red',-5.82,-5.07,6.37,4.56,4.84,4.66,.51)
    faceplate(-8.09,-5.53,6.88,4.42,3.21,'orange','12',.88)
    box('black',-8.43,-5.54,5.54,.16,2.55,.28)
    for j in range(3):box('silver',-8.52,-6.32+j*.78,5.54,.1,.52,.17)
    tube('graph',(-6.14,4.58,6.12),1.86,3.6,0,12)
    tube('gold',(-7.89,4.58,6.12),1.48,.57,0,12)
    tube('red',(-8.27,4.58,6.12),1.04,.31,0,12)
    box('silver',-8.49,4.58,6.12,.28,1.73,.44,.1,rot=(0,0,27))
    box('graph',2.34,-4.31,4.34,10.55,2.4,1.71,.38)
    for j in range(4):
        x=-1.31+j*2.43
        tube('red',(x,-5.81,4.15),1.1,6.43,2,10)
        tube('black',(x,-5.81,4.51),1.26,1.39,2,10)
        tube('gold',(x,-5.81,7.19),1.17,1.31,2,12)
        tube('silver',(x,-5.81,7.89),.56,.18,2,10)
        tube('brown',(x,-5.81,8.04),.27,.14,2,8)
        tube('gold',(x,-5.81,1.49),1.16,.37,2,10)
    # Two unequal parallel tubes and a protected indexing post.
    tube('steel',(39,0,2.5),2.27,49,0,16)
    tube('graph',(39.58,0,-1.58),1.48,41,0,12)
    for x in [21,45.3,57.01]:
        box('graph',x,0,1.31,2.47,5.47,7.37,.63)
        for s in sides:
            bolt((x,2.74*s,1.41),mul(Y,s),.62)
    arc('graph',(60.91,0,2.5),3.1,2.21,8.86,20,lip=.4)
    arc('steel',(65.42,0,2.5),3.21,1.62,3.16,18,lip=.28)
    arc('black',(66.1,0,2.5),2.68,1.46,1.8,18,lip=.14)
    for j in range(3):arc('gold' if j==0 else 'black',(58.41+j*1.96,0,2.5),3.19,2.91,.64,16)
    for s in sides:
        for j in range(3):
            box('black',59.36+j*1.93,2.97*s,2.49,.84,.24,2.05,.11,(-19,0,0))
        if s>0:
            for j in range(6):tube('steel',(47+j*1.68,0,-1.58),1.72,.51,0,10)
    box('red',53.43,0,5.08,5.41,2.91,1.66,.23)
    bead(54,5.49,'hot')
    for s in sides:beam('Front sight','graph',(54,1.9*s,5.21),(54,2.01*s,11.14),.47,.32,6)
    tube('gold',(54,0,10.35),.39,1.65,0,10)
    trim('graph',6.98,1.54,8,4.11,6.42)
    begin('rampart','action')
    station('clay',[(26.06,0,-.33,6.31,5.43,.61),(28,0,.23,7.81,7.62,.83),(40.66,0,.28,7.78,7.68,.84),(42.44,0,.17,5.39,6.49,.77)],'Slide forearm')
    for j in range(9):
        x=28.84+j*1.37
        box('brown' if j not in (1,7) else 'red',x,0,.12,.59,8.13,7.94,.21,label='Pump ribs')
    for s in sides:
        box('graph',34.18,s*4.07,.77,13.69,.37,2.51,.15)
        for j in range(8):box('gold' if j in (2,3) else 'steel',29.46+j*1.31,s*4.35,.69,.53,.24,1.64,rot=(-29,0,0))
        for x in [28.31,40.12]:bolt((x,s*4.34,.73),mul(Y,s),.42)
        beam('Slide bar','steel',(8.12,s*3.58,1.36),(27.97,s*3.55,1.36),.41,None,8)
    begin('rampart','mag')
    # Axle-centered 10-chamber carousel. Radial shell heads remain legible during ADS indexing.
    p=(12,0,-8)
    tube('black',p,7.37,8.37,0,24)
    for x in (7.94,16.06):
        arc('steel',(x,0,-8),7.87,6.93,.91,20,lip=.19)
        tube('graph',(x,0,-8),3.19,1.48,0,12)
    for j in range(10):
        t=j*36+18
        y,z=polar(p,5.16,t)[1:]
        tube('gold' if j%2 else 'red',(7.61,y,z),1.29,.49,0,9)
        tube('silver',(7.29,y,z),.54,.21,0,8)
        beam('Cartridge','brown' if j else 'gold',polar(p,7.44,t,-3.84),polar(p,7.44,t,3.84),.79,None,7)
        box('red' if j else 'orange',*polar(p,8.06,t),5.64,.38,1.42,rot=(0,0,-t),label='Carousel flutes')
    tube('steel',(7.01,0,-8),2.17,1.21,0,12)
    tube('red',(6.3,0,-8),1.62,.41,0,6)
    bolt((5.97,0,-8),(-1,0,0),.84)

def dynamo():
    begin('dynamo','frame')
    spine('emerald','ice',3.61,True)
    station('graph',[(-16,0,2.06,5.1,4.36,.69),(-10,0,2.51,7.36,7.86,.83),(9,0,2.35,7.65,8.16,.96),(17,0,2.54,7.39,7.23,.68),(33,0,2.5,5.63,5.68,.79)])
    # U-shaped return yoke, projecting field coil, pressure braided hose.
    bumper(-24.12,0,1,6.67,9.91,'emerald',8)
    for s in sides:
        wire('steel',[(-24,1.57*s,3.44),(-20,2.32*s,4.45),(-10,2.49*s,4.14)],.94,8)
        wire('black',[(-24,1.49*s,-1.58),(-16,1.61*s,-2.63),(-10,2.42*s,.04)],.86,8)
        wire('brass',[(-24,2.48*s,-1.46),(-16,2.51*s,-2.42),(-10,3.06*s,.26)],.23)
        tube('graph',(-12,2.71*s,.24),1.32,2.31,1)
        bolt((-12,3.97*s,.24),mul(Y,s),.83)
    station('emerald',[(-22,0,4.64,5.85,3.49,.53),(-17,0,5.27,6.13,3.56,.51),(-10,0,5.23,6.16,2.91,.74),(-8,0,4.88,6.52,2.99,.73)])
    for j in range(6):
        box('black',-20.34+j*1.73,0,6.96,.67,4.68,.54,.21)
        box('brass',-20.34+j*1.73,0,7.21,.34,3.71,.21)
    for s in sides:
        box('emerald',-.68,3.85*s,3.61,16.92,.83,5.33,.27)
        box('black',-.31,4.33*s,3.74,12.46,.47,3.66,.19)
        tube('ice',(-.48,4.66*s,3.65),1.38,11.04,0,12)
        for j in range(9):
            tube('brass',(-5.01+j*1.14,4.66*s,3.65),1.73,.74,0,10)
        for j in (0,1):
            x=-6.26+11.88*j
            tube('graph',(x,4.69*s,3.64),2.22,1.24,0,12)
            tube('steel',(x,4.69*s,3.64),2.26,.53,0,12)
            bolt((x,6.92*s,3.62),mul(Y,s),.44)
        # Forward radiator fins lie above the grip.
        station('emerald',[(10,3.59*s,3.48,1.21,4.11,.37),(15,3.94*s,3.49,1.28,5.43,.47),(29,3.62*s,3.44,1.3,4.15,.42)])
        for j in range(10):
            box('graph',14.87+j*1.34,s*(4.49-.028*j),3.52,.72,1.01,4.17,.21,(15,0,0),'Heat sink')
            box('brass',14.83+j*1.34,s*(4.99-.028*j),3.56,.24,.12,3.33,rot=(15,0,0))
        wire('brass',[(7.13,4.79*s,3.61),(10.54,5.17*s,4.11),(14.01,4.36*s,5.89),(30,3.67*s,5.67),(35,2.51*s,4.78)],.32,8)
        box('steel',10.37,4.62*s,1.61,4.93,.62,2.41,.21)
        slant('black',8.88,4.98*s,1.58,4,1.02,1.43,.54)
    # Coil pressure gauge and staircase LEDs bookend an open fork sight.
    box('graph',-3,-5.33,6.63,6.67,5.62,3.64,.46)
    dial((-7.21,-6.03,7.97),2.7,'ice',42)
    box('emerald',-4,4.89,6.95,5.48,4.83,4.79,.53)
    faceplate(-6.88,4.76,7.66,4.39,2.44,'ice','84',.72)
    for j in range(6):box('ice' if j<4 else 'brass',-7.03,3.36+j*.57,5.69,.18,.34,.61,rot=(0,0,17))
    shoe(1.53,5.13,6.97)
    for s in sides:
        beam('Fork','graph',(1.5,s*1.4,7.37),(1.5,s*2.44,12.71),.78,.49,7)
        beam('Copper rail','brass',(.82,s*1.31,7.94),(.82,s*2.26,12.69),.31,.19,6)
        beam('Plasma guide','ice',(.51,s*1.6,9.16),(.51,s*1.98,10.91),.18,.12,5)
        tube('ice',(1.51,2.44*s,12.76),.54,.47,2,8)
        for j in range(4):box('silver',.56,s*(1.84+.17*j),8.53+.62*j,.14,.48,.09)
    # Front focus tube and the two outer power buses bridge the spinning assembly.
    tube('black',(45.5,0,2.5),2.94,33,0,16)
    tube('ice',(45.3,0,2.5),3.16,28,0,16)
    for j in range(13):
        tube('graph',(32.31+j*2.14,0,2.5),3.41,1.56,0,14)
    for x in [32.16,58.42]:
        arc('emerald',(x,0,2.5),5.46,2.96,4.43,20,lip=.51)
        arc('brass',(x,0,2.5),5.66,5.14,1.64,20,lip=.19)
        for j in range(8):
            a=j*45
            box('graph',*polar((x,0,2.5),5.52,a),2.49,.61,1.71,.16,(0,0,-a))
    for s in sides:
        wire('steel',[(29,4*s,2.5),(33.47,8*s,1.27),(55.6,8*s,1.27),(60.79,3.6*s,2.5)],.63,8)
        wire('brass',[(30,4*s,1.5),(33.47,8.1*s,.26),(55.6,8.1*s,.26),(61,3.6*s,1.5)],.28,6)
        for x in [33.42,55.61]:
            box('graph',x,8*s,.8,2.42,2.26,3.01,.28)
            bolt((x,9.13*s,.81),mul(Y,s),.57)
    arc('graph',(61.65,0,2.5),4.31,1.49,4.7,20,lip=.63)
    arc('brass',(63.21,0,2.5),3.16,1.47,1.58,16,lip=.19)
    arc('ice',(63.63,0,2.5),2.64,1.4,.59,16)
    bead(58.42,8.14,'ice')
    begin('dynamo','rotor')
    # Local X-axis bearing. Copper shoes, semicircular coil slots and pole flares.
    for x in [-6.4,6.4]:
        arc('graph',(x,0,0),6.4,3.64,2.13,20,lip=.39)
        arc('ice',(x,0,0),6.46,6.09,.72,20)
    for j in range(6):
        t=60*j
        for x,m in [(-4.37,'brass'),(4.37,'brass')]:
            arc(m,(x,0,0),6.26,4.1,2.31,5,0,t+3,t+53,.26)
        arc('emerald',(0,0,0),6.78,4.76,5.67,5,0,t+7,t+51,.42)
        arc('ice',(0,0,0),6.83,6.24,1.32,4,0,t+13,t+46,.13)
        beam('Tie','steel',polar((-6.2,0,0),4.29,t+2),polar((6.2,0,0),4.29,t+2),.34,None,6)
    begin('dynamo','action')
    # Charge sled slides backwards into the upper housing under the sight line.
    station('graph',[(8.31,0,6.43,3.21,1.14,.28),(11.17,0,6.86,4.63,2.51,.44),(25,0,6.67,4.51,2.66,.56),(29.01,0,6.11,3.41,1.78,.42)])
    for j in range(8):
        box('brass',11.71+j*1.78,0,7.94,.93,4.87,.71,.21)
        box('ice',11.71+j*1.78,0,8.32,.41,2.43,.18)
    for s in sides:
        tube('steel',(20,s*2.44,7.17),.51,16,0,8)
        tube('emerald',(11.01,s*2.44,7.17),.84,2.69,0,10)
    begin('dynamo','mag')
    box('graph',11,0,-7.31,9.12,6.11,14.91,.62)
    for z in (-14.53,-1.11):box('emerald',11,0,z,9.48,6.71,1.86,.44)
    for s in sides:
        for j in range(3):
            x=8.56+j*2.43
            tube('ice',(x,s*3.07,-7.78),.81,10.97,2,9)
            for z in [-12.74,-2.54]:tube('brass',(x,s*3.07,z),1.04,1.76,2,9)
        for z in [-6.16,-9.16]:box('graph',11,s*3.89,z,9.14,.47,.86,.14,(14,0,0))
    box('black',11,0,-15.64,8.81,6.19,.68,.22)

def skipper():
    begin('skipper','frame')
    spine('cobalt','coral',3.53)
    # A low, asymmetrical vectoring stock extends into the circular projectile bed.
    station('blue',[(-22,0,1.03,6.33,5.53,1.09),(-14,0,1.72,7.2,7.44,.99),(-6,0,2.13,7.21,7.67,1.36),
                   (8,0,2.47,8.33,7.73,1.44),(18,0,2.31,9.94,7.23,1.09),(24,0,.47,12.23,4.92,.81),(31,0,-.88,9.68,2.91,.61)])
    bumper(-23.01,0,.39,6.91,7.44,'coral')
    station('cobalt',[(-22.61,0,3.42,6.91,2.26,.61),(-16.23,0,4.79,7.31,4.36,.69),(-8.12,0,4.62,6.78,4.88,.71)])
    box('black',-14.86,0,6.72,10.32,5.33,.92,.27)
    # Raised tread squares on the comb.
    for j in range(7):
        for k in range(3):
            box('coral' if k==1 and j in [0,2,4] else 'graph',-18.88+j*1.35,(k-1)*1.6,7.11,.95,1.21,.21,.077,label='Comb tread')
    for s in sides:
        extrusion('cobalt',[(-20,-1.47),(-17,4.26),(-9,6.27),(-5,3.71),(-9,-.45)],3.58*s,.82)
        slant('silver',-18.21,s*4.02,1.22,3,1.38,2.64,.71)
        bolt((-10.77,s*4.01,2.93),mul(Y,s),.57)
        wire('steel',[(-19.1,s*3.17,-1.39),(-14,s*3.74,-2.67),(-6.8,s*3.72,-1.07)],.26)
    side_detail(-5.57,8.63,4.06,3.89,3.76,'cobalt','coral')
    # Twin boomerang sights, offset bank-angle datum and horizontal arc indicator.
    shoe(2.13,7.43,6.91)
    arc('graph',(2.06,0,11),4.81,3.37,1.81,16,0,171,369,.22)
    arc('coral',(1.12,0,11),4.56,4.26,.27,16,0,181,360)
    for s in sides:
        beam('Chevron','white',(.83,s*4.21,11.17),(.83,s*1.23,10.68),.31,.14,5)
        box('ice',.59,s*1.74,10.75,.25,1.33,.22)
        box('cobalt',2.08,s*4.46,10.94,2.22,1.47,1.61,.31)
        bolt((.91,s*4.48,10.96),(-1,0,0),.43)
        for j in range(5):
            a=-74+j*15
            x,y,z=polar((.92,0,11),3.86,a)
            box('silver',x,s*y,z,.18,.39,.11,rot=(0,0,-a*s))
    box('graph',-1.41,0,6.83,3.66,8.64,2.81,.54)
    faceplate(-3.19,0,8.11,7.52,2.23,'ice','03',.64)
    for s in sides:
        for j in [0,1]:
            y=(1.71+j*.54)*s
            wire('coral',[(-3.56,y,7.73),(-3.57,y+.41*s,8.11),(-3.56,y,8.49)],.088,4)
    # Spreading fork below the drive rotor. The operator supports a separate lower keel.
    station('graph',[(19,0,-1.63,8.49,3.59,.7),(26,0,-2.26,8.18,4.04,.79),(43,0,-2.01,7.97,3.84,.81),
                    (54,0,-1.07,5.43,2.06,.56)],'Lower keel')
    station('black',[(24,0,-3.81,6.22,2.48,.68),(29,0,-4.31,7.31,2.76,.64),(36,0,-4.31,7.49,2.89,.62),(41,0,-3.94,5.46,2.27,.57)])
    for j in range(8):
        box('blue',26.92+j*1.72,0,-4.51,.96,7.73,2.59,.29)
    tube('black',(38,0,-.49),12.32,1.73,2,28)
    arc('steel',(38,0,.18),12.71,10.42,1.21,28,2,lip=.24)
    for s in sides:
        # Curved shroud, horizontal feed vanes and side-lit rebound fins.
        left=s<0
        center=(38,0,2.51)
        first,last=(195,348) if left else (12,165)
        arc('blue',center,15.33,12.39,5.41,21,2,first,last,.59)
        arc('cobalt',(38,0,5.27),15.61,12.16,1.36,21,2,first+2,last-2,.29)
        arc('ice',(38,0,5.99),13.21,12.53,.27,21,2,first+8,last-8)
        arc('coral',(38,0,2.28),15.62,14.92,1.43,16,2,first+24,last-4)
        for j in range(7):
            a=first+12+20.9*j
            x,y,z=polar((38,0,5.99),14.32,a,axis=2)
            box('graph',x,y,z,1.72,2.97,.23,.076,(0,a,0))
            bolt((x,y,z+.14),Z,.43)
        for j in range(5):
            a=first+56+9*j
            x,y,z=polar((38,0,6.18),14.2,a,axis=2)
            box('silver',x,y,z,1.43,.44,.23,rot=(0,a+19,0),label='Direction ticks')
        extrusion('cobalt',[(9,1.42*s),(13,s*6.66),(27,s*13.2),(32,s*10.39),(24,s*3.68)],2.39,6.03,2,.86)
        wire('graph',[(13,6.61*s,4.13),(24,11.91*s,4.11),(30,13.83*s,3.97)],.53,7)
        wire('coral',[(14,6.68*s,4.81),(24.5,11.41*s,4.88),(29.1,13.62*s,4.62)],.26)
        for j in range(6):
            box('blue',14.81+j*1.56,s*(4.68+j*.71),5.54,.82,2.77,.57,.19,(0,s*38,0),'Vanes')
        # Low front rollers and flat exit rails.
        station('blue',[(46,10.39*s,2.48,4.8,5.58,.59),(51,6.11*s,2.38,4.61,6.27,.66),(58,4.18*s,2.5,3.23,5.67,.52)])
        tube('graph',(52,6.81*s,2.55),2.37,6.84,2,12)
        tube('coral',(52,6.81*s,5.72),2.54,1.27,2,12)
        bolt((52,6.81*s,6.38),Z,.83)
        wire('white',[(52,5.23*s,6.36),(54.37,3.27*s,8.83),(54.37,1.33*s,9.85)],.34)
        box('ice',54.37,1.38*s,9.96,.57,.46,1.21,.16)
    box('graph',54.01,0,5.66,2.27,10.56,1.27,.19)
    bead(54.37,6.14,'coral')
    begin('skipper','rotor')
    # True center socket with six scalloped track sections. The projectile has a visible spin.
    tube('graph',(0,0,-.58),11.68,2.26,2,28)
    arc('steel',(0,0,.47),11.88,9.82,1.29,30,2,lip=.29)
    arc('ice',(0,0,1.16),11.04,10.53,.31,30,2)
    for j in range(6):
        a=j*60
        arc('cobalt',(0,0,.68),9.98,3.91,1.36,6,2,a+2,a+55,.31)
        arc('coral',(0,0,1.37),8.57,7.63,.67,4,2,a+14,a+49,.14)
        beam('Drive cleat','silver',polar((0,0,1.4),4.28,a+5,axis=2),polar((0,0,1.4),8.51,a+33,axis=2),.41,.15,6)
        bolt(polar((0,0,1.41),6.3,a+33,axis=2),Z,.41)
    tube('black',(0,0,1.12),4.1,2.51,2,18)
    arc('ice',(0,0,2.49),3.44,2.84,.39,18,2)
    tube('steel',(0,0,2.48),2.01,.69,2,6)
    bolt((0,0,2.89),Z,.93)
    begin('skipper','action')
    # Twin rear pushers translating on the feed line.
    box('graph',16.41,0,6.53,10.22,6.44,1.32,.46)
    for s in sides:
        station('coral',[(8.43,s*3.41,6.79,1.37,1.34,.38),(10.2,s*3.49,6.91,2.29,2.45,.42),
                          (19.6,s*3.61,6.88,2.56,2.36,.38),(25.21,s*4.1,5.18,1.76,1.34,.33)])
        for j in range(6):box('black',10.87+j*1.46,s*3.52,8.11,.71,2.09,.39,.17)
        bolt((8.35,s*3.41,6.78),(-1,0,0),.46)
        wire('steel',[(11,2.21*s,7.34),(21,2.34*s,7.34),(26,3.21*s,5.33)],.29)
    begin('skipper','mag')
    # Flat stack magazine with contrasting edge bands between conductive discs.
    tube('graph',(13,0,-7.13),7.42,11.77,2,16)
    for j in range(5):
        tube('silver',(13,0,-3.14-j*2.26),7.86,1.23,2,16)
        tube('coral',(13,0,-3.49-j*2.26),7.94,.44,2,16)
    for j in range(6):
        a=13+60*j
        box('blue',*polar((13,0,-7.11),7.86,a,axis=2),.93,2.57,11.88,.35,(0,a,0))
    tube('cobalt',(13,0,-13.41),8.37,1.72,2,16)
    tube('black',(13,0,-14.36),7.96,.83,2,16)


# Canonical slot transforms. A true X-axis pivot is used for the Rampart magazine.
ZERO=(0,0,0)
def locations(i,cycle=0,stroke=0,index=0):
    n=RIGS[i]
    yield n+'_frame',ZERO,ZERO,1
    q=(0,0,36*index if i==1 else 0)
    hinge=(12,0,-8)
    yield n+'_mag',sub(hinge,spin(hinge,q)),q,1
    yield n+'_action',(-STROKES[i]*stroke,0,0),ZERO,1
    if i==0:
        for s in sides:
            yield 'recurve_cam',(36,30*s,3.5),(0,58*s*cycle,0),s
    if i==2:yield 'dynamo_rotor',(46,0,2.5),(0,0,cycle*360),1
    if i==3:yield 'skipper_rotor',(38,0,2.5),(0,cycle*360,0),1
def serialized(tris):
    for c,a,b,d in tris:
        color=' '.join(str(i) for i in c)
        coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+d+b)
        yield f'{color} {coords}\n'
def assembled(i,cycle=0,stroke=0,index=0):
    for key,p,r,sign in locations(i,cycle,stroke,index):
        def point(v):return add(p,spin((v[0],sign*v[1],v[2]),r))
        for c,a,b,d in deserialize(data(key,DEST)):
            if sign==-1:b,d=d,b
            yield c,point(a),point(b),point(d)
def build():
    library.clear()
    for factory in (recurve,rampart,dynamo,skipper):factory()
    detail()
def export():
    for name,prims in library.items():
        rows=list(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(prims)))
        (DEST/(name+'.tri')).write_bytes(''.join(rows).encode('ascii'))
    for i,name in enumerate(RIGS):
        rows=list(serialized(assembled(i)))
        (DEST/(name+'_preview.tri')).write_bytes(''.join(rows).encode('ascii'))
        print(name,len(rows),'active',sum(len(set(m for _,m,*_ in library[k])) for k,*_ in locations(i)),'sections')




def detail():
    # The second pass adds handling details with extra contrast near the camera.
    hl.active=library['recurve_frame']
    for s in sides:
        # Compound bow synchronizer on the rigid forebeam, above the limbs.
        x,y=49,8.6*s
        tube('graph',(x,y,5.4),2.46,1.66,2,12)
        arc('lime',(x,y,6.31),2.13,1.54,.47,14,2)
        bolt((x,y,6.49),Z,1.03)
        for j in range(6):
            t=j*60
            box('white',*polar((x,y,5.72),2.41,t,axis=2),.39,.87,.84,rot=(0,t,0),label='Ratchet')
        # Limb tip weights, lightning cut, centering screw and draw scale.
        tube('graph',(36,s*30,.95),2.44,1.49,2,10)
        tube('lime',(36,s*30,-.01),2.03,.51,2,10)
        tube('black',(36,s*30,-.39),1.57,.41,2,8)
        wire('steel',[(37.5,s*29,1.1),(46,s*21,1.01),(50,s*10,1.04)],.29)
        for j in range(3):
            box('graph',39.41+j*1.73,s*(28.66-j*1.44),2.97,1.14,2.14,.64,.128,(0,-s*41,0),'Counterweight')
        for j in range(4):
            x=25+j*3.46
            tube('black',(x,3.08*s,1.55),.86,.47,1,8)
            bolt((x,3.38*s,1.55),mul(Y,s),.61)
        # Exposed cable tension barrel.
        beam('Barrel','steel',(17,5.74*s,4.61),(20,10.42*s,4.65),.47,.47,8)
        for j in range(5):beam('Tension notch','graph',(17.29+j*.54,s*(6.25+.84*j),4.64),(17.53+j*.54,s*(6.63+.84*j),4.64),.53,.53,6)
        # Thumbscrew adjustments and level cants.
        tube('graph',(3.03,3.29*s,8.98),1.23,1.63,1,10)
        tube('lime',(3.03,4.21*s,8.98),1.13,.44,1,10)
        bolt((3.03,s*4.47,8.98),mul(Y,s),.68)
        for j in range(7):
            box('graph',-21.72+j*1.62,2.29*s,6.44,.51,.33,.9,rot=(16,0,0),label='Texture')
    box('graph',-22.67,0,5.62,1.49,4.82,2.56,.32,label='Heel badge')
    box('black',-23.44,0,5.62,.19,4.13,1.93,.09)
    for s in sides:
        for j in range(2):
            wire('lime' if j==0 else 'silver',[(-23.58,.16*s,5.68-j*.43),(-23.58,1.36*s,6.26-j*.43)],.09,5)
        bolt((-23.53,1.74*s,5.62),(-1,0,0),.24)
    box('graph',-21.17,0,7.04,.8,3.92,1.11,.161,label='Distance shoe')
    scale('silver',-21.61,-1.44,6.91,9,.36,0)
    hl.active=library['recurve_cam']
    for j in range(10):
        a=36*j
        box('black',*polar((0,0,1.16),5.18,a,axis=2),.41,.19,.13,rot=(0,a,0))
    # Blued pump receiver and folding carousel lock.
    hl.active=library['rampart_frame']
    for s in sides:
        wire('steel',[(7,s*4.47,.79),(6.6,s*6.34,-1.94),(7.3,s*8.41,-4.38)],.29)
        for j in range(2):
            x=8.67+j*6.61
            tube('graph',(x,8.87*s,-5.83),1.39,.82,1,10)
            tube('gold',(x,9.38*s,-5.83),1.02,.31,1,10)
            bolt((x,s*9.56,-5.83),mul(Y,s),.63)
        # Side-facing action markings and rear tangent detents.
        for j in range(5):
            x=-21.84+j*1.09
            box('brown',x,s*2.66,5.79,.63,.44,1.03,.14,(12,0,0),'Rib')
        wire('gold',[(-5.27,s*3.46,6.52),(-3.19,s*3.62,6.78),(4.83,s*3.58,6.77)],.126)
        tube('steel',(-2.12,2.84*s,8.22),.68,1.34,1,10)
        bolt((-2.12,s*3.55,8.22),mul(Y,s),.49)
    # Top ventilation holes, gas valve witness marks and barrel clamps.
    for j in range(6):
        x=45.82+j*1.94
        box('black',x,0,4.72,.92,2.36,.22,.09,label='Sight rib')
        for s in sides:box('red' if j==1 else 'steel',x,s*.84,4.91,.53,.44,.18)
    arc('graph',(48.59,0,2.5),2.54,2.22,2.39,14,lip=.28)
    arc('steel',(48.61,0,2.5),2.61,2.39,.54,14)
    # Serrated cheek switch visible beneath the irons.
    box('brown',-13.01,0,6.96,3.87,3.41,.41,.19)
    for j in range(5):box('gold' if j==0 else 'clay',-14.48+j*.69,0,7.21,.31,2.58,.21,.08)
    for s in sides:
        bolt((-11.37,1.31*s,7.19),Z,.31)
    for j in range(5):box('steel',-8.21,-7.34+j*.48,8.18,.43,.17,.19)
    hl.active=library['rampart_action']
    for s in sides:
        for j in range(6):
            box('clay',30.25+j*1.46,s*3.77,-2.18,.67,.51,1.18,.15,(22,0,0),'Pump grooves')
    # Induction instrument panel. Brass bezels protect a twin filament scale.
    hl.active=library['dynamo_frame']
    for s in sides:
        for j in range(5):
            box('brass',-19.27+j*1.48,2.97*s,5.08,.57,.26,2.26,.11,(-19,0,0),'Coil ribs')
        for x in (-20.78,-11.73):
            bolt((x,3.06*s,5.13),mul(Y,s),.39)
        wire('black',[(-21.09,s*1.94,6.63),(-17.17,s*2.08,7.11),(-10.42,s*2.07,7.11)],.22)
        wire('ice',[(-21.01,s*1.91,6.84),(-17.1,s*2.02,7.23),(-10.67,s*2.02,7.24)],.09)
    tube('graph',(-6.06,-6.03,7.97),2.88,.87,0,16)
    arc('brass',(-7.08,-6.03,7.97),2.86,2.62,.49,22,lip=.08)
    for j in range(6):
        a=60*j+15
        bolt(polar((-7.43,-6.03,7.97),2.52,a),(-1,0,0),.18)
    for s in sides:
        box('silver',-7.59,-6.03+.21*s,6.94,.18,.14,.62,rot=(0,0,23*s))
    for y in (-1.79,1.79):
        tube('brass',(6.77,y,6.39),.62,7.86,0,8)
    hl.active=library['skipper_frame']
    # Recessed skid shoes, rearward heat exchanger and anodized drum catches.
    for s in sides:
        for j in range(6):
            x=18.31+j*1.38
            box('graph',x,s*(8.23+.58*j),1.69,.71,.63,2.86,.21,(-18,s*22,0),'Radiator')
            box('silver',x,s*(8.62+.58*j),1.76,.29,.19,1.98,rot=(-18,s*22,0))
        wire('graph',[(10,s*5.12,1.56),(11,s*7.51,-.61),(13,s*8.71,-3.28)],.62)
        tube('coral',(13,s*8.62,-3.28),1.29,.83,1,10)
        bolt((13,s*9.08,-3.28),mul(Y,s),.78)
        wire('white',[(-21.18,s*2.79,4.82),(-16.31,s*3.29,6.67),(-9.38,s*3.01,6.82)],.13)
        for j in range(3):
            box('blue',-20.97+j*.7,1.91*s,4.63+j*.32,.41,.82,1.35,.14,(-24,0,0),'Vane')
    box('blue',-20.04,0,5.41,1.61,5.32,1.98,.28)
    for j in range(7):
        box('coral' if j in (0,3,6) else 'silver',-20.92,-1.85+j*.59,5.51,.17,.26,1.11 if j%3==0 else .58,rot=(0,0,13))
if __name__=='__main__':
    build()
    export()


