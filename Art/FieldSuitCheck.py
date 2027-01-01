"""Portable source inventory and material checks for the 24-socket fitting room.
Usage: python -B Art/FieldSuitCheck.py [--compare-motion]
"""
from pathlib import Path
from math import dist
from collections import defaultdict
import re,zlib,sys

here=Path(__file__).resolve().parent
root=here.parent
art=root/'Content/Models'
src=root/'Source/Flux'
cache=here/'FieldSuitCycle.z'
base='hips spine chest neck upper fore palm thigh calf foot digit tip stage'.split()
pilots=('vega moss lux flint nyx sol rook iris tern briar lyra beryl echo ferris kora vale juno cairn rill orris suri kest '
        'ziva garr ione hexa omar seya nox tycho oona brax tala orin vexa ulix zeno amra ivo reko opia wren neve doro '
        'suko jada voss myra aris beck ceto dian enzo faye goro hali ivar lumi pax yara').split()
assert len(pilots)==len(set(pilots))==60
names=re.search(r'\bName\(int H\).*?\bN\[\]\s*=\s*\{([^}]*)\}',(src/'Hero.h').read_text(encoding='utf-8'),re.S)
assert names and [p.lower() for p in re.findall(r'TEXT\("([A-Z]+)"\)',names[1])]==pilots,'Crew::Name ordering'
gear=[f'suit_gear_{i:03d}' for i in range(320)]
patches=[f'suit_pilot_{i:02d}' for i in range(len(pilots))]
heads=[('deck_' if i<12 else '')+p+'_head' for i,p in enumerate(pilots)]
head_index={name:i for i,name in enumerate(heads)}
# Keep the original portraits available in ClassicKeels. The first twelve
# replacements use their own heads AND separately fitted chest badges.
keels=(src/'KeelModels.inl').read_text(encoding='utf-8')
firstrows=[re.findall(r'TEXT\("([^"]+)"\)',row) for row in keels.splitlines() if 'TEXT("keel' in row]
assert len(firstrows)==12 and all(len(row)==21 for row in firstrows)
new_heads=[row[1] for row in firstrows]
new_badges=[row[20] for row in firstrows]
assert new_heads==[f'keel{i:02}_head' for i in range(12)]
assert new_badges==[f'keel{i:02}_fitting' for i in range(12)]
rail=(src/'RailArt.cpp').read_text(encoding='utf-8')
assert re.findall(r'TEXT\("(keel\d+_fitting)"\)',rail)==new_badges,'fitting room badge whitelist'
assert {p.stem for p in art.glob('keel*_fitting.tri')}==set(new_badges)
suit=(src/'FieldSuit.cpp').read_text(encoding='utf-8')
assert 'OperatorModels::Key(Kit.Hero,20)' in suit
crest_scale=re.search(r'Afterimage::Keel\(Hero\)\?FVector\(([.0-9, ]+)\):Ratios\[Hero\]',suit)
assert crest_scale
crest_scale=tuple(map(float,crest_scale[1].split(',')))
assert len(crest_scale)==3 and min(crest_scale)>0.
head_index.update((name,i) for i,name in enumerate(new_heads))
keys=(src/'OperatorModels.inl').read_text(encoding='utf-8')
rows=[re.findall(r'TEXT\("([^"]+)"\)',row) for row in keys.splitlines() if 'TEXT("deck_' in row]
assert len(rows)==len(pilots)-22
for i,row in enumerate(rows,22):
    assert len(row)==21 and row[1]==heads[i] and row[20]==patches[i],pilots[i]
