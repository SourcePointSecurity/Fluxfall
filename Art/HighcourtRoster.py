"""Author palette and joint vocabulary for the 36 Highcourt overlays.
Each joint is a separate independently posed mesh in both engines.
"""
from pathlib import Path
import sys,json,zlib
from functools import lru_cache
sys.dont_write_bytecode=True
from HighcourtHost import FAMILIES,PROOF,PROJECT,ROOT,ART,OUT
DESIGN=tuple(tuple(line.split('\t')) for line in (ART/'HighcourtArt.tsv').read_text('utf-8-sig').splitlines())
KINDS=tuple(int(item[0]) for item in DESIGN)
NAMES=tuple(item[1] for item in DESIGN)
ELEMENTS=('Cinder','Arc','Brine','Sun','Void','Rime')
assert len(KINDS)==len(set(NAMES))==36
assert KINDS==FAMILIES[:15]*2+FAMILIES[15:]*2
# Fourteen authored swatches. The numbers feed the vertex-alpha selector
# in HighcourtBake. The last two channels become live M_Signal sections.
SURFACE=dict(shell=0,shade=0,ridge=1,plume=1,ink=2,joint=2,trim=3,bright=3,
             glass=4,banner=5,tusk=6,steel=7,light=8,eye=9)
# Elemental fired finish. Ink, brushed metal, tooth and gilding retain
# distinct values on each family under wet district lighting.
STANDARD={
'Cinder':'b64025 69252a e96532 f59143 231724 432332 cc8040 ffd598 f57728 91302d ffe2bb 5c5662 ff5423 ffca56',
'Arc':   '17838b 124051 2fbcbb c9cf39 142136 283651 e5bb39 fcf2a2 79fdcb 126470 e2fff7 648491 f3ef37 51ffdc',
'Brine': '167481 15364c 23aea4 65dbc0 0c2034 26354b cd924e f9d694 3fefd6 145c69 e4f6e0 588092 21e3c7 ffc174',
'Sun':   'bb7732 643330 e7a12e f3d16c 311f33 4b3141 ecb248 fff2b2 ffb867 953d27 fff2dd 8a7270 ffc33c fff2ab',
'Void':  '632e91 321d53 9351bd d88cd6 161328 30203f af7db7 ebd0dd a459fb 452564 e5dbff 665a7b c24cff ff9ce2',
'Rime':  '387cb1 21385e 67acd4 bde4ec 142039 2c3a51 a8ccdf f6faf1 77dffe 2c5794 e4fbff 6986a9 61d8ff edffff'}
# Individual accents link the new fired ceramic with the older chassis
# showing between the plates. Shell, shade, alternate ridge and gilding.
PRIVATE=(
 'a33720 5c2230 f49741 c67945', '196f80 182a47 e4df54 d8bc60',
 '116470 153648 6bd2a2 b08254', 'bd6b1d 552543 ded374 efb44c',
 '8a2a21 4b2332 cf653e b37347', '592f89 2e2044 c76ed8 d49659',
 '147467 154345 edcf52 db8047', '3579ae 18325e c7e2f2 d8bf74',
 '473066 26193e d698df c48365', '9f6024 4a2c36 e8c26c ca9141',
 '1c707d 1c354a 80c5ab f0a65b', '387bac 25346e d4e7f1 87c3d7',
 'a94422 5f2636 f9ae48 d18d38', '492766 281a37 b167c4 d39165',
 '208784 183748 b2d635 d99c40', '1a7d87 163b51 6fc9bf e7ab67',
 'da8b29 743d40 f4d473 ecb450', '2b7391 163c5c 91e2e6 8cbcd7',
 '267688 182d55 cabf29 d9ad3b', '196e75 223446 36beac c77548',
 '993326 5e1e35 fb8b34 de8c51', '3b8295 1e3c54 d2edda a7c7bf',
 '4a255f 231936 ce76af bf9149', 'bf8239 683447 f2d359 eebb4e',
 '1e656e 153846 ecca3a d6a23b', 'a5341e 47212d ef771f c2793d',
 '176982 202f52 49d2bd d57c53', '477aa8 253961 caebf4 b3ced6',
 'c37822 63302f f7c558 ecb257', '652f86 2a1a45 d860b8 d4a57d',
 '135263 12243d 43baa5 d1945b', 'a93624 591f2b e87a37 e6aa57',
 '147e87 202d60 d8e637 dabe46', '427cac 223758 b8e9ff c2d5e1',
 'd58925 723d31 f9d27e f2b849', '552885 291941 b680e2 d6b594')
def palette(i):
    colors=dict(zip(SURFACE,STANDARD[DESIGN[i][2]].split()))
    colors.update(zip(('shell','shade','plume','trim'),PRIVATE[i].split()))
    assert len(set(colors.values()))==len(SURFACE)
    return colors
def file(i,j):return f'hca_{i:02d}_{j:02d}.tri'
def project(i):return PROOF/f'Pose{i:02d}.json'
@lru_cache(None)
def catalog():
    path=ART/'HighcourtCatalog.z'
    return json.loads(zlib.decompress(path.read_bytes())) if path.is_file() else None
def look(i):
    # A prior draft in Saved must not replace the indexed source.
    official=catalog()
    if official is not None:return official[i]
    return json.loads(project(i).read_text('utf-8'))
def natural_size(t):
    if t in (31,32,33,34,35):return 1.82
    if t in (5,11,21,30):return 1.18
    return 1.
# Clearance groups. 1 left, 2 right, 4 crown, 8 rear. Combinations are
# intentional for spars which sweep through more than one region.
def flank(s):return 1 if s<0 else 2
CROWN=4
AFT=8
FOLD=15
def joint_key(seq):
    q=tuple(round(float(x),5) for x in seq)
    assert len(q) in (0,3,6)
    return q+(0.,)*(6-len(q))
