"""Original finish fields for the Highcourt bosses.
python Art/HighcourtFinish.py generates one 4K press and six 2K elemental
dies. --verify recomputes the raw fields and compares every packed byte.
--proof adds a local relief preview under Saved/Release13/HighcourtArtProof.
"""
from pathlib import Path
import sys, math, struct, hashlib
import cv2
import numpy as np

sys.dont_write_bytecode=True
cv2.setNumThreads(2)
ART=Path(__file__).resolve().parent
ROOT=next(p for p in ART.parents if (p/'Art/HighCourt.py').is_file())
PROOF=ROOT/'Saved/Release13/HighcourtArtProof'
ELEMENTS=('Cinder','Arc','Brine','Sun','Void','Rime')
TAU=math.tau
def sat(x):return np.clip(x,0.,1.)
def soft(x,sx,sy=None):
    sy=sy if sy is not None else sx
    pad=math.ceil(4*max(sx,sy))
    return cv2.GaussianBlur(np.pad(x,pad,mode='wrap'),(0,0),sx,sigmaY=sy)[pad:-pad,pad:-pad]
def pack(height,pigment,metal,gain=1.):
    rgba=np.empty((*height.shape,4),'u1')
    for k,d in enumerate((1,0)):
        slope=(np.roll(height,1,d)-np.roll(height,-1,d))*.66
        slope+=(np.roll(height,3,d)-np.roll(height,-3,d))*.21
        slope+=(np.roll(height,9,d)-np.roll(height,-9,d))*.047
        rgba[:,:,k]=np.clip(np.rint(127.5+slope*gain*255.),2.,253.)
    rgba[:,:,2]=np.rint(255*sat(pigment))
    rgba[:,:,3]=np.rint(255*sat(metal))
    return rgba

