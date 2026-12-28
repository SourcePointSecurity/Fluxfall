"""Read back the decimal geometry; mirror Galleria's bounds, portal and cost checks."""
from BreadcrumbLayout import *
from GalleriaPlanes import check
import csv,re,math
import numpy as np
from collections import Counter
from functools import lru_cache
@lru_cache(None)
def read(name):
    rows=[]
    for line in (OUT/(name+'.tri')).read_text().splitlines():
        t=line.split()
        assert len(t)==12 and all(re.fullmatch(r'-?\d+(?:\.\d{1,3})?',v) for v in t)
        rgb=bytes(map(int,t[:3])).hex()
        assert rgb in palette.values()
        pts=[tuple(map(float,t[k:k+3])) for k in (3,6,9)]
        rows.append((rgb,*pts))
    return rows
def readback():
    build()
    for name,primitives in models.items():
        rows=read(name)
        assert len(rows)=={'crumb_sill':72,'crumb_race':280,'crumb_diamond':1040}[name]
        assert not check(primitives)
        faceset=set()
        for (rgb,*points),(mat,*master) in zip(rows,faces(name)):
            assert rgb==palette[mat]
            sig=tuple(sorted(points))
            assert sig not in faceset;faceset.add(sig)
            a,b,c=points
            n=cross(sub(c,a),sub(b,a))
            assert dot(n,n)>1.e-10
            for v,w in zip(points,master):
                assert max(map(abs,sub(v,w)))<.00051
                x,y,z=v;r2=x*x+y*y
                if name=='crumb_sill':
                    assert abs(y)<=236 and 3<=z<=132 and (z>5)==(a[2]>5)
                    if z>5:assert abs(y)>=203 and -8<=x<=0 and y*a[1]>0 and n[0]<0
                    else:assert abs(x)<=76 and abs(y)<=197 and n[2]>0
                elif name=='crumb_race':assert r2<=285**2 and -1<=z<=.1 and n[2]>0
                else:assert r2<=110**2 and 250<=z<=462
        print('PASS',name,len(rows),'triangles, no duplicate faces or overlapping paint')
def passage():
    # Transverse opening (half-width) and center to the nearest centimeter from the collision primitives.
    reference={
      'Studio':[(0,0,208)],'Shop':[(0,459,241),(1,0,247.5)],'Terminal':[(0,0,245),(1,0,210)],
      'Atrium':[(0,0,267),(1,888.25,227.75)],'Drift':[(0,0,328),(1,976.5,279.5)],
      'Line':[(0,0,278.5),(1,0,261.5)],'Wind':[(0,0,245),(1,1700,245)],
      'Tide':[(0,0,250),(1,1700,250)],'Hangar':[(0,0,245),(1,0,245),(1,2350,245)],
      'Depot':[(0,0,245),(1,0,245),(1,1540,245)],'Hall':[(0,0,241),(1,2160,241)],
      'Ticket':[(0,0,241),(1,1550,241)]}
    count=0;step=0;rise=0;clear=100;peak=0
    for key in kinds:
        for g in door_set(key):
            j=int(g.ny!=0)
            h=next(r for axis,u,r in reference[key] if j==axis and u==abs(g.offset))
            assert h>=g.radius
            if key=='Hangar' and j and g.offset==0:assert g.ny==1
            if key=='Shop' and not j:assert g.offset*g.nx==-459 and not g.returns
            count+=1
            for rgb,*v in read('crumb_sill'):
                if v[0][2]>5 and not g.returns:continue
                pts=[transform(g,p) for p in v]
                a,b,c=pts
                n=unit(cross(sub(c,a),sub(b,a)))
                u=unit(cross(G.X if abs(n[2])>.97 else G.Z,n));w=cross(n,u)
                assert abs(dot(n,u))+abs(dot(n,w))+abs(dot(u,w))<1.e-8
                for p in pts:
                    q=abs(p[1-j]-g.offset)
                    if p[2]>5:
                        clear=min(clear,q-h)
                        assert q>h and q<h+36
                        rise=max(rise,p[2])
                        peak=max(peak,g.depth-g.thickness-p[j]*(g.ny if j else g.nx))
                    else:
                        assert q<h and 3.5<p[2]<4.6
                        step=max(step,p[2])
    print('PASS',count,'mounted gates. Maximum floor mark z',round(step,3),'inner edge clearance',round(clear,2),'trim height',rise,'relief',round(peak,2))
    assert count==65 and clear>=3 and peak<8
