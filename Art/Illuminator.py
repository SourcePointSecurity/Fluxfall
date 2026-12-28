"""Illuminator / water-clock beacons. Fluxfall original, local cm, X outward.
Build by running this file as a background Blender script. The master contains
three animated demonstrations and an isolated, hidden distant proxy.
Reopen the master and pass -- --export to re-export edited part collections.
"""
from pathlib import Path
from math import pi, tau, sin, cos, radians
import sys
import bpy
from mathutils import Vector

art=Path(__file__).resolve().parent
home=art.parent
prefix='cis_illuminator_'
works=('foot','guide','bridge','lens_console','reed','swallow','corona','idle_lo')
ink,steel,enamel,bronze,gold,bone,filament,arc,blue,red=range(10)
palette=('102238','41627a','138779','b76739','fec875','f8f1dc','fff0ff','ff355c','2753ac','ce5139')
scene=None
local_sign=1
def paint(i,h):
    c=tuple(bytes.fromhex(h))
    real=c if i not in (filament,arc) else ((74,232,223) if i==filament else (83,255,249))
    color=tuple(((v/255+.055)/1.055)**2.4 for v in real)+(1.,)
    m=bpy.data.materials.new(('Night seal','Cold steel','Lagoon','Rose bronze','Honey brass','Shell',
                            'Running light','Relay signal','Cobalt','Cinnabar')[i])
    m.diffuse_color=color;m['rgb']=c
    n=m.node_tree.nodes['Principled BSDF']
    n.inputs['Base Color'].default_value=color
    n.inputs['Metallic'].default_value=(.35,.72,.28,.74,.71,.25,0.,0.,.23,.21)[i]
    n.inputs['Roughness'].default_value=(.43,.34,.24,.38,.26,.29,.25,.25,.24,.26)[i]
    if i in (filament,arc):
        n.inputs['Emission Color'].default_value=color
        n.inputs['Emission Strength'].default_value=1.7 if i==filament else 2.8
    return m
def build(label,verts,faces,mats):
    v=[Vector((p[0]*local_sign,p[1],p[2]))for p in verts]
    vol=0.
    for f in faces:
        a=v[f[0]]
        for i in range(1,len(f)-1):vol+=a.dot(v[f[i]].cross(v[f[i+1]]))
    assert abs(vol)>1e-3,label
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
        faces+=[tuple(reversed(range(n))),tuple(range((m-1)*n,m*n))];mats.extend([mats[0],cap])
    build(label,[p for step in steps for p in step],faces,mats)
def loop(w,h,b):
    a=w/2;c=h/2
    return [(-a+b,-c),(a-b,-c),(a,-c+b),(a,c-b),(a-b,c),(-a+b,c),(-a,c-b),(-a,-c+b)] if b else [(-a,-c),(a,-c),(a,c),(-a,c)]
def shell(label,trim,crown):
    layers(label,[[(x,y,z)for x,y in loop(w,d,b)]for z,w,d,b,col in trim],[v[-1]for v in trim[1:]],crown)
def plate(label,points,x0,x1,face,side=ink,shrink=.96):
    y=sum(p[0]for p in points)/len(points);z=sum(p[1]for p in points)/len(points)
    layers(label,[[(x,y+(a-y)*s,z+(b-z)*s)for a,b in points] for x,s in ((x0,1),(x1,shrink))],side,face)
def rail(label,y,z,w,h,x0,x1,face,side=ink,b=0):
    plate(label,[(y+p,z+q)for p,q in loop(w,h,b)],x0,x1,face,side)
def pin(label,y,z,x0,x1,r,face,side=steel,n=8):
    plate(label,[(y+r*cos(tau*i/n),z+r*sin(tau*i/n))for i in range(n)],x0,x1,face,side,.85)
def wire(label,a,b,r,mat,n=6):
    a=Vector(a);b=Vector(b);t=(b-a).normalized();u=t.orthogonal().normalized();v=t.cross(u)
    layers(label,[[p+(u*cos(i*tau/n)+v*sin(i*tau/n))*r for i in range(n)]for p in (a,b)],mat,mat)
def both():
    global local_sign
    for s in (1,-1):
        local_sign=s
        yield s
    local_sign=1
def jewel(label,z,x0,x1,r,face,side):
    plate(label,[(0,z-r*1.19),(r,z),(0,z+r*1.19),(-r,z)],x0,x1,face,side,.92)
