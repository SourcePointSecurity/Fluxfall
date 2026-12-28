from pathlib import Path
here=Path(__file__).resolve().parent
fixture=(here/'FestivalNative.cpp').read_text()
src=(here.parent/'Source/Flux/FestivalMedal.cpp').read_text()
src=src[src.index('namespace FestivalMedal'):]
(here.parent/'QA/FestivalTest.cpp').write_bytes(fixture.replace('// ADAPTER',src).encode())
