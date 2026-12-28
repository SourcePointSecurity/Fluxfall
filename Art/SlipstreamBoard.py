"""Three-distance field guide. Actual loaded C++ poses with painted swatches."""
import sys
sys.dont_write_bytecode=True
from SlipstreamStudy import *
from PIL import ImageDraw,ImageFont
def board():
    build()
    out=Image.new('RGB',(1500,960),'#111b2d')
    draw=ImageDraw.Draw(out)
    try:
        f=ImageFont.truetype('segoeuib.ttf',23)
        g=ImageFont.truetype('consola.ttf',17)
    except OSError:f=g=ImageFont.load_default()
    for row,t in enumerate(NAMES):
        y=row*240
        draw.rectangle((0,y,1500,y+238),fill=['#192b40','#162239'][row%2])
        draw.text((26,y+37),'0'+str(t) if t<10 else str(t),fill='#96b5ce',font=g)
        draw.text((25,y+71),NAMES[t].upper(),fill='#fff9df',font=f)
        draw.rectangle((27,y+118,104,y+124),fill='#'+skins[t][0])
        for i,(tier,frame,dim,cam,desc) in enumerate([(0,1,199,(1,-.25,-.26),'CLOSE'),(0,107,200,(1,.31,-.14),'WARNING'),(0,111,195,(1,-.58,.18),'RELEASE'),(0,124,198,(1,.6,.21),'HIT'),(1,32,137,(1,.01,-.09),'MID'),(2,32,82,(1,.01,-.09),'DISTANT')]):
            models['study']=assembled(t,tier,frame)
            icon=render('study',t,look=cam,N=max(240,dim*2)).resize((dim,dim),Image.Resampling.LANCZOS)
            x=285+i*204
            out.paste(icon,(x-dim//2,y+103-dim//2),icon)
            draw.text((x,y+214),desc,anchor='mm',font=g,fill='#aecfe1')
    out.save(HERE/'SlipstreamBoard.png')
if __name__=='__main__':board()
