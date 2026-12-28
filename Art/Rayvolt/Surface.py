"""Hard-surface primitives, continuous lofts and fired brass finishes for Rayvolt."""
import bpy,bmesh
import numpy as np
from mathutils import Vector
from math import cos,sin,pi,tau,radians
SWATCHES={
    'void':('060A19',.16,.255),'ink':('0C1528',.51,.348),
    'graphite':('293449',.57,.414),'lead':('353956',.44,.42),
    'deep':('091F35',.32,.325),'midnight':('132955',.39,.273),
    'petrol':('0B4E63',.39,.29),'cerulean':('17688C',.36,.31),
    'azurite':('1969AB',.3,.29),'pool':('1B9DAB',.36,.26),
    'cyan':('3CD9DA',.35,.238),'foam':('80E6E7',.34,.21),
    'violet':('514893',.33,.289),'dusk':('2F2F68',.42,.31),
    'lilac':('B0ADFA',.3,.3),'purple':('7455CE',.26,.282),
    'porcelain':('DDEDE7',.14,.264),'shell':('FCF2D9',.11,.28),
    'ceramic':('A4C7D4',.2,.3),'ivory':('FAFBEF',.11,.24),
    'seal':('812C46',.35,.36),'sienna':('A95734',.72,.32),
    'copper':('CC7946',.69,.311),'wire':('F4AB63',.71,.27),
    'reed':('D39B50',.77,.29),'sun':('EFCC86',.67,.277),
    'steel':('637C8D',.66,.36),'titanium':('BACFDA',.8,.27),
    'ruby':('DB5463',.32,.273),'glass':('090C24',.23,.112),
    'iris':('503571',.36,.23),
    'lamp':('5BE4FF',.06,.244,'FF355C'),
    'second':('50BDF0',.05,.244,'FE355C'),
    'ice':('9DEFFF',.05,.241,'FFF0FF')
}
def linear(h):
    def channel(i):
        x=i/255.
        return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
    return tuple(map(channel,bytes.fromhex(h)))+(1.,)

def finish(label,metal):
    name='Drawn copper · directional' if metal else 'Vitreous ceramic · stipple'
    if name in bpy.data.node_groups:return bpy.data.node_groups[name]
    g=bpy.data.node_groups.new(name,'ShaderNodeTree')
    g.interface.new_socket(name='Normal',in_out='OUTPUT',socket_type='NodeSocketVector')
    g.interface.new_socket(name='Grain',in_out='OUTPUT',socket_type='NodeSocketFloat')
    n=g.nodes;l=g.links
    tex=n.new('ShaderNodeTexCoord');tex.location=(-940,30)
    stretch=n.new('ShaderNodeVectorMath');stretch.operation='MULTIPLY';stretch.location=(-750,30)
    stretch.inputs[1].default_value=(.41,5.7,5.3) if metal else (.93,1.18,1.11)
    l.new(tex.outputs['Object'],stretch.inputs[0])
    grain=n.new('ShaderNodeTexNoise');grain.location=(-490,57)
    grain.inputs['Scale'].default_value=2.36 if metal else 1.67
    grain.inputs['Detail'].default_value=2.76
    grain.inputs['Roughness'].default_value=.69 if metal else .63
    l.new(stretch.outputs[0],grain.inputs[0])
    bump=n.new('ShaderNodeBump');bump.location=(-189,38)
    bump.inputs['Strength'].default_value=.117 if metal else .088
    bump.inputs['Distance'].default_value=.071 if metal else .043
    l.new(grain.outputs['Fac'],bump.inputs['Height'])
    target=n.new('NodeGroupOutput');target.location=(45,53)
    l.new(bump.outputs['Normal'],target.inputs['Normal'])
    l.new(grain.outputs['Fac'],target.inputs['Grain'])
    return g

