"""Assembly studies. Floors, plinth and backdrop here are Blender-only proxies for district boxes."""
from Cistern import *
import bpy
from mathutils import Vector
def colonnade(i,material):
    scene=bpy.data.scenes.new(titles[i])
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.render.fps=24;scene.frame_end=288;scene.frame_set(1)
    scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=8
    scene.cycles.use_denoising=True;scene.cycles.max_bounces=3
    scene.render.resolution_x=1152;scene.render.resolution_y=788;scene.render.resolution_percentage=100
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
    world=scene.world=bpy.data.worlds.new(titles[i]+' Skylight')
    world.color=(.3,.46,.65) if i else (.065,.13,.26)
    scene.render.film_transparent=False
    scene.view_settings.exposure=-1.1 if i else -.1
    # The two light studies share no imported maps. Directional horizon ramp.
    world.use_nodes=True
    tree=world.node_tree;bg=tree.nodes.get('Background')
    co=tree.nodes.new('ShaderNodeTexCoord')
    sep=tree.nodes.new('ShaderNodeSeparateXYZ')
    mul=tree.nodes.new('ShaderNodeMath');mul.operation='MULTIPLY';mul.inputs[1].default_value=-1.86
    ramp=tree.nodes.new('ShaderNodeValToRGB')
    stops=ramp.color_ramp.elements
    stops[0].color=(1.,1.58,1.75,1) if i else (.038,.124,.161,1)
    stops[1].color=(.11,.36,.67,1) if i else (.008,.012,.038,1)
    tree.links.new(co.outputs['Normal'],sep.inputs[0]);tree.links.new(sep.outputs[2],mul.inputs[0])
    tree.links.new(mul.outputs[0],ramp.inputs[0]);tree.links.new(ramp.outputs[0],bg.inputs[0])

    scene.display.shading.color_type='MATERIAL'
    def link(o):scene.collection.objects.link(o);return o
    def put(k,x,y,z=0,angle=0):
        original=bpy.data.objects[filename(i,k)]
        o=link(original.copy());o['link']=original.name
        o.location=(x,y,z);o.rotation_euler.z=angle
        return o
    def block(tag,x,y,z,w,d,h):
        data=bpy.data.meshes.new('Set')
        data.from_pydata([(x+u*w*.5,y+v*d*.5,z+r*h*.5) for r in [-1,1]for u,v in [(-1,-1),(1,-1),(1,1),(-1,1)]],[],[(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])
        data.materials.append(material(i,tag))
        o=link(bpy.data.objects.new('Stage | '+tag,data))
        if min(w,d,h)>12:
            bevel=o.modifiers.new('Edge','BEVEL');bevel.width=2.;bevel.segments=2
    def light(n,p,c,size,power,tint):
        data=bpy.data.lights.new(n,'AREA');data.size=size;data.energy=power;data.color=tint
        o=link(bpy.data.objects.new(n,data));o.location=p
        o.rotation_euler=(Vector(c)-Vector(p)).to_track_quat('-Z','Y').to_euler()
    def lens(n,p,c,f):
        cam=bpy.data.cameras.new(n);cam.lens=f;cam.clip_end=12000
        o=link(bpy.data.objects.new(n,cam));o.location=p
        o.rotation_euler=(Vector(c)-Vector(p)).to_track_quat('-Z','Y').to_euler()
        return o
    wall='deep' if not i else 'glint'
    tag='ink' if not i else 'paint'
    block(tag,-470,0,-20,6000,5000,38)
    for k in range(-12,13):
        for j in range(-5,6):
            block('deep' if not i else 'glint',k*222,j*252,-5,220,249.5,10)
    for sign in sides:
        block('metal',-340,213*sign,.3,3720,9,1)
        block(wall,-25,1000*sign,222,590,978,444)
        block(tag,-244,381*sign,224,70,261,448)
        block('ink',-240,0,427,72,514,42)
        put('facade',237,842*sign)
        put('facade',237,842*sign,547)
        put('story'+str(0 if sign>0 else 3),-28,sign*506,93,-sign*pi/2)
        put('story'+str(1 if sign>0 else 4),-165,sign*520,613,-sign*pi/2)
        block(wall,-188,sign*565,760,627,78,503)
        block(wall,248,sign*512,225,87,64,450)
        block(tag,255,sign*511,34,144,102,68)
        block('gold',255,sign*511,68,155,108,11)
        block('metal',267,sign*511,432,99,98,37)
        put('endpost',271,sign*506,512)
        put('endpost',271,sign*255,512)
        block(wall,259,sign*511,787,92,68,554)
        block('metal',254,sign*511,990,111,94,61)
        block(tag,-2370,sign*1240,534,670,2448,1070)
        block('deep',-1220,sign*1116,220,2254,74,440)
    block(tag,-39,0,480,689,1152,64)
    block('metal',300,0,501,30,1044,13)
    put('rib',243,0)
    put('rib',-128,0)
    put('portal',-203,0)
    for j in range(4):put('rail',268,-384+256*j,512)
    put('endpost',268,0,512)
    put('console',445,-358);put('valve',467,-358,106)
    put('base',-1254,-125,130);put('rotor',-1254,-125,600)
    block(tag,-1254,-125,65,720,720,130)
    for j in range(5):put('facade',-2047,(j-2)*615,120)
    for k in range(-6,7):
        block('metal',-2019,306*k,843,70,68,468)
        block('gold',-2018,306*k,1025,91,109,44)
        block('edge',-2061,306*k,1092,54,46,123)
    block('metal',-2007,0,925,87,4200,29)
    block('ink',-1997,0,872,96,4200,24)

    warm=(1,.71,.39);cool=(.33,.89,1)
    light('Skylight',(890,430,1184),(25,0,130),700,64000000 if i else 22000000,warm if i else cool)
    light('Vault bounce',(540,-733,685),(148,70,50),422,15500000,(.65,.8,1) if i else warm)
    light('Threshold',(-550,70,478),(100,0,120),338,8500000,(.4,.86,1))
    light('Chapel',(85,100,395),(-161,0,97),291,4000000,warm)
    light('Crown',(-678,-351,1311),(-1300,90,605),501,32000000 if i else 17000000,warm)
    light('Water',(-1462,320,561),(-1240,0,579),256,16000000,cool)
    scene.camera=lens('Walk | '+str(i),(1290,-258,166),(0,-24,458),26)
    lens('Gallery | '+str(i),(745,28,678),(-983,-76,630),36)
    lens('Station | '+str(i),(685,-457,131),(440,-358,71),33)
    scene.frame_set(26)
