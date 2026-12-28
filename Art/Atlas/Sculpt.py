"""Solid construction in metres, shared materials, power channels and atmospheric strips."""
from math import pi,tau,cos,sin,radians,sqrt,exp
from mathutils import Vector as V, Matrix
from mathutils.bvhtree import BVHTree
import bpy,bmesh
import numpy as np
import hashlib
from pathlib import Path
def srgb(h):
    def f(v):
        v/=255.
        return (v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4)
    return tuple(f(int(k)) for k in bytes.fromhex(h))
def tone(v):
    return max(0,min(254,round(v)))
def swatch(h,m):
    return bytes(tone(q*m) for q in bytes.fromhex(h)).hex().upper()

def material(h,finish='paint',mark=''):
    name=f'{finish.title()} · {h}'+(' · '+mark if mark else '')
    if name in bpy.data.materials:return bpy.data.materials[name]
    m=bpy.data.materials.new(name)
    rgb=srgb(h)+(1.,)
    m.diffuse_color=rgb;m['tri_hex']=mark or h
    n=m.node_tree.nodes;l=m.node_tree.links;p=n.get('Principled BSDF')
    p.inputs['Base Color'].default_value=rgb
    if mark:
        p.inputs['Emission Color'].default_value=rgb
        p.inputs['Emission Strength'].default_value=1.72 if mark=='FFF0FF' else 1.8
        if mark=='FF355C':
            o=n.new('ShaderNodeObjectInfo');o.location=(-620,30)
            gain=n.new('ShaderNodeVectorMath');gain.operation='SCALE';gain.location=(-287,15)
            gain.inputs['Scale'].default_value=3.
            l.new(o.outputs['Color'],gain.inputs[0]);l.new(gain.outputs[0],p.inputs['Emission Color'])
            p.inputs['Emission Strength'].default_value=1.
        return m
    stone=finish in ('basalt','ice','snow')
    metallic,rough,scale,relief={
        'paint':(.27,.347,1.7,.13),'metal':(.69,.37,2.6,.064),'slate':(.23,.451,2.3,.11),
        'glass':(.18,.157,1.11,.032),'basalt':(.017,.74,.53,.57),
        'snow':(.018,.55,.64,.19),'ice':(.124,.286,.73,.21)
    }[finish]
    p.inputs['Metallic'].default_value=metallic
    p.inputs['Roughness'].default_value=rough
    p.inputs['Coat Weight'].default_value=.63 if finish in ('glass','ice') else .19 if not stone else .02
    p.inputs['Coat Roughness'].default_value=.145
    uv=n.new('ShaderNodeTexCoord');uv.location=(-1170,102)
    anis=n.new('ShaderNodeVectorMath');anis.operation='MULTIPLY';anis.location=(-946,113)
    anis.inputs[1].default_value=(.79,.86,2.27) if stone else (.62,1.,1.38)
    tex=n.new('ShaderNodeTexNoise');tex.location=(-707,93)
    tex.inputs['Scale'].default_value=scale
    tex.inputs['Roughness'].default_value=.703
    tex.inputs['Detail'].default_value=3.62 if stone else 2.83
    tex.inputs['Distortion'].default_value=.36 if stone else .09
    l.new(uv.outputs['Object'],anis.inputs[0]);l.new(anis.outputs[0],tex.inputs['Vector'])
    bump=n.new('ShaderNodeBump');bump.location=(-341,-220)
    bump.inputs['Strength'].default_value=.32 if stone else .105
    bump.inputs['Distance'].default_value=relief
    l.new(tex.outputs['Fac'],bump.inputs['Height'])
    l.new(bump.outputs['Normal'],p.inputs['Normal'])
    rng=n.new('ShaderNodeMapRange');rng.location=(-313,154)
    rng.inputs[3].default_value=rough*.72;rng.inputs[4].default_value=min(.98,rough*1.34)
    l.new(tex.outputs['Fac'],rng.inputs[0]);l.new(rng.outputs[0],p.inputs['Roughness'])
    if stone:
        mix=n.new('ShaderNodeMixRGB');mix.location=(-311,450)
        mix.inputs[1].default_value=tuple(.57*x for x in rgb)
        mix.inputs[2].default_value=tuple(1.31*x for x in rgb)
        l.new(tex.outputs['Fac'],mix.inputs[0]);l.new(mix.outputs['Color'],p.inputs['Base Color'])
    return m

def norm(a):
    x=V(a)
    assert x.length>1.e-6
    return x.normalized()
def ring(p,normal,r,n=8,phase=0):
    t=norm(normal);a=t.orthogonal().normalized();b=t.cross(a)
    return [V(p)+r*(cos(w)*a+sin(w)*b) for w in [phase+tau*j/n for j in range(n)]]
def cable(a,b,sag,steps):
    return [V(a).lerp(V(b),i/steps)-V((0,0,sag*4.*i*(steps-i)/(steps*steps))) for i in range(steps+1)]
def mix(a,b,t):return V(a).lerp(V(b),t)
def turn(p,angle):
    return Matrix.Rotation(radians(angle),3,'Z')@V(p)
