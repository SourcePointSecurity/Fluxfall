"""Build the four original Tideplate transfer sheets. Run with --write, then with no flags.

B is the inlaid metal mask, A the moving glint channels. Signed RG gradients are
tangent-space relief. Tiles are lossless 32-bit, top-origin TGA imported as BC7.
There is no user profile data or downloaded imagery.
"""
from pathlib import Path
from math import pi, sin, cos
import sys,struct
import numpy as np
from PIL import Image,ImageDraw
from scipy.ndimage import gaussian_filter

HERE=Path(__file__).resolve().parent
CRESTS=['Hart','Crab','Drake','Chart']
# Printed body, cut foil, hand-engraved edges, luminous pins.
PAINT=[
 ('10352F','73FBCB','EFDDA7','6AFFCB'),
 ('361820','F38945','FFCE7A','FF8357'),
 ('182964','78DEFF','D2AEFF','6FDEFF'),
 ('241E37','EECB76','FFF1CE','FFC680')]
N=2048
HEADER=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)
def glyph(kind):
    # A 2x repeating cell of insignia. Cutting and glow are independent layers.
    size=N//2
    image=Image.new('LA',(size,size))
    draw=ImageDraw.Draw(image)
    def xy(x,y):return round(size*(.5+x/128)),round(size*(.5+y/128))
    def path(points,w,ink=1,shine=0,closed=False):
        points=list(points)
        if closed:points.append(points[0])
        draw.line([xy(x,y) for x,y in points],(round(255*ink),round(255*shine)),width=max(1,round(w*size/128)),joint='curve')
    def point(x,y,r,k=1,g=0):
        draw.ellipse([xy(x-r,y-r),xy(x+r,y+r)],(round(255*k),round(255*g)))
    def turn(points,r):
        return [(x*cos(r)-y*sin(r),x*sin(r)+y*cos(r)) for x,y in points]
    def ring(r,w,k=1,g=0,n=84,start=0,end=2*pi):
        path([(r*cos(a),r*sin(a)) for a in np.linspace(start,end,2*n+1)],w,k,g)
    if kind==0:
        # Mirrored hart antlers and split leaves.
        for sign in (-1,1):
            def horn(points,w=2,k=1,g=0):
                path([(x*sign,y) for x,y in points],w,k,g)
            horn([(0,38),(11,18),(8,-3),(15,-9),(20,-1),(14,13)],2.4)
            horn([(6,0),(27,-17),(32,-35),(26,-44)],3)
            horn([(13,-6),(27,-17),(32,-35)],1.1,.8,1)
            horn([(24,-15),(38,-15),(46,-28)],2)
            horn([(26,-18),(20,-33),(22,-40)],2.2)
            horn([(13,-5),(9,-20),(13,-28)],1.7,.91,.9)
            horn([(8,14),(27,3),(40,5),(32,14),(15,21)],1.8,.74,.4)
            horn([(9,18),(24,13),(36,7)],1)
            horn([(9,20),(23,22),(32,33),(18,32),(5,26)],1.6,.92,.2)
            # Leaf veins run out to the rim of each blade.
            horn([(13,24),(21,26),(29,31)],.48,.91,.45)
            for j in range(3):
                horn([(17+j*5,15.3-j*2),(21+j*5,9.7-j*2)],.38,.8,.22)
                horn([(15+j*4,24.5+j*1.6),(18+j*4,22+j*1.9)],.36,.82,.13)
            horn([(0,-19),(2.5,-9),(0,-4)],.45,.9,.3)
            point(sign*4,15,1.7,1,1)
            point(sign*44,-9,2.3,.97,.66)
        path([(0,-25),(5,-9),(0,1),(-5,-9)],1.8,.96,.79,True)
        ring(42,2.1,.75,.78,27,.46,2.68)
    elif kind==1:
        # A boiler hatch, interrupted screw ring and opposing pincers.
        ring(12,5,1,1)
        ring(8,1.1,.48,.67)
        # Calibrated teeth and slotted screws around the pressure hatch.
        for i in range(32):
            path(turn([(15.2,0),(17.8 if i%4==0 else 16.7,0)],pi*i/16),.48,.92,.57 if i%4==0 else .17)
        for i in range(8):
            a=pi*i/4
            ring(20,3.7,.95,.25,9,a+.08,a+.62)
            ring(43,1.6,.66,.51,8,a+.09,a+.63)
            x,y=turn([(37,0)],a)[0]
            point(x,y,2.2,.94,.4)
            path(turn([(35,-.55),(39,.55)],a),.46,.12,.04)
            point(x,y,.8,0,0)
        for i in range(2):
            a=pi*i
            shape=[(8,-22),(23,-32),(35,-19),(35,1),(24,-11),(21,-6),(31,6),(22,19),(3,26)]
            path(turn(shape,a),4,.9,.41)
            path(turn(shape[:4],a),1.4,1,1)
            path(turn([(6,-2),(8,3),(0,4),(-4,2)],a),1.25)
    elif kind==2:
        # An interlocking wing and forked serpentine tail.
        for i in range(2):
            a=pi*i
            for j in range(4):
                x,y=12+j*5,-9+j*8
                path(turn([(x,y),(x+13,y-10),(x+18,y-19),(x-3,y-6)],a),2.2,1,.22+.18*j)
                # Feather shaft and hooked cuts inside each wing.
                path(turn([(x-1,y-3),(x+8,y-9),(x+15,y-16)],a),.48,.85,.42)
                for n in range(3):
                    path(turn([(x+3*n,y-3-2*n),(x+2+3*n,y-8-2*n)],a),.36,.77,.18)
            path(turn([(-41,11),(-27,26),(-9,30),(8,20),(17,5),(6,-8),(0,0)],a),3.4,.8,.36)
            path(turn([(-36,13),(-26,22),(-10,26),(5,19),(12,6)],a),1.15,1,1)
            path(turn([(-25,7),(-20,9),(-11,18),(1,14)],a),1.4,.8,.1)
            point(*turn([(-17,14)],a)[0],1.6,.88,.94)
        path([(5,-18),(-7,1),(0,1),(-5,18),(7,-1),(0,-1),(5,-18)],1.9,1,1)
    else:
        # Ship's wind rose with eight cut rays, minute register and pinion.
        ring(35,2);ring(31,1.1,.82,.28)
        ring(10,2.7,1,1)
        for i in range(48):
            a=pi*i/24
            path(turn([(37,0),(43 if i%3==0 else 40,0)],a),1.35,.83,.94 if i%3==0 else .11)
            path(turn([(36.9,0),(38.8,0)],a+pi/48),.44,.93,.2)
        for i in range(8):
            a=pi*i/4
            tip=27 if i%2 else 45
            path(turn([(10,-5),(tip,0),(10,5)],a),2,1,.3)
            path(turn([(10,1),(tip,0)],a),1.5,.82,.94)
            for j in range(4 if i%2 else 7):
                path(turn([(12+j*3,-2.9+j*.27),(14+j*3,-.7)],a),.38,.89,.35)
        point(0,0,4,.97,.67)
        for sign in (-1,1):
            path([(sign*20,sign*45),(sign*44,sign*45),(sign*44,sign*22)],1.2,.83,.58)
    return gaussian_filter(np.asarray(image,dtype=np.float32)/255.,(.46,.46,0),mode='wrap')

