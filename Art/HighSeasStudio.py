"""Build the editable High Seas 3D medal and cast-die catalog in Blender 5.3.
Run HighSeasForge.py first. Only the 24 new pins and 72 new glyphs are exported.
"""
import bpy,bmesh,json,math
from pathlib import Path
from mathutils import Vector,Matrix

ROOT=Path(__file__).resolve().parents[1]
DATA=json.loads((ROOT/'Saved/HighSeas/dies.json').read_text(encoding='ascii'))
assert len(DATA)==96 and sum(d['pin'] for d in DATA)==24
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.render.threads_mode='FIXED'
scene.render.threads=3
scene.world=bpy.data.worlds.new('Harbor evening')
scene.world.color=(.008,.017,.035)
MATS={}
def finish(rgb,label):
    c=tuple(rgb)
    if c not in MATS:
        mat=bpy.data.materials.new(label)
        mat['rgb']=list(c)
        mat.diffuse_color=[(q/255.)**2.2 for q in ((88,229,255) if c==(255,53,92) else c)]+[1.]
        mat.metallic=.44
        mat.roughness=.29
        MATS[c]=mat
    return MATS[c]

def blank(target):
    graph=bmesh.new()
    def stamp(x,y,z,width,start,end,quality,color):
        obj=bmesh.ops.create_cone(graph,cap_ends=True,cap_tris=False,segments=quality,
                                  radius1=start,radius2=end,depth=width)
        verts=obj['verts']
        bmesh.ops.rotate(graph,verts=verts,matrix=Matrix.Rotation(math.pi/2,3,'Y'),cent=(0,0,0))
        bmesh.ops.translate(graph,verts=verts,vec=(x,y,z))
        for v in verts:
            for face in v.link_faces:face.material_index=color
    # Narrow nickel shoulders and an octagonal press-fit back keyed to the podium.
    box=bmesh.ops.create_cube(graph,size=1)
    for v in box['verts']:
        v.co.x=v.co.x*6.1-3.08
        v.co.y*=7.89
        v.co.z=v.co.z*3.67-.89
    bmesh.ops.bevel(graph,geom=list(graph.edges),offset=.31,segments=1,affect='EDGES')
    for f in graph.faces:f.material_index=1
    stamp(-.37,0,0,1.08,4.63,5.59,32,2)
    stamp(.232,0,0,.325,5.61,5.5,32,6)
    stamp(.415,0,0,.139,5.43,5.26,32,4)
    stamp(.55,0,0,.15,5.17,5.09,32,3)
    stamp(.666,0,0,.166,5.024,4.99,32,1)
    for side in (-1,1):
        stamp(.767,side*4.78,0,.067,.128,.128,8,7)
    bmesh.ops.recalc_face_normals(graph,faces=list(graph.faces))
    graph.to_mesh(target)
    graph.free()
    target.validate()
    target.update()

def relief(target,pieces):
    points,faces,mats=[],[],[]
    for vertices,triangles in pieces:
        offset=len(points)
        points.extend((x,-y,z) for x,y,z in vertices)
        for c,a,b,d in triangles:
            mats.append(c)
            faces.append((d+offset,b+offset,a+offset))
    target.from_pydata(points,[],faces)
    for face,k in zip(target.polygons,mats):
        face.material_index=k
    target.validate()
    target.update()

def make(i,d):
    key=d['key']
    name=d['title']
    c=bpy.data.collections.new(f'{key}   {name}')
    scene.collection.children.link(c)
    pin=d['pin']
    idx=i if pin else i-24
    pos=(0,(idx%12-5.5)*38,(4.7-idx//12)*38) if pin else (0,(idx%12-5.5)*38,(2.6-idx//12)*38)
    ref=bpy.data.objects.new(key,None)
    c.objects.link(ref)
    ref.location=pos
    ref.empty_display_type='CIRCLE'
    ref.empty_display_size=.42
    ref['ID']=idx+(96 if pin else 288)
    ref['fluxfall']=key
    if pin:ref.scale=(2.5,2.5,2.5)
    mats=[finish(color,name+' / '+str(j)) for j,color in enumerate(d['palette'])]
    lines=[]
    for bottom in ([True,False] if pin else [False]):
        mesh=bpy.data.meshes.new(name+(' inset' if bottom else ' enamel'))
        for mat in mats:mesh.materials.append(mat)
        if bottom:blank(mesh)
        else:relief(mesh,d['plates'])
        obj=bpy.data.objects.new(mesh.name,mesh)
        c.objects.link(obj)
        obj.parent=ref
        def vertex(v):
            q=mesh.vertices[v].co
            return (round(q.x,5),round(-q.y,5),round(q.z,5))
        if bottom:
            # The bevel and all the stamped cylinders have convex faces.
            # BMesh may enumerate those faces in a different order across
            # launches. Choose the same fan origin on each one each time.
            stock=[]
            for face in mesh.polygons:
                points=[vertex(v) for v in face.vertices]
                k=points.index(min(points))
                points=points[k:]+points[:k]
                for j in range(1,len(points)-1):
                    stock.append((face.material_index,[points[0],points[j],points[j+1]]))
            stock.sort()
        else:
            mesh.calc_loop_triangles()
            stock=[(t.material_index,[vertex(v) for v in t.vertices]) for t in mesh.loop_triangles]
        for material,coords in stock:
            rgb=tuple(mesh.materials[material]['rgb'])
            a,b,z=map(Vector,coords)
            if (b-a).cross(z-a).length<.00015:continue
            # Pins follow Wardrobe's floating-point model format. Skill marks
            # go through EscortMetal and RailArt's stricter fixed-point reader.
            digits=5 if pin else 3
            values=[f'{v:.{digits}f}' for point in coords for v in point]
            if not pin:
                a,b,z=(Vector(tuple(map(float,values[i:i+3]))) for i in (0,3,6))
                assert (b-a).cross(z-a).length_squared>=1.e-9,(key,values)
                assert rgb[0]!=255 or rgb in ((255,53,92),(255,240,255)),(key,rgb)
            lines.append('%d %d %d '%rgb+' '.join(values))
    assert 75<len(lines)<5200,(key,len(lines))
    if not pin:assert any(x.startswith('255 53 92 ') for x in lines),key
    (ROOT/'Content/Models'/(key+'.tri')).write_text('\n'.join(lines)+'\n',encoding='ascii',newline='\n')
    return len(lines)

counts=[make(i,d) for i,d in enumerate(DATA)]
pins=counts[:24]
header='// Pin faces from Art/HighSeasStudio.py.\n'
for j in (0,12):
    header+='  '+','.join(map(str,pins[j:j+12]))+',\n'
pin_file=ROOT/'Source/Flux/VocationSeasPins.inl'
if not pin_file.exists() or pin_file.read_text()!=header:
    pin_file.write_text(header,encoding='ascii',newline='\n')
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        view=area.spaces.active
        view.shading.color_type='MATERIAL'
        view.shading.show_cavity=True
        view.overlay.show_overlays=False
        view.region_3d.view_distance=458.
        view.region_3d.view_location=(0,0,40)
        view.region_3d.view_rotation=Vector((-1,0,0)).to_track_quat('-Z','Y')
        view.region_3d.view_perspective='ORTHO'
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Art/HighSeas.blend'),compress=True)
print(f'High Seas Blender PASS   {len(counts)} pieces   {sum(counts)} faces   {min(counts)} to {max(counts)} per asset')