def steel():
    """Centimetre-scale fluted forgings and concentric lock pins over
    crossed brushing, rolled lips, oxidation and individual scored chips.
    R/G tangent slopes, B gloss and A substrate exposed through paint.
    """
    n=4096
    rng=np.random.default_rng(709980)
    h=np.zeros((n,n),'f')
    gloss=np.zeros_like(h)
    foil=np.zeros_like(h)
    x=(np.arange(n,dtype='f')[None,:]+.5)/n
    for i in range(0,n,128):
        z=slice(i,i+128)
        y=(np.arange(i,i+128,dtype='f')[:,None]+.5)/n
        row=np.floor(4*y+.17)
        # Sliding half pitch. Filleted corners split the vertical join.
        a=(3*x+.5*row+.43)%1
        b=(4*y+.17)%1
        u=(a-.5)*1365.33333
        v=(b-.5)*1024
        j,k=abs(u),abs(v)
        shoulder=np.hypot(np.maximum(0,j-493),np.maximum(0,k-322))
        edge=np.minimum(186-shoulder,np.minimum(676-j,506-k))
        shell=sat((edge+4)/9)
        seam=sat((7-abs(edge))/4.8)
        lip=sat((12-abs(edge-16))/9)
        score=sat((3-abs(edge-33))/2)
        # Six-pointed rivet socket, stamped dark center and scored washer.
        dist=np.hypot(j-524,k-348)
        theta=np.arctan2(k-348,j-524)
        rosette=dist+2.4*np.cos(6*theta)
        pin=sat((19-rosette)/3.)
        annulus=sat((3-abs(dist-26))/2.2)
        washer=sat((38-dist)/5.)
        ring=sat((5-abs(dist-42))/3.)
        keyhole=sat((6-abs(dist-94))/4)*sat((534-j)/8)*sat((349-k)/7.)
        # Split raceway, sloped grip scoring and paired witness punches.
        arc=np.hypot(j*.72,k+126)
        line=sat((3-abs(arc-507))/2.)*sat((437-j)/58)
        band=sat((16-abs(arc-530))/3.)*sat((452-j)/7)
        grip=band*sat((11-abs((u+.61*v+23)%51.-25.5))/3.)
        dash=sat((4-abs(k-422))/2)*sat((397-j)/4)
        bolt=sat((5-abs(np.hypot(j-392,k-307)-13))/3)
        inlay=pin+.68*annulus+.81*ring+.42*keyhole+.34*line+.27*grip+.72*dash+.46*bolt
        glint=.57*lip+.47*washer+.21*band+.15*dash
        h[z]=.48*shell+.82*glint-1.12*inlay-.74*seam-.29*score
        gloss[z]=.33+.16*shell+.32*glint-.34*inlay-.25*seam-.11*score
        foil[z]=sat(.14*lip+.55*washer+.27*line+.33*grip+.12*ring+.21*bolt)
    # Undulating rolling direction, long parallel tooling marks and sand.
    stock=rng.standard_normal((n,n),dtype=np.float32)
    brush=soft(stock,8.7,.64)*3.9+soft(stock,24.8,1.1)*4.3
    grit=soft(stock,.61)*1.65
    h+=.082*grit+.063*brush
    gloss+=.052*grit+.033*brush
    del stock,brush
    def tide(k):
        field=rng.standard_normal((k,k),dtype=np.float32)
        out=np.empty_like(h)
        axis=(np.arange(n,dtype='f')+.5)*(k/n)
        for i in range(0,n,256):
            u,v=np.broadcast_arrays(axis[None,:],axis[i:i+256,None])
            out[i:i+256]=cv2.remap(field,u,v,cv2.INTER_CUBIC,borderMode=cv2.BORDER_WRAP)
        return out
    patina=.52*tide(9)+.39*tide(25)+.23*tide(93)
    nick=sat((.78*tide(201)+patina+.23*grit-1.42)*1.8)
    h+=.11*patina-.32*nick
    gloss+=.183*patina-.138*nick
    np.maximum(foil,nick,out=foil)
    del patina,nick,grit
    # Individual scratches bend along the closing stroke. A tiny raised
    # burr is retained on one side of each incision. Wrap both edges.
    for j in range(1740):
        x0,y0=rng.integers(n,size=2)
        theta=rng.normal(-.43,.24) if j%4 else rng.uniform(0,TAU)
        s,c=math.sin(theta),math.cos(theta)
        length=rng.uniform(16,109)*(1 if j%7 else 2.04)
        width=rng.uniform(1.5,4.81)
        bend=width*rng.uniform(-3.9,3.9)
        margin=2.5*width+abs(bend)
        dx,dy=math.ceil(abs(c)*length+margin),math.ceil(abs(s)*length+margin)
        v,u=np.ogrid[-dy:dy+1,-dx:dx+1]
        loc=((y0+v)%n,(x0+u)%n)
        t=(u*c+v*s)/length
        e=(v*c-u*s+t*t*bend+1.2*np.sin(8*t))/width
        power=sat(1.-t*t)*rng.uniform(.28,.91)
        nick=sat(1.-e*e)*power
        burr=sat(1.-2.3*(e-1.1)**2)*power
        h[loc]+=.38*burr-.91*nick
        gloss[loc]+=.24*burr-.32*nick
        foil[loc]=np.maximum(foil[loc],nick)
    return pack(h,gloss,foil,.92)

