from Cistern import *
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
    if kind=='console':
        for m,*v in shell('valve'):yield m,*(add(rot(p,0,q),(22,0,106))for p in v)
def smaller():
    sheet=hr.Sheet(5,2,324,207)
    for i in range(2):
        for j in range(5):
            sheet.view(5*i+j,stream(i,'story'+str(j)),(-1,.09,-.09),origin=(42,0,145),scale=.594)
    sheet.save('CisternSigns')
    sheet=hr.Sheet(4,2,337,264)
    for i in range(2):
        for j,(name,scale,z) in enumerate(zip(('portal','facade','rib','console'),(.46,.435,.31,1.75),(200,269,222,68))):
            sheet.view(4*i+j,stream(i,name,.71),(-1,.24 if j!=3 else -.66,-.16),origin=(23 if j!=3 else 0,0,z),scale=scale)
    sheet.save('CisternWorks')
def hero():
    sheet=hr.Sheet(4,2,384,501)
    for i in range(2):
        for j in range(4):
            ang=(.23,1.06,-.45,.23)[j]
            sheet.view(4*i+j,stream(i,'base',ang,j==3),(-1,[.35,.81,-.21,.35][j],[.15,-.23,-.57,.15][j]),origin=(0,0,457),scale=.475)
    sheet.save('CisternHero')
def ranges():
    for n,prims in models.items():
        v=[p for _,_,ps,_ in prims for p in ps]
        print(n, len(list(tris(prims))), round(max(hypot(x,y) for x,y,z in v),2),[(round(min(c),2),round(max(c),2))for c in zip(*v)])
if __name__=='__main__':
    build();ranges();hero();smaller()


