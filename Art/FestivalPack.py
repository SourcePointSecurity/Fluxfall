"""Pack the ten Blender renders, including two prefiltered card scales and separately deployable tabs."""
from pathlib import Path
from PIL import Image,ImageFilter,ImageChops
import sys
here=Path(__file__).resolve().parent
qa=here.parent/'QA'
draft='--draft' in sys.argv
dst=qa if draft else here.parent/'Content/Portraits'
dst.mkdir(parents=True,exist_ok=True)
output=dst/'Festival.png'
N=256 if draft else 768
step=N//256
images=[]
for k in range(10):
    im=Image.open(qa/(('Draft' if draft else 'Mint')+str(k)+'.png'))
    assert im.size==(N,N) and im.mode=='RGBA'
    images.append(im)
def res(im,n):
    return im.resize((n,n),Image.Resampling.LANCZOS)
def glow(i):
    # The halo derives from the actual shape of each raised piece of glass.
    halo=i.convert('RGBa').filter(ImageFilter.GaussianBlur(3.7*step))
    h=halo.convert('RGBA')
    h.putalpha(h.getchannel('A').point(lambda x:round(.44*x)))
    return Image.alpha_composite(h,i)
def final(i,s):
    plate=images[i]
    back=images[8].copy()
    if s:
        active=N//2 if s==1 else N
        back.paste(images[7].crop((0,0,active,N)),(0,0))
    face=Image.alpha_composite(back,plate)
    if s:
        face.alpha_composite(glass.crop((0,0,active,N)),(0,0))
    else:
        # An unearned plaque reads as blued steel, with the two empty enamel beds retained.
        y=face.convert('L')
        face=Image.merge('RGBA',tuple(y.point(lambda x:round(x*k)) for k in (.594,.719,.806))+(face.getchannel('A'),))
    return face
def bounds(i):
    return i.getchannel('A').point(lambda x:255 if x>=24 else 0).getbbox()
def pad(i):
    # Transparent RGB extends one pixel beyond the actual silhouette to avoid black seams on linear filtering.
    a=i.getchannel('A')
    mask=a.point(lambda x:255 if x>3 else 0)
    rgb=Image.new('RGB',i.size)
    rgb.paste(i.convert('RGB'),(0,0),mask)
    out=Image.composite(i.convert('RGB'),rgb.filter(ImageFilter.MaxFilter(3)),mask)
    out.putalpha(a)
    return out
glass=glow(images[9])
atlas=Image.new('RGBA',(1024,1024))
taken=Image.new('1',atlas.size)
def store(i,x,y,margin=1):
    assert x>=0 and y>=0 and x+i.width<=1024 and y+i.height<=1024
    box=(x,y,x+i.width,y+i.height)
    assert not taken.crop(box).getbbox()
    taken.paste(1,box)
    l,t,r,b=bounds(i)
    assert min(l,t,i.width-r,i.height-b)>=margin,(x,y,l,t,r,b,i.size)
    atlas.paste(pad(i),(x,y))
for j in range(8):
    store(res(images[j] if j<7 else glass,256),j%4*256,j//4*256,5)
    # Match the animated layer resolution to the HUD. A 256 px source aliased
    # visibly at 82 px and shimmered just before the switch to the 112 px still.
    if j<5:pos=(j*112,848)
    elif j<7:pos=(792+(j-5)*112,730)
    else:pos=(560,848)
    store(res(images[j] if j<7 else glass,112),*pos,2)
for k in range(4):
    tab=res(images[7 if k>=2 else 8],256)
    left=48+80*(k%2)
    piece=tab.crop((left,164,left+80,256))
    store(piece,792+(k%2)*94,512+(k//2)*109,0)
for j in range(7):
    for s in range(3):
        i=final(j,s)
        store(res(i,112),112*j,512+112*s,2)
        k=s*7+j
        store(res(i,56),672+56*k if k<6 else 56*(k-6),848 if k<6 else 960,1)
atlas.save(output,compress_level=9)
print(output,output.stat().st_size,'bytes;',taken.histogram()[1],'pixels')
for size in (50,90,192):
    canvas=Image.new('RGB',(7*size,3*size),(8,16,30))
    for j in range(7):
        for s in range(3):
            if size==192:i=res(final(j,s),192)
            else:
                if size==50:
                    k=s*7+j
                    x=672+56*k if k<6 else 56*(k-6);y=848 if k<6 else 960;n=56
                else:x=j*112;y=512+s*112;n=112
                i=atlas.crop((x,y,x+n,y+n)).resize((size,size),Image.Resampling.BILINEAR)
            canvas.paste(i,(j*size,s*size),i)
    canvas.save(qa/('Festival'+str(size)+'.png'))