# Every die uses its own hand-drawn paths. A shape may cross the tile
# edge. The outer repeats carry the stroke across the wrap seam before
# Gaussian filtering and differentiating the field.
class Die:
    size=2048
    def __init__(self):
        n=self.size
        self.body=np.zeros((n,n),'u1')
        self.gold=np.zeros_like(self.body)
        self.cut=np.zeros_like(self.body)
        self.sign=1
        self.ang=0.
        self.pivot=(0,0)
        self.scale=1.
    def at(self,center=(0,0),angle=0,mirror=1,scale=1.):
        self.sign=mirror
        self.ang=angle
        self.pivot=center
        self.scale=scale
        return self
    def trace(self,plane,pens,thick,value,loop=False):
        xy=np.array(pens,'f')
        c,s=math.cos(self.ang),math.sin(self.ang)
        ori=np.array([[c*self.sign,s*self.sign],[-s,c]],'f')
        n=self.size
        path=xy@ori*self.scale+np.array(self.pivot)+np.array([1024.,1024.])
        path=np.rint(path).astype('i4')
        low=path.min(axis=0)-thick-2
        high=path.max(axis=0)+thick+2
        for ix in (-n,0,n):
            for iy in (-n,0,n):
                if high[0]+ix<0 or high[1]+iy<0 or low[0]+ix>=n or low[1]+iy>=n:continue
                px=path+np.array([ix,iy],dtype='i4')
                if thick:
                    cv2.polylines(plane,[px],loop,int(value),max(1,round(thick*self.scale)),cv2.LINE_AA)
                else:cv2.fillPoly(plane,[px],int(value),cv2.LINE_AA)
    def wire(self,pens,width=12,value=214,loop=False):
        self.trace(self.cut,pens,width+7,247,loop)
        self.trace(self.gold,pens,width,value,loop)
    def groove(self,pens,width=8,value=221):
        self.trace(self.cut,pens,width,value)
    def shell(self,pens,value=186,width=10):
        self.trace(self.body,pens,0,value)
        if width:self.wire(pens,width,233,True)
    def stud(self,x,y,r):
        self.trace(self.body,arc(x,y,r,r),0,238)
        self.wire(arc(x,y,r,r),max(6,r*.34))
        if r>18:self.trace(self.gold,arc(x,y,r*.49,r*.49),0,226)
def arc(x,y,a,b,start=0,end=TAU,n=99):
    return [(x+a*math.cos(t),y+b*math.sin(t)) for t in np.linspace(start,end,n)]
def bow(p,q,r,s,n=36):
    return [tuple((1-u)**3*np.array(p)+3*u*(1-u)**2*np.array(q)+3*(1-u)*u*u*np.array(r)+u**3*np.array(s)) for u in np.linspace(0,1,n)]
def ray(radius,angle):return (radius*math.cos(angle),radius*math.sin(angle))

def furnace(d):
    # Four cast chimneys twist together around a hot eye. Small arc
    # cuts suggest a sheet of that same fire folded over at the edge.
    def wheel(center,scale):
        for k in range(4):
            d.at(center,k*TAU/4,1,scale)
            flame=bow((61,-139),(-39,-361),(134,-478),(-32,-718))
            flame+=bow((-32,-718),(183,-594),(258,-527),(176,-381))
            flame+=bow((176,-381),(293,-431),(316,-482),(319,-525))
            flame+=bow((319,-525),(408,-277),(311,-207),(139,-61))
            d.shell(flame,166+52*(k%2),16)
            d.wire(bow((99,-165),(48,-323),(184,-410),(51,-601)),11)
            d.groove(bow((168,-134),(243,-249),(328,-295),(317,-389)))
            d.shell([(42,-144),(79,-78),(17,-84),(-23,-146),(0,-199)],211,8)
            d.stud(-83,-341,22)
            d.wire(arc(0,0,794,794,-1.77,-1.04),8)
        d.at(center,0,1,scale).stud(0,0,69)
    wheel((0,0),1.)
    wheel((-1024,-1024),.72)
    for k in range(4):
        a=k*TAU/4
        d.at(ray(1024,a),a)
        d.shell([(0,-176),(118,0),(0,176),(-118,0)],165,12)
        d.wire([(0,-97),(66,0),(0,97),(-66,0)],8,236,True)
        d.stud(0,0,25)

