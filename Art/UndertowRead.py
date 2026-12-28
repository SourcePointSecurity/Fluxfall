"""Portable 2D coverage study. Projection from the player eye 19.3m plus both LOD thresholds, 4 rotations."""
from UndertowStudy import *
def footprint(components,angle,res=256,distance=1930):
    origin=(distance*cos(angle),distance*sin(angle),41)
    axis=unit(sub((0,0,318),origin))
    right=unit(cross(Z,axis));up=cross(axis,right)
    def proj(v):
        p=sub(v,origin)
        f=(2.35*res if distance<2000 else 960/np.tan(radians(47)))/dot(p,axis)
        return int(.5*res+dot(p,right)*f),int(.5*res-dot(p,up)*f)
    im=Image.new('L',(res,res))
    d=ImageDraw.Draw(im)
    for _,_,vs,fs in components:
        coords=[proj(v) for v in vs]
        for poly in fs:
            d.polygon([coords[k] for k in poly],fill=255)
    bb=im.getbbox()
    assert bb and min(bb[:2])>0 and max(bb[2:])<res
    return np.asarray(im)>0
def check(distance=1930):
    build()
    print(distance, "cm")
    study=Image.new('RGB',(4*260,4*260),(20,30,43))
    for i in range(4):
        scores=[]
        area=[]
        for theta in (0,37,91,168):
            a=assemble(i,theta)
            b=assemble(i,theta,True)
            for azimuth in range(0,180,30):
                near=footprint(a,radians(azimuth),distance=distance)
                far=footprint(b,radians(azimuth),distance=distance)
                score=np.logical_and(near,far).sum()/np.logical_or(near,far).sum()
                scores.append(score);area.append(far.sum()/near.sum())
                if theta==37 and azimuth in (0,30,60,90):
                    out=np.full((256,256,3),(20,30,43),np.uint8)
                    out[near]=(255,136,65)
                    out[far]=(68,204,235)
                    out[far&near]=(169,182,197)
                    study.paste(Image.fromarray(out),(2+260*(azimuth//30),2+260*i))
        print(names[i],'mean IoU %.3f floor %.3f  area %.3f to %.3f'%(np.mean(scores),min(scores),min(area),max(area)))
        assert np.mean(scores)>.89 and min(scores)>.85 and min(area)>.90
    if distance==3120:study.save(HERE/'UndertowRead.png')
if __name__=='__main__':
    for d in (1930,3120,3630):check(d)