def build(kind):
    rng=np.random.default_rng(21531+kind)
    x=(np.arange(N,dtype=np.float32)[None,:]+.5)/N
    y=x.T
    # Shear the lattice continuously. UV = local receiver cm / repeat length.
    dx=(2*x+y)%1-.5
    dy=(2*y)%1-.5
    icons=glyph(kind)
    size=icons.shape[0]
    icon=icons[((dy+.5)*size).astype(np.int32)%size,((dx+.5)*size).astype(np.int32)%size]
    g,h=icon[:,:,0],icon[:,:,1]
    d=np.hypot(dx,dy)
    lp=np.abs(np.sin(2*pi*(x*(2+kind)+y*(3-kind))))
    def stripe(q,w):
        half=2.75/N
        return np.clip((w+half-np.abs(q))/(2*half),0,1)
    def arc(q,w):
        return stripe(q-np.round(q),w)
    # Lattice and contrasting channels continue around every seam.
    if kind==0:
        a,b=np.abs(dx),np.abs(dy)
        lattice=np.maximum(stripe(a+.56*b-.535,.008),stripe(a+.56*b-.592,.0035))
        rim=stripe(a+.56*b-.561,.004)
        ridge=(d+.028*np.sin(2*pi*dx*6+np.sin(2*pi*dy*6)))
    elif kind==1:
        edge=np.maximum(np.abs(dx)+.552*np.abs(dy),np.abs(dy))
        lattice=np.maximum(stripe(edge-.42,.012),stripe(edge-.445,.006))
        rim=stripe(edge-.463,.008)*np.clip((lp-.38)*2.,.24,1)
        ridge=np.hypot(dx,dy)
    elif kind==2:
        wave=dy+(.036*np.sin(dx*4*pi)+.015*np.sin(dx*8*pi))
        lattice=np.maximum(arc(wave-.436,.009),arc(wave+.436,.011))
        rim=arc(wave+.41,.005)
        ridge=wave
    else:
        edge=np.abs(dx)+np.abs(dy)
        lattice=np.maximum(stripe(edge-.624,.011),stripe(d-.464,.004))
        rim=stripe(edge-.646,.004)
        ridge=d
    seam=stripe(d-.391,.006)*(.15+.56*lp)
    ink=np.maximum.reduce([g,lattice*.87,rim*.94,seam])
    glow=np.maximum(h,rim*.83)
    del dx,dy,g,h,icon,icons,lattice,rim,seam,lp
    # Each foil has a different cutting direction. Integer frequencies keep
    # the fine grooves continuous across both edges of the receiver UVs.
    u,v=((151,237),(244,-121),(181,273),(267,-117))[kind]
    tool=(.5+.5*np.cos(2*pi*(u*x+v*y)+.55*np.sin(2*pi*(17*x-11*y))))**4
    cut=tool*(.72*ink+.28*glow)
    del tool
    # Radial tooling fades before the cell cuts. Continuous fine striations, pores
    # and fine diagonal filing vary the height field even between raised crests.
    wheel=np.sin(2*pi*ridge*52)*np.clip((.45-d)*18,0,1)
    # Preserve the physical width of tooling and the strength of tangent
    # gradients while sampling both broad strokes and fine cuts at full size.
    scale=N/1024.
    def brush(sy,sx):
        return scale*gaussian_filter(rng.standard_normal((N,N),dtype=np.float32),(sy*scale,sx*scale),mode='wrap')
    grain=brush(.52,5.6)
    oxide=brush(2.1,2.1)
    score=brush(.78,8.2)
    pits=np.clip((oxide-.22)*5,0,1)
    file=np.sin(2*pi*(43*x+70*y)+.24*np.cos(2*pi*(7*x+5*y)))
    depth=gaussian_filter(ink+.17*glow,1.75*scale,mode='wrap')+.031*wheel+.057*file+.29*grain-.38*pits+.5*score-.028*cut
    ink*=1-.09*cut
    glow*=1-.045*cut
    del d,ridge,wheel,oxide,score,file,cut
    def slope(axis):return .5+.93*scale*(np.roll(depth,1,axis)-np.roll(depth,-1,axis))
    packed=np.stack((np.clip(ink*(1-.48*pits)+.034+.089*grain,0,1),slope(0),slope(1),glow),axis=2)
    pixels=np.rint(np.clip(packed,0,1)*255).astype(np.uint8)
    return HEADER+pixels.tobytes()

