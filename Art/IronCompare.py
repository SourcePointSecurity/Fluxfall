from IronFit import *
from PIL import Image,ImageDraw
sheet=Sheet(3,3,610,343)
for i in range(3):
    for j,(angle,t) in enumerate([(RELOAD[i],.21),(RELOAD[i],.59),(RELOAD[i],.78)]):
        sheet.view(i*3+j,pose(i,t=t,angle=angle,modules=i+1),(1,0,0),94)
im=Image.frombytes('RGB',(sheet.width,sheet.height),bytes(sheet.pixels));d=ImageDraw.Draw(im)
for i in range(3):
    for j,(angle,t) in enumerate([(RELOAD[i],.21),(RELOAD[i],.59),(RELOAD[i],.78)]):
        x,y=j*610,i*343
        d.rectangle((x,y,x+609,y+342),outline='#768b9e')
        d.rectangle((x+5,y+5,x+222,y+28),fill='#17263a')
        d.text((x+11,y+10),f'{RIGS[i].upper()}     {angle[0]:+d} degrees     T {t:.2f}',fill='#d9eeff')
        d.line((x,y+282,x+609,y+282),fill='#47678d')
        r=22.77
        x+=305;y+=171.5
        d.ellipse((x-r,y-r,x+r,y+r),outline='#ffff96',width=2)
im.save(HERE/'IronExchange.png')
im.thumbnail((1220,720));im.save(HERE/'ExchangeSmall.png')

