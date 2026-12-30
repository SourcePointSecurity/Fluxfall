"""Rivet Guard. Raised kit, chipped paint and four yard liveries on the field rigs.
Blender 5.3, background. The source rigs are imported read-only. Only the fitted
parts, painting tables and a separate studio file are written by this script.
"""
from pathlib import Path
from math import sin,cos,pi
import random,sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import PursuitForge as p,Sightline as sight,Battalion as batt
import RivetGuardReserve as reserve
from PursuitForge import add,sub,mul,dot,cross,unit,hub,plate,beam,face,box,side,skew,bridge,octo
out=here.parent/'Content/Models'
ink=here.parent/'Source/Flux/RivetGuardParts.inl'
roles=(0,1,2,4)+reserve.roles
labels=('vanguard','lancer','bulwark','reaper')+reserve.labels
variants=('Ironworks','Porcelain','Keel','Verdigris')
# Stock, heavy enamel, foil, strap, repainted channel, ID badge, striping,
# deep score, raw metal, nickel, oiled link, left stencil, right stencil.
swatches=(
 ('11182A','394252','F2D8A9','7D301D','B35632','FFCB71','F7F0DB','391F22','D8B18D','959DA8','191B28','EBC99F','C65831'),
 ('152437','A8BAC5','FED197','554959','EAE6D8','174E79','3D6997','2C435C','EFF5FC','6486A6','172437','287DAA','F0E8DB'),
 ('201729','431D37','DFCBB7','672644','882D4B','97CCEA','F3CEA4','24132B','E8B696','A98675','301A2F','DC9565','A72953'),
 ('0A2227','2A6263','E8A052','1D393D','238F89','E0F4D1','FFE3A8','142029','B2DBC5','6D9595','192934','FC9B4B','9ACDB9'))
# Retain an exact role band, its live signal, and its silhouette on every outfit.
# Index 0 is a live lamp. 1 keeps unmodified paint. Other IDs select swatches.
paint={'eye':0,'paint':1,'light':1,'glow':1,'ink':2,'carbon':3,'gold':4,'ivory':4,'bone':4,'wine':5,
       'glass':5,'marine':6,'trim':4,'steel':11,'silver':10,'sole':12,'gasket':12,
       'raised':6,'badge':7,'tape':8,'ditch':9,'scratch':10,'left':13,'right':14,'link':12}
