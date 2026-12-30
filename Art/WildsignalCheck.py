"""Validate the shipped triangles and optional portable animation bake without Unreal.
Use --pose Saved/Release13/Insignia/Wildsignal.tsv to check 90 frames per creature.
"""
from pathlib import Path
import argparse, hashlib, re
import numpy as np

models=Path(__file__).resolve().parents[1]/'Content/Models'
counts=(0,11,14,13)
pose_parents=(
    (),
    (-1,0,0,0,3,0,5,0,7,0,0),
    (-1,0)+(-1,)*12,
    (-1,0,0,0,3,0,5,0,7,0,0,0,0))
pigments={(153,91,x) for x in range(192,197)}
star=(255,240,255)
lamp=(255,53,92)

def read(path):
    blob=path.read_bytes()
    assert 0<len(blob)<=1048576 and re.fullmatch(rb'(?:-?[0-9]{1,3}(?:\.[0-9]{1,3})?\s+)+',blob),path
    a=np.fromstring(blob.decode('ascii'),dtype=np.float64,sep=' ').reshape((-1,12))
    assert 0<len(a)<9300 and np.isfinite(a).all(),path
    colors=a[:,:3]
    assert np.max(colors)<=255 and np.min(colors)>=0 and np.array_equal(colors.astype('u1'),colors),path
    swatches=set(map(tuple,colors.astype(int)))
    assert all(x[0]!=255 or x in (star,lamp) for x in swatches),path
    xyz=a[:,3:].reshape((-1,3,3))
    assert np.abs(xyz).max()<160,path
    area=np.cross(xyz[:,2]-xyz[:,0],xyz[:,1]-xyz[:,0])
    assert np.sum(area**2,axis=1).min()>=1.e-9,path
    return len(a),swatches,np.unique(xyz.reshape((-1,3)),axis=0)

def rotation(p,y,r):
    # UE's intrinsic ZYX with positive pitch up and positive roll right-down.
    p,y,r=np.deg2rad([p,y,r])
    cp,cy,cr=np.cos([p,y,r])
    sp,sy,sr=np.sin([p,y,r])
    return np.array([[cy*cp,cy*sp*sr-sy*cr,-cy*sp*cr-sy*sr],
                     [sy*cp,sy*sp*sr+cy*cr,-sy*sp*cr+cy*sr],
                     [sp,-cp*sr,cp*cr]])

def contacts():
    from PIL import Image
    root=models.parents[1]/'Previews'/'Contacts'
    sizes=0
    for key in ('Dart','Skitter','Kite'):
        shots=sorted((root/key).glob('*.webp'))
        assert [p.name for p in shots]==[f'{i:03}.webp' for i in range(1,46)],key
        hashes=set()
        for path in shots:
            with Image.open(path) as im:
                assert im.format=='WEBP' and im.mode=='RGB' and im.size==(720,450),path
                im.load()
                assert max(b-a for a,b in im.getextrema())>92,path
            blob=path.read_bytes()
            hashes.add(hashlib.sha256(blob).digest())
            sizes+=len(blob)
        assert len(hashes)==45,key
    print(f'Contacts PASS 3 animated rigs, 135 unique WebP frames, {sizes:,} bytes')

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--pose',type=Path)
    ap.add_argument('--contacts',action='store_true',help='Verify all three offline guide loops.')
    args=ap.parse_args()
    samples=np.loadtxt(args.pose) if args.pose else None
    if samples is not None:assert samples.shape==(90*sum(counts),10)
    known=set()
    total_bytes=total_tri=total_links=0
    for species in (1,2,3):
        layers=[]
        lamps=[]
        budgets=(5500,7400,9100)
        for lod in (0,1):
            colors=set()
            beacons=[]
            links=[]
            count=0
            for j in range(counts[species]):
                tag=f'wildsignal_{species}_{j:02}'+('_lo' if lod else '')+'.tri'
                path=models/tag
                n,swatches,v=read(path)
                colors|=swatches
                known.add(tag)
                count+=n;total_tri+=n;total_bytes+=path.stat().st_size
                links.append(v)
                if lamp in swatches:beacons.append(j)
            assert beacons and 1 in beacons and pigments-{(153,91,195)} <= colors,species
            lamps.append(beacons)
            layers.append(links)
            assert count<budgets[species-1]*(.365 if lod else 1),count
            print(f'Family {species} {"far " if lod else "near"} {count:4d} triangles, {len(links):2d} joints, beacons {beacons}')
        assert lamps[0]==lamps[1]
        if samples is None:continue
        base=samples[samples[:,0]==species]
        low_mark=0
        drift=0
        for current in range(90):
            rows=base[base[:,1]==current]
            assert tuple(rows[:,2])==tuple(range(counts[species]))
            assert tuple(rows[:,3])==pose_parents[species]
            assert np.isfinite(rows).all()
            world=[]
            for _,_,_,parent,x,y,z,p,yaw,r in rows:
                m=rotation(p,yaw,r)
                t=np.array([x,y,z])
                if parent>=0:
                    pm,pt=world[int(parent)]
                    m,t=pm@m,pm@t+pt
                assert abs(np.linalg.det(m)-1)<1e-6
                world.append((m,t))
                total_links+=1
            # Verify ground at each actual vertex, not only rig pivots. Compare
            # both near/far bounding boxes to catch bad LOD switch artifacts.
            bounds=[]
            for links in layers:
                body=np.vstack([v@m.T+t for v,(m,t) in zip(links,world)])
                limits=np.stack((body.min(0),body.max(0)))
                bounds.append(limits)
                low_mark=min(low_mark,float(limits[0,2]))
                if current==0:
                    spans=limits[1]-limits[0]
                    assert [116,126,178][species-1] < spans[0] < [169,179,239][species-1],spans
                    assert [183,83,240][species-1] < spans[1] < [249,129,349][species-1],spans
            drift=max(drift,np.abs(bounds[1]-bounds[0]).max())
            if current==0:print('  Rest extents',np.round(bounds[0][1]-bounds[0][0],1))
        print(f'  Lowest vertex {low_mark:.2f} worst LOD delta {drift:.2f}')
        assert species!=2 or low_mark>=-85.5
        assert drift<13.5
    assert set(p.name for p in models.glob('wildsignal_*.tri'))==known
    print(f'Wildsignal PASS {len(known)} meshes, {total_tri:,} triangles, {total_bytes:,} bytes, {total_links:,} keyed transforms')
    if args.contacts:contacts()

if __name__=='__main__':main()

