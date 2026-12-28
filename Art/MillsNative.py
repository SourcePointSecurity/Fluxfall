from pathlib import Path
d=Path(__file__).resolve().parent
path=d.parent/'Source/Flux'
s=(path/'RailArt.cpp').read_text()
s=s[s.index('namespace RailArt'):]
s=s[:s.index('#include "MoonBatch.inl"')].replace('#include "CisternBatch.inl"',(path/'CisternBatch.inl').read_text())
(d/'MillsRuntime.inc').write_bytes(s.encode())
