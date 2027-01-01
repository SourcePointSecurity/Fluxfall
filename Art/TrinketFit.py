"""Read-only geometric QA for the receiver charms, in Blender's Python.
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/TrinketFit.py
"""
from pathlib import Path
from math import sin,cos,radians
from functools import lru_cache
import sys
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
sys.path.insert(0,str(ART))
import bpy
import numpy as np
from mathutils.bvhtree import BVHTree
import WorkshopSeat as w
import TrinketSeat as t
import Trinkets as art
import TallyPose as tally

@lru_cache(None)
def source(asset):
    path=art.OUT/(asset+'.tri')
    xyz=np.fromstring(path.read_text(),sep=' ').reshape((-1,12))[:,3:].reshape((-1,3))
    assert len(xyz)%3==0 and len(xyz)>6 and np.isfinite(xyz).all(),asset
    return xyz
def yaw(a):
    r=radians(a);c,s=cos(r),sin(r)
    return np.array([[c,-s,0.],[s,c,0.],[0.,0.,1.]])
def pitch(a):
    r=radians(a);c,s=cos(r),sin(r)
    return np.array([[c,0.,-s],[0.,1.,0.],[s,0.,c]])
def rotate(a,b):
    return yaw(a)@pitch(b)
def body(i,angle,wheel,lamp,kick,bob):
    # Matches moving pin, pivot and two working parts of FCharmRig::Tick.
    axis=rotate(-61,angle)
    a=angle*.62
    b=bob*6.
    y1=y2=p1=p2=lift=0.
    if i==1:lift=(bob+.33*lamp)*.14;y2=wheel
    if i==2:y1=wheel;y2=-wheel
    if i==3:p1=4+lamp*13+abs(angle)*.39;p2=-p1
    if i==4:y1=wheel;y2=-wheel*2
    if i==5:p1=39-75*lamp-78*kick+b;p2=wheel
    if i==6:y1=-wheel*2;y2=wheel
    if i==7:p1=wheel;p2=-b
    if i==8:p1=angle*.54;p2=-a*1.35+b
    parts=[]
    for k,(yy,pp,h)in enumerate(((0,0,0),(y1,p1,lift),(y2,p2,0)),1):
        moved=source(art.key(i,k))@rotate(yy,pp).T+art.pivot(i,k)+np.array([0.,0.,h])
        parts.append(moved@axis.T)
    return np.concatenate(parts)
