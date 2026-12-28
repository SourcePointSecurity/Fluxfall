"""Cartouche. Author 6 sets of reliefs for the upper shield ends, sides and pillar footings.
Run blender -b -t 1 --factory-startup -P Art/Cartouche.py, or pass -- --export to export edits from an open master.
Pass -- --verify to reopen the authored studio and verify exports without writing them.
An assembly is in centimetres. Four local faces use an embedded open back, with bevel planes modelled into the relief."""
from pathlib import Path
from math import sin,cos,tau
import bpy,sys
from mathutils import Vector
home=Path(__file__).resolve().parent
out=home.parent/'Content/Models'
sets=('spire','bore','locks','nacre','dynamo','weaver')
# gasket, wash, paint, fired enamel, polished metal, patina, pale edge, cabochon
palettes=[
 '102331 143e4a 26646c 76cfbc c78d40 88502c f3da9f deffed',
 '231724 442332 903036 da5228 de8347 814633 f6c786 fde7aa',
 '102638 123950 185388 3bbcd0 d7773d 813a27 fbd084 c3ffff',
 '162439 344366 678a9b d9e6d6 b28952 614738 f9de91 78fff6',
 '151623 222e39 48414e bb4e29 e28f4b 8d4828 fdc67d fee0a2',
 '141129 29244d 534076 9673c0 be8a55 6c4545 f9ca8d b9e4ff']
def color(token):return tuple(bytes.fromhex(token))
def paint(value,label):
    entry=bpy.data.materials.new(label)
    entry['rgb']=value
    if bpy.app.version<(5,0,0):entry.use_nodes=True
    p=entry.node_tree.nodes.get('Principled BSDF')
    c=tuple((v/255.)**2.2 for v in value)+(1.,)
    p.inputs['Base Color'].default_value=entry.diffuse_color=c
    p.inputs['Metallic'].default_value=.62 if label.split()[-1] in ('4','5','6') else .19
    p.inputs['Roughness'].default_value=.33
    return entry
def bevel(x,z,w,h,r):
    W,H=w/2,h/2
    return [(x+u,z+v) for u,v in [(-W+r,-H),(W-r,-H),(W,-H+r),(W,H-r),(W-r,H),(-W+r,H),(-W,H-r),(-W,-H+r)]]
def rect(x,z,w,h):
    return [(x+s*w/2,z+t*h/2) for s,t in ((-1,-1),(1,-1),(1,1),(-1,1))]
def gem(x,z,w,h):return [(x-w/2,z),(x,z-h/2),(x+w/2,z),(x,z+h/2)]
def disc(x,z,r,n=8,theta=0):return [(x+r*cos(theta+i*tau/n),z+r*sin(theta+i*tau/n)) for i in range(n)]
def panel(label,pts,mat,d,base=None,rim=None,ratio=.95,facet=None):
    # Local relief front points +X. Winding reverses in the UE writer.
    n=len(pts)
    if sum(a*v-u*b for (a,b),(u,v) in zip(pts,pts[1:]+pts[:1]))<0:pts=list(reversed(pts))
    cx=sum(u for u,v in pts)/n
    cz=sum(v for u,v in pts)/n
    verts=[];faces=[];colors=[]
    def put(t,u,v):
        a,b=(t+extent,u)
        if side==0:q=(a,b,v)
        elif side==1:q=(-b,a,v)
        elif side==2:q=(-a,-b,v)
        else:q=(b,-a,v)
        verts.append(q)
    for u,v in pts:put(d,cx+(u-cx)*ratio,cz+(v-cz)*ratio)
    if facet:
        put(d+facet[0],cx,cz)
        for i in range(n):
            faces.append((i,(i+1)%n,n));colors.append(facet[1+i%(len(facet)-1)])
    else:
        faces.append(tuple(range(n)));colors.append(mat)
    if base is not None:
        m=len(verts)
        for u,v in pts:put(base,u,v)
        for i in range(n):
            j=(i+1)%n;faces.append((m+i,m+j,j,i))
            a,b=pts[i],pts[j]
            colors.append((6 if a[0]>b[0] else 5) if rim=='cut' else rim if rim is not None else 0)
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(verts,[],faces)
    for p in paints:mesh.materials.append(p)
    for i,face in enumerate(mesh.polygons):face.material_index=colors[i]
    ob=bpy.data.objects.new(label,mesh)
    col.objects.link(ob);ob.parent=pivot