fit=(src/'FieldSuit.cpp').read_text(encoding='utf-8').split('Ratios[]={',1)[1].split('};',1)[0]
scales=[tuple(map(float,xyz.split(','))) for xyz in re.findall(r'\{([\d.,\s]+)\}',fit)]
assert len(scales)==len(heads) and all(len(s)==3 and min(s)>0 for s in scales)
need=set(gear+patches+['suit_'+name for name in base])
bank={f.stem for f in art.glob('suit_*.tri')}
assert bank==need,(bank-need,need-bank)
allowed=re.findall(r'TEXT\("(suit_[^"]+)"\)',(src/'RailArt.cpp').read_text())
assert len(allowed)==len(bank) and set(allowed)==bank,(len(allowed),len(bank),need-set(allowed))
# The shell, rank bars and moving lamp must all be physically present.
swatches='e61933 21ef4a bd25eb 1655dd ff355c'.split()
lamps={b'255 53 92'}
digits=re.compile(rb'^(?:\d{1,3} ){3}(?:-?\d{1,4}(?:\.\d{1,3})?(?: |$)){9}$')
# FluxLoadMesh accepts finer fractions and a higher face count than RailArt.
head_digits=re.compile(rb'^(?:\d{1,3} ){3}(?:-?\d{1,4}(?:\.\d{1,8})?(?: |$)){9}$')
data={}
shape={}
pigments=set()
for name in sorted(need)+heads+new_heads+new_badges:
    head=name in head_index
    pattern=head_digits if head else digits
    f=art/(name+'.tri')
    raw=f.read_bytes()
    rows=raw.splitlines()
    if head:assert len(raw)<=8*1024**2 and 0<len(rows)<=100000,name
    else:assert len(raw)<1024**2 and 0<len(rows)<=9300,name
    colors=set();volume=0.;verts=set()
    for i,row in enumerate(rows,1):
        assert pattern.fullmatch(row),(name,i,row)
        rgb=row.split(maxsplit=3)
        color=b' '.join(rgb[:3])
        colors.add(color)
        parts=tuple(map(float,rgb[3].split()))
        assert all(abs(x)<1024 for x in parts),(name,i)
        verts.update((parts[:3],parts[3:6],parts[6:]))
        x,y,z,bx,by,bz,cx,cy,cz=parts
        a,b,c=cx-x,cy-y,cz-z
        p,q,r=bx-x,by-y,bz-z
        u,v,w=b*r-c*q,c*p-a*r,a*q-b*p
        assert u*u+v*v+w*w>=(1.e-8 if head else 1.e-9),(name,i)
        volume+=u*x+v*y+w*z
    assert volume>0,name
    stamp=frozenset(verts)
    assert stamp not in shape,(name,shape.get(stamp))
    shape[stamp]=name
    data[name]=len(rows)
    if head:
        assert 1<len(colors)<=256 and all(max(map(int,k.split()))<=255 for k in colors),name
        # Fit the face in centimetres using the actual per-pilot crown scale.
        # The early silhouettes include longer rear crests and microphone booms.
        j=head_index[name]
        scale=crest_scale if name in new_heads else scales[j]
        extents=[(min(axis)*s,max(axis)*s) for axis,s in zip(zip(*verts),scale)]
        (back,nose),(left,right),(low,top)=extents
        if name in new_heads:
            assert -14<back<-8 and 8<nose<14 and -13.5<left<-8 and 8<right<13.5,(name,extents)
            assert -2.1<low<1 and 19.0<top<24,(name,extents)
            continue
        assert -22<back<-8 and 8<nose<16 and -16<left<-8 and 8<right<16,(name,extents)
        assert -6<low<1 and 19.5<top<24,(name,extents)
        if j>=22:
            assert back>-14 and nose<14 and left>-13.5 and right<13.5 and low>=-2.1,(name,extents)
        continue
    assert len(colors)<=10,(name,len(colors))
    assert all(not k.startswith(b'255 ') or k in lamps for k in colors),name
    tint={bytes(map(int,k.split())).hex() for k in colors}
    if name in gear:assert not set(swatches)-tint,(name,set(swatches)-tint)
    if name in patches or name in new_badges:assert {'1655dd','ff355c'}<=tint,(name,tint)
    pigments.update(tint)
