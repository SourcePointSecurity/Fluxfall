"""Fluxfall Far Shore • coastal models and Blender source scene, in cm.

Run inside Blender 5.3 with --background --factory-startup --python-exit-code 1
--python Art/Lagoon.py -- --write . Omit --write to audit every triangle in
the twelve installed meshes without touching the files.
"""
import math
from math import pi, tau, sin, cos
from pathlib import Path
import random
import sys
import os
import bpy
from mathutils import Vector as V

HOME=Path(__file__).resolve().parent
MODELS=HOME.parent/"Content"/"Models"
WRITE="--write" in sys.argv
W=V((0,0,1))
X=V((1,0,0))
Y=V((0,1,0))
O=V()
MATS={}
RECORDS=[]
FACES=[]
PATCHES=[]
rand=random.Random(88204)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.name="The outer reef"
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.engine='CYCLES'
scene.cycles.samples=24
scene.render.resolution_x=2048
scene.render.resolution_y=1152
scene.render.resolution_percentage=100


def tint(hexval):
    return tuple(bytes.fromhex(hexval))


def material(rgb):
    if rgb not in MATS:
        m=bpy.data.materials.new("Lacquer "+bytes(rgb).hex().upper())
        m.diffuse_color=(*[c**2.2/255**2.2 for c in rgb],1)
        if m.node_tree is None:m.use_nodes=True
        bsdf=next(n for n in m.node_tree.nodes if n.type=="BSDF_PRINCIPLED")
        bsdf.inputs['Base Color'].default_value=m.diffuse_color
        bsdf.inputs['Roughness'].default_value=.53
        bsdf.inputs['Metallic'].default_value=.16
        m.roughness=.53
        m.metallic=.16
        MATS[rgb]=m
    return MATS[rgb]


def paint(c,a,b,d,both=False):
    pts=[tuple(round(x,3) for x in p) for p in (a,b,d)]
    assert (V(pts[1])-V(pts[0])).cross(V(pts[2])-V(pts[0])).length>.002
    FACES.append((tint(c),*pts))
    if both:FACES.append((tint(c),pts[0],pts[2],pts[1]))


def panel(c,a,b,d,e,both=False):
    paint(c,a,b,d,both)
    paint(c,a,d,e,both)


def ray(angle):
    return X*cos(angle)+Y*sin(angle)


def drum(origin,steps,n,offset=0,flare=0):
    last=None
    for i,(z,rx,ry,shift,color) in enumerate(steps):
        ring=[]
        for j in range(n):
            t=offset+tau*j/n
            r=1+flare*(sin(3*t+.41*i)*.63+cos(7*t-.26*i)*.337)
            ring.append(origin+W*z+shift+V((rx*r*cos(t),ry*r*sin(t),0)))
        if last:
            for k in range(n):
                panel(color,last[k-1],last[k],ring[k],ring[k-1])
        if i==0 or i==len(steps)-1:
            for k in range(n):
                a,b=ring[k-1],ring[k]
                if not i:a,b=b,a
                paint(color,a,b,origin+W*z+shift)
        last=ring


def stone(p,scale,ink,seed,n=6):
    a,b,h=scale
    steps=[(-h*.62,.86*a,.77*b,O,ink[0]),(-h*.05,a,b,X*(.13*a),ink[0]),
           (h*.64,.59*a,.64*b,Y*(-.18*b),ink[1])]
    drum(p,steps,n,seed,.17)


def palm(style):
    height=(1160,940,1260)[style]
    lean=(232,316,-147)[style]
    trunk=[]
    u=(-.04,0,.06,.19,.34,.49,.64,.78,.89,1.)
    for i,t in enumerate(u):
        r=(1-.51*t)*(45+(i<3)*15)
        shift=V((lean*(t*t+.2*t),59*sin(pi*t*1.39),0))
        trunk.append((t*height,r,r*.95,shift,("594236","966B44","83563B")[i%3]))
    drum(O,trunk,7,style*.47)
    center=trunk[-1][3]+W*(height-9)
    # Long ribbon fronds split deliberately along the blade to read against the sky.
    ink=[("13564E","279064","60A33C","BBC449"),
         ("173F3B","168D76","49BA74","B3D674"),
         ("16463C","36764E","719F40","C6B65A")][style]
    for j in range(11):
        theta=j*2.39996+style*1.97
        forward=ray(theta)
        side=W.cross(forward)
        r=rand.uniform(410,666)*(1.-.027*j)
        h=rand.uniform(525,630)
        droop=(1.66-j*.114)*h
        def blade(t,w):
            c=(center+forward*r*t+W*(t*h-t*t*droop)+X*(t*t*72))
            d=(sin(pi*t)**.69*82+3)*w
            return c+side*d-W*abs(d)*.39
        for k in range(7):
            t=k/7
            b=(k+1)/7
            for s in (-1,1):
                col=ink[int(k>0)+int(k>4)+int((j+s)%5==0)]
                panel(col,blade(t,0),blade(t+.037,.84*s),blade(b-.004,1.07*s),blade(b,0),True)
                # The outside blade is split into two overlapping points.
                if 0<k<6:
                    paint(col,blade(t+.031,.64*s),blade(b-.023,1.27*s),blade(b-.017,.79*s),True)
    for j in range(4):
        rot=ray(j*1.63)
        stone(center+rot*34-W*46,(31,27,44),("825039","CC8024"),j,5)


