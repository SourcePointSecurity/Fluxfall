"""Test the unchanged C++ adapter on a CPU host without launching an engine or connecting to a save."""
from pathlib import Path
import sys,re
here=Path(__file__).resolve().parent
src=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else here.parent/'Source/Flux'
rail=Path(sys.argv[2]).resolve() if len(sys.argv)>2 else src/'RailArt.cpp'
out=here.parent/'QA'
out.mkdir(exist_ok=True)
read=rail.read_text()
a=read.index('static bool Read(const FString& Name')
b=read.index('// Baked-in local grime',a)
def unit(n):
    return re.sub(r'^\s*#(?:include|pragma)[^\n]*','',(src/n).read_text(),flags=re.M)
text=(here/'RedoubtEmulate.cpp').read_text()
text=text.replace('// GENERATED:ASSETS',read[a:b]+unit('RedoubtArt.h'))
trial=unit('RedoubtVisualTrial.cpp')
inspect=trial[trial.index('namespace WatchShowcase'):trial.index('void FluxRedoubtArt(')]
text=text.replace('// GENERATED:ADAPTER',unit('RedoubtRig.h')+'\n'+unit('RedoubtRig.cpp')+'\n#if !UE_BUILD_SHIPPING\n'+inspect+'\n#endif')
(out/'RedoubtNative.cpp').write_bytes(text.encode())
