"""Glass Marshal, the Keep's optical surveyor.
Original articulated edit scene and compact runtime triangles. +X faces the
operator. Dimensions in cm. Every mirrored window has positive scale.
"""
import sys
from pathlib import Path
from math import pi,cos,sin,exp,atan2
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import cube,arc,ball,pipe,beam,polar,spokes,leaf,tr,add,mul,sub,D,M,A,I,C,G,L,F,B,S,Q
layout='nave lantern lens lens port starboard portpin starpin caliper caliper visor pendulum'.split()
layout+=['thigh','shank','shoe']*4+['piston']*4+['crown']*4+['stay']*4
marks=['dial','seal']
palette='100e22 233b59 5c4081 f8ebc7 a64d34 f2b64c 116e79 4bd2cc e24e5b fff0ff ff355c'
def begin(key):
    z.setup(0,key);z.stem='marshal_'+key;z.colors=palette.split()
def end():z.write((0,0,0))
def disc(c,r,d,col,n=12):
    beam(add(c,(-d*.5,0,0)),add(c,(d*.5,0,0)),r,col,n)
def collar(c,r,a,b,d,thick,col,n=8):
    k=len(z.pts)
    arc((0,0,0),r,a,b,d,thick,col,n)
    z.pts[k:]=[add(c,(h,x,y)) for x,y,h in z.pts[k:]]
def glass(x,points,col,thick=2.4,edge=True):
    # Bordered stained glass. Euclidean window coordinates are (Y,Z).
    signed=sum(p[0]*q[1]-q[0]*p[1] for p,q in zip(points,points[1:]+points[:1]))
    if signed<0:points=list(reversed(points))
    z.extrusion([(x+t,y,h) for t in (-thick*.5,thick*.5) for y,h in points],2,len(points),col)
    if edge:
        for p,q in zip(points,points[1:]+points[:1]):
            beam((x+thick*.5,*p),(x+thick*.5,*q),1.25,D,5)
def lozenge(c,w,h,col):
    x,y,t=c
    glass(x,[(y-w,t),(y,t-h),(y+w,t),(y,t+h)],col)
def rosette(c,r,n,phase=0.):
    x,y,h=c
    for i,t in enumerate(spokes(n,phase)):
        def p(scale,offset):return (y+r*scale*cos(t+offset),h+r*scale*sin(t+offset))
        glass(x,[p(.17,0),p(.62,2.65/n),p(.92,0),p(.62,-2.65/n)],(F,B,I)[i%3])
        glass(x,[p(.19,0),p(.57,2.2/n),p(.56,-2.2/n)],Q if not i%3 else A,2.9,False)
    disc((x+1.7,y,h),r*.235,4,G,n)
    disc((x+4,y,h),r*.15,3,Q,n)
