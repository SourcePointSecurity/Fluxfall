"""Blender master and presentation. bpy 5.3, no add-ons or external textures.
Use -- draft for a single small preview. -- full writes the native motion scene.
"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import bpy
from mathutils import Vector
from HighCourt import *
from HighCourtPose import frame,sequence,ease
args=set(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else ())
draft='draft' in args
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
S=bpy.context.scene
S.unit_settings.system='METRIC';S.unit_settings.scale_length=.01
S.render.engine='CYCLES';S.cycles.device='CPU'
S.cycles.samples=4 if draft else 8
S.cycles.max_bounces=2
S.cycles.use_denoising=True
S.render.threads_mode='FIXED';S.render.threads=1
S.render.image_settings.file_format='PNG'
S.render.image_settings.color_mode='RGB'
S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast'
S.render.fps=30
S.frame_start=1;S.frame_end=91
S.world=bpy.data.worlds.new('Basilica')
S.world.use_nodes=True
bg=S.world.node_tree.nodes.get('Background')
bg.inputs['Color'].default_value=(.136,.179,.247,1)
bg.inputs['Strength'].default_value=.75
def orient(o,t):o.rotation_euler=(Vector(t)-o.location).to_track_quat('-Z','Y').to_euler()
def light(name,kind,loc,e,size,c):
    l=bpy.data.lights.new(name,kind)
    l.energy=e;l.color=c
    if kind=='AREA':l.size=size
    else:l.angle=size
    o=bpy.data.objects.new(name,l)
    S.collection.objects.link(o)
    o.location=loc;orient(o,(0,0,175))
    return o
light('Key','AREA',(555,-600,860),11600000,586,(1,.8,.61))
light('Chapel','AREA',(322,954,382),7280000,694,(.57,.76,1))
light('Rim','AREA',(-463,151,689),15370000,706,(.78,.85,1))
light('Gallery','AREA',(1352,0,223),3400000,440,(1,.86,.89))
camdat=bpy.data.cameras.new('Inspection')
camdat.clip_end=20000
cam=bpy.data.objects.new('Inspection',camdat)
S.collection.objects.link(cam);S.camera=cam
def camera(at,target,angle):
    cam.location=at;orient(cam,target);camdat.angle=radians(angle)
def material(title,code,metal,rough,lum):
    m=bpy.data.materials.new(title);m.use_nodes=True
    m.diffuse_color=tuple(((u/255+.055)/1.055)**2.4 for u in bytes.fromhex(code))+(1,)
    n=m.node_tree.nodes.get('Principled BSDF')
    n.inputs['Base Color'].default_value=m.diffuse_color
    n.inputs['Metallic'].default_value=metal
    n.inputs['Roughness'].default_value=rough
    n.inputs['Emission Color'].default_value=m.diffuse_color
    n.inputs['Emission Strength'].default_value=lum
    if title!='Night marble' and lum<1.:
        # A Blender-only surface study sharing the local tangent tile convention.
        # Shipping assets use M_Lacquer and M_Galleria directly.
        nodes=m.node_tree.nodes
        wire=m.node_tree.links.new
        def node(kind,x,y):
            obj=nodes.new(kind);obj.location=(x,y);return obj
        tex=node('ShaderNodeTexCoord',-1150,470)
        grain=node('ShaderNodeVectorMath',-940,470)
        grain.operation='MULTIPLY'
        grain.inputs[1].default_value=(.21,1.37,1) if metal>.42 else (.9,.9,1)
        wire(tex.outputs['UV'],grain.inputs[0])
        noise=node('ShaderNodeTexNoise',-713,446)
        noise.noise_dimensions='2D';noise.inputs['Scale'].default_value=62
        noise.inputs['Detail'].default_value=1.35
        wire(grain.outputs[0],noise.inputs['Vector'])
        bump=node('ShaderNodeBump',-415,-28)
        bump.inputs['Strength'].default_value=.17
        bump.inputs['Distance'].default_value=.044
        wire(noise.outputs['Fac'],bump.inputs['Height'])
        wire(bump.outputs['Normal'],n.inputs['Normal'])
        graded=node('ShaderNodeMapRange',-415,428)
        graded.inputs['To Min'].default_value=rough-.164
        graded.inputs['To Max'].default_value=rough+.175
        wire(noise.outputs['Fac'],graded.inputs['Value'])
        wire(graded.outputs['Result'],n.inputs['Roughness'])
    return m
def tint(i,m,core=False):
    metal=m in ('brass','gilt','gold','foil','steel','link','edge','leaf','nickel','soot')
    lamp=m in ('light','dynamic','ember')
    rgb='ff3b21' if m=='dynamic'and core else hexof(i,m,True)
    return material(names[i]+' / '+m+(' critical' if core else ''),rgb,.56 if metal else .15,.37 if metal else .52,3.26 if lamp else .11)
libs=[{m:tint(i,m)for m in base|tones[i]}for i in range(3)]
for i in range(3):libs[i]['critical']=tint(i,'dynamic',True)
def group(name,parent):
    c=bpy.data.collections.new(name)
    parent.children.link(c)
    return c
def put(col,name,parent=None,mesh=None):
    o=bpy.data.objects.new(name,mesh)
    col.objects.link(o)
    if parent:o.parent=parent
    if not mesh:o.empty_display_size=8
    return o
def data(i,p,master):
    name=filename(i,p)
    vv=[];ff=[];mm=[]
    if master:
        for lab,m,v,f in models[name]:
            start=len(vv)
            vv.extend(v)
            ff.extend(tuple(j+start for j in face)for face in f)
            mm.extend([m]*len(f))
    else:
        lib={hexof(i,m):m for m in base|tones[i]}
        indices={}
        for row in (OUT/(name+'.tri')).read_text().splitlines():
            line=row.split()
            mm.append(lib[bytes(map(int,line[:3])).hex()])
            tri=[]
            for j in (3,9,6):
                v=tuple(map(float,line[j:j+3]))
                if v not in indices:indices[v]=len(vv);vv.append(v)
                tri.append(indices[v])
            ff.append(tri)
    obj=bpy.data.meshes.new(name+(' solid' if master else ' game'))
    obj.from_pydata(vv,[],ff)
    assert not obj.validate(),name
    obj.update()
    palette=list(libs[i])
    for m in palette:obj.materials.append(libs[i][m])
    uv=obj.uv_layers.new(name='LocalDetail')
    for f,m in zip(obj.polygons,mm):
        f.material_index=palette.index('critical' if p=='core' and m=='dynamic' else m)
        N=f.normal
        u=Vector((1,0,0) if abs(N.z)>.97 else (0,0,1)).cross(N).normalized()
        v=N.cross(u)
        pitch=25 if m in ('dye',('gold','steel','gilt')[i])else 61
        for j in f.loop_indices:
            q=obj.vertices[obj.loops[j].vertex_index].co
            uv.data[j].uv=(q.dot(u)/pitch,q.dot(v)/pitch)
    return obj
build()
rigs=[]
def place(o,t,yaw=0,trans=(0,0,0),key=False):
    v,(pitch,roll),scale=t
    o.location=add(v,trans)
    o.rotation_mode='XYZ';o.rotation_euler=(-radians(roll),-radians(pitch),radians(yaw))
    o.scale=(scale,)*3
    if key:
        for path in ('location','rotation_euler','scale'):o.keyframe_insert(data_path=path)
for i in range(3):
    v=(0,(489,0,-453)[i],0);yaw=(-11,0,11)[i]
    col=group(titles[i],S.collection)
    geo=group(titles[i]+' animated export',col)
    solids=group(titles[i]+' editable',col)
    solids.hide_render=solids.hide_viewport=True
    entries=[put(geo,titles[i]+' rig')]
    refs=[put(solids,titles[i]+' bind')]
    loaded=[{p:data(i,p,k)for p in roles}for k in (False,True)]
    for j,p in enumerate(parts):
        entries.append(put(geo,filename(i,p)+' '+str(j),entries[0],loaded[0][p]))
        refs.append(put(solids,filename(i,p)+' master '+str(j),refs[0],loaded[1][p]))
    for j,o in enumerate(refs):
        if j:o.location=joints[j-1]
        else:o.location=add(v,(0,0,85*scales[i]+(78 if i==2 else 0)));o.scale=(scales[i],)*3
    rigs.append((v,yaw,col,entries))
def apply(i,kw,key=False,yaw0=None,shift=None):
    v,yaw,col,items=rigs[i]
    if yaw0!=None:yaw=yaw0
    if shift!=None:v=shift
    poses=frame(i,**kw)
    for j,o in enumerate(items):
        if j:place(o,poses[j],key=key)
        else:place(o,poses[j],yaw,v,key)
    for lamp in ('critical','dynamic'):
        node=libs[i][lamp].node_tree.nodes.get('Principled BSDF')
        socket=node.inputs['Emission Strength']
        W=ease(kw.get('wind',0));H=ease(kw.get('hit',0)/.34)
        rgb=node.inputs['Emission Color']
        if lamp=='critical':
            socket.default_value=2.77+.81*W+.51*H
            rgb.default_value=(1,.054+.073*W+.23*kw.get('flash',0),.031+.047*W+.097*kw.get('flash',0),1)
        else:
            socket.default_value=.55+3.39*(W*.54 if W<=.38 else .2052+(W-.38)*1.28)+1.74*H
            t=max(0,W-.87)*3.13
            r,g,b=((.095,.79,.98),(1,.172,.032),(.572,.242,1))[i]
            rgb.default_value=(r+t,g+t*.88,b+t*.55,1)
        if key:
            socket.keyframe_insert(data_path='default_value')
            rgb.keyframe_insert(data_path='default_value')
bpy.ops.mesh.primitive_plane_add(size=55000,location=(0,0,-.35))
pavement=bpy.context.object
pavement.name='Pavilion'
pavement.data.materials.append(material('Night marble','343e52',.12,.49,.04))
for marker,t in [('Approach',1),('Attention',34),('Cage / Quake / Fan',58),('Release',59),('Hit',74),('Recover',91)]:S.timeline_markers.new(marker,frame=t)
def shot(label,x,y):
    S.render.resolution_x=x;S.render.resolution_y=y
    S.render.filepath=str(here/('HighCourt'+label+'.png'))
    bpy.ops.render.render(write_still=True)
if 'full' in args:
    for n in range(91):
        S.frame_set(n+1)
        for i in range(3):apply(i,sequence(n),True)
    S.frame_set(58)
    camera((1570,0,173),(0,0,204),55)
    S.render.resolution_x=1920;S.render.resolution_y=840
    S.render.filepath='//HighCourtStrike.png'
    for a in bpy.context.screen.areas if bpy.context.screen else ():
        if a.type=='VIEW_3D':
            a.spaces.active.region_3d.view_perspective='CAMERA'
            a.spaces.active.clip_end=20000
            a.spaces.active.overlay.show_overlays=False
            a.spaces.active.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(here/'HighCourt.blend'))
    if 'norender' not in args:
        shot('Strike',1920,840)
        S.frame_set(34)
        shot('Idle',1920,840)
elif 'solo' in args:
    for i in range(3):
        for j in range(3):rigs[j][2].hide_render=i!=j
        apply(i,dict(wind=.38),False,0,(0,0,0))
        camera((714,242 if i!=2 else -255,191),(0,0,(146 if i==2 else 141)*scales[i]+(70 if i==2 else 0)),29 if i!=2 else 34)
        shot(names[i].title(),1280,1080)
else:
    camera((1520,0,178),(0,0,206),55)
    for i in range(3):apply(i,dict(wind=1 if 'armed'in args else 0))
    shot('Wind'if 'armed'in args else 'Draft',1160,524)
print('PASS',len(rigs),'families',len(bpy.data.objects),'objects')

