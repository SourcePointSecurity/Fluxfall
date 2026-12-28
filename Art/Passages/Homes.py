from Craft import *

def strut(x,y,z,w,h,c):
    cornice((x,y,z),w,w,0,h,w*.79,w*.8,c)
    for i in (0,.85):
        cube((x,y,z+(i+.068)*h),(w*1.18,w*1.17,.14*h),G)
def beamends(x,w,y,z,h,tint):
    for i in (-1,1):cube((x,i*y,z),(w,47,h),tint)
def crocus(p,size,alt):
    for i,t in enumerate(spokes(6)):
        ball(add(p,radial(size*.72,t)),(size*.41,size*.47,size*.51),alt,5,2)
    disc(offset(p,size*.34),size*.37,size*.68,G,7)
def snowroof(w,l,z):
    # Flared eaves with an icy lip, tiles and carved endboards.
    eave((0,0,z),w,l,342,37,M,51.)
    eave((0,0,z+59),w-7,l-2,338,27,I,51.)
    for j in (-1,1):
        for s in (-1,1):
            beam((w*s,j*27,z+393),(w*s,j*l,z+51),23,C,5)
            beam((w*s,j*89,z+358),(w*s,j*l,z+16),12,G,5)
        beam((-w,j*l,z),(w,j*l,z),26,A,6)
        for i in range(11):
            a=i*w*.18-w*.9
            beam((a,j*l,z+14),(a+6,j*l,z-42-41*sin(i*7.3)),11,F,5,3)
    beam((-w,0,z+383),(w,0,z+383),35,M,6)
    for s in [-1,1]:ball((s*w,0,z+383),52,G,7,3)
def rise():
    d=0
    open_set(d,'house')
    cube((0,0,443),(1074,1355,886),I)
    for u in [-1,1]:
        for j in [-1,1]:
            strut(u*512,j*667,0,76,925,A)
        for k in range(4):
            y=k*289-436
            cube((u*538,y,658),(33,197,326),M)
            cube((u*552,y,671),(27,146,249),L)
            cube((u*561,y,674),(17,82,224),C)
            disc((u*573,y,674),29,26,G,7)
            for j in [-1,1]:cube((u*558,y+j*74,663),(33,16,276),C)
        for k in range(4):
            x=k*231-343
            cube((x,u*685,419),(146,34,521),A)
            for j in range(3):
                cube((x,u*705,280+143*j),(98,14,79),L if j==1 else F)
        for z in [53,130,481,873]:
            cube((0,0,z),(1111,1399,59 if z==873 else 43),M) if u==1 else None
    cube((0,0,916),(1084,1386,81),M)
    for i in range(-3,4):
        for sx in [-1,1]:
            beam((sx*532,i*187,684),(sx*649,i*187,900),24,A,6)
            cube((sx*630,i*187,912),(192,64,59),C)
    done()
    open_set(d,'roof')
    snowroof(686.,849.,2.)
    for j in [-1,1]:
        beam((0,j*703,-11),(0,j*699,127),97,L,7,63)
        triangular([(j*551,-712,0),(j*551,712,0),(j*551,0,341)],67,A)
        disc((j*603,0,152),111,52,I,22)
        logo(0,(j*641,0,155),86,C)
    cube((-244,436,289),(159,158,546),M)
    for i in range(6):cube((-239,436,416+25*i),(177,175,12),C if i%2 else A)
    cube((-244,436,569),(221,220,48),I)
    for i in [-1,1]:pipe((-245,436.+31*i,637),24,107,D,7)
    done()
    open_set(d,'window')
    cube((0,0,46),(21,464,427),M)
    for j in (-1,1):
        cube((18,j*103,42),(18,188,392),L)
        for k in range(3):
            for h in range(2):cube((31,j*(59+88*h),92*k-12),(12,69,66),I if k<2 else S)
        for h in [0,1,2]:
            cube((19,j*(274+38*h),73),(29,35,360),B if h!=1 else C)
        beam((32,j*257,-20),(32,j*372,209),10,G,5)
    cube((40,0,-104),(78,539,87),A)
    for i in range(-4,5):
        p=(40,56*i,-32.+17*sin(i*6.9))
        beam((21,i*56,-84),p,5,L,5)
        crocus(p,23,C if i%2 else F)
    done()
    open_set(d,'sign')
    # Inlaid snowflake silhouettes on carved painted shutters.
    disc((37,0,0),160,96,M,22)
    bezel((93,0,0),143,16,23,G)
    logo(0,(113,0,0),119,I,C)
    for i in [-1,1]:
        beam((17,134*i,-27),(17,468*i,-27),36,C,7)
        beam((27,167*i,39),(27,452*i,39),21,G,7)
        for j in range(3):
            t=210+j*100
            jewel((66,t*i,5),37,25,45,F if j%2 else I)
    done()
    open_set(d,'wall')
    cube((0,0,372),(42,1024,744),L)
    for j in range(7):
        cube((21,147*j-441,365),(14,136,719),M if j%3 else A)
    for z in [26,526,716]:cube((31,0,z),(47,1022,51),I if z==716 else A)
    for k in [-1,1]:
        beam((34,k*436,58),(34,k*23,472),21,C,6)
        cube((28,k*472,356),(46,61,704),A)
    done()