def lightning(d):
    # Two mobile commutators, a lightning staircase and a field of
    # gapped copper traces. Each trace ends in a recessed contact.
    def spindle(center,a,scale):
        for k in range(4):
            d.at(center,a+TAU*k/4,1,scale)
            d.shell([(16,-127),(16,-338),(-39,-267),(-39,-492),
                     (92,-664),(92,-406),(181,-520),(181,-339)],227 if k%2 else 147,13)
            d.wire([(42,-223),(42,-423),(4,-374),(4,-475),(54,-546)],8)
            d.shell([(245,-426),(245,-546),(351,-661),(350,-553)],205,7)
            for i in range(3):
                h=244+i*51
                x=239+i*44
                route=[(x,-h+72),(433+i*46,-h-127),(433+i*46,-615+i*27)]
                d.wire(route,11,237-i*47)
                d.stud(*route[-1],17)
            d.wire([(-43,-119),(-43,-177),(-153,-318),(-153,-599)],10)
            d.stud(-153,-599,23)
        d.at(center,a,1,scale)
        d.shell([(0,-113),(113,0),(0,113),(-113,0)],218,12)
        d.stud(0,0,40)
    spindle((0,0),TAU/8,.88)
    spindle((-1024,-1024),TAU/8,.88)
    for k in range(4):
        a=k*TAU/4
        d.at(ray(1024,a),a)
        d.wire([(-157,-132),(-157,132),(-48,237),(217,237)],10)
        d.stud(217,237,19)
        d.shell([(-101,-119),(44,-201),(102,-109),(102,91),(-44,159),(-101,92)],178,9)
        d.stud(0,0,56)

def tide(d):
    # Engraved nautilus. The fan is built chamber by chamber from
    # a logarithmic spiral, with a second line following the inner lip.
    def conch(center,angle,scale,mirror):
        d.at(center,angle,mirror,scale)
        def p(t,m=1.):
            r=34*math.exp(t*.223)*m
            return (r*math.cos(t),r*math.sin(t))
        shell=[p(t) for t in np.linspace(.1,13.24,264)]
        shell+=bow(shell[-1],(377,547),(-21,386),p(12.01,.29))
        d.shell(shell,171,20)
        d.wire([p(t,.907) for t in np.linspace(1.8,13.1,194)],8)
        for j,t in enumerate(np.linspace(6.49,13.18,19)):
            g=bow(p(t,.917),p(t-.28,.68),p(t-.19,.49),p(t-.05,.24))
            d.groove(g,15)
            d.wire(g[2:21],6,177+30*(j%3))
        d.stud(0,0,35)
        d.wire(bow((-582,-48),(-428,-737),(221,-823),(610,-422)),14)
        d.groove(bow((-632,-61),(-500,-800),(283,-901),(667,-432)),8)
        for x,y,r in [(-518,142,69),(-439,289,45),(-336,361,24),(533,-313,34),(431,-435,19)]:
            d.stud(x,y,r)
    conch((61,37),-.35,1.02,1)
    conch((-1011,-1031),2.69,.81,-1)
    for k in range(4):
        a=TAU*k/4
        d.at(ray(1024,a),a)
        d.shell(bow((0,-224),(-187,24),(-148,116),(0,177))+bow((0,177),(148,116),(187,24),(0,-224)),199,14)
        d.wire(bow((0,-121),(-71,-26),(-87,57),(0,114)),9)
        d.stud(17,36,31)

def sunrise(d):
    # The cast rosette has an alternating lancet/circle rhythm. A double
    # beaded rim and a compass at each junction hold the lattice together.
    def rose(center,scale):
        for k in range(12):
            d.at(center,TAU*k/12,1,scale)
            h=737 if k%2 else 531
            leaf=bow((0,-147),(-108,-227),(-92,-432),(0,-h))+bow((0,-h),(92,-432),(108,-227),(0,-147))
            d.shell(leaf,213 if k%2 else 146,14)
            d.wire([(0,-224),(0,-h+99)],8)
            d.stud(0,-338,28)
            if not k%2:d.stud(0,-658,67)
        d.at(center,0,1,scale).stud(0,0,122)
        d.wire(arc(0,0,791,791),21)
        d.wire(arc(0,0,839,839),9)
        for k in range(36):
            d.stud(*ray(831,k*TAU/36),14 if k%3 else 30)
    rose((0,0),.99)
    rose((-1024,-1024),.61)
    for k in range(4):
        a=TAU*k/4
        d.at(ray(1024,a),a)
        for s in (-1,1):
            d.wire(bow((0,-52),(s*167,-186),(s*150,-332),(0,-456)),15)
        d.stud(0,-253,48)
        d.stud(0,0,89)

