"""Prizewind. Three miniature working brass instruments. World units are cm, +X out."""
import bpy,sys
from math import cos,sin,pi,tau
from mathutils import Vector
from pathlib import Path
home=Path(__file__).resolve().parent
keys=('bellows','shuttle','turnkey')
palettes=('bb4432 feaa36','0c868c 65edd4','6c40b5 d1adff')
dark,iron,patina,brass,edge,ink,glint,light=range(8)
def paint(h,i):
    color=bytes.fromhex(h);c=tuple((v/255)**2.2 for v in color)+(1.,)
    m=bpy.data.materials.new('Mechanism '+h);m.diffuse_color=c;m['rgb']=tuple(color)
    node=m.node_tree.nodes['Principled BSDF']
    node.inputs['Base Color'].default_value=c
    node.inputs['Metallic'].default_value=.68 if i in (1,2,3,4) else .21
    node.inputs['Roughness'].default_value=.28
    if i==light:
        node.inputs['Emission Color'].default_value=tuple((v/255)**2.2 for v in bytes.fromhex(palettes[k].split()[1]))+(1.,)
        node.inputs['Emission Strength'].default_value=2.6
    return m
def build(label,pts,faces,mats):
    v=[Vector(p)for p in pts];vol=0.
    for f in faces:
        a=v[f[0]]
        for i in range(1,len(f)-1):vol+=a.dot(v[f[i]].cross(v[f[i+1]]))
    assert abs(vol)>1e-3
    if vol<0:faces=[t[::-1]for t in faces]
    mesh=bpy.data.meshes.new(label);mesh.from_pydata(v,[],faces)
    for a in swatches:mesh.materials.append(a)
    for a,b in zip(mesh.polygons,mats):a.material_index=b
    obj=bpy.data.objects.new(label,mesh);col.objects.link(obj);obj.parent=pivot
def layers(label,steps,side,cap=None,ring=False):
    n=len(steps[0]);m=len(steps)
    faces=[];mats=[]
    for i in range(m if ring else m-1):
        a=i*n;b=((i+1)%m)*n
        for j in range(n):
            t=(j+1)%n;faces.append((a+j,a+t,b+t,b+j))
            mats.append(side[i]if isinstance(side,list)else side)
    if not ring:
        faces+=[tuple(reversed(range(n))),tuple(range((m-1)*n,m*n))]
        mats.extend([side[0]if isinstance(side,list)else side,cap])
    build(label,[p for step in steps for p in step],faces,mats)
def plate(label,points,x0,x1,face,side=iron,shrink=.96):
    y=sum(p[0]for p in points)/len(points);z=sum(p[1]for p in points)/len(points)
    layers(label,[[(x,y+(a-y)*s,z+(b-z)*s)for a,b in points] for x,s in ((x0,1),(x1,shrink))],side,face)
def rail(label,y,z,w,h,x0,x1,face,side=iron,b=0):
    a=w/2;c=h/2
    pts=[(-a+b,-c),(a-b,-c),(a,-c+b),(a,c-b),(a-b,c),(-a+b,c),(-a,c-b),(-a,-c+b)]if b else [(-a,-c),(a,-c),(a,c),(-a,c)]
    plate(label,[(y+p,z+q)for p,q in pts],x0,x1,face,side)
def peg(label,y,z,x0,x1,r,face,side=patina,n=8):
    plate(label,[(y+r*cos(tau*i/n),z+r*sin(tau*i/n))for i in range(n)],x0,x1,face,side,.83)
def wire(label,a,b,r,mat,n=6):
    a=Vector(a);b=Vector(b);t=(b-a).normalized();u=t.orthogonal().normalized();v=t.cross(u)
    layers(label,[[p+(u*cos(i*tau/n)+v*sin(i*tau/n))*r for i in range(n)]for p in (a,b)],mat,mat)
def band(label,r,w,x,d,mat,n=24):
    layers(label,[[(a,b*cos(tau*i/n),b*sin(tau*i/n))for a,b in ((x-d,r-w),(x-d,r),(x,r),(x,r-w))]for i in range(n)],mat,None,True)
