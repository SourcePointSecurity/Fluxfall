"""Relayfall / Meridian magnetic express. Run from Python for export or Blender for export and rig."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
palette=dict(ink='111a29', steel='526277', glint='b3c6d5', glass='123b53', deep='263349', copper='c78a49',
             body='fe2741', stripe='fde4a5', light='ff9536')
lines={
    'Switchyard':('9e2741','ffe4a5','ff9536'),
    'Arcglass':('0960a4','dbfbf4','45eaff'),
    'Levity Quay':('e96b29','172746','d7fc67'),
    'Summit Cable':('ffe6cb','17616e','ffc561')}
def colors(line):return dict(palette,**dict(zip(('body','stripe','light'),lines[line])))
def station_key(part):return 'relay_'+part+('_lo' if low else '')
def add(a,b):return tuple(i+j for i,j in zip(a,b))
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def mul(a,s):return tuple(i*s for i in a)
def dot(a,b):return sum(i*j for i,j in zip(a,b))
def unit(v):return mul(v,1/sqrt(dot(v,v)))
def cross(a,b):
    x,y,z=a;u,v,w=b
    return y*w-z*v,z*u-x*w,x*v-y*u
def rot(v,axis,t):
    a,b,c=v
    if axis==0:return a,b*cos(t)-c*sin(t),b*sin(t)+c*cos(t)
    if axis==1:return a*cos(t)+c*sin(t),b,c*cos(t)-a*sin(t)
    return a*cos(t)-b*sin(t),a*sin(t)+b*cos(t),c
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
sides=(-1,1)
models={}
def part(name,pivot=(0,0,0)):
    global current,offset,spin
    current=models[name]=[]
    offset=pivot;spin=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(p,0,spin),offset) for p in verts]
    # Orient each closed primitive by signed volume. Caps and sides use matching edge winding.
    vol=sum(dot(pts[f[0]],cross(pts[f[i]],pts[f[i+1]])) for f in faces for i in range(1,len(f)-1))
    assert abs(vol)>1e-6,(label,mat,vol)
    current.append((label,mat,pts,faces if vol>0 else [f[::-1] for f in faces]))
def loft(label,mat,rings,closed=False):
    n=len(rings[0]);m=len(rings)
    assert all(len(r)==n for r in rings)
    faces=[]
    if not closed:faces=[tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
    for k in range(m if closed else m-1):
        a,b=n*k,n*((k+1)%m)
        faces.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i) for i in range(n))
    solid(label,mat,[v for r in rings for v in r],faces)
def beam(mat,a,b,r,end=None,n=8,label='Strut',twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.9 else X));v=cross(d,u)
    def loop(p,r):
        return [add(p,add(mul(u,r*cos(k*tau/n+twist)),mul(v,r*sin(k*tau/n+twist)))) for k in range(n)]
    loft(label,mat,[loop(a,r),loop(b,r if end is None else end)])
def hub(mat,p,r,l,n=12,axis=X,label='Bearing'):
    d=mul(axis,l/2);beam(mat,sub(p,d),add(p,d),r,n=n,label=label)
def rim(mat,p,r,w,depth,n=20,axis=0,arc=(0,tau),label='Race'):
    sealed=arc==(0,tau)
    def v(a,t,rad):
        q=(t,rad*cos(a),rad*sin(a))
        return add(p,q if axis==0 else (q[1],q[0],q[2]))
    loft(label,mat,[[v(arc[0]+(arc[1]-arc[0])*i/n,t,rad) for t,rad in
        [(-depth/2,r-w),(depth/2,r-w),(depth/2,r),(-depth/2,r)]] for i in range(n+int(not sealed))],sealed)
def plate(mat,x,depth,coords,label='Inlay',shrink=1):
    # Convex outlines in the YZ plane, cast with a slight draft towards the front.
    y0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(label,mat,[[(x+dx,y0+(y-y0)*s,z0+(z-z0)*s) for y,z in coords] for dx,s in [(-depth/2,1),(depth/2,shrink)]])
def tris(prims):
    for label,m,verts,faces in prims:
        for face in faces:
            for j in range(1,len(face)-1):
                yield m,verts[face[0]],verts[face[j+1]],verts[face[j]]
def write():
    for key,prims in models.items():
        lines=[]
        for mat,a,b,c in tris(prims):
            color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(key,len(lines),len(set(m for _,m,*_ in prims)))

def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)

def octo(u,v,w,h,r):
    a=w*.5;b=h*.5
    assert 0<r<min(a,b)
    return [(u+x,v+y) for x,y in [(-a+r,-b),(a-r,-b),(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r)]]
def side(m,x,y,z,w,d,h,r=0,label='Door casting'):
    if not r or low:box(m,x,y,z,w,d,h,label)
    else:band(m,y,d,octo(x,z,w,h,r),label)
def face(m,x,y,z,d,w,h,r=0,label='End cap'):
    if not r or low:box(m,x,y,z,d,w,h,label)
    else:plate(m,x,d,octo(y,z,w,h,r),label)
def crown(m,x,y,z,w,d,h,r,label='Roof insert'):
    if low and label not in ('Battery','Signal spine'):return box(m,x,y,z,w,d,h,label)
    loft(label,m,[[(a,b,z+i*h*.5) for a,b in octo(x,y,w,d,r)] for i in sides])
def spine(m,profile,label,y=0):
    # x, half beam, lower Z, upper Z, bottom bevel and roof bevel
    rings=[]
    for x,w,lo,hi,a,b in profile:
        assert a+b<hi-lo and w>max(a,b),label
        rings.append([(x,y+t,z) for t,z in
          [(-w+a,lo),(w-a,lo),(w,lo+a),(w,hi-b),(w-b,hi),(-w+b,hi),(-w,hi-b),(-w,lo+a)]])
    loft(label,m,rings)
def pulse(x,y,z,scale=1):
    # Three-part wing insignia shared by kiosk, gangway and power housing.
    sign=1 if y>0 else -1
    for j in range(3):
        band('stripe' if j else 'light',y+(.4*sign if j else 0),3,[(x+a*scale,z+b*scale) for a,b in
            [(11-j*22,-18),(21-j*22,-18),(45-j*22,16-j*7),(23-j*22,16-j*7)]],'Wing emblem')
def ski(x,s,length,wide):
    # Contactless induction module. The rail gap is centred at y=±130.
    y=s*130
    a,b=x-length*.5,x+length*.5
    if low:
        box('ink',x-10,y,44,length-76,91,88,'Induction shoe')
        box('body',x-10,s*(wide-11),65,length-42,30,52,'Wheel skirt')
        box('light',x-10,s*(wide-1),37,length-153,6,6,'Field trace')
        return
    spine('ink',[(a,29,22,56,7,7),(a+32,47,2,93,15,13),(b-52,47,2,94,15,13),(b,27,24,52,8,7)],'Induction shoe',y)
    box('light',x-10,y,4,length-96,29,8,'Field bar')
    for d in sides:box('steel',x-10,y+d*31,8,length-105,7,13,'Guide runner')
    band('deep',s*(wide-18),34,[(a+12,52),(a+56,19),(b-71,19),(b-4,71),(b-28,110),(a+23,103)],'Magnet cowl')
    band('body',s*(wide-2),14,[(a,76),(a+26,51),(b-41,51),(b,93),(a+43,102)],'Wheel skirt')
    box('light',x-9,s*(wide-1),37,length-153,6,6,'Field trace')
    for j in range(3):
        t=a+55+j*22
        band('ink',s*(wide+6),3,[(t,63),(t+8,63),(t+20,88),(t+11,88)],'Return vent')
    band('stripe',s*(wide+5),4,[(a+143,61),(b-46,61),(b-26,82),(a+154,78)],'Wingtip')
    for xx in (a+46,b-61):
        box('steel',xx,s*(wide-3),42,22,6,22,'Suspension boss')
        box('ink',xx,s*(wide+1),42,8,4,8,'Hub recess')
    box('steel',x-12,s*(wide-28),19,length-138,22,10,'Hardened skid')
def underframe(engine):
    d=642 if engine else 405
    spine('deep',[(-d,126,79,138,19,14),(-d+52,160,42,151,24,18),(d-60,160,43,148,18,24),(d,123,75,133,19,14)],'Flotation girder')
    for s in sides:
        for x in ((-480,366) if engine else (-232,232)):
            ski(x,s,318 if engine else 296,189 if engine else 184)
        if not low:
            x=-61 if engine else 0
            w=441 if engine else 140
            side('ink',x,s*157,72,w,26,56,12,'Transformer bay')
            box('steel',x,s*169,84,w-24,6,5,'Breaker rail')
            for j in range(4 if engine else 3):
                t=x+(j-(1.5 if engine else 1))*(76 if engine else 36)
                box('steel',t,s*173,66,39 if engine else 19,9,21,'Transformer cell')
                if engine:box('copper',t,s*178,66,8,4,19,'Shunt')
    if not low:
        box('ink',0,0,53,d*1.49,152,33,'Keel')
        for s in sides:
            box('steel',0,s*76,37,d*1.46,9,12,'Docking rail')
            for j in range(3):
                box('copper',d*(j-1)*.41,s*49,34,14,35,8,'Service contact')
def endcap(x,sign,engine=False):
    # Clear joints on unguided corners. No solid coupler across the hover gap.
    def flat(m,u,y,z,d,w,h,r=0,title='Dock'):
        face(m,x+u*sign,y,z,d,w,h,r,title)
    flat('deep',-30,0,197,44,238,242,25,'Tail casting')
    flat('ink',-13,0,207,22,136,201,16,'Gangway gasket')
    flat('steel',-9,0,207,11,108,190,11,'Sealed end')
    flat('glass',-2.5,0,245,5,83,75,7,'Rear port')
    for s in sides:
        flat('light',-6,87*s,209,7,11,124,4,'Position light')
        if not low:
            flat('copper',-6,85*s,123,8,25,18,4,'Brake buffer')
            flat('ink',-29,s*133,128,29,57,46,12,'Latch')
            flat('glint',-13,s*131,128,6,29,13,4)
            flat('body',-11,s*98,277,12,27,39,6,'Bracket')
    if low:return
    flat('ink',-3,0,157,3,4,82,0,'Seal seam')
    flat('copper',-3,0,196,4,72,6)
    flat('ink',-5,0,311,8,149,32,9,'Marker hood')
    flat('light',-1,0,310,2,112,8)
    for j in range(4):flat('ink',-3,0,135+12*j,5,79,5)
def doors(x,s,y,top):
    a=top-106
    side('ink',x,s*y,a,146,14,213,15,'Portal frame')
    side('stripe',x,s*(y+7),a,129,6,199,9,'Portal enamel')
    if low:
        box('glass',x,s*(y+11),a+31,108,5,79,'Portal window')
        return
    for j in sides:
        t=x+j*31
        side('ink',t,s*(y+10),a+27,51,5,98,8,'Glass surround')
        side('glass',t,s*(y+13),a+27,42,4,87,6,'Sight glass')
        box('glint',t,s*(y+15),a+63,33,2,3,'Highlight')
        box('body',t,s*(y+10),a-70,46,6,29,'Threshold')
        box('steel',x+j*11,s*(y+12),a-34,8,7,15,'Door lock')
    box('ink',x,s*(y+11),a,3,4,192,'Door seam')
    box('ink',x,s*(y+7),top+3,101,8,14,'Door status')
    box('light',x,s*(y+12),top+2,66,4,6,'Entry light')
    box('steel',x,s*(y+5),top-214,158,22,9,'Running board')
def engine():
    part(station_key('engine'))
    underframe(True)
    spine('body',[(-691,151,114,317,32,32),(-644,179,89,345,29,37),
        (247,179,89,345,29,37),(410,173,87,300,30,26),(573,147,101,236,23,20),
        (690,95,132,205,16,17),(723,65,151,189,8,9)],'Streamlined power car')
    spine('stripe',[(-648,178,109,145,9,9),(258,178,109,145,9,9),(507,168,121,151,7,7),
        (638,135,143,171,6,7),(721,53,157,183,6,6)],'Wraparound belt')
    # Faceted center windscreen, recessed dark side glass, articulated roof.
    spine('ink',[(-658,158,297,333,9,11),(-608,168,297,369,14,24),(226,168,297,368,13,22),
        (396,152,263,329,12,22),(555,108,217,250,8,8)],'Deck frame')
    spine('glass',[(153,170,228,357,11,23),(259,172,218,362,11,21),(393,159,214,340,9,18),
        (530,120,209,282,11,16),(596,85,200,233,6,7)],'Swept windshield')
    spine('stripe',[(-667,111,324,336,4,4),(-580,146,348,379,8,11),
          (171,146,350,379,9,11),(290,133,337,368,8,8),(352,123,334,352,5,6)],'Cab brow')
    spine('body',[(-589,128,354,387,10,8),(-314,136,363,395,8,11),(207,123,362,387,10,8),
         (308,106,355,368,4,4)],'Raised crown')
    spine('deep',[(515,62,217,240,5,5),(623,46,191,231,8,7),(707,28,174,194,5,5)],'Collision hood')
    face('ink',718,0,177,12,118,29,8,'Radome')
    face('light',724,0,178,2,86,8,3,'Center headlight')
    for s in sides:
        engine_side(s)
    endcap(-725,-1,True)
    roof()

def engine_side(s):
    def pane(mat,points,depth,extra,label):
        # Following the side walls of the cab. x,z and local positive half-width.
        loft(label,mat,[[(x,s*(y+k),z) for x,y,z in points] for k in (extra-depth,extra)])
    def window(mat,profile):
        loft('Driver window',mat,[[(x,s*(y+d),z) for d,z in ((-8,p),(0,p),(0,q),(-8,q))] for x,y,p,q in profile])
    window('ink',[(131,182,204,322),(241,182,202,334),(376,179,201,303),(508,165,218,244)])
    window('glass',[(145,185,216,313),(241,185,215,322),(376,182,214,292),(487,170,225,245)])
    # Projector pods step inwards following the prow.
    loft('Projector fairing','body',[[(x,s*(y+t),z+u) for t,u in octo(0,0,w,h,8)] for x,y,z,w,h in
        [(390,154,156,53,57),(529,156,165,62,91),(609,135,166,62,78),(677,119,172,56,57)]])
    face('ink',677,119*s,174,8,42,37,9,'Light well')
    hub('light',(682,s*119,174),13,4,8,X,'Arc lamp')
    pane('stripe',[(410,184,139),(523,189,137),(528,189,151),(410,184,146)],6,2,'Lower chine inlay')
    if not low:
        rim('glint',(684,s*119,174),17,3,5,10,label='Lens collar')
        hub('glint',(685,s*119,174),6,6,7,X,'Lamp core')
        pane('light',[(436,186,169),(520,190,176),(524,190,190),(436,186,176)],12,2,'Marker ribbon')
        for k in range(3):
            x=473+k*20
            band('ink',192*s,7,[(x,159),(x+9,159),(x+19,188),(x+11,187)],'Fairing louver')
        pane('steel',[(254,180,206),(269,180,206),(307,180,310),(288,180,314)],6,8,'Cab pillar')
        pane('glint',[(148,181,220),(280,181,223),(270,181,231),(148,181,228)],3,8,'Window reflection')
        pane('ink',[(374,177,215),(383,177,215),(424,175,276),(411,175,282)],6,8,'Corner pillar')
        # Diagonal windshield spine, seated above the high facets.
        for a,b in [((337,87*s,353),(393,86*s,342)),((393,86*s,342),(530,69*s,284)),((530,69*s,284),(592,53*s,234))]:
            beam('deep',a,b,4.8,n=5,label='Glass mullion')
        for a,b in [((536,s*36,278),(578,s*20,249)),((578,s*20,249),(623,s*15,230)),((623,s*15,230),(700,s*9,194))]:
            beam('stripe',a,b,3.8,n=4,label='Pilot flash')
    # Squared rear compressor assembly and long-faired continuous belt.
    band('deep',s*179,11,[(-655,166),(-539,145),(-202,153),(-168,261),(-199,314),(-621,311)],'Inverter recess')
    side('ink',-418,185*s,238,379,11,127,23,'Inlet gasket')
    side('glass',-418,191*s,238,353,5,109,19,'Inlet darkness')
    if low:
        side('stripe',-411,194*s,238,322,5,18,label='Intake rail')
    else:
        for j in range(7):
            x=-594+j*48
            band('steel',s*195,8,[(x,195),(x+17,195),(x+57,284),(x+40,284)],'Stator guide')
            band('glint',s*199,5,[(x+4,196),(x+10,196),(x+50,283),(x+44,283)],'Fin edge')
        for j in range(3):box('light',-544+121*j,194*s,217,87,3,5,'Coil charge')
        box('copper',-417,200*s,239,349,8,9,'Bus bar')
        for x in (-590,-419,-244):box('steel',x,199*s,238,16,12,17,'Bar clamp')
        # Recognisable elevated station lights and inset service rail.
        box('glint',-407,177*s,315,466,16,7,'Polished trim')
        box('light',-416,184*s,159,413,5,6,'Side lamp')
        for j in range(3):box('ink',-580+j*150,180*s,119,36,7,8,'Belt vent')
        for x in (-649,-199):
            box('body',x,s*189,243,20,12,110,'Cross stay')
            for z in (203,279):box('copper',x,s*196,z,9,6,9,'Pin')
    doors(-82,s,179,327)
    side('ink',70,179*s,235,105,10,109,22,'Flight badge socket')
    pulse(70,185*s,234,1.07)
    if not low:
        for j in sides:
            side('glint',70+j*43,185*s,235,6,5,44,label='Badge stay')
        for k in range(3):box('steel',40+28*k,181*s,165,15,8,10,'Route tags')
        box('stripe',179,182*s,128,355,10,12,'Lower highlight')
def roof():
    # Twin exchanger cassettes, grilles and a beacon spine visible from the balconies.
    for x in (-424,-166):
        crown('deep',x,0,398,232,218,25,28,'HVAC plinth')
        crown('steel',x,0,411,211,202,8,18,'Chiller deck')
        hub('ink',(x,0,415),87,6,10 if low else 16,Z,'Fan shroud')
        if low:continue
        hub('glass',(x,0,419),70,5,12,Z,'Fan well')
        for j in range(4):
            a=j*tau/4
            loft('Impeller','steel',[[add((x,0,z),rot((u,v,0),2,a)) for u,v in [(11,-6),(63,-24),(66,1),(23,12)]] for z in (420,423)])
        hub('copper',(x,0,422),22,6,8,Z,'Rotor cover')
        for k in sides:box('glint',x,k*41,423,158,5,3,'Fan guard')
    for s in sides:
        box('ink',-301,s*115,396,493,19,18,'Roof rail')
        if not low:
            box('stripe',-293,s*115,405,457,10,8,'Rail edge')
            box('copper',-310,s*84,390,513,11,11,'Conduit')
        crown('deep',91,s*60,388,231,96,23,17,'Exhaust shield')
        if not low:
            for j in range(5):
                box('steel',18+j*32,s*60,401,13,83,7,'Radiator rib')
    crown('body',233,0,388,85,165,21,17,'Antenna heel')
    crown('ink',222,0,400,48,152,15,11,'Beacon base')
    box('light',224,0,410,19,111,10,'Overhead beacon')
    if low:box('copper',-424,0,420,26,26,10,'Rotor cover')

def passenger_end(s):
    face('deep',s*416,0,188,42,244,229,21,'Terminal casting')
    face('ink',s*434,0,201,22,138,201,16,'Door gasket')
    face('stripe',s*445,0,201,6,119,184,12,'Cabin end')
    face('glass',s*448,0,239,4,100,87,5,'Rear port')
    for j in sides:
        face('light',s*436,j*89,211,9,12,115,0,'Rear signal')
    if not low:
        face('ink',s*448,0,161,3,6,97,0,'Seal')
        for j in sides:
            face('steel',s*437,j*94,137,9,50,9)
            face('copper',s*434,j*95,287,11,27,19)
def wagon():
    part(station_key('wagon'))
    spine('deep',[(-396,119,56,147,18,21),(396,119,56,147,18,21)],'Keel')
    spine('body',[(-422,136,105,284,31,29),(-379,174,88,309,29,21),
        (379,174,88,309,29,21),(422,136,105,284,31,29)],'Carriage')
    spine('glass',[(-406,132,194,294,13,24),(-355,178,187,339,15,51),(355,178,187,339,15,51),(406,132,194,294,13,24)],'Observation gallery')
    spine('stripe',[(-405,128,295,308,4,6),(-356,153,318,347,9,11),(356,153,318,347,9,11),(405,128,295,308,4,6)],'High belt')
    spine('body',[(-386,118,313,331,5,6),(-324,134,330,355,8,8),(324,134,330,355,8,8),(386,118,313,331,5,6)],'Roof cover')
    # Conformal magnetic stabilizers beneath each window bank.
    for s in sides:
        passenger_end(s)
        for j in sides:
            x=j*222
            if low:box('ink',x,s*130,46,242,88,92,'Induction shoe')
            else:spine('ink',[(x-151,33,37,77,11,11),(x-113,44,2,98,15,16),
               (x+113,44,2,98,15,16),(x+151,33,37,77,11,11)],'Induction shoe',s*130)
            side('deep',x,s*156,69,292,54,86,23,'Coil skirt')
            side('body',x,s*183,79,265,17,45,16,'Coil cover')
            box('light',x,s*183,42,186,8,6,'Field trace')
            if not low:
                for k in range(2):
                    t=x+(k-.5)*27
                    band('ink',s*192,5,[(t-16,66),(t-5,66),(t+16,92),(t+5,92)],'Skirt vent')
                for k in sides:box('glint',x+k*80,s*192,78,67,8,6,'Skirt trim')
                box('steel',x,s*130,4,213,46,8,'Field shoe')
            box('stripe',x,s*175,176,290,13,24,'Window apron')
            if not low:
                box('ink',x,s*178,247,268,8,103,'Glass seal')
                for k in (-1,0,1):
                    t=x+k*90
                    band('glass',182*s,6,[(t-36,202),(t+36,202),(t+36,286),(t+29,293),(t-29,293),(t-36,286)],'Smart glass')
                    box('glint',t,s*185,278,58,3,4,'Sun bar')
                    if k:box('light',t,s*178,144,49,12,6,'Guide light')
                box('steel',x,s*178,113,258,9,6,'Rub rail')
                box('ink',x,s*176,304,282,12,8,'Eave seam')
                for k in sides:
                    box('steel',x+k*136,s*178,247,11,12,111,'Mullion')
            else:
                for k in sides:box('ink',x+k*44,s*178,244,9,9,102,'Mullion')
        doors(0,s,174,321)
    # Oversized raised skylights and roof marker identify the coach from above.
    for j in sides:
        x=j*212
        crown('deep',x,0,356,238,214,18,21,'Lightwell')
        crown('glass',x,0,369,213,191,14,18,'Skylight')
        for i in ((0,) if low else (-1,0,1)):box('steel',x+i*54,0,372,9,194,16,'Roof spar')
        if not low:
            for s in sides:box('stripe',x,s*89,376,184,6,5,'Balcony trim')
    crown('deep',0,0,356,151,196,20,23,'Charge spine')
    if not low:
        for i in range(6):box('steel',0,i*24-60,370,116,12,11,'Heat fin')
        for s in sides:box('light',s*66,0,369,7,144,6,'Access beacon')
def stop():
    part(station_key('stop'))
    # One +X-facing terminal. Heavy rain hood, suspended signal glass, capacitive
    # fare ring, all-direction lamp, brass mast, and rear service access.
    crown('ink',0,0,7,180,130,14,19,'Footprint')
    crown('steel',-6,0,17,156,119,12,16,'Kick plate')
    crown('deep',-18,0,42,111,96,43,14,'Battery')
    crown('body',-27,0,138,79,105,216,17,'Signal spine')
    face('stripe',17,0,98,16,94,116,15,'Porcelain insert')
    face('ink',27,0,100,9,71,64,7,'Cash door')
    if not low:
        for j in range(4):
            box('steel',31,0,80+9*j,8,57,4,'Vent')
        box('copper',33,0,121,5,38,6,'Lock tab')
        for s in sides:
            box('ink',-34,s*53,112,32,9,119,'Side grate')
            for j in range(4):
                band('steel',s*58,5,[(-48,72+25*j),(-20,83+25*j),(-20,93+25*j),(-48,82+25*j)],'Heat exchanger')
            box('light',-55,s*48,130,8,9,124,'Marker')
            box('glint',-7,s*54,120,6,6,146,'Side trim')
    face('deep',7,0,201,79,120,96,16,'Screen housing')
    face('ink',47,0,203,8,111,84,9,'Screen seal')
    face('glass',52,0,203,6,100,73,6,'Schedule')
    crown('stripe',-3,0,245,145,130,14,13,'Rain visor')
    crown('ink',-7,0,253,126,119,8,12,'Cap')
    crown('body',-13,0,260,108,110,11,15,'Cap enamel')
    crown('deep',-20,0,268,63,92,8,9,'Cowl')
    crown('light',-20,0,277,46,78,16,7,'Stop request lamp')
    # Front-facing wing and precise route line symbol.
    for i in range(3):
        y=24-i*19
        plate('light',56,4,[(y+4,208),(y+16,208),(y+1,229-4*i),(y-13,229-4*i)],'Destination glyph')
    box('glint',56,0,192,3,78,3,'Line graphic')
    for j in ((-1,1) if low else (-1,0,1)):
        face('light',58,j*34,192,5,9,9,0,'Route node')
    if not low:
        for j in range(5):box('glint',56,31-j*14,178,4,8 if j else 17,4,'Schedule tag')
        face('ink',-65,0,149,9,73,131,8,'Access')
        for j in range(4):box('steel',-70,0,183-j*16,6,57,7,'Service louver')
        face('light',-69,0,98,8,43,6)
    if not low:
        for s in sides:
            hub('ink',(54,47*s,15),9,5,6,Z,'Hold down')
            hub('glint',(54,47*s,17),5,4,6,Z,'Base stud')
            side('body',6,s*60,202,54,5,62,8,'Sign enamel')
            pulse(0,s*63,200,.62)
            box('light',63,39*s,239,7,35,4,'Reading lamp')
    # Raised boarding validator. The ring faces +X for player interaction.
    face('deep',49,0,142,64,83,33,9,'Console')
    face('body',68,0,142,23,77,41,11,'Counter')
    hub('ink',(80,0,142),20,5,8 if low else 12,X,'Scanner')
    if not low:
        rim('copper',(83,0,142),19,4,6,12,label='Tap bezel')
        hub('light',(86,0,142),12,4,10,X,'Touch pad')
        hub('glass',(89,0,142),7,2,8,X,'Tap center')
        for s in sides:
            for j in range(2):box('glint',79,s*28,138+7*j,6,9,3,'Contact')
    else:hub('light',(86,0,142),13,8,8,X,'Touch pad')
def build():
    global low
    models.clear()
    for low in (False,True):
        engine();wagon();stop()
    low=False

if __name__=='__main__':
    build()
    OUT.mkdir(parents=True,exist_ok=True)
    write()