def dig():
    d=1
    open_set(d,'house')
    # Gnomon studies etched on a tapered mastaba. Narrow slits are
    # recesses, and are never presented as doors to the space inside.
    cornice((0,0,0),1098,1390,0,944,1078,1214,A)
    for z in [47,162,472,835]:
        cube((0,0,z),(1100,1375,105 if z==835 else 46),M if z==47 else G)
    for k in [-1,1]:
        for j in [-1,1]:
            cube((487*k,623*j,512),(151,134,884),A)
            for i in range(10):cube((514*k,657*j,100+i*81),(111,104,59),G if i%4==0 else C)
        for i in range(7):
            x=i*137-404
            cube((x,673*k,498),(66,67,545),D)
            cube((x,708*k,514),(35,14,478),L if i%2 else F)
            cube((550*k,157*i-470,615),(26,96,213),M)
            disc((563*k,157*i-470,622),36,28,G,6)
    done()
    open_set(d,'roof')
    for i in range(4):
        cube((0,0,58.*i),(1231.-167*i,1537.-106*i,61),M if i%2 else G)
    contour((0,0,0),[(0,0,182,385,402),(0,0,252,361,364),(61,0,378,212,270),(81,0,437,122,167)],10,L,.1)
    for i in (-1,1):
        for j in (-1,1):
            cornice((i*413,j*607,0),138,133,0,217,103,69,A)
            jewel((i*413,j*607,230),61,57,83,F)
        beam((232,i*541,208),(108,i*66,590),33,I,6)
        beam((-240,i*550,202),(80,i*52,571),35,G,6)
    disc((110,0,545),89,165,L,16)
    logo(1,(205,0,545),93,G,F)
    done()
    open_set(d,'window')
    cube((18,0,113),(52,698,410),M)
    for i in range(-3,4):
        cube((44,94*i,89),(15,82,315),A)
        cube((55,i*94,73),(21,69,232),D)
        for k in range(3):
            a=k*71+21
            jewel((61,i*94,a),12,24,27,F if (k+i)%3 else G)
    for i in (-1,1):
        cube((49,345*i,141),(36,69,468),I)
        beam((37,313*i,337),(37,0,422),25,L,7)
    cube((32,0,-124),(90,834,69),G)
    done()
    open_set(d,'sign')
    cornice((23,0,0),63,818,-89,184,62,542,L)
    for k in [-1,1]:
        beam((52,301*k,90),(52,438*k,-93),21,I,6)
        for j in range(4):cube((66,k*(135.+47*j),-4),(21,13,136-j*15),G)
    logo(1,(73,0,0),146,S,G)
    done()
    open_set(d,'wall')
    cube((0,0,371),(62,1024,741),A)
    for i in range(5):
        z=66.+i*145.
        cube((28,0,z),(14,1024,127),C if i==1 else A)
        for k in range(2):cube((38,342*(k-.5)+76*(i%3),z),(9,13,122),M)
    for i in (-1,1):
        cube((40,i*459,351),(48,75,683),L)
        cube((65,i*459,368),(7,16,592),G)
    cube((55,0,544),(18,1024,62),G)
    for j in range(-4,5):jewel((59,j*105,544),14,34,31,L)
    done()