def house():
    begin('nave')
    for h,lo,hi,height,col in [(-60,37,46,9,D),(-51,46,62,11,G),(-37,61,50,16,A),
        (-26,54,56,8,G),(1,56,49,48,L),(29,53,56,9,C),(35,59,55,5,G),(52,55,30,30,M)]:
        pipe((0,0,h),lo,height,col,10,hi)
    for j,t in enumerate(spokes(10,pi/10)):
        def v(x,y,h):return tr((x,y,h),t)
        beam(v(58,0,-52),v(54,0,32),4,M,7)
        beam(v(59,0,-51),v(57,0,-35),4.5,C,6)
        beam(v(57,0,-29),v(53,0,25),2,G,6)
        beam(v(54,0,32),v(33,0,67),3,I,6)
        cube(v(50,16,0),(7,19,41),D,t)
        cube(v(54,16,0),(2,14,34),A,t)
        for a in [-1,1]:
            beam(v(56,17,17*a),v(56,12,5*a),2,F,6)
            beam(v(56,17,17*a),v(56,21,5*a),2,F,6)
        ball(v(56,17,0),3.1,Q,7,3)
        for h in [-50,33]:ball(v(57,0,h),4,G,7,3)
    # Decorative overhangs and the brass carrier under the optical head.
    for s in [-1,1]:
        for hand in (-1,1):
            beam((24*hand,36*s,-12),(51*hand,63*s,-6),14,M,8,11)
            disc((53*hand,63*s,-6),13,9,C,8)
        leaf((-13,48*s,-27),s*pi*.5,48,11,12,-8,A)
        leaf((-6,48*s,-30),s*pi*.5,40,9,8,-7,G)
    end()
    begin('lantern')
    pipe((0,0,5),31,18,M,10);pipe((0,0,12),35,5,G,10)
    pipe((0,0,39),26,52,D,10,25)
    for j,t in enumerate(spokes(8,pi/8)):
        def v(x,y,h):return tr((x,y,h),t)
        cube(v(25,0,35),(3,15,37),L,t)
        cube(v(28,0,39),(3,3,43),Q if j%2==0 else F,t)
        for s in (-1,1):
            beam(v(28,s*7,49),v(29,0,60),1.8,G,5)
            beam(v(30,s*7,25),v(30,0,17),1.9,I,5)
        beam(v(29,11,11),v(28,11,62),3,C,6)
        ball(v(26,11,64),3,G,6,3)
    for h,r,d,c,top in [(64,35,6,G,34),(71,33,9,M,26),(97,26,45,A,5),(120,7,5,G,4)]:
        pipe((0,0,h),r,d,c,10,top)
    for t in spokes(8,pi/8):beam(polar(31,t,71),polar(5,t,119),2,G,5)
    pipe((0,0,139),5,36,C,6,.7)
    ball((0,0,132),(7,7,9),Q,7,4)
    end()
    begin('visor')
    for x,r,d,m in [(0,40,11,M),(7,39,5,G),(11,34,5,D),(14,31,4,A)]:
        disc((x,0,0),r,d,m,12)
    rosette((17,0,0),30,9)
    for i,t in enumerate(spokes(12)):
        collar((13,0,0),36,t-.18,t+.18,5,6,C if i%2 else I,4)
        disc((18,36*cos(t),36*sin(t)),1.7,3,G,6)
    for s in (-1,1):
        glass(6,[(s*15,-37),(s*32,-27),(s*16,-57),(s*6,-62)],G)
        glass(8,[(s*15,-34),(s*22,-32),(s*12,-52)],Q)
    end()
    begin('pendulum')
    for y in (-7,7):
        beam((0,y,-39),(0,y,0),2.1,G,6)
        for h in (-5,-11,-21,-31):ball((0,y,h),3.2,C,6,3)
    lozenge((0,0,-48),16,24,G);lozenge((2,0,-48),12,18,D);lozenge((4,0,-48),8,12,Q)
    end()

def optic():
    begin('lens')
    # A rotating, iris-like shutter with a bright central aperture.
    for x,r,depth,m in [(-7,27,19,M),(1,30,6,A),(7,31,5,G),(10,25,5,D),(15,23,6,Q)]:
        disc((x,0,0),r,depth,m,12)
    for i,t in enumerate(spokes(10)):
        def p(r,a):return (r*cos(t+a),r*sin(t+a))
        glass(19,[p(26,-.25),p(26,.22),p(13,.57),p(16,.07)],C if i%2 else I,3,False)
        disc((12,*p(28,0)),2.2,5,D,7)
        collar((7,0,0),33,t-.2,t+.2,4,5,F,4)
    ball((18,0,0),(12,14,14),Q,12,6)
    end()
    for side,name in [(-1,'port'),(1,'starboard'),(-1,'portpin'),(1,'starpin')]:
        tip=name.endswith('pin')
        begin(name)
        n=2 if tip else 3
        step=31
        for j in range(n):
            p=j*step
            s=side
            y=(p+step*.5)*s
            z0=-34+5*j if tip else -50+7*j
            peak=(75-24*j if tip else 93+17*j)
            top=peak-28
            pane=[(p*s,z0),((p+step)*s,z0+6),((p+step)*s,top),(y,peak),(p*s,top)]
            glass(0,pane,L if j%2 else A,5,False)
            for a,b in zip(pane,pane[1:]+pane[:1]):
                beam((1,*a),(1,*b),3.4,M,6)
                beam((4,*a),(4,*b),1.85,G,6)
            height=(peak-z0)/2.-16
            mid=(top+z0)*.5
            for k in (-1,1):
                glass(4,[(y+12*k,mid),(y,mid+height*.5),(y,mid-height*.5)],F if k<0 else B)
                beam((5,y+12*k,top),(5,y,peak-4),2,I,6)
            lozenge((4,y,mid+height*.63),10,height*.30,Q if j%2 else F)
            lozenge((4,y,mid-height*.64),9,height*.25,I)
            lozenge((5,y,mid),7,11,G)
            lozenge((7,y,mid),4,8,Q)
            disc((4,y,top+9),6,4,G,7);disc((7,y,top+9),3.5,4,D,7)
            beam((0,y,peak),(0,y,peak+17),2,G,5,.15)
            ball((0,y,peak),3.4,I,7,3)
            for h in (z0,top):disc((0,p*s,h),5,14,C,7)
            beam((0,p*s,z0-22),(0,p*s,z0),1.1,G,5)
            lozenge((1,p*s,z0-27),4.6,8,F)
        end()
