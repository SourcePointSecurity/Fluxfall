"""Blender 5.3 CPU. Working panels are in the Tooling collection.
Every source mesh stores its own local units. Never apply presentation transforms.
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector
from KerbworksJigs import *
from KerbworksQA import rotation
from math import radians
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
draft='draft'in args
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
S=bpy.context.scene
S.unit_settings.system='METRIC';S.unit_settings.scale_length=.01
S.render.engine='CYCLES';S.cycles.device='CPU'
S.cycles.samples=3 if draft else 6
S.cycles.max_bounces=2
S.cycles.use_denoising=True
S.render.threads_mode='FIXED';S.render.threads=1
S.render.image_settings.file_format='PNG';S.render.image_settings.color_mode='RGB'
S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast'
S.world=bpy.data.worlds.new('Sky bounce')
S.world.use_nodes=True
bg=S.world.node_tree.nodes.get('Background')
bg.inputs['Color'].default_value=(.032,.056,.092,1)
bg.inputs['Strength'].default_value=.65
def collection(title):
    c=bpy.data.collections.new(title)
    S.collection.children.link(c)
    return c
work=collection('01 Tooling â€¢ local centimeters')
fixtures=collection('02 Original sockets â€¢ preview only')
frames=collection('03 Climates â€¢ display transforms')
def orient(o,t=(0,0,0)):o.rotation_euler=(Vector(t)-o.location).to_track_quat('-Z','Y').to_euler()
def light(name,at,power,size,color):
    l=bpy.data.lights.new(name,'SUN')
    l.energy=power;l.color=color;l.angle=size
    o=bpy.data.objects.new(name,l)
    S.collection.objects.link(o)
    o.location=at;orient(o)
light('Daylight',(460,548,580),5.7,.26,(1,.847,.68))
light('Blue edge',(-510,-386,350),5.3,.29,(.60,.78,1))
light('Bounce',(-840,870,90),1.62,.36,(.69,.83,1))
camdat=bpy.data.cameras.new('Kits')
camdat.clip_end=22000;camdat.type='ORTHO'
cam=bpy.data.objects.new('Kits',camdat)
S.collection.objects.link(cam);S.camera=cam
cam.location=(0,4800,967);orient(cam)
def material(title,code,metal=.37,rough=.42,lit=.11):
    m=bpy.data.materials.new(title);m.use_nodes=True
    m.diffuse_color=tuple(((u/255+.055)/1.055)**2.4 for u in bytes.fromhex(code))+(1,)
    n=m.node_tree.nodes.get('Principled BSDF')
    n.inputs['Base Color'].default_value=m.diffuse_color
    n.inputs['Metallic'].default_value=metal
    n.inputs['Roughness'].default_value=rough
    n.inputs['Emission Color'].default_value=m.diffuse_color
    n.inputs['Emission Strength'].default_value=lit
    if lit<1:
        # Procedural close-up roughness, no texture file dependencies.
        nodes=m.node_tree.nodes;wire=m.node_tree.links.new
        tc=nodes.new('ShaderNodeTexCoord');tc.location=(-870,95)
        grain=nodes.new('ShaderNodeTexNoise');grain.location=(-670,95)
        grain.inputs['Scale'].default_value=.49
        grain.inputs['Detail'].default_value=2.4
        wire(tc.outputs['Object'],grain.inputs['Vector'])
        r=nodes.new('ShaderNodeMapRange');r.location=(-420,95)
        r.inputs['To Min'].default_value=max(0,rough-.24)
        r.inputs['To Max'].default_value=rough+.28
        wire(grain.outputs['Fac'],r.inputs['Value']);wire(r.outputs['Result'],n.inputs['Roughness'])
        bump=nodes.new('ShaderNodeBump');bump.location=(-410,-225)
        bump.inputs['Strength'].default_value=.22;bump.inputs['Distance'].default_value=.39
        wire(grain.outputs['Fac'],bump.inputs['Height'])
        wire(bump.outputs['Normal'],n.inputs['Normal'])
    return m
substrates=['dark','steel','hull','deck','stripe','enamel','lamp']
grounds=['233646 748c98 b3c0c0 838a89 ec9c1b eaeaea 69e2fa',
 '2f292b 705a50 a37758 5d4d46 e17627 f4dfbf fba051',
 '263d56 80adc0 abc8d3 9cc8d9 f35f33 f1f6ff 64ecff',
 '211731 614e75 8a73a1 776d8f e23483 d3d3e0 3afdfd']
paintmats=[];supports_mats=[]
for climate,row in enumerate(grounds):
    paintmats.append([material('%d â€¢ %s â€¢ %02d'%(climate,colors[i],i),code,.62 if i in (2,3,4,7)else .25) for i,code in enumerate(theme(climate))])
    supports_mats.append([material('Fixture %s â€¢ %d'%(k,climate),code,.26,.44,3.74 if k=='lamp' else .11) for k,code in zip(substrates,row.split())])
def obj(c,title,parent,parts,mats):
    vs=[];polys=[];indices=[]
    for m,v,k in parts:
        polys.append(tuple(range(len(vs),len(vs)+len(v))))
        vs.extend(tuple(round(a,3)for a in p) for p in v);indices.append(m)
    mesh=bpy.data.meshes.new(title)
    mesh.from_pydata(vs,[],polys);mesh.update()
    for m in mats:mesh.materials.append(m)
    for q,i in zip(mesh.polygons,indices):q.material_index=i
    o=bpy.data.objects.new(title,mesh);c.objects.link(o);o.parent=parent
    return o
def fixture(k):
    p=[]
    for origin,size,role,angles,tube in supports(k):
        axes=rotation(angles)
        r,s,h=mul(size,.5)
        loop=[(r*cos(2*pi*j/32),s*sin(2*pi*j/32))for j in range(32)]if tube else [(-r,-s),(r,-s),(r,s),(-r,s)]
        def local(x,y,z):return add(origin,add(mul(axes[0],x),add(mul(axes[1],y),mul(axes[2],z))))
        hi=[local(x,y,h)for x,y in loop];lo=[local(x,y,-h)for x,y in loop]
        m=substrates.index(role)
        p.append((m,hi,''));p.append((m,lo[::-1],''))
        for j in range(len(loop)):p.append((m,[lo[j-1],lo[j],hi[j],hi[j-1]],''))
    return p
def compose():
    models=build()
    offsets=[(1.05,56,0,16),(.899,130,1,19),(.734,210,0,19),(1.49,88,3,31),
             (.389,192,3,8),(.95,60,2,19),(.682,65,0,17),(.71,225,0,28),
             (1.11,139,1,17),(1.13,112,2,12),(.953,154,3,17)]
    poses=[0,1,3,2,5,6,4,4,7,8,9,10]
    plates=[]
    for j,k in enumerate(poses):
        scale,z,climate,angle=offsets[k]
        name=Parts[k]
        anchor=bpy.data.objects.new('Display '+name,None)
        frames.objects.link(anchor)
        anchor.empty_display_size=16
        anchor.rotation_euler.z=radians(angle if j!=7 else angle+180)
        anchor.location=((1.5-j%4)*540,0,(1-j//4)*380-z*scale)
        anchor.scale=(scale,)*3
        obj(fixtures,'Support '+name,anchor,fixture(k),supports_mats[climate])
        o=obj(work if j!=7 else fixtures,'kerb_'+name if j!=7 else 'Conduit return',anchor,models[name],paintmats[climate])
        plates.append(o)
        if k in (0,1,2,3,7,8,10):
            back=o.copy();back.name='Reverse '+name;fixtures.objects.link(back)
            back.rotation_euler.z=pi
            plates.append(back)
    return plates
def render(title,w,h):
    S.render.resolution_x=w;S.render.resolution_y=h
    S.render.resolution_percentage=70 if draft else 100
    S.render.filepath=str(HOME/(title+'.png'))
    bpy.ops.render.render(write_still=True)
plates=compose()
camdat.ortho_scale=2180
if not draft:
    S.render.resolution_x=1710;S.render.resolution_y=920
    S.render.filepath='//KerbworksStudy.png'
    bpy.ops.wm.save_as_mainfile(filepath=str(HOME/'Kerbworks.blend'),compress=True)
if 'before'in args:
    for o in plates:o.hide_render=True
    render('KerbworksBare',1710,920)
    for o in plates:o.hide_render=False
render('KerbworksDraft'if draft else 'KerbworksStudy',1710,920)
