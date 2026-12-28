"""Staged only. Generate a plain C++ aggregate table for integration."""
from HighlinePose import *
def vec(v):
    return 'FVector('+','.join(str(round(n,3)) for n in v)+')'
def ang(v):return vec(v).replace('FVector','FRotator')
rows=['// Weapon-local wrists. Load wrist is magazine-local for models with magazines.',
      'struct FHandAnchor { const TCHAR* Grip; FVector Rest; FRotator Rotation; const TCHAR* Load; FVector Socket; FRotator Offset; };',
      'static const FHandAnchor HandAnchors[] = {']
for i,(name,p,r) in enumerate(GRIPS):
    h,l,k,s=reload_socket(i)
    rows.append(' {TEXT("hand_'+name+'"),'+vec(p)+','+ang(r)+',TEXT("hand_'+h+'"),'+vec(l)+','+ang(k)+'}, // '+str(i)+' '+NAMES[i])
rows.append('};')
rows.append('static_assert(UE_ARRAY_COUNT(HandAnchors)==26);')
(HERE/'HighlineAnchors.inl').write_text('\n'.join(rows)+'\n')