chip={'raised':'7AB193','badge':'F4D17A','tape':'EBD4B2','ditch':'351820','scratch':'D7DAE1','left':'D9A744','right':'ADA5C7','link':'25293D'}
kits={}
source={}
sides=(-1,1)
keys=('thigh','upper','torso','head','shin','foot','hand')
def data(t,n,j):
    a=p if t in (0,4) else sight if t<=2 else batt
    if a is p:
        key=p.asset(t//4,n,j)
        palette=p.palette(t//4)
    else:
        a.tint(t)
        key=a.asset(t,n,a.SLOT[j])
        palette=a.palette.copy()
    return key,a.models[key],dict(palette,**chip)
def triangle(m,x,points,label='Stencil'):
    # Eye-facing (+X) open markings, lifted just off their mounting flange.
    v=[(x,y,z) for y,z in points]
    if cross(sub(v[1],v[0]),sub(v[2],v[0]))[0]<0:v.reverse()
    p.current.append((label,m,v,[tuple(range(len(v)))]))
def stripe(m,x,y,z,d,h,k):
    triangle(m,x,[(y-d/2,z-h/2),(y+d/2,z-h/2),(y+d/2+k,z+h/2),(y-d/2+k,z+h/2)])
def bolt(x,y,z,r=.83):
    hub('scratch',(x,y,z),r,.9,6,label='Countersunk stud')
    stripe('ditch',x+.5,y-.21*r,z,.32*r,1.2*r,.43*r)
def vent(m,x,y,z,w,h,n,diagonal):
    for j in range(n):stripe(m,x,y+w*((j+.5)/n-.5)-diagonal*.5,z,w/n*.56,h,diagonal)
def head(t):
    if t==0:
        for s in sides:
            bridge('raised',s,15.2,3.2,[(5,5),(13,9),(16,7),(13,-1),(8,-3)],'Riveted jaw')
            bridge('tape',s,16.83,.45,[(6,4),(14,7),(13,5),(7,2)],'Cheek notch')
            bolt(16.85,11*s,.6)
        plate('link',17.42,1.32,[(-5,6),(5,6),(4,-1),(0,-3),(-4,-1)],'Filter guard')
        vent('scratch',18.17,0,2.6,7.5,4.7,5,.62)
    elif t==1:
        # Penannular bezel, hood and quarter points outside the exposed lens.
        p.rim('raised',(17.75,0,12),13.3,2.32,3.4,19,arc=(.25*pi,1.85*pi),label='Rotary sight shroud')
        for j in range(8):
            a=.35*pi+j*.19*pi
            skew('tape',19.65,12.09*cos(a),12+12.09*sin(a),1.75,.78,.46,a,'Lens scale')
        for s in sides:
            bridge('raised',s,10.7,10,[(6,22),(14,21),(17,28),(11,25)],'Scan hood')
            bridge('badge',s,16,1,[(8,22),(14,22),(15,25),(12,24)],'Lookup mark')
            bolt(19.7,s*10.45,5.51,1.04)
        plate('link',16,3,[(9,-1),(5,-5),(-5,-5),(-9,-1),(0,1)],'Coolant intake')
        vent('scratch',17.63,0,-2,9,2.5,5,0)
    elif t==2:
        for s in sides:
            bridge('raised',s,17.3,4.3,[(7,7),(17,9),(22,4),(18,-5),(9,-2)],'Chin dam')
            bridge('link',s,19.6,1,[(10,5),(17,6),(19,4),(17,-2),(10,0)],'Louvre backing')
            vent('scratch',20.2,14*s,2.6,6,4,3,1.5*s)
            bolt(19.65,s*18,0.14,1.13)
        plate('raised',18.45,3.5,[(-12,24),(-10,20),(0,18),(10,20),(12,24)],'Brow guard')
        for s in sides:triangle('tape',20.35,[(s*8,23),(s*5,20.1),(0,19.44)])
        bolt(20.3,0,22,1.32)
    else:
        for s in sides:
            bridge('raised',s,15.6,3.44,[(3,6),(13,10),(13,5),(4,-6)],'Porcelain mandible')
            bridge('tape',s,17.36,.48,[(5,4),(13,9),(6,2),(4,-3)],'Gilded edge')
            bolt(17.44,10*s,4)
            bridge('raised',s,12.7,6.8,[(9,21),(16,26),(24,32),(18,21)],'Serrated crown')
            bridge('badge',s,16.13,.66,[(11,21.6),(22,30),(17,22)],'Fin edge')
        plate('link',15.52,3,[(-4,6),(4,6),(1,-5),(-1,-5)],'Mandible slot')
        for j in range(3):
            w=3-j*.65
            triangle('scratch',17.17,[(-w,5-j*2),(w,5-j*2),(0,4-j*2)])
def shoulder(t):
    # Original strike seals are deliberately visible. The ID flap reads below the seal.
    x,z,w,h,skew_=((15.52,-7,21,7,1.58),(12.56,-6.2,18,8,2.02),(16.14,-7.81,26,8.25,2.6),(12.32,-7.22,17,8.5,2.5))[roles.index(t)]
    plate('raised',x-1,4,octo(0,z,w,h,1.89),'Serial flap',.94)
    plate('link',x+1,.84,octo(0,z,w-2.53,h-1.5,1.21),'Turned border',.91)
    vent('left',x+1.55,-.19*w,z,w*.37,h*.44,3,-skew_)
    stripe('right',x+1.55,w*.185,z,w*.25,h*.44,-skew_)
    if t:bolt(x+1.33,.324*w,z,.77)
    if t in (1,2):
        y=13.42 if t==1 else 20.5
        for s in sides:
            side('raised',-2,s*y,2,18,3.28,13,3,'Service hatch')
            hub('link',(-2,s*(y+2),2),4.5,2.46,8,(0,1,0),'Bolt lock')
            hub('badge',(-2,s*(y+3.39),2),3.32,.85,6,(0,1,0),'Service seal')
def chest(t):
    for s in sides:
        if t==0:
            bridge('raised',s,19.55,6.1,[(9,33),(19,37),(22,31),(14,24),(9,25)],'Steam rib')
            bridge('tape',s,22.6,.66,[(12,31),(20,35),(19,33),(11,29)],'Tank register')
            bolt(22.7,15*s,27.5,1.08)
        elif t==1:
            bridge('raised',s,19.14,6.43,[(11,48),(22,55),(28,51),(20,34),(12,37)],'Capacitor wing')
            bridge('link',s,22.73,1.3,[(13,47),(21,51),(25,50),(19,38),(14,39)],'Intercooler')
            vent('tape',23.46,18.6*s,44.5,7,8.6,4,s*2.6)
            bolt(22.8,23*s,51.8,1.2)
            bolt(22.8,18.6*s,36.8,1)
        elif t==2:
            bridge('raised',s,22.35,6.9,[(16,56),(30,56),(34,50),(32,32),(26,29),(21,33)],'Suspended grill')
            bridge('link',s,25.8,2,[(19,53),(28,53),(31,49),(29,35),(24,34)],'Air dam')
            for j in range(4):
                k=36.8+j*4.3
                bridge('scratch',s,26.83,.75,[(24-j*.93,k),(29,k),(29,k+2),(23.5-j*.93,k+2)],'Intake vanes')
            bolt(26.17,27*s,31.4,1.3)
            bolt(26.17,31*s,50.4,1.18)
            bridge('badge',s,25.94,.6,[(17,55),(26,55),(26,53.4),(18,53.4)],'Band')
        else:
            bridge('raised',s,20.3,5.7,[(7,37),(27,50),(28,45),(16,33),(9,30)],'Flight rail')
            bridge('tape',s,23.33,.63,[(8,36),(26,48),(13,37),(8,34)],'Quill edge')
            for k in range(3):
                a=13+k*3
                bridge('badge',s,23.31,.7,[(a,34+k*2.4),(a+3,35+k*2.4),(a+4,38+k*2.4)],'Quill cuts')
            bolt(23.2,10*s,33.05,1.07)

def abrasion(t,j,base,allow):
    """Pair a split paint edge with a narrower glint of metal in the cut.
    Work on the plate plane, use strictly internal barycentric coordinates.
    A mobile part never swims through a world-space texture."""
    rng=random.Random(t*53+j*411)
    surfaces=[]
    for material,a,c,b in p.tris(base):
        if material not in ('raised','paint','light','carbon','steel','bone','ivory','wine','trim'):continue
        normal=cross(sub(b,a),sub(c,a))
        if dot(normal,normal)<60:continue
        n=unit(normal)
        at=mul(add(add(a,b),c),1/3.)
        if n[0]<-.32 or n[2]<-.6:continue
        priority=rng.uniform(.7,1.2)*(1+n[0]*.52)*max(4,dot(n,at))*(dot(normal,normal)**.23)
        surfaces.append((priority,n,a,b,c))
    for _,n,a,b,c in sorted(surfaces,reverse=True)[:allow]:
        # A tangential gouge and two chipped knuckles.
        u=sub(b,a);v=sub(c,a)
        def pos(i,j,d):return add(a,add(mul(n,d),add(mul(u,i),mul(v,j))))
        def cut(key,tri,d):
            q=[pos(x,y,d) for x,y in tri]
            if dot(cross(sub(q[1],q[0]),sub(q[2],q[0])),n)<0:q.reverse()
            p.current.append(('Bare metal' if key=='scratch' else 'Slipped paint',key,q,[(0,1,2)]))
        s=rng.uniform(.006,.19);k=rng.uniform(.13,.29)
        cut('ditch',[(.06,k+s),(.74,s),(.21,k+s+.053)],.074)
        cut('scratch',[(.08,k+s+.025),(.71,s+.016),(.23,k+s+.085)],.081)
        cut('scratch',[(.07,s+.056),(.23,s+.014),(.092,s+.117)],.088)
        cut('ditch',[(.27,s+.071),(.34,s+.068),(.28,s+.103)],.07)
def generate():
    p.build();sight.build();batt.build()
    for t,label in zip(roles,labels):
        for n in range(3):
            for j in range(3 if n else 7):
                k,b,pal=data(t,n,j)
                source[t,n,j]=k,b,pal
                if n or j not in (1,2,3):continue
                key='rivetguard_'+label+'_'+keys[j]
                p.part(key)
                if t in reserve.roles:
                    module=sys.modules[__name__]
                    (reserve.shoulder,reserve.chest,reserve.head)[j-1](module,t)
                    scatter=reserve.jitters(t)
                else:
                    (shoulder,chest,head)[j-1](t)
                    scatter=8 if t==0 else 14 if t==4 else 18
                abrasion(t,j,b+p.current,scatter)
                kits[t,j]=key,p.current
def render_tri(seg,pal):
    def fmt(v):return '0' if abs(v)<.0005 else f'{v:.3f}'.rstrip('0').rstrip('.')
    for mat,a,b,c in p.tris(seg):
        color=' '.join(map(str,bytes.fromhex(pal[mat])))
        yield f'{color} '+ ' '.join(map(fmt,a+b+c))+'\n'
def rgb(hex):return '0x'+hex.upper()
def manifest(validate):
    inc=['// Generated by Art/RivetGuard.py. Original geometry remains immutable.',
         'static constexpr uint32 Houses[4][13]={']
    inc += ['    {'+','.join(map(rgb,colors))+'},' for colors in swatches]
    inc+=['};','static constexpr FPaint Dyes[][24]={']
    for t in roles:
        pal=source[t,0,1][2]
        assert len(set(map(str.lower,pal.values())))==len(pal)
        assert len(pal)<=24
        inc.append('    {'+','.join('{'+rgb(v)+','+str(paint[k])+'}' for k,v in pal.items())+'},')
    inc+=['};','static constexpr FPiece Parts[][13]={']
    for t in roles:
        inc.append('    {')
        for n in range(3):
            total=extra=draw=0
            for j in range(3 if n else 7):
                k,b,pal=source[t,n,j]
                rows=list(render_tri(b,pal))
                assert ''.join(rows).encode('ascii')==(out/(k+'.tri')).read_bytes(),k
                lamp=any(m=='eye' for _,m,_,_ in b)
                mult=1 if j in (2,3) else 2
                draw+=mult*(1+int(lamp));total+=mult*len(rows)
                wear='nullptr,0'
                if n==0 and (t,j) in kits:
                    name,fit=kits[t,j]
                    added=list(render_tri(fit,pal))
                    file=out/(name+'.tri');raw=''.join(added).encode('ascii')
                    if validate:assert file.read_bytes()==raw
                    else:file.write_bytes(raw)
                    wear='TEXT("'+name+'"),'+str(len(added))
                    extra+=mult*len(added)
                inc.append(f'        {{TEXT("{k}"),{len(rows)},{wear},{str(lamp).lower()}}},')
            print('Fitted',t,n,total,'+',extra,'=',total+extra,draw,'groups')
            cap=(13500,1950,1200) if t in (0,4) else (13300,3720,1250) if t<3 else (8500,2600,900)
            assert total+extra<=cap[n],(t,n,total+extra)
        inc.append('    },')
    inc+=['};']
    data=('\n'.join(inc)+'\n').encode('ascii')
    if validate:assert ink.read_bytes()==data
    else:ink.write_bytes(data)

def tint(t,j,m,v,pal):
    id=paint[m]
    if j==3 and id in (13,14):id=27-id
    if id==1 and j in (0,3,6):id=6
    return pal[m] if id<2 else swatches[v][id-2]
def poses():
    import zlib
    path=here/'RivetGuardSamples.z'
    csv=here.parent/'Saved/Release13/RivetGuard.csv'
    if '--refresh-poses' in sys.argv:
        samples=csv.read_bytes().replace(b'\r\n',b'\n')
        path.write_bytes(zlib.compress(samples,9))
    result={}
    for row in zlib.decompress(path.read_bytes()).splitlines():
        values=row.split()
        t,v,f,k=map(int,values[:4])
        result[t,v,f,k]=tuple(map(float,values[4:]))
    return result
def studio():
    import bpy
    from mathutils import Vector
    from math import radians
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.world=bpy.data.worlds.new('Atelier')
    s.world.color=(.16,.2,.28)
    s.frame_start=1
    s.frame_end=145
    s.render.fps=24
    poseset=poses()
    # Use the angle and pose values from the same C++ joints as the game.
    def place(ob,t,v,slot):
        for f in range(49):
            x,y,z,pitch,yaw,roll,stretch=poseset[t,v,f,slot]
            ob.location=x,y,z
            ob.rotation_euler=(-radians(roll),-radians(pitch),radians(yaw))
            ob.scale=1,1,stretch
            for field in ('location','rotation_euler','scale'):
                ob.keyframe_insert(data_path=field,frame=1+f*3)
    tile=here/'T_Galleria.tga'
    img=bpy.data.images.load(str(tile)) if tile.exists() else None
    if img:
        img.colorspace_settings.name='Non-Color'
        img.alpha_mode='CHANNEL_PACKED'
    mats={}
    def material(c,emit):
        key=c,emit
        if key in mats:return mats[key]
        def linear(q):
            t=q/255
            return t/12.92 if t<=.04045 else ((t+.055)/1.055)**2.4
        col=tuple(map(linear,bytes.fromhex(c)))+(1.,)
        m=bpy.data.materials.new(('Lens ' if emit else 'Finish ')+c)
        m.diffuse_color=col
        m.use_nodes=True
        graph=m.node_tree
        b=graph.nodes.get('Principled BSDF')
        b.inputs['Base Color'].default_value=col
        b.inputs['Metallic'].default_value=.19
        b.inputs['Roughness'].default_value=.43
        if emit:
            b.inputs['Emission Color'].default_value=col
            b.inputs['Emission Strength'].default_value=4.
        elif img:
            texture=graph.nodes.new('ShaderNodeTexImage')
            texture.image=img
            texture.location=-750,50
            wear=graph.nodes.new('ShaderNodeMath')
            wear.operation='MULTIPLY_ADD'
            wear.inputs[1].default_value=.61
            wear.inputs[2].default_value=.65
            wear.location=-400,-140
            graph.links.new(texture.outputs['Alpha'],wear.inputs[0])
            mix=graph.nodes.new('ShaderNodeVectorMath')
            mix.operation='SCALE'
            mix.inputs[0].default_value=col[:3]
            mix.location=-200,250
            graph.links.new(wear.outputs[0],mix.inputs['Scale'])
            graph.links.new(mix.outputs[0],b.inputs['Base Color'])
            separate=graph.nodes.new('ShaderNodeSeparateColor')
            separate.location=-480,290
            graph.links.new(texture.outputs['Color'],separate.inputs[0])
            graph.links.new(separate.outputs[2],b.inputs['Roughness'])
        mats[key]=m
        return m
    for ti,t in enumerate(roles):
        for v in range(4):
            group=bpy.data.collections.new(labels[ti].title()+' / '+variants[v])
            s.collection.children.link(group)
            rig=bpy.data.objects.new(group.name,None)
            group.objects.link(rig)
            rig.location=(0,(v-1.5)*155+830*(ti//4),(3-ti%4)*222+86)
            rig.rotation_euler.z=(.12,-.21,.16,-.19)[v]
            for j,idx in enumerate(p.PART):
                name,base,pal=source[t,0,idx]
                fitted=kits.get((t,idx),(None,[]))[1]
                verts=[];polys=[];inks=[]
                for label,m,points,faces in base+fitted:
                    start=len(verts)
                    verts.extend(points)
                    mat=material(tint(t,j,m,v,pal),m=='eye')
                    polys.extend([tuple(start+i for i in face) for face in faces])
                    inks.extend([mat]*len(faces))
                mesh=bpy.data.meshes.new(name)
                mesh.from_pydata(verts,[],polys)
                mesh.update()
                assert not mesh.validate(),name
                for mat in dict.fromkeys(inks):mesh.materials.append(mat)
                uv=mesh.uv_layers.new()
                indices={mat:k for k,mat in enumerate(mesh.materials)}
                for face,mat in zip(mesh.polygons,inks):
                    face.material_index=indices[mat]
                    n=face.normal
                    u=Vector((1,0,0) if abs(n.z)>.97 else (0,0,1)).cross(n).normalized()
                    w=n.cross(u)
                    for loop in face.loop_indices:
                        pt=mesh.vertices[mesh.loops[loop].vertex_index].co
                        uv.data[loop].uv=(pt.dot(u)*2.65/150.,pt.dot(w)*2.65/150.)
                ob=bpy.data.objects.new(name,mesh)
                ob.parent=rig;group.objects.link(ob)
                place(ob,t,v,j)
            print('Rig',group.name)
    s.frame_set(50)
    s.render.engine='CYCLES'
    s.cycles.samples=5
    s.cycles.use_denoising=True
    s.render.image_settings.file_format='PNG'
    s.render.resolution_x=1280;s.render.resolution_y=1792
    s.render.resolution_percentage=100
    bpy.ops.object.camera_add(location=(1540,0,450))
    cam=bpy.context.object
    s.camera=cam
    cam.data.type='ORTHO'
    cam.data.ortho_scale=898
    cam.data.clip_end=4500
    cam.rotation_euler=(Vector((0,0,442))-cam.location).to_track_quat('-Z','Y').to_euler()
    for loc,c,lux,size in [((800,-410,820),(.98,.96,1),9600000,720),((-340,200,730),(.72,.93,1),8500000,450),((340,510,290),(1,.75,.5),3700000,300)]:
        bpy.ops.object.light_add(type='AREA',location=loc)
        l=bpy.context.object;l.data.color=c;l.data.energy=lux;l.data.size=size
        l.rotation_euler=(Vector((0,0,440))-l.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.wm.save_as_mainfile(filepath=str(here/'RivetGuard.blend'),compress=True)
    if '--render' in sys.argv:
        s.world.color=(.021,.025,.051)
        for page,suffix in enumerate(('', 'Reserve', 'ReserveB')):
            if page==0 and '--reserve-only' in sys.argv:continue
            shift=page*830
            if page==2:s.render.resolution_y=1350;cam.data.ortho_scale=676
            cam.location.y=shift;cam.location.z=450+(110 if page==2 else 0)
            for lamp in s.objects:
                if lamp.type=='LIGHT':
                    lamp.location.y+=830 if page else 0
            s.render.filepath=str(here.parent/'Saved/Release13'/('RivetGuard'+suffix+'.png'))
            bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    generate()
    manifest('--validate' in sys.argv)
    if '--validate' not in sys.argv:studio()