def brace(name,radius):
    begin(name)
    # All moving bars use a 72 cm socket-to-socket span.
    for x,r,d,m in [(7,1.,28,M),(22,1.08,7,C),(33,.74,17,G),(51,.61,30,I),(64,.92,11,A)]:
        disc((x,0,0),radius*r,d,m,8)
    for s in (-1,1):
        h=radius*.74*s
        beam((0,h,0),(37,h,0),2.3,L,6)
        beam((39,h,0),(70,h,0),1.6,G,6)
        cube((18,h,0),(23,3.4,radius*.72),D)
        cube((18,h+1.6*s,0),(18,1.95,radius*.26),Q)
    for x in (0,72):ball((x,0,0),radius,M,8,3)
    end()
def legs():
    for name,r in [('thigh',13),('shank',11),('piston',5),('caliper',8.5),('stay',3.4)]:brace(name,r)
    begin('shoe')
    for h,lo,hi,d,m in [(3,25,22,6,D),(7,22,20,4,G),(13,17,15,8,A),(19,15,12,5,L),(23,12,10,4,I)]:
        pipe((0,0,h),lo,d,m,9,hi)
    for i,t in enumerate(spokes(4)):
        beam(polar(15,t,18),polar(23,t,8),5,M,7)
        beam(polar(23,t,9),polar(31,t,2),5,C,7,3)
        arc((0,0,6),22,t+.32,t+1.1,3.5,4,Q,4)
    end()
    begin('crown')
    glass(0,[(-12,0),(12,0),(11,52),(0,89),(-11,53)],M,8)
    lozenge((5,0,41),9,36,G)
    lozenge((7,0,43),5,27,F)
    lozenge((9,0,42),3,18,Q)
    for y in (-1,1):beam((0,11*y,10),(0,22*y,56),2.5,G,5,.47)
    disc((1,0,1),12,10,C,9);disc((7,0,1),7,4,I,9)
    end()
def plates():
    for i,name in enumerate(marks):
        begin(name)
        for j,t in enumerate(spokes(12)):
            arc((0,0,1.4),94,t+.013,t+.48,14,2.2,D,5)
            arc((0,0,3.2),94,t+.041,t+.45,6,2.4,Q,5)
            if i:
                beam(polar(55,t,3),polar(86,t,3),3,I,5)
                beam(polar(56,t,5),polar(74,t,4),2,Q,5)
            elif j%3==0:
                for s in (-1,1):beam(polar(83,t+.18*s,3),polar(68,t,3),3,Q,6)
            else:arc((0,0,1.8),78,t,t+.38,5,3,G,4)
        end()

