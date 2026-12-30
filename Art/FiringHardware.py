"""Build and validate forty moving receiver-side modules for Fluxfall.

python -B Art/FiringHardware.py --export
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/FiringHardware.py -- --render

Each mount uses a keyed foot penetrating the receiver at local y=0.
The pivot and the measuring rig use centimeters and the original six
stations' paint system, so loaners and saved guns use the same assets.
"""
import sys,re
from pathlib import Path
sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
from math import sin,cos,radians,pi
from WorkshopForge import (start,library,box,tube,beam,arc,shape,wire,extrusion,
    triangles,polar,check)
from AuroraForge import panel
STATIONS=('Trigger','Sling','Buffer spring','Sensor','Throw lever')
NAMES=re.findall(r'\{"([^"]+)",\d,\w+,\d+,\w+,\d+(?:,\w+)?\}',(ROOT.parent/'Source/Flux/BenchRules.h').read_text())
assert len(NAMES)==120
DARK,PLATE,STEEL,COPPER,LED='matt','shell','band','gold','signal'
def name(s,v):return f'fit_motion_{s}_{v}'
def cup(color,x,y,z,r,h,n=12):
    tube(color,(x,y,z),r,h,1,n)
def face(color,x,y,z,w,h,d,b=.1,angle=0):
    a=radians(angle);u=(cos(a),0,sin(a));v=(-sin(a),0,cos(a))
    panel('Inlaid plate',color,(x,y,z),u,v,w,h,d,b)
def pin(x,y,z,r=.18):
    cup(DARK,x,y,z,r,.082,10)
    cup(COPPER,x,y-.056,z,r*.78,.061,6)
    face(DARK,x,y-.092,z,r*.92,r*.19,.024,.01,25)
def pivot(r=.61,marker=True):
    cup(DARK,0,-.104,0,r,.926,12)
    arc(STEEL,(0,-.58,0),r+.027,r*.79,.18,14,1)
    if marker:arc(LED,(0,-.69,0),r*.69,r*.53,.14,12,1,18,315)
    cup(DARK,0,-.69,0,r*.48,.155,8)
    pin(0,-.78,0,r*.42)
def trigger(v):
    # A different two-stage pull track, selector position, nose length
    # and folding or forked finger for every trigger assembly.
    reach,angle,sweep,tip=( (1.48,-14,.18,.31),(2.11,-4,.45,.47),(1.6,18,.31,.49),
      (1.85,5,.64,.28),(1.8,-7,.53,.36),(2.21,16,.10,.34),(1.91,12,.54,.22),(1.68,18,.16,.52) )[v-1]
    face(PLATE,.11,-.29,.02,2.97,1.19,.69,.26)
    for x in (-1.03,1.14):pin(x,-.68,0)
    pivot(.64)
    def center(t):
        return -.12+t*reach*sin(radians(angle))-sweep*sin(pi*t),-.06-t*reach
    for offset in ((-.29,.29) if v==7 else (0,)):
        rings=[]
        for t,w in ((0,.45),(.31,.30),(.64,.23),(.89,tip),(1,tip*.93)):
            x,z=center(t)
            rings.append([(x+offset+i*w,-.43+k*.18,z) for i,k in [(-1,-1),(1,-1),(1,1),(-1,1)]])
        shape('Trigger shoe',STEEL if v not in (2,5,8) else COPPER,rings)
        x,z=center(.93)
        face(LED,x+offset,-.65,z,.18+tip,reach*.14,.096,.04,angle)
    if v in (2,4,6):
        arc(PLATE,(.05,-.36,-.21),2.04,1.81,.39,10,1,283,357)
        # Tie the finger guard back to the trigger shoe, leaving an actual
        # break below the finger instead of a free-floating outer arc.
        face(PLATE,1.58,-.36,-.19,.99,.43,.42,.084,-19)
        face(STEEL,1.74,-.61,-.19,.37,.119,.11,.03,-19)
    if v in (3,5,8):
        for j in range(2+(v==5)):
            face(COPPER,-1.28+j*.32,-.69,.47,.15,.49,.09,.036,-19)
    if v==8:
        x,z=center(.84)
        face(DARK,x,-.58,z,1.61,.55,.41,.10,17)
        face(LED,x,-.82,z,1.08,.13,.09,.04,17)
