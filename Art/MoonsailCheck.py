"""Offline verification of both tier manifests, geometry and motion cache."""
from MoonsailPoses import *
from collections import Counter
import re

def validate(n,primitives):
    path=OUT/(n+'.tri')
    body=path.read_bytes()
    assert 0<len(body)<1024*1024 and body.endswith(b'\n')
    tokens=body.split()
    assert all(re.fullmatch(rb'-?\d+(?:\.\d{1,3})?',t) for t in tokens)
    q,c=mesh(n)
    assert 0<len(q)<=9300 and len(tokens)==len(q)*12
    assert np.max(np.abs(q))<=220,n
    expected=np.array([list(bytes.fromhex(colors()[k]))+list(a+d+b)for k,a,b,d in tris(primitives)])
    assert np.array_equal(c,expected[:,:3])
    assert np.max(np.abs(q.reshape(-1,9)-expected[:,3:]))<=.0005001
    m=q.astype(np.float32)
    areas=np.cross(m[:,1]-m[:,0],m[:,2]-m[:,0])
    minimum=np.linalg.norm(areas,axis=1).min()
    assert minimum**2>=1e-9,n
    assert all(i[0]<255 or list(i)in([255,240,255],[255,53,92])for i in c)
    offset=0
    for name,k,vs,faces in primitives:
        edges=Counter((f[j-1],f[j])for f in faces for j in range(len(f)))
        assert all(c0==1 and edges[b,a]==1 for (a,b),c0 in edges.items()),(n,name)
        size=sum(len(f)-2 for f in faces)
        a,b,d=q[offset:offset+size].transpose((1,0,2))
        assert np.sum(a*np.cross(b,d))>0,(n,name,'orientation')
        offset+=size
    assert offset==len(q)
    return minimum

def check():
    build()
    manifest=(SRC/'MoonsailParts.inl').read_text()
    keys={n:int(v) for n,v in re.findall(r'TEXT\("(\w+)"\),(\d+)',manifest)}
    assert set(keys)==set(models)=={x.stem for x in OUT.glob('moonsail_*.tri')}
    least=min(validate(n,primitives)for n,primitives in models.items())
    print('Unique',len(keys),'meshes',sum(len(x)for x in models.values()),'closed solids. Smallest triangle double-area %.6f cm2'%least)
    tables=re.findall(r'\{([0-9,]+)\}',manifest)
    assert len(tables)==2
    for tier,ids in enumerate(tables):
        names=[list(keys)[int(x)] for x in ids.split(',')]
        assert names==[tag(j,bool(tier)) for j in range(len(joints))]
        budget=0;lit=Counter()
        for j,n in enumerate(names):
            q,c=mesh(n)
            budget+=len(q)
            assert len(q)==keys[n]
            moving=np.all(c==[255,53,92],axis=1)
            assert moving.any()==(light(j)>=0) and not moving.all()
            if moving.any():lit[light(j)]+=1
        assert lit==Counter([0,1,2,3,3,4,4,5])
        assert 1<budget<=(40500,8100)[tier]
        print('LOD',tier,'active triangles',budget,'sections',len(names)+sum(lit.values()))
    assert set(poses())==set(range(865))
    for t,(meta,levels,pose,ports) in poses().items():
        assert np.isfinite(np.concatenate((meta,levels,pose.flatten(),ports.flatten()))).all()
        assert (pose[:,6]>0).all() and (levels>=0).all()
        if 0<=meta[0]<=2:assert np.linalg.norm(ports[0]-[63,0,220])<=.0001
        for slot,j in enumerate((1,17,18)):
            assert np.linalg.norm(ports[slot]-pose[j,:3])<.002
            if slot:assert np.linalg.norm(ports[slot+5]-deform(matrix(pose[j]),np.array([22.,0.,0.])))<.003
    print('PASS geometry, masks, manifest and',len(poses()),'motion frames')
if __name__=='__main__':check()
