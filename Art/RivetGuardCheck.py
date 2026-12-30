"""Cross-check geometry, variant readability and the keyed Blender workbench."""
from pathlib import Path
import sys
from math import isfinite
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import RivetGuard as r
r.generate()
r.manifest(True)
rows=0
def validate(key,pal):
    global rows
    data=(r.out/(key+'.tri')).read_bytes()
    assert len(data)<=1024*1024,key
    colors={bytes.fromhex(c) for c in pal.values()}
    for line in data.splitlines():
        tokens=line.split()
        assert len(tokens)==12 and all(len(q.partition(b'.')[2])<=3 for q in tokens)
        rgb=bytes(map(int,tokens[:3]));assert rgb in colors,(key,rgb)
        coords=list(map(float,tokens[3:]))
        assert all(isfinite(x) and abs(x)<=128 for x in coords)
        normal=r.cross(r.sub(coords[3:6],coords[:3]),r.sub(coords[6:9],coords[:3]))
        assert r.dot(normal,normal)>1e-9,key
        rows+=1
poses=r.poses()
for t in r.roles:
    for tier in range(3):
        # Build per-slot histograms to check all four skins on each distance tier.
        stamps=[[] for i in range(4)]
        for slot,j in enumerate(r.p.PART[:5 if tier else 12]):
            key,seg,pal=r.source[t,tier,j]
            if slot in (0,2,4,5,6,8,10):validate(key,pal)
            lamps=0;body=set()
            for _,m,_,_ in seg:
                if m=='eye':lamps+=1
                else:body.add(m)
            assert body and (slot!=(4 if tier else 5) or lamps>0)
            if not tier and (t,j) in r.kits:
                name,added=r.kits[t,j]
                assert all(m!='eye' for _,m,_,_ in added)
                if slot!=3:validate(name,pal)
                body.update(m for _,m,_,_ in added)
            for k in range(4):
                stamps[k].extend(r.tint(t,slot,m,k,pal) for m in sorted(body))
                assert r.tint(t,slot,'eye',k,pal)==pal['eye']
                if slot in (2,4,5):assert r.tint(t,slot,'paint',k,pal)==pal['paint']
        assert len(set(map(tuple,stamps)))==4,(t,tier)
    for variant in range(4):
        yaws=[]
        for f in range(49):
            for j in range(12):
                pose=poses[t,variant,f,j]
                assert all(map(isfinite,pose)) and .6<pose[-1]<1.4
                if j==5:yaws.append(pose[4])
        assert max(yaws)-min(yaws)>2.,(t,variant)
print('PASS',len(r.roles)*4,'outfits',len(r.kits),'fittings',rows,'faces',len(poses),'animation keys')
try:import bpy
except ImportError:sys.exit(0)
bpy.ops.wm.open_mainfile(filepath=str(r.here/'RivetGuard.blend'))
s=bpy.context.scene
for i,t in enumerate(r.roles):
    for j,v in enumerate(r.variants):
        root=bpy.data.objects[r.labels[i].title()+' / '+v]
        assert len(root.children)==12
        for piece in root.children:
            assert piece.animation_data and piece.animation_data.action
            assert not piece.data.validate()
            assert len(piece.data.uv_layers)==1
for f in range(1,146,6):
    s.frame_set(f)
    for piece in s.objects:
        if piece.type!='MESH':continue
        assert all(isfinite(x) for x in piece.location)
        assert max(abs(x) for x in piece.location)<138
print('PASS Blender',len(r.roles)*48,'joints, 25 sampled poses per outfit')

