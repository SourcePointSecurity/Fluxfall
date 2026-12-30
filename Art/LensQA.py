"""Check every emitted sight against all receiver fits at both slide extremes.
The inspection reads the actual shipped files and never writes assets.
"""
import sys
sys.dont_write_bytecode=True
from OculusFit import radius,travel,np
from OculusData import rows,asset
from LensMill import build,G,labels,partition,source,manifest
import math
import re

def model(name,panels):
    path=asset('optic_'+name)
    assert path.stat().st_size<=1024*1024
    rows=np.fromstring(path.read_bytes(),sep=' ').reshape(-1,12)
    expected=np.array([list(bytes.fromhex(G.palette[m]))+sum(map(list,t),[])for m,t in G.faces(panels)])
    assert np.array_equal(rows,expected),name+' geometry needs regeneration'
    xyz=rows[:,3:].reshape(-1,3,3).astype(np.float32)
    assert np.isfinite(xyz).all() and abs(xyz).max()<=6.
    area=np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0])
    assert (area**2).sum(axis=1).min()>1.e-15
    assert abs(xyz[:,:,2].min()+3.33)<.0001
    start,power=partition[name]
    first=sum(len(x)-2 for _,x in panels[:start])
    assert 0<first<len(xyz)-20 and len(xyz)-first<150 and power!=0
    assert any(ink in G.signals for ink,_ in panels[start:]),name
    return xyz.astype(float)

def pointer(name,panels,mesh):
    start,power=partition[name]
    fixed=sum(len(x)-2 for _,x in panels[:start])
    poses=[]
    for portion in np.linspace(0.,1.,9):
        moving=mesh[fixed:].copy()
        if power<0:
            a=math.radians(-power*portion)
            moving[:,:,1:]=moving[:,:,1:]@np.array([[math.cos(a),math.sin(a)],[-math.sin(a),math.cos(a)]])
        else:moving[:,:,2]+=power*portion
        poses.append(moving)
    return np.concatenate(poses)
def audit():
    N=0
    designs=build()
    assert source.read_text()==manifest(designs),'LensParts.inl needs regeneration'
    for tag,panels in designs.items():
        mesh=model(tag,panels)
        sweep=pointer(tag,panels,mesh)
        clearance=100.;near=100.
        for j,(weapon,x,z,top,width,group,fits) in enumerate(rows):
            length,scale,r,floor=fits[0]
            shell=mesh*(length,scale,scale)
            dial=sweep*(length,scale,scale)
            for travel_distance in (0,travel[j]):
                eye=38+x-travel_distance
                opening=radius(shell,dx=eye)
                if radius(dial,dx=eye)<opening-.00001:
                    raise ValueError((tag,weapon,'indicator occludes clear aperture'))
                result=opening*eye/r
                if result<.9999:raise ValueError((tag,weapon,result))
                clearance=min(clearance,result)
                near=min(near,eye+shell[:,:,0].min())
                N+=1
        assert near>8
        print(f'{tag:<10}  {len(mesh):5} triangles   aperture {clearance:5.3f}x   closest {near:5.2f}cm')
    print(f'PASS    {N} receiver and slide combinations / {N*9} moving index checks')
if __name__=='__main__':audit()
