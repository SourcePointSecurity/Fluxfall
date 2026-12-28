"""Compare opaque silhouettes for the high and distance .tri files. Pillow, no engine."""
from TransitQA import *
from PIL import Image, ImageDraw, ImageChops
def raster(rows,center,scale,cam):
    x=unit(cross(Z,cam))
    y=unit(cross(cam,x))
    im=Image.new('1',(384,384))
    draw=ImageDraw.Draw(im)
    def project(v):
        d=sub(v,center)
        return (192+scale*dot(x,d),192+scale*dot(y,d))
    for _,*tri in rows:draw.polygon([project(v) for v in tri],fill=1)
    return im
def compare(key):
    rows=[read('relay_'+key+tag) for tag in ('','_lo')]
    x,y,z,*_=LIMITS[key]
    center=(0,0,z*.5)
    scale=181/math.sqrt(x*x+y*y+z*z*.25)
    result=[]
    for az in range(0,360,45):
        for elev in (-20,5,45,85):
            v=rot((math.cos(radians(elev)),0,math.sin(radians(elev))),2,radians(az))
            a,b=[raster(t,center,scale,v) for t in rows]
            aa=ImageChops.logical_and(a,b).histogram()[-1]
            bb=ImageChops.logical_or(a,b).histogram()[-1]
            result.append((aa/bb,az,elev))
    print(key,'mean',round(sum(r[0] for r in result)/len(result),4),'worst',min(result))
    assert min(result)[0]>.93
if __name__=='__main__':
    for key in LIMITS:compare(key)