def bellows(active):
    if active:
        rail('Press',0,25,58,9,5.2,9,brass,patina,3)
        rail('Vitreous stripe',0,25,42,4,9,9.65,light)
        for s in (-1,1):
            rail('Piston',s*24,15,4,25,5.25,8,edge,brass)
            peg('Cam',s*24,25,9,11,3.1,iron,edge)
        rail('Palm',0,33,31,8,4.1,8,ink,patina,3)
        rail('Palm ridge',0,38,25,3,4.8,8,edge)
        for sign in (-1,1):
            plate('Ornamental pin',[(sign*y,z)for y,z in [(0,32),(13,33),(8,36)]],8.1,8.56,brass)
        return
    rail('Bellows chest',0,-4,45,47,-10,1.7,dark,iron,7)
    for s in (-1,1):
        rail('Guide',s*26,-2,9,62,-7,2.6,ink,brass,3)
        rail('Track',s*24,0,5,55,2.61,2.95,iron)
        plate('Wing',[(s*y,z)for y,z in [(24,-23),(39,-6),(39,17),(29,8)]],-4,3.3,brass,patina)
        rail('Grille',s*34,1,3.7,13,3.4,4.3,ink)
        for z in (-21,19):peg('Flange',s*28,z,3,5,3,edge,iron,6)
    for i in range(6):
        z=-16+i*6.45
        rail('Fold',0,z,38,5,-.1,2.45,ink if i%2 else patina,iron,2)
        rail('Tip',0,z+1.4,35,1.45,2.45,3.,edge if i%2 else glint)
    rail('Hearth',0,-24,62,14,-8,10,brass,patina,4)
    rail('Lower enamel',0,-24,51,9,10,10.42,iron,ink,3)
    for s in (-1,1):
        peg('Hearth nut',s*22,-24,10.43,11,3.6,edge,patina,6)
        rail('Heating coil',s*13,-24,7,3,10.43,11.5,light)
        plate('Vent',[(s*y,z)for y,z in [(9,-29),(23,-29),(10,-42),(4,-42)]],-1,7,ink,brass)
    peg('Coal',0,-23,10.6,13.6,9,ink,edge,10)
    plate('Gas',[(0,-29),(6,-23),(0,-13),(-6,-23)],13.65,14.5,light,brass)
def shuttle(active):
    if active:
        plate('Shuttle',[(0,26),(15,0),(0,-26),(-15,0)],4.1,8,edge,patina)
        plate('Spindle',[(0,22),(11,0),(0,-22),(-11,0)],8.1,11.2,ink,brass)
        peg('Iris',0,0,11.2,13,7,light,edge,10)
        for s in (-1,1):
            rail('Slide bush',0,s*15,11,6,4,7.7,brass,iron,2)
            rail('Blue index',0,s*13,2.5,6,11.24,11.85,glint)
        return
    for s in (-1,1):
        rail('Port',s*34,0,10,45,-8,2,brass,patina,4)
        rail('Inlay',s*34,0,7,38,2,3,ink,iron,2)
        for h in (-1,1):
            plate('Swallow tail',[(s*y,h*z)for y,z in [(32,3),(11,14),(31,32),(46,33)]],-7,-3,ink,iron)
            plate('Braid',[(s*y,h*z)for y,z in [(27,21),(32,29),(43,31)]],-2.8,-1.8,glint,brass)
            peg('Spool',s*33,h*16,3,5.2,4,edge,patina)
        wire('Spindle guide',(1,-34,s*15),(1,34,s*15),2.4,edge)
        wire('Tension cable',(-2,-35,s*11),(-2,35,s*11),.8,glint)
        plate('Shuttle nose',[(s*y,z)for y,z in [(36,-14),(56,0),(36,14)]],-2,6,brass,patina)
        plate('Flying arrow',[(s*y,z)for y,z in [(38,-8),(50,0),(38,8)]],6,7,light,ink)
        rail('Valve',s*29,0,4,13,0,3.7,dark)
        for i in range(3):rail('Gauge',s*29,5-i*5,4.5,2,3.7,3.91,glint)
    rail('Bed',0,0,58,13,-4,-1,iron,dark,4)
    for j in range(-4,5):rail('Warp',j*5,0,2,9,-1,.1,brass if j%2 else ink,patina)