def apse(k):
    panel('Iron shoe',bevel(0,85,136,72,14),1,.96,-.8,0,.94)
    panel('Chased brass',bevel(0,85,126,65,11),4,1.78,.84,'cut',.95)
    panel('Enamel bed',bevel(0,85,114,57,10),0,2.05,1.7,5,.98)
    for s in (-1,1):
        panel('Ribbed ferrule',[(s*52,67),(s*60,74),(s*60,96),(s*52,103)],2,2.48,1.7,6,.91)
        for j in (-1,1):panel('Stud',gem(47*s,85+15*j,6,6),6,2.24)
    def r(h,x,y,w,b,c=3):
        panel('Piercing',rect(x,85+y,w,b),c,h,2.,2,.98)
    def wing(coords,s,p=3,h=2.96):
        panel('Forged vane',[(s*x,85+y)for x,y in coords],p,h,2.,2,.94)
    if k==0:
        for s in (-1,1):
            wing([(12,17),(40,9),(20,3)],s,6)
            wing([(13,-14),(21,-3),(43,-3),(30,-10)],s)
        panel('Birefringent crystal',gem(0,85,29,50),7,3.,2.,4,.94,(1.58,2,3,7,6))
    elif k==1:
        for s in (-1,1):
            wing([(13,19),(37,12),(44,-17),(27,-14)],s,4,3.61)
            wing([(4,14),(13,7),(20,-17),(9,-16)],s,3,3.98)
        r(4.42,0,-2,8,35,7)
        panel('Punched slot',rect(0,85,2.2,18),6,4.55)
    elif k==2:
        for s in (-1,1):
            wing([(21,4),(19,17),(43,17),(40,5)],s,3)
            wing([(15,-3),(44,-4),(26,-17),(21,-16)],s,4)
        panel('Mooring cap',disc(0,85,17,8),2,2.7,2.,6,.89,(1.14,2,3,7,3))
    elif k==3:
        for j in range(-2,3):
            x=j*17;h=105-abs(j)*4
            panel('Scallop ray',[(x-7,h-3),(x,h+2),(x+7,h-3),(x*.24+2,70),(x*.24-2,70)],3,3.,2.,2,.90)
        panel('Pearl',gem(0,77,18,18),7,3.2,3.,4,.94,(1.35,3,7,7,6))
    elif k==4:
        for s in (-1,1):
            wing([(13,0),(29,17),(44,16),(27,-1)],s,6)
            wing([(14,-4),(26,-4),(39,-17),(24,-17)],s)
        panel('Copper axle',disc(0,85,14,6),4,3.22,2.,'cut',.82)
        panel('Hexagonal well',disc(0,85,7,6),3,3.36)
    else:
        for s in (-1,1):
            wing([(8,16),(19,18),(44,0),(34,0)],s)
            wing([(8,-16),(19,-18),(44,-3),(34,-3)],s,4)
        panel('Shuttle',gem(0,85,41,31),3,2.9,2.,6,.95,(1.3,2,3,7,4))
def relief(k):
    panel('Cast rail',bevel(0,72,522,29,8),0,3.28,-.4,5,.973)
    panel('Bright rim',bevel(0,72,460,24,8),4,4.1,3.12,'cut',.975)
    panel('Channel',bevel(0,72,403,19,6),1,4.27)
    for s in (-1,1):
        panel('Winglet',[(s*209,72),(s*219,60),(s*254,66),(s*254,78),(s*219,84)],2,5.25,3.15,6,.93)
        panel('Dog',gem(s*231,72,16,15),3,5.48)
        panel('Split rail',[(s*65,68),(s*181,68),(s*196,76),(s*82,76)],3,4.58)
        for j in range(3):
            x=s*(99+j*10)
            panel('Fine stripe',[(x,68.6),(x+s*3,68.6),(x+s*10,75.4),(x+s*7,75.4)],6,4.78)
    for j in range(-1,2):
        x=j*28
        if k in (0,2,5):form=gem(x,72,29,15-3*abs(j))
        elif k==1:form=[(x-14,65),(x,65),(x+13,79),(x-1,79)]
        elif k==3:form=[(x-12+j*6,79),(x+12+j*6,79),(x+6-j*4,65),(x-6-j*4,65)]
        else:form=rect(x,72,20,13-5*abs(j))
        panel('Index',form,7 if j==0 else 4,5.46,4.15,5,.88)
