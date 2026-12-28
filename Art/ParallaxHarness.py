"""Compile the actual decimal reader and display lifecycle with narrow CPU doubles.
These checks do not replace an Unreal compilation or the scene trial.
"""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
source=root/'Source'/'Flux'
def read(name):return (source/name).read_text(encoding='utf-8-sig')
def bare(name):return '\n'.join(line for line in read(name).splitlines() if not line.startswith(('#pragma','#include')))
def block(s,left,right):return s[s.index(left):s.index(right,s.index(left)+1)]
rail=read('RailArt.cpp')
assert 'if(Name.StartsWith(TEXT("skyline_"),ESearchCase::CaseSensitive))return SkylineFleet::Match(Name);' in rail
assert '(Moving||Name.EndsWith(TEXT("_beacon")))' in rail
assert 'Paint&&Swatch!=MovingMark?FColor::Black:Swatch' in rail
assert 'Mesh->SetCanEverAffectNavigation(false);' in rail
assert 'Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);' in rail
assert 'Mesh->SetGenerateOverlapEvents(false);' in rail
assert 'Color.A=Lamp?232:0;' in rail
template=Path(__file__).with_suffix('.inl').read_text()
head=bare('SkylineFleet.h')+'\n'+bare('SkylineStage.h')
faces=block(rail,'struct FFace','static bool Supported')+block(rail,'static bool Read(','// Baked-in local grime')
cpp=template.replace('// MANIFEST',head).replace('// RAIL READ',faces).replace('// ADAPTER',bare('SkylineStage.cpp'))
out=root/'QA'/'ParallaxBindings.cpp'
out.parent.mkdir(exist_ok=True)
out.write_bytes(cpp.encode())
