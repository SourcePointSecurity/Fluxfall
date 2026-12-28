"""Conservative animated clearance. Imported production transformations are in
cm from the native run. No live engine simulation. Aircraft broad-phase boxes
include the complete inclined hull, roll and every phase of propeller travel.
"""
from MeasureSite import *
packet=np.loadtxt(root/'Content'/'Models'/'estuary_packet.tri')[:,3:].reshape((-1,3))
wing=np.loadtxt(root/'Content'/'Models'/'estuary_sail.tri')[:,3:].reshape((-1,3))
bounds=np.vstack([packet,np.array([[x,y,z] for x in (-345,345)for y in (-345,345)for z in (250.,335.)])])
racks=np.vstack([t.min(0).min(0) for t in verts])
high=np.vstack([t.max(0).max(0) for t in verts])
parts=np.array(groups)
def gap(pos,r,base,roof):
    among=(high[:,2]>base)&(racks[:,2]<roof)&(high[:,0]>pos[0]-r)&(high[:,1]>pos[1]-r)&(racks[:,0]<pos[0]+r)&(racks[:,1]<pos[1]+r)
    solidCenter=np.abs(center-pos)
    misses=solidCenter<=np.einsum('ijk,ij->ik',np.abs(matrix),half)+[r,r,(roof-base)*.5]
    if among.any() or misses.all(axis=1).any():
        print('Contact',parts[among],center[misses.all(1)],pos,r,base,roof)
        raise SystemExit(1)
for j in range(1537):
    t=j/1536*math.pi*2+.1
    x=6990*math.cos(t)
    y=5380*math.sin(t)-1380*math.cos(t)
    z=2670+224*math.sin(t*2)
    # Expanded even at fastest speeds (less than 33 cm between samples).
    gap(np.array([x,y,z]),870,z-461,z+461)
# A courier must be able to clear the taller hanging lamps on the
# transfer route. It always rises before moving toward the next marker.
goals=[p for tag,p in marks if tag=='goal'][3:6]
station=[p for tag,p in marks if tag=='elite'][1]
home=station+[0,0,810]
# Include the full outside arc of the home orbit via 24 yaw samples.
total=0
for j in range(24):
    r=j*math.pi/12.
    way=[home+[310*math.cos(r),288*math.sin(r),0]]+[x+[0,0,273] for x in goals]
    for i,u in enumerate(way):
        for v in way:
            if (u==v).all():continue
            for s in range(41):
                a=s/40.
                q=u+(v-u)*a;q[2]=1650
                gap(q,156,1494,1806)
                total+=1
        gap(u,133,u[2]-135,u[2]+135)
print('Clearance passed, 1537 cargo poses and',total,'elevated courier poses')

