"""Open the saved artist file and compare every frame to native solver output."""
from pathlib import Path
from math import radians
from mathutils import Matrix
import csv,json,sys,bpy,bmesh,zlib,hashlib,io
import numpy as np
here=Path(__file__).resolve().parent
home=here.parent
models=home/'Runtime/Content/Models'
art=home/'Art/Atlas'
text=(home/'Runtime/Source/Flux/AtlasCatalog.h').read_text('utf8')
parts=json.loads((art/'Catalog.json').read_text('ascii'))
tape=zlib.decompress((art/'Motion.z').read_bytes())
assert tape==(here/'Motion.csv').read_bytes()
rows={}
for row in csv.DictReader(io.StringIO(tape.decode('ascii'))):
    rows[tuple(int(row[k]) for k in ('c','frame','j'))]=row
def local(row):
    pos=Matrix.Translation(tuple(float(row[k]) for k in 'xyz'))
    rot=lambda axis,s,name:Matrix.Rotation(radians(s*float(row[name])),4,axis)
    return pos@rot('Z',1,'yaw')@rot('Y',-1,'pitch')@rot('X',-1,'roll')
def solid(obj,info):
    path=models/(info['name']+'.tri')
    data=path.read_bytes()
    assert hashlib.sha256(data).hexdigest()==info['sha256']
    assert len(data)==info['bytes']
    bm=bmesh.new();bm.from_mesh(obj.data)
    assert len(bm.faces)==info['faces'] and all(e.is_manifold for e in bm.edges)
    assert bm.calc_volume(signed=True)>0
    bm.free()
    pts=np.asarray([tuple(p.co) for p in obj.data.vertices])
    tri=np.asarray([tuple(t.vertices) for t in obj.data.polygons],dtype='i4')
    q=pts[tri]*4.
    target=np.loadtxt(path)[:,3:].reshape((-1,3,3))[:,[0,2,1]]
    assert q.shape==target.shape
    assert np.max(np.abs(q-target))<.00056,(info['name'],np.max(np.abs(q-target)))
def table(label):
    return json.loads('['+text.split(label+'[]={\n')[1].split('\n};')[0].replace('{','[').replace('}',']').rstrip(',')+']')
def atmosphere(obj,name):
    data=obj.data
    guides=np.asarray(table('Edges'))
    field=table(name+'Air')
    alluv=np.zeros((len(data.vertices),4))
    expected=np.zeros_like(alluv)
    tint=np.zeros_like(alluv)
    for i,p in enumerate(data.loops):
        alluv[p.vertex_index]=tuple(data.uv_layers['Across'].data[i].uv)+tuple(data.uv_layers['Design'].data[i].uv)
    colors=np.array([tuple(p.color) for p in data.color_attributes['Density'].data])
    pts=[];faces=[]
    for first,count,cols,kind,phase,r,g,b,opacity,cross in field:
        for j,(centre,span,bow) in enumerate(guides[first:first+count]):
            for k in range(cols+1):
                i=len(pts);w=j/(count-1);u=k/cols;x=u*2.-1.
                pts.append(centre+x*span+(1.-x*x)*bow)
                expected[i]=((w,u) if cross else (u,w))+(kind,phase)
                tint[i]=r,g,b,0 if kind==4 and k==0 else opacity
                if k and j:
                    a=i-2-cols
                    faces.extend([(a,a+1,i),(a,i,i-1)])
    q=np.array([tuple(v.co) for v in data.vertices])
    assert max(np.max(abs(q-pts)),np.max(abs(alluv-expected)))<.0017,name
    assert np.max(abs(tint-colors*255.))<.53,name
    assert faces==[tuple(f.vertices) for f in data.polygons]
    assert obj.visible_shadow==False and not obj.hide_render
    return len(faces)
assert len(bpy.data.scenes)==3
assert 'Atlas   /   Start here' in bpy.data.texts
assert len(bpy.data.libraries)==0
assert not [im for im in bpy.data.images if im.source=='FILE' and im.filepath]
assert sum(it.name.startswith('Atmosphere · ') for it in bpy.data.materials)==5
worst=0.;count=0
for c in (1,2,3):
    group=parts[str(c)]
    name=group['name']
    sc=next(sc for sc in bpy.data.scenes if sc.name.startswith(name))
    bpy.context.window.scene=sc
    assert sc.frame_start==1 and sc.frame_end==1297 and sc.render.fps==12
    assert sc.camera and sc.camera.name.startswith(name+'   /   Approach')
    assert sum(1 for o in sc.objects if o.type=='CAMERA')==len(sc.timeline_markers)==5
    anchor=sc.objects[name+'   /   anchor']
    air=sc.objects[name+'   /   atmospheric surfaces']
    meshes=[sc.objects[item['name']] for item in group['parts']]
    for obj,info in zip(meshes,group['parts']):
        assert obj.parent==anchor
        solid(obj,info)
    tris=atmosphere(air,name)
    mirror=Matrix.Diagonal((1.,-1.,1.,1.))
    for frame in range(1,1298):
        sc.frame_set(frame)
        base=rows[c,frame,-1]
        x=mirror@local(base)@Matrix.Scale(float(base['extent']),4)
        energy=float(base['energy'])
        assert abs(air.color[3]-energy)<.0001 and abs(air.color[0]-float(base['t'])/108.)<.0001,(name,frame)
        assert max(abs(meshes[0].color[i]*3.-float(base[k])) for i,k in enumerate(['r','g','b']))<.0001
        for slot,obj in enumerate([anchor]+meshes):
            expected=x@local(rows[c,frame,slot-1]) if slot else x
            err=float(np.max(np.abs(np.asarray(expected)-np.asarray(obj.matrix_world))))
            assert err<.002,(name,frame,slot,err,obj.matrix_world,expected)
            worst=max(worst,err);count+=1
    print(name,'studio: 1297 frames,',len(meshes),'solids and',tris,'air faces verified',flush=True)
assert count==15564
print('PASS saved studio',count,'transforms, max matrix residual',worst,flush=True)
