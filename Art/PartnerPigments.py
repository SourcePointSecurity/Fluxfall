"""Generate and validate the five fired-enamel patterns.

The master planes are analytic drawings. Each 768 x 576 plate produces a
48 x 36 area-filtered swatch field used by the UE vertex pass at bind time.
The same coordinates drive the packed Blender materials. UVs are expressed
in local centimetres, never world position, so patterns travel with the rig.
"""
from PartnerLayout import *
import numpy as np
import zlib,struct
from math import tau

W,H,K=48,36,16
ROLES=('hide','mask','ear','wing','scale','mantle','tail')
DYE={name:f'995c{192+i:02x}' for i,name in enumerate(ROLES)}

def rgb(key):
    return np.array(list(bytes.fromhex(key)),dtype=float)

def plate(actor,width=W*K,height=H*K,first=0,end=None):
    y,x=np.mgrid[first:(height if end is None else end),:width]
    u=(x+.5)/width;v=1-(y+.5)/height
    def ease(t):
        a=np.clip(t,0,1)
        return a*a*(3-2*a)
    def layer(A,B,t):
        return A+np.asarray(t)[:,:,None]*(B-A)
    def shade(A,ink,weight):
        return layer(A,rgb(ink),weight)
    def band(r,t,w,f=.004):
        return ease((w+f-abs(r-t))/f)
    def inside(r,t,f=.004):
        return ease((t+f-r)/f)
    def dot(i,j,a,b,ink,gain=1):
        nonlocal paint
        paint=shade(paint,ink,inside(np.hypot((u-i)/a,(v-j)/b),.96,.08)*gain)
    def rail(x,y,thick,ink,gain=1):
        nonlocal paint
        paint=shade(paint,ink,band(x,y,thick)*gain)
    def quake(a,b):
        return np.sin(a*6.28318530718)*np.sin(b*6.28318530718)
    def fold(x):return abs(np.mod(x,1)-.5)
    if actor==6:
        # Blue-white winter coat. Grooved six-point rosettes sit between
        # irregular dark guard hairs and a line of white snow grains.
        p=u+.018*np.sin(13*v)
        ridge=abs(v-.55)+.16*fold(p*4)
        paint=layer(rgb('406590'),rgb('e8fcfe'),ease((.55-ridge)*2.9))
        for i,j,scale in ((.16,.31,.72),(.28,.78,.91),(.47,.48,1.26),(.74,.34,.88),(.89,.71,.97)):
            a=(u-i)*1.34/scale;b=(v-j)/scale
            r=np.hypot(a,b);theta=np.arctan2(a,b)
            petal=.09+.069*abs(np.cos(3*theta))**5
            paint=shade(paint,'2d5082',inside(r,petal,.007))
            paint=shade(paint,'7aeee7',inside(r,petal*.71,.005))
            paint=shade(paint,'4775af',inside(r,.041,.004))
            dot(i,j,.015*scale,.02*scale,'f2ffff')
        for j in (.12,.94):
            path=j+.026*np.sin(25*p)
            rail(v,path,.024,'162e52')
            rail(v,path-.009,.0045,'8aefff')
        for i in range(8):
            dot(.0625+i*.125,.16+.020*(i%2),.008,.011,'e7fcff')
        for i,j in ((.085,.62),(.28,.44),(.56,.79),(.69,.67),(.69,.78),(.884,.48),(.53,.23)):
            dot(i,j,.025,.031,'273e62',.82)
            dot(i-.007,j+.004,.011,.016,'f0ffff')
    elif actor==7:
        # Black salamander streaks frame a river of hot ceramic. Asymmetric
        # teardrops and bubbles follow the same path as the orange glaze.
        path=v-.066*np.sin(11*u+.85)-.031*np.sin(19*u)
        r=abs(path-.52)
        paint=layer(rgb('2b1a2f'),rgb('f04e22'),ease((.49-r)*4.7))
        paint=shade(paint,'ed9a26',inside(r,.127,.067)*.84)
        rail(path,.52,.041,'ffe17b')
        rail(path,.49,.010,'ffd147')
        for s in (-1,1):
            ledge=.52+s*(.22+.084*np.sin(17*u+.4*s))
            rail(path,ledge,.048,'511728')
            rail(path,ledge+s*.023,.009,'f2a649')
        for i in range(9):
            x0=.073+i*.11
            y0=.51+(.29 if i%2 else -.27)+.02*np.sin(27*x0)
            a=(u-x0)*1.44;b=(v-y0)
            r=np.hypot(a,b*(1+a*5))
            paint=shade(paint,'251e31',inside(r,.075,.005))
            paint=shade(paint,'d95424',inside(r,.051,.003))
            dot(x0+.013,y0+.008,.012,.016,'ffe265')
    elif actor==8:
        # The leading edge is luminous mint. A nested sequence of scalloped
        # wave fronts and a pearl line trails into deep blue at the wingtip.
        path=v+.087*np.sin(10.5*u+1.4)+.162*u
        paint=layer(rgb('122f62'),rgb('35dfc3'),ease((path-.06)*1.35))
        for i in range(5):
            t=.12+i*.205
            r=path-t-.064*np.cos(11*u+i*.6)
            paint=shade(paint,'133458',band(r,0,.042)*.69)
            rail(r,-.02,.014,'63ecdb',.84)
            rail(r,.03,.008,'adfbef')
        for j in range(10):
            i=.046+.101*j;v0=.73+.08*np.sin(8*i)
            dot(i,v0,.038,.048,'085c77')
            dot(i+.005,v0,.024,.033,'ddfff1')
            dot(i-.002,v0-.005,.011,.014,'36cdd6')
        for i in range(3):
            ring=np.hypot((u-(.18+.31*i))*1.32,v-(.31+.1*(i%2)))
            rail(ring,.088,.007,'ffc175',.84)
            rail(ring,.049,.013,'74f7e3',.93)
    elif actor==9:
        # Rows of overlapping mineral scales. Each copper edge catches a
        # second, thinner glint. The pale seams cut against the main grain.
        paint=layer(rgb('244542'),rgb('75b99c'),v)
        for i in range(4):
            a=fold(u*3.5+i*.5)
            hem=.04+i*.247+.15*a*1.85
            edge=v-hem
            paint=shade(paint,'487962',ease((edge+.01)*8)*.6)
            paint=shade(paint,'b7d4a0',ease((edge+.01)*6)*(.47-a)*1.3)
            rail(edge,0,.034,'203c3d')
            rail(edge,.007,.017,'c58245')
            rail(edge,.021,.006,'f1c588')
            rail(edge,.084,.009,'9aca93',.8)
        for i in range(4):
            dot(.095+.286*i,.53,.018,.022,'e2b56d')
            dot(.236+.286*i,.30,.011,.015,'80cca7')
    elif actor==10:
        # A luna moth pattern with a sapphire-and-coral false eye, swept
        # veins and crescent catchlights. Both wings sample positive span.
        paint=layer(rgb('482858'),rgb('b98adb'),ease(.12+u*.63+.52*v))
        paint=shade(paint,'ef947f',ease((v-.39)*2.1)*.65)
        rim=v-.12*np.sin(6*u)+.32*u
        for j,c in enumerate(('4c225a','fda8ae','6f367b','f5d59e')):
            rail(rim,.28+.062*j,.023,c)
        for i in range(7):
            path=.15+.099*i+.08*np.sin(3.7*u+i*.29)-.17*(1-u)
            rail(v,path,.009,'6b326a',.65)
            rail(v,path+.018,.003,'efaccd',.76)
        a=(u-.686)*1.29;b=(v-.636)-.18*(u-.686)
        ring=np.sqrt(a*a+(b*1.04)**2)
        for r,c in ((.222,'391e4c'),(.196,'ee96bb'),(.17,'ffda8d'),(.144,'693475'),
                    (.118,'bda2fc'),(.095,'361e4a'),(.046,'905a9e')):
            paint=shade(paint,c,inside(ring,r))
        dot(.65,.681,.034,.048,'f8ffe0')
        dot(.713,.617,.015,.019,'fafdb8')
        for j in range(7):dot(.21+.109*j,.155+.057*np.sin(5.3*j),.018,.022,'fee4ba')
    else:raise ValueError(actor)
    # Hammer marks and ceramic flecks are visible in the packed Blender
    # image. UE uses M_Rivet for the fine grain over the filtered glaze.
    grain=quake(161*u+17*v,178*v+21*u)*2.8+quake(56*u,71*v)*1.9
    return np.clip(np.rint(paint+grain[:,:,None]),0,255).astype(np.uint8)

