from Skyvault import *
root=next(p for p in HERE.parents if (p/'Art/HighlineReview.py').exists())
sys.path.append(str(root/'Art'))
import HighlineReview as hr
hr.HERE=HERE
def stream(i,kind,q=0,far=False):
    c=colors(i,True)
    def shell(k):
        for m,a,b,d in tris(models[filename(i,k,far)]):yield bytes.fromhex(c[m]),a,d,b
    yield from shell(kind)
    if kind=='base':
        for m,*v in shell('rotor'):yield m,*(add(rot(p,2,q),(0,0,470))for p in v)
def hero():
    sheet=hr.Sheet(4,2,338,444)
    for i in range(4):
        for j in range(2):
            sheet.view(4*j+i,stream(i,'base',(-.49,.12,.5,.04)[i],j),(-1,.54,-.2),origin=(0,0,457),scale=.417)
    sheet.save('SkyvaultStudy')
def ranges():
    for n,prims in models.items():
        v=[p for _,_,ps,_ in prims for p in ps]
        print(n, len(list(tris(prims))), round(max(hypot(x,y) for x,y,z in v),2),[(round(min(c),2),round(max(c),2))for c in zip(*v)])
if __name__=='__main__':
    build();ranges();hero()


def sheets():
    sheet=hr.Sheet(4,6,314,211)
    for i in range(4):
        for j in range(6):sheet.view(4*j+i,stream(i,'story'+str(j)),(-1,.13,-.12),origin=(40,0,147),scale=.63)
    sheet.save('SkyvaultStories')
    sheet=hr.Sheet(4,4,318,262)
    for i in range(4):
        for j,(k,h,s) in enumerate([('facade',270,.427),('portal',205,.423),('awning',90,.411),('console',80,1.43)]):
            sheet.view(4*j+i,stream(i,k),(-1,.31,-.46 if j==2 else -.18),origin=(109 if j==2 else 0 if j==3 else 40,0,h),scale=s)
    sheet.save('SkyvaultArchitecture')
def camera():
    import math
    from PIL import Image
    w,h=284,214
    sheet=hr.Sheet(4,4,w,h)
    for i in range(4):
        for j,(x,y,z,lens) in enumerate([(820,-230,166,288),(1120,442,526,407),(3000,-225,166,1280),(3000,-225,166,1280)]):
            sheet.view(4*j+i,stream(i,'base',(.45,.25,.95,.18)[i],j==3),(-x,-y,450-z),math.degrees(2*math.atan(w/lens*math.tan(math.radians(47)))),(x,y,z))
    sheet.save('SkyvaultCamera')
    im=Image.frombytes('RGB',(w*4,h*4),bytes(sheet.pixels))
    for i in range(4):
        def mask(j):
            return {(u,v)for u in range(w)for v in range(h)if im.getpixel((w*i+u,h*j+v))!=(49,57,72)}
        a,b=mask(2),mask(3)
        score=len(a&b)/len(a|b)
        print(names[i],len(a),len(b),round(score,4))
        assert score>.65 and min(len(a),len(b))>7000
if __name__=='__main__':sheets();camera()


def angles():
    # A 60 m effective center crop of 1280 x 720, same 94 degree horizontal lens.
    from math import atan,tan,degrees
    from PIL import Image
    for i in range(4):
        scores=[]
        for j in range(8):
            t=tau*j/8; cam=(6000*cos(t),6000*sin(t),526 if j%2 else 166)
            look=sub((0,0,462),cam)
            rotor=t*2.5 if i in [0,2] else radians(35)*sin(t*3)
            sheet=hr.Sheet(2,1,116,118)
            for lo in [False,True]:
                sheet.view(int(lo),stream(i,'base',rotor,lo),look,degrees(2*atan(116/1280*tan(radians(47)))),cam)
            im=Image.frombytes('RGB',(232,118),bytes(sheet.pixels))
            a,b=[{(u,v)for u in range(116)for v in range(118) if im.getpixel((u+offset,v))!=(49,57,72)}for offset in [0,116]]
            scores.append(len(a&b)/len(a|b))
        print('60m',names[i],round(min(scores),3),round(sum(scores)/len(scores),3))
        assert min(scores)>.65
if __name__=='__main__':angles()