def turnkey(active):
    if active:
        rail('Bow',0,2,7,57,4.18,7.8,brass,patina,2)
        rail('Single tooth',6,-23,14,6,4,8,edge)
        rail('Ward',5,-14,11,4,4,8,glint)
        plate('Bow diamond',[(0,10),(14,23),(0,37),(-14,23)],5,9,brass,patina)
        plate('Pearl',[(0,14),(10,23),(0,33),(-10,23)],9,11,light,ink)
        peg('Hub',0,0,4.4,12,9,glint,iron,10)
        peg('Screw',0,0,12,13.4,5,dark,edge)
        rail('Slot',0,0,2,6,13.4,14,brass)
        return
    band('Balance',36,7,0,8,ink,24)
    band('Lap',34,2,1.5,1.6,edge,24)
    for j in range(3):
        a=j*tau/3
        def local(y,z):return (y*cos(a)-z*sin(a),z*cos(a)+y*sin(a))
        plate('Escapement',[local(y,z)for y,z in [(-8,34),(-5,45),(5,45),(8,34)]],-7,.8,brass,patina)
        plate('Cut jewel',[local(y,z)for y,z in [(-5,36),(0,43),(5,36)]],.9,2.,glint,iron)
        plate('Spoke',[local(y,z)for y,z in [(-4,4),(-8,31),(1,31),(4,5)]],-7,-3,iron,patina)
        for sign in [-1,1]:
            y,z=local(sign*14,29)
            peg('Pin',y,z,1.51,2.7,3.4,glint,brass,6)
    peg('Spindle',0,0,-8,4.17,11,ink,edge,12)
    for j in range(3):
        a=(j+.5)*tau/3
        peg('Emerald',-32*sin(a),32*cos(a),1.56,3.1,3.5,light,brass)
def generate():
    global k,swatches,col,pivot
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.render.fps=30;scene.frame_start=1;scene.frame_end=61
    for k,key in enumerate(keys):
        palette=('102034 26405a 875022 e7a351 fee4af '+palettes[k]+' fff0ff').split()
        swatches=[paint(h,i)for i,h in enumerate(palette)]
        for active in (False,True):
            name='cis_prizewind_'+key+('_arm' if active else '')
            col=bpy.data.collections.new(name);scene.collection.children.link(col)
            pivot=bpy.data.objects.new(name,None);col.objects.link(pivot)
            pivot.location=(0,(k-1)*136,0);pivot.empty_display_size=9
            (bellows,shuttle,turnkey)[k](active)
            if active:
                for f in (1,16,31,46,61):
                    a=(f-1)/60;p=.5+.45*sin(a*tau)
                    if k==0:pivot.location.z=-14*p
                    if k==1:pivot.location.y=-19.+38*p
                    if k==2:pivot.rotation_euler.x=-108*a*pi/180
                    pivot.keyframe_insert('location',frame=f);pivot.keyframe_insert('rotation_euler',frame=f)
    scene.frame_set(1)
def export():
    folder=home.parent/'Content/Models';folder.mkdir(exist_ok=True,parents=True)
    bpy.context.view_layer.update()
    for key in keys:
        for tail in ('','_arm'):
            name='cis_prizewind_'+key+tail
            col=bpy.data.collections[name]
            rows=[]
            for o in col.objects:
                if o.type!='MESH':continue
                xf=o.matrix_local
                o.data.calc_loop_triangles()
                for tri in o.data.loop_triangles:
                    rgb=tuple(o.data.materials[tri.material_index]['rgb'])
                    coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.')for j in reversed(tri.vertices)for v in xf@o.data.vertices[j].co)
                    rows.append('%d %d %d '%rgb+coords)
            print(name,len(rows))
            dest=folder/(name+'.tri')
            data=('\n'.join(rows)+'\n').encode()
            if '--verify' in sys.argv:
                assert dest.read_bytes()==data, name
            else:
                dest.write_bytes(data)
if __name__=='__main__':
    new='--export' not in sys.argv and '--verify' not in sys.argv
    if new:generate()
    export()
    if '--verify' in sys.argv:print('Prizewind PASS 6 instruments and articulations match master')
    if new:
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(home/'Prizewind.blend'),compress=True)