def foot():
    shell('Bollard sole',[(.15,19,42,5,None),(1.6,21,44,5,steel),(5.1,21,44,5,ink),(6.2,18,39,5,bronze)],gold)
    shell('Press housing',[(5.9,17,38,4,None),(12,17,36,4,steel),(17,14,26,3,enamel),(18,14,25,3,gold)],ink)
    shell('Gland',[(17.7,13.1,24.7,3,None),(19.4,13.1,24.7,3,ink),(20.2,11.8,23,3,steel)],bronze)
    for s in (-1,1):
        for x in (-4.7,4.7):
            wire('Anchor nut',(x,16.9*s,6.15),(x,16.9*s,7.8),1.25,gold)
        wire('Return pipe',(0,15*s,6.2),(0,15*s,15.3),2.25,bronze,8)
        wire('Spill cap',(0,15*s,15),(0,15*s,16.3),2.75,ink,8)
        wire('Service button',(0,15*s,16.1),(0,15*s,16.55),1.75,filament,8)
    for _ in both():
        rail('Heel strip',0,4.08,28,.98,10.31,10.73,filament)
        rail('Service plate',0,11.6,22,9.8,7.1,8.8,enamel,bronze,2.)
        rail('Grille bed',0,11.68,18,6.8,8.7,9.03,ink,steel,1.)
        for s in (-1,1):
            plate('Shoulder guard',[(s*y,z)for y,z in [(11.7,7),(16.2,7),(15,12.4),(11.7,15.6)]],6.5,8.65,bone,steel)
            pin('Fastener',s*13.3,9.7,8.58,9.19,.93,steel,gold,6)
            for j in range(3):
                y=s*(4.5+j*1.7)
                plate('Louvre',[(y-.63,9.1),(y+.25,9.1),(y+.63,14.1),(y-.25,14.1)],8.96,9.52,bronze,steel)
        jewel('Setting',11.7,8.95,9.69,3.74,gold,bronze)
        jewel('Latch',11.7,9.55,9.97,2.44,ink,steel)
        jewel('Pilot',11.7,9.85,10.3,1.58,filament,steel)
def guide():
    shell('Telescoping trunk',[(0,6,8,1,None),(13.2,6,8,1,steel)],ink)
    for s in (-1,1):
        wire('Copper guide',(0,s*7.8,0),(0,s*7.8,13.2),1.4,gold,8)
        wire('Guide return',(-2.8,s*5.,0),(-2.8,s*5.,13.2),.67,bronze,5)
    for _ in both():
        rail('Dark stripe',0,6.6,4.7,13.2,2.95,3.15,ink)
        rail('Sight glass',0,6.6,2.4,13.2,3.05,3.26,filament)
def bridge():
    shell('Running collar',[(-8,10.7,21,3,None),(-6.5,11.4,21.7,3,gold),(-1.,11.4,21.7,3,ink),(.4,12,24,3,bronze)],steel)
    shell('Crosshead',[(-.2,13,29,3,None),(1.2,14,32,3,steel),(4.5,14,32,3,enamel),(5.28,13,29,3,gold)],ink)
    # Rhombus keeps the existing waymark language from both approach directions.
    plate('Crystal housing',[(0,1.7),(11.7,15.4),(11.7,18.6),(0,32.3),(-11.7,18.6),(-11.7,15.4)],-5.95,5.95,steel,steel,1)
    for s in (-1,1):
        pin('Pivot axis',s*15,4.6,-6.32,6.32,2,steel,bronze)
        wire('Gimbal rail',(0,s*3.1,28.4),(0,s*11.27,19.2),1.,gold,6)
        wire('Quartz side index',(0,s*11.55,15),(0,s*11.55,19),.85,filament)
    for _ in both():
        rail('Stepped pressure seal',0,-4,13,2.8,5.58,6.12,bronze,steel)
        rail('Sleeve slit',0,-4,11.42,.88,6.05,6.21,ink)
        rail('Bell stop',0,2.15,17.5,2.1,6.94,7.26,gold)
        rail('Timing card',0,2.15,14.4,1.76,7.16,7.39,ink,bronze)
        for j in range(4):
            y=(j-1.5)*3.22
            plate('Quarter',[(y-1.42,1.49),(y+.81,1.49),(y+1.42,2.81),(y-.81,2.81)],7.35,7.59,bone,steel)
        for s in (-1,1):
            pin('Winding key',s*8.24,-4,5.56,6.45,1.12,gold,bronze,6)
            rail('Keyway',s*8.24,-4,.33,1.09,6.4,6.56,ink)
            rail('Hinge tab',s*13.3,4.6,9,6.5,5.6,6.55,steel,ink,2)
            pin('Bearings',s*15,4.6,6.53,7.27,3.4,gold,ink,10)
            pin('Socket',s*15,4.6,7.22,7.91,2.4,enamel,bronze,8)
            pin('Pintle',s*15,4.6,7.82,8.34,1.14,bone,steel,6)
            rail('Notch',s*15,4.6,.53,1.5,8.3,8.42,ink)
        jewel('Bezel',17,5.88,6.93,12.4,gold,bronze)
        jewel('Baffle',17,6.88,7.26,10.99,ink,enamel)
        jewel('Reflector',17,7.19,7.39,9.14,bone,steel)
        jewel('Shade',17,7.35,7.68,8.22,ink,bronze)
        jewel('Quartz seat',17,7.57,7.86,4.52,gold,ink)
        jewel('Shutter',17,7.78,8.11,3.42,ink,steel)
        for s in (-1,1):
            pin('Index screw',s*10.62,17,6.7,7.42,.63,ink,steel,6)
