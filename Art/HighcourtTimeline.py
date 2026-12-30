"""Five-second studio performance sampled at 30 Hz.

The native study emits every local armor key plus the portable Mael and
Summit host solves. Remaining hosts use a staged marching or hovering
cycle and the socket equations in HighcourtHost.py. Scene centering and
lighting are editorial. The Blender camera never participates in play.
"""
from HighcourtHost import *
from HighcourtRoster import *
from math import pi
from types import SimpleNamespace

FRAMES=151
RATE=30
SIZES={5:2.,6:1.85,11:1.7,12:1.8,13:2.,14:1.65,21:1.86,22:2.05,23:1.83,24:2.18,25:1.89,26:1.83,30:1.66,31:1.,32:1.,33:1.,34:1.,35:1.}
PORTABLE={11,21,33,34,35}
@lru_cache(None)
def tracks():
    rows=np.loadtxt(PROOF/'HighcourtMotion.tsv')
    assert np.isfinite(rows).all() and rows.shape[1]==9
    out=[]
    for i in range(36):
        data=rows[rows[:,0]==i].reshape(FRAMES,-1,9)
        assert (data[:,:,1]==np.arange(FRAMES)[:,None]).all()
        assert (data[:,:,2]==np.arange(data.shape[1])).all()
        assert data.shape[1]==len(look(i)['parts'])
        out.append(data[:,:,3:])
    return out
@lru_cache(None)
def hosts():
    rows=np.loadtxt(PROOF/'HighcourtHosts.tsv')
    assert np.isfinite(rows).all() and rows.shape==(FRAMES*156,15)
    out={}
    for t in PORTABLE|{0}:
        data=rows[rows[:,0]==t].reshape(FRAMES,-1,15)
        assert (data[:,:,1]==np.arange(FRAMES)[:,None]).all()
        if t:
            assert (data[:,:,2]==np.arange(data.shape[1])).all()
            assert data.shape[1]==len(chassis(t))
        out[t]=data[:,:,3:]
    return out
def cues():return hosts()[0][:,0,:]
def raw(i,j):
    data=np.loadtxt(OUT/file(i,j))
    return data[:,:3].astype('u1'),data[:,3:].reshape(-1,3,3)[:,[0,2,1]]
@dataclass
class Body:
    p:np.ndarray
    rot:np.ndarray
    parts:list
    def mounts(self):
        frame={h.socket:(h.p,h.rot) for h in self.parts if h.socket>=0}
        frame[0]=(np.zeros(3),NEUTRAL)
        return frame
def smooth(x):
    x=min(1.,max(0.,x))
    return x*x*(3-2*x)
@lru_cache(18)
def timeline(t):
    assert t in FAMILIES
    data=hosts().get(t)
    stage=[]
    turn=step=panel=0.
    f=hovering(t)
    for n,cue in enumerate(cues()):
        tell,hit,opened,hot,phase=cue[:5]
        age=n/RATE
        stride=(1.-.88*max(tell,opened))*(.36+.23*cos(age*5.2))
        dt=(1./RATE if n else 0.)
        step+=dt*((1.8 if f else 0.)+stride*250*.038/SIZES[t])
        pose=SimpleNamespace(tell=tell,hit=hit,open=opened,walk=stride,step=step,time=age,turn=0.,bob=0.)
        p=np.array((0.,0.,-float(actor_floor(t))))
        rot=NEUTRAL
        if t in PORTABLE:
            pose.sample=[(row[:3],M(*row[3:6],row[6:9])) for row in data[n]]
        elif t==5:
            turn+=dt*(82+tell*245+hit*181)
        elif t==31:
            turn+=dt*(31+tell*61-opened*42)
        elif t==30:
            turn+=dt*(44+phase*28+tell*144)*(1.-opened)
        elif t==25:
            turn-=dt*stride*250*180/(pi*54*SIZES[t])
        elif t in (6,12,13,14,22,23,24,26):
            lift=78+24*sin(age*3.4+step*.15)+stride*8+tell*17-hit*21 if f else 0.
            swing=stride*29*sin(step)
            if t==26:
                panel+=(opened-panel)*min(1.,9.*dt)
                turn+=dt*(1.-panel)*(57+205*tell+phase*(43+40*tell))
                lift=max(12.,lift-37*panel)
                lean=7*tell-12*hit-13*panel
                bank=0.
                bob=0.
            else:
                lean=-6*stride+12*tell-15*hit
                bank=.11*swing
                bob=.15*abs(swing)+1.3*sin(age*3+step)
                pose.bob=bob/SIZES[t]
                bob-=7*hit
            p[2]+=(bob+lift)/SIZES[t]
            rot=M(lean,0,bank)
        pose.turn=turn
        stage.append(Body(p,rot,chassis(t,drive=pose)))
    return stage
def attached(i,frame,items=None):
    mount=timeline(KINDS[i])[frame]
    sockets=mount.mounts()
    if items is None:items=look(i)['parts']
    poses=[]
    for j,row in enumerate(tracks()[i][frame]):
        item=items[j]
        parent=item['parent']
        p,b=sockets[item['socket']] if parent<0 else poses[parent]
        poses.append((p+b@row[3:],b@M(*row[:3])))
    return [(mount.p+mount.rot@p,mount.rot@b) for p,b in poses]
def turbine_clearance(points,t=26):
    # Any turbine clocking at the lowest specified hover and either
    # 13-degree stagger direction. Check all points against this envelope,
    # including the rim tips that sweep down between sampled keyframes.
    root=85.+12./SIZES[t]
    tilt=radians(13.)
    points=points-np.array((0.,0.,45.))
    radius=np.hypot(points[:,1],points[:,2])
    return float((root+(45.-radius)*cos(tilt)-np.abs(points[:,0])*sin(tilt)).min())
def diagnostics(ids):
    total=penetrating=0
    worst=100.
    swept=0
    for i in ids:
        t=KINDS[i]
        parts=look(i)['parts']
        clouds=[np.unique(raw(i,k)[1].reshape(-1,3),axis=0) for k in range(len(parts))]
        bottom=[]
        for n in range(FRAMES):
            matrices=attached(i,n,parts)
            floor=min(((clouds[k]@b[2]+p[2]).min(),k) for k,(p,b) in enumerate(matrices))
            if t==26:
                body=timeline(t)[n]
                for k,(p,b) in enumerate(matrices):
                    joint=parts[k]
                    while joint['parent']>=0:joint=parts[joint['parent']]
                    if 10<=joint['socket']<=13:
                        v=(clouds[k]@b.T+p-body.p)@body.rot
                        low=turbine_clearance(v,t)
                        if low<0:print('Rotor risk',i,k,n,low)
                        worst=min(worst,low)
                        swept+=1
            bottom.append((*floor,n))
        h,k,n=min(bottom)
        d=sum(v<0 for v,k,n in bottom)
        penetrating+=d
        total+=len(bottom)
        print(f'{i:02}. {NAMES[i]:18} low {h:7.2f} cm at f{n:3} {parts[k]["name"]:18s} below {d:3}',flush=True)
    print('Timeline',total,'samples,',penetrating,'below displayed floor',flush=True)
    if swept:print('Turbine rotations',swept,'worst clearance',round(worst,3),'cm')
    assert penetrating==0 and worst>0
if __name__=='__main__':
    diagnostics([int(arg) for arg in sys.argv[1:] if arg.isdigit()] or range(36))
