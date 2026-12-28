from Railhead import *
ROOT=next(p for p in HERE.parents if (p/'Art/HighlineReview.py').exists())
sys.path.append(str(ROOT/'Art'))
import HighlineReview as hr
hr.HERE=HERE
def stream(i,kind,q=0):
    c=colors(i,True)
    def shell(k):
        for m,a,b,d in tris(models[filename(i,k)]):yield bytes.fromhex(c[m]),a,d,b
    yield from shell(kind)
    if kind=='car':
        for m,*vs in shell('rotor'):yield m,*(add(rot(v,2,q),(0,0,310))for v in vs)
if __name__=='__main__':
    build()
    sheet=hr.Sheet(2,4,685,282)
    for i in range(4):
        for j,look in enumerate([(-.7,1,-.41),(-.19,-1,.16)]):
            sheet.view(i*2+j,stream(i,'car',i*.58),look,origin=(0,0,226),scale=.422)
    sheet.save('RailheadStock')

    sheet=hr.Sheet(6,4,247,182)
    for i in range(4):
        for j in range(6):sheet.view(i*6+j,stream(i,'story'+str(j)),(-1,.096,-.075),origin=(0,0,148),scale=.53)
    sheet.save('RailheadStories')
    sheet=hr.Sheet(4,4,328,305)
    for i in range(4):
        for j,(kind,z,scale) in enumerate([('beacon',442,.32),('facade',271,.48),('portal',204,.45),('landing',92,1.48)]):
            sheet.view(j*4+i,stream(i,kind),(-1,.37,-.17),origin=(0,0,z),scale=scale)
    sheet.save('RailheadArchitecture')
