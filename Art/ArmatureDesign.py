"""Shared measurements and tooling colours. Emit the immutable native tables."""
from dataclasses import dataclass
import sys
from ArmatureSpec import *

# Pivot, contact, head radius, extension, opening angle, presentation scale,
# base tooth count, underlying tooling die. World geometry in centimetres.
BASE=(
 (15.3,48.7,4.9, 4.2,46.,.735, 5,7), # silk leaves fan about a common pin
 (25.1,62.8,6.4, 3.8,26.,.746, 4,5), # opposing shear blades
 (32.5,70.5,6.1, 9.1,26.,.676,11,6), # helix and reversing collar
 (41.9,86.4,9.6, 4.6,28.,.607, 6,5), # loose links drive the iron weight
 (16.2,45.2,4.4, 4.9,74.,.859, 4,7), # elbow pivot, punch and counterweight
 (33.1,48.3,15., 3.6,32.,.783,15,6), # paired reef saws
 (65.7,99.2,5.4,11.1,21.,.566, 4,5), # spreading prongs on a sliding shaft
 (14.7,37.7,3.7, 4.3,32.,.912, 4,7), # linked proximal and distal knuckles
 (50.4,79.1,9.1, 4.2,26.,.646, 6,5), # bell, clapper, two strikers
 (39.6,61.1,7.2, 5.7,36.,.741, 6,6), # rock splitters around a sprung beak
 (22.1,45.6,7.8, 5.9,24.,.843, 5,6), # jaws and lead screw
 (21.6,91.2,7.4,13.6,52.,.618, 8,7),# foil and armillary guard
    (24.8, 53.5, 7.1, 11.4, 35.0, 0.79, 6, 6),
    (45.0, 73.4, 6.8, 5.1, 20.0, 0.645, 4, 5),
    (64.1, 93.5, 7.9, 6.7, 38.0, 0.595, 5, 6),
    (37.5, 65.7, 5.1, 4.8, 54.0, 0.714, 6, 7),
    (16.8, 42.1, 5.2, 4.9, 39.0, 0.9, 5, 7),
    (55.1, 84.0, 6.3, 4.3, 57.0, 0.624, 5, 5))

# Tips are individual cuts. Four common metal processes can each carry a
# different lower edge, counterweight or hub rather than sharing one mesh.
TIP=(
 (45,47,49,44,48,52,50,46,53,49,51,54),
 (59,57,65,61,66,59,64,68,64,70,66,72),
 (65,68,62,70,71,66,72,69,73,70,74,77),
 (80,84,82,89,83,87,88,91,90,94,92,96),
 (43,45,40,46,47,42,45,49,47,52,49,53),
 (45,47,43,48,47,51,49,46,51,49,54,52),
 (94,91,96,99,98,101,95,102,104,99,106,108),
 (36,35,38,34,37,40,35,39,41,37,43,42),
 (75,72,80,76,79,77,82,81,85,80,86,84),
 (55,59,57,62,63,65,59,64,62,69,63,67),
 (44,40,47,43,48,44,41,49,46,50,47,52),
 (86,89,84,92,87,94,89,96,97,91,99,102),
    (50, 47, 52, 54, 49, 53, 55, 51, 57, 55, 59, 61),
    (72, 68, 69, 73, 74, 76, 71, 79, 77, 82, 75, 80),
    (89, 93, 84, 94, 95, 91, 96, 97, 92, 103, 100, 107),
    (62, 63, 58, 66, 69, 65, 67, 64, 71, 66, 73, 74),
    (40, 37, 41, 38, 43, 44, 39, 41, 45, 43, 48, 46),
    (82, 76, 83, 78, 85, 80, 89, 88, 84, 92, 93, 87))

# Every family has its own enamel, folded edge, trim and powered shade.
METAL=(
 '0c2231 165568 27a99c 93dcbf c4f5da ffe6a3 59ffe7',
 '251a2c 6e2949 b63756 ed7c92 fce4d6 e9b666 ff779f',
 '20181b 583033 b85131 de8841 f1ceb4 cda469 ff974b',
 '131827 393455 51499c 9295dc e5eaff e19b57 b694ff',
 '121f31 173467 215fbd 6296e8 d8e7fc e9b96b 6ccaff',
 '281919 672a25 be4431 eb744f f9d2b7 eaaa55 ff694a',
 '112337 1b486b 237eaa 57cbd3 dcfcfa f4bb55 62fff4',
 '16211e 314434 5b7142 a8bc66 efecd1 e2b967 b2fc71',
 '211c22 613823 9e5c29 da874a ffdfb4 f2bc60 ffc64f',
 '1e1520 502231 953532 cf5735 f4c89d dfa356 ff7656',
 '231d32 3d2d5e 784fa1 c0a0e2 e9def4 e2a35d f3a8ff',
 '0f1e36 1e3560 34578f 7ea9e2 dbf3ff ddb25b 7bdcff',
    '211912 652b17 c5481c ff9459 f9dfbd f2cc6b ffd877',
    '101e21 224950 378778 7cad77 e5ffcb fac06c d7ff89',
    '171e2d 313353 39579c 7499c2 e3f9ff e39844 ff8a40',
    '1b142c 2c295f 5245bd d181ea fceefa efc474 fac0ff',
    '172031 1a566b 287ba4 77cfda e9fff7 e4a345 7bfcff',
    '231622 452239 87214b b25068 f9dcca bfac78 ffa479')
