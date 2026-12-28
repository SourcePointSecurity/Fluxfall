from BattalionPose import *
sys.path.append(str(LEGACY.parent.parent/'Art'))
import HighlineReview as hr
hr.HERE=HERE
def source(t,n,f):
    tint(t)
    for mat,a,c,b in tris(assembled(t,n,f)if n>=0 else legacy(t)):
        yield bytes.fromhex(palette[mat]),a,b,c
build()
sheet=hr.Sheet(7,5,190,222)
for i,t in enumerate(TYPES):
    for j,(n,f) in enumerate([(-1,1),(0,1),(0,107),(1,107),(2,107)]):
        sheet.view(i+7*j,source(t,n,f),look=(-1,-.13,-.03),origin=(0,0,11),scale=.91)
sheet.save('BattalionRead')
# Frustum crop keeps the same pixel scale as 1920 at horizontal FOV 94.
from math import atan,degrees,tan
fov=degrees(2*atan(352/1920*tan(radians(47))))
pers=hr.Sheet(7,3,352,375)
for i,t in enumerate(TYPES):
    for j,(n,f,d) in enumerate([(0,111,790),(1,107,1470),(2,107,2900)]):
        eye=(d/SCALE[t],0,166/SCALE[t]-85)
        pers.view(i+7*j,source(t,n,f),look=sub((0,0,7),eye),origin=eye,fov=fov)
pers.save('BattalionDistance')
def footprint(t,n,d,f):
    frame=hr.Sheet(1,1,352,375)
    eye=(d/SCALE[t],0,166/SCALE[t]-85)
    frame.view(0,source(t,n,f),look=sub((0,0,7),eye),origin=eye,fov=fov)
    return {i for i in range(0,len(frame.pixels),3)if frame.pixels[i:i+3]!=b'19H'}
for n,d in [(0,855),(1,2150)]:
    samples=[]
    for t in TYPES:
        for f in (1,107,111):
            a,b=(footprint(t,j,d*SCALE[t],f)for j in (n,n+1))
            samples.append((len(a&b)/len(a|b),len(b)/len(a),t,f))
    print(n,'silhouette IoU worst',min(samples),'mean',sum(i[0]for i in samples)/len(samples),
             'areas ratio',min(i[1] for i in samples),max(i[1] for i in samples))
    assert min(samples)[0]>.83
