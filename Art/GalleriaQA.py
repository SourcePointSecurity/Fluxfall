
"""Portable unit, visibility, opening and district coverage audit against the actual parcel tables."""
from GalleriaLayout import *
from GalleriaPlanes import check
from functools import lru_cache
from collections import Counter
import re
from statistics import mean
from itertools import product
def flux():
    for parent in HERE.parents:
        for p in (parent/'Source'/'Flux',parent/'Lodestar'/'Base'/'Source'/'Flux'):
            if (p/'Arena.cpp').exists():return p
    raise RuntimeError('Arena.cpp not found')
def readplans():
    allmaps=[]
    for f,n in zip(['Arena.cpp','RelayYard.inl','UndertowYard.inl','LongreachYard.inl','WhitecapYard.inl'],[40,4,8,12,16]):
        body=(flux()/f).read_text(encoding='utf-8-sig')
        m=re.findall(r'\{\s*("[^"]{9}"(?:\s*,\s*"[^"]{9}"){8})\s*\}',body)
        assert len(m)==n,(f,len(m),n)
        allmaps.extend(''.join(re.findall('"([^"]+)"',row)) for row in m)
    return allmaps
@lru_cache(None)
def raw(i,k):
    name=filename(i,types[k])
    result=[]
    for line in (OUT/(name+'.tri')).read_text().splitlines():
        values=line.split()
        assert len(values)==12
        c=bytes(map(int,values[:3])).hex()
        assert c in colors(i).values()
        xyz=list(map(float,values[3:]))
        result.append((c,*(tuple(xyz[j:j+3]) for j in [0,3,6])))
    return result
def geometry():
    build()
    assert len(models)==28
    for name,v in models.items():
        i=themeof(name);k=types.index(name.split('_')[2]);w,h=size[k]
        rows=raw(i,k)
        assert 10<len(rows)<768 and len(rows)==len(list(relief(v)))
        assert not check(v)
        faces=set()
        for (c,a,b,d),(tag,*points) in zip(rows,relief(v)):
            ident=tuple(sorted([a,b,d]))
            assert ident not in faces,(name,a);faces.add(ident)
            assert c==colors(i)[tag]
            normal=cross(sub(d,a),sub(b,a))
            assert dot(normal,normal)>1e-8
            for p,q in zip((a,b,d),points):
                x,y,z=p
                assert -4<=x<=26 and abs(y)<=w/2 and 0<=z<=h
                assert max(map(abs,sub(p,q)))<.00051
    print('Source and export triangles',sum(len(list(tris(p)))for p in models.values()),sum(len(raw(i,k))for i,k in product(range(4),range(7))))