def island():
    profile=[(-467,1760,2450,O,"434F50"),(-120,1730,2420,O,"664B3C"),
             (-46,1480,2310,X*24,"AF8A58"),(19,1290,2140,X*28,"E1BC7D"),
             (57,1180,1910,Y*28,"F1D192"),(76,942,1590,Y*45,"C8B061"),
             (124,764,1408,X*18,"87984D"),(151,591,1210,X*24,"50784D")]
    drum(O,profile,28,.9,.126)
    for j in range(17):
        t=tau*j/17.
        r=rand.uniform(102,241)
        stone(V((1120*cos(t),1840*sin(t),11)),(r,r*.73,r*.73),
              [("455654","738077"),("675545","B99567"),("7D705B","C5AF82")][j%3],j)
    for j in range(12):
        t=tau*j/12
        stone(V((663*cos(t),1325*sin(t),90)),(175,189,182),("1F725A","438445"),j)


def conch():
    # Fluted scallop with a fan of warm nacre and a contrasting hinge.
    for i in range(12):
        def point(u,w):
            t=(u/12-.5)*1.88
            radius=17*w*(1+.066*(int(u)%2))
            return V((radius*cos(t),radius*sin(t),.85+sin(w*2.4)*(4.85-2*t*t)-.83*(int(u)%2)))
        col=("FFD3A0","E78E64","F5BC8F")[i%3]
        for j in range(1,4):
            panel(col,point(i,j/4),point(i,(j+1)/4),point(i+1,(j+1)/4),point(i+1,j/4),True)
    stone(V((3,0,1)),(4,6,2.3),("9D6057","CF8762"),.5)


def tangle(sea):
    n=14 if sea else 11
    for j in range(n):
        theta=j*2.39996
        d=ray(theta);b=W.cross(d)
        p=d*(j*.86)
        reach=rand.uniform(17,45)
        h=rand.uniform(21,50) if sea else rand.uniform(42,91)
        colors=("3C5440","4C9F61","B5C64E") if sea else ("506029","B1993F","E1CC6E")
        bend=0 if sea else 10
        def leaf(t,w):
            return p+W*(h*t-(reach*.58*t*t if sea else 0))+d*t*t*reach+b*w*(1-t*.94)*(5 if sea else 2.4)+X*bend*t*t
        for i in range(3):
            a=i/3;c=(i+1)/3
            panel(colors[i],leaf(a,-1),leaf(a,1),leaf(c,1),leaf(c,-1),True)


def baggage():
    for k in range(8):
        a=rand.uniform(3,8)
        stone(V((k*11,rand.uniform(-15,15),a*.15)),(a*.94,a,a*.79),
            (("44575A","B1C0B5"),("915D45","EAB77B"),("547C77","77AB99"))[k%3],k,5)


def star():
    stone(W*2.4,(4.88,4.9,3.94),("A24129","E58032"),0)
    for i in range(5):
        d=ray(tau*i/5);a=d*2.4;b=W.cross(d)
        p=d*15.5+W*.42;q=a+W*4.8
        for s in (-1,1):
            paint("FF9753",p,q,a+b*s*3,True)
        stone(d*6.2+W*3.9,(.76,.78,.59),("E89957","FFE2BB"),i,4)


def caisson():
    drum(O,[(-261,278,278,O,"1A3341"),(-140,261,261,O,"204656"),(-53,244,244,O,"436071"),
             (18,232,232,O,"163C48"),(35,231,231,O,"C08933"),(44,211,211,O,"FFC957"),
             (95,154,154,O,"364956")],16)
    for j in range(6):
        leg=ray(tau*j/6)*203
        drum(leg,[(35,13,13,O,"A57332"),(52,13,13,O,"212F3A")],5)