def motion():
    from mathutils import Vector,Euler
    bpy=z.bpy
    root=bpy.data.objects.new('Optical surveyor',None);z.scene.collection.objects.link(root)
    # Bright turquoise in the edit scene. Runtime uses the colored swatch to
    # drive a single lamp material independently on each part.
    for key in set(layout):
        ob=bpy.data.objects['marshal_'+key]
        for j,material in enumerate(ob.data.materials):
            if material!=z.mat['ff355c']:continue
            tint=(3.25,1.72,.12) if key=='lens' else (.22,1.33,1.56)
            lamp=material.copy();lamp.name='Glass '+key
            rgb=tuple(v/max(tint) for v in tint)+(1.,)
            lamp.diffuse_color=rgb
            shader=lamp.node_tree.nodes.get('Principled BSDF')
            shader.inputs['Base Color'].default_value=rgb
            shader.inputs['Emission Color'].default_value=tint+(1.,)
            shader.inputs['Emission Strength'].default_value=.58
            ob.data.materials[j]=lamp
    used=set();parts=[]
    for key in layout:
        ob=bpy.data.objects['marshal_'+key]
        if key in used:
            ob=ob.copy();ob.animation_data_clear();z.scene.collection.objects.link(ob)
        used.add(key);ob.parent=root;parts.append(ob)
    for key in marks:
        ob=bpy.data.objects['marshal_'+key];ob.hide_render=True;ob.hide_set(True)
    def place(i,t,r=(0,0,0),scale=1):
        ob=parts[i];ob.location=t;ob.rotation_euler=r;ob.scale=(scale,1,1)
    def span(i,a,b):
        v=b-a
        place(i,a,v.to_track_quat('X','Z').to_euler(),v.length/72)
    for f in range(1,182,2):
        t=(f-1)/180.*2*pi
        wind=(.5-.5*cos(t))**2
        broken=exp(-((f-136)/17.)**2)*min(1.,16.*wind)
        wing=.41+.42*wind-.63*broken
        core=Vector((3*sin(3*t),0,162+5*sin(4*t)+17*wind-24*broken))
        place(0,core,(.022*cos(2*t),.034*sin(3*t),0))
        place(1,core+Vector((-12,0,59+12*wind)),(0,0,.17*sin(2*t)))
        place(10,core+Vector((55+6*wind,0,8)),(.32*sin(2*t),0,0))
        place(11,core+Vector((18,0,-40)),(.25*sin(4*t),0,0))
        for j,s in enumerate((-1,1)):
            hinge=core+Vector((-15,s*43,26))
            turn=(s*(-.28+.47*wind-.35*broken),0,s*wing)
            basis=Euler(turn).to_matrix()
            tip=hinge+basis@Vector((0,s*92,0))
            place(4+j,hinge,turn)
            turn2=(turn[0]-.22*s,0,turn[2]+s*(.48-.29*wind))
            place(6+j,tip,turn2)
            eye=core+Vector((64+7*wind,s*(85+35*wind+8*sin(4*t)),-14+23*wind+9*s*cos(4*t)))
            place(2+j,eye,(s*2*t,0,0))
            span(8+j,hinge,eye)
            for u in range(2):
                base=core+Vector((-5,s*18,69+17*u))
                end=hinge+basis@Vector((0,s*(51+30*u),26+52*u))
                span(32+2*j+u,base,end)
        for j in range(4):
            side=2*(j%2)-1;forward=1-2*(j//2)
            phase=3*t+(pi if side*forward>0 else 0)
            rootp=core+Vector((forward*38,side*42,-28))
            knee=Vector((forward*89+12*sin(phase),side*(76+8*wind),126+8*sin(phase)-14*broken))
            heel=Vector((forward*76+24*sin(phase),side*79,18*max(0.,cos(phase))))
            span(12+3*j,rootp,knee);span(13+3*j,knee,heel+Vector((0,0,23)))
            place(14+3*j,heel,(0,0,.25*side*forward))
            span(24+j,knee+Vector((-11*forward,side*7,0)),heel+Vector((-2*forward,11*side,22)))
            a=j*pi*.5+pi*.25
            stem=core+Vector(polar(44,a,38+9*wind))
            place(28+j,stem,(0,.26+.15*wind,a))
        for ob in parts:
            for k in ['location','rotation_euler','scale']:ob.keyframe_insert(data_path=k,frame=f)
    s=z.scene;s.frame_start=1;s.frame_end=180;s.render.fps=30
    s.frame_set(73)
    path=str(z.root/'Art'/'GlassMarshal.blend')
    bpy.ops.wm.save_as_mainfile(filepath=path)
def main():
    house();optic();legs();plates()
    print('Marshal assets',z.totals)
    tris=sum(z.totals['marshal_'+p] for p in layout)
    print('Marshal',len(layout),'articulated components',tris,'triangles')
    if z.bpy:motion()
if __name__=='__main__':main()
