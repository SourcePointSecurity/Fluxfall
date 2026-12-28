"""Inspect a reopened, saved studio against the native transforms."""
from pathlib import Path
from mathutils import Matrix
from math import radians
import bpy,csv,sys,zlib,hashlib,runpy,json,io
from tempfile import TemporaryDirectory
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(here/"Roost.blend"))
sc=bpy.context.scene
assert 'Start here · Roost' in bpy.data.texts
assert sc.frame_end==241 and sc.render.film_transparent
assert sc.camera.name=='Nori / Portrait'
assert sc.render.resolution_x==sc.render.resolution_y==768
for group in bpy.data.collections:
    if group.name.startswith(('Surface /','Distance /')):group.hide_viewport=False
assert len([o for o in bpy.data.objects if o.type=='MESH'])==70
rows=list(csv.DictReader(io.StringIO(zlib.decompress((here/'Rig.z').read_bytes()).decode('utf8'))))
def pose(row):
    get=lambda k:float(row[k])
    rot=lambda k,axis,sign:Matrix.Rotation(radians(sign*get(k)),4,axis)
    body=rot('slope','Y',-1)@rot('bank','X',-1)
    local=Matrix.Translation([get(key) for key in 'xyz'])
    local=local@rot('yaw','Z',1)@rot('pitch','Y',-1)@rot('roll','X',-1)
    local=local@Matrix.Diagonal([get('s'+key) for key in 'xyz']+[1.])
    return body,local
count=0
error=0.
for frame in range(1,242):
    sc.frame_set(frame)
    bpy.context.view_layer.update()
    poses={}
    for row in rows:
        if frame!=int(row['frame']):continue
        species=int(row['species'])
        key=row['key']
        y=0 if species==3 else 444
        parent=int(row['parent'])
        i=int(row['joint'])
        body,local=pose(row)
        if parent<0:
            root=Matrix.Translation((0,y,0))@Matrix.Diagonal((1.,-1.,1.,1.))
            W=root@body@local
        else:W=poses[species,parent]@local
        poses[species,i]=W
        kind='nori' if species==3 else 'cirrus'
        for suffix in ('','_lo'):
            mesh=bpy.data.objects['skypet_'+kind+'_'+key+suffix]
            delta=max(abs(a-b) for u,v in zip(mesh.matrix_world,W) for a,b in zip(u,v))
            if delta>.001:
                print(mesh.name,row,'Expect',W,'Actual',mesh.matrix_world,'Rot',mesh.parent.rotation_euler)
                raise AssertionError((mesh.name,frame,delta))
            error=max(error,delta)
            channel=int(row['channel'])
            if channel>=0:assert abs(mesh.color[3]-.5*float(row['eyes' if not channel else 'signal']))<.001
            count+=1
msg=f'PASS {count} studio mesh transforms, max matrix difference {error:.7f}, 70 meshes, 241 frames'
print(msg)

assert count==16870
with TemporaryDirectory(prefix='flux-roost-') as work:
    out=Path(work)
    sys.argv=['blender','--','export','--out',str(out)]
    try:runpy.run_path(str(here/'Build.py'),run_name='__main__')
    except SystemExit as e:
        if e.code:raise
    records=json.loads((out/'Catalog.json').read_bytes())
    assert records==json.loads((here/'Catalog.json').read_bytes()) and len(records)==70
    for r in records:
        name=r['model']+'.tri'
        b=(out/'Models'/name).read_bytes()
        assert b==(here.parents[1]/'Content/Models'/name).read_bytes(),name
        assert hashlib.sha256(b).hexdigest()==r['sha256']
        assert b.count(b'\n')==r['triangles']
    print('PASS Roost reproduced all 70 geometry files from source')