def check(kind,blob):
    assert len(blob)==18+4*N*N and blob[:18]==HEADER
    a=np.frombuffer(blob,dtype=np.uint8,offset=18).reshape(N,N,4).astype(np.float32)/255.
    assert np.max(abs(a[:,:,1:3].mean(axis=(0,1),dtype=np.float64)-.5))<.0025
    assert .055<(a[:,:,0]>.52).mean()<.42
    assert .01<(a[:,:,3]>.5).mean()<.21
    for k in range(4):
        p=a[:,:,k]
        assert p.std()>.045
        for v in (p,p.T):
            diff=abs(v[0]-v[-1]).mean()
            mean=abs(v[1:]-v[:-1]).mean()
            assert diff<mean*1.83+.008,(kind,k,diff,mean)
    print(CRESTS[kind], 'inlay %.1f%%  glint %.1f%%'%(100*(a[:,:,0]>.5).mean(),100*(a[:,:,3]>.5).mean()))

if __name__=='__main__':
    for key,name in enumerate(CRESTS):
        data=build(key)
        check(key,data)
        file=HERE/('T_Tide_'+name+'.tga')
        if '--write' in sys.argv:file.write_bytes(data)
        assert file.read_bytes()==data,name
    print(f'Tideplate textures PASS {len(CRESTS)} x {N} metallic inlay, relief and glint masks')
