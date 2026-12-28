"""Print-size alpha verification and compact paired review of the Blender camera studies."""
from PIL import Image
from pathlib import Path
home=Path(__file__).resolve().parent
out=Image.new('RGB',(1210,4*390),'#0c1422')
for i in range(4):
    for kind,width,x in [('car',798,0),('beacon',360,823)]:
        p=Image.open(home/('Railhead_'+kind+str(i)+'.png'))
        assert p.mode=='RGBA'
        left,top,right,bottom=p.getbbox()
        print(kind,i,'margin px:',min(left,top,p.width-right,p.height-bottom))
        q=p.resize((width,round(width*p.height/p.width)),Image.Resampling.LANCZOS)
        out.paste(q,(x,i*390+(390-q.height)//2),q)
out.save(home/'RailheadContact.png')