def budget():
    import GalleriaQA as qa
    root=HERE.parents[2]
    directory=root/'Maelstrom/Riptide/Review/Source/Flux'
    rail=root/'Railhead/Track/Review/Source/Flux/RailYard.inl'
    if not rail.is_file():directory=HERE.parent/'Source/Flux';rail=directory/'RailYard.inl'
    qa.flux=lambda:directory
    plans=qa.readplans()
    lines=[re.findall('"([^"]{9})"',line) for line in rail.read_text().splitlines()]
    plans+=[''.join(k) for k in lines if len(k)==9]
    assert len(plans)==104
    data=[];overall=[];maps=Counter()
    for d,m in enumerate(plans):
        sample=[]
        settings=qa.product(range(4),range(4),sides) if d<40 else qa.product([0],[0],sides)
        for cfg in settings:
            if d<80:scenes=list(qa.parcels(m,d,*cfg))
            else:scenes=[({'A':'Ticket','B':'Ticket','M':'Hall','N':'Hall','L':'Shop'}[x],1,0) for x in m if x in 'ABMNL']
            structures=[k for k,i,f in scenes]
            base=sum(qa.cost(k,i,f) for k,i,f in scenes if k not in ('Hall','Ticket'))
            stamps=[g for k in structures for g in door_set(k)]
            tri=sum(72 if g.returns else 42 for g in stamps)
            extra=sum(k in ('Hall','Ticket') for k in structures)
            sample.append((tri,len(stamps),base+tri,extra))
            assert base+tri<=100000
        maxima=list(map(max,zip(*sample)))
        data.append([d,len(sample),*maxima])
        for shell in set(structures):maps[shell]+=1
        overall+=sample
    with (HERE/'BreadcrumbCost.csv').open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['plan','sample count','peak added door triangles','peak openings','peak trimmed batch triangles','new rail sections']);w.writerows(data)
    print('PASS screens',len(overall),'plans',len(plans),'maxima',list(map(max,zip(*overall))), 'mean',np.mean(overall,0).round(2))
def projection():
    # Deterministic isolated coverage sweep. Project triangles at horizontal 94 degrees before fog, bloom, AA and culling.
    from PIL import Image,ImageDraw
    f=640/math.tan(math.radians(47))
    arr=np.array([r[1:] for r in read('crumb_diamond')])
    ranges=[700,1500,3000,6000]
    counts=[]
    for dist in ranges:
        cover=[]
        for angle in range(0,91,3):
            s=sin(angle*pi/180);c=cos(angle*pi/180)
            xx,yy,zz=arr.transpose(2,0,1)
            depth=dist+c*xx-s*yy
            u=640+f*(s*xx+c*yy)/depth;v=360-f*(zz+3-166)/depth
            mask=Image.new('1',(1280,720));p=ImageDraw.Draw(mask)
            for poly in np.stack([u,v],axis=-1).tolist():p.polygon([tuple(q) for q in poly],1)
            raw=np.asarray(mask)
            assert not raw[350:370,630:650].any()
            assert not raw[:1,:].any()
            x0,y0,x1,y1=mask.getbbox()
            cover.append([x1-x0,y1-y0,int(raw.sum())])
        low=np.min(cover,0);high=np.max(cover,0)
        print('Symbol at',dist/100,'m minimum and maximum pixel footprint',low,high)
        assert low[0]>=13 and low[1]>=15
if __name__=='__main__':readback();passage();budget();projection()

