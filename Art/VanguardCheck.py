"""Portable mesh parser, masks, animation and grayscale silhouette checks. Run after exporting and sampling."""
from VanguardStudy import *
from GalleriaPlanes import check
from PIL import Image
import re
def inspect():
    build()
    assert len(models)==88
    for n,items in models.items():
        assert not check(items),n
        raw=(OUT/(n+'.tri')).read_bytes()
        assert 0<len(raw)<=1024*1024 and re.fullmatch(rb'[-0123456789. \r\n\t]+',raw)
        assert all(re.fullmatch(rb'-?\d+(?:\.\d{1,3})?',x) for x in raw.split())
        c,v=read(n)
        assert 0<len(v)<=9300 and c.shape==(len(v),3) and v.shape[1:]==(3,3)
        assert np.isfinite(v).all() and np.abs(v).max()<=100
        assert len(list(tris(items)))==len(c)
        assert len({tuple(sorted(map(tuple,row))) for row in v})==len(v),n
        q=v.astype(np.float32)
        assert (np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])**2).sum(axis=1).min()>1e-9
        assert set(map(tuple,c[c[:,0]==255]))<={(255,240,255),(255,53,92)}
    for i in range(1,5):
        im=Image.open(OUT.parent/'Portraits'/('Vanguard%d.png'%i))
        assert im.size==(512,512) and im.mode=='RGBA'
        x,y,r,b=im.getbbox()
        assert min(x,y,512-r,512-b)>0 and b-y>360
        for l in [False,True]:
            n=0;cue=[]
            for k,c,q in pose(i,1,l):
                n+=len(c)
                if ((c==[255,53,92]).all(axis=1)).any():cue.append(k)
            assert cue==([1,2,13,14] if l else [3,4,15,16])
            assert n<=(1600 if l else 12000)
            ext=np.array([[np.min(a,axis=0),np.max(a,axis=0)] for a in [np.concatenate([q for k,c,q in pose(i,f,l)]).reshape((-1,3)) for f in range(1,211)]])
            assert min(ext[:,0,2])>=0 and max(ext[:,1,2])<(196 if i==4 else 207) and np.abs(ext[:,:,1]).max()<72.5
            print(names[i-1],int(l),n,'triangles','width max',round(np.max(ext[:,1,1]-ext[:,0,1]),2))
def plane():
    sys.path.insert(0,str(root/'Art'))
    import HighlineReview as hr
    hr.HERE=HERE
    sheet=hr.Sheet(5,4,192,236)
    for i in range(1,5):
        for j,(f,d,far) in enumerate([(31,870,0),(107,870,0),(107,1850,0),(107,1850,1),(107,3000,1)]):
            cam=(d,0,166-samples()[i,f][0][-1][0])
            axis=sub((0,0,103),cam)
            fov=math.degrees(2*math.atan(192/1920*math.tan(radians(47))))
            sheet.view((i-1)*5+j,view(i,f,far),axis,fov,cam)
    sheet.save('VanguardDistance')
    im=Image.open(HERE/'VanguardDistance.png').convert('L')
    im.save(HERE/'VanguardMono.png')
    reads=[]
    for i in range(4):
        def crop(k):
            return np.array(im.crop((192*k,236*i,192*(k+1),236*(i+1))))!=im.getpixel((0,0))
        a=crop(2);b=crop(3);c=crop(4)
        reads.append(c)
        overlap=(a&b).sum()/(a|b).sum()
        print(names[i],'near/far overlap',round(overlap,3),'30m grayscale coverage',c.sum())
        assert overlap>.72 and c.sum()>700
    print('pairwise 30m intersections', [round((a&b).sum()/(a|b).sum(),3)for i,a in enumerate(reads)for b in reads[:i]])
if __name__=='__main__':
    inspect();plane()

