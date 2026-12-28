"""Check key art outputs, create splash crops and a review sheet."""
from pathlib import Path
from PIL import Image,ImageStat,ImageChops
here=Path(__file__).resolve().parent
def read(n):return Image.open(here/(n+'.png'))
def thumb(img,w,h):return img.resize((w,h),Image.Resampling.LANCZOS)
canvas=Image.new('RGB',(1620,720),(5,16,31))
for n,sz,where,px in [('Banner',(2560,1080),(12,13),(1088,459)),('Cover',(1600,2200),(1110,13),(501,689))]:
    img=read(n);plain=read(n+'Clean')
    assert img.size==sz==plain.size and img.mode==plain.mode=='RGB'
    box=ImageChops.difference(img,plain).getbbox()
    assert box and min(box[0],box[1],sz[0]-box[2],sz[1]-box[3])>40
    print(n,img.size,'Logo bounds',box)
    assert min(ImageStat.Stat(img).stddev)>28
    canvas.paste(thumb(img,*px),where)
    if n=='Banner':
        crop=img.crop((2,91,2558,943))
        gray=plain.convert('L').crop((32,145,838,902))
        print('Left placement grayscale mean, maximum',round(ImageStat.Stat(gray).mean[0]),gray.getextrema()[1])
        for w in (600,1200):
            small=thumb(crop,w,w//3)
            small.save(here/('Splash'+str(w)+'.png'))
            if w==600:canvas.paste(small,(12,488))
    else:canvas.paste(thumb(plain,156,214),(940,488))
icon=read('Pennant')
assert icon.size==(1024,1024)
assert {16,24,32,48,64,128,256}==set(n[0]for n in Image.open(here/'Pennant.ico').ico.sizes())
canvas.paste(thumb(icon,208,208),(646,486))
canvas.save(here/'ReleaseSheet.png')