def eclipse(d):
    # Two inverted kites, a cut moon, smoke crescents and a split central
    # mirror. Adjacent rows reverse the spin of the outer scythes.
    def mirror(center,angle,flip):
        d.at(center,angle,flip,.89)
        d.wire(arc(0,0,703,703,.58,2.6),18)
        d.wire(arc(0,0,703,703,3.69,5.7),18)
        for k in range(2):
            d.at(center,angle+k*math.pi,flip,.89)
            d.shell([(0,-842),(176,-524),(111,-278),(0,-137),(-111,-278),(-176,-524)],213,15)
            d.wire([(0,-740),(95,-513),(0,-336),(-95,-513)],9,237,True)
            d.stud(0,-519,30)
            d.wire([(0,-201),(0,-294)],7)
            crescent=bow((188,-491),(609,-464),(737,13),(293,464))
            crescent+=bow((293,464),(389,293),(494,-82),(179,-229))
            d.shell(crescent,151,13)
            d.wire(bow((249,-422),(598,-263),(539,82),(428,211)),11)
            d.groove(bow((249,-365),(516,-218),(489,30),(442,92)),11)
            d.shell([(89,-32),(180,-142),(297,0),(185,121)],177,11)
        d.at(center,angle,flip,.89).stud(0,0,79)
    mirror((0,0),-.41,1)
    mirror((-1024,-1024),.41,-1)
    for k in range(4):
        a=TAU*k/4
        d.at(ray(1024,a),a)
        d.wire([(-202,-122),(0,-391),(202,-122)],13)
        d.shell([(0,-252),(198,0),(0,252),(-198,0)],144,18)
        d.shell([(0,-126),(86,0),(0,126),(-86,0)],230,9)

def frost(d):
    # Lamellar snow ribs with a crystal blade in each fork, smaller
    # branching arms and long double-ended polar diamonds.
    def snow(center,turn,scale):
        for k in range(6):
            a=turn+TAU*k/6
            d.at(center,a,1,scale)
            d.shell([(0,-822),(67,-687),(16,-569),(16,-183),(0,-144),(-16,-183),(-16,-569),(-67,-687)],227,12)
            d.wire([(0,-750),(0,-631)],7)
            for s in (-1,1):
                d.at(center,a,s,scale)
                d.shell([(21,-342),(101,-403),(121,-519),(197,-628),(211,-487),(154,-377),(21,-279)],145,11)
                d.wire([(39,-191),(156,-266),(198,-344)],11)
                d.stud(198,-344,21)
            d.at(center,a+TAU/12,1,scale)
            d.shell([(0,-133),(59,-91),(44,-49),(0,-23),(-44,-49),(-59,-91)],155,11)
            d.stud(0,-482,32)
    snow((0,0),0,1.)
    snow((-1024,-1024),TAU/12,.68)
    for k in range(4):
        a=TAU*k/4
        d.at(ray(1024,a),a)
        d.shell([(0,-302),(126,-79),(126,79),(0,302),(-126,79),(-126,-79)],191,11)
        d.wire([(0,-182),(78,0),(0,181),(-78,0)],11,211,True)
        d.stud(0,0,31)

