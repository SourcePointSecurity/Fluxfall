"""The crucible, a suspended forge and two field cells. Centimeters, Z up.
Run with Blender in background to rebuild the meshes, motion study and preview.
"""
from math import sin,cos,pi,tau,hypot,radians
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
shared=here if (here/'Prismforge.py').exists() else here.parents[2]/'Prismforge'/'Runtime'/'Art'
sys.path.insert(0,str(shared))
from Prismforge import start,shape,beam,panel,arc,library,triangles
paint={'smoke':'182331','iron':'394a56','nickel':'9aa9ac','copper':'c67c3d','amber':'e29538','hot':'fff1c1'}
paint={k:tuple(bytes.fromhex(c)) for k,c in paint.items()}
Z=(0.,0.,1.)
def pos(t,d,x,z):return (d*cos(t)-x*sin(t),d*sin(t)+x*cos(t),z)
def shell(name,m,rows,n=16,p=0.):
    shape(name,m,[[pos(p+tau*j/n,r,0.,z) for j in range(n)] for z,r in rows])
def rim(name,m,rows,t):
    shape(name,m,[[pos(t,x,y,z) for x,y in [(a,-w),(b,-w),(b,w),(a,w)]] for z,a,b,w in rows])
def face(name,m,t,d,y,z,w,h,thick,b=.5):
    panel(name,m,pos(t,d,y,z),(-sin(t),cos(t),0),Z,w,h,thick,b)
def brace(name,m,t,a,b,r,d=None,n=6):beam(name,m,pos(t,*a),pos(t,*b),r,d,n)
def press():
    start('iron_press')
    shell('Firebox','smoke',[(1.45,28),(5,40),(18,54),(25,52),(43,40),(93,40),(103,49),(121,48),(132,37)])
    arc('nickel',(0,0,6),46,23,10,16,2,lip=3,label='Injection face')
    shell('Pressure bell','iron',[(10.1,48),(16,57),(24,57),(32,47)])
    shell('Molten core','hot',[(26,51),(35,44),(46,45),(95,45),(99,50),(104,47)])
    shell('Belly band','copper',[(58,43),(62,52),(68,52),(70,44)])
    shell('Intake','nickel',[(99,48),(104,57),(114,56),(117,52)])
    shell('Upper winding','iron',[(117,50),(123,57),(129,58),(135,45)])
    arc('hot',(0,0,118.6),54,43,3,20,2,label='Warning drum')
    arc('hot',(0,0,135),44,24,5.8,16,2,label='Crucible rim')
    for i in range(8):
        t=(i+.5)*tau/8
        rim('Insulated rib','iron',[(10,37,49,10),(31,45,65,13),(94,44,62,12),(111,45,54,10)],t)
        rim('Facade','smoke',[(24,59,68,8),(36,56,73,12),(87,55,73,12),(105,54,66,8)],t)
        rim('Firebrick shroud','amber' if i%2==0 else 'copper',[(29,62,72,11),(34,64,75,11),(81,64,75,11),(93,61,72,11)],t)
        face('Service panel','smoke',t,75,0,60,16,34,1.9,2.5)
        for j in (-1,0,1):
            face('Burn indicator','hot',t,76,0,60+j*8,11,3.4,1,0)
        for s in [-1,1]:
            brace('Tie rod','nickel',t,(61,14*s,25),(61,14*s,100),2.4)
        if i%2==1:
            for j in (38,81):
                brace('Coolant union','copper',t,(72,0,j),(82,0,j),5.1,4.9,8)
            brace('Return pipe','nickel',t,(81,0,37),(81,0,82),3.9,None,8)
            for z in (47,56,65,74):brace('Flow gauge','hot',t,(81,0,z),(81,0,z+2),4.5)
        else:
            for j in (26,102):
                brace('Hinge collar','smoke',t,(55,0,j),(78,0,j),6.5,5.1,8)
                brace('Seat','nickel',t,(77,0,j),(80,0,j),4.5,4.2,6)
        brace('Air bleed','copper',t,(52,0,18),(69,0,10),4.6,6.0,6)
        brace('Valve aperture','hot',t,(68,0,10.48),(70,0,9.52),4.5,None,6)
    shell('Core tip','hot',[(0,19),(.62,21),(2.5,26)])
