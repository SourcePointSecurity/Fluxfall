from pathlib import Path
root=Path(__file__).resolve().parent
s=(root.parent/'Source/Flux/OpalCourt.cpp').read_text(encoding='utf8')
head=s[s.index('namespace Detail'):s.index('bool Bind(')]
tail=s[s.index('void Raise('):s.rindex('}')]
(root/'OpalSelected.inl').write_bytes((head+tail).encode())
