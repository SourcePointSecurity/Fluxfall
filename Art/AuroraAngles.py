"""Evaluate reloading camera candidates using sampled weapon surface points."""
import numpy as np
from AuroraFit import *
def matrices(r):return np.array([spin(t,r)for t in (X,Y,Z)])
def compare(i):
    body=np.array(sorted(verts(assembled(i,rare=True))))
    mag=np.array(sorted(verts(read(RIGS[i]+'_mag'))))
    # Compare on the unskinned armature with free centered aiming. Refinement uses exact triangle projections.
    best=[]
    samples={}
    for j in (*range(3,18,2),20,24,42,*range(70,96,2)):
        p,u,r=grip(i,t=j/100)
        samples[j/100]=np.array(sorted(points('hand_'+p,u,r)))[::17]
    avg=math.tan(radians(47))
    for roll in (52,62,65,68,72,75):
        for pitch in (-9,-7,-5,-3,0):
            for yaw in (0,3,5,8,11,14,17,21,24):
                for z in (3.2,5.4,7.6,9):
                    scores=[];mags=[]
                    for a,palm in samples.items():
                        p,r=receiver(i,t=a,angle=(roll,pitch,yaw,z))
                        m=matrices(r)
                        d=np.concatenate((body[::29],palm))@m+p
                        smallest=((d[:,1]**2+d[:,2]**2)/d[:,0]**2).min()**.5
                        scores.append(smallest)
                        if .145<a<=.24:
                            shift,r,show=magazine(a,i)
                            d=(mag@matrices(r)+shift)@m+p
                            mags.append((d[:,2]>-d[:,0]*avg*.86/2.5).mean())
                    score=min(scores)
                    best.append((float(score),float(sum(mags)/len(mags)),(roll,pitch,yaw,z)))
    choose=lambda t:abs(t[2][0]-65)+abs(t[2][1]+5)+abs(t[2][2]-14)+abs(t[2][3]-3)
    large=[q for q in best if q[0]>.067]
    print(RIGS[i],len(large),'passing')
    print('Based on eye drop',sorted(large,key=choose)[:2])
    print('Including exchange',sorted(large,key=lambda t:-t[1]*44+choose(t))[:4])
    print('Maximum center',sorted(best,reverse=True)[:1])
for family in ((4,5)if '--hands'in sys.argv else range(6)):compare(family)
