"""Validate source/readback, emitted native mounts and peak geometry on the launch plans."""
import sys, csv, re
from itertools import product
from functools import lru_cache
sys.dont_write_bytecode=True
from ConcourseOverlap import *
import ConcourseParcels as maps
src=HERE.parent/'Source'/'Flux'
maps.flux=lambda:src
gall=OUT
mounts=defaultdict(list)
kinds=list(dimensions)
amounts={}
def geometry():
    build()
    assert len(models)==30
    for name,prims in models.items():
        flags=check(prims);assert not flags,(name,flags)
        path=OUT/(name+'.tri')
        assert path.stat().st_size<131072
        data=path.read_text(encoding='ascii').splitlines()
        ref=list(relief(prims))
        assert len(data)==len(ref)<800
        _,family,u=name.split('_')
        fam=names.index(family)
        w,h=dimensions[u]
        amounts[fam,kinds.index(u)]=len(data)
        seen=set()
        for line,(m,a,b,c) in zip(data,ref):
            vals=line.split()
            assert len(vals)==12
            assert bytes(map(int,vals[:3])).hex()==colors[fam][m]
            pts=tuple(tuple(map(float,vals[j:j+3]))for j in (3,6,9))
            sig=tuple(sorted(pts));assert sig not in seen;seen.add(sig)
            for (x,y,z),p in zip(pts,(a,c,b)):
                assert max(map(abs,sub((x,-y,z),p)))<=.000501
                assert -3<=x<=18.5 and abs(y)<=w/2 and 0<=z<=h
            q,r,t=pts
            norm=cross(sub(t,q),sub(r,q))
            assert dot(norm,norm)>1e-8
            nx,ny,nz=unit(cross(sub(c,a),sub(b,a)))
            assert dot(unit(norm),(nx,-ny,nz))>.999
    print('PASS',len(models),'units,',sum(amounts.values()),'triangles')
def slots():
    for row in csv.reader((HERE/'ConcourseMounts.csv').read_text().splitlines()):
        n,b,out,k,face=map(int,row[:5]);x,y,z,w,h,d=map(float,row[5:])
        W,H=dimensions[kinds[k]]
        dx=(1,0,-1,0)[face];dy=(0,1,0,-1)[face]
        a=(x,y,z)
        p=[(x+dx*s-dy*t,y+dy*s+dx*t)for s,t in product((-2*d,18*d),(-w/2,w/2))]
        mn=(min(q[0] for q in p),min(q[1]for q in p),z)
        mx=(max(q[0] for q in p),max(q[1]for q in p),z+h)
        assert w/W>0 and h/H>0 and d>0
        for t,old,ax,l,u in mounts[n,b]:
            if min(min(q,r)-max(i,j)for q,r,i,j in zip(mx,u,mn,l))>0:
                raise AssertionError(('overlap',n,b,k,old,a,ax))
        mounts[n,b].append((out,k,a,mn,mx))
    assert sum(map(len,mounts.values()))==1018
    print('PASS no pairwise overlaps in native mounts')
def data(f):
    return (src/f).read_text(encoding='utf-8-sig')
def plans():
    conf=maps.readplans()
    for f in ('RailYard.inl','SkyYard.inl'):
        before=len(conf)
        for line in data(f).splitlines():
            r=re.findall(r'"([^"]{9})"',line)
            if len(r)==9:conf.append(''.join(r))
        assert len(conf)==before+24
    return conf
def samples(n,m):
    if n<80:
        for cfg in product(range(4),range(4),sides)if n<40 else product([0],[0],sides):
            yield list(maps.parcels(m,n,*cfg))
    elif n<128:
        yield [('Shop',1,0)]*m.count('L')
    else:
        for mir in sides:
            K=[i+j*9+4 for j in range(1,5)for i in range(-4,5)if not (
                j==1 and i*mir==2 or j==2 and abs(i)<=2 or j==3 and 0<abs(i)<=2 or j==4 and abs(i)>=3)]
            for extra in range(5):
                shops=8+extra+sum((k+n-128)%5==0 for k in K)
                yield [('Shop',1,0)]*shops+[('Terminal',int((n+n-128+s+2)%2==0),0) for s in sides]
def budgets():
    shells={k:[tuple(map(float,row.split(',')))for row in re.findall(r'\{(.+?)\}',body)]
            for k,body in re.findall('FStamp (\\w+)Set\\[\\] = \\{(.+?)\\};',data('GalleriaSites.inl'),re.S)}
    assert len(shells)==11
    families='zenith kiln haven arbour'.split()
    baseparts='pier crown bay inside rail way clerestory'.split()
    doors=[72 if v=='true' else 42 for v in re.findall(r', (true|false)\}',data('BreadcrumbSites.inl'))]
    edge={n:sum(doors[int(a):int(a)+int(b)]) for a,b,n in re.findall(r'\{(\d+), (\d+)\}, // (\w+)',data('BreadcrumbSites.inl'))}
    assert len(doors)==65 and len(edge)==13
    @lru_cache(None)
    def tri(i,k):return len((gall/f'gall_{families[i]}_{baseparts[k]}.tri').read_bytes().splitlines())
    @lru_cache(None)
    def cost(sh,i,f):
        legacy=edge[sh]+4*f*tri(i,4)
        added=sum(amounts[i,k]for _,k,*a in mounts[list(shells).index(sh),-1])
        for unit,face,x,y,z,w,h,d,inside,roof in shells[sh]:
            unit=int(unit)
            legacy+=tri(i,unit)
            if unit==2:added+=amounts[i,2]
            if unit==3:
                if sh!='Studio':added+=amounts[i,5]
                if (face==2 if sh=="Studio" else face<2):added+=amounts[i,0]-tri(i,3)
        return legacy,added,legacy+added
    rows=[]
    for d,m in enumerate(plans()+['']*10):
        vals=[]
        for scenes in samples(d,m):
            vals.append(tuple(sum(x)for x in zip(*(cost(*q)for q in scenes)))if scenes else (0,0,0))
        rail=sections=0
        if 80<=d<104:
            for symbol in m:
                if symbol in 'ABMN':
                    family=(3,1,4,0)[(d-80)//6]
                    rail+=sum(amounts[family,k] for a,k,*t in mounts[(d-80)%6,int(symbol in 'MN')])
                    sections+=2
        rows.append((d,len(vals),*map(max,zip(*vals)),rail,sections))
    assert len(rows)==138
    for bounds in ((0,40),(40,80),(80,104),(104,128),(128,138)):
        subset=rows[slice(*bounds)]
        print('plans',bounds,'max base, delta, total, additional rail faces, rail sections',list(map(max,list(zip(*subset))[2:])))
    print('PASS',sum(row[1]for row in rows),'layouts. Largest',max(rows,key=lambda v:v[4]+v[5]))
    assert max(r[4] for r in rows)<=100000
    assert max(r[5] for r in rows)<44000
    import os
    report=type(HERE)(os.environ.get('FLUX_ART_REPORT',str(HERE)))
    with (report/'ConcourseCost.csv').open('w',newline='')as out:
        w=csv.writer(out);w.writerow('plan samples base added result additional_station_triangles station_sections'.split())
        w.writerows(rows)
if __name__=='__main__':geometry();slots();budgets()

