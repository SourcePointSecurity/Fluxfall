"""Read back weapon assemblies with the actual HUD panel sizes as drawing masks.
This is a CPU visibility proof for the art team. It does not simulate UE output.
"""
import sys
sys.dont_write_bytecode=True
from TallyLens import *

def show(cam,label,i,side,core,k,W=1920,H=1080,A=0,power=False,fov=None,**kw):
    fov=fov or hfov(i,A,power)
    im,m=shot(cam,i,side=side,core=core,k=k,W=W,H=H,A=A,power=power,fov=fov,**kw)
    unit=min(W/1280,H/720)
    u=W/unit;v=H/unit
    panel=ImageDraw.Draw(im,'RGBA')
    # Source/Flux/Interface.cpp, SpellUI.cpp, BrandView.cpp.
    def box(x,y,w,h,c=(9,20,36)):
        panel.rectangle(tuple(round(t*unit)for t in (x,y,x+w,y+h)),tuple(c)+(238,))
    for X in (30,u-342):
        box(X,v-116,312,88)
        box(X+18,v-44,274,3,(248,187,89))
    box(u-342,v-150,312,30)
    box(48,v-77,212,5,(96,235,216))
    for j in range(4):box(u-340,v-49-j*21,7,18,(251,158,69)if k==1 else(101,223,254))
    for X,L in [(-280,372),(97,183)]:box(u*.5+X,v-129,L,31)
    for X in [-165,3]:
        box(u*.5+X,v-94,162,66)
        box(u*.5+X+6,v-80,3,39,(116,139,199))
    box(u*.5-162,v-116,168,5,(147,142,249))
    cross(im)
    if m[0]:
        assert m[-1]>26*unit
        assert m[2]<W-342*unit or m[4]<H-181*unit
        if not A and W/H<=16/9:assert m[4]<H-129*unit
    im.save(QA/('Tally'+label+'.png'))
    print(label,prism[i][-1],round(fov,1),'HFOV',m.tolist())
    return im

def main():
    cam=Camera()
    try:
        frames=[
        ('RIFLE   /   94 DEG',show(cam,'Standard',0,0,0,1,tier=1)),
        ('COIL   /   108 DEG STRESS',show(cam,'WideFOV',9,7,4,2,fov=108,opening=1,swing=-14)),
        ('RIFLE   /   AIM',show(cam,'Scope',0,5,5,1,A=1,opening=1,tier=2,zoom=1)),
        ('TINE   /   MAGNIFIED AIM',show(cam,'Magnified',57,7,6,2,A=1,power=True,opening=1,zoom=2)),
        ('SNIPER   /   94 DEG',show(cam,'Sniper',5,8,6,2,opening=.4)),
        ('RIFLE   /   2.5:1',show(cam,'Cinema',0,7,6,2,W=2560,H=1024,opening=1)),
        ('RECEIVER   /   AIM CROP',show(cam,'Boost',0,0,0,1,A=1,power=True,opening=1)),
        ('SNIPER   /   MAGNIFIED CROP',show(cam,'Far',5,5,4,2,A=1,power=True,opening=.8))]
    finally:cam.close()
    sheet=Image.new('RGB',(1440,1740),(8,15,23))
    for j,(label,im)in enumerate(frames):
        im.thumbnail((716,403),Image.Resampling.LANCZOS)
        x=j%2*720;y=j//2*435
        sheet.paste(im,(x,y+(403-im.height)//2))
        ImageDraw.Draw(sheet).text((x+15,y+411),label,fill=(219,227,228))
    sheet.save(QA/'TallyView.png')

if __name__=='__main__':main()
