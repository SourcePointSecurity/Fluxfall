from pathlib import Path
import sys,re
here=Path(__file__).resolve().parent
qa=here.parent/'QA'
qa.mkdir(exist_ok=True)
src=here.parent/'Source/Flux'
base=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else src
def read(p):
    return re.sub('^#(?:pragma|include)[^\n]*','',p.read_text(encoding='utf8'),flags=re.M)
body=read(base/'FluxRibbons.cpp')
pen=body[body.index('void FFluxPen::Reset'):body.index('void FFluxRibbons::Reset')]
s=(here/'AirwareNative.cpp').read_text(encoding='utf8')
s=s.replace('// RIBBONS',read(base/'FluxRibbons.h')+pen+read(base/'AetherBudget.h'))
s=s.replace('// WIND',read(src/'Airware.h')+read(src/'Airware.cpp'))
(qa/'AirwareTest.cpp').write_bytes(s.encode())
