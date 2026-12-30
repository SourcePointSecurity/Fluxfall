"""Guardian hearts. Centimetres with front toward Z. Blender 5.3.
Blender -b --factory-startup --disable-autoexec -t 2 --python-exit-code 1 --python Art/GuardianHearts.py -- --portraits
"""
from pathlib import Path
import sys
from math import sin,cos,sqrt,pi,radians
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import add,mul,sub,unit,polar,tr,spokes,beam,pipe,cube,ball,arc,leaf,D,M,A,I,C,G,L,F,B,S,Q
import BrassIsles as rig
Titles=['Crown of glass','Ash bell','Storm needle']
Tags=['hart','crab','drake']
def start(k,name):
    z.setup(k,name)
    z.stem=f'heart_{Tags[k]}_{name}'
    z.colors=rig.colors[k].split()
    z.colors[F]=['43dfb0','fe864b','4de3ff'][k]
    z.colors[I]=['e1f9db','fef4db','edf3ff'][k]
def done():
    # RailArt reserves red 255 for the static and animated light masks.
    assert all(not c.startswith('ff') or c in ('fff0ff','ff355c') for c in z.colors)
    z.write((0,0,0))
def gem(p,w,h,s,co,yaw=0,base=.61):
    points=[]
    for height,size in [(0,base),(.45,1),(.73,.76),(1,.16)]:
        for i,j in [(1,0),(0,1),(-1,0),(0,-1)]:
            points.append(add(p,tr((i*w*size,j*h*size,s*height),yaw)))
    z.extrusion(points,4,4,co)
def ribbon(path,radii,col,rings=8):
    rows=[]
    for i,(pt,r) in enumerate(zip(path,radii)):
        a=path[max(0,i-1)];b=path[min(len(path)-1,i+1)]
        along=unit(sub(b,a))
        across=unit(z.cross((0,0,1),along));rise=z.cross(along,across)
        for t in spokes(rings):
            rows.append(add(pt,add(mul(across,r*cos(t)),mul(rise,.74*r*sin(t)))))
    z.extrusion(rows,len(path),rings,col)
def cap(p,h,r,c,n=12):
    pipe(p,r,h,c,n,.8*r)
def rim(k):
    start(k,'rim')
    n=[12,8,6][k]
    d=pi/n
    for j,(r,h,c) in enumerate([(42.9,3,M),(41.8,3.4,G),(40,3.8,D),(35.8,4,L),(32.6,4.1,M),(31.4,4.2,D)]):
        pipe((0,0,j*.51-2),r,h,c,48)
    arc((0,0,2),29,0,pi*2-.047,1,2,G,64)
    for i,t in enumerate(spokes(n)):
        for r,w,s,c,h in [(42.1,4,.12,A,3),(41.6,2,.38,I,3.7),(35.4,2,.25,G,3.0),(32,.7,.15,F,3.3)]:
            arc((0,0,h),r,t+d*s,t+d*(2-s),w,1.8,c,6)
        cap(polar(43,t,2.4),3,2.75,G,8)
        cap(polar(43,t,4.25),1.22,1.72,D,8)
        cap(polar(43,t,4.85),.86,.86,Q if i%2==0 else F,8)
        leaf(polar(40,t,1.8),t,13 if (i+k)%2==0 else 8,5.8,-1,1.65,G,False)
        for a in [-1,0,1]:
            theta=t+d*(1+.19*a)
            cube(polar(38.3,theta,3),(3.15 if not a else 1.7,.69,1.45),I if not a else A,theta)
        for r in (17,24):
            arc((0,0,2.6),r,t+.05,t+2*d-.05,.49,.72,M,5)
    done()
def halo(k):
    start(k,'halo')
    n=[6,4,5][k]
    for i,t in enumerate(spokes(n,pi/n)):
        arc((0,0,1),51,t+.04,t+2*pi/n-.17,1.21,1.8,G,18)
        arc((0,0,1.1),49,t+.21,t+2*pi/n-.11,.57,1,F,12)
        for j in range(5):
            a=t+.04+j*.043
            cube(polar(52.1,a,1),(3.51-j*.49,.68,1.28),I if j==0 else A,a)
        gem(polar(50,t-.082,1),6.8,3.35,4.5,G,t)
        gem(polar(50,t-.082,3),4.2,2.21,4.6,Q,t)
        for j in range(3):
            leaf(polar(52,t+.24+j*.075,1),t+.34+j*.114,6-j,1.8,-1,1.,I if j==0 else G,False)
        arc((0,0,0),58,t+.36,t+2*pi/n-.225,.88,.84,F,11)
    done()
