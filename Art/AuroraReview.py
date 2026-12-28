"""Arrange native Blender camera passes in review sheets. No game dependencies."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import sys
sys.dont_write_bytecode=True
from AuroraForge import RIGS,LAMP,RARE,PALETTE,HERE
def board(kinds,cols,w,h,label,out):
    bg=(10,17,28);ink=(219,230,247)
    title=ImageFont.load_default(size=23)
    font=ImageFont.load_default(size=16)
    tiny=ImageFont.load_default(size=13)
    rows=6*len(kinds)//cols
    buf=Image.new('RGB',(cols*w+36,rows*(h+33)+92),bg)
    d=ImageDraw.Draw(buf)
    d.text((23,19),'FLUXFALL    /    AURORA',ink,font=title)
    d.text((24,49),label,(130,156,179),font=tiny)
    for i,n in enumerate(RIGS):
        name=n.title();tint=PALETTE[LAMP[i]]
        for j,k in enumerate(kinds):
            img=Image.open(HERE/('Aurora'+name+k+'.png')).convert('RGBA')
            if k=='Bench':
                x,y,a,b=img.getchannel('A').getbbox()
                assert min(x,y,img.width-a,img.height-b)>=5,(n,(x,y,a,b))
            col,row=(i*len(kinds)+j)%cols,(i*len(kinds)+j)//cols
            x=20+col*w;y=78+row*(h+33)
            panel=Image.new('RGB',(w-5,h),'#192432')
            grad=ImageDraw.Draw(panel)
            for r in range(h):
                v=1-abs(.4-r/h)
                grad.line((0,r,w,r),fill=(int(19+18*v),int(29+19*v),int(42+19*v)))
            img.thumbnail((w-5,h),Image.Resampling.LANCZOS)
            panel.paste(img,((w-img.width)//2,(h-img.height)//2),img)
            buf.paste(panel,(x,y))
            d.rectangle((x,y+h+5,x+4,y+h+20),fill=tint)
            caption=f'{47+i}   '+name.upper()
            if len(kinds)==1 and i in RARE:caption+='    /    '+RARE[i].upper()
            d.text((x+13,y+h+5),caption,ink,font=font)
            note={'Aim':'AIM','Hip':'READY','Load':'HANDOVER','Bench':'THREE-QUARTER','Detail':'REAR PLATE'}[k]
            d.text((x+w-11,y+h+6),note,(142,163,182),font=tiny,anchor='rt')
    buf.save(HERE/('Aurora'+out+'.png'))
if __name__=='__main__':
    board(['Bench'],2,688,363,'ASSEMBLIES     /     CLASSIC IRONS AND EXPEDITION PARTS     /     BLENDER','Foundry')
    board(['Detail'],2,645,326,'RECEIVER FINISH     /     CLOSE STUDY     /     BLENDER','Ornaments')
    if '--hero'not in sys.argv:
        board(['Hip','Aim','Load'],3,468,261,'EYE CAMERA     /     NATIVE OPTICS     /     LOADING HAND AT 21 PERCENT TRAVEL     /     BLENDER','Eyeline')