def material(key):
    name='Rayvolt / '+key.title()
    if name in bpy.data.materials:return bpy.data.materials[name]
    m=bpy.data.materials.new(name)
    q=SWATCHES[key];h,metal,rough=q[:3]
    m.diffuse_color=linear(h)
    m['swatch']=key
    m['tri_hex']=q[3] if len(q)>3 else h
    n=m.node_tree.nodes;l=m.node_tree.links
    p=n.get('Principled BSDF')
    p.inputs['Base Color'].default_value=linear(h)
    p.inputs['Metallic'].default_value=metal
    p.inputs['Roughness'].default_value=rough
    p.inputs['Coat Weight'].default_value=.86 if key=='glass' else .32 if metal<.6 else .18
    p.inputs['Coat Roughness'].default_value=.067 if key=='glass' else .19
    if key=='lamp':
        source=n.new('ShaderNodeObjectInfo');source.location=(-602,75)
        rgb=n.new('ShaderNodeVectorMath');rgb.location=(-320,26);rgb.operation='SCALE'
        rgb.inputs['Scale'].default_value=4.
        l.new(source.outputs['Color'],rgb.inputs[0])
        read=n.new('ShaderNodeVectorMath');read.location=(-188,-129);read.operation='SCALE'
        read.inputs['Scale'].default_value=.21
        l.new(rgb.outputs[0],read.inputs[0])
        l.new(read.outputs[0],p.inputs['Base Color'])
        l.new(rgb.outputs[0],p.inputs['Emission Color'])
        p.inputs['Emission Strength'].default_value=1.
    elif key in ('second','ice'):
        p.inputs['Emission Color'].default_value=linear(h)
        p.inputs['Emission Strength'].default_value=1.01 if key=='second' else .85
    elif key!='glass':
        group=n.new('ShaderNodeGroup');group.node_tree=finish(key,metal>.63);group.location=(-615,60)
        tint=n.new('ShaderNodeMapRange');tint.location=(-331,80)
        tint.inputs[3].default_value=rough*(.64 if metal>.63 else .76)
        tint.inputs[4].default_value=rough*1.37
        l.new(group.outputs['Grain'],tint.inputs[0])
        l.new(tint.outputs[0],p.inputs['Roughness'])
        l.new(group.outputs['Normal'],p.inputs['Normal'])
    return m