def hart():
    start(0,'face')
    for sign in (-1,1):
        def q(x,y,h):return (sign*x,y,h)
        horn=[q(5,-1,5),q(12,4,7),q(24,10,8),q(27,24,10),q(20,36,11)]
        ribbon(horn,[4,4.8,3.9,2.14,.46],G)
        ribbon([q(10,4,10),q(20,10,11),q(23,16,12),q(25,24,12),q(21,33,12)],[1.6,2,1.4,.89,.28],I)
        for i,(x,y,r) in enumerate([(11,4,17),(19,10,19),(25,16,15)]):
            x2=x-(i<2)*5+(i==2)*8
            ribbon([q(x,y,9),q(x2,y+5,10),q(x2+1,y+r*.72,11),q(x2+4,y+r,14)],[2.7,2.3,1.4,.36],I)
            ribbon([q(x,y,11.35),q(x2,y+5,12.4),q(x2+1,y+r*.72,12.6)],[1.,1.16,.27],Q)
        leaf(q(7,-6,7),-.12 if sign>0 else pi+.12,17,7.6,3,3,G)
        leaf(q(9,-6,8),-.12 if sign>0 else pi+.12,14,5,4,2,F)
        gem(q(7,-11,6),6,17,6,I,-.43*sign)
        gem(q(7,-16,10),2.3,6,3,D,-.85*sign)
        gem(q(7,-16,11),1.15,4,3.4,Q,-.85*sign)
        for j in range(4):
            gem(q(15+j*2.8,-23+j*4,5),1.72,3.4,2.46,G,.49*sign)
    gem((0,-12,6),10,20,11,L)
    gem((0,-10,8),7,17,11.5,I)
    gem((0,-8,15),3.9,8.3,6,F)
    gem((0,-7,17),2.1,6.6,6,Q)
    gem((0,-26,12),4.2,3.2,3,M)
    gem((0,15,6),5.1,11.3,6,G)
    gem((0,15,10),3.7,8.4,5,Q)
    done()
def crab():
    start(1,'face')
    for sign in (-1,1):
        def q(x,y,h):return (sign*x,y,h)
        for i in range(4):
            a=-1.16+i*.34
            leg=[q(12*cos(a),-3+14*sin(a),6),q(22*cos(a),-5+19*sin(a),7),
                 q(32*cos(a),-7+21*sin(a),6),q(33*cos(a),-13+24*sin(a),4)]
            ribbon(leg,[3.8,3.12,2.12,.65],C)
            cap(leg[1],5,3.55,G,8)
            cap(add(leg[1],(0,0,3)),2,1.4,Q,8)
            ribbon([add(leg[2],(0,0,2)),add(leg[3],(0,0,.55))],[1.04,.33],I)
        arm=[q(9,-1,7),q(20,7,8),q(28,11,9),q(29,18,8),q(23,27,9),q(10,33,7)]
        ribbon(arm,[4.9,4.2,8.45,7.8,5.14,.53],C,12)
        ribbon([add(v,(0,0,3.2)) for v in arm[2:]],[5.25,5.,3.4,.48],G)
        ribbon([q(26,10,9),q(16,15,10),q(11,25,10)],[6,4.7,.48],I)
        for i in range(3):gem(q(25-i*3,17+i*4,13),2,3.1,2,Q,.81*sign)
        ball(q(9,7,10),(4.7,4.7,3),D,12)
        ball(q(9,7,12.2),2.55,Q,10)
    for j in range(4):
        gem((0,-12+j*5,6+j*.81),11+j*3,10.9,4.6,C if j%2 else G)
    gem((0,-2,11),11.5,17.4,5,D)
    gem((0,-2,13),7.6,12.3,6,F)
    gem((0,-1,15),6,10,6,Q)
    gem((0,18,6),3.2,7.36,5,I)
    done()