def png(p):
    def chunk(tag,data):
        return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
    raw=b''.join(b'\0'+row.tobytes() for row in p)
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',p.shape[1],p.shape[0],8,2,0,0,0))+
            chunk(b'sRGB',b'\0')+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))

def uv(role,key,verts):
    x,y,z=np.asarray(verts).T
    if role=='hide':u,v=(x+25)/50,(y+18)/36
    elif role=='mask':u,v=(y+17)/34,(z+14)/28
    elif role=='ear':u,v=np.abs(y)/18,(z+3)/27
    elif role=='wing':
        dx,dy=(-.8,14.5) if '_elbow_' in key else (-3,27) if '_tip_' in key else (0,0)
        u=(np.abs(y)+dy)/42
        v=(x+dx+22)/43
    elif role=='scale':u,v=(x+25)/50,(z+15)/33
    elif role=='mantle':u,v=(x+13)/27,np.abs(y)/18
    elif role=='tail':u,v=(x+14)/18,(z+8)/16
    else:raise ValueError(role)
    return np.clip(np.stack((u,v),axis=1),0,1)

def surface(actor):
    return ART/f'Partner{LABELS[actor]}.png'

def make(write):
    lines=['// Art/PartnerPigments.py. Area-filtered sRGB glaze, bottom to top.',
           f'static constexpr int32 DyeWidth={W},DyeHeight={H};',
           'static constexpr uint32 DyeRGB[][DyeWidth*DyeHeight]={']
    for actor in LABELS:
        src=plate(actor)
        data=png(src)
        if write:surface(actor).write_bytes(data)
        assert surface(actor).read_bytes()==data
        pixels=np.rint(src.reshape(H,K,W,K,3).mean(axis=(1,3))).astype(np.uint8)[::-1]
        lines.append('    { // '+LABELS[actor])
        rgb8=pixels.reshape(-1,3)
        for j in range(0,len(rgb8),12):
            lines.append('        '+''.join('0x'+v.tobytes().hex()+',' for v in rgb8[j:j+12]))
        lines.append('    },')
        print(LABELS[actor],src.shape,len(data),'bytes,',len(set(v.tobytes() for v in rgb8)),'swatches')
    lines.append('};')
    path=SRC/'PartnerGlaze.inl'
    data=('\n'.join(lines)+'\n').encode()
    if write:path.write_bytes(data)
    assert path.read_bytes()==data

