"""Independent audit of the crossing art, affordances and audio media.

Run python -B Art/CoastRunCheck.py from a source distribution.
"""
from pathlib import Path
import sys
import os
import re
from collections import Counter

sys.dont_write_bytecode=True
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
import numpy as np
import CoastRun
import CoastRunAudio

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Rounds'))
from PortableScenes import portable_scene

def audit():
    inputs=root/'Content/Models'
    scene=root/'Art/CoastRun.blend'
    assert scene.read_bytes()==portable_scene(scene)
    hookroot=root if '--hook-mirror' not in sys.argv else root/'Saved/Release13/CoastRun/HookMirror'
    whitelist=(hookroot/'Source/Flux/CisternBatch.inl').read_text(encoding='utf-8-sig')
    names=set(re.findall(r'TEXT\("(coastrun_[a-z]+)"\)',whitelist))
    expected={'coastrun_'+p[0] for p in CoastRun.parts}
    assert names==expected=={p.stem for p in inputs.glob('coastrun_*.tri')}
    counts={}
    for name,paint,draw,_,multiplier in CoastRun.parts:
        key='coastrun_'+name
        path=inputs/(key+'.tri')
        raw=path.read_bytes()
        assert 0<len(raw)<1024*1024 and not re.search(b'[^0-9. \\r\\n-]|[.][0-9]{4}',raw),key
        data=np.loadtxt(path,dtype=np.float32)
        n=len(data)
        assert 1<n<=9300 and n*multiplier<=32768 and data.shape==(n,12)
        assert np.isfinite(data).all()
        colors=np.unique(data[:,:3],axis=0)
        assert len(colors)<=10 and np.floor(colors).tolist()==colors.tolist()
        assert all(0<=k<=255 for v in colors for k in v)
        assert all(r!=255 or (g,b)==(240,255) for r,g,b in colors)
        positions=data[:,3:].reshape(-1,3,3)
        assert np.max(abs(positions))<1024
        # Test again after losing precision at the furthest world anchors.
        for pos in [positions,positions+np.float32(14000)]:
            normal=np.cross(pos[:,2]-pos[:,0],pos[:,1]-pos[:,0])
            assert np.min((normal*normal).sum(axis=1))>1e-8,key
        geom=CoastRun.g
        geom.setup(0,name)
        geom.stem=key
        geom.colors=(CoastRun.tones[paint]+' fff0ff').split()
        draw()
        assert n==len(geom.faces)==len(geom.groups)
        assert np.max(abs(positions-np.array(geom.pts)[np.array(geom.faces)[:,::-1]]))<.00055,key
        expected_colors=np.array([[int(geom.colors[c][i:i+2],16) for i in (0,2,4)] for c in geom.groups])
        assert np.array_equal(expected_colors,data[:,:3])
        # Every edge must have a single opposite twin. Distinct closed
        # shells may intersect, so compare logical indices before welding.
        edges=Counter((face[i],face[(i+1)%3]) for face in geom.faces for i in range(3))
        assert all(n==1 and edges[(j,i)]==1 for (i,j),n in edges.items()),key
        if name=='stripe':
            assert positions[:,:,2].min()>=4 and positions[:,:,2].max()<=10.5
            assert abs(positions[:,:,1]).max()<400
        if name=='terrace':
            assert abs(positions[:,:,1]).max()<1050 and abs(positions[:,:,0]).max()<91
        if name=='paddle':assert np.min(np.abs(positions[:,:,0]))>=207
        if name=='port':assert positions[:,:,1].max()<64
        if name=='starboard':assert positions[:,:,1].min()>-64
        counts[name]=n
    assert sum(counts.values())==16034
    scene_max=8*counts['stripe']+max(
        3*counts['geyser'],3*counts['paddle'],2*(counts['ray']+counts['port']+counts['starboard']),
        3*counts['kite'],4*counts['standard']+32*counts['terrace'],3*counts['seed'])
    assert scene_max<42000
    # Opaque keylines stay visible above the level's navigation colors.
    luminance=lambda rgb:sum(a*b for a,b in zip(rgb,(.2126,.7152,.0722)))
    backing=luminance((.006,.014,.031))
    ratios=[(luminance(c)+.05)/(backing+.05) for c in ((.16,1.,.91),(.31,.44,.52))]
    assert min(ratios)>7.
    print(f'PASS {len(counts)} models, {sum(counts.values())} triangles, peak {scene_max} installed, '
          f'map contrast {ratios[0]:.2f} ready and {ratios[1]:.2f} spent')
    CoastRunAudio.main(True)

if __name__=='__main__':audit()
