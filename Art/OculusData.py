"""Read the game socket constants in both Blender and ordinary Python."""
from pathlib import Path
import re,sys
sys.dont_write_bytecode=True
art=Path(__file__).resolve().parent
project=next(p for p in art.parents if (p/'Content/Models/bobbin_preview.tri').is_file())
seatpath=art.parent/'Source/Flux/OpticFits.inl'
def asset(key):
    roots=(art.parent,project)
    for root in roots:
        f=root/'Content/Models'/(key+'.tri')
        if f.is_file():return f
    raise FileNotFoundError(key)
def parse():
    names=('quay','beacon','zenith')
    for line in seatpath.read_text().splitlines():
        if not line.strip().startswith('{'):continue
        params,tag=line.split('//')
        k,name=tag.split()
        x,z,top,width,g,*tail=map(float,re.findall(r'-?\d+(?:\.\d+)?',params))
        fits=[tail[i:i+4] for i in range(0,len(tail),4)]
        assert len(fits)==5
        yield name,x,z,top,width,int(g),fits
rows=tuple(parse())
assert len(rows)==62
def layout(index,part=0):
    name,x,z,top,width,g,fits=rows[index]
    length,scale,r,floor=fits[part]
    bottom=top+(.124 if part else -.268)
    height=z+floor*scale+.024-bottom
    assert .10<height<16.
    if part:yield 'prism_shoe',(x,0,top-.072),(2.67*width,2.02*width,.446)
    # Mirrors OutriderGlass::FPress::Saddle. Keep the aperture and housing fixed.
    span,depth,drop=(1.,1.,0.) if part else (2.28,1.87,1.16) if index==18 else (1.50,1.22,.48)
    yield 'optic_shoe',(x,0,bottom-drop),(width*span,width*depth,height+drop)
    yield 'prism'+str(part)if part else 'optic_'+('quay','beacon','zenith')[g],(x,0,z),(length,scale,scale)
def gun(index):
    return rows[index][0]+'_preview'
def source(index,part=0):
    yield gun(index),(0,0,0),(1,1,1)
    yield from layout(index,part)
def radial(index,part=0):
    return rows[index][-1][part][2]/(38+rows[index][1])
def hip(index):
    return (38.,16.,-20. if index in (5,9,13,20)else -16.)
def aimed(index):
    return (38.,0.,-rows[index][2])
def fov(index):
    model=index if index<39 else index-39 if index<44 else index-5
    if model in (5,9,13,20):return 42.
    if model<26:return 68.
    degrees=(31,21,28,24,29,23,20,39,24,18,21,27,23,22,17,20,24,35,18,23,26,32,21,18,36,25,21,20,29,46,21)
    return 94.-degrees[model-26]