def drake():
    start(2,'face')
    spiral=[]
    for j in range(27):
        t=.72+j*.219
        spiral.append(polar(33-.67*j,t,6+j*.108))
    ribbon(spiral,[.44+j*.246 for j in range(27)],A,12)
    ribbon([(x,y,z0+.19*j+.18) for j,(x,y,z0) in enumerate(spiral)],[.36+.038*j for j in range(27)],G)
    for i,p in enumerate(spiral[3:-4:2]):
        a=.72+(i*2+3)*.219
        leaf(p,a-.74,6.73+i*.51,3+i*.24,3,2.45,I)
        leaf(add(p,(0,0,2.8)),a-.7,5+i*.42,1.68,1.65,1.44,F)
    arc((0,0,5),12,pi*.65,pi*1.73,2.3,4,F,19)
    gem((-1,-1,5),7.46,11.27,7,G,-.43)
    gem((-1,-1,9),5.61,10.02,6,Q,-.43)
    for j in range(2):
        x=15+j*9
        ribbon([(x,-3,9),(x+2,-17,11),(x-7,-32+j*4,12)],[3.3,2,.41],G)
        gem((x,-4,9),6.3,10,5,L,.4)
    gem((17,5,10),13,19,7,I,.46)
    gem((12,13,11),8.25,18.7,5.4,A,.63)
    gem((9,17,12),5.37,13,6,F,1.02)
    gem((13,8,15),7.65,2.37,3.5,D,.55)
    gem((13,8,17),5.82,1.21,3.5,Q,.55)
    for i in range(4):
        gem((19+3.3*i,9-i*4.8,11),2,4.7,4,I,.21)
    done()

def enamel():
    """Two-scale polish, hammer pitting, warm metal ridges and lamp enamel."""
    for token,material in z.mat.items():
        if token in ('fff0ff','ff355c'):continue
        tree=material.node_tree
        n=tree.nodes;wire=tree.links.new
        p=n.get("Principled BSDF")
        for name,value in [('Metallic',.58),('Coat Weight',.31),('Coat Roughness',.15),('Anisotropic IOR Level',.58)]:
            if name in p.inputs:p.inputs[name].default_value=value
        tex=n.new('ShaderNodeTexCoord');tex.location=(-900,45)
        grain=n.new('ShaderNodeTexNoise');grain.location=(-550,175)
        wire(tex.outputs['Object'],grain.inputs['Vector'])
        grain.inputs['Scale'].default_value=1.7;grain.inputs['Detail'].default_value=3
        ink=n.new('ShaderNodeValToRGB');ink.location=(-250,210)
        rgb=material.diffuse_color[:3]
        ink.color_ramp.elements[0].color=tuple(max(.004,x*.35) for x in rgb)+(1.,)
        ink.color_ramp.elements[1].color=tuple(min(1.,x*1.45+.013) for x in rgb)+(1.,)
        wire(grain.outputs['Fac'],ink.inputs[0]);wire(ink.outputs[0],p.inputs['Base Color'])
        scale=n.new('ShaderNodeVectorMath');scale.operation='MULTIPLY';scale.location=(-700,-100)
        wire(tex.outputs['Object'],scale.inputs[0]);scale.inputs[1].default_value=(.73,5.3,.35)
        r=n.new('ShaderNodeTexNoise');r.location=(-450,-180)
        r.inputs['Detail'].default_value=2.2;r.inputs['Scale'].default_value=1.31
        wire(scale.outputs[0],r.inputs['Vector'])
        bump=n.new('ShaderNodeBump');bump.location=(-130,-105)
        bump.inputs['Strength'].default_value=.19;bump.inputs['Distance'].default_value=.047
        wire(r.outputs[0],bump.inputs['Height']);wire(bump.outputs[0],p.inputs['Normal'])
        mapping=n.new('ShaderNodeMapRange');mapping.location=(24,-270)
        mapping.inputs['To Min'].default_value=.17;mapping.inputs['To Max'].default_value=.49
        wire(grain.outputs['Fac'],mapping.inputs[0]);wire(mapping.outputs[0],p.inputs['Roughness'])
    for i,id_ in enumerate(Tags):
        glow=z.mat['ff355c'].copy()
        glow.name=Titles[i]+" inlay"
        color=[(.081,1.,.58,1.),(1.,.29,.038,1.),(.066,.838,1.,1.)][i]
        mat=glow.node_tree.nodes.get('Principled BSDF')
        glow.diffuse_color=color
        for attr in ('Base Color','Emission Color'):mat.inputs[attr].default_value=color
        mat.inputs['Emission Strength'].default_value=2.35
        for name in ['rim','face','halo']:
            data=z.bpy.data.objects[f'heart_{id_}_{name}'].data
            for j,m in enumerate(data.materials):
                if m==z.mat['ff355c']:data.materials[j]=glow