def sling(v):
    # Short stitched webbing, a snap link, doubled climbing cord, a sprung
    # clip, a ratchet buckle, a braided rope, a knot plate and a twin clasp.
    pivot(.59)
    w=(.62,.58,.74,.66,.83,.56,.71,.81)[v-1]
    depth=(2.46,2.19,2.65,1.94,2.14,2.73,2.27,2.23)[v-1]
    arc(STEEL,(0,-.48,-.27),w+.14,w-.075,.34,12,1,0,180)
    for sign in (-1,1):
        a=sign*w
        m=COPPER if sign>0 and v in (2,4,8) else STEEL
        beam('Snap link',m,(a,-.48,-.23),(a,-.52,-1.02),.115,None,7)
        if m==COPPER:tube(DARK,(a,-.51,-.74),.167,.33,2,7)
    tube(COPPER,(0,-.52,-1.02),.16,2*w+.29,0,9)
    if v in (1,5,7):
        face(DARK,0,-.54,-(depth+1)/2,1.7*w,depth-.86,.26,.07)
        for sign in (-1,1):
            face(COPPER,sign*w*.64,-.688,-(depth+1)/2,.071,depth-.9,.08,.02)
        for j in range(5):
            face(STEEL,0,-.72,-1.20-j*.185,w*.86,.074,.06,.01,16)
        face(PLATE,0,-.69,-depth,2.13*w,.61,.34,.11)
        face(LED,0,-.89,-depth,1.48*w,.17,.12,.05)
        if v==5:pin(0,-.94,-depth,.18)
        if v==7:
            for sign in (-1,1):
                face(COPPER,sign*.06,-.85,-1.71,w*1.91,.21,.14,.06,45*sign)
            pin(0,-.99,-1.71,.155)
    elif v in (3,6):
        for k,mat in enumerate((PLATE,LED,COPPER)):
            path=[]
            for i in range(17):
                a=i*pi/8;t=(k*2/3+i*(.56 if v==6 else .23))*pi
                path.append((w*.72*cos(a)+.106*sin(t),-.5+.106*cos(t),
                    -(depth+1)/2+(depth-1)*.5*sin(a)))
            wire(mat,path,.092,5)
        face(STEEL,0,-.65,-1.39,w*1.97,.43,.42)
    else:
        n=2 if v==8 else 1
        for j in range(n):
            x=(j-.5*(n-1))*.86
            arc(PLATE,(x,-.56,-1.59),.71 if n==1 else .45,.44 if n==1 else .26,.42,8,1,
                36 if v==4 else 0,331 if v==4 else 360,.044)
            face(LED,x,-.81,-1.81,.21,.53,.08,.05,22 if v==4 else 0)
            pin(x,-.83,-1.52,.17)

def spring(v):
    # Closed inspection bay with an actual stack of leaf springs,
    # helices, nested dampers, wave washers or opposing conical discs.
    length=(3.93,3.62,3.45,4.27,3.88,4.02,3.72,3.56)[v-1]
    w=length/2
    face(DARK,0,-.19,0,length+.12,1.54,.81,.21)
    face(PLATE,0,-.64,0,length-.17,1.34,.18,.15)
    pair=v in (7,8)
    if v==1:
        for j in range(4):
            span=1.59-.25*j
            pts=[(span*(k-4)/4,-.81,-.44+.21*j+.42*((k-4)/4)**2) for k in range(9)]
            wire(STEEL if j%2 else COPPER,pts,.093,5)
        face(DARK,0,-.85,.05,.46,1.07,.29)
        face(LED,0,-1.023,.05,.26,.79,.09)
    else:
        for side in ((-1,1) if pair else (0,)):
            z=side*.318
            radius=.21 if pair else .375
            tube(DARK,(0,-.87,z),radius*.49,length-.61,0,8)
            if v in (3,5):
                for j in range(7):
                    x=(j-3)*(length-.97)/6
                    if v==5:
                        for sign in (-1,1):
                            beam('Belleville',STEEL if j%2 else COPPER,(x,-.94,z),(x+sign*.14,-.94,z),.48,.26,10)
                    else:
                        p=[(x+.081*sin(k*pi/2),-.95+.374*cos(k*pi/6),z+.374*sin(k*pi/6)) for k in range(13)]
                        wire(COPPER if j in (0,3,6) else STEEL,p,.10,5)
            else:
                turns=4+(v==6)*2+(v==4)
                path=[]
                for j in range(8*turns+1):
                    f=j/(8*turns)
                    a=(f+(sin(f*pi*2)*.106 if v in (6,8) else 0))*2*pi*turns
                    path.append((length*.81*(f-.5),-.9-radius*cos(a),z+radius*sin(a)))
                wire(STEEL if side==1 or v==2 else COPPER,path,.073 if pair else .109,5)
    for sign in (-1,1):
        x=sign*(w-.15)
        face(DARK,x,-.81,0,.54,1.44,.86)
        face(STEEL,x,-1.29,0,.43,1.23,.16)
        face(LED,x,-1.4,.04,.19,.57,.10)
        if v in (4,8):
            for k in (-1,1):pin(x,-1.45,k*.49,.108)
