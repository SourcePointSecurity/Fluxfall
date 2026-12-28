"""Roundtrip the shipped geometry through Blender to check assembled pivots and aiming."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
from validate import weapons,extra
from mathutils.bvhtree import BVHTree
mesh_cache={}
shades={}
def read(name):
    if name in mesh_cache:return mesh_cache[name]
    verts=[]
    faces=[]
    surfaces=[]
    palette={}
    for row in (OUT/(name+'.tri')).read_text().splitlines():
        data=list(map(float,row.split()))
        col=bytes(map(int,data[:3])).hex()
        if col not in shades:shades[col]=paint(col,col)
        surfaces.append(palette.setdefault(col,len(palette)))
        n=len(verts)
        faces.append((n,n+1,n+2))
        verts.extend([data[9:12],data[6:9],data[3:6]])
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    for key in palette:mesh.materials.append(shades[key])
    mesh.polygons.foreach_set('material_index',surfaces)
    mesh_cache[name]=mesh
    return mesh
def put(name,loc,k=1,angle=0):
    obj=bpy.data.objects.new(name,read(name))
    scene.collection.objects.link(obj)
    obj.location=loc
    obj.scale=(k,k,k)
    obj.rotation_euler.z=angle
    return obj
for name in weapons:
    z=18 if name in ('sniper','coil','lance','needle') else 11
    files=[name]
    if name not in ('shotgun','pistol'):files.append(name+'_mag')
    if name in weapons[13:]:
        action=read(name+'_action')
        for fraction in (0,.25,.5,.75,1):
            travel=(6,4.5,3,5,6,5,7,6,3)[weapons[13:].index(name)]
            rot=Euler((fraction*1.02 if name=='cyclone' else 0,0,0)).to_matrix()
            pts=[rot@v.co-Vector((fraction*travel,0,0)) for v in action.vertices]
            bvh=BVHTree.FromPolygons(pts,[tuple(f.vertices) for f in action.polygons],all_triangles=True)
            assert bvh.ray_cast(Vector((-38,0,z)),Vector((1,0,0)))[0] is None,(name,fraction)
    files+=['vega','moss','lux','nyx','flint','sol','rook','iris']
    for part in files:
        mesh=read(part)
        verts=[v.co.copy() for v in mesh.vertices]
        faces=[tuple(f.vertices) for f in mesh.polygons]
        tree=BVHTree.FromPolygons(verts,faces,all_triangles=True)
        assert tree.ray_cast(Vector((-38,0,z)),Vector((1,0,0)))[0] is None, (name,part,'reticle obstruction')
print('Clear center aim rays for all 22 families and 8 insignia.')
if sys.argv[-1]!='eclipse':
    for i,(name,y) in enumerate(zip(extra[8:16],[-720,-545,-357,-178,-5,159,391,686])):
        k=1.28 if i>=6 else 1
        z=15 if name in ('specter','wasp') else 0
        put(name+'_body',(0,y,z+85*k),k)
        put(name+'_core',(30*k,y,z+130*k),k)
        for s in sides:
            put(name+'_arm',(0,y+s*36*k,z+138*k),k)
            put(name+'_leg',(0,y+s*17*k,z+85*k),k)
    for name,y in zip(weapons[13:18],[-744,-366,-36,206,585]):
        put(name+'_preview',(0,y,-103),2.75,pi/2)
    frame('ForgeReview',(0,0,72),(1800,-180,218),1780,(2670,855))
else:
    # Rebuild the bosses from the actual runtime triangles and shared pivots.
    for name,y,base in [('eclipse',-108,39),('citadel',132,0)]:
        put(name+'_body',(0,y,85+base))
        put(name+'_core',(30,y,130+base))
        for s in sides:
            arm=put(name+'_arm',(0,y+s*36,138+base))
            leg=put(name+'_leg',(0,y+s*17,85+base))
            if name=='eclipse':
                arm.scale.y=s
                arm.rotation_euler.x=s*radians(12)
                leg.rotation_euler.y=radians(18)
            else:
                arm.rotation_euler.x=s*radians(-11)
                arm.rotation_euler.z=s*radians(6)
                arm.rotation_euler.y=radians(-5)
    put('dish',(-135,300,-34),.85)
    put('brazier',(0,-292,0),.76)
    for i,name in enumerate(weapons[18:]):
        y=(-305,-140,12,212)[i]
        put(name+'_preview',(0,y,-57),1.37,pi/2)
    frame('EclipseReview',(0,0,102),(1800,-180,218),751,(1970,1070))
    # First-person sightlines. Render the thermal cannon at an in-between
    # spin angle and use both new badges, alternating by weapon index.
    for ob in scene.objects:
        if ob.type=='MESH':ob.hide_render=True
    for i,name in enumerate(weapons[18:]):
        group_objects=[]
        for part in (name,name+'_mag',name+'_action','iris' if i%2 else 'rook'):
            ob=put(part,(38,-16,-20 if i==2 else -16))
            ob.scale.y=-1
            ob.rotation_euler.z=radians(4)
            if part=='cyclone_action':ob.rotation_euler.x=.38
            group_objects.append(ob)
        cam=scene.camera
        cam.location=(0,0,0)
        cam.rotation_euler=Vector((1,-.24,-.235)).to_track_quat('-Z','Y').to_euler()
        cam.data.type='PERSP'
        cam.data.lens=23
        scene.render.resolution_x=840
        scene.render.resolution_y=530
        scene.render.filepath='//'+name.title()+'-view.png'
        bpy.ops.render.render(write_still=True)
        for ob in group_objects:ob.hide_render=True
