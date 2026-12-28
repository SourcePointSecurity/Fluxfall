"""Original Tide Choir, Pressure Crown and Star Shuttle link hardware. Blender 5.3.
Work in centimetres. +X looks out from the overhead face. Z=0 is the beam seat.
The three animation tracks show link 1, 2 and 3. Runtime easing lives in CourtDrive.h.
"""
from pathlib import Path
exec(compile(Path(__file__).with_name('Builder.py').read_text(), 'Builder.py', 'exec'))
def plate(points,x,depth,swatch):
    # YZ outline convex in the order seen by someone in front
    area=sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(points,points[1:]+points[:1]))
    if area<0:points=points[::-1]
    extrusion([(a,y,z) for a in (x-depth*.5,x+depth*.5) for y,z in points],2,len(points),swatch)
def disk(x,y,z,r,col,thickness=13,n=14):
    beam((x-thickness*.5,y,z),(x+thickness*.5,y,z),r,col,n)
def face(x,z,r,w,col,n=18,d=14):
    hoop((x,0,z),r,w,d,col,n,(0,1,0),(0,0,1))
def shell(k):
    setup(k,'cradle')
    # Backward arms tie the sleeve to the existing crossbeam.
    for s in (-1,1):
        cube((-84,s*75,11),(148,38,18),M)
        beam((-129,s*75,17),(-28,s*32,94),11,C,6)
        cube((-113,s*75,8),(37,48,16),C)
        beam((0,0,66),(0,s*216,27),17,A,8)
        beam((0,s*92,50),(0,s*211,115),10,G,6,6)
        if k==0:
            # Guards are cast in the shape of an open conch.
            plate([(54*s,69),(128*s,39),(217*s,60),(180*s,123)],1,14,I)
            beam((21,s*66,73),(21,s*178,123),6,G,5)
            disk(16,s*177,70,17,L)
        elif k==1:
            for iz,rz,sz,cz in [(16,38,20,M),(55,30,60,C),(88,33,9,G),(103,26,24,D),(118,36,9,A)]:
                pipe((0,s*167,iz),rz,sz,cz,10)
            for y in (-1,1):cube((30,s*167+11*y,54),(6,6,37),G)
        else:
            disk(0,s*184,86,37,M,26,6)
            disk(17,s*184,86,26,G,11,6)
            disk(23,s*184,86,18,L,13,6)
            disk(33,s*184,86,8,S,8,4)
    for z,r,h,c in [(15,81,22,M),(41,52,46,C),(88,41,60,M),(124,58,14,G),(137,49,11,D)]:
        pipe((0,0,z),r,h,c,12)
    for s in (-1,1):cube((46,s*21,86),(11,7,51),G)
    disk(51,0,83,21,A,19,8)
    disk(62,0,83,14,S,7,8)
    write((-425,1000*k,0))
def crown(k):
    setup(k,'crown_console')
    # Stem is inside the fixed sleeve at both ends of travel.
    pipe((0,0,82),24,148,M,12)
    pipe((0,0,156),38,18,G,12)
    if k==0:
        # Alternating enamel ribs on a scallop. Each gilded flute ends in a pearl.
        for j in range(-4,5):
            t=j*.283
            u,v=sin(t),cos(t)
            def span(r,w):return (r*u+w*v,172+r*v-w*u)
            stop=236-2.5*j*j
            plate([span(16,-3),span(stop-22,-.135*stop),span(stop+4,0),span(stop-22,.135*stop),span(16,3)],0,22,I if j%2==0 else L)
            beam((12,*span(24,0)),(12,*span(stop-5,0)),6,G,6,10)
            beam((20,*span(100,0)),(20,*span(stop-16,0)),5,Q,5,7)
            disk(13,*span(stop,0),14,G,20,10)
            ball((23,*span(stop,0)),(10,9,9),Q,7,3)
        disk(21,0,200,64,M,22,12)
        face(34,200,50,10,G,18)
        ball((42,0,200),(34,39,39),Q,12,6)
    elif k==1:
        # A forest of pressure headers, each with a physical outlet at the crown.
        cube((0,0,189),(68,370,66),M)
        cube((0,0,166),(78,384,16),C)
        for j in range(-2,3):
            y=j*74;top=442-47*abs(j)
            for z,r,h,c in [(207,34,26,A),((top+209)*.5,26,top-209,C),(top-43,35,13,G),(top-21,28,30,M),(top,33,16,A),(top+7,26,8,D)]:
                pipe((0,y,z),r,h,c,10)
            for n in range(3):pipe((0,y,231+n*17),29,8,G,10)
            cube((26,y,.5*(top+228)),(9,19,top-329),Q)
            disk(36,y,187,19,G,16,6)
            disk(47,y,187,9,Q,13,6)
        for s in (-1,1):
            stroke([(0,s*180,188),(0,s*215,203),(0,s*215,278),(0,s*150,305)],12,C,8)
        disk(0,0,232,78,D,63,8)
        disk(38,0,232,62,G,18,8)
        disk(54,0,232,52,M,24,8)
        # Alternating bar gauge.
        for j in range(-1,2):
            cube((69,0,232+j*23),(9,63-abs(j)*14,10),Q)
    else:
        # Double lozenge around a faceted night pearl with filigree outriggers.
        for s in (-1,1):
            stroke([(0,0,153),(0,147*s,280),(0,0,453)],13,G,6)
            stroke([(7,0,167),(7,113*s,280),(7,0,435)],7,I,6)
            plate([(s*66,284),(s*178,221),(s*211,281),(s*175,351)],0,18,L)
            plate([(s*71,285),(s*177,255),(s*225,283),(s*175,312)],18,10,G)
            disk(28,s*174,283,18,Q,18,6)
            for d in (-1,1):
                beam((12,s*36,285+d*23),(12,s*160,285+d*118),7,I,6,3)
                disk(13,s*160,285+d*118,11,Q,12,6)
        face(6,285,103,14,A,24)
        face(23,285,83,8,G,24)
        for j in range(8):
            a=j*pi/4
            def pin(r,w):return (r*cos(a)-w*sin(a),285+r*sin(a)+w*cos(a))
            plate([pin(6,-9),pin(32,-14),pin(100 if j%2 else 140,0),pin(32,14),pin(6,9)],35,13,Q)
        disk(43,0,285,40,C,26,10)
        ball((53,0,285),(19,30,30),Q,10,4)
    # Twelve cm clearance above the fixed top lip for the low pearl seat.
    pts[:]=[(x,y,z+12) for x,y,z in pts]
    write((-425,1000*k,0))
