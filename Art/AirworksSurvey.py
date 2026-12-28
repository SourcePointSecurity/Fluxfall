"""Extract the shipped end-wall stock for the independent MSVC fit probe.
In a staging tree, read nonoverlaid headers from the nearest full project.
Only portable shape calls are extracted. The live build rechecks every site
against all its generated static stock, including clutter and outbuildings.
"""
from pathlib import Path
import re
from Airworks import ART
R=ART.parent
QA=R/'QA';QA.mkdir(exist_ok=True)
SRC=R/'Source/Flux'
LIVE=next(p for p in ART.parents if (p/'Flux.uproject').is_file())/'Source/Flux'
def read(file):
    p=SRC/file
    return (p if p.is_file() else LIVE/file).read_text(encoding='utf-8-sig')
def cut(src,a,b,tail=''):
    q=src[src.index(a):];q=q[:q.index(b)]
    q+='\n'+tail
    return q
def block(src,a):
    raw=src[src.index(a):]
    n=0
    start=raw.index(a)+len(a)
    for j,k in enumerate(raw):
        if j<start:continue
        if k=='{':n+=1
        elif k=='}':
            n-=1
            if not n:return raw[:j+1]
    raise ValueError(a)
def trim(q):
    return '\n'.join(line for line in q.splitlines()
                     if 'Roofline(' not in line and '.Add('not in line and 'DriftSign('not in line and 'MapKind='not in line)
a=read('Arena.cpp')
def room(header):
    q=block(a,'void '+header+'(')
    return cut(q,'for (int S : {-1,1})','if (Owner)','}')
def wallset(family):return read(family+'Yard.inl')
gallery=block(a,'void Gallery(')
# Sill, insulated transom, pilasters, interior soffit and outer cladding
def interior(source):
    return source[source.index('Frame(Center,Yaw);')+len('Frame(Center,Yaw);'):].rstrip()[:-1].replace('FMath::Cos','cos').replace('FMath::Sin','sin')
roof=cut(block(a,'void Atrium('),'Shape({0,0,H+23}', 'MapKind=1')
main='const int Lot=0;const int Face=Style==6?Enamel:Style%2?Deck:Hull;\n'
main+=roof+'\n'+room('Atrium')+'\n'+interior(gallery)+'\n'+interior(block(a,'void Furnish('))+'\n'+block(block(a,'void Facade('),'for(int S:{-1,1})')
shop=cut(block(a,'void SideRoom('),'for (int S : {-1,1})','if (Owner)')
drift=cut(block(wallset('Drift'),'void DriftStation('),'MapKind=1','DriftCabin(')
relay=cut(wallset('Relay'),'Shape({0,0,H+19}','const double X=S*(K==S?1036.', '}}')
tide=cut(wallset('Undertow'),'Shape({0,0,1.42},{5466','Cells(T,Variant')
wind=cut(wallset('Longreach'),'Shape({0,0,1.68},{5392','Reach.Story.Add')
ice=cut(wallset('Whitecap').replace('else Shape({0,S*(D+74.),362}','if(!Main) Shape({0,S*(D+74.),362}').replace('if(Main)for(double Spot:{1070.,3060.})',''),'Shape({0,0,1.31},{W*2.,D*2.','// Crosswalls')
chunks=[room('Building'),shop,room('Hall'),main,drift,relay,tide,wind,ice]
out=[]
for j,q in enumerate(chunks):
    q=trim(q)
    assert q.count('{')==q.count('}'),(j,q[-260:])
    out.append('case %d: {\n%s\n} break;\n'%(j,q))
railroom=trim(cut(wallset('Rail'),'Shape({0,0,H+26},{2*W+174.','// The roofline tells'))
skyroom=trim(cut(wallset('Sky'),'Shape({0,0,H+31},{2.*W+137.','if(Main)for(int S:{-1,1})SkyLantern'))
skyroom='\n'.join(s for s in skyroom.splitlines() if 'SkyCrest(' not in s and 'const auto P=Mount(' not in s)
for j,q in [(11,railroom),(13,skyroom)]:
    assert q.count('{')==q.count('}'),(j,q[-290:])
    out.append('case %d: {\n%s\n} break;\n'%(j,q))
(QA/'Walls.inl').write_bytes(''.join(out).encode())
anchors=block(read('StrongboxRules.h'),'constexpr FAnchor Points[]=')
(QA/'AirworksSavedAnchors.inl').write_bytes(('struct FAnchor{double X,Y,Angle;};\n'+anchors+';\n').encode())
for name in ['ConcourseLayout.h','GalleriaSites.inl','BreadcrumbSites.inl']:
    (QA/name).write_bytes(read(name).encode())
(QA/'AirworksParser.inl').write_bytes(cut(read('FluxShapeData.h'),'inline bool Number(','inline bool Read(').encode())