KEYS=('matt','strap','iron','shade','shell','band','blade','light','gold','signal')
BASE_INK=tuple(tuple(bytes.fromhex(c)) for c in '101524 21283b 3b4759 19365f 3473ad 98b5d0 c9d6e1 f4faff dda854 59eaff'.split())
CODE=dict(zip(KEYS,BASE_INK))
def mix(a,b,x):return tuple(round(j+(k-j)*x) for j,k in zip(a,b))
def pigments(i):
    family=i//12;style=i%12
    base,deep,coat,fold,edge,trim,signal=(tuple(bytes.fromhex(c)) for c in METAL[family].split())
    black=(6,13,21);silver=(218,233,242);white=(249,252,255)
    tint=((34,104,172),(175,57,42),(31,155,122),(104,67,161))[style%4]
    grade=style//4
    return dict(zip(KEYS,(mix(base,black,.48),mix(base,silver,.06),mix(base,silver,.24+grade*.05),
        mix(deep,tint,.14),mix(coat,tint,.225),mix(fold,tint,.118),mix(edge,silver,.27),
        mix(white,edge,.21),mix(trim,white,.11*grade),mix(signal,white,(style%4)*.052))))
@dataclass(frozen=True)
class Spec:
    ID:int
    Family:int
    Style:int
    Pole:float
    Tip:float
    Width:float
    Stroke:float
    Arc:float
    Scale:float
    Work:int
    Links:int
    Die:int
    @property
    def finish(self):return self.Style%4
    @property
    def rank(self):return self.Style//4
    @property
    def pivot(self):return (self.Pole,0.,0.)
    @property
    def span(self):return self.Tip-self.Pole
    @property
    def name(self):return title(self.ID)

def sizes(i):
    k,j=divmod(i,12);grade=j//4
    pole,mean,width,stroke,arc,scale,work,die=BASE[k]
    tip=TIP[k][j]
    pole=round(pole+(tip-mean)*(.53 if k in (2,3,6,8,11) else .37)+(j%4-1.5)*.35,2)
    if k==5:width=tip-pole
    else:width*=1.+.054*(j%4-1.5)+.035*grade
    stroke*=1.+.051*(j%4-1.5)+.058*grade
    arc=arc*(1.+.031*(j%4-1.5))+.45*grade
    scale=scale*(mean/tip)**.42
    work=work+grade+(0,2,1,3)[j%4]
    links=(5+2*((j+grade)%3),2,3,5+(j+2*grade)%3,3,2,4,6,4,3,3,4,3, 5, 3, 5, 4, 3)[k]
    return Spec(i,k,j,pole,tip,round(width,3),round(stroke,3),round(arc,3),round(scale,5),work,links,die)
SPECS=tuple(map(sizes,range(COUNT)))

def tables():
    dims=['// Generated by Art/ArmatureDesign.py. IDs 144 through 359.']
    inks=['// Generated by Art/ArmatureDesign.py. Receiver-local enamel and blade swatches.']
    labels=['// Static display models. Articulated links are loaded at first draw.']
    for s in SPECS:
        dims.append(' {'+','.join(map(str,(s.Pole,s.Tip,s.Width,s.Stroke,s.Arc,s.Scale,s.Work,s.Links,s.Die)))+'}, // '+str(s.ID+FIRST)+' '+s.name)
        inks.append(' {'+','.join('0x'+bytes(c).hex() for c in pigments(s.ID).values())+'},')
        labels.append(' TEXT("'+finished(s.ID)+'"),')
    return {n+'.inl':'\n'.join(data)+'\n' for n,data in [('ArmatureLayouts',dims),('ArmatureInks',inks),('ArmatureAssets',labels)]}

def audit(write):
    assert len({tuple(pigments(s.ID).values()) for s in SPECS})==COUNT
    assert all(2<=s.Links<=9 and len(set(pigments(s.ID).values()))==10 for s in SPECS)
    assert all(s.Tip>s.Pole+s.Stroke+s.Width*.67 or s.Family==5 for s in SPECS)
    for name,data in tables().items():
        path=SOURCE/name
        if write:path.write_text(data,'utf8',newline='\n')
        assert path.read_text('utf8')==data,name
    print('PASS',COUNT,'detailed rigs,',sum(s.Links for s in SPECS),'moving parts,',sum(2+s.Links for s in SPECS),'meshes.')
if __name__=='__main__':audit('--write' in sys.argv)