def init():
    import bpy
    from mathutils import Vector
    scene=z.scene;scene.render.threads=2
    scene.frame_start=1;scene.frame_end=180;scene.render.fps=30
    for t,name in [(1,'Dormant'),(39,'Call'),(70,'Release'),(100,'Return'),(125,'Seat')]:
        scene.timeline_markers.new(name,frame=t)
    for i,id_ in enumerate(Tags):
        owner=bpy.data.objects.new(Titles[i],None);scene.collection.objects.link(owner)
        owner.location=((i-1)*136,0,0)
        owner.empty_display_size=5
        for name in ['rim','face','halo']:
            ob=bpy.data.objects[f'heart_{id_}_{name}']
            ob.parent=owner
            for t in range(1,182,3):
                phase=2*pi*(t-1)/180.
                x=min(1,max(0,(t-37)/65))
                ease=.5-.5*cos(pi*x)
                pulse=sin(pi*x)
                swing=sin(phase)
                if name=='face':ob.location.z=pulse*24;ob.rotation_euler=(0,0,swing*.085)
                if name=='rim':ob.rotation_euler=(0,0,-ease*2*pi)
                if name=='halo':
                    ob.rotation_euler=(swing*.081,pulse*.41,phase+ease*2*pi)
                    ob.location.z=9*pulse
                    ob.scale=(1+.185*pulse,1+.185*pulse,1.)
                for path in ('location','rotation_euler','scale'):ob.keyframe_insert(data_path=path,frame=t)
    enamel()
    rig.studio()
    cam=scene.camera
    cam.location=(9,-109,590)
    cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=447
    bpy.data.objects['Enamel backdrop'].scale=(940,940,1)
    scene.render.resolution_x=1600;scene.render.resolution_y=676
    scene.frame_set(22)
    path=z.root/'Art/GuardianHearts.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(path))
    bpy.ops.wm.open_mainfile(filepath=str(path))
    scene=bpy.context.scene;cam=scene.camera
    for name in Titles:
        rigObj=bpy.data.objects[name]
        assert len(rigObj.children)==3
        assert all(child.animation_data.action for child in rigObj.children)
        for t in [1,16,34,62,70,96,111,130,150,180]:
            scene.frame_set(t)
            for child in rigObj.children:
                assert child.matrix_world.determinant()>.9
                if child.name.endswith('_face'):
                    assert abs(child.location.z-(24 if t==70 else 0))<.14 if t in (1,70,180) else child.location.z>=-.01
    scene.frame_set(1)
    print('PASS 9 rings and reliefs, 3 guardians, 90 pose and transform checks,',sum(z.totals.values()),'triangles',flush=True)
    if '--portraits' not in sys.argv:return
    scene.render.filepath=str(z.root/'Previews/GuardianHearts.png')
    bpy.ops.render.render(write_still=True)
    for i,id_ in enumerate(Tags):
        for j,title in enumerate(Titles):
            for child in bpy.data.objects[title].children:child.hide_render=i!=j
        scene.render.resolution_x=scene.render.resolution_y=896
        cam.location=((i-1)*136+15,-87,518)
        cam.rotation_euler=(Vector(((i-1)*136,0,0))-cam.location).to_track_quat('-Z','Y').to_euler()
        cam.data.ortho_scale=130
        bpy.data.objects['Enamel backdrop'].scale=(341,341,1)
        scene.render.filepath=str(z.root/'Content/Portraits'/f'GuardianHeart{i}.png')
        bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    for k,create in enumerate((hart,crab,drake)):
        rim(k);halo(k);create()
    assert len(z.totals)==9
    if z.bpy:init()
