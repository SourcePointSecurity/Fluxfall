"""Read back the exact runtime text format, budgets, attachment axes and swept bounds."""
import sys,re
sys.dont_write_bytecode=True
from CustodianPose import *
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
        assert total<=28500 and sections<=38
    print(len(seen),'models',sum((OUT/(k+'.tri')).stat().st_size for k in seen),'bytes')
def sweep(i):
    # Simplify each triangle soup to unique vertices before per-frame bounds.
    local=[np.unique(mesh(n)[1].reshape((-1,3)),axis=0) for n in KEYS[i]]
    bounds=[];peaks=[];contact=[];gaps=[]
    for f in range(360):
        pose=samples()[i,f][1]
        points=[q@matrix(r,size)+p for q,(p,r,size,_)in zip(local,pose)]
        v=np.concatenate(points)
        bounds.append((v[:,2].min(),v[:,2].max(),np.linalg.norm(v[:,:2],axis=1).max()))
    lo=min(row[0] for row in bounds)
    peak=max(row[1]for row in bounds)
    radius=max(row[2]for row in bounds)
    print(CAST[i],'limits floor / Z / radius',round(lo,2),round(peak,2),round(radius,2))
    assert lo>=-.01 and peak<745 and radius<530
def stress():
    path=HERE.parent/'QA/CustodianStress.txt'
    count=0
    p=np.loadtxt(path)
    for i in range(3):
        local=[np.unique(mesh(n)[1].reshape((-1,3)),axis=0)for n in KEYS[i]]
        rows=p[p[:,0]==i,9:].reshape((-1,32,4,3))
        high,reach=0,0
        for j,q in enumerate(local):
            opt=rows[:,j]
            mats=np.array([matrix(r,size) for _,r,size,_ in opt])
            bottom=1e8
            for a in range(0,len(opt),58):
                points=q@mats[a:a+58]+opt[a:a+58,None,0,:]
                bottom=min(bottom,points[:,:,2].min())
                high=max(high,points[:,:,2].max())
                reach=max(reach,np.max((points[:,:,:2]**2).sum(axis=-1)))
            assert bottom>=-.005,(i,j,bottom)
        count+=len(rows)
        print(CAST[i],len(rows),'impact stress samples. Peak',round(high,2),'reach',round(sqrt(reach),2))
        assert high<745 and reach<530**2,(i,high,sqrt(reach))
    assert count==9576,count
if __name__=='__main__':
    file_test()
    for k in range(3):sweep(k)
    if '--stress' in sys.argv:stress()
