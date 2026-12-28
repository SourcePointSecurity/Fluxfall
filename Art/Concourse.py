"""Concourse relief furniture and rail trade workshop panels. Run from Python or ConcourseStudio.py."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ConcourseForms import *

names=('optic','press','aid','grow','folio')
# Shade values are real sRGB. ffxxxx is reserved for light. The dark base,
# trade enamel, brass, porcelain, instrument glass and handset vary by shop.
palettes=(
'151935 292d55 535482 6b5dd2 988de7 416095 916334 e2ad52 f6e4be 98cbfa ffca62 ffebbe',
'201f2e 473034 814035 c75732 e88c4f 345e65 9b5c3d e9af6a f4dbc2 74d3c5 ff8450 ffdeb5',
'111e37 153552 1b5680 1a83aa 36c0d1 418496 994d36 e7905e e5efdb 68d5c6 ff63ec ffdfff',
'152931 254146 345953 46805a 83b95a 30596a 99614a dda451 f6e4c0 e8a4c4 ff92b6 ffe6b1',
'101635 122447 265077 39789f 72b6b2 394767 9b543a e59755 efdfab 86d8d5 ff63ec ffdb8d')
channels=('dark','ink','body','coat','light','blue','oxide','gold','paper','tube','lit','key')
dark,ink,body,coat,light,blue,oxide,gold,paper,tube,lit,key=channels
colors=[dict(zip(channels,v.split())) for v in palettes]
dimensions=dict(desk=(360,245),header=(640,115),tag=(156,60),shutter=(550,195),rib=(114,410),vent=(400,80))
def mark(i,k):part('cc_'+names[i]+'_'+k)
def strip(m,x,y,z,w,h,d=1,label='Stripe'):
    box(m,x,y,z,d,w,h,label)
def sheet(m,x,y,z,w,h,b=0,d=2,label='Enamel'):
    face(m,x,y,z,d,w,h,b,label)
def pipe(m,x,p,q,w,d=1.3,label='Wiring'):
    delta=[a-b for a,b in zip(q,p)]
    s=w/(2*hypot(*delta))
    a=delta[1]*s;b=-delta[0]*s
    plate(m,x,d,[(y+a*k,z+b*k) for (y,z),k in [(p,-1),(p,1),(q,1),(q,-1)]],label)
def dial(m,x,y,z,r,d=1.2,n=12):
    hub(m,(x,y,z),r,d,n,X,'Dial')
def ring(m,x,y,z,r,w,d=1.1,n=16,arc=(0,tau)):
    rim(m,(x,y,z),r,w,d,n,0,arc)
def fern(x,y,z,a,r,w,m):
    def f(p,t):return y+r*p*cos(a)-w*t*sin(a),z+r*p*sin(a)+w*t*cos(a)
    plate(m,x,1.62,[f(0,0),f(.33,-1),f(.72,-.81),f(1,0),f(.61,.92),f(.27,.74)],'Leaf')
    pipe(paper,x+1.01,f(.05,0),f(.77,-.08),1.63,.69)
def digit(x,y,z,n,s=1,m=paper):
    for a in ['abcdef','bc','abdeg','abcdg','bcfg','acdfg','acdefg','abc','abcdefg','abcdfg'][n]:
        j='abcdefg'.index(a)
        yy,zz=[(0,16),(8,8),(8,-8),(0,-16),(-8,-8),(-8,8),(0,0)][j]
        strip(m,x,y+yy*s,z+zz*s,(5 if yy else 18)*s,(13 if yy else 4.1)*s,.69,'Route number')
def cuts(x,y,z,w,s=1,m=paper):
    for j in range(w):pipe(m,x,(y+j*13*s,z),(y+(j*13+9)*s,z+16*s),6*s,.65,'Caution')
def scratched(x,y,z,turn=1,m=oxide):
    for i,(q,d) in enumerate(((0,27),(3,19),(7,8))):
        plate(m,x,.48,[(y,z+q),(y+d*turn,z+q-1.44),(y+turn*(d*.64),z+q+.71)],'Spall')
def icon(i,x,y,z,r):
    if i==0:
        for s in sides:
            a=pi/2 if s>0 else 3*pi/2
            ring(gold,x,y,z,r,.14*r,n=7,arc=(a-1.31,a+1.31))
        dial(lit,x+.61,y,z,r*.43,1.26,8)
        pipe(paper,x+1.39,(y-r*.66,z-r*.66),(y+r*.66,z+r*.66),r*.116,.5)
    if i==1:
        for s in sides:
            for d in sides: pipe(gold,x+(s*d)*.21,(y+s*r,z),(y+s*r*.36,z+d*r*.76),r*.27)
        strip(lit,x+.14,y,z,r*.34,r*.81)
    if i==2:
        for j in (0,1):strip(key,x+j*.2,y,z,r*(.6 if j else 1.88),r*(1.88 if j else .6))
    if i==3:
        fern(x,y-r*.14,z-r*.18,.96,r*1.24,r*.34,key)
        fern(x+.17,y-r*.14,z-r*.66,2.4,r*.97,r*.27,tube)
        strip(gold,x+.91,y-r*.14,z-.49*r,.13*r,.95*r)
    if i==4:
        # Paired enameled folios with spine and brightly cut pages.
        for j in sides:
            plate(paper,x,1.47,[(y+j*r*s,z+r*t) for s,t in ((.08,-.52),(.84,-.32),(.84,.6),(.08,.41))])
            for k in (-.24,0,.24):pipe(blue,x+1,(y+j*r*.24,z+r*k),(y+j*r*.7,z+r*(k+.115)),r*.08,.64)
        strip(key,x+.15,y,z,r*.093,r*.96)
        strip(gold,x+.45,y,z-r*.72,1.52*r,.108*r)
def desk(i):
    mark(i,'desk')
    sheet(ink,3,0,122.5,360,245,17,8,'Cast bezel')
    sheet(body,7,-2,119,345,228,16,5)
    sheet(dark,9.4,-16,118,299,177,15,4,'Niche')
    sheet(ink,11.4,-15,119,281,155,13,2)
    strip(gold,10,12,222,303,6)
    strip(key,10.63,3,211,213,7)
    strip(blue,11,-12,16,245,8)
    # A low tray rail, two chromed latch blades and worn rubber corner pads.
    strip(oxide,12.86,-16,34.7,286,9,3.13)
    strip(gold,14.47,-16,38,269,3)
    for s in sides:
        strip(dark,12.71,109*s-13,26,28,32,5.5)
        strip(gold,15.18,109*s-13,26,21,25,2.6)
        strip(paper,16.71,109*s-13,31,17,7)
        strip(dark,16.61,109*s-13,21,12,5)
        strip(light,9.82,s*161,186,12,22)
        for k in sides:
            strip(ink,11.27,163*s,121+98*k,6,1.77,.62)
    for j in range(7):
        strip(oxide,11.79,-65+j*18,16,7,6)
    scratched(10.09,-156,188)
    scratched(7.45,35,235,-1)
    scratched(15.46,139,32,-1,dark)
    for j in range(7):
        strip(lit if j in (0,1,5) else dark,11.1,152,64+j*18,22,9)
    for j in (0,1):
        digit(11.5,-137+j*16,216,(i+1)*j,.58)
    for s in sides:
        for k in sides:dial(paper,9.79,163*s,121+98*k,4.95,1.64,6)
    cuts(10.8,116,205,4,.83)
    scratched(9.94,-158,20,1)
    if i==0:
        # Observatory rangefinder with indexed brass declination plate.
        y=-52;z=118
        dial(blue,12.53,y,z,71,2.13,18)
        ring(gold,13.72,y,z,70,5,n=24)
        ring(tube,13.87,y,z,52,2.79,n=20)
        for j in range(12):
            a=tau*j/12
            pipe(key if j%3==0 else paper,13.94,(y+55*cos(a),z+55*sin(a)),(y+63*cos(a),z+63*sin(a)),4.83)
        beam(oxide,(14,y-22,z-51),(14,y+20,z+49),2.52,n=4)
        pipe(gold,15.26,(y-44,z-31),(y+42,z+29),18,2.1)
        pipe(lit,15.95,(y-42,z-27),(y+43,z+32),5,1.65)
        dial(paper,16.34,y,z,14,1.25,10)
        for j in range(3):
            strip(gold if j==1 else tube,13,75,92+j*14,66-12*j,6)
        icon(i,13.78,72,154,24)
        for j in range(5):strip(paper,13,40+j*16,64,10,8+j*2)
    elif i==1:
        # Trident press with a partially retracted middle cylinder.
        for j in (-1,0,1):
            y=-18+j*84;z=65+(1-abs(j))*24
            sheet(oxide,12.47,y,117,66,139,9,2.25)
            sheet(coat,13.77,y,146,58,72,8,2.19)
            dial(dark,14.91,y,151,23,1.24,12)
            dial(paper,15.56,y,151,18,.8,10)
            pipe(ink,16.35,(y,145),(y+j*9,163),4)
            strip(dark,13.78,y,83,56,49)
            strip(tube,14.71,y,(z+114)/2,24,114-z)
            strip(gold,15.21,y,z,57,14)
            strip(paper,15.35,y+6,(z+114)/2,4,112-z)
            for s in sides:
                strip(ink,16.2,y+19*s,z,6,6)
                strip(oxide,16.52,y+s*14,112,7,6)
            strip(oxide,16.63,y,z-4,52,3)
            dial(gold,16.83,y,147,4,1.43,6)
            strip(lit,15.38,y,117,52,7)
        strip(blue,14.13,-18,49,244,7)
    elif i==2:
        # Archive medical cabinet, serum readers, hose and portable rescue case.
        sheet(paper,13,-71,112,131,101,14,3.4,'Rescue case')
        sheet(coat,14.94,-71,112,117,87,11,2.26)
        icon(2,16.54,-71,116,30)
        for s in sides:
            strip(gold,15.32,-71+s*21,169,8,15)
            strip(ink,15.52,-71+s*47,86,10,16)
        strip(paper,15.7,-71,177,48,7)
        for j in range(3):
            y=24+j*36
            sheet(blue,13.55,y,118,28,116,7,2.8)
            sheet(tube,14.71,y,119,17,98,5,1.34)
            strip(key,15.7,y,83+j*7,12,21+14*j)
            for k in range(5):strip(ink,15.72,y-4,105+10*k,8,2)
            strip(gold,15.29,y,166,21,14)
            strip(lit,15.23,y,61,21,7)
    elif i==3:
        # Greenhouse miniature with indexed vials and fern silhouettes.
        for j in range(3):
            y=-116+j*48
            sheet(blue,13.77,y,106,40,91,7,3.01)
            sheet(tube,15.21,y,107,29,70,5,1.14)
            sheet(oxide,14.82,y,154,26,14,3)
            strip(paper,16.37,y,99,24,29)
            for t in range(j+1):strip(ink,16.99,y-7+7*t,99,3,17,.36)
            strip(key,15.21,y,174,25,5)
        strip(gold,13.36,62,125,6,115)
        for j in range(3):
            for s in sides:
                fern(14.41+j*.31,62,82+j*29,.63 if s>0 else pi-.63,53-j*3,11,light if s>0 else tube)
        sheet(oxide,15.36,62,69,77,38,5,2.45)
        strip(paper,16.6,62,83,81,7)
    else:
        # A tidal archive. Indexed scrolls and a copper embossing seal.
        for j in range(5):
            y=-124+30*j
            h=[103,127,114,97,127][j]
            strip(oxide,13.41,y,52+h*.5,26,h,2.82)
            strip([gold,blue,tube,paper,coat][j],14.73,y,52+h*.5,20,h-6,1.72)
            for k in (61,44+h):strip(paper if j!=3 else blue,15.8,y,k,23,7)
            for k in range(j+1):strip(dark,16.16,y,82+6*k,12,3,.56)
        dial(body,13.75,66,123,46,3.1,12)
        ring(gold,15.54,66,123,45,4,n=16)
        icon(i,16.32,66,123,32)
        strip(lit,13.2,65,62,61,4)
def header(i):
    mark(i,'header')
    sheet(ink,2,0,57.5,640,115,14,7)
    sheet(body,6,0,57.5,622,94,13,5)
    strip(dark,8.56,0,75,585,35)
    strip(blue,8.58,0,35,575,21)
    for s in sides:
        # Milled tabs catch grazing light above the aperture.
        strip(oxide,8.15,s*303,57,23,62,3.25)
        strip(light,10,s*303,61,12,35)
    scratched(9.5,198,94,1,paper)
    for s in sides:
        strip(gold,9.68,170*s,79,229,6)
        strip(tube,10,169*s,65,226,9)
        strip(key,9.45,171*s,36,189,10)
        for j in range(3):strip(oxide,11,(99+j*69)*s,71,13,36,1.66)
        strip(paper,10.2,s*282,54,16,69)
    sheet(dark,11,0,58,117,96,13,5.2)
    for j in range(2):digit(14.17,-18+36*j,58,(i+1)*j,1.63,gold)
    scratched(8.95,-249,20)
def tag(i):
    mark(i,'tag')
    strip(ink,13.37,0,30,156,60,3.97)
    strip(paper,15.52,0,30,146,51,.99)
    for j in range(2):digit(16.56,-53+j*25,30,(i+1)*j,1.02,ink)
    strip(oxide,16.78,25,39,77,8,.61)
    for j in range(9):strip(dark,16.41,-11+9*j,21,2+j%4,16,.5)
def shutter(i):
    mark(i,'shutter')
    sheet(ink,3,0,97.5,550,195,10,8)
    sheet(coat,6,0,99,538,175,13,6)
    for s in sides:
        sheet(ink,9,164*s,100,182,141,11,3.1)
        for j in range(6):
            strip(blue if j%2 else body,11.34,s*163,45+j*22,159,19)
            strip(light,12.15,s*163,51+j*22,154,3)
        strip(gold,11.54,s*221,102,8,138)
        strip(paper,11.68,s*100,104,8,136)
        strip(ink,12.51,s*130,147,42,27)
        cuts(13.47,s*130-15,140,3,.79)
        scratched(12.31,s*149,74)
    for s in sides:
        # Flush hinges and protective ears.
        strip(ink,9.66,s*255,98.25,33,97,4.69)
        strip(oxide,12.17,s*255,98,20,76)
        for j in (74,109,132):
            strip(gold,13.21,s*255,j,24,11)
        scratched(12.07,s*219,121,-s)
    dial(dark,10.38,0,102,78,4.45,12)
    ring(gold,13.22,0,102,71,6,n=16)
    icon(i,14.28,0,102,53)
    for s in sides:
        strip(ink,12.34,s*167,19,173,18)
        strip(key,13.56,s*167,19,126,8)
def rib(i):
    mark(i,'rib')
    sheet(ink,3.5,0,205,114,410,8,9)
    for s in sides:strip(gold,8.68,49*s,205,6,388)
    for j in range(3):
        y=-22+22*j
        strip(blue if j!=1 else tube,9.23,y,204,17,374)
        strip(paper,10.15,y-5,203,3,352)
    for j in range(5):
        strip(coat,11.71,0,24+j*90,85,19,2.66)
        for s in sides:strip(gold,13.49,30*s,24+j*90,10,11)
    strip(dark,13,0,251,86,120,2.1)
    strip(oxide,14.67,0,256,66,101)
    for j in range(4):strip(lit if j<2 else ink,15.9,0,225+j*21,48,12)
def vent(i):
    mark(i,'vent')
    sheet(dark,2,0,40,400,80,9,7)
    sheet(body,6,0,40,381,63,6,3.3)
    for j in range(4):
        y=-136.5+j*91
        strip(ink,8.38,y,40,84,49)
        for k in range(3):strip(tube if k==2 else blue,10,y,26+k*14,76,9)
    for s in sides:
        strip(oxide,10.67,s*99,43,20,58)
        strip(paper,11.38,s*99,58,12,9)
def build():
    models.clear()
    for i in range(len(names)):
        for unit in (desk,header,tag,shutter,rib,vent):unit(i)
def relief(prims):
    for item in prims:
        dx=max(x[0] for x in item[2])-min(x[0] for x in item[2])
        for m,a,b,c in tris([item]):
            n=unit(cross(sub(c,a),sub(b,a)))
            if n[0]<-.97:continue
            if dx<=2.74 and n[0]<.01:continue
            yield m,a,b,c
def write():
    OUT.mkdir(exist_ok=True,parents=True)
    for name,prims in models.items():
        palette=colors[names.index(name.split('_')[1])]
        lines=[]
        for mat,a,b,c in relief(prims):
            # +Y points to the left in a UE camera looking down -X.
            # Reflect local Y once and swap winding so numerals read normally.
            a,b,c=[(p[0],-p[1],p[2]) for p in (a,c,b)]
            color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/(name+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(name,len(lines))
if __name__=='__main__':build();write()
