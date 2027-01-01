"""The fairwind fleet and offshore landmarks. Geometry in UE centimetres.

blender -b --factory-startup --python-exit-code 1 --python Art/Fairwind.py -- --write
Omit --write to compare all runtime models against this source.
"""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,exp,atan2,hypot
import random
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Lagoon import V,W,X,Y,O,panel,paint,drum,stone,ray,save,RECORDS,WRITE,bpy,scene,HOME
scene.name="Kites, caravels and the Glasswake rim"
scene.render.resolution_x=2208
scene.render.resolution_y=1472
scene.cycles.samples=16
scene.frame_end=180
scene.render.fps=30
navy="153448"
gold="ECA843"
ivory="FCEDCB"
teal="2A9193"
red="BC4338"
coal="11202C"
ice="7DEBEF"
ocean="317891"

def seam(a,b,r,ink,n=6,r2=None):
    axis=(b-a).normalized()
    u=axis.cross(Y if abs(axis.y)<.87 else X).normalized()
    v=axis.cross(u)
    for i in range(n):
        def p(j):
            ang=j*tau/n
            return cos(ang)*u+sin(ang)*v
        end=r2 if r2 else r
        panel(ink,a+r*p(i),a+r*p(i+1),b+end*p(i+1),b+end*p(i))
        paint(ink,a,a+r*p(i+1),a+r*p(i))
        paint(ink,b,b+end*p(i),b+end*p(i+1))

def box(p,a,b,c,ink):
    for aa,bb,cc in ((a,b,c),(b,c,a),(c,a,b)):
        for sign in [-1,1]:
            u=p+aa*sign
            panel(ink,u-bb-cc*sign,u+bb-cc*sign,u+bb+cc*sign,u-bb+cc*sign)

def terrace(p,seed,style,height,width,rx=1.,ry=1.,steps=11,n=24):
    rng=random.Random(seed)
    colors=[
      ["23425A","336473","4D837C","6C9286","67956C","367061","275457"],
      ["1E2E39","37414F","543F46","653F48","9E5040","F28A45","4A3744"],
      ["183957","274E58","375B58","47705D","6A8969","409477","8FA666"],
      ["223D55","324B62","3D6378","4F7389","6B91AC","A8C7D8","C4ECF0"]
    ][style]
    phase=tau*rng.random()
    def point(j,i):
        u=i/steps
        ang=tau*j/n+.03*sin(i*.97+phase)
        lump=sin(3*ang+phase)+sin(5*ang-1.17)+.72*cos(8*ang+.86)
        sharp=sin(13*ang+phase)
        h=height*(u-.085+(.04*lump+.015*sharp)*u+.036*sin(5.*u+phase))
        if not i:h=min(h,-360.)
        if style==1 and i==steps:h-=height*.092
        k=(1.-u*.94)**(.64 if style in (0,2) else 1.04)
        if style==1:k=.17+.86*(1.-u)**1.32
        if style==2:k=.4+.61*(1.-u)**1.2
        d=width*k*(1.+.063*lump+.051*sin(7*ang-2.89)+.039*sharp+.042*cos(i*2.8+phase))
        lean=V((.092*width*sin(u*2.8+phase),.075*width*sin(1.+2.*u),0))
        return p+lean+V((cos(ang)*d*rx,sin(ang)*d*ry,h))
    for i in range(steps):
        for j in range(n):
            k=int(5.4*i/steps+.76*rng.random()+.44*sin(5.*j))
            if i==steps-1:k=4 if style==1 else 5
            a,b,c,d=point(j,i),point(j+1,i),point(j+1,i+1),point(j,i+1)
            paint(colors[max(0,min(6,k))],a,b,c)
            paint(colors[max(0,min(6,k+rng.choice([0,0,1,-1])))],a,c,d)
    crown=sum((point(j,steps) for j in range(n)),V())/n
    if style==1:crown-=W*288
    for j in range(n):
        paint("FFBA59" if style==1 else colors[6],point(j,steps),point(j+1,steps),crown)
        paint(colors[0],point(j+1,0),point(j,0),p-W*735)
    return crown

