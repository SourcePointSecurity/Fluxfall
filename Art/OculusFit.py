"""Offline optical fits for 57 model families + five classic receiver variants.
Read the same seat records and dimensions as the game. All units in centimeters.
"""
from OculusProbe import *
from OculusGlass import labels
import argparse
close=(1,2,4,7,8,11,14,15,19,23,27,30,32,35,40,44,46,48,49,52,53,54,56)
long=(5,9,13,17,20,26,33,37,43,47,50,55)
def family(j):return j if j<39 else j-39 if j<44 else j-5
def group(i):return 0 if i in close else 2 if i in long else 1
travel=[3.8,3.16,6.4,5.2,3.2]+[0]*8+[6,4.5,3,5,6,5,7,6,3,4,6,5,8]+[6,4.5,5,3,3.6,4.4,3.2,4.7,4.2,3.8,4.2,6.44,2.38]+[0]*5+[4.6,4.9,4.4,5.6,5.8,4.9,6.1,3.7]
from AuroraForge import RIGS,SLIDES,locations,spin,X,Y,Z
afterstorm=('mainspring','turnstile','crosstie','palisade')
assert list(RIGS)+list(afterstorm)==[seat[0] for seat in db[52:]]
travel+=list(SLIDES)+[3.04,1.4,5.05,4.09]
assert len(travel)==len(db)

def aurora(index):
    # These six meshes have separate iron sights, removed during optic use.
    def posed():
        for key,where,rot,show in locations(index,iron=False):
            if not show:continue
            mesh=read(key)
            basis=np.array([spin(axis,rot) for axis in (X,Y,Z)])
            yield mesh@basis+where
    return np.concatenate(list(posed()))
class Assembly:
    def __init__(self,j):
        name,x,z,scale,top,*_,moving=db[j]
        self.name=name;self.x=x;self.base=z;self.scale=scale;self.top=top
        self.moving=moving;self.shift=travel[j]if moving else 0
        if j>=58:
            # Separate iron assembly. The 180-pose sweeps live in AfterstormClear.
            raw=np.concatenate([read(name+'_'+p) for p in ('frame','action','mag','trigger','cam','rotor','pawl_l','pawl_r')])
        else:raw=read(name+'_preview') if j<52 else aurora(j-52)
        self.visible=raw
        body=read(name+'_frame')if moving else raw
        pieces=[(body,-self.shift,0)]
        if travel[j]:
            action=read(name+'_action')
            pieces.append((action,0,0 if moving else travel[j]))
        if j==2:pieces.append((read(name+'_pump'),0,8.8))
        if j==49:pieces.append((read(name+'_pump'),0,6.4))
        if j==50:pieces.append((read(name+'_belt')+[0,0,2.2],0,0))
        self.sweeps=[]
        for t,lo,hi in pieces:
            tri=t[t[:,:,2].max(axis=1)>2]
            self.sweeps.append((tri,lo,hi,tri.min(axis=1),tri.max(axis=1)))
    def roof(self,half,span,margin=.08):
        # Highest triangle clipped to the underside of the mount, including
        # slide travel. Plane and lateral clipping avoid overestimating tall
        # neighboring guard geometry on very narrow travel slots.
        a=self.x-half-margin;b=self.x+half+margin;c=span+margin
        high=-100
        for raw,lo,hi,l,h in self.sweeps:
            pick=(h[:,0]>=a+lo)&(l[:,0]<=b+hi)&(h[:,1]>=-c)&(l[:,1]<=c)&(h[:,2]>high)
            if not pick.any():continue
            q=raw[pick]
            sort=q[:,:,2].max(axis=1).argsort()[::-1]
            for t in q[sort]:
                if max(t[:,2])<=high:break
                v=list(t)
                for k,p,s in ((0,a+lo,1),(0,b+hi,-1),(1,-c,1),(1,c,-1)):
                    tmp=[]
                    for u,y in enumerate(v):
                        w=v[u-1]
                        d0=(w[k]-p)*s;d1=(y[k]-p)*s
                        if d0*d1<0:tmp.append(w+(y-w)*d0/(d0-d1))
                        if d1>=0:tmp.append(y)
                    v=tmp
                    if not v:break
                if v:high=max(high,max(a[2]for a in v))
        return high
    def lift(self,slope):
        # Solve the front-lens cone. Upper support of a clipped triangle over a
        # circular cone is monotone above the highest obstruction. Existing open
        # rear rings can also accept the bore unchanged.
        t=self.visible
        t=t[((t[:,:,2]+slope*(38+t[:,:,0])).max(axis=1)>self.base-.2)]
        if not t.size:return self.base
        ya=t[:,:,1];w=(38+t[:,:,0])*slope
        q=t[((ya-w).min(axis=1)<=0)&((ya+w).max(axis=1)>=0)]
        if not q.size:return self.base
        l=self.base
        h=height(q,l,slope)+.014
        if radius(q,l)>=slope:return l
        for j in range(13):
            a=.5*(l+h)
            if radius(q,a)>slope:h=a
            else:l=a
        return h