def master(actor):
    return ART/f'T_Partner_{LABELS[actor]}.tga'

def relief(actor,side=2048):
    # Render the vector drawing at native resolution, then derive an engraved
    # border around each colour transition. No enlargement of the small proof.
    color=np.concatenate([plate(actor,side,side,start,start+128) for start in range(0,side,128)])
    pigment=color.astype(np.float32)/255
    value=pigment@np.array([.28,.57,.15],dtype=np.float32)
    dy,dx=np.gradient(value)
    trench=np.clip(np.hypot(dx,dy)*9.5,0,1)
    v,u=np.mgrid[:side,:side].astype(np.float32)/side
    groove=np.sin((u*19+v*13+.29*np.sin(v*29))*np.float32(tau))
    weave=np.cos((v*326+u*37+.3*np.sin(u*11))*np.float32(tau))
    comb=np.cos((u*49-v*92+.11*np.sin(v*27))*np.float32(tau))
    # Micromachining covers the individual shells. The airfoils have broad
    # parallel canals while the crystals are cut across the grain.
    blade=np.power(np.clip(.5+.5*groove,0,1),16)
    flake=np.power(np.clip(.5+.5*comb,0,1),7)
    coat=.38+.43*value-.29*trench-.08*blade-.05*flake+.024*weave
    color=np.clip(np.rint(color.astype(np.float32)+(-5*blade+1.1*weave-4*flake)[:,:,None]),0,255).astype(np.uint8)
    relief=np.clip(np.rint(coat*255),6,249).astype(np.uint8)
    pixels=np.concatenate((color[:,:,::-1],relief[:,:,None]),axis=2)
    head=struct.pack('<BBB5xHHHHBB',0,0,2,0,0,side,side,32,40)
    return head+pixels.tobytes()

if __name__=='__main__':
    if '--masters' in sys.argv:
        for actor in LABELS:
            data=relief(actor)
            if '--write' in sys.argv:master(actor).write_bytes(data)
            assert master(actor).read_bytes()==data
            print(master(actor).name,len(data),'bytes',flush=True)
    else:make('--write' in sys.argv)
