"""Blender study. Run headless with --factory-startup -P Art/StratoStudio.py.
Pass -- --render to generate a CPU contact sheet of the four physical samples.
All texture images are native packed material data generated in Strato.py.
"""
import bpy,sys,math
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE));sys.dont_write_bytecode=True
from Strato import names
def verify_studio():
    bpy.ops.wm.open_mainfile(filepath=str(HERE/'Strato.blend'))
    scene=bpy.context.scene
    assert scene.camera and scene.camera.data.type=='ORTHO'
    boards={o.name:o for o in scene.objects if o.type=='MESH'}
    assert set(boards)==set(names)
    for tag,board in boards.items():
        img=bpy.data.images[tag+'.tga']
        assert img.filepath.startswith('//') and Path(bpy.path.abspath(img.filepath)).resolve()==HERE/(tag+'.tga')
        assert tuple(img.size)==(2048,2048)
        assert img.colorspace_settings.name=='Non-Color' and img.alpha_mode=='CHANNEL_PACKED'
        mesh=board.data
        assert len(mesh.materials)==len(mesh.polygons)==len(mesh.uv_layers)==1
        assert {tuple(d.uv) for d in mesh.uv_layers[0].data}=={(0,0),(0,1),(1,1),(1,0)}
        nodes=mesh.materials[0].node_tree.nodes
        samples=[node for node in nodes if node.type=='TEX_IMAGE']
        assert len(samples)==1 and samples[0].image==img and samples[0].inputs['Vector'].is_linked
        assert all(samples[0].outputs[k].is_linked for k in ('Color','Alpha'))
        assert any(node.type=='OUTPUT_MATERIAL' and node.inputs['Surface'].is_linked for node in nodes)
        print(tag,'2048-square UV and lighting links verified')
    print('PASS reopened all four Strato material boards')
if '--verify' in sys.argv:
    verify_studio()
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.render.engine='CYCLES'
    s.cycles.device='CPU'
    s.cycles.samples=8
    s.cycles.max_bounces=1
    s.cycles.use_denoising=True
    s.render.threads_mode='FIXED'
    s.render.threads=2
    s.render.resolution_x=1600;s.render.resolution_y=1280;s.render.resolution_percentage=100
    s.world=bpy.data.worlds.new('Cold hangar')
    s.world.color=(.16,.197,.24)
    s.render.image_settings.file_format='PNG'
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    def slab(name,i):
        m=bpy.data.materials.new(name.split('_')[-1]+' coatings')
        m.use_nodes=True
        nodes=m.node_tree.nodes
        links=m.node_tree.links
        nodes.clear()
        def add(k,x,y,label=''):
            n=nodes.new(k)
            n.location=x,y;n.label=label
            return n
        def wire(v,n,k):
            if hasattr(v,'bl_idname'):links.new(v,n.inputs[k])
            else:n.inputs[k].default_value=v
        def math2(k,a,b,x,y):
            n=add('ShaderNodeMath',x,y)
            n.operation=k
            wire(a,n,0);wire(b,n,1)
            return n.outputs[0]
        uv=add('ShaderNodeTexCoord',-1470,0)
        tex=add('ShaderNodeTexImage',-1170,60,'Relief • roughness • weathering')
        data=bpy.data.images.load(str(HERE/(name+'.tga')))
        data.colorspace_settings.name='Non-Color';data.alpha_mode='CHANNEL_PACKED'
        data.filepath='//'+data.name
        tex.image=data;tex.interpolation='Linear'
        links.new(uv.outputs['UV'],tex.inputs['Vector'])
        channels=add('ShaderNodeSeparateColor',-880,-164,'Raw planar slopes')
        links.new(tex.outputs['Color'],channels.inputs[0])
        nrm=add('ShaderNodeCombineXYZ',-367,-441,'Local normal')
        for j in range(2):
            d=math2('SUBTRACT',channels.outputs[j],.5,-698,-361-j*164)
            g=math2('MULTIPLY',d,.92 if not j else -.92,-527,-361-j*164)
            wire(g,nrm,j)
        nrm.inputs[2].default_value=1.
        q=add('ShaderNodeVectorMath',-143,-436);q.operation='NORMALIZE'
        wire(nrm.outputs[0],q,0)
        shader=add('ShaderNodeBsdfPrincipled',184,146)
        tints=[(.171,.27,.352),(.30,.14,.062),(.399,.48,.534),(.111,.213,.173)]
        dye=tints[i]
        v=math2('SUBTRACT',tex.outputs['Alpha'],[.524,.516,.63,.53][i],-722,258)
        v=math2('MULTIPLY_ADD',v,1.68,-499,258)
        v.node.inputs[2].default_value=1.
        tint=add('ShaderNodeVectorMath',-168,198,'Climate topcoat')
        tint.operation='SCALE'
        tint.inputs[0].default_value=dye
        wire(v,tint,'Scale')
        wire(tint.outputs['Vector'],shader,'Base Color')
        wire(channels.outputs[2],shader,'Roughness')
        wire(q.outputs[0],shader,'Normal')
        shader.inputs['Metallic'].default_value=[.18,.31,.045,.084][i]
        end=add('ShaderNodeOutputMaterial',550,114)
        wire(shader.outputs['BSDF'],end,'Surface')
        x=-4.085 if i%2==0 else 4.085
        y=4.085 if i<2 else -4.085
        mesh=bpy.data.meshes.new(name+'_panel')
        mesh.from_pydata([(-4,-4,0),(4,-4,0),(4,4,0),(-4,4,0)],[],[(0,1,2,3)])
        mesh.uv_layers.new(name='8 m')
        for j,coord in enumerate(((0,0),(1,0),(1,1),(0,1))):mesh.uv_layers[0].data[j].uv=coord
        actor=bpy.data.objects.new(name,mesh)
        s.collection.objects.link(actor)
        actor.location=(x,y,0)
        actor.data.materials.append(m)
        piece=actor.modifiers.new('Section','SOLIDIFY')
        piece.thickness=.28
        bevel=actor.modifiers.new('Edge light','BEVEL')
        bevel.width=.034;bevel.segments=3
        return actor
    for i,tag in enumerate(names):slab(tag,i)
    bpy.ops.object.camera_add(location=(0,-14.3,18.6))
    cam=bpy.context.object
    cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO';cam.data.ortho_scale=16.64
    s.camera=cam
    def light(pos,power,span,ink,shape='DISK'):
        bpy.ops.object.light_add(type='AREA',location=pos)
        o=bpy.context.object
        o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
        o.data.shape=shape;o.data.energy=power;o.data.size=span
        o.data.color=ink
        if shape=='RECTANGLE':o.data.size_y=1.2
    light((4,9,10),3600,12,(.99,.91,.78),'RECTANGLE')
    light((-7,-2,11),1570,12,(.62,.8,1.))
    bpy.ops.object.light_add(type='SUN',location=(-4,7,3))
    key=bpy.context.object;key.data.angle=.103
    key.rotation_euler=(-key.location).to_track_quat('-Z','Y').to_euler()
    key.data.energy=3.35
    s.render.filepath='//StratoBoards.png'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Strato.blend'),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(HERE/'Strato.blend'))
    assert len([o for o in bpy.context.scene.objects if o.type=='MESH'])==4
    for tag in names:
        img=bpy.data.images[tag+'.tga']
        assert img.size[0]==2048 and img.size[1]==2048
    if '--render' in sys.argv:bpy.ops.render.render(write_still=True)
    print('Strato Blender PASS 4 samples')
