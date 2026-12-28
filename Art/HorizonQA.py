"""Portable readback of the game triangles, optics, sockets and ice packaging."""
import csv,math,re,sys
from collections import Counter
from pathlib import Path
sys.dont_write_bytecode=True
from HorizonContacts import *
from HorizonCompanions import *
def sizes():
    src=HERE.parent/'Source/Flux/HorizonCounts.inl'
    return [list(map(int,re.findall(r'\d+',x))) for x in src.read_text().splitlines() if x.startswith('    {')]
def read(key):
    q=OUT/(key+'.tri')
    assert q.stat().st_size<262144
    for row in q.read_text(encoding='ascii').splitlines():
        w=row.split()
        assert len(w)==12
        yield bytes(map(int,w[:3])).hex(),*(tuple(map(float,w[j:j+3]))for j in [3,6,9])
def fit_ice():
    maxima=[0.,0.]
    for sign in sides:
        for h in range(131,275):
            body,_,__=aligned(2,715,[h]*5,sign,True)
            assert len(body)==11
            for k in range(5):
                for part in body[1+2*k:3+2*k]:
                    pts=part[2]
                    assert min(v[2]for v in pts)<130 and max(v[2]for v in pts)>0
                    for v in pts:
                        for a in [0,1]:maxima[a]=max(maxima[a],abs(v[a]))
    assert maxima[0]<69. and maxima[1]<149.
    print('PASS 2880 ice blocks. Guard clearances',round(79-maxima[0],3),round(156.5-maxima[1],3),'cm')
def study():
    build()
    assert len(models)==20
    counts=sizes()
    assert len(counts)==4
    total=0
    for i in range(4):
        for j,k in enumerate(pieces):
            name=index(i,k)
            game=list(read(name))
            art=list(exposed(i,k))
            assert len(game)==len(art)==counts[i][j]
            total+=len(game)
            assert not check(models[name]),name
            seen=set()
            for (rgb,a,b,c),(m,q,r,t) in zip(game,art):
                assert rgb==color(i,m)
                for u,w in zip([a,b,c],[q,r,t]):
                    assert all(math.isfinite(v)and abs(v-z)<=.000501 for v,z in zip(u,w))
                key=tuple(sorted([a,b,c]));assert key not in seen,(name,key);seen.add(key)
                normal=cross(sub(c,a),sub(b,a))
                assert dot(normal,normal)>1.e-8
                assert dot(unit(normal),unit(cross(sub(t,q),sub(r,q))))>.999
            if k=='tread':
                for _,a,b,c in game:
                    lo=min(v[1]for v in (a,b,c));hi=max(v[1]for v in (a,b,c))
                    assert hi<187.5 or lo>315
                    assert all(v[2]<=2.5 for v in (a,b,c))
            if k in ('shoe','gate','hearth'):
                assert min(p[2] for _,a,b,c in game for p in (a,b,c))<=0
    print('PASS',total,'faces and all own paint planes')
    flaws=contacts()
    assert not flaws,flaws[:6]
    print('PASS shaft, foot and crest broad-phase support. No conflicting planes in reference fittings')
    fit_ice()
    projection()
def projection():
    rows=[]
    for i in range(4):
        for k in pieces:
            n=index(i,k)
            tris0=list(read(n))
            x0,y0,z0=dict(shoe=(650,673,0),hearth=(1449,665,0),gate=(2370,737,0),finial=(2370,737,715),tread=(0,0,0))[k]
            for fov in [76,94,110]:
                F=640/math.tan(math.radians(fov*.5))
                xs=[];ys=[]
                for _,a,b,c in tris0:
                    for x,y,z in (a,b,c):
                        depth=x0-x
                        u=(y+y0)/depth*F
                        v=(166-z0-z)/depth*F
                        xs.append(u);ys.append(v)
                        # Eye-on aperture is symmetric. Both left and right
                        # outer kits stay strictly beyond a 72 pixel reticle.
                        assert u>36
                        if k!='tread':assert u>106
                rows.append((themes[i],k,fov,round(min(xs),1),round(max(xs),1),round(min(ys),1),round(max(ys),1)))
    import os
    report=type(HERE)(os.environ.get('FLUX_ART_REPORT',str(HERE)))
    with (report/'HorizonScreen.csv').open('w',newline='')as file:
        out=csv.writer(file);out.writerow(['theme','part','hfov','from_center_px','farthest_px','top_from_center','bottom_from_center']);out.writerows(rows)
    for fov in [76,94,110]:
        print('hfov',fov,'min radius to elevated detail',min(e[3]for e in rows if e[2]==fov and e[1]!='tread'),'px. Min to floor trim',min(e[3]for e in rows if e[2]==fov and e[1]=='tread'))
if __name__=='__main__':study()

