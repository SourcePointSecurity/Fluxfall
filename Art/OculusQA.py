"""Independent study of coverage, old sight removal, occlusion and seating.
Run on desktop Python with NumPy, not in the Unreal console.
"""
from OculusFit import db,travel,read,radius,src,group,family,math,np,Assembly
from OculusData import rows,layout,asset,radial,aimed,hip,fov
from OculusStudy import rotation
from OculusTrim import select,clusters,cuts,comp
import OculusGlass as design
from collections import defaultdict
import re,struct,sys
def inspect_meshes():
    for key,obj in design.build().items():
        a=np.fromstring(asset('optic_'+key).read_bytes(),sep=' ').reshape(-1,12)
        expect=np.array([list(bytes.fromhex(design.palette[m]))+sum(map(list,t),[])for m,t in design.faces(obj)])
        assert np.array_equal(a,expect) and np.isfinite(a).all() and abs(a[:,3:]).max()<=6
        assert asset('optic_'+key).stat().st_size<1024*1024
        t=np.float32(a[:,3:]).reshape(-1,3,3)
        n=np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])
        assert np.min(np.sum(n*n,axis=1))>1.e-15
        print(key,len(a),'verified faces')
def verify_trim(j,table,spans):
    name=rows[j][0]
    raw,missing,_=select(j)
    line=table[j]
    count,hexd,start,steps,mobile=line.split('{')[1].split('}')[0].split(',')
    assert (mobile=='true')==(comp(j)=='action') and int(count)==len(raw)
    groups=defaultdict(list)
    for i,k in enumerate(np.int32(raw[:,:3])):groups[tuple(k)].append(i)
    mask=np.zeros(len(raw),bool)
    for start,end in spans[int(start):int(start)+int(steps)]:
        assert 0<=start<end<=len(raw)and not mask[start:end].any()
        mask[start:end]=True
    fnv=2166136261
    order=[]
    for ids in groups.values():
        fnv=((fnv^(3*len(ids)))*16777619)&0xffffffff
        points=np.asarray(raw[ids,3:],dtype='<f4').tobytes()
        for val, in struct.iter_unpack('<I',points):
            if val==0x80000000:val=0
            fnv=((fnv^val)*16777619)&0xffffffff
        order.extend(ids)
    assert fnv==int(hexd.rstrip('u'),16),(j,'section key')
    assert missing.any()and np.array_equal(missing[order],mask),(j,'section spans')
    preview=asset(name+'_preview').read_bytes()
    assert len(preview.splitlines())-len(read(name+'_preview'))==missing.sum()
    # Detect ornaments which lost their only parent during sight replacement.
    # Group rigid islands by contact boxes including tiny authored trim gaps.
    t=raw[:,3:].reshape(-1,3,3)
    bounds=[]
    for ids in clusters(t):
        assert np.all(missing[ids]==missing[ids[0]])
        p=t[ids].reshape(-1,3)
        bounds.append((p.min(axis=0),p.max(axis=0),missing[ids[0]]))
    lo=np.array([s[0]for s in bounds]);hi=np.array([s[1]for s in bounds])
    off=np.array([s[2]for s in bounds])
    todo=set(np.flatnonzero(~off))
    lost=[]
    while todo:
        current=todo.pop();stack=[current];parts=[current];was=False
        while stack:
            i=stack.pop()
            overlap=np.all((lo<=hi[i]+.09)&(hi>=lo[i]-.09),axis=1)
            was|=bool((overlap&off).any())
            peers=todo.intersection(np.flatnonzero(overlap))
            todo.difference_update(peers)
            stack.extend(peers);parts.extend(peers)
        # A full receiver extends below the remove window. A disconnected
        # ornament that touched a sight above the deck has no such path.
        if was and lo[parts,2].min()>cuts[j][2]-.15:
            lost.append((name,lo[parts].min(axis=0),hi[parts].max(axis=0)))
    return lost,int(missing.sum())