def head():
    start('iron_head')
    shell('Ram','smoke',[(0,31),(7,41),(27,43),(33,49),(55,42),(63,32)])
    shell('Strike plate','nickel',[(.5,33),(4,49),(13,50),(18,46)])
    shell('Power','hot',[(17,45),(31,48),(35,45)])
    shell('Jacket','iron',[(31,47),(36,51),(48,51),(56,44)])
    arc('copper',(0,0,48),51.5,39,5,16,2,label='Stop band')
    shell('Cap','amber',[(53,43),(60,39),(63.5,32)])
    arc('hot',(0,0,62.5),34,24,3.9,16,2,label='Safety light')
    for i in range(8):
        t=i*tau/8
        rim('Steel tooth','iron',[(3,42,50,10),(11,43,57,12),(29,44,55,10),(39,43,51,9)],t)
        face('Registration','hot',t,56.8,0,15,11,5,1.8,0)
        brace('Stud','nickel',t,(50,0,40),(53,0,40),4,3.65,6)
def cell():
    start('iron_cell')
    shell('Plasma','hot',[(4,10),(19,20),(50,22),(75,14),(85,6)],12)
    shell('Contact','iron',[(0,12),(7,18),(11,30),(17,31),(22,20)],12)
    shell('Spindle','smoke',[(20,20),(25,24),(32,24),(33,14)],12)
    shell('Header','iron',[(57,17),(61,25),(70,30),(74,27),(78,13)],12)
    for z in (15,69):arc('copper',(0,0,z),32,20,4,12,2,label='Clip band')
    for i in range(4):
        t=i*tau/4
        rim('Carrier','copper',[(14,24,30,8),(30,22,37,10),(56,21,37,9),(71,25,31,8)],t)
        rim('Shield','iron',[(30,35,37,9),(35,34,39,10),(50,34,39,10),(56,35,37,9)],t)
        for j in (-1,0,1):
            face('Charge segment','hot',t,39,0,43+j*5,10,2.55,1.,0)
        brace('Rod','nickel',t+pi/4,(26,0,17),(26,0,69),2.45)
        brace('Latch','amber',t,(28,0,68),(34,0,79),3.2,2.8,5)
    shell('Crest','hot',[(78,12),(84,10),(87,4)],8)
def collar():
    start('iron_collar')
    arc('hot',(0,0,0),33,30,3.4,18,2,label='Orbital')
    for i in range(3):
        t=i*tau/3
        arc('iron',(0,0,0),35,27,7,6,2,i*120-41,i*120+41,label='Keeper')
        arc('copper',(0,0,3.3),34,26,2,5,2,i*120-32,i*120+32,label='Etched edge')
        rim('Arrow','hot',[(-11,27,33,1),(-4,27,37,8),(6,27,37,8),(10,27,33,6)],t)
def export():
    budget=0
    for draw,r,lo,hi in [(press,89,0,138),(head,61,0,65),(cell,42,0,88),(collar,39,-13,13)]:
        draw()
        name='iron_'+draw.__name__
        parts=library[name]
        fn=here.parent/'Content'/'Models'/(name+'.tri')
        rows=list(triangles(parts));budget+=len(rows)
        pts=[p for _,a,b,c in rows for p in [a,b,c]]
        radius=max(hypot(x,y) for x,y,z in pts)
        top=max(p[2] for p in pts);foot=min(p[2] for p in pts)
        print(name,'solids',len(parts),'tris',len(rows),'max radius',round(radius,1),'z',foot,top)
        assert radius<=r and lo<=foot and top<=hi,name
        assert {paint[m] for m,a,b,c in rows if paint[m][0]==255}=={(255,241,193)}
        lines=[' '.join([*map(str,paint[m]),*('%.5f'%v for v in a+c+b)]) for m,a,b,c in rows]
        assert len(set(lines))==len(lines),name
        for label,mat,points,faces in parts:
            # Every boundary edge must be shared by an opposing pair.
            from collections import Counter
            edge=Counter((a,b) for face in faces for a,b in zip(face,(*face[1:],face[0])))
            assert all(n==1 and edge[b,a]==1 for (a,b),n in edge.items()),label
        fn.write_text('\n'.join(lines)+'\n')
    print('All four components',budget,'triangles')
    assert budget<9000
