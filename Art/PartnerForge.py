"""Export local UE geometry. Use --write for mesh output, no flags to verify."""
from PartnerWorks import *
import PartnerTrail as trail
import numpy as np
from collections import Counter

def badge(a):
    # Bond Art glyphs sit in the YZ plane with positive X facing the viewer.
    outer='gold' if a in (7,9) else 'peak'
    paper='snow' if a in (6,8) else 'sun'
    plate('root',0,4.9,[(-12.7,-4.4),(-12.7,6.7),(0,13.87),(12.7,6.7),
                         (12.7,-4.4),(0,-14.62)],'Badge ground')
    rim(outer,(2.2,0,.44),12.36,1.72,2.33,12,0,label='Bond rim')
    hub('night',(2.36,0,.44),10.64,1.78,12,X,'Dark relief')
    def bar(p,q,t=1,mat=paper):
        beam(mat,(4.3,*p),(4.3,*q),t,n=5,label='Sigil line')
    if a==6:
        for i in range(6):
            angle=i*pi/3+pi/6
            p=lambda x,r=0:(x*cos(angle)-r*sin(angle),x*sin(angle)+r*cos(angle))
            bar(p(.12),p(9.34),.72)
            for s in sides:bar(p(5),p(7.31,s*2.74),.57,'accent')
        jewel('peak',(5,0,0),2.85,3.24,2.69)
    elif a==7:
        for s in sides:
            plate('accent',4.27,2.72,[(0,-8),(7*s,-3),(6*s,5),(2*s,1)],'Outer flame',.87)
        plate('sun',5.66,2.47,[(-3,-5),(-3.67,1),(.92,9.7),(3.91,-2),(1,-7.81)],'Inner flame',.9)
        jewel('snow',(6.93,0,-2.81),1.65,3.74,1.66)
    elif a==8:
        for s in sides:
            for i in range(3):
                bar((0,4-i*3.4),(s*(9-i*1.8),6.1-i*3.3),.82,'accent' if i==1 else 'snow')
        bar((0,6),(0,-8),.94,'sun')
        jewel('peak',(5,0,-1.7),2.18,3.09,1.54)
    elif a==9:
        for k in range(3):
            for s in sides:
                bar((s*(7.31-.7*k),6-k*4),(0,1.33-k*4),1.33,'peak' if k==1 else 'sun')
        jewel('snow',(5.12,0,6.51),2.3,2.47,1.44)
    else:
        for s in sides:
            plate('peak',4.64,2,[(s*1,2),(s*8.6,6.77),(s*7.42,1.32),(s*2,-2)],'Forewing')
            plate('accent',4.58,1.89,[(s*1,.79),(s*6.14,-2),(s*4.87,-7.7),(s*.36,-3)],'Hindwing')
            hub('snow',(5.76,s*5.14,3.26),1.16,.75,7,X,'Ocellus')
        jewel('sun',(5.11,0,-.16),1.8,7.38,2.96)
    for s in sides:
        plate('root',0,3.23,[(s*10,-6),(s*12,6),(s*23,10),(s*19,.7)],'Wing base')
        plate(outer,2.3,2.11,[(s*13,2.13),(s*22,8.64),(s*16.94,.06),(s*12.34,-2.12)],'Wing rail')
        jewel(paper,(3.8,s*12,.42),2.42,3.74,2.37)

def sculpt_part(a,j,key):
    part=joints(a)[j]
    s=-1 if part.endswith('_l') else 1
    if a in AIR:
        import PartnerWind as wind
        wind.component(a,j,part,s)
    elif j==0:
        getattr(trail,LABELS[a].lower()+'_body')()
    elif j==1:
        getattr(trail,LABELS[a].lower()+'_head')()
    elif j in (2,3):
        eye(a)
    elif j==7:
        longneck(a)
    elif 8<=j<20:
        if (j-8)%3==2:paw(a,j<14)
        else:leg(a,j)
    else:getattr(trail,LABELS[a].lower()+'_detail')(part,s)
    hot='cue' in {row[1] for row in d.current}
    assert hot==(channel(a,j)>=0),(key,'mismatched glow channel',j)