def mountain(style):
    width=[2850,3680,2940,3290][style]
    height=[3800,3720,2510,4820][style]
    apex=terrace(O,589+style,style,height,width,1.11,.82)
    for j in range(6):
        t=j*tau/6+style*.611
        rad=width*(.8+.04*cos(7*t))
        rise=height*(.45+.23*sin(j*2.72))
        terrace(ray(t)*rad,65644+j,style if style!=1 else 0,rise,.32*width+.1*rad,1.,.9,6,11)
    if style==1:
        # Volcanic fissures flow down from a submerged inner caldera.
        for j in range(7):
            t=j*tau/7
            a=apex+W*270.
            for i in range(5):
                q=(i+1)/5
                b=ray(t+.117*sin(j*6.+i*2.47))*width*(.18+.72*q*q)+W*(height*(.78-.69*q))
                seam(a,b,23+18*sin(i*.824),"EF7535",4);a=b
    if style==2:
        # Ziggurat city and a bifurcated high beacon over forested cliffs.
        for i in range(12):
            u=tau*i/12.
            h=494+240.*cos(2.*u)
            p=apex+ray(u)*784-W*440
            box(p,X*113,Y*151,W*h,navy)
            box(p+W*h,X*128,Y*164,W*39,ivory)
        for k in (-1,1):
            t=apex+Y*k*390
            seam(t-W*700,t+W*1660,268,teal,7,88)
            seam(t+W*1300,t+W*1510,114,gold)
        box(apex+W*980,X*175,Y*442,W*60,gold)
        box(apex+W*1209,X*111,Y*125,W*150,ice)

def arch():
    # A stone span with a real hollow that stays open in silhouette.
    for side in (-1,1):
        terrace(Y*2120*side,144+side,0,2350,1560,1.1,.93,7,16)
    rings=[]
    for i in range(19):
        u=(i/18)*pi
        r=sin(u)
        o=V((213*cos(u*2),cos(u)*1960,1145+1485*r))
        side=(Y*cos(u)+W*sin(u)).normalized()
        radius=608.+199*cos(u*2)+81*sin(u*5.2)
        ring=[]
        for j in range(10):
            a=j*tau/10.
            ring.append(o+radius*(cos(a)*X*1.4+sin(a)*side)*(1.+.109*sin(8.*a+u*3)))
        if rings:
            for j in range(10):
                c="89A070" if 2<=j<=4 else "45616B" if 0<j<6 else "284755"
                panel(c,rings[-1][j-1],rings[-1][j],ring[j],ring[j-1],True)
        rings.append(ring)

def lighthouse():
    terrace(O,240,0,1040,1730,1.,.87,6,21)
    drum(O,[(z,r,r,O,ink) for z,r,ink in [
      (725,460,navy),(1210,425,navy),(1250,445,gold),(1300,450,gold),
      (1690,388,ivory),(2080,340,red),(2410,296,ivory),(2670,270,red),
      (2940,228,ivory),(3015,400,navy),(3090,402,gold),(3120,298,navy),
      (3500,298,ice),(3520,331,navy),(3590,331,red),(3810,51,red),
      (4040,15,gold)]],12)
    for j in range(6):
        p=ray(j*tau/6)*300
        seam(p+W*3080,p+W*3530,32,navy,5)
        p=ray(j*tau/6)*950
        box(p+W*567,X*141,Y*225,W*208,ivory)
        box(p+W*810,X*215,Y*255,W*45,red)
    return

def exhibit(label,pos,scale,water=False,air=False):
    save(label,pos,scale,prefix="fleet_")
    craft=bpy.data.objects["fleet_"+label]
    if water or air:
        for t in range(0,181,9):
            u=t*tau/180.
            craft.location=V(pos)+V((0 if water else 52*sin(u),0,(33 if water else 47)*sin(u)))
            craft.rotation_euler=(.117*cos(u) if water else .051*sin(u),.042*sin(u*2),-.92+.13*sin(u))
            craft.keyframe_insert(data_path='location',frame=t+1)
            craft.keyframe_insert(data_path='rotation_euler',frame=t+1)
    else:craft.rotation_euler.z=-.59 if label!='arch' else -1.37
    return craft

