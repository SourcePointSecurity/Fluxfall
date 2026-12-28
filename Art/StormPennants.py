"""Fluxfall Storm Pennants. Actor-independent centimetres, +X toward viewer.
Build with Blender 5.3. Reopen the .blend and pass -- --export for edited parts.
"""
from pathlib import Path
from math import pi,tau,sin,cos,radians
import sys,bpy
from mathutils import Vector
art=Path(__file__).resolve().parent
home=art.parent
prefix='cis_stormseal_'
works=('buckler','bolt_console','flame_console')
ink,steel,enamel,bronze,gold,bone,filament,arc,blue,red=range(10)
palette=('0a142b','38557b','0f657c','99502f','f7ad4b','faedc6','fff0ff','ff355c','627aab','d84c2b')
local_sign=1
def paint(i,h):
    c=tuple(bytes.fromhex(h))
    real=c if i not in (filament,arc) else ((244,218,164) if i==filament else (75,177,254))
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
        n.inputs['Emission Strength'].default_value=1.52 if i==filament else 2.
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
def plate(label,points,x0,x1,face,side=ink,shrink=.96):
    y=sum(p[0]for p in points)/len(points);z=sum(p[1]for p in points)/len(points)
    layers(label,[[(x,y+(a-y)*s,z+(b-z)*s)for a,b in points] for x,s in ((x0,1),(x1,shrink))],side,face)
def pin(label,y,z,x0,x1,r,face,side=steel,n=8):
    plate(label,[(y+r*cos(tau*i/n),z+r*sin(tau*i/n))for i in range(n)],x0,x1,face,side,.85)
def shield():
    # A cut keel and two forked cloth ends hung from a hinged weather bar.
    for s in (-1,1):
        def side(key,outline,*args):
            plate(key,[(s*y,z)for y,z in outline],*args)
        side('Pleated swallowtail',[(3,-36),(24,-19),(25,-53),(13,-46),(4,-55)],-4.5,-1.7,enamel,ink)
        side('Fold',[(8,-37),(19,-29),(21,-48),(14,-43),(8,-48)],-1.8,-1.,steel,blue)
        side('Hem',[(9,-43),(20,-36),(20,-41),(9,-48)],-1.1,-.3,gold,bronze)
        side('Wing root',[(20,21),(42,32),(38,10),(31,-2),(26,-7)],-4,-1.4,steel,ink)
        side('Upper cleat',[(27,21),(41,32),(39,20),(29,12)],-2.7,1.2,gold,bronze)
        side('Lower cleat',[(27,8),(37,16),(35,8),(28,1)],-2.,1.25,bone,bronze)
        side('Quill',[(26,0),(34,4),(29,-12),(23,-17)],-1.8,.82,bronze,steel)
    shieldface=[(-28,27),(-18,37),(18,37),(28,27),(28,-12),(21,-25),(0,-41),(-21,-25),(-28,-12)]
    plate('Guard back',shieldface,-5,1.2,steel,ink,.995)
    plate('Forged lip',shieldface,1,2.92,gold,bronze,.923)
    plate('Indigo enamel',[(.869*y,.89*z+1)for y,z in shieldface],2.81,3.72,ink,steel,.96)
    plate('Brow',[(-24,33),(-14,44),(14,44),(24,33),(19,28),(-19,28)],-.8,4.45,steel,ink,.91)
    plate('Rail',[(-21,36),(21,36),(18,32),(-18,32)],4.38,5.11,gold,bronze)
    for s in (-1,1):
        side('Ear',[(10,40),(22,55),(22,39),(19,35)],-1.6,3.2,gold,bronze,.82)
        side('Cold notch',[(14,41),(20,49),(20,40),(18,38)],3.12,3.87,ink,steel)
        side('Lamp chip',[(15,41),(19,46),(19,40)],3.7,4.2,filament,enamel)
        side('End stop',[(19,30),(29,31),(28,24),(25,21),(20,24)],1.,4.11,bronze,steel)
        pin('Burr',s*24.25,26.75,4.,5.65,2.69,bone,bronze,7)
        pin('Rivet',s*24.25,26.75,5.57,6.27,1.53,steel,ink,6)
        side('Counter rail',[(22,17),(26.3,19),(26.3,-8),(22,-15)],2.42,4.62,enamel,ink)
        for z in (-6,1.3,8.6):
            side('Light slot',[(23,z),(25.51,z+1.52),(25.51,z+6),(23,z+4.48)],4.42,5.08,filament,bronze)
        side('Jaw hinge',[(1,-32),(22,-15),(20,-23),(2,-38)],2.4,4.26,bone,bronze)
        pin('Catch',s*17.11,-22.09,4.12,4.83,1.66,steel,ink,6)
    pin('Axle base',0,37,4.38,5.43,6.,ink,enamel,10)
    pin('Crown pin',0,37,5.32,6.38,4.36,gold,bronze,8)
    pin('Lamp',0,37,6.35,6.95,2.73,filament,steel,4)
    pin('Keel',0,-38,2.43,4.87,5.13,enamel,ink,6)
    pin('Rivet',0,-38,4.8,5.69,3.16,gold,bronze,6)
    plate('Finial',[(0,-56),(-3.55,-46),(0,-42),(3.55,-46)],.36,3.29,filament,steel,.81)