def boot(k):
    mid=44 if k<3 else 24
    h=68 if k<3 else 40
    panel('Bolster',bevel(0,mid,284,h,10),0,1.64,-.7,2,.97)
    def cut(w,height,b):
        a=w*.5
        z=height*.5
        if k in (1,4):
            return [(-a+b,mid-z),(a-b,mid-z),(a,mid-z+b),(a,mid+z),(-a,mid+z),(-a,mid-z+b)]
        if k in (0,3):
            return [(-a,mid-z),(a,mid-z),(a,mid+z-b),(a-b,mid+z),(-a+b,mid+z),(-a,mid+z-b)]
        return [(-a+b*1.8,mid-z),(a-b*1.8,mid-z),(a,mid),(a-b*1.8,mid+z),(-a+b*1.8,mid+z),(-a,mid)]
    panel('Rolled lip',cut(241,h*.76,9),4,2.36,1.44,'cut',.96)
    panel('Base enamel',cut(222,h*.62,8),1,2.52)
    for s in (-1,1):
        panel('Swept stop',[(s*128,mid-h*.31),(s*136,mid-h*.3),(s*135,mid+h*.3),(s*122,mid+h*.3)],3,3.85,1.5,6,.92)
        panel('Ground strap',[(s*36,mid-h*.12),(s*93,mid-h*.12),(s*107,mid+h*.12),(s*50,mid+h*.12)],3,2.65)
    panel('Stamp',gem(0,mid,57,h*.49),6,3.6,2.22,5,.96)
    panel('Boss',gem(0,mid,25,h*.32),7,3.73)
def assemble():
    global col,pivot,paints,side,extent
    bpy.ops.wm.read_factory_settings(use_empty=True)
    root=bpy.context.scene
    root.unit_settings.system='METRIC';root.unit_settings.scale_length=.01
    for k,key in enumerate(sets):
        paints=[paint(color(c),key+' '+str(i))for i,c in enumerate(palettes[k].split())]
        for item in ('shield','boot'):
            stem='cartouche_'+key+'_'+item
            col=bpy.data.collections.new(stem);root.collection.children.link(col)
            pivot=bpy.data.objects.new(stem,None);pivot.location=(k*1090,(0 if item=='shield' else 535),0);pivot.empty_display_size=20;col.objects.link(pivot)
            for side in range(4):
                if item=='shield':
                    extent=400 if side%2==0 else 80
                    (apse if not side%2 else relief)(k)
                else:
                    extent=159 if k<3 else 191
                    boot(k)
    bpy.context.view_layer.update()
def export(verify=False):
    if not verify:out.mkdir(exist_ok=True,parents=True)
    for k,key in enumerate(sets):
        for item in ('shield','boot'):
            stem='cartouche_'+key+'_'+item
            col=bpy.data.collections[stem];inv=col.objects[stem].matrix_world.inverted()
            rows=[]
            for ob in col.objects:
                if ob.type!='MESH':continue
                xform=inv@ob.matrix_world;mesh=ob.data;mesh.calc_loop_triangles()
                for tri in mesh.loop_triangles:
                    c=tuple(mesh.materials[tri.material_index]['rgb'])
                    pts=[xform@mesh.vertices[i].co for i in reversed(tri.vertices)]
                    coords=' '.join(f'{q:.3f}'.rstrip('0').rstrip('.') for point in pts for q in point)
                    rows.append('%d %d %d '%c+coords)
            print(stem,len(rows))
            target=out/(stem+'.tri')
            data=('\n'.join(rows)+'\n').encode('ascii')
            if verify:
                if not data or target.read_bytes()!=data:raise ValueError(f'Cast metal differs from {target.name}')
            else:
                target.write_bytes(data)
if __name__=='__main__':
    verify='--verify' in sys.argv
    if verify:
        bpy.ops.wm.open_mainfile(filepath=str(home/'Cartouche.blend'),load_ui=False,use_scripts=False)
    elif '--export' not in sys.argv:assemble()
    export(verify)
    if verify:print('PASS 12 Cartouche assemblies match the Blender source')
    elif '--export' not in sys.argv:
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(home/'Cartouche.blend'),compress=True)

