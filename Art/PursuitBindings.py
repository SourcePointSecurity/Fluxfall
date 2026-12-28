"""Build a portable container test with the actual shipped parser and all-or-nothing visual branches."""
from pathlib import Path
import sys
here=Path(__file__).resolve().parent
src=here.parent/'Source/Flux'
base=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else src
def get(k):
    return next(p/k for p in(src,base)if (p/k).is_file()).read_text(encoding='utf-8')
out=here.parent/'QA'
out.mkdir(exist_ok=True)
rail=get('RailArt.cpp')
reader=rail[rail.index('static bool Read(const FString& Name'):rail.index('// Baked-in local grime')]
adapter=get('SightlineVisual.cpp')
bindings=get('VanguardBatch.inl')
emit='namespace VanguardVisual::Batch{\n'+bindings[bindings.index('struct FEntry'):bindings.index('#include "VanguardParts.inl"')]
emit+=bindings[bindings.index('struct FBake'):bindings.index('static FBake* Optics')]+'}\n'
emit+=get('PursuitBatch.inl')
emit+='\nnamespace SightlineVisual::Assembly{\n'
emit+=adapter[adapter.index('static void Lamp'):adapter.index('static void Travel')]
emit+=adapter[adapter.index('static void Apply'):adapter.index('bool Bind(FHostile&')]
text=(here/'PursuitBindings.cpp').read_text().replace('// INCLUDES',emit).replace('// READER',reader)
(out/'PursuitBindings.cpp').write_bytes(text.encode())
(out/'CoreMinimal.h').write_bytes(b'#pragma once\n')
