"""True triangle contacts at articulated limits, evaluated without creating a scene.
Run inside Blender. The press foot is allowed to penetrate the fixed receiver.
"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from mathutils.bvhtree import BVHTree
from TallyPose import *
from collections import Counter,defaultdict
def tree(q):
    return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),np.arange(q.shape[0]*3).reshape(-1,3).tolist(),all_triangles=True,epsilon=.0003)
@lru_cache(maxsize=1)
def swing():
    vectors=[]
    for s in [-20,-12,-5,0,6,12]:
        for u in [0,.32,.65,1]:
            for k in [1,2]:
                w=list(ferrules(0,0,k,s,u))
                vectors.extend(project(v)-w[0].at for v in w[2:])
    return np.concatenate(vectors)
class Sweep:
    def __init__(self,i,state):
        arm,hinge,*_=ferrules(i,state)
        base=project(arm)
        # Clip the engaged socket end at one fifth travel to check the bar.
        base=base[geometry(arm.name)[:,:,0].max(1)>-.83]
        base[:,:,1]=np.minimum(base[:,:,1],arm.at[1]+stops[i,state,3]*.84)
        self.bodies=base,project(hinge),swing()+arm.at
        self.whole=project(arm)
        self.lo=np.array([q.min(axis=(0,1)) for q in [*self.bodies,self.whole]])
        self.hi=np.array([q.max(axis=(0,1)) for q in [*self.bodies,self.whole]])
        self.pref=[]
        for q in [*self.bodies,self.whole]:
            a,b=bounds(q)
            self.pref.append((a,b))
    def hit(self,q,owned):
        a,b=bounds(q)
        overlap=[]
        for idx in ([0,1,2]if owned else [3,1,2]):
            if not len(a):continue
            if np.any(a.min(0)>self.hi[idx])or np.any(b.max(0)<self.lo[idx]):continue
            mask=(a<=self.hi[idx]).all(1)&(b>=self.lo[idx]).all(1)
            if not mask.any():continue
            u,v=self.pref[idx]
            subset=(u<=b[mask].max(0)).all(1)&(v>=a[mask].min(0)).all(1)
            if not subset.any():continue
            r=self.bodies[idx]if idx!=3 else self.whole
            r=r[subset];s=q[mask]
            # BVH narrow phase. Any intersections inside the exact hinge axle
            # are internal to the charm and excluded by assembly.
            contact=tree(r).overlap(tree(s))
            if contact:overlap.append((idx,len(contact)))
        return overlap
styles=['','lens_g_','lens_a_','lens_m_','argent_g_','argent_a_','argent_m_']
def handsamples(i,deep):
    for style in styles:
        for p in fingers(i,style=style):yield 'hand',p
        if not deep:continue
        for step in [.05,.081,.112,.146,.16,.195,.233,.276,.378,.46,.53,.59,.68,.72,.77,.82,.87,.92]:
            if i!=35:yield 'reload',list(fingers(i,t=step,style=style))[-1]
        if i!=35:
            for gesture in [1,2,3]:
                for step in [.028,.066,.09,.12,.14,.16,.18,.23,.66,.78,.84,.89,.933,.959]:
                    yield 'cast',list(fingers(i,cast=gesture,stage=step,style=style))[-1]
        for p in list(fingers(i,style=style,shot=1))[:2]:yield 'hand',p
def cards(i,deep):
    name=prism[i][-1]
    for section in ['_preview','_machined_preview','_breaksong_preview','_northglass_preview','_twinflash_preview','_lockwing_preview','_counterflow_preview','_sunspoke_preview']:
        if (REF/(name+section+'.tri')).exists():yield 0,'fixed',Pos(name+section)
    for opticid in range(5):
        for scope in [True,False]:
            for obj in tools(i,0,0,opticid,scope):yield 0,'scope',obj
            if i in (1,30,35,38):
                for obj in tools(i,0,0,opticid,scope,1):yield 0,'opticrack',obj
    for side in [5,6,7,8]:
        for obj in list(tools(i,side,0))[:2]:yield 1,'coupler',obj
    for core in (4,5,6):
        for power,load in [(0,0),(.5,.5),(1,0),(1,1),(0,1)]:
            for obj in list(tools(i,0,core,0,True,load,power,.316))[:3]:yield 2,'core',obj
    if (REF/(name+'_action.tri')).exists():
        for alpha in np.linspace(0,1,10):
            yield 0,'rack',Pos(name+'_action',[-travel[i]*alpha,0,0])
    if (REF/(name+'_mag.tri')).exists():
        for alpha in [.185,.225,.245,.28,.34,.38,.475,.555,.61,.651,.68]:
            yield 0,'drop',Pos(name+'_mag',*magazine(i,alpha))
    for owner,obj in handsamples(i,deep):yield 0,owner,obj
    for j,n in enumerate('vega moss lux flint nyx sol rook iris tern briar lyra beryl echo ferris kora vale juno cairn rill orris suri kest'.split()):
        y=-3.15 if i in (2,3,4)or i>=30 and i not in range(39,44) else 0
        yield 0,'badge',Pos(n+('_pin' if j<8 else ''),[0,y,0])
def main():
    import time
    start=time.perf_counter()
    count=Counter();fail=defaultdict(set)
    selected=[int(s)for s in sys.argv[sys.argv.index('--')+1:]if s.isdigit()] if '--' in sys.argv else []
    for i in selected or range(62):
        W=[Sweep(i,st)for st in range(4)]
        temp=defaultdict(set)
        for mask,name,obj in cards(i,'--deep' in sys.argv):
            q=project(obj)
            low=q.min(axis=(0,1));high=q.max(axis=(0,1))
            for state,w in enumerate(W):
                if mask and not (mask & state):continue
                count[name]+=1
                if (low>w.hi.max(0)).any()or(high<w.lo.min(0)).any():continue
                hit=w.hit(q,name=='fixed')
                if hit:
                    for k,n in hit: temp[(state,k)].add(name+' '+obj.name)
        for (state,k),labels in sorted(temp.items()):
            for lb in labels:fail[i,state,k].add(lb)
            print('CONTACT',i,prism[i][-1],state,k,', '.join(sorted(labels)),flush=True)
        if i%5==4:print('Frame',i,round(time.perf_counter()-start,1),'s',flush=True)
    print('Sweep',len(selected)or 62,'receivers; total poses',sum(count.values()),dict(count),'contact sets',len(fail))
    if '--strict'in sys.argv:assert not fail
if __name__=='__main__':main()