def bumper():
    # Rubber fender with a raised centre tube and enamel buttons.
    drum(O,[(0,16,16,O,"152F42"),(5,18,18,O,"2C3C43"),(9,17,17,O,"38586A"),
             (14,11,11,O,"163649"),(17,11,11,O,"B37723")],12)
    for i in range(5):
        drum(ray(i*tau/5)*8,[(17,1.5,1.5,O,"B09349"),(19,1.5,1.5,O,"FFDC72")],4)


def spray():
    for j in range(7):
        base=ray(j*1.8)*11
        h=rand.uniform(16,52)
        end=base+X*(22+j)
        root=base+W*2
        q=end+W*h
        for k in (-1,1):
            side=Y*(k*8.)
            paint("47835C",root,base+W*(.72*h)+side,q,True)
            paint("92AD6A",root,end+W*(.16*h)+side,q,True)


def save(key,location,scale=1.,prefix='lagoon_'):
    title=prefix+key
    palette=list(dict.fromkeys(t[0] for t in FACES))
    positions=list(dict.fromkeys(p for c,*face in FACES for p in face))
    idx={p:i for i,p in enumerate(positions)}
    data=bpy.data.meshes.new(title)
    data.from_pydata(positions,[],[tuple(idx[p] for p in face) for _,*face in FACES])
    for c in palette:data.materials.append(material(c))
    for t,face in zip(FACES,data.polygons):face.material_index=palette.index(t[0])
    data.update()
    obj=bpy.data.objects.new(title,data)
    scene.collection.objects.link(obj)
    obj.location=location
    obj.scale=(scale,)*3
    obj["Runtime asset"]=title+".tri"
    obj["Units"]="centimetres before turntable scale"
    assert len(data.polygons)==len(FACES)
    def f(v):
        s=f"{v:.3f}".rstrip('0').rstrip('.')
        return '0' if s=='-0' else s
    # Unreal procedurals read clockwise positions and sRGB paint.
    encoded="".join(" ".join([str(x) for x in c]+[f(x) for p in (a,d,b) for x in p])+"\n" for c,a,b,d in FACES).encode()
    file=MODELS/(title+".tri")
    if WRITE and (not file.exists() or encoded!=file.read_bytes()):
        temp=file.with_suffix(".tri.baking");temp.write_bytes(encoded);os.replace(temp,file)
    assert file.read_bytes()==encoded
    RECORDS.append((title,len(FACES),len(encoded)))
    FACES.clear()


if __name__=='__main__':
    for i,key in enumerate(("trade","leeward","atoll")):
        palm(i)
        save(key,(-1100+i*798,750,0))
    island();save("islet",(1910,970,-25),.31)
    conch();save("shell",(-1340,-662,0),11)
    tangle(True);save("fan",(-596,-710,0),4.72)
    tangle(False);save("rush",(92,-700,0),4.22)
    baggage();save("shingle",(599,-720,0),6.1)
    star();save("star",(1670,-630,0),18)
    caisson();save("caisson",(-1170,-1510,160))
    bumper();save("fender",(-230,-1610,0),11)
    spray();save("bush",(610,-1600,0),5)
    assert len(RECORDS)==12 and 2800<sum(n for _,n,_ in RECORDS)<16000

    if WRITE:
        world=bpy.data.worlds.new("Bluehour")
        world.color=(.26,.39,.52)
        scene.view_settings.view_transform='AgX'
        scene.view_settings.look='AgX - Medium High Contrast'
        scene.view_settings.exposure=.32
        scene.world=world
        sun=bpy.data.lights.new("Key",'SUN');sun.energy=3.45;sun.angle=.25
        obj=bpy.data.objects.new("Sun",sun)
        scene.collection.objects.link(obj)
        obj.rotation_euler=(.54,-.48,-.82)
        camera=bpy.data.cameras.new("Vellum")
        obj=bpy.data.objects.new("Catalog view",camera)
        scene.collection.objects.link(obj)
        obj.location=(150,-5870,3550)
        obj.rotation_euler=(V((90,0,390))-obj.location).to_track_quat('-Z','Y').to_euler()
        camera.type='ORTHO';camera.ortho_scale=5850
        camera.clip_end=35000;scene.camera=obj
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(HOME/"Lagoon.blend"),compress=True)
    print("LAGOON ART PASS",len(RECORDS),"models",sum(n for _,n,_ in RECORDS),"faces",RECORDS)
