"""Evaluate deployed props against Helio's pitch, radius, camera-space aim and animated bloom."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SolsticeRig import *
from math import tan,radians,hypot
def prop(k):
    return [tuple(p) for p in data(k)[0]]
def check_stone():
    maxr=0; checks=0;collisions=Counter()
    # Work in the common moving yaw frame. Uniform lift scales all dimensions together.
    for angle in (0,120,240):
        for eighth in range(-208,-31):
            pitch=eighth/8
            q=quat(pitch,angle,0)
            p=spin(quat(0,angle,0),(13,0,45))
            fin=tree('waystone_fin',(p,q))
            for v in prop('waystone_fin'):
                x,y,z=apply((p,q),v)
                maxr=max(maxr,hypot(x,y))
                assert z>0
            for z in range(77,92):
                flower=tree('waystone_bloom',((0,0,z),I))
                checks+=1
                if fin.overlap(flower):collisions[pitch,angle]+=1
    print('Stone combinations',checks,'peak radius',maxr,'overlaps',collisions)
    assert maxr<65 and not collisions
def check_sun():
    # Conservative sphere bound swept over the moving guard, before optional occlusion.
    minx=999;checks=0
    for k in ['sunsteel_shard','sunsteel_knot']:
        radius=max(sqrt(dot(v,v))for v in prop(k))
        for fov in range(24,105):
            spread=min(1.25,max(.24,tan(radians(fov*.5))))
            for fold in range(101):
                edge=(72-35*.01*fold if k.endswith('shard') else 57-20*.01*fold)*spread
                size=radius*spread*(.58 if k.endswith('shard')else .5)
                gap=(edge-size)/(108+size)/spread
                minx=min(minx,gap);checks+=1
    print('Sun combinations',checks,'minimum clean projected half-width at 1280',640*minx)
    assert minx>.15
build();check_sun();check_stone()