def assess():
    inspect_meshes()
    text=(src/'OpticCuts.inl').read_text()
    spans=[(int(a),int(b))for a,b in re.findall(r'\{(\d+),(\d+)\}',text)]
    table=text.split('CutList[]={\n')[1].split('};')[0].splitlines()
    assert len(table)==len(rows)==62
    orphan=[];removed=0;decks=[];clearance=[];shifts=[];ratios=defaultdict(list);depth=[];field=[];chord=[]
    shapes={}
    for i,(name,x,z,sill,width,kind,options)in enumerate(rows):
        assert name==db[i][0] and kind==group(family(i))
        if i in cuts:
            issues,count=verify_trim(i,table,spans)
            orphan.extend(issues)
            removed+=count
        a=Assembly(i)
        shifts.append((z-db[i][2],name))
        floor=read(name+('_action'if a.moving else '_frame'))
        a.x=x
        old=a.sweeps
        a.sweeps=[(floor,0,0,floor.min(axis=1),floor.max(axis=1))]
        peak=a.roof(.64*width,.8*width,0)
        decks.append((sill-peak,name))
        a.sweeps=old
        interior=radius(a.visible,z)
        for p in range(5):
            ratio=radial(i,p)
            ratios[kind].append(ratio)
            parts=[]
            for key,t,s in layout(i,p):
                if key not in shapes:shapes[key]=read(key)
                parts.append(shapes[key]*s+t)
            window=np.concatenate(parts)
            glass=radius(window,z)
            assert glass>=ratio,(i,p,glass,ratio)
            assert interior>=ratio,(i,p,'gun intrusion')
            clearance.append((min(interior,glass)/ratio,i,p))
            # The receiver carries the optical center with one fixed axis.
            # Include the physical shoe and both ends of slide travel.
            limits=window.min(axis=(0,1)),window.max(axis=(0,1))
            for run in (0,a.shift):
                xmin=limits[0][0]+38-run
                depth.append((xmin,i,p))
                for q in (0.,.2,.5,.8,1.):
                    pos=(1-q)*np.array(hip(i))+q*np.array(aimed(i))
                    ypr=rotation(0,-4*(1-q),0)
                    corners=np.array([[X-run,Y,Z]for X in (limits[0][0],limits[1][0])for Y in (limits[0][1],limits[1][1])for Z in (limits[0][2],limits[1][2])])
                    d=(corners@ypr+pos)[:,0].min()
                    depth.append((d,i,p))
            for aspect in (1.25,4/3,16/9,2.,2.5):
                for power in (1.,(1.25,1.45,1.65)[kind]):
                    slope=math.tan(math.radians(.5*fov(i)))/power
                    coverage=aspect*ratio/slope
                    field.append((coverage,i,p))
                    assert 0<coverage<1.
            # Require a center-connected base on the optical body itself.
            shape=parts[-1]
            foot=shape[shape[:,:,2].min(axis=1)<shape[:,:,2].min()+.024]
            low=foot.min(axis=(0,1));high=foot.max(axis=(0,1))
            chord.append((min(high[0]-x+1.31*width,x+1.31*width-low[0],high[1]+width,width-low[1]),i,p))
    print(len(cuts),'validated section masks;',removed,'hidden faces;',len(orphan),'orphan candidates')
    for issue in orphan[:15]:print('Review orphan',issue)
    print('Seat deviations',sorted(decks)[:3],sorted(decks)[-3:])
    print('Sight axis shifts',min(shifts),max(shifts),'cm; worst floor contact chord',min(chord))
    print('Maximum error envelope across 290 fittings and 2900 aspect/power views')
    print('Nearest glass',min(depth),'cm. Minimum angular clearance',min(clearance))
    for k in sorted(ratios):print('Group',k,'radius slopes',min(ratios[k]),max(ratios[k]))
    print('Projected viewport-height fractions',min(field),max(field))
    assert min(depth)[0]>8. and min(clearance)[0]>=1. and min(chord)[0]>0.
    assert max(decks)[0]<.25 and not orphan
if __name__=='__main__':assess()

