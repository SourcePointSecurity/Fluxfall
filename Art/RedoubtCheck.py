"""Read back the exact runtime text format, budgets, attachment axes and swept bounds."""
import sys,re
sys.dont_write_bytecode=True
from RedoubtPose import *
def file_test():
    build()
    seen=set()
    costsByRig=[]
    # The positions in RedoubtArt are part of the runtime ABI.
    header=(HERE.parent/'Source/Flux/RedoubtArt.h').read_text()
    names=re.findall(r'TEXT\("(watchrig_[a-z]+)"\)',header)
    assert names==[k for row in KEYS for k in row]
    assert {k for k in names}=={p.stem for p in OUT.glob('watchrig_*.tri')}
    for i,layout in enumerate(KEYS):
        total=sections=cheap=0
        for key in layout:
            c,q=mesh(key)
            costs=np.unique(c,axis=0)
            marks=set(map(tuple,costs[costs[:,0]==255]))
            assert marks<={(255,240,255),(255,53,92)} and len(costs)<=10
            total+=len(c);sections+=1+int((255,53,92) in marks);cheap+=len(costs)
            if key in seen:continue
            seen.add(key)
            raw=(OUT/(key+'.tri')).read_bytes()
            assert 0<len(raw)<=1048576 and 0<len(q)<=9300 and len(q)==raw.count(b'\n')
            assert re.fullmatch(rb'[0-9. \n-]+',raw) and not re.search(rb'\.\d{4}',raw)
            assert np.all(np.isfinite(q)) and abs(q).max()<1024
            expect=list(tris(models[key]))
            assert len(q)==len(expect)
            expected=np.array([[a,b,c0]for _,a,c0,b in expect])
            assert np.max(abs(q-expected))<.000501,key
            assert np.array_equal(c,[list(bytes.fromhex(PALETTE[m]))for m,*_ in expect])
            norm=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]).astype('float32')
            assert np.min((norm*norm).sum(axis=1))>1e-9,key
            # Primitive solids retain consistent outward-facing winding before the UE triangle reversal.
            for label,m,v,faces in models[key]:
                a=np.array([[v[f[0]],v[f[k]],v[f[k+1]]]for f in faces for k in range(1,len(f)-1)])
                assert np.sum(np.cross(a[:,0],a[:,1])*a[:,2])>0,(key,label)
        print(CAST[i],len(set(layout)),'files',total,'faces',len(layout),'parts',sections,'sections',cheap,'basic fallback sections')
        assert total<=24000 and sections<=20
        costsByRig.append((total,sections,cheap,len(layout)))
    rigs=np.array(costsByRig)
    peak=rigs[[0,4,5]].sum(axis=0)+3*rigs[1:4].max(axis=0)
    print('Peak tris, shaded sections, fallback sections, components',peak)
    assert np.all(peak<=[72000,86,360,52])
    for i in range(1,4):
        costs=[]
        for f in [0,45,120,264]:
            costs.append(sum(len(t) for j,c,t in posed(i,f)))
        assert all(a<b for a,b in zip(costs,costs[1:])),(i,costs)
        print(CAST[i],'by rank',costs)
    print(len(seen),'models',sum((OUT/(k+'.tri')).stat().st_size for k in seen),'bytes')
def bounds(i,stress):
    peak,limits=0,{}
    local=[np.unique(mesh(n)[1].reshape((-1,3)),axis=0) for n in KEYS[i]]
    for f in range(640 if stress else 300):
        for j,(p,m,enabled) in enumerate(matrices(i,f,stress)):
            if not enabled:continue
            v=local[j]@m+p
            vals=(np.sqrt((v[:,:2]**2).sum(axis=1).max()),v[:,2].max(),-v[:,2].min())
            limits[j]=np.maximum(limits.get(j,(-np.inf,)*3),vals)
    high=np.array(list(limits.values())).max(axis=0)
    print(CAST[i],('stress' if stress else 'scene'),high.round(2))
    limit=([155,76,76,76,64,70][i],[408,206,206,206,153,132][i],0)
    bad=False
    for j,v in limits.items():
        if (v>np.array(limit)+.01).any():
            print(KEYS[i][j],v.round(2));bad=True
    return bad
if __name__=='__main__':
    file_test()
    bad=0
    for stress in (False,True):
        for i in range(6):bad+=bounds(i,stress)
    assert bad==0