def cutrect(w,h,cut=.27):
    return [(s*w,t*h) for s,t in [(-1+cut,-1),(1-cut,-1),(1,-1+cut),(1,1-cut),
                                 (1-cut,1),(-1+cut,1),(-1,1-cut),(-1,-1+cut)]]

class Hull:
    def __init__(self,name,palette):
        self.name='atlas_'+name
        self.palette=palette
        self.points=[];self.faces=[];self.surface=[];self.paint=[]
    def add(self,label,points,faces):
        a=len(self.points);self.points.extend([tuple(p) for p in points])
        for k,f in enumerate(faces):
            c=label[k] if isinstance(label,list) else label
            if c not in self.paint:self.paint.append(c)
            self.surface.append(self.paint.index(c))
            self.faces.append(tuple(a+j for j in f))
    def loft(self,c,rings,loop=False):
        m=len(rings);n=len(rings[0])
        assert n>=3 and m>=2 and all(len(r)==n for r in rings)
        faces=[];sw=[]
        paint=lambda i,j:c(i,j) if callable(c) else c
        if not loop:
            faces.extend([tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))])
            sw.extend([paint(-1,0),paint(m-1,0)])
        for i in range(m if loop else m-1):
            a=i*n;b=((i+1)%m)*n
            for k in range(n):
                l=(k+1)%n
                faces.append((a+k,a+l,b+l,b+k));sw.append(paint(i,k))
        self.add(sw,[p for row in rings for p in row],faces)
    def hull(self,c,rows,cut=.28):
        # x,y,z and lateral and vertical half-widths
        self.loft(c,[[(x,y+u,z+v) for u,v in cutrect(w,h,cut)] for x,y,z,w,h in rows])
    def box(self,c,p,dim,spin=None,taper=1):
        x,y,z=V(dim)*.5
        rot=spin if spin is not None else Matrix.Identity(3)
        self.loft(c,[[V(p)+rot@V((u*x*t,v*y*t,w*z)) for u,v in ((-1,-1),(1,-1),(1,1),(-1,1))]
                     for w,t in [(-1,1),(1,taper)]])
    def polygon(self,c,poly,span,bevel=0):
        poly=list(map(V,poly));span=V(span)
        mid=sum(poly,V())/len(poly)
        if bevel:
            rings=[poly,[p+span*.72 for p in poly],[p.lerp(mid,bevel)+span for p in poly]]
        else:rings=[poly,[p+span for p in poly]]
        self.loft(c,rings)
    def beam(self,c,a,b,w,h=None):
        length=(V(b)-V(a)).length
        self.box(c,mix(a,b,.5),(w,w if h is None else h,length),norm(V(b)-V(a)).to_track_quat('Z','Y').to_matrix())
    def pipe(self,c,path,r,n=6):
        pts=list(map(V,path))
        tangent=[norm(pts[min(i+1,len(pts)-1)]-pts[max(0,i-1)]) for i in range(len(pts))]
        ref=min([V((1,0,0)),V((0,1,0)),V((0,0,1))],key=lambda e:max(abs(e.dot(t)) for t in tangent))
        sections=[]
        for i,(p,d) in enumerate(zip(pts,tangent)):
            h=r[i] if isinstance(r,(tuple,list)) else r
            a=norm(d.cross(ref));b=d.cross(a)
            sections.append([p+h*(a*cos(tau*j/n)+b*sin(tau*j/n)) for j in range(n)])
        self.loft(c,sections)
    def disk(self,c,p,axis,profile,n=10):
        # axial displacement, radius
        self.loft(c,[ring(V(p)+norm(axis)*a,axis,r,n) for a,r in profile])
    def seal(self,c,p,axis,r,depth,n=10):
        self.disk(c,p,axis,[(-.5*depth,r),(.5*depth,r)],n)
    def mesh(self,dest,lights):
        m=bpy.data.meshes.new(self.name)
        m.from_pydata(self.points,[],self.faces)
        for c in self.paint:
            if c=='lamp':h,style,mask=lights[0],'lamp','FFF0FF'
            elif c=='pulse':h,style,mask=lights[1],'pulse','FF355C'
            else:
                q=self.palette.get(c,(c,'paint'))
                h,style,mask=q[0],q[1],''
            m.materials.append(material(h,style,mask))
        m.polygons.foreach_set('material_index',self.surface)
        m.update()
        bm=bmesh.new();bm.from_mesh(m)
        assert all(e.is_manifold for e in bm.edges),self.name
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bmesh.ops.triangulate(bm,faces=list(bm.faces),quad_method='BEAUTY',ngon_method='BEAUTY')
        bm.to_mesh(m);bm.free();m.update()
        obj=bpy.data.objects.new(self.name,m);dest.objects.link(obj)
        return obj

