"""Read back the exact runtime text format, budgets, attachment axes and swept bounds."""
import sys,re
sys.dont_write_bytecode=True
from SummitPose import *
def file_test():
    build()
    seen=set()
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
            assert np.array_equal(c,[list(bytes.fromhex(PALETTE[i][m]))for m,*_ in expect])
            norm=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]).astype('float32')
            assert np.min((norm*norm).sum(axis=1))>1e-9,key
            # Primitive solids retain consistent outward-facing winding before the UE triangle reversal.
            for label,m,v,faces in models[key]:
                a=np.array([[v[f[0]],v[f[k]],v[f[k+1]]]for f in faces for k in range(1,len(f)-1)])
                assert np.sum(np.cross(a[:,0],a[:,1])*a[:,2])>0,(key,label)
        print(CAST[i],len(set(layout)),'files',total,'faces',len(layout),'parts',sections,'sections',cheap,'basic fallback sections')
        assert total<=40000 and sections<=36
    print(len(seen),'models',sum((OUT/(k+'.tri')).stat().st_size for k in seen),'bytes')
def sweep(i):
    # Simplify each triangle soup to unique vertices before per-frame bounds.
    local=[np.unique(mesh(n)[1].reshape((-1,3)),axis=0) for n in KEYS[i]]
    bounds=[];peaks=[];contact=[];gaps=[]
    for f in range(360):
        pose=samples()[i,f][1]
        points=[q@matrix(r,size)+p for q,(p,r,size,_)in zip(local,pose)]
        v=np.concatenate(points)
        bounds.extend((v.min(axis=0),v.max(axis=0)))
        if i in (0,1):contact.append(min(points[j][:,2].min() for j in ((11,14) if i==0 else (9,10,11,12))))
        for j,w in enumerate(points):peaks.append(((w[:,:2]**2).sum(axis=1).max(),j,f))
        if i==1:
            for j,s in enumerate(sides):
                pad=points[15+j]
                wheel=points[10+2*j]
                gaps.append((pad[:,1]*s).min()-(wheel[:,1]*s).max())
    r,slot,frame=max(peaks)
    print(CAST[i],'XYZ',np.min(bounds,axis=0).round(2),np.max(bounds,axis=0).round(2),
        'peak radius %.1f'%sqrt(r),slot,frame,'sole gap',(min(contact),max(contact))if contact else None,'ram-wheel gap',min(gaps) if gaps else None)
    if '--strict'in sys.argv:
        low,high=np.min(bounds,axis=0),np.max(bounds,axis=0)
        assert low[2]>=-.05 and high[2]<=440
        assert max(abs(low[1]),abs(high[1]))<=236
        if contact:assert max(contact)<1
        if gaps:assert min(gaps)>1
if __name__=='__main__':
    file_test()
    for i in range(3):sweep(i)
