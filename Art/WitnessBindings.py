"""Compile the actual strict triangle reader, preparation, binding and LOD branches on an isolated test actor."""
from pathlib import Path
import sys,re
here=Path(__file__).resolve().parent
src=here.parent/'Source/Flux'
base=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else src
def get(k):
    p=src/k
    return (p if p.exists() else base/k).read_text()
def unit(n):
    return re.sub(r'^\s*#(?:include|pragma)[^\n]*','',get(n),flags=re.M)
out=here.parent/'QA'
out.mkdir(exist_ok=True)
read=get('RailArt.cpp')
start=read.index('static bool Read(const FString& Name')
reader=read[start:read.index('// Baked-in local grime',start)]
text=(here/'WitnessBindings.cpp').read_text()
text=text.replace('// READER',reader).replace('// RIG',unit('VanguardVisual.h'))
adapter=unit('VanguardVisual.cpp')
bindings=get('VanguardBatch.inl').replace('#include "VanguardVisual.h"','')
bindings+='\nnamespace VanguardVisual {\n'+adapter[adapter.index('bool ClassicWitness()'):adapter.index('FVector Muzzle(')]
bindings+=adapter[adapter.index('bool Bind(AField&'):adapter.index('void Pose(AField&')]+'\n}\n'
text=text.replace('// BINDINGS',bindings)
(out/'WitnessBindings.cpp').write_bytes(text.encode())