def clean(x):return '0' if abs(x)<.0005 else f'{x:.3f}'.rstrip('0').rstrip('.')
def export(obj,folder):
    # Authored coordinates are metres. The RailArt loader uses a 25 cm scale.
    m=obj.data
    xyz=[v.co[:] for v in m.vertices]
    tri=[tuple(t.vertices) for t in m.polygons]
    tree=BVHTree.FromPolygons(xyz,tri,all_triangles=True)
    coords=np.round(np.array(xyz)*4.,3)
    assert abs(coords).max()<1024,(obj.name,abs(coords).max())
    lines=[]
    masks=set();count=0
    encoded=[tuple(clean(k) for k in q) for q in coords]
    for j,t in enumerate(m.polygons):
        h=m.materials[t.material_index]['tri_hex']
        if h.startswith('FF'):
            assert h in ('FF355C','FFF0FF')
            masks.add(h)
        else:
            # Soft contact darkening stays object-local. The district key
            # light, moving clouds and sky reflections are applied in engine.
            n=t.normal
            p=t.center+n*.038
            a=n.orthogonal().normalized();b=n.cross(a)
            occ=0.
            for i in range(8):
                phi=i*2.3999632297
                d=sqrt((i+.45)/8.)
                direction=n*sqrt(1.-d*d)+a*(cos(phi)*d)+b*(sin(phi)*d)
                _,__,k,dist=tree.ray_cast(p,direction,9.)
                if k is not None and k!=j:occ+=(1.-dist/9.)*.125
            h=swatch(h,1.-.35*occ)
        r,g,b=bytes.fromhex(h)
        i,k,l=tri[j]
        lines.append(f'{r} {g} {b} '+' '.join(encoded[i]+encoded[l]+encoded[k])+'\n')
    q=coords[np.array(tri)]
    d=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
    area=np.linalg.norm(d,axis=1)
    assert np.min(area)**2>1.e-9,(obj.name,q[np.argmin(area)])
    data=''.join(lines).encode('ascii')
    assert len(lines)<=9300 and len(data)<=1048576,(obj.name,len(lines),len(data))
    (folder/(obj.name+'.tri')).write_bytes(data)
    return dict(name=obj.name,faces=len(lines),bytes=len(data),sha256=hashlib.sha256(data).hexdigest(),
                lamps='FFF0FF' in masks,pulse='FF355C' in masks)

class Ribbon:
    def __init__(self,kind,phase,color,density,rows,cols=4,transpose=False):
        self.kind=kind;self.phase=phase;self.color=color;self.density=density
        self.rows=[tuple(V(q) for q in row) for row in rows];self.cols=cols
        self.transpose=transpose
        assert len(rows)>1 and cols>=1 and 0<=density<=1
    def grid(self):
        points=[];faces=[];uv=[]
        for k,(mid,side,bend) in enumerate(self.rows):
            for j in range(self.cols+1):
                d=j*2./self.cols-1.
                points.append(mid+side*d+bend*(1.-d*d))
                u=j/self.cols;v=k/(len(self.rows)-1)
                uv.append((v,u) if self.transpose else (u,v))
                if k and j:
                    q=len(points)-1
                    faces.extend(((q-2-self.cols,q-1-self.cols,q),(q-2-self.cols,q,q-1)))
        return points,faces,uv
def vector(p):return '{'+','.join(clean(k) for k in p)+'}'
def header(groups,rows,path):
    data=['#pragma once','#include "CoreMinimal.h"','','// Generated by Art/Atlas/Build.py from the Blender assemblies.',
          'namespace AtlasArt','{','struct FAsset {const TCHAR* Name; int32 Faces; bool Pulse;};',
          'struct FRow { double Mid[3],Side[3],Bend[3]; };',
          'struct FSheet { int32 First,Count,Across,Kind; double Phase; uint8 R,G,B,Opacity; bool Cross; };']
    for c in (1,2,3):
        key=groups[c]['name']
        data.append('inline constexpr FAsset '+key+'[]={')
        for q in groups[c]['parts']:
            data.append('    {TEXT("'+q['name']+'"),'+str(q['faces'])+','+str(q['pulse']).lower()+'},')
        data.append('};')
    data.append('inline constexpr FRow Edges[]={')
    tables={};rank=0
    for c in (1,2,3):
        key=groups[c]['name'];tables[key]=[]
        for rec in rows[c]:
            for row in rec.rows:
                data.append('    {'+','.join(vector(p) for p in row)+'},')
            fields=[rank,len(rec.rows),rec.cols,rec.kind,clean(rec.phase),*bytes.fromhex(rec.color),
                    round(rec.density*255),str(rec.transpose).lower()]
            tables[key].append('    {'+','.join(map(str,fields))+'},')
            rank+=len(rec.rows)
    data.append('};')
    for key,entries in tables.items():
        data+=['inline constexpr FSheet '+key+'Air[]={']+entries+['};']
    data+=['inline bool Supported(const FString& Name)','{']
    for c in (1,2,3):
        data.append('    for(const auto& Item:'+groups[c]['name']+')if(Name.Equals(Item.Name,ESearchCase::CaseSensitive))return true;')
    data+=['    return false;','}','}']
    path.write_bytes(('\n'.join(data)+'\n').encode('utf8'))