V=Vector
class Plate:
    def __init__(self,name,low=False):
        self.low=low;self.name=name;self.points=[];self.faces=[];self.indices=[];self.names=[]
        self.sealed=set();self.solids=[]
    def append(self,color,verts,faces):
        i=len(self.points)
        self.points.extend(map(tuple,verts))
        if color not in self.names:self.names.append(color)
        index=self.names.index(color)
        for f in faces:
            self.faces.append(tuple(i+j for j in f))
            self.indices.append(index)
    def loft(self,color,rings,loop=False,skin=False,back=None):
        m,n=len(rings),len(rings[0])
        if not loop and not skin and back is None:
            self.solids.append((len(self.points),len(self.points)+m*n))
        assert m>=2 and n>=3 and all(len(r)==n for r in rings)
        faces=[]
        # Do the winding pass on a closed shell. Only after that pass omit
        # the inner faces of tiles seated directly into a solid carrier.
        if not loop:
            if skin and self.low:self.sealed.update((len(self.faces),len(self.faces)+1))
            faces=[tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
        for j in range(m if loop else m-1):
            a=j*n;b=((j+1)%m)*n
            for i in range(n):
                k=(i+1)%n
                if (skin and (i>=n//2 and i<n-1 or self.low and i in (n//2-1,n-1))) or back==j:
                    self.sealed.add(len(self.faces)+len(faces))
                faces.append((a+i,a+k,b+k,b+i))
        self.append(color,[p for r in rings for p in r],faces)
    def x(self,c,rows,n=12,phase=0):
        # (x,z,side radius,vertical radius[,y])
        self.loft(c,[[(r[0],(r[4] if len(r)>4 else 0)+r[2]*sin(tau*i/n+phase),
                    r[1]+r[3]*cos(tau*i/n+phase)) for i in range(n)] for r in rows])
    def striping(self,first,colors):
        # Assign the same paint stations to the rings of a continuous
        # distant shell. No detached decals are needed on this level.
        for key in colors:
            if key not in self.names:self.names.append(key)
        for i in range(first+2,len(self.indices)):
            self.indices[i]=self.names.index(colors[(i-first-2)%len(colors)])
    def z(self,c,rows,n=12,phase=0):
        # (z,x radius[,y radius,x,y])
        self.loft(c,[[((r[3] if len(r)>3 else 0)+r[1]*cos(tau*i/n+phase),
                    (r[4] if len(r)>4 else 0)+(r[2] if len(r)>2 else r[1])*sin(tau*i/n+phase),
                    r[0]) for i in range(n)] for r in rows])
    def lathe(self,c,sections,n=36,phase=0):
        self.loft(c,[[(r*cos(tau*i/n+phase),r*sin(tau*i/n+phase),z)
                for i in range(n)] for z,r in sections],loop=True)
    def ball(self,c,at,r,n=10,m=5):
        p=V(at)
        if isinstance(r,(int,float)):r=(r,r,r)
        rows=[]
        for j in range(m):
            a=pi*((j+.22)/(m-.56)-.5)
            rows.append([p+V((r[0]*cos(a)*cos(tau*i/n),r[1]*cos(a)*sin(tau*i/n),r[2]*sin(a))) for i in range(n)])
        self.loft(c,rows)
    def path(self,c,path,r,n=7,loop=False):
        points=list(map(V,path));m=len(points)
        dirs=[(points[(i+1)%m if loop else min(i+1,m-1)]-points[(i-1)%m if loop else max(0,i-1)]).normalized() for i in range(m)]
        basis=min([V((1,0,0)),V((0,1,0)),V((0,0,1))],key=lambda e:max(abs(e.dot(q)) for q in dirs))
        rings=[]
        for i,(p,t) in enumerate(zip(points,dirs)):
            a=t.cross(basis).normalized()
            b=t.cross(a)
            radius=r[i] if isinstance(r,(list,tuple)) else r
            rings.append([p+radius*(a*cos(tau*j/n)+b*sin(tau*j/n)) for j in range(n)])
        self.loft(c,rings,loop)
    def hoop(self,c,p,normal,r,w,n=20,h=6):
        normal=V(normal).normalized()
        a=normal.orthogonal().normalized();b=normal.cross(a)
        self.path(c,[V(p)+r*(a*cos(tau*i/n)+b*sin(tau*i/n)) for i in range(n)],w,h,True)
    def wafer(self,c,poly,v,edge=.15):
        poly=list(map(V,poly))
        center=sum(poly,V())/len(poly)
        v=V(v)
        rings=[poly,[a+v*.68 for a in poly],[a.lerp(center,edge)+v for a in poly]]
        self.loft(c,rings)
    def cap(self,c,rows,start,end,thick=.37,n=7):
        # Curved plate with facets running along its side rails.
        rings=[]
        for x,z,ry,rz,*extra in rows:
            y=extra[0] if extra else 0
            rings.append([(x,y+(ry+d)*sin(t),z+(rz+d)*cos(t))
                          for q,d in [(range(n+1),0),(range(n,-1,-1),-thick)]
                          for t in [start+(end-start)*i/n for i in q]])
        self.loft(c,rings,skin=True)
    def mirror(self,side):
        if side<0:self.points=[(x,-y,z) for x,y,z in self.points]
        return self
    def sides(self,high,coarse):return max(3,round(coarse*.72)) if self.low else max(4,round(high*.79))
    def oval(self,key,point,size,n=14,m=7):
        self.ball(key,point,size,max(5,n//3) if self.low else max(6,round(n*.74)),
            max(3,m//3) if self.low else max(4,round(m*.72)))
    def curve(self,key,seq,w,n=7):
        self.path(key,seq,w,max(3,n//3) if self.low else max(4,round(n*.69)))
    def petal(self,key,points,axis=(0,1,0)):
        # Each section gives a centre, half-span and camber. Successive
        # stations share the same leading edge even on an inclined wing.
        rim=[];u=V(axis).normalized()
        for j,(p,w,h) in enumerate(points):
            a=V(points[max(0,j-1)][0]);b=V(points[min(j+1,len(points)-1)][0])
            tangent=(b-a).normalized()
            v=tangent.cross(u).normalized()
            n=v.cross(tangent).normalized()
            rim.append([V(p)+n*w*s+v*h*t for s,t in ([(-1,0),(-.52,.78),(.27,1.),(1,.07),(.44,-.76),(-.75,-.66)] if not self.low else [(-1,0),(0,1),(1,0),(0,-1)])])
        self.loft(key,rim)
    def tip(self,key,A,B,C,W,h,axis=(0,1,0)):
        self.petal(key,[(A,.53*W,.84*h),(B,W,h),(C,.105*W,.24*h)],axis)
    def buried(self,bm):
        # Remove an interior triangle only if every corner is strictly
        # inside the kernel of one closed, rigid shell. The kernel is the
        # intersection of the inward half-spaces and is always convex.
        # Never use other animated parts or open overlays as occluders.
        bm.verts.index_update()
        v=np.array([v.co[:] for v in bm.verts],dtype=np.float64)
        f=np.array([[p.index for p in t.verts] for t in bm.faces])
        T=v[f]
        n=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0])
        n/=np.maximum(1.e-12,np.linalg.norm(n,axis=1))[:,None]
        d=np.einsum('ij,ij->i',n,T[:,0])-.074
        removed=np.zeros(len(f),bool)
        for a,b in self.solids:
            q=v[a:b]
            box=((v>=q.min(0))&(v<=q.max(0))).all(1)
            box[a:b]=False
            if box.sum()<3:continue
            source=(f[:,0]>=a)&(f[:,0]<b)
            if not source.any():continue
            candidates=np.flatnonzero(box)
            inside=np.zeros(len(v),bool)
            inside[candidates]=np.all(np.einsum('ij,kj->ik',v[candidates],n[source])<d[source],axis=1)
            if inside.sum()>=3:removed|=np.all(inside[f],axis=1)
        if removed.any():
            faces=[t for t,drop in zip(bm.faces,removed) if drop]
            bmesh.ops.delete(bm,geom=faces,context='FACES')
    def create(self,group):
        mesh=bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.points,[],self.faces)
        for key in self.names:mesh.materials.append(material(key))
        mesh.polygons.foreach_set('material_index',self.indices)
        mesh.update()
        bm=bmesh.new();bm.from_mesh(mesh)
        assert all(e.is_manifold for e in bm.edges),self.name
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        if self.sealed:
            bm.faces.ensure_lookup_table()
            bmesh.ops.delete(bm,geom=[bm.faces[j] for j in sorted(self.sealed)],context='FACES_ONLY')
        bmesh.ops.triangulate(bm,faces=list(bm.faces),quad_method='BEAUTY',ngon_method='BEAUTY')
        self.buried(bm)
        bm.to_mesh(mesh);bm.free();mesh.update()
        mesh.shade_smooth();mesh.set_sharp_from_angle(angle=.652)
        obj=bpy.data.objects.new(self.name,mesh);group.objects.link(obj)
        return obj

    def radial(self,key,section,n,phase=0,back=None):
        # Swept hollow rims on the X optical axis. Each pair is axial
        # distance and radius. The whole cross-section closes on itself.
        self.loft(key,[[(x,r*sin(phase+tau*i/n),r*cos(phase+tau*i/n)) for i in range(n)]
                    for x,r in section],True,back=back)
    def rim(self,key,x,outer,inner,length,n=32,bevel=.63):
        d=min(bevel,(outer-inner)*.37,length*.37)
        section=[(x,outer-d),(x-d,outer),(x-length,outer),(x-length,inner),(x-d,inner),(x,inner+d)]
        if self.low:section=[(x,outer),(x-length,outer),(x-length,inner),(x,inner)]
        self.radial(key,section,max(7,round(n*.36)) if self.low else max(9,round(n*.72)),back=1 if self.low else 2)
    def arc(self,key,section,begin,end,n):
        # A solid tile cut from a body of revolution.
        count=max(1,round(n*.35)) if self.low else max(1,round(n*.74))
        self.loft(key,[[(x,r*sin(a),r*cos(a)) for x,r in section]
                       for a in (begin+(end-begin)*i/count for i in range(count+1))])
    def bolt(self,key,x,r,phase,size=1.25,back=1.1):
        y=r*sin(phase);z=r*cos(phase)
        self.curve(key,[(x-back,y,z),(x,y,z)],(size*1.11,size),6)
    def circle(self,key,x,r,start,end,w,n=18):
        q=self.sides(n,max(3,n//2))
        self.curve(key,[(x,r*sin(t),r*cos(t)) for t in (start+(end-start)*j/q for j in range(q+1))],w,6)
    def tube(self,key,A,B,rA,rB=None,n=10):
        self.curve(key,[A,B],(rA,rA if rB is None else rB),n)
    def half(self,key,values,interval,thick=1.1,n=8):
        count=max(1,round(n*.245)) if self.low else max(1,round(n*.61))
        self.cap(key,values,radians(interval[0]),radians(interval[1]),thick,count)
    def site(self,key,poly,offset):
        if self.low:
            self.loft(key,[poly,[V(v)+V(offset) for v in poly]])
        else:self.wafer(key,poly,offset)