def lens():
    for _ in both():
        jewel('Suspended pearl',17,8.03,9.14,2.71,arc,arc)
        for s in (-1,1):
            for h in (-1,1):
                plate('Split beacon',[(s*y,17+h*z)for y,z in [(0.58,8.74),(7.3,.45),(5.17,.45),(.58,6.12)]],7.57,7.91,arc,arc)
def vane(style):
    # One moving leaf reused on opposite hinges by yaw, preserving winding.
    color=(enamel,blue,red)[style]
    rim=(bronze,bone,gold)[style]
    plate('Flipper', [(-1.95,-1.45),(1.95,-1.45),(4.95,13.8),(1.45,17.4),(-1.74,14)],-4.,4.,steel,ink,1.)
    if style==0:
        shape=[(-1.88,8.3),(4.65,11.2),(5.6,21.5),(.0,30.),(-1.88,22.7)]
        inset=[(-1.05,11.4),(3.95,13.1),(4.24,21.1),(.24,27.1),(-1.05,22.2)]
        shard=[(-.48,21.1),(3.5,19.2),(3.52,21.12),(.42,25.64)]
    elif style==1:
        shape=[(-1.85,4),(7.6,9.6),(7.2,22.4),(4.1,20.),(-1.85,33.1)]
        inset=[(-1.08,7.1),(6.56,10.9),(6.17,20.4),(3.55,18.67),(-1.08,29.54)]
        shard=[(-.18,16.25),(4.94,12.6),(4.94,16.52),(-.18,24.5)]
    else:
        shape=[(-1.95,6.1),(6.45,7.1),(10.5,15.2),(5.6,14.3),(9.3,24.4),(4.65,22.16),(0.,34.4),(-1.95,29.)]
        inset=[(-1.04,8.24),(5.25,8.79),(7.9,13.4),(4.4,12.5),(7.21,21.84),(3.85,20.4),(.01,30.03),(-1.04,26.5)]
        shard=[(-.3,15.7),(2.9,18.1),(.33,26.5)]
    # Dark gasket and a raised, double-sided trim keep the ivory tabs legible on snow.
    plate('Dark boot',shape,-4.14,4.14,ink,ink,1.)
    cy=sum(q[0]for q in shape)/len(shape);cz=sum(q[1]for q in shape)/len(shape)
    lip=[(cy+(u-cy)*.89,cz+(v-cz)*.941) for u,v in shape]
    for _ in both():
        plate('Vitreous sail',lip,4.09,4.46,rim,steel,.987)
        plate('Inlaid enamel',inset,4.39,4.85,color,ink)
        plate('Beacon tip',shard,4.82,5.02,filament,steel)
        plate('Arm shoe',[(-1.6,1.52),(1.77,1.52),(4.04,10.6),(-1.6,7.65)],3.91,4.69,color,bronze)
        for k in range(style+1):
            y=1.12+.28*k;z=6.87+2.16*k
            plate('Register',[(y-1.5,z-1.33),(y+1.72,z+.1),(y+1.72,z+1.23),(y-1.5,z-.18)],4.65,5.2,gold,ink)
        if style==2:
            jewel('Diadem seal',13.5,4.75,5.25,.97,bone,bronze)
            plate('Quill',[(3.68,14.22),(6.18,20.04),(3.68,18.74)],4.79,5.09,gold,bronze)
        wire('Copper spine',(2.93,-1.87,7.16),(2.93,-1.87,22.32),.54,bronze)