def sensor(v):
    # A rimmed compass, radar vane, masked lamp, stereo pair, prism, storm
    # iris, airborne altimeter and triangular array. The etched marks and
    # gauge lights are modeled as separate surfaces on the lens.
    face(DARK,0,-.18,0,2.65,1.86,.83,.38)
    def lens(x,z,r,style):
        cup(PLATE,x,-.78,z,r,.51,10 if style else 16)
        arc(STEEL,(x,-1.084,z),r*1.01,r*.79,.28,12,1,0,360,.074)
        cup(DARK,x,-1.17,z,r*.79,.112)
        cup(LED,x,-1.234,z,r*(.53 if style else .30),.123)
        if style:face(STEEL,x+.16*r,-1.31,z+.226*r,.43*r,.124*r,.054,.024,18)
    if v in (1,2,6,7):
        lens(0,0,1.13,0)
        for j in range(12):
            a=j*30
            r=.76 if v==6 else .94
            x,_,z=polar((0,0,0),r,a,0,1)
            face(COPPER if j%3==0 else STEEL,x,-1.308,z,.38 if j%3==0 else .21,.083,.098,.02,a+(39 if v==6 else 0))
        if v==6:
            for j in range(3):arc(LED,(0,-1.413,0),.92,.73,.091,4,1,120*j+6,120*j+81)
        elif v in (1,7):
            face(LED,0,-1.391,0,1.22,.18,.074,.058,58 if v==1 else -20)
            pin(0,-1.461,0,.18)
        else:
            extrusion(LED,[(-.14,-.12),(.81,.13),(.54,.49),(.02,.13)],-1.39,.078)
    elif v==3:
        face(PLATE,0,-.98,0,2.73,1.69,.84,.34)
        face(STEEL,0,-1.43,0,2.39,1.22,.187,.26)
        face(DARK,0,-1.56,0,2.06,.89,.132,.16)
        for k in range(-2,3):face(LED,.353*k,-1.679,0,.22,.62,.16,.05,15)
    elif v in (4,8):
        for i in (-1,1):lens(i*.678,.25 if v==8 else 0,.594,1)
        if v==8:lens(0,-.63,.481,1)
    else:
        for j,(m,w) in enumerate(((PLATE,1.34),(STEEL,1.09),(DARK,.84),(LED,.62))):
            extrusion(m,[(-w,-.68*w),(w,-.68*w),(0,.86*w)],-.77-.24*j,.275,1,.91)
        for s in (-1,1):pin(s*.88,-1.04,-.69,.113)
def lever(v):
    # The y-axis cam is the rotation center for the actual ADS motion.
    angle=(9,36,23,8,41,29,21,35)[v-1]
    a=radians(angle)
    length=(1.78,1.94,1.36,2.16,1.66,1.87,1.83,1.57)[v-1]
    x,z=cos(a)*length,sin(a)*length
    pivot(.68)
    if v in (1,5,6):arc(PLATE,(0,-.40,0),1.075,.86,.39,9,1,51,235)
    face(PLATE,.5*x,-.45,.5*z,length+.16,.58 if v!=4 else .38,.39,.09,angle)
    face(LED,.5*x,-.69,.5*z,length-.18,.17,.09,.042,angle)
    if v in (1,2,4,7):
        h=1.39 if v==2 else .91
        face(DARK,x,-.69,z,.75,h,.89,.22,angle)
        for j in (-1,0,1):
            face(COPPER if j else LED,x-.23*j*sin(a),-1.189,z+.23*j*cos(a),.53,.111,.121,.034,angle)
        if v==7:arc(STEEL,(x,-.41,z),.79,.60,.27,10,1)
    elif v in (3,6,8):
        arc(STEEL,(x,-.57,z),.69,.397,.51,8 if v==3 else 14,1,0,360,.084)
        arc(LED,(x,-.871,z),.64,.52,.135,10,1,65,306)
        if v==8:
            cup(DARK,x,-.56,z,.429,.58)
            pin(x,-.93,z,.29)
    else:
        face(STEEL,x,-.71,z,.58,1.47,.67,.14,angle-9)
        pin(x,-1.11,z,.18)
MAKERS=(trigger,sling,spring,sensor,lever)
def make():
    for s,method in enumerate(MAKERS):
        for v in range(1,9):
            start(name(s,v))
            method(v)