def motif(k):
    d=Die()
    [furnace,lightning,tide,sunrise,eclipse,frost][k](d)
    n=d.size
    rng=np.random.default_rng(18733+73*k)
    shell=soft(d.body.astype('f')/255,2.7)
    gold=soft(d.gold.astype('f')/255,1.7)
    cut=soft(d.cut.astype('f')/255,1.58)
    # The shading beneath the stamped bands extends a little beyond the
    # rings. A local engine-turned hatch rotates with the relief.
    y,x=np.mgrid[:n,:n].astype('f')/n
    u=(3*x-2*y)*TAU
    v=(3*y+2*x)*TAU
    noise=rng.standard_normal((n,n),dtype=np.float32)
    mottling=soft(noise,19.,13.)*52
    linen=(np.cos((128+4*k)*u+.44*np.sin(18*v))*.51+np.sin((153-5*k)*v+.81*np.cos(20*u))*.35)
    sd=soft(shell,31.)*.33+soft(cut,12)*.45
    height=.72*shell+.87*gold-1.08*cut+.032*linen+.026*noise+.054*mottling
    lacquer=.142+.13*sd+.047*mottling+.87*shell-.26*cut+.045*linen
    foil=gold*(.93+.092*mottling+.062*noise)
    return np.roll(pack(height,lacquer,foil,1.17),(931,1147),(0,1))

def write(label,q):
    expected=4096 if not label else 2048
    assert q.shape==(expected,expected,4) and q.dtype==np.uint8
    stats=[]
    for k in range(4):
        data=q[:,:,k].astype('f')
        mean,sigma=float(data.mean()),float(data.std())
        jumps=[]
        for a in (data,data.T):
            v=np.abs(a[0]-a[-1]).mean()
            w=np.abs(a[2::8]-a[1::8]).mean()
            jumps.append(float(v/(w+.02)))
        assert sigma>7 and (k>=2 or abs(mean-127.5)<4),(label,k,mean,sigma)
        assert max(jumps)<4,(label,k,jumps)
        stats.append(round(sigma,2))
    out=ART/('T_Highcourt'+('_'+label if label else '')+'.tga')
    raw=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,expected,expected,32,40)
    raw+=q[:,:,[2,1,0,3]].tobytes()
    if '--verify' in sys.argv:assert out.read_bytes()==raw,out
    else:out.write_bytes(raw)
    print(out.name,expected,stats,hashlib.sha256(raw).hexdigest()[:24],flush=True)
    if '--proof' not in sys.argv:return
    PROOF.mkdir(parents=True,exist_ok=True)
    if not label:q=q[275:1571,408:2427]
    a,b,c,m=np.moveaxis(q.astype('f')/255.,2,0)
    c=.8*c+.1
    direct=.77+.68*(a-.5)-.84*(b-.5)
    tone=np.array([(187,63,33),(26,132,147),(9,143,136),(205,116,41),(104,52,157),(101,171,217)][ELEMENTS.index(label)] if label else (79,113,134),'f')
    metal=np.array((254,191,83) if label else (179,197,213),'f')
    body=tone*(.57+c[:,:,None]*.88)
    rgb=(body+(metal-body)*m[:,:,None])*direct[:,:,None]+42*sat(direct[:,:,None])**5
    rgb=cv2.resize(np.clip(rgb,0,255).astype('u1'),(756,756) if label else (1024,656),interpolation=cv2.INTER_AREA)
    cv2.imwrite(str(PROOF/('Test'+label+'.png')),rgb[:,:,::-1])
    return rgb

if __name__=='__main__':
    assert __debug__
    write('',steel())
    cards=[write(e,motif(i)) for i,e in enumerate(ELEMENTS)]
    if '--proof' in sys.argv:
        page=np.vstack([np.hstack(cards[:3]),np.hstack(cards[3:])])
        cv2.imwrite(str(PROOF/'Dies.png'),page[:,:,::-1])
    print('HighcourtFinish PASS. One 4096 pressure plate and six 2048 filigree dies.')
