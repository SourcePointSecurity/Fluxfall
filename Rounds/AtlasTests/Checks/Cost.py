"""Conservative projected sheet area at the normal 94 degree field of view.
Use full unoccluded triangles, no clipping or opacity threshold. Count an
overlap each time it is covered, even where the field hides the effect.
"""
from Geometry import *
from math import radians,tan
groups=controls()
def view(c,basis):
    p=basis[0]
    eye=np.array([0.,0.,1.66])
    aim=p[0]+np.array([0.,0.,[0.,129.,143.,3.][c]])@p[1:]-eye
    aim/=np.linalg.norm(aim)
    right=np.cross([0.,0.,1.],aim);right/=np.linalg.norm(right)
    up=np.cross(aim,right)
    return eye,np.column_stack([right,up,aim])
def area(q):
    a=q[:,:,2]
    assert a.min()>5.
    u=(.5/tan(radians(47.)))*q[:,:,:2]/a[:,:,None]
    u[:,:,1]*=16./9.
    left=u[:,1]-u[:,0];right=u[:,2]-u[:,0]
    return (.5*abs(left[:,0]*right[:,1]-left[:,1]*right[:,0])).sum()
samples=[[],[],[],[]]
for s in (here/'Views.csv').read_text().splitlines():
    row=np.fromstring(s,sep=' ')
    w,c,d,m,t,b=map(int,row[:6])
    basis=row[6:].reshape((-1,4,3))
    p=basis[0]
    eye,axes=view(c,basis)
    q=groups[c]['air']
    projected=q@(p[1:]@axes)+(p[0]-eye)@axes
    samples[c].append(area(projected))
lines=['Unclipped translucent coverage / 16:9 frame. Street centre, 94 deg horizontal, facing the set. Includes all overlaps.']
for c in (1,2,3):
    values=samples[c]
    lines.append(f'{groups[c]["name"]} views {len(values)} median {100*np.median(values):.2f}% upper {100*max(values):.2f}%')
print('\n'.join(lines))
(here/'Cost.txt').write_bytes(('\n'.join(lines)+'\n').encode('ascii'))
