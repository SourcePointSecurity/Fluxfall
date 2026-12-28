from math import atan,tan,degrees
from PIL import Image
from CisternStudy import *
def projection():
    build()
    w,h=308,223
    sheet=hr.Sheet(4,4,w,h)
    observations=[(820,-220,166,285),(1170,281,678,407),(3000,-225,166,1280),(3000,-225,166,1280)]
    for i in range(2):
        for t in range(2):
            for j,(x,y,z,lens) in enumerate(observations):
                a=[.28,-1.84,.21,-.7][2*i+t]
                sheet.view(4*j+2*i+t,stream(i,'base',a,j==3),(-x,-y,450-z),degrees(2*atan(w/lens*tan(radians(47)))),(x,y,z))
    sheet.save('CisternCamera')
    def mask(sheet,w,h,k=0,j=0,cols=2,rows=1):
        im=Image.frombytes('RGB',(w*cols,h*rows),bytes(sheet.pixels))
        return {(u,v)for u in range(w)for v in range(h) if im.getpixel((u+w*k,v+j*h))!=(49,57,72)}
    for i in range(4):
        a,b=[mask(sheet,w,h,i,j,4,4) for j in (2,3)]
        score=len(a&b)/len(a|b)
        print('30 m',names[i//2],len(a),len(b),round(score,4))
        assert score>.72 and min(len(a),len(b))>7000
    for i in range(2):
        scores=[]
        for j in range(12):
            t=tau*j/12; cam=(6000*cos(t),6000*sin(t),678 if j%2 else 166)
            look=sub((0,0,462),cam)
            rotor=t*2.5 if not i else radians(45)*sin(t*3)
            sheet=hr.Sheet(2,1,116,118)
            for lo in [False,True]:
                sheet.view(int(lo),stream(i,'base',rotor,lo),look,degrees(2*atan(116/1280*tan(radians(47)))),cam)
            a,b=[mask(sheet,116,118,k) for k in range(2)]
            scores.append(len(a&b)/len(a|b))
        print('60 m',names[i],round(min(scores),3),round(sum(scores)/len(scores),3))
        assert min(scores)>.7
        sheet=hr.Sheet(1,1,256,88)
        sheet.view(0,stream(i,'rail'),(-1,0,0),origin=(0,0,44),scale=1.)
        gap=1-len(mask(sheet,256,88,0,0,1,1))/(256*88)
        print('rail clear fraction',round(gap,3))
        assert gap>.34
if __name__=='__main__':projection()