def rain():
    d=2
    open_set(d,'house')
    # A stacked market office with condenser pipes, a high luminous
    # directory and banks of dark windows around the air ducts.
    cube((0,0,467),(1082,1380,936),M)
    for j in range(3):
        for k in [-1,1]:
            for i in range(5):
                X=i*188.-380.
                z=170+299.*j
                cube((X,k*689,z),(184,38,233),D)
                cube((X,k*709,z+16),(149,12,159),F if (i+j+k)%3 else L)
                cube((X-33,k*727,z+16),(13,33,161),D)
            cube((0,689*k,24+296*j),(1104,66,31),D)
            cube((529*k,0,402.+258*j),(42,1267,51),A)
    for i in [-1,1]:
        for k in range(3):
            x=528*i;y=(564+41*k)*i
            pipe((x,y,454),20,917,A if k!=1 else C,7)
            for z in [67,153,469,708]:pipe((x,y,z),27,28,D,7)
        cube((533,i*422,656),(42,84,495),B)
        for j in range(8):
            cube((564,i*422,445+j*63),(22,55,21),S if j%3 else I)
    done()
    open_set(d,'roof')
    cube((0,0,5),(1196,1482,67),D)
    cube((0,0,31),(1203,1495,13),F)
    for j in range(-1,2):
        cube((39,j*426,130),(647,398,186),M)
        for i in (-1,1):
            disc((372,i*107+426*j,131),79,51,D,13)
            bezel((397,i*107+426*j,131),58,9,12,F,12)
            radial_rays((409,i*107+426*j,131),56,6,L,.22,7.)
    for k in [-1,1]:
        for j in range(3):
            z=543.-137*j
            pipe((-418.+106*j,409.*k,z*.5),26,z,A,8)
            pipe((-418.+106*j,409.*k,z),33,36,B if j%2 else S,8)
    done()
    open_set(d,'window')
    cube((2,0,96),(47,927,391),D)
    for i in range(4):
        y=-337.+224.*i
        cube((26,y,108),(31,211,335),L if i%2 else M)
        for k in range(3):
            for j in range(5):
                z=28+79*k
                pipe((48,y+j*37-74,z),14,45,C if j%2 else F if k!=1 else I,6)
                pipe((48,y+j*37-74,z+25),7,17,G if k==1 else B,6)
            cube((52,y,z-29),(54,211,13),A)
        cube((63,y,218),(40,211,14),S)
    for i in range(10):
        cube((72,-432.+96*i,241),(19,92,133+45*sin(i*7.)),C if i%3 else B)
        disc((86,-432.+96*i,247),25,15,I,7)
    cube((45,0,-77),(74,960,43),B)
    done()
    open_set(d,'sign')
    cube((15,0,7),(58,876,229),D)
    gridframe((49,0,7),871.,216.,13.,B,17.)
    logo(2,(67,0,0),153,S,B)
    for k in [-1,1]:
        for j in range(4):
            y=k*(178.+61*j)
            stroke2((68,y,0),[(-16*k,-65),(17*k,0),(-13*k,78)],11,F if j%3 else B,5)
    done()
    open_set(d,'wall')
    cube((0,0,371),(54,1017,739),D)
    gridframe((29,0,369),961,691,22,M)
    for s in [-1,1]:
        cube((39,443*s,343),(28,27,561),A)
        for j in range(4):cube((31,222*s,366+68*j),(18,353,27),M if j%2 else A)
    for y in (-331,-96,157,366):
        cube((36,y,112),(16,172,88),L)
        cube((47,y,113),(11,129,36),F if y>0 else B)
    done()