def tread(k):
    setup(k,'tread_console')
    # Metal mosaics lie above the floor grid and wholly outside the moving pad.
    def tile(t,pts,z,c,depth=.42):
        winding=sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(pts,pts[1:]+pts[:1]))
        if winding<0:pts=pts[::-1]
        extrusion([tr((x,y,h),t) for h in (z-depth,z) for x,y in pts],2,len(pts),c)
    for t in spokes(4):
        arc((0,0,.58),237,t-.65,t+.65,42,.61,M,8)
        arc((0,0,1.01),252,t-.64,t+.64,4,.39,G,8)
        arc((0,0,1.1),224,t-.54,t+.54,7,.47,Q,8)
        for s in (-1,1):
            x,y,z=polar(239,t+s*.583,1.23)
            pipe((x,y,z),6.2,.8,C,6)
        if k==0:
            for j in (-1,0,1):
                end=329-31*abs(j)
                tile(t+j*.227,[(232,0),(270,-25),(end,0),(270,25)],1.3,I)
                tile(t+j*.227,[(246,0),(275,-13),(end-14,0),(275,13)],1.57,L)
                tile(t+j*.227,[(262,0),(274,-6),(end-20,0),(274,6)],1.86,Q)
        if k==1:
            for j in (-1,0,1):
                a=t+j*.242
                for x,w,z,d,c in [(272,64,1.34,44,C),(276,45,1.67,29,M),(276,31,1.96,11,Q)]:
                    tile(a,[(x-w/2,-d/2),(x+w/2,-d/2),(x+w/2,d/2),(x-w/2,d/2)],z,c)
        if k==2:
            tile(t,[(227,0),(277,-69),(346,0),(277,69)],1.23,G)
            tile(t,[(239,0),(277,-53),(332,0),(277,53)],1.49,M)
            for a in spokes(4):
                def gem(x,y):return (x*cos(a)-y*sin(a)+281,x*sin(a)+y*cos(a))
                tile(t,[gem(3,-2),gem(12,-7),gem(39,0),gem(12,7),gem(3,2)],1.82,Q)
            for j in (-1,1):
                tile(t+.325*j,[(232,0),(259,-16),(271,0),(259,16)],1.48,I)
    # A set of narrow inlaid ties extends toward the arena center as a lane index.
    for j in range(3):
        for s in (-1,1):
            x=350+54*j;y=(48+6*j)*s
            tile(0,[(x-28,y),(x,y-13),(x+26,y),(x,y+13)],.79,A if k==2 else C)
            tile(0,[(x-15,y),(x,y-6),(x+15,y),(x,y+6)],1.09,Q)
    write((400,1000*k,0))
for k in range(3):
    shell(k);crown(k);tread(k)
    if bpy:
        obj=bpy.data.objects['cis_'+sets[k]+'_crown_console']
        for n,dz in [(1,0),(k*65+16,0),(k*65+39,104),(240,104)]:
            obj.location.z=dz;obj.keyframe_insert(data_path='location',frame=n)
if bpy:
    scene.frame_end=240;scene.frame_set(235)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Court.blend'))
print(totals)