def region(d):
    return ([0,1,3,2,0,1,2,3][d%8] if d<36 else [0,1,3,2,0,1,2,3][d-36] if d<44 else
        [2,0,3,1][(d-44)//2] if d<52 else [3,1,0][(d-52)//4] if d<64 else [1,2,1,3][(d-64)//4])
def parcels(m,d,climate,turn,flip):
    bank=passage=False
    for lot,r in enumerate(m):
        x,y=lot%9-4,(lot//9-4)*flip
        major=region(d)
        if d<40:
            if r=='M':
                if d<32:yield 'Atrium',major,0
                if d>=36:yield 'Drift',major,0
                continue
            for j in range(turn):x,y=-y,x
            if (x,y)==(1,0):continue
            if r=='C':
                if not bank:r='V'
                elif not passage:r='T'
            if r=='V':bank=True
            if r=='T':passage=True;yield 'Tram',major,0
            if r=='W':yield 'Terminal',int((lot+d)%2==0),0
            if r in 'HB':
                if (lot+d+climate)%4==0:yield 'Shop',1,0
                else:yield 'Studio',(0,2,3)[lot%3],(lot+d)%3
        elif r=='L':yield 'Shop',1,0
        elif d<44:
            if r=='H':yield 'Line',major,0
            if r=='T':yield 'Tram',major,0
        elif d<52:
            if r in 'ABQR':yield 'Tide',major,0
            if r=='H':yield 'Terminal',int((lot+d)%2==0),0
        elif d<64:
            if r in 'GV':yield 'Wind',major,0
            if r in 'HB':yield 'Terminal',int((lot+d)%2==0),0
        else:
            if r in 'AB':yield 'Depot',major,0
            if r=='G':yield 'Hangar',major,0
@lru_cache(None)
def cost(kind,i,n):
    ts=layout(kind)
    base=sum(len(raw(i,v.unit))for v in ts)
    return base+4*n*len(raw(i,4))
def coverage():
    plans=readplans()
    totals=Counter();used=Counter();samples=[];summary=[];maps=[set()for _ in names]
    assert len(plans)==80
    for d,m in enumerate(plans):
        assert len(m)==81
        tests=list(product(range(4),range(4),sides)) if d<40 else list(product([0],[0],sides))
        peak=0;high=0
        for t,config in enumerate(tests):
            scenes=list(parcels(m,d,*config));assert scenes,d
            triangles=sum(cost(*entry) for entry in scenes)
            count=sum(1 if k=='Tram' else 2 for k,*_ in scenes)
            samples.append((triangles,count,d,config))
            peak=max(peak,triangles);high=max(high,count)
            for k,i,n in scenes:
                maps[i].add(d)
                if t==0:totals[names[i]]+=1;used[k]+=1
            if d==0:
                assert all(('Studio',i)in [(q,j)for q,j,n in scenes] for i in [0,2,3])
                assert all(any(k==obj for k,*_ in scenes)for obj in ['Shop','Terminal'])
        summary.append((d,peak,high))
    print('Representative plans',totals,used)
    print('District presence',dict(zip(names,map(len,maps))))
    print('Peak triangles, components, district and variant',max(samples))
    print('Layouts',len(samples),'mean triangles',round(mean(v[0]for v in samples)),'max sections',max(v[1]for v in samples))
    assert max(samples)[0]<100000 and max(v[1]for v in samples)<=84
    assert set(used)==set(shells)
    if '--report' in sys.argv:
        (HERE/'GalleriaBudgets.csv').write_text('district,max_triangles,max_components\n'+''.join(f'{d},{t},{c}\n' for d,t,c in summary))
def openings():
    # In local axis coordinates test the full extents, even where chamfers yield smaller coverage.
    masks={
        'Studio':{0:((0,210,0,302),),1:((0,368.5,111,253),)},
        'Shop':{0:((-744,-218,0,362),),1:((0,247.5,0,362),)},
        'Terminal':{0:((0,245,0,378),),1:((0,210,0,326),(210,1664,114,280))},
        'Atrium':{0:((0,267,0,360),),1:((0,463.5,118,298),(660.5,1116,0,333))},
        'Drift':{0:((0,328,0,411),),1:((0,419,106,321),(697,1256,0,367))},
        'Line':{0:((0,278.5,0,469),),1:((0,261.5,0,479),(698.5,997.5,0,479))},
        'Tide':{1:((0,400,110,274),(1450,1950,0,316))},
        'Wind':{1:((0,800,0,350),(1455,1945,0,315))},
        'Hangar':{1:((0,245,0,315),(575,2105,123,326),(2105,2595,0,315))},
        'Depot':{1:((0,245,0,315),(1295,1785,0,315))},
        'Tram':{1:((0,772,0,510),)}}
    heights=dict(zip(shells,(436,504,638,534,687,546,768,1208,923,698,510)))
    probes=0;worst=0
    for k in shells:
        for s in layout(k):
            axis=s.face%2
            z=s.z+(heights[k] if s.roof else 0)
            y=abs(s.x if axis else s.y)
            if k=='Shop' and axis==0:y=s.y*(1 if s.x>0 else -1)
            for a,b,lo,hi in masks[k][axis]:
                assert z>=hi or z+s.h<=lo or y+s.w/2<=a or y-s.w/2>=b,(k,s)
                probes+=1
            if z<302:
                for i in range(4):worst=max(worst,s.d*max(p[0]for c,*q in raw(i,s.unit)for p in q))
    print('Door/window AABB probes',probes,'max relief below 302',worst)
    assert worst<17
if __name__=='__main__':geometry();openings();coverage()