def idle():
    shell('Distant foot',[(.19,20,42,3,None),(9.,20,42,3,ink),(18.75,12,24,2,enamel)],bronze)
    rail('Shaft',0,24,16,12,-4,4,bronze,steel)
    rail('Bar',0,33,34,6,-6,6,enamel,bronze)
    jewel('Backing',48,-5.1,5.1,12,ink,ink)
    for s in (-1,1):
        plate('Sail',[(s*y,z)for y,z in [(13,33),(18,33),(24,55),(18,65),(14,53)]],-4.3,4.3,steel,bronze,1.)
    for _ in both():
        jewel('Trim',48,5.04,6.7,10.63,gold,bronze)
        jewel('Lamp',48,6.65,7.3,8.24,filament,ink)
        jewel('Pupil',48,7.25,7.74,4.51,ink,ink)
        jewel('Central glint',48,7.69,8.1,2.3,filament,filament)
        for s in (-1,1):
            plate('Light',[(s*y,z)for y,z in [(16.6,52),(22,52),(18.2,62)]],4.2,4.68,filament,filament)
        rail('Base light',0,5.8,29,2,9.93,10.39,filament)
def initialize():
    global scene,swatches
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.render.fps=30;scene.frame_start=1;scene.frame_end=91
    scene.render.film_transparent=True
    swatches=[paint(i,h) for i,h in enumerate(palette)]
def generate():
    global col,pivot
    initialize()
    for i,name in enumerate(works):
        col=bpy.data.collections.new(prefix+name);scene.collection.children.link(col)
        pivot=bpy.data.objects.new(prefix+name,None);col.objects.link(pivot)
        pivot.empty_display_size=2.
        if 4<=i<=6:vane(i-4)
        else:{0:foot,1:guide,2:bridge,3:lens,7:idle}[i]()
        col.hide_render=True;col.hide_viewport=True
    for k in range(3):
        assembly=bpy.data.collections.new('Display '+works[4+k])
        scene.collection.children.link(assembly)
        for i,key in enumerate([*works[:4],works[4+k],works[4+k]]):
            node=bpy.data.objects.new(('Shoe','Piston','Carriage','Prism','Right','Left')[i]+' '+key,None)
            assembly.objects.link(node)
            node.empty_display_size=1.3
            if i==3:
                relay=swatches[arc].copy();relay.name='Charge '+str(k+1)
                nodeLamp=relay.node_tree.nodes['Principled BSDF']
                nodeLamp.inputs['Emission Strength'].default_value=1.05
                nodeLamp.inputs['Base Color'].default_value=(.015,.026,.052,1.)
            for src in bpy.data.collections[prefix+key].objects:
                if src.type=='MESH':
                    item=src.copy();assembly.objects.link(item);item.parent=node
                    if i==3:
                        item.material_slots[arc].link='OBJECT';item.material_slots[arc].material=relay
            for f in range(1,92):
                t=(f-1)/90
                lift=37*t
                glow=max(0,min(1,3*t-k))
                theta=6+18*t+43*glow*glow*(3-2*glow)
                node.location=(0,90*(k-1)+(15 if i==4 else -15 if i==5 else 0),
                               (0,18,31+lift,31+lift,35.6+lift,35.6+lift)[i])
                if i==1:node.scale.z=1+lift/13
                if i==3:
                    a=glow*glow*(3-2*glow)*2
                    base=(.04,.78,.98);moving=(.05,1.85,1.08);ready=(2.35,1.47,.28)
                    src,dst=(base,moving)if a<=1 else (moving,ready)
                    lerp=a if a<=1 else a-1
                    lamp=nodeLamp.inputs['Emission Color']
                    lamp.default_value=tuple((1-lerp)*a+lerp*b for a,b in zip(src,dst))+(1.,)
                    lamp.keyframe_insert('default_value',frame=f)
                if i>=4:node.rotation_euler=(-radians(theta),0,pi if i==5 else 0)
                if i:
                    for field in ('location','scale','rotation_euler'):node.keyframe_insert(field,frame=f)
    scene.frame_set(1)
def export():
    folder=home/'Content/Models';folder.mkdir(exist_ok=True,parents=True)
    bpy.context.view_layer.update()
    for key in works:
        name=prefix+key
        col=bpy.data.collections[name]
        rows=[]
        for o in sorted(col.objects,key=lambda m:m.name):
            if o.type!='MESH':continue
            xf=o.matrix_local
            o.data.calc_loop_triangles()
            for tri in o.data.loop_triangles:
                rgb=tuple(o.data.materials[tri.material_index]['rgb'])
                coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.')for j in (tri.vertices[0],tri.vertices[2],tri.vertices[1])for v in xf@o.data.vertices[j].co)
                rows.append('%d %d %d '%rgb+coords)
        print(name,len(rows))
        (folder/(name+'.tri')).write_bytes(('\n'.join(rows)+'\n').encode())
if __name__=='__main__':
    if '--export' not in sys.argv:generate()
    export()
    if '--export' not in sys.argv:
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(art/'Illuminator.blend'),compress=True)