def mariner(kind):
    # Planked canoe keel, closed shear, inlaid rails and a split foredeck.
    fore=[1490,1370,1020][kind]
    half=[367,313,317][kind]
    sections=21
    paintstripe=[teal,red,gold][kind]
    def ring(t):
        s=sin(pi*t)
        width=half*(.08+s**.68)*(.94+.158*sin(t*tau))
        h=74+130*t**4+71*(1-t)**6
        edges=[(0,-174),(.57,-103),(.83,-22),(1,h*.67),(1,h*.87),(1,h),(.91,h+18),(0,h+18)]
        return [V(((2*t-1)*fore+(z/253)*108*(t-.6),width*r,z)) for r,z in edges]
    paintrow=[coal,navy,paintstripe,ivory,navy,gold,"B47D51"]
    for j in range(sections):
        l,r=ring(j/sections),ring((j+1)/sections)
        for sign in (-1,1):
            M=V((1,sign,1))
            for i,c in enumerate(paintrow):
                p,q,a,b=[x*M for x in (l[i],r[i],r[i+1],l[i+1])]
                if sign>0:p,q,a,b=b,a,q,p
                panel(c,p,q,a,b)
    for t in (0,1):
        z=ring(t)
        for s in (-1,1):
            for i in range(1,7):
                m=V((1,s,1))
                paint(navy,z[0],z[i]*m,z[i+1]*m,True)
    for side in [-1,1]:
        for j in range(3,17,2):
            u=(j+1)/sections
            p=ring(u)[2]*V((1,side*1.12,1))
            seam(p-Y*63*side,p+Y*52*side,25,ivory,6)
    if kind==2:
        # Towboat bridge, steam stack, headlight and guard fans.
        box(V((-336,0,205)),X*415,Y*192,W*100,red)
        box(V((-153,0,416)),X*198,Y*159,W*170,ivory)
        box(V((-139,0,507)),X*211,Y*166,W*50,teal)
        box(V((-116,0,605)),X*259,Y*192,W*23,gold)
        seam(V((-615,0,286)),V((-688,0,776)),112,coal,8,83)
        seam(V((-678,0,652)),V((-690,0,728)),92,red,8)
        seam(V((123,0,254)),V((124,0,983)),19,navy)
        seam(V((124,0,951)),V((124,0,1026)),46,ice,5)
        for s in (-1,1):
            for j in range(4):
                box(V((180+j*132,s*120,251-j*9)),X*55,Y*109,W*91,[ivory,teal,red,gold][(j+s)%4])
        return
    for mast in range(2 if not kind else 1):
        x=([211,-703][mast] if not kind else -100)
        z=2320.-mast*790.-kind*340.
        seam(V((x,0,81)),V((x,0,z)),27,navy,8,14)
        seam(V((x,0,z)),V((x,0,z+89)),32,gold)
        for side in [-1,1]:
            seam(V((x,0,z*.9)),V((x-150,side*(220 if mast else 320),112)),6,coal,4)
        # Cambered silk with hand-painted diagonal racing stripes.
        for l in range(2):
            def pt(t,h):
                u=z*(.112+.391*l+.348*h)
                span=(1.-.259*h-.14*l)*(572 if mast else 827)
                t=t*2.-1.
                return V((x+101*t+.038*u+(1-t*t)*span*.255*sin(pi*h),t*span,u+span*t*t*.096))
            seam(pt(0,1),pt(1,1),19,gold,5)
            for i in range(10):
                for j in range(6):
                    c=ivory
                    if j==5:c=gold
                    elif j==0 or i in (0,9):c=paintstripe
                    elif abs(i-4.5)-.5==j-1:c=red if not kind else teal
                    panel(c,pt(i/10,j/6),pt((i+1)/10,j/6),pt((i+1)/10,(j+1)/6),pt(i/10,(j+1)/6),True)
        paint(red,V((x,0,z)),V((x,0,z-140)),V((x-466,0,z-34)),True)
    seam(V((fore*.39,0,122)),V((fore*1.22,0,343)),26,navy,7,16)
    for i in range(8):
        def jib(t,h):
            return V(((1-t)*(fore*.48)+t*fore*1.19-fore*.28*h*(1.-t),t*191+sine(t,h)*134,
                      (1-t)*1844*h+265+t*126))
        def sine(t,h):return sin(t*pi)*sin(h*pi)
        # fixed knots go to the same point on the bowsprit
        a,b=i/8,(i+1)/8
        color=ivory if i not in (0,3) else gold
        if i==7:paint(color,jib(a,0),jib(a,1),jib(b,0),True)
        else:panel(color,jib(a,0),jib(a,1),jib(b,1),jib(b,0),True)
    box(V((-fore*.578,0,195)),X*161,Y*119,W*72,teal)
    box(V((-fore*.578,0,290)),X*186,Y*145,W*23,gold)