def build(which=LABELS):
    d.models.clear()
    for a in which:
        d.low=False
        d.part(emblem(a))
        badge(a)
        for far in (False,True):
            d.low=far
            for j in range(len(joints(a))):
                key=tag(a,j,far)
                if key in d.models:continue
                d.part(key)
                sculpt_part(a,j,key)
    d.low=False
    return d.models

def packed(a,source):
    col=colors(a)
    def text(v):
        return f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0'
    rgb={k:' '.join(str(v) for v in bytes.fromhex(c)) for k,c in col.items()}
    return ''.join(rgb[k]+' '+' '.join(map(text,u+w+v))+'\n' for k,u,w,v in d.tris(source)).encode('ascii')

def validate(a,key,source,raw):
    assert 0<len(raw)<1048576 and raw.endswith(b'\n')
    q=np.fromstring(raw.decode(),dtype=np.float32,sep=' ').reshape(-1,12)
    count=len(q)
    assert 0<count<=9300,(key,count)
    c=q[:,:3]
    p=q[:,3:].reshape(-1,3,3)
    assert np.isfinite(q).all() and abs(p).max()<=160
    assert all(r<255 or (g,b) in ((53,92),(240,255)) for r,g,b in np.unique(c,axis=0))
    # Reverse the UE winding to obtain the modelling-space normals.
    n=np.cross(p[:,2]-p[:,0],p[:,1]-p[:,0])
    areas=(n*n).sum(axis=1)
    i=0
    for label,k,pts,faces in source:
        edges=Counter((f[l-1],f[l]) for f in faces for l in range(len(f)))
        assert all(c==1 and edges[y,x]==1 for (x,y),c in edges.items()),(key,label,'open casting')
        j=i+sum(len(f)-2 for f in faces)
        assert areas[i:j].min()>=1e-9,(key,label,k,'degenerate',areas[i:j].min())
        assert (n[i:j]*p[i:j,0]).sum()>0,(key,label,k,'inverted casting')
        i=j
    assert i==count
    return count

def export(which,write=False):
    models=build(which)
    totals={}
    for a in which:
        keys={tag(a,j,far) for j in range(len(joints(a))) for far in (False,True)}
        keys.add(emblem(a))
        for key in sorted(keys):
            source=models[key]
            data=packed(a,source)
            path=MODELS/(key+'.tri')
            totals[key]=validate(a,key,source,data)
            if write:path.write_bytes(data)
            assert path.read_bytes()==data,path
        for far in (False,True):
            pieces=[tag(a,j,far) for j in range(len(joints(a)))]
            active=sum(totals[key] for key in pieces)
            lit=sum(channel(a,j)>=0 for j in range(len(pieces)))
            dyed=sum(any(k in DYE for _,k,_,_ in models[key]) for key in pieces)
            trim=sum(any(k=='trim' for _,k,_,_ in models[key]) for key in pieces)
            assert lit>=6 and dyed>=2 and trim>=2,(a,lit,dyed,trim)
            print(f'{LABELS[a]} {"far" if far else "near"} {active} triangles, {len(pieces)} parts, {lit} live lamps, {dyed} printed, {trim} plated')
            if '--detail' in sys.argv:print([totals[k] for k in pieces])
    if set(which)==set(LABELS):
        assert sorted(totals)==names()
        files={p.stem for p in MODELS.glob('partner_*.tri')}
        assert files=={n for n in names() if n.startswith('partner_')}
    print('Verified',len(totals),'models',sum(totals.values()),'unique triangles')

if __name__=='__main__':
    args=[int(t) for t in sys.argv[1:] if t.isdigit()]
    export(args or LABELS,'--write' in sys.argv)
