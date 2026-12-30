"""Triangulate the class reliefs for miniature range signs in the 3D preview."""
from pathlib import Path
from CallingMarks import art,KEYS
from shapely import constrained_delaunay_triangles
from shapely.geometry import Polygon

def polygons(geometry):
    if isinstance(geometry,Polygon):
        if not geometry.is_empty:yield geometry
    else:
        for part in getattr(geometry,'geoms',()):yield from polygons(part)

def visible(name):
    cover=Polygon()
    for color,points,edge in reversed(art(name)):
        surface=Polygon(points).buffer(0).simplify(1.15)
        clear=surface.difference(cover)
        cover=cover.union(surface.buffer(edge,quad_segs=1))
        for part in polygons(clear):
            for triangle in constrained_delaunay_triangles(part.simplify(.9)).geoms:
                if triangle.area<3.8:continue
                coords=list(triangle.exterior.coords)[:3]
                yield [color]+[round(v) for xy in coords for v in xy]

triangles=[]
offsets=[0]
out=['// Packed enamel fronts from Art/CallingStudioSigns.py.',
     'struct FBadgeFace {unsigned char Paint,X,Y,U,V,A,B;};',
     'inline constexpr FBadgeFace Insignia[]={']
for name in KEYS[23:]:
    print_row=list(visible(name))
    assert len(print_row)>12
    offsets.append(offsets[-1]+len(print_row))
    out.append(" // "+name)
    out.extend(' {'+','.join(map(str,x))+'},' for x in print_row)
out.extend(['};','inline constexpr int Engraving[]={'+','.join(map(str,offsets))+'};',
            'static_assert(sizeof(Engraving)/sizeof(*Engraving)==C::Count-C::Original+1);'])
target=Path(__file__).resolve().parents[1]/'Source/Flux/VocationBanner.inl'
target.write_text('\n'.join(out)+'\n',encoding='utf8',newline='\n')
print('Gallery',len(offsets)-1,'marks',offsets[-1],'facets')