def glyph(bolt):
    if bolt:
        shapes=[
            [(-12,22),(4,22),(-2,6),(14,9),(-4,-23),(-.5,-5),(-16,-8)],
            [(9,21),(15,21),(7,12)],
            [(15,1),(15,-10),(8,-14)]]
    else:
        shapes=[
            [(-2,-23),(-12,-18),(-17,-11),(-17,-3),(-14,9),(-10,4),
             (-4,13),(-4,25),(3,20),(9,13),(11,3),(16,8),(18,-1),
             (16,-12),(11,-18),(4,-23),(9,-10),(3,0),(0,-8),(-5,-4),(-6,-14)],
            [(-13,15),(-17,21),(-10,24)],[(13,14),(12,22),(16,19)]]
    for points in shapes:plate('Cast light',[(a*.945,b*.977)for a,b in points],0,2.43,arc,arc,.96)
def generate():
    global col,pivot,swatches
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.render.fps=30;scene.frame_start=1;scene.frame_end=43
    swatches=[paint(i,h)for i,h in enumerate(palette)]
    for j,name in enumerate(works):
        col=bpy.data.collections.new(prefix+name);scene.collection.children.link(col)
        pivot=bpy.data.objects.new(prefix+name,None);col.objects.link(pivot)
        pivot.empty_display_size=1.7
        if j==0:shield()
        else:glyph(j==1)
        col.hide_render=True;col.hide_viewport=True
    display=bpy.data.collections.new('Twice struck')
    scene.collection.children.link(display)
    def ease(v):
        x=min(1,max(0,v));return x*x*(3-2*x)
    for side in range(2):
        for core in (False,True):
            name=works[1+side if core else 0]
            item=bpy.data.objects.new(name+' '+str(side),None);display.objects.link(item)
            for src in bpy.data.collections[prefix+name].objects:
                if src.type!='MESH':continue
                o=src.copy();display.objects.link(o);o.parent=item
                if core and side:
                    m=swatches[arc].copy()
                    m.node_tree.nodes['Principled BSDF'].inputs['Emission Color'].default_value=(1.46,.195,.023,1.)
                    o.material_slots[arc].link='OBJECT';o.material_slots[arc].material=m
            for f in range(1,44):
                t=(f-1)/30
                a=t*2.41+side*1.36
                A=sin(a);B=sin(a*1.31);C=sin(a*2)
                flash=max(0,1-(f-31)/12) if f>=31 else 0.
                spent=side and f>=31
                k=ease((1-flash)*1.32)
                lift=5.4*A;roll=(7.5+2.1*B)*(1 if side else -1)
                offset=(3.2 if side else 2.4)*C
                power=1.;out=6.*flash;tilt=0;spin=(-4 if side else 5)*B
                energy=1.+.035*A
                if spent:
                    out=40*k;lift+=(1-flash)*(23-91*(1-flash))
                    power=1-ease((1-flash-.035)/.72)
                    roll+=98*k;tilt=64*k
                    offset+=72*ease((1-flash)*1.4)
                    energy=(1+.12*k)*(1-ease((1-flash-.18)/.78))
                    spin-=112*k
                elif flash:power+=.066*flash
                size=energy if core else power
                item.scale=(max(.001,size),)*3
                x=(8+36*(1-flash)if spent else 8)if core else 0
                item.location=(x,(64+out)*(1 if side else -1),lift+(offset if core else 0))
                item.rotation_euler=(-radians(spin if core else roll),0,0 if core else radians(tilt))
                for channel in ('location','rotation_euler','scale'):item.keyframe_insert(channel,frame=f)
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
        bpy.ops.wm.save_as_mainfile(filepath=str(art/'StormPennants.blend'),compress=True)
