"""Turn the editable CallingMarks plates into closed enamel-and-nickel reliefs.

Step 1. python Art/CallingPins.py  (requires shapely >= 2.1)
Step 2. blender --background --factory-startup --python Art/CallingPinsStudio.py
Step 3. python Art/CallingPins.py --check
"""
import argparse, json, math
from pathlib import Path
import CallingMarks as Marks

ROOT=Path(__file__).resolve().parents[1]
QA=ROOT/'Saved/Release13/Insignia'
MODELS=ROOT/'Content/Models'
ROWS=QA/'Relief.json'

def plates(mark,palette,*,layers=None,scale=.066):
    import shapely as sh
    from shapely.geometry import Polygon
    from shapely.geometry.polygon import orient
    # Each plate is trimmed by everything in front of it. This removes hidden
    # metal, self-intersections at sculpted corners and coplanar overlap.
    union=Polygon()
    out=[]
    def polygons(shape):
        if shape.is_empty:return []
        if isinstance(shape,Polygon):return [shape]
        return [p for c in getattr(shape,'geoms',[]) for p in polygons(c)]
    def faces(shape):
        for f in sh.constrained_delaunay_triangles(shape).geoms:
            if f.area>.008:yield list(orient(f,1).exterior.coords)[:3]
    for material,points,edge in reversed(Marks.art(mark) if layers is None else layers):
        shape=Polygon(points).buffer(0).simplify(.39)
        visible=shape.difference(union)
        union=union.union(shape.buffer(edge,quad_segs=2) if edge else shape)
        if material<=Marks.INK:continue
        for face in polygons(visible):
            # Ignore imperceptibly small disconnected flecks at this scale.
            if face.area<6:continue
            face=orient(face.simplify(.46),1)
            center=face.buffer(-.91,join_style='mitre',mitre_limit=2.)
            top=.905+material*.009
            inset=top-.063
            foot=.716
            points=[]
            index={}
            triangles=[]
            def point(xy,z):
                x,y=xy
                p=(round(z,5),round((64-x)*scale,5),round((64-y)*scale,5))
                if p not in index:
                    index[p]=len(points)
                    points.append(p)
                return index[p]
            def tri(c,ids):
                if len(set(ids))==3:triangles.append([c,*ids])
            # Main deck cap and the narrow polished bevel.
            for corners in faces(face):
                tri(1,[point(v,foot) for v in corners][::-1])
            if center.is_empty:
                for corners in faces(face):tri(material,[point(v,top) for v in corners])
                inset=top
            else:
                for corners in faces(center):tri(material,[point(v,top) for v in corners])
                bevel=face.difference(center)
                for corners in faces(bevel):
                    tri(material,[point(v,inset if sh.distance(face.boundary,sh.Point(v))<.05 else top)
                                  for v in corners])
            # Side walls including the inside of any open apertures.
            for ring in [face.exterior,*face.interiors]:
                path=list(ring.coords)
                for p,q in zip(path,path[1:]):
                    a,b=point(p,foot),point(q,foot)
                    c,d=point(q,inset),point(p,inset)
                    tri(2,[a,b,c]);tri(2,[a,c,d])
            out.append([points,triangles])
    return out

def build():
    data=[]
    for index,(name,role) in enumerate(Marks.roster()):
        palette=Marks.palette(role)
        # Keep brighter enamel within the non-emissive range of the mesh
        # loader. The physical pin lights only its pair of telemetry studs.
        for k in range(2,len(palette)):
            c=palette[k]
            if c[2]>220 and c[1]>180 and c[0]<140:
                palette[k]=tuple(round(v*.85) for v in c)
        planes=plates(name,palette)
        size=sum(len(t) for v,t in planes)
        assert 40<size<4000,(name,size)
        print(index,name,len(planes),'relief plates',size,'faces')
        data.append(dict(name=name,palette=palette,plates=planes))
    QA.mkdir(parents=True,exist_ok=True)
    ROWS.write_text(json.dumps(data,separators=(',',':')),encoding='utf-8')
    print('Relief masters OK',len(data))

def audit():
    import numpy as np
    rows=[f'calling{i:02}' for i in range(len(Marks.KEYS))]+[f'calling_crest{n}' for n in range(1,4)]
    total=0;minimum=999;maximum=0
    unique=set()
    for k,name in enumerate(rows):
        path=MODELS/(name+'.tri')
        array=np.loadtxt(path)
        assert np.isfinite(array).all() and 12==array.shape[1]
        vertices=array[:,3:].reshape(-1,3,3)
        colors=np.unique(array[:,:3],axis=0)
        assert np.min(colors)>=0 and np.max(colors)<=255 and 2<=len(colors)<=12,(name,len(colors))
        area=np.linalg.norm(np.cross(vertices[:,2]-vertices[:,0],vertices[:,1]-vertices[:,0]),axis=-1)
        assert np.min(area)>1.0e-5 and len(area)<5600,(name,np.min(area),len(area))
        assert len(area)>100 and path.stat().st_size<525000
        xyz=vertices.reshape(-1,3)
        # One pin and its rank bars mount to every operator's existing foot.
        assert xyz[:,0].min()<-2.5 and xyz[:,0].max()<1.6
        assert abs(xyz[:,1]).max()<=14.3 and abs(xyz[:,2]).max()<=5.67
        assert path.read_bytes() not in unique
        unique.add(path.read_bytes())
        total+=len(area);minimum=min(minimum,len(area));maximum=max(maximum,len(area))
    print(f'Calling pins PASS | 96 reliefs, 3 grades, {total} triangles | {minimum}..{maximum} per model')

if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('--check',action='store_true')
    if args.parse_args().check:audit()
    else:build()

