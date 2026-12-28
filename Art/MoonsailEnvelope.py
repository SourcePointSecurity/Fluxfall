"""Build exact extremum supports for the native stress pass (requires SciPy)."""
import sys
sys.dont_write_bytecode=True
from MoonsailPoses import *
from scipy.spatial import ConvexHull
output=ART.parent/'QA'/'MoonsailHull.txt'
output.parent.mkdir(exist_ok=True)
count=0
with output.open('w',encoding='ascii',newline='\n') as f:
    for j in range(len(joints)):
        verts=np.concatenate([vertices(tag(j,l))for l in [True,False]])
        vs=verts[ConvexHull(verts).vertices]
        print(len(vs),file=f)
        np.savetxt(f,vs,fmt='%.3f')
        count+=len(vs)
print('Exact convex envelope vertices',count)
