"""Inspect rendered bounds and build a contact sheet of the CPU studio renders."""
from pathlib import Path
from PIL import Image, ImageStat
root=Path(__file__).resolve().parent
sheet=Image.new('RGB',(1894,1176),(18,26,40))
for i in range(2):
    row=12+582*i
    for name,x,y,w,h in [('hero',12,row,469,558),('Walk',492,row,820,558),('Gallery',1324,row,558,274),('Station',1324,row+284,558,274)]:
        path=root/('Cistern_'+name+str(i)+'.png')
        img=Image.open(path).convert('RGBA')
        if name=='hero':
            assert img.size==(792,946)
            l,t,r,b=img.getchannel('A').getbbox()
            assert min(l,t,img.width-r,img.height-b)>5
            print(path.name,'edge clearance',l,t,img.width-r,img.height-b)
        else:
            assert img.size==(1152,788)
            assert min(ImageStat.Stat(img).stddev[:3])>20
            if name!='Walk':
                img=img.crop((0,112,img.width,img.height-112))
        img.thumbnail((w,h),Image.Resampling.LANCZOS)
        sheet.paste(img,(x+(w-img.width)//2,y+(h-img.height)//2),img)
sheet.save(root/'CisternBoard.png')