def studio():
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.name='Furnace assembly'
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.render.engine='CYCLES';s.cycles.samples=16;s.cycles.max_bounces=4
    s.render.resolution_x=1430;s.render.resolution_y=940
    s.world=bpy.data.worlds.new('Workshop');s.world.color=(.07,.11,.16)
    s.view_settings.look='AgX - Medium High Contrast'
    def surface(key,rgb,tint=None):
        m=bpy.data.materials.new(key);m.use_nodes=True
        b=m.node_tree.nodes.get('Principled BSDF').inputs
        tint=tint if key=='hot' else None
        color=tint or tuple((x/255.)**2.2 for x in rgb)
        b['Base Color'].default_value=color+(1,)
        b['Metallic'].default_value=.48 if key in ['amber','smoke'] else .68
        b['Roughness'].default_value=.46 if key=='smoke' else .31
        if tint:
            b['Emission Color'].default_value=color+(1,)
            b['Emission Strength'].default_value=4.
        m.diffuse_color=color+(1,)
        return m
    mats={k:surface(k,c) for k,c in paint.items() if k!='hot'}
    def group(part,title,tint):
        # Keep component origin and join by material for low edit overhead.
        parent=bpy.data.objects.new(title,None);s.collection.objects.link(parent)
        parent.empty_display_size=8
        emit=surface('hot',paint['hot'],tint);emit.name=title+' charge'
        for key in paint:
            v=[];f=[]
            for name,k,verts,faces in library['iron_'+part]:
                if key!=k:continue
                m=len(v);v.extend(verts);f.extend(tuple(i+m for i in poly) for poly in faces)
            if not f:continue
            mesh=bpy.data.meshes.new(title+' '+key)
            mesh.from_pydata(v,[],f);mesh.update()
            assert not mesh.validate()
            mesh.materials.append(emit if key=='hot' else mats[key])
            o=bpy.data.objects.new(title+' '+key,mesh);s.collection.objects.link(o);o.parent=parent
            if key!='hot':
                mod=o.modifiers.new('Study edge polish','BEVEL');mod.width=.34;mod.segments=2;mod.limit_method='ANGLE'
        return parent
    ice=(.025,.7,1.);fire=(1.,.26,.019)
    chamber=group('press','Crucible',fire)
    upper=group('head','Power ram',fire)
    a=group('cell','Bank',ice);b=group('cell','Stoke',fire)
    ring=group('collar','Carrier tell',(.96,.056,.019))
    s.render.fps=60;s.frame_start=1;s.frame_end=180
    gap=1e5
    for frame in range(1,181):
        t=(frame-1)/60.
        beat=.5+.5*sin(6.4*t)
        phase=1.-beat**4
        h=51.+4.*beat
        gap=min(gap,148.+54.*phase-137.9)
        for obj,x,y,z,r in [(chamber,0,0,h,0),(upper,0,0,h+148.+phase*54.,t*23),
                            (a,38,-145,29.+beat*12.,60.*t),(b,-30,145,29.+beat*12.,-60.*t),
                            (ring,0,0,15.,185.*t)]:
            obj.location=(x,y,z);obj.rotation_euler.z=radians(r)
            obj.keyframe_insert(data_path='location',frame=frame)
            obj.keyframe_insert(data_path='rotation_euler',frame=frame)
    assert gap>=10
    print('Minimum press clearance',gap)
    bpy.ops.mesh.primitive_plane_add(size=6000,location=(0,0,0))
    bpy.context.active_object.data.materials.append(surface('Bench',(35,49,65)))
    for i,(pos,energy,size,col) in enumerate([((330,-172,435),2700000,300,(.89,.94,1)),((200,245,217),1950000,260,(1,.68,.48)),((-166,-178,284),2680000,220,(.25,.72,1)),((120,-211,24),430000,100,(.34,.63,1.))]):
        lamp=bpy.data.lights.new('Bar '+str(i),'AREA')
        lamp.energy=energy;lamp.size=size;lamp.color=col
        o=bpy.data.objects.new(lamp.name,lamp);s.collection.objects.link(o)
        o.location=pos;o.rotation_euler=(Vector((0,0,103))-o.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(865,256,386))
    c=bpy.context.active_object
    c.rotation_euler=(Vector((0,0,133))-c.location).to_track_quat('-Z','Y').to_euler()
    c.data.lens=63;c.data.clip_end=3580;s.camera=c
    s.frame_set(12)
    s.render.filepath='//Crucible.png'
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(here/'Crucible.blend'),compress=True)
    bpy.ops.render.render(write_still=True)
    bpy.ops.wm.open_mainfile(filepath=str(here/'Crucible.blend'))
    from math import isclose
    for f in range(1,181):
        bpy.context.scene.frame_set(f)
        z=(bpy.data.objects['Power ram'].matrix_world.translation-bpy.data.objects['Crucible'].matrix_world.translation).z
        assert isclose(z,148+54*(1-(.5+.5*sin(6.4*(f-1)/60))**4),abs_tol=.00011)
    print('Reopened 180 machine poses')
if __name__=='__main__':
    export()
    if 'bpy' in sys.modules:studio()