for key in pigments:
    if key=='ff355c':continue # separate animated lamp material
    def decode(t):
        return round(255*(t/12.92 if t<.04045 else ((t+.055)/1.055)**2.4))
    channels=list(map(decode,(v/255 for v in bytes.fromhex(key))))
    # Conservative extremes for all RailArt::Finish wear and light factors.
    for light in (.663,.72,.88,.994,1.0,1.138):
        for fade in (0.,1.):
            red,green,blue=(min(255,round(x*light+y*fade)) for x,y in zip(channels,(2.35,1.5,.83)))
            kind=(3 if blue>96 and red<17 and green<48 else 0 if red>105 and blue<22 and green<10
                  else 1 if green>132 and red<16 and blue<40 else 2 if blue>103 and red>67 and green<20 else -1)
            assert kind==(swatches.index(key) if key in swatches else -1),(key,light,fade,kind)
# Highest possible draw load for the 69 ordinary fitting components. The
# head and patch must be worn as a pair and all ten bands must be unique.
common=sum(data['suit_'+k] for k in base[:4]+base[4:10]*2+base[10:12]*10+base[-1:])
common+=sum((2 if i in (3,6,7,9,10,11) else 1)*max(data[k] for k in gear[i*8:i*8+8]+gear[128+i*8:136+i*8]+gear[256+i*4:260+i*4]) for i in range(14))
common+=sum(sorted([data[k] for k in gear[112:128]+gear[240:256]+gear[312:]],reverse=True)[:10])
draw=[common+data[p]+data[h] for p,h in zip(patches,heads)]
assert max(draw[:22])<130000,max(draw[:22])
assert max(draw[:48])<=130164,max(draw[:48])
# Hali's helmet has the largest mesh in the twelve added pilot frames.
# Each new wearable separately fits the old per-socket budget, as checked
# before export by BreakshorePlate.py. Preserve the earlier rig limits too.
draw.extend(common+data[p]+data[h] for p,h in zip(new_badges,new_heads))
worst=draw.index(max(draw))%len(pilots)
tris=max(draw)
assert tris<=132000,(pilots[worst],tris)

# Validate the cache even without Blender. Joints are centimeter space
# absolute positions followed by wxyz unit quaternions. Left/right feet
# should remain at the exact reference pose for the entire 8 second loop.
clip=zlib.decompress(cache.read_bytes())
if '--compare-motion' in sys.argv:
    assert (root/'Saved/Release14/FieldSuitRig.txt').read_bytes().replace(b'\r\n',b'\n')==clip
parents={};rest={};poses=defaultdict(dict)
for line in clip.decode('ascii').splitlines():
    kind,x,y,*values=line.split()
    a,b=int(x),int(y)
    data0=tuple(map(float,values))
    if kind=='parent':
        assert a==len(parents) and -1<=b<a and len(values)==3
        parents[a]=b;rest[a]=data0
    else:
        assert kind=='pose' and b==len(poses[a]) and len(data0)==7 and 1<=a<=241
        assert abs(sum(v*v for v in data0[3:])-1.)<1.e-8
        poses[a][b]=data0
        p=parents[b]
        if p>=0:
            assert abs(dist(poses[a][p][:3],data0[:3])-dist(rest[b],rest[p]))<1.e-6
        if b in (13,16):assert rest[b]+(1.,0.,0.,0.)==data0
assert len(parents)==39 and len(poses)==241 and all(len(p)==39 for p in poses.values())
assert poses[1]==poses[241]
assert all(dist(poses[1][i],poses[68][i])>.0001 for i in parents if i not in (13,16))
assert (here/'FieldSuit.blend').stat().st_size>500000
assert (here/'Operators48.blend').stat().st_size>500000
assert (here/'Operators60.blend').stat().st_size>500000
print(f'FieldSuitCheck PASS unique={len(shape)} cuts={len(gear)} faces={len(heads)} patches={len(patches)} '
      f'lamp+rank+dye={len(gear)} bank={sum(data.values())} visible_max={tris} pilot={pilots[worst]} first_watch={len(new_badges)} '
      f'joints={len(parents)} poses={sum(map(len,poses.values()))}')