def metric(t,x):
    return radius(t,dx=38+x)*(38+x)
def solve(j,profiles):
    assembly=Assembly(j)
    a=assembly
    family_id=family(j)
    cls=group(family_id)
    if not a.moving:
        x={5:3.,9:3.,13:3.,17:-2.,20:3.,26:-3.,33:-3.,37:-4.,43:2.,34:5.,0:4.5}.get(family_id,a.x)
        a.x=x
        raw=Assembly(j)
        frame=read(a.name+'_frame')
        raw.sweeps=[(frame,0,0,frame.min(axis=1),frame.max(axis=1))]
        raw.x=x
        a.top=raw.roof(.55,.8,0)
        if cls==2:
            a.scale=1.46
            a.base=11.
    slope=.07525 if j==17 else (.047,.044,.0825)[cls]
    eye=38+a.x
    pieces=[profiles[cls]]+profiles[3:]
    variants=[]
    for k,shape in enumerate(pieces):
        desired=slope if k==0 else min(.079 if cls==2 else .041,slope)
        nom=metric(shape,a.x)
        scale=min(1.43 if k else 1.29,max(.70,eye*desired/nom))
        initial_depth=scale
        if cls==2:
            initial_depth=min(1.18,max(.78,eye/34))
            scale=eye*desired/metric(shape*[initial_depth,1.,1.],x)
        zmin=shape[:,:,2].min()
        width=abs(shape[:,:,1]).max()
        depth=abs(shape[:,:,0]).max()
        zbase=a.top+.16 if k else a.top
        assert zmin<-2.81
        # Try the full body length. Restrict the axial span for crowded rails.
        best=None
        for factor in (1,.89,.78,.67,.56,.46):
            sx=initial_depth*factor
            h=max(zbase+.51,a.roof(depth*sx,width*scale)+.13)-scale*zmin
            if best is None or h+1.65*(1-factor)<best[0]:
                best=(h+1.65*(1-factor),sx,h)
            if h<=a.base+3.68:break
        _,sx,req=best
        measured=metric(shape*[sx,scale,scale],a.x)
        variants.append((round(sx,6),round(scale,6),measured,req,zmin))
    opening=max(v[2]for v in variants)/eye
    glass=a.lift(opening*1.019+.00065)
    axis=math.ceil((max(glass,*[v[3]for v in variants])+.058)*20)/20
    return a,axis,variants,glass
def prepare():
    return [read('optic_'+n)for n in labels[:3]]+[read('prism'+str(i))for i in range(1,5)]
def run():
    optics=prepare()
    maximum=0;overs=[];worst=10
    rows=[]
    print('seat / name / depth axis / lift / clear minimum / radius@center / scales / axial ratio / bore coverage')
    for j in range(52):
        a,z,v,glass=solve(j,optics)
        dz=z-db[j][2]
        maximum=max(maximum,dz)
        if dz>6:overs.append(a.name)
        clear=radius(a.visible,z)
        limit=max(s[2]for s in v)/(38+a.x)
        worst=min(worst,clear/limit)
        print(f'{j:>2} {a.name:10s} {z:5.2f} +{dz:5.2f} max{glass:5.2f} r{v[0][2]:5.2f} s{v[0][1]:4.2f} w{v[0][0]/v[0][1]:4.2f} min{min(s[0]/s[1] for s in v):4.2f} clear{clear/limit:5.2f}')
        # A tracked slide shortens eye relief while moving. Reserve a
        # slightly larger rim margin even at full physical travel.
        guard=.984 if a.moving else .989
        vs=','.join('{%.6f,%.6f,%.6f,%.6f}'%(s[0],s[1],s[2]*guard,s[4])for s in v)
        rows.append('    {%.4f,%.4f,%.4f,%.4f,%d,{%s}}, // %d %s'%(a.x,z,a.top,a.scale,group(family(j)),vs,j,a.name))
    # Aurora and Afterstorm installations use the same machined
    # openings as the long, close and intermediate standards at these seats.
    for k,(donor,height) in enumerate(((48,16.9),(2,15.1),(2,15.1),(48,16.9),(3,15.25),(2,13.85),
                                          (2,15.1),(2,13.85),(48,16.9),(2,15.1))):
        name=(tuple(RIGS)+afterstorm)[k]
        prefix,_,suffix=rows[donor].partition(',')
        _,_,end=suffix.partition(',')
        out=prefix+f',{height:.4f},'+end.split('//')[0]+f'// {52+k} {name}'
        rows.append(out)
    print('maximum cm',maximum,'over six',overs,'worst clearance',worst)
    out=src/'OpticFits.inl'
    data=('// Generated by Art/OculusFit.py --emit. Input order follows PrismSeats.inl.\n'+'\n'.join(rows)+'\n').encode()
    if '--emit'in sys.argv:out.write_bytes(data)
    else:assert data.decode()==out.read_text(encoding='utf-8-sig')
    assert worst>1.0
if __name__=='__main__':run()
