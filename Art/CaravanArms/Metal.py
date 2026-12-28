"""Caravan precision metalwork. Dimensions and exported local pivots are in cm."""
import bpy,bmesh
from mathutils import Vector
from math import pi,tau,sin,cos
SWATCHES={
    'rubber':('081522',0,.53),'graphite':('162E3B',.4,.37),'petrol':('15556A',.42,.31),
    'steel':('72949E',.81,.28),'silver':('AFD7DB',.73,.29),'ivory':('F3ECDB',.11,.29),
    'bronze':('AC5E28',.77,.27),'gold':('E9B55E',.79,.26),'copper':('EB8551',.78,.28),
    'midnight':('1B1B45',.4,.31),'iris':('534FC2',.41,.29),'lilac':('AA9AFF',.19,.25),
    'teal':('117F86',.49,.34),'mint':('95ECCD',.31,.31),'red':('D63528',.26,.26),
    'vermilion':('F4542D',.17,.29),'wine':('73212E',.44,.32),
    'beam':('FFBE4B',.18,.23,1.35),'tide':('73F2EC',.16,.18,1.35,'FFE8FF'),
    'flight':('70ECFF',.18,.18,1.35,'FFECFF'),'sky':('A688FF',.13,.18,1.35,'FF88FF'),
    'heat':('FF652C',.21,.26,1.35),'seed':('88FFD8',.17,.18,1.35,'FFFFD8')
}
def linear(h):
    def channel(i):
        x=i/255.
        return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
    return tuple(map(channel,bytes.fromhex(h)))+(1,)
def material(key):
    name='Arsenal • '+key.title()
    if name in bpy.data.materials:return bpy.data.materials[name]
    m=bpy.data.materials.new(name)
    q=SWATCHES[key];h,metal,rough=q[:3]
    m.diffuse_color=linear(h)
    m['swatch']=key
    m['tri_hex']=q[4] if len(q)>4 else h
    n=m.node_tree.nodes;l=m.node_tree.links
    p=n.get('Principled BSDF')
    p.inputs['Base Color'].default_value=linear(h)
    p.inputs['Metallic'].default_value=metal
    p.inputs['Roughness'].default_value=rough
    p.inputs['Coat Weight'].default_value=.18 if metal<.6 else .08
    p.inputs['Coat Roughness'].default_value=.17
    if len(q)>3:
        p.inputs['Emission Color'].default_value=linear(h)
        p.inputs['Emission Strength'].default_value=q[3]
        amount=n.new('ShaderNodeObjectInfo');amount.location=(-535,-50)
        gain=n.new('ShaderNodeMath');gain.operation='MULTIPLY';gain.location=(-230,-135)
        gain.inputs[1].default_value=q[3]*3.
        l.new(amount.outputs['Alpha'],gain.inputs[0]);l.new(gain.outputs[0],p.inputs['Emission Strength'])
    else:
        # Object coordinates keep micrograin fixed to animated plates.
        tex=n.new('ShaderNodeTexCoord');tex.location=(-810,80)
        freq=n.new('ShaderNodeVectorMath');freq.operation='MULTIPLY';freq.location=(-620,80)
        freq.inputs[1].default_value=(1.3,6,6) if metal>.65 else (2.3,2.3,2.3)
        noise=n.new('ShaderNodeTexNoise');noise.location=(-400,80)
        noise.inputs['Scale'].default_value=2.8
        noise.inputs['Detail'].default_value=2.1
        bump=n.new('ShaderNodeBump');bump.location=(-170,80)
        bump.inputs['Strength'].default_value=.13
        bump.inputs['Distance'].default_value=.018 if metal>.65 else .009
        l.new(tex.outputs['Object'],freq.inputs[0]);l.new(freq.outputs[0],noise.inputs['Vector'])
        l.new(noise.outputs['Fac'],bump.inputs['Height']);l.new(bump.outputs['Normal'],p.inputs['Normal'])
    return m

V=Vector
class Plate:
    def __init__(self,name):
        self.name=name;self.points=[];self.faces=[];self.indices=[];self.names=[]
    def append(self,color,verts,faces):
        i=len(self.points)
        self.points.extend(map(tuple,verts))
        if color not in self.names:self.names.append(color)
        index=self.names.index(color)
        for f in faces:
            self.faces.append(tuple(i+j for j in f))
            self.indices.append(index)
    def loft(self,color,rings,loop=False):
        m,n=len(rings),len(rings[0])
        assert m>=2 and n>=3 and all(len(r)==n for r in rings)
        faces=[]
        if not loop:faces=[tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
        for j in range(m if loop else m-1):
            a=j*n;b=((j+1)%m)*n
            for i in range(n):
                k=(i+1)%n
                faces.append((a+i,a+k,b+k,b+i))
        self.append(color,[p for r in rings for p in r],faces)
    def x(self,c,rows,n=12,phase=0):
        # (x,z,side radius,vertical radius[,y])
        self.loft(c,[[(r[0],(r[4] if len(r)>4 else 0)+r[2]*sin(tau*i/n+phase),
                    r[1]+r[3]*cos(tau*i/n+phase)) for i in range(n)] for r in rows])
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
        self.loft(c,rings)
    def hinge(self,at,side,r,metal='copper',light='flame'):
        x,y,z=at
        self.path('rubber',[(x,y,z),(x,y+side*.59*r,z)],[r*1.06,r],12)
        self.path(metal,[(x,y+side*.55*r,z),(x,y+side*.74*r,z)],[r,r*.91],12)
        self.path('rubber',[(x,y+side*.72*r,z),(x,y+side*.79*r,z)],r*.72,12)
        self.path(light,[(x,y+side*.76*r,z),(x,y+side*.83*r,z)],r*.45,8)
    def create(self,group):
        mesh=bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.points,[],self.faces)
        for key in self.names:mesh.materials.append(material(key))
        mesh.polygons.foreach_set('material_index',self.indices)
        mesh.update()
        bm=bmesh.new();bm.from_mesh(mesh)
        assert all(e.is_manifold for e in bm.edges),self.name
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bmesh.ops.triangulate(bm,faces=list(bm.faces),quad_method='BEAUTY',ngon_method='BEAUTY')
        bm.to_mesh(mesh);bm.free();mesh.update()
        obj=bpy.data.objects.new(self.name,mesh);group.objects.link(obj)
        return obj