def zeppelin():
    rings=19
    def point(i,j):
        a=tau*j/16.
        t=i/rings
        b=.46*sin(t*pi)**.57+.031
        return V((4040*(.5-t),1290*b*sin(a),1150*b*cos(a)))
    for i in range(rings):
        for j in range(16):
            c=[ivory,"DFC78F","E0DABB","F3DFB0"][j%4]
            if i in (0,18,4,13):c=gold
            elif i in (5,6,11,12):c=teal if j%3 else ocean
            elif abs(j-8)<=1:c=navy
            elif j in (4,12):c=red if i%3 else ivory
            panel(c,point(i,j),point(i,j+1),point(i+1,j+1),point(i+1,j))
    for j in range(16):
        paint(gold,point(0,j+1),point(0,j),X*2030)
        paint(navy,point(rings,j),point(rings,j+1),-X*2030)
    for s in (-1,1):
        for direction in (W,Y):
            seam(-X*1124,-X*1940+direction*s*892,99,teal,5,45)
            paint(red,-X*2040,-X*1940+direction*s*892,-X*1320,True)
        for i in range(4):
            p=Y*s*331+X*(i-1.5)*323
            seam(p-W*277,p*.54-W*730,22,gold)
        nacelle=Y*s*649-X*419-W*241
        seam(nacelle+X*271,nacelle-X*519,128,teal,8)
        seam(nacelle-X*498,nacelle-X*633,134,ice,8)
        seam(nacelle,O,56,navy)
    box(-W*758,X*755,Y*158,W*115,navy)
    box(-W*691,X*779,Y*186,W*55,gold)
    for j in range(9):
        box(V(((j-4)*157,0,-697)),X*55,Y*195,W*35,ice)
    seam(X*1960,X*2220,90,gold,6,19)
    seam(-X*1980,-X*2190,82,navy)

def glider():
    for sign in (-1,1):
        def screen(u,v):
            t=.04+.92*u
            front=1100.*cos(t*2.21)
            return V((front-(1031-754*t)*v,sign*(76.+t*1717),208.*sin(5.53*t)+179.*sin(v*pi)*(1.-t)))
        for j in range(12):
            seam(screen(j/12,0),screen((j+1)/12,0),39,navy,5)
            for i in range(4):
                c=(gold if j in (0,9) else red if j>=10 else ivory if i in (1,2) else "B36A38")
                panel(c,screen(j/12,i/4),screen((j+1)/12,i/4),screen((j+1)/12,(i+1)/4),screen(j/12,(i+1)/4),True)
        seam(-X*881,-X*1240+Y*sign*611+W*342,75,navy,5,43)
        paint(red,-X*1230,-X*1240+Y*sign*611+W*342,-X*717,True)
    seam(-X*1286,X*1057,75,navy,8,180)
    seam(X*1017,X*1297,192,ice,8,24)

for i,key in enumerate(("karst","caldera","citadel","spire")):
    mountain(i)
    exhibit(key,(-3450+i*2300,2890,0),.18)
arch();exhibit("arch",(-3330,0,0),.25)
lighthouse();exhibit("beacon",(-1120,0,0),.42)
zeppelin();exhibit("zeppelin",(1150,-180,657),.55,air=True)
glider();exhibit("glider",(3370,-170,455),.5,air=True)
for i,key in enumerate(("caravel","cutter","tug")):
    mariner(i)
    exhibit(key,(-2870+i*2810,-2850,10),.65,water=True)
assert len(RECORDS)==11
if WRITE:
    scene.world=bpy.data.worlds.new("Sea glass")
    scene.world.color=(.115,.201,.274)
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.32
    for name,strength,rot in [("Sundial",3.7,(.56,-.54,-.19)),("Rim",1.7,(-1.04,.41,0))]:
        lamp=bpy.data.lights.new(name,'SUN');lamp.energy=strength;lamp.angle=.25
        obj=bpy.data.objects.new(name,lamp)
        scene.collection.objects.link(obj)
        obj.rotation_euler=rot
    camera=bpy.data.cameras.new("Chart")
    obj=bpy.data.objects.new("Painted dock book",camera)
    scene.collection.objects.link(obj)
    obj.location=(240,-6730,5880)
    obj.rotation_euler=(V((0,0,580))-obj.location).to_track_quat('-Z','Y').to_euler()
    camera.type='ORTHO';camera.ortho_scale=9660
    camera.clip_end=35000;scene.camera=obj
    bpy.context.preferences.filepaths.save_version=0
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(HOME/"Fairwind.blend"),compress=True)
print("FAIRWIND ART PASS",len(RECORDS),"models",sum(n for _,n,_ in RECORDS),"triangles",RECORDS)