def validate(export=False):
    from hashlib import sha256
    from WorkshopForge import OUT
    keys=set()
    stats=[]
    for s in range(5):
        for v in range(1,9):
            key=name(s,v)
            count,paints,size=check(key,export)
            assert paints<=5 and count<=2500,(key,paints,count)
            signature=sha256((OUT/(key+'.tri')).read_bytes()).hexdigest()
            assert signature not in keys,key
            keys.add(signature)
            stats.append((count,paints,size))
    print('Forty unique sealed models. Totals',list(map(sum,zip(*stats))),'peak',list(map(max,zip(*stats))))

def render():
    import bpy
    from mathutils import Vector,Quaternion
    from TackleForge import build
    from WorkshopStudio import tint,light
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene
    scene.name='Fluxfall | Moving fittings'
    scene.render.resolution_x=2400
    scene.render.resolution_y=800
    scene.render.resolution_percentage=100
    scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=12
    scene.cycles.max_bounces=2;scene.cycles.use_denoising=True
    scene.render.threads_mode='FIXED';scene.render.threads=2
    scene.render.film_transparent=True;scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA';scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Workshop haze');scene.world.color=(.34,.40,.48)
    data=bpy.data.cameras.new('Hardware trays');data.type='ORTHO';data.ortho_scale=24.
    cam=bpy.data.objects.new('Contact sheet',data)
    scene.collection.objects.link(cam);scene.camera=cam
    cam.location=(0,-35,0)
    base=cam.location.to_track_quat('Z','Y');cam.rotation_euler=base.to_euler()
    light(scene,'Key',(-.51,-.84,.63),(1,.92,.80),12.,1.13)
    light(scene,'Horizon',(.76,-.57,-.44),(.61,.81,1),8.9,.94)
    light(scene,'Rim',(.06,.43,.63),(.73,.89,1),13.,.86)
    light(scene,'Glint',(-.41,.31,-.52),(1,.66,.32),6.7,.67)
    scene.frame_start=1;scene.frame_end=49;scene.render.fps=24
    for s,slot in enumerate(STATIONS):
        coll=bpy.data.collections.new(f'{s+1}. {slot}')
        scene.collection.children.link(coll)
        for v in range(1,9):
            key=name(s,v)
            obj=build(scene,key);obj.name=NAMES[80+s*8+v-1];tint(obj,v)
            coll.objects.link(obj);scene.collection.objects.unlink(obj)
            obj['socket']=slot;obj['module']=key;obj['variant']=v
            obj.modifiers['Edge glint'].width=.019
            eye=Vector((-.29 if s%2==0 else .31,-1,.26)).normalized()
            projection=eye.to_track_quat('Z','Y')@Quaternion((0,0,1),radians((-9,23,-6,-4,8)[s]))
            q=base@projection.inverted()
            obj.rotation_mode='QUATERNION';obj.rotation_quaternion=q
            vertices=[q@p.co for p in obj.data.vertices]
            low=Vector(tuple(min(p[d] for p in vertices) for d in range(3)))
            high=Vector(tuple(max(p[d] for p in vertices) for d in range(3)))
            center=(low+high)*.5
            scale=min(2.64/(high.x-low.x),1.4/(high.z-low.z))
            obj.scale=(scale,)*3
            obj.location=Vector(((v-4.5)*3,0,(2-s)*1.6))-scale*center
            obj['centimeters_per_unit']=1/scale
            # Timeline previews the same trigger, pivot, spring and lever
            # degrees of freedom as the in-hand assembly. Frame 1 is neutral.
            for f,kick,aim,wave in ((1,0,0,0),(9,1,.2,1),(12,.08,.55,-.32),
                   (16,.9,1,.34),(18,0,1,-.59),(26,0,1,.24),(35,0,.3,-.2),(49,0,0,0)):
                pitch=(-7*kick,8*wave,0,0,24*aim)[s]
                obj.rotation_quaternion=q@Quaternion((0,1,0),radians(-pitch))
                obj.scale=(scale*(1-.16*kick if s==2 else 1),scale,scale)
                obj.keyframe_insert(data_path='rotation_quaternion',frame=f)
                obj.keyframe_insert(data_path='scale',frame=f)
    scene.frame_set(1)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.shading.color_type='MATERIAL'
    scene.render.filepath=str(ROOT.parent/'Content/Portraits/BenchExpansion.png')
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'FiringHardware.blend'),compress=True)
    bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    make()
    validate('--export' in sys.argv)
    if '--render' in sys.argv:render()
