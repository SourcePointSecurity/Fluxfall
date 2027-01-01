"""Check the local 16-bit effects bank against the runtime lookup table, without playing it."""
import hashlib
import re
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
source=(root/'Source/Flux/AudioFX.cpp').read_text(encoding='utf-8-sig')
if 'SoundCount=FluxAcoustic::Total' in source:
    bank=(root/'Source/Flux/AcousticBank.h').read_text(encoding='utf-8-sig')
    # Far Shore sizes the last three banks from adjacent ranges. Resolve
    # only the non-negative integer additions and products in this prefix.
    # No expressions or macros from a source checkout are executed.
    constants={}
    for declaration in re.findall(r'constexpr\s+int\s+([^;{}()]+);',bank):
        for assignment in declaration.split(','):
            name,sep,expr=assignment.partition('=')
            name=name.strip()
            if not sep or not re.fullmatch(r'[A-Za-z_]\w*',name) or name in constants:
                raise RuntimeError('Review cue constant '+name)
            value=0
            for term in expr.split('+'):
                product=1
                for atom in term.split('*'):
                    atom=atom.strip()
                    if atom.isdecimal():product*=int(atom)
                    elif atom in constants:product*=constants[atom]
                    else:raise RuntimeError('Unknown cue count term '+atom)
                value+=product
            constants[name]=value
        if 'Total' in constants:break
    total=constants.get('Total')
    checks=re.findall(r'static_assert\s*\([^;]*?\bTotal\s*==\s*(\d+)\b',bank)
    if not total or checks!=[str(total)]:
        raise RuntimeError('Review FluxAcoustic::Total and its static assertion.')
    source=source.replace('SoundCount=FluxAcoustic::Total','SoundCount='+str(total))
match=re.search(r'SoundCount\s*=\s*(\d+),\s*Rate\s*=\s*(\d+)',source)
if not match or 'NumChannels=1' not in source or '%02d.pcm' not in source:
    raise RuntimeError('Review the audio loader format before verifying these cues.')
count,rate=map(int,match.groups())
guard=next(line for line in source.splitlines() if 'Id>=SoundCount' in line)
reserved=set(map(int,re.findall(r'Id==(\d+)',guard)))
expected={f'{n:02d}.pcm' for n in range(count) if n not in reserved}
files={f.name:f for f in (root/'Content/Audio').glob('*.pcm')}
if set(files)!=expected:
    raise ValueError(('Mismatched audio bank',sorted(expected.symmetric_difference(files))))
seen={}
peak=bias=seconds=0.
quiet=float('inf')
for name,path in sorted(files.items()):
    raw=path.read_bytes()
    if not raw or len(raw)%2:
        raise ValueError(('Incomplete signed 16-bit audio',name))
    digest=hashlib.sha256(raw).hexdigest()
    if digest in seen:
        raise ValueError(('Repeated take',seen[digest],name))
    seen[digest]=name
    y=np.frombuffer(raw,dtype='<i2').astype(np.float64)/32768.
    strength=float(y.std())
    if strength<.001 or np.max(np.abs(y))>=32767/32768.:
        raise ValueError(('Silent or full-scale cue',name))
    peak=max(peak,float(np.max(np.abs(y))))
    quiet=min(quiet,strength)
    bias=max(bias,abs(float(y.mean())))
    seconds+=len(y)/rate
print(f'PASS {len(seen)} unique PCM cues at {rate} Hz, mono, {seconds:.2f} s in total')
print(f'Peak {peak:.4f}, lowest AC RMS {quiet:.4f}, max absolute DC offset {bias:.5f}')
print('Reserved runtime IDs',sorted(reserved))