def motion():
    for i in range(1,9):
        yield i,np.concatenate([body(i,a,k*27,light,k%2,(-1.)**(k//2)) for k,(a,light)in enumerate(
          [(a,light) for a in (-16,-12,-6,-3,0,3,6,12,16) for light in (0,1)])])
def tree(g):
    return BVHTree.FromPolygons(g.tolist(),range3(len(g)),all_triangles=True)
@lru_cache(None)
def range3(count):
    return np.arange(count).reshape(-1,3).tolist()
def crop(g,lo,hi):
    tri=g.reshape(-1,3,3)
    return tri[(tri.max(axis=1)>=lo).all(axis=1)&(tri.min(axis=1)<=hi).all(axis=1)].reshape(-1,3)
def validate_art():
    # Open the source in background mode without running file scripts.
    bpy.ops.wm.open_mainfile(filepath=str(ART/'Trinkets.blend'),load_ui=False,use_scripts=False)
    scene=bpy.context.scene
    parts={o['asset']:o for o in scene.objects if o.get('asset')}
    assert len(parts)==25 and scene.frame_start==1 and scene.frame_end==65
    for key,o in parts.items():
        assert all(m and m.node_tree and m.node_tree.nodes.get('Principled BSDF') for m in o.data.materials),key
        assert len(source(key))==3*sum(len(p.vertices)-2 for p in o.data.polygons),key
    for i,name in enumerate(art.NAMES,1):
        for k in (1,2,3):
            o=parts[art.key(i,k)]
            assert o.parent.name==name,(name,k)
            if k==1:continue
            assert o.animation_data and o.animation_data.action,(name,k)
            scene.frame_set(1);a=np.array(o.matrix_local)
            scene.frame_set(9);b=np.array(o.matrix_local)
            assert np.max(abs(a-b))>.001,(name,k)
    img=bpy.data.images.load(str(ART.parent/'Content'/'Portraits'/'Trinkets.png'))
    assert tuple(img.size)==(2400,160) and img.channels==4
    pixels=np.zeros(2400*160*4,dtype=np.float32)
    img.pixels.foreach_get(pixels)
    cells=pixels.reshape(160,8,300,4)
    for i in range(8):
        y,x=np.where(cells[:,i,:,3]>.3)
        assert len(x)>2100 and min(x)>5 and min(y)>2 and max(x)<294 and max(y)<157,i
        assert max(x)-min(x)>50 and max(y)-min(y)>105,i
    print('PASS 25 source meshes, 16 keyed moving parts, 8 RGBA portraits')
def audit():
    seats=t.rows('TrinketSeats.inl')
    rails=t.rows('WorkshopSeats.inl')
    assert len(seats)==len(rails)==len(w.N)==168
    sweep=[]
    for i,g in motion():
        sweep.append((i,tree(g),g.min(axis=0),g.max(axis=0)))
    bad=[]
    stations=0
    if '--hands' in sys.argv:
        from ArgentContacts import anchors
        hands={i:pose for i,_,pose in anchors()}
        assert len(hands)==168
    envelopes=[]
    for kind in (1,2):
        for swing in (-20.,0.,12.):
            for opening in (0.,.5,1.):
                foot,*parts=tally.ferrules(0,0,kind,swing,opening)
                envelopes.extend(tally.project(part).reshape(-1,3)-foot.at for part in parts)
    envelope=np.concatenate(envelopes)
    bound=np.max(abs(envelope[:,0]))
    box_min=np.min([a for _,_,a,b in sweep],axis=0)
    box_max=np.max([b for _,_,a,b in sweep],axis=0)
    for i,n in enumerate(w.N):
        x,y,z,d=seats[i]
        assert y<-.7 and 3<d<8.3 and z<6.4,(i,seats[i])
        foot=np.array([x,y,z])
        hook=np.array([x,y-d,z])
        pin=source('trinket_pin')*[1.,d/3,1.]+foot
        pin_tree=tree(pin)
        def touch(housing):
            cut=crop(housing,pin.min(axis=0),pin.max(axis=0))
            return len(cut)>0 and pin_tree.overlap(tree(cut))
        def collide(label,g):
            g=crop(g,box_min+hook,box_max+hook)-hook
            if not len(g):return
            for idx,bvh,lo,hi in sweep:
                assert hi[1]+hook[1]<0 and hi[2]+hook[2]<8 and lo[0]+x> -11 and hi[0]+x<60,(i,idx)
                cut=crop(g,lo,hi)
                if len(cut) and bvh.overlap(tree(cut)):
                    bad.append((i,n,label,idx));break
        base,full=t.profile(i)
        if not touch(base):bad.append((i,n,'frame misses pin'))
        stations+=1
        if 5<=i<=21:
            if not touch(w.geo('chased_'+n,'frame')):bad.append((i,n,'chased misses pin'))
            stations+=1
        collide('receiver',full)
        lx,ly,lz,ls=rails[i][19:23]
        if lx-6.5<x<lx+15:
            lasers=np.concatenate([source('fit_laser_'+str(k)) for k in range(1,9)])*ls+[lx,ly,lz]
            collide('laser',lasers)
            if touch(lasers):bad.append((i,n,'pin near laser'))
        row=i if i<39 else i+5 if i<57 else i+1 if i<61 else (58,59,60,61,58,60)[i-61] if i<67 else w.ATELIER_PORTS[i-67]+5
        for state in range(4):
            mount=next(tally.ferrules(row,state))
            if abs(mount.at[0]-x)>bound+max(-box_min[0],box_max[0]):continue
            gear=np.concatenate((envelope+mount.at,tally.project(mount).reshape(-1,3)))
            collide('brand',gear)
            if touch(gear):bad.append((i,n,'pin near brand'))
        for cfg,loadouts in [('prism',[dict(side=k) for k in range(5,9)]),
               ('caravan',[dict(core=k,energy=charge,shot=charge) for k in range(4,7) for charge in (0.,1.)])]:
            gear=np.concatenate([tally.project(obj).reshape(-1,3) for kw in loadouts for obj in tally.tools(row,aim=False,**kw)])
            collide(cfg,gear)
            if touch(gear):bad.append((i,n,'pin near '+cfg))
        if '--hands' in sys.argv:
            # Reuse live hand anchors, including service guns and the
            # independent right-hand bind used by the second Duet pistol.
            left,lp,lr,*_=hands[i]
            right=np.array([-7.15 if i==21 else -6.,4.,-9.])
            poses=[('right',right,(0,0,0)),('trigger',right+[7,-.55,3.2],(0,-10,0))]
            if i!=35:poses.append((left,lp,lr))
            for style in ('','lens_g_','lens_a_','lens_m_','argent_g_','argent_a_','argent_m_'):
                for action,at,r in poses:
                    g=source(style+'hand_'+action)@tally.rot(*r)+at
                    collide(style+'hand_'+action,g)
                    if touch(g):bad.append((i,n,'pin near '+style+action))
    if bad:print('REVIEW',bad)
    assert not bad
    print('PASS',stations,'physical pins /',len(seats)*len(sweep)*18,'articulated poses against receivers, lasers, brands, Prism and Caravan hardware')
    if '--hands' in sys.argv:print('PASS seven hand styles on each resting receiver')
if __name__=='__main__':
    validate_art()
    audit()
