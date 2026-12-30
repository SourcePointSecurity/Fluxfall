"""Fluxfall class insignia. Original vector plates, bevels and enamel.

Run python Art/CallingMarks.py to regenerate the RGBA runtime atlas, source
SVG, and a controller-size proof under Saved/Release13/Insignia. --check
does a deterministic pixel comparison. --pins writes outlines for the
optional high relief Blender pins. Dependencies PIL, numpy, opencv-python.
"""
from __future__ import annotations
import argparse, math, re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ATLAS = ROOT / 'Content/Portraits/CallingMarks.png'
PROOFS = ROOT / 'Saved/Release13/Insignia'
OUTLINES = Path(__file__).with_suffix('.svg')
ROWS, COLS = 8, 12
CELL = 192
SIZE, GRID = 256, 128
# Ordered from deepest steel through the bright hand-ground edge.
INK, DEEP, SHADE, BODY, LIGHT, BRASS, IVORY, WHITE = range(1, 9)
KEYS = ('Gunner','Medic','Arcanist','Paladin','Sorcerer','Fighter','Rogue',
        'Berserker','Warlock','Necromancer','Ranger','Engineer','Gunslinger',
        'Druid','Monk','Bard','Chronomancer','Beastmaster','Duelist',
        'Stormcaller','Pyromancer','Cryomancer','Demolitionist')
from CallingAtelier import EXTENDED, engrave
KEYS += EXTENDED

def roster():
    header = (ROOT / 'Source/Flux/VocationRules.h').read_text(encoding='utf-8')
    roles = re.findall(r'\{"([^"]+)".+?0x([0-9a-fA-F]{6})', header)
    if tuple(n for n, _ in roles) != KEYS:
        raise ValueError('Roster changed. Review the class art before updating the atlas.')
    return roles

def palette(role):
    rgb = bytes.fromhex(role)
    def mix(dest, k):
        return tuple(round(a+(b-a)*k) for a,b in zip(rgb,dest))
    navy, milk = (8,16,29), (249,253,255)
    return [(0,0,0),navy,mix(navy,.81),mix(navy,.43),tuple(rgb),mix(milk,.55),
            (255,193,90),(255,238,199),milk]

def points(d):
    """Absolute SVG line/quad/cubic commands. Interior cutouts use another plate."""
    if not isinstance(d, str):
        return list(d)
    tokens = iter(re.findall(r'[MLQCZ]|-?(?:\d*\.)?\d+', d))
    out = []
    def point():
        return float(next(tokens)),float(next(tokens))
    for op in tokens:
        if op == 'Z':
            break
        if op in ['M','L']:
            out.append(point())
            continue
        if op not in ['Q','C']:
            out.append((float(op),float(next(tokens))))
            continue
        p, q = out[-1], point()
        r, s = point(), point() if op == 'C' else None
        for j in range(1,21):
            t = j/20
            a = 1-t
            if s is not None:
                out.append(tuple(a**3*x+3*a*a*t*y+3*a*t*t*z+t**3*w
                                 for x,y,z,w in zip(p,q,r,s)))
            else:
                out.append(tuple(a*a*x+2*a*t*y+t*t*z for x,y,z in zip(p,q,r)))
    assert len(out) >= 3
    return out

def spin(shape, degrees, x=64, y=64):
    ct,st = math.cos(math.radians(degrees)),math.sin(math.radians(degrees))
    return [(x+(i-x)*ct-(j-y)*st,y+(i-x)*st+(j-y)*ct) for i,j in points(shape)]

def circle(x,y,r,n=64):
    return [spin([(x,y-r)],360*i/n,x,y)[0] for i in range(n)]

def star(x,y,r,r2,count,angle=0):
    return [spin([(x,y-(r2 if i%2 else r))],angle+180*i/count,x,y)[0]
            for i in range(count*2)]

def art(name):
    layers = []
    def p(color,d,edge=2.25,angle=0):
        layers.append((color,spin(d,angle) if angle else points(d),edge))
    def pair(color,d,edge=2.25):
        p(color,d,edge)
        p(color,[(128-x,y) for x,y in points(d)],edge)
    def disc(color,x,y,r,edge=2.25):
        p(color,circle(x,y,r),edge)
    def gem(x,y,w,h):
        p(BRASS,[(x,y-h),(x+w,y),(x,y+h),(x-w,y)],1.85)
        p(IVORY,[(x,y-h+2),(x,y+h-4),(x-w+1,y)],0)
    if name == 'Gunner':
        # Three necked casings inside the recoil chevron.
        pair(BODY,'M9 39 39 54 39 83 15 70')
        pair(SHADE,'M17 76 62 99 62 118 23 96')
        pair(LIGHT,'M18 78 62 100 62 105 20 84',0)
        for x,y in [(39,25),(89,25),(64,10)]:
            p(IVORY,[(x,y),(x+8,y+16),(x+8,y+27),(x-8,y+27),(x-8,y+16)])
            p(BODY,[(x-8,y+24),(x+8,y+24),(x+11,y+31),(x+11,82 if x!=64 else 94),
                    (x-11,82 if x!=64 else 94),(x-11,y+31)])
            p(SHADE,[(x+2,y+26),(x+7,y+26),(x+9,y+32),(x+9,80 if x!=64 else 92),
                     (x+2,80 if x!=64 else 92)],0)
            z = 76 if x!=64 else 89
            p(BRASS,[(x-12,z-3),(x+12,z-3),(x+12,z+5),(x-12,z+5)],1.9)
    elif name == 'Medic':
        p(BODY,'M45 12 83 12 83 43 116 43 116 81 83 81 83 115 45 115 45 81 12 81 12 43 45 43')
        p(SHADE,'M64 14 81 14 81 45 114 45 114 79 81 79 81 113 64 113',0)
        p(LIGHT,'M47 14 64 14 49 30 49 47 15 47 15 45 47 45',0)
        p(INK,'M12 57 36 57 45 38 58 63 73 23 91 57 116 57 116 73 81 73 75 61 59 103 44 75 43 76 12 76',0)
        p(IVORY,'M10 62 39 62 45 49 59 75 73 35 88 62 118 62 118 69 84 69 74 50 59 92 45 64 41 71 10 71',0)
    elif name == 'Arcanist':
        p(SHADE,'M8 49 Q34 47 64 65 Q94 47 120 49 L115 101 Q91 98 64 116 Q37 98 13 101')
        pair(LIGHT,'M18 38 Q44 39 64 62 L64 107 Q44 88 23 88')
        pair(BODY,'M26 59 Q45 63 61 79 L61 99 Q47 89 26 86',0)
        p(BRASS,'M56 72 64 78 72 72 72 107 64 115 56 107',1.7)
        p(IVORY,'M64 8 74 30 93 38 74 47 64 70 54 47 35 38 54 30')
        gem(64,38,6,11)
        pair(BODY,'M27 12 42 22 34 30 22 27',1.6)
    elif name == 'Paladin':
        p(BODY,'M12 30 43 30 64 13 85 30 116 30 Q116 88 64 119 Q12 88 12 30')
        p(DEEP,'M23 39 47 39 64 26 81 39 105 39 Q100 83 64 106 Q28 83 23 39',1.6)
        pair(SHADE,'M28 45 49 45 57 40 57 92 Q35 75 28 45',0)
        p(IVORY,'M64 8 75 26 72 62 91 62 86 72 72 72 72 85 64 96 56 85 56 72 42 72 37 62 56 62 53 26')
        p(BRASS,'M64 13 73 27 70 60 64 60',0)
        gem(64,67,8,9)
    elif name == 'Sorcerer':
        # Orbiting fire, lightning and frost.
        for a in (0,120,240):
            p(BODY,'M63 12 Q100 12 116 51 Q93 31 71 39 Q59 44 54 56 Q39 35 63 12',2.1,a)
            p(SHADE,'M61 27 Q82 15 109 44 Q87 29 67 39 L54 50 Q50 37 61 27',0,a)
            p(LIGHT,'M58 21 Q76 5 95 23 Q83 18 67 24 L57 37',0,a)
        gem(64,64,18,24)
        p(WHITE,star(64,64,10,4,4),0)
    elif name == 'Fighter':
        p(SHADE,'M25 55 94 45 102 68 89 94 44 105 25 78')
        p(BODY,'M38 91 90 84 97 105 47 117')
        p(IVORY,'M43 96 91 89 93 95 46 104',0)
        for i,(x,y) in enumerate([(17,34),(36,20),(57,12),(79,17)]):
            p(BODY,[(x,y+6),(x+12,y),(x+19,y+5),(x+24,53+i*2),(x+8,60+i*2)])
            p(LIGHT,[(x+2,y+7),(x+12,y+2),(x+17,y+5),(x+18,y+12),(x+5,y+17)],0)
        p(IVORY,'M105 39 113 60 95 83 84 86 78 70 51 71 Q43 63 48 54 L77 44 88 48')
        p(BRASS,'M110 60 95 80 84 82 79 68 91 68 101 48',0)

    elif name == 'Rogue':
        p(BODY,'M64 9 Q85 15 95 36 L116 84 95 78 96 103 64 117 32 103 33 78 12 84 33 36 Q43 15 64 9')
        pair(SHADE,'M64 12 79 27 91 43 108 78 87 67 64 47',0)
        p(INK,'M64 28 87 51 98 76 88 72 79 92 64 104 49 92 40 72 30 76 41 51',1.7)
        pair(IVORY,'M36 55 61 63 58 71 45 68',0)
        p(BODY,'M64 70 86 78 76 99 64 112 52 99 42 78')
        p(SHADE,'M64 72 84 79 74 98 64 109',0)
        gem(64,22,6,10)
    elif name == 'Berserker':
        pair(BODY,'M30 14 Q26 31 52 31 L54 52 Q25 55 22 84 Q-6 43 30 14')
        pair(LIGHT,'M27 20 Q7 45 21 74 L24 61 Q15 42 27 20',0)
        pair(SHADE,'M45 33 Q22 41 23 63 Q32 51 48 50',0)
        p(BRASS,'M56 42 72 42 72 111 64 119 56 111')
        p(IVORY,'M64 9 77 28 77 56 64 67 51 56 51 28')
        gem(64,42,10,14)
        p(BODY,'M52 70 76 65 76 78 52 83',1.75)
        p(BODY,'M52 89 76 84 76 97 52 102',1.75)
    elif name == 'Warlock':
        pair(BODY,'M11 11 Q20 31 46 33 L64 52 40 64 Q9 53 11 11')
        pair(LIGHT,'M14 22 Q27 39 45 38 L53 46 38 46 Q23 43 14 22',0)
        pair(BODY,'M10 79 Q27 89 42 74 L62 96 51 116 29 97 Q17 96 10 79')
        p(DEEP,'M10 65 Q64 12 118 65 Q64 118 10 65')
        p(IVORY,'M21 65 Q64 25 107 65 Q64 105 21 65',0)
        disc(BODY,64,65,22,1.8)
        p(INK,'M64 43 Q81 65 64 87 Q47 65 64 43',0)
        disc(WHITE,73,56,4,0)
        gem(64,21,9,13)
    elif name == 'Necromancer':
        p(BODY,'M28 95 Q2 76 16 40 L26 59 Q22 24 56 10 L50 29 Q76 30 79 10 Q102 24 98 53 L114 36 Q122 85 94 94')
        p(SHADE,'M22 80 29 67 42 32 51 47 81 21 95 59 106 63 96 88',0)
        p(IVORY,'M64 36 Q98 36 98 68 L91 80 94 92 81 98 78 115 50 115 47 98 34 92 37 80 30 68 Q30 36 64 36')
        p(BRASS,'M64 39 Q96 39 96 65 L88 80 91 90 79 96 76 112 64 112',0)
        pair(INK,'M36 62 59 71 Q53 89 40 80',1)
        p(DEEP,'M64 78 71 92 57 92',0)
        pair(INK,'M56 102 60 100 60 116 56 116',0)
        gem(64,51,6,9)
    elif name == 'Ranger':
        p(BODY,'M18 17 Q76 52 106 107 Q47 82 18 17')
        p(SHADE,'M32 34 Q72 59 98 101 Q60 81 32 34',0)
        p(IVORY,'M17 21 10 13 43 21 Q92 33 106 83 L116 116 102 108 Q79 49 17 21')
        p(INK,'M18 23 105 109 96 106 18 30',.75)
        p(BRASS,'M14 106 95 24 103 32 23 114')
        p(BODY,'M61 21 116 12 107 67 94 46 79 49 83 34')
        p(LIGHT,'M69 22 112 15 86 31',0)
        p(BODY,'M32 79 35 94 51 97 27 118 13 115 10 101')
        p(IVORY,'M14 111 33 93 35 96 16 115',0)
    elif name == 'Engineer':
        gear = []
        for a in range(0,360,45):
            gear += spin([(52,23),(55,11),(73,11),(76,23)],a)
        p(BODY,gear)
        disc(SHADE,64,64,41,0)
        disc(DEEP,64,64,32,2)
        p(IVORY,'M79 16 Q58 22 59 54 L17 89 Q6 111 29 115 L74 70 Q111 74 112 36 L91 51 77 46 74 32 91 14')
        p(BRASS,'M61 55 67 64 28 108 Q18 104 21 94',0)
        disc(INK,28,100,5,0)
    elif name == 'Gunslinger':
        # Fluted wheel, six spent caps and a sheriff's star.
        wheel=[]
        for a in range(0,360,60):
            wheel += spin('M44 20 53 11 75 11 84 20 87 25',a)
        p(BODY,wheel)
        disc(SHADE,64,64,46,0)
        for a in range(0,360,60):
            x,y=spin([(64,28)],a)[0]
            disc(INK,x,y,12,0)
            disc(BRASS,x,y,8,0)
            disc(INK,x,y,4,0)
        p(IVORY,star(64,64,32,17,5,25),2)
        disc(BODY,64,64,8,1.6)
    elif name == 'Druid':
        pair(BODY,'M20 13 Q35 29 35 54 L50 66 44 42 60 61 64 78 64 114 39 118 52 99 50 85 36 72 Q10 71 8 40 L26 55 Q16 39 20 13')
        pair(SHADE,'M14 51 33 62 54 79 62 70 62 104 48 111 55 100 53 84 37 69 Q21 67 14 51',0)
        p(LIGHT,'M64 9 Q97 36 64 60 Q31 36 64 9')
        p(SHADE,'M64 14 Q91 36 64 57',0)
        pair(BODY,'M9 83 Q35 75 42 99 Q15 105 9 83')
        gem(64,90,12,22)
    elif name == 'Monk':
        pair(BODY,'M9 59 Q48 54 64 96 L64 105 Q19 106 9 59')
        pair(SHADE,'M12 66 52 92 60 102 Q21 99 12 66',0)
        pair(BODY,'M27 32 Q54 38 64 69 L64 99 Q26 81 27 32')
        pair(LIGHT,'M29 36 58 72 61 92 Q34 73 29 36',0)
        p(IVORY,'M64 10 Q101 51 64 93 Q27 51 64 10')
        p(BRASS,'M64 30 Q85 52 64 78 Q43 52 64 30',0)
        p(LIGHT,'M28 111 Q64 98 100 111 Q64 125 28 111')
    elif name == 'Bard':
        for x in (47,64,81):
            p(IVORY,[(x-3,40),(x+3,40),(x+3,96),(x-3,96)],1)
        p(BRASS,'M27 35 101 35 101 45 27 45')
        p(BODY,'M29 12 Q-5 22 25 64 Q45 91 64 90 Q83 91 103 64 Q133 22 99 12 L93 23 Q108 27 86 56 L76 74 Q71 82 64 81 Q57 82 52 74 L42 56 Q20 27 35 23')
        # Lower lyre frame.
        p(BODY,'M18 53 Q18 97 52 100 L42 114 86 114 76 100 Q110 97 110 53 L93 68 Q87 88 64 88 Q41 88 35 68')
        pair(LIGHT,'M17 29 Q19 51 32 59 L35 72 Q13 56 17 29',0)
        pair(IVORY,'M29 11 Q50 12 41 30 L29 30 22 19')
        gem(64,98,12,15)

    elif name == 'Chronomancer':
        pair(BODY,'M27 25 Q-7 62 27 102 L26 84 Q11 62 30 44')
        pair(BRASS,'M8 60 22 60 28 64 22 68 8 68',1.2)
        p(BODY,'M30 21 98 21 Q98 48 75 64 Q98 80 98 107 L30 107 Q30 80 53 64 Q30 48 30 21')
        p(DEEP,'M39 29 89 29 Q86 48 66 64 Q86 80 89 99 L39 99 Q42 80 62 64 Q42 48 39 29',0)
        p(IVORY,'M45 37 83 37 Q77 51 65 57 L65 83 85 98 43 98 63 83 63 57 Q51 51 45 37',0)
        p(BRASS,'M24 12 104 12 99 24 29 24')
        p(BRASS,'M29 104 99 104 104 116 24 116')
    elif name == 'Beastmaster':
        p(BODY,'M33 12 65 30 91 20 88 44 99 52 101 62 118 71 109 90 84 90 99 103 78 107 59 98 42 118 39 98 13 106 28 79 9 81 24 54 12 50 36 37')
        p(SHADE,'M36 16 64 33 48 50 37 70 31 82 17 80 34 58 23 56 42 42',0)
        p(DEEP,'M87 24 81 44 69 39',0)
        p(IVORY,'M57 52 82 49 97 66 113 74 108 86 78 85 92 100 73 100 59 88 42 99 51 77 38 79')
        p(INK,'M61 53 87 55 92 65 85 73',0)
        p(BRASS,'M74 57 88 59 86 64',0)
        p(INK,'M102 65 117 72 110 82 103 78',0)
        p(WHITE,'M87 86 100 87 96 96',1.3)
    elif name == 'Duelist':
        p(BODY,'M11 83 Q7 30 63 18 L51 9 87 16 60 38 62 29 Q24 36 11 83')
        p(BODY,'M45 109 Q94 108 104 62 L97 64 115 42 116 73 111 67 Q99 115 45 109')
        p(IVORY,'M33 79 86 27 117 10 100 41 48 93')
        p(BRASS,'M41 84 112 15 98 40 48 91',0)
        p(BODY,'M11 99 40 70 57 89 28 116 17 117 11 110')
        p(IVORY,'M23 56 Q32 53 42 66 L62 86 Q77 101 69 108 Q57 116 44 117 L31 110 Q48 114 56 102 L24 71 13 73')
        gem(40,83,9,10)
    elif name == 'Stormcaller':
        p(BODY,'M30 78 Q2 76 11 50 Q14 38 30 37 Q42 5 69 13 Q85 16 92 35 Q120 35 118 59 Q116 77 99 78')
        p(SHADE,'M14 53 Q18 44 33 44 Q49 53 61 42 Q70 36 78 41 Q105 34 115 52 Q105 78 97 71 L32 73 Q13 72 14 53',0)
        p(LIGHT,'M31 45 Q43 5 71 17 Q49 18 43 44',0)
        p(IVORY,'M56 38 91 38 72 65 96 65 42 119 55 83 33 83')
        p(BRASS,'M88 69 49 111 65 71 48 71 77 43 67 69',0)
        pair(BODY,'M17 86 32 86 22 102 12 102',1.5)
    elif name == 'Pyromancer':
        p(BODY,'M64 8 Q99 26 89 57 Q103 49 102 34 C133 80 91 116 65 116 Q12 112 14 59 Q22 68 34 68 Q21 44 46 28 Q41 49 51 54 Q72 37 64 8')
        p(SHADE,'M69 15 Q93 34 83 63 Q104 56 103 47 Q122 92 74 113 Q35 117 22 79 Q40 92 53 77',0)
        p(IVORY,'M65 44 Q85 61 73 83 Q88 79 90 65 Q103 95 66 118 Q30 101 40 65 Q46 77 52 78 Q68 62 65 44')
        p(BRASS,'M64 80 Q77 93 68 101 Q77 101 79 97 Q79 109 66 116 Q46 102 54 88 L58 97 Q66 89 64 80',0)
    elif name == 'Cryomancer':
        for a in range(0,360,60):
            p(BODY,'M64 8 71 17 71 29 82 22 80 36 71 42 71 65 57 65 57 42 48 36 46 22 57 29 57 17',1.65,a)
            p(LIGHT,'M64 12 64 64 59 64 59 40 50 34 49 26 59 32 59 18',0,a)
        p(IVORY,circle(64,64,24,6))
        p(SHADE,circle(64,64,15,6),1.5)
        p(WHITE,star(64,64,13,5,4),0)
    elif name == 'Demolitionist':
        p(IVORY,'M73 43 Q73 20 93 24 L90 33 Q82 31 81 48',1.8)
        p(BRASS,star(96,30,22,10,8,10),1.65)
        disc(IVORY,96,30,7,0)
        p(BODY,'M49 46 57 29 85 42 77 61')
        disc(BODY,53,76,41)
        p(SHADE,'M76 45 Q94 54 92 79 Q89 116 50 115 Q35 114 24 102 Q70 115 80 76 Q84 57 76 45',0)
        p(LIGHT,'M20 76 Q21 48 51 43 L37 54 Q27 64 26 75',0)
        p(IVORY,'M42 55 70 55 59 71 75 71 43 102 48 81 33 81')
    elif name in EXTENDED:
        return engrave(name,points,spin,circle,star)
    else:
        raise KeyError(name)
    return layers

def make_tile(layers, colors):
    """Shade material plates in the image plane at 3x final sampling."""
    import numpy as np
    import cv2
    from PIL import Image
    n = SIZE*3
    s = n//GRID
    plate = np.zeros((n,n),np.uint8)
    for material, outline, edge in layers:
        poly = np.rint(np.asarray(outline)*s).astype(np.int32)
        if edge > 0:
            cv2.polylines(plate,[poly],True,INK,round(2*s*edge))
        cv2.fillPoly(plate,[poly],material)
    embossed = np.zeros_like(plate,dtype=np.float32)
    for kind in range(2,len(colors)):
        dist = cv2.distanceTransform((plate==kind).astype(np.uint8),cv2.DIST_L2,5)
        embossed += np.minimum(dist,2.0*s)
    bevel = cv2.GaussianBlur(embossed,(0,0),s*.34)
    dx = cv2.Sobel(bevel,cv2.CV_32F,1,0,scale=.125)
    dy = cv2.Sobel(bevel,cv2.CV_32F,0,1,scale=.125)
    light = np.clip(dx*.65+dy*.87,-1,1)
    shade = np.clip(dx*.33-dy*.6,-1,1)
    y,x = np.mgrid[:n,:n].astype('float32')/n
    shift = y+x*.22
    gloss = np.exp(-((shift-.53)/.056)**2)*.085
    illumination = .86+.20*(1-y)+gloss+.055*np.cos(shift*11)
    rgb = np.asarray(colors,dtype=np.float32)[plate]
    rgb *= (illumination+.25*light+.07*shade)[:,:,None]
    rgb += (.65*np.maximum(0,light-.23)*140)[:,:,None]
    rgb += (.17*np.maximum(0,-light-.68)*150)[:,:,None]
    rgb[plate==INK] = colors[INK]
    # The base is a shallow cold-metal edge. Keep the surrounding PNG clear.
    extrude = np.roll(plate,s*2,axis=0)
    extrude[:s*2] = 0
    inside = (plate>0)|(extrude>0)
    rgb[(plate==0)&inside] = (13,21,32)
    rgba = np.concatenate([rgb.clip(0,255),inside[:,:,None]*np.float32(255)],axis=2)
    # Downsample premultiplied, restore straight alpha for the HUD renderer.
    rgba[~inside] = 0
    rgba = cv2.resize(rgba,(SIZE,SIZE),interpolation=cv2.INTER_AREA)
    rgba[:,:,:3] *= 255/np.maximum(1,rgba[:,:,3:])
    return Image.fromarray(np.rint(rgba).clip(0,255).astype('uint8'))

def bake(check,pins):
    import json
    import numpy as np
    from PIL import Image, ImageDraw, ImageFont
    atlas = Image.new('RGBA',(CELL*COLS,CELL*ROWS))
    p = Image.new('RGB',(COLS*205,ROWS*209),(9,18,30))
    brush = ImageDraw.Draw(p)
    font = ImageFont.truetype('arialbd.ttf',16) if Path('C:/Windows/Fonts/arialbd.ttf').is_file() else ImageFont.load_default()
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{CELL*COLS}" height="{CELL*ROWS}" viewBox="0 0 {GRID*COLS} {GRID*ROWS}">']
    data = []
    minis = []
    for i,(name,role) in enumerate(roster()):
        colors = palette(role)
        layers = art(name)
        tile = make_tile(layers,colors).resize((CELL,CELL),Image.Resampling.LANCZOS)
        x,y = i%COLS,i//COLS
        atlas.paste(tile,(x*CELL,y*CELL))
        l,t,r,b = tile.getbbox()
        assert min(l,t,CELL-r,CELL-b) >= 4, (name,'UV bleed',l,t,r,b)
        dark = tuple(v*2 for v in colors[1])
        u,v = x*205+4,y*209+4
        brush.rounded_rectangle((u,v,u+196,v+200),radius=12,fill=dark)
        for span,px,py in [(148,2,5),(40,152,55)]:
            small = tile.resize((span,span),Image.Resampling.LANCZOS)
            p.paste(small,(u+px,v+py),small)
            if span==40:
                a = np.asarray(small,dtype=np.float32)
                alpha = a[:,:,3]/255
                luma = np.mean(a[:,:,:3],axis=2)*alpha
                assert np.sum(luma>116)>105, (name,'contrast')
                assert np.sum(alpha>.75)>275, (name,'coverage')
                assert all(np.mean(np.abs(luma-old))>17 for old in minis),(name,'duplicate')
                minis.append(luma)
        brush.text((u+9,v+167),f'{i:02}   {name}',fill='#'+role,font=font)
        data.append(dict(name=name,palette=colors,layers=layers))
        svg.append(f'<g transform="translate({x*GRID} {y*GRID})" id="{name}">')
        for material,outline,edge in layers:
            coords=' '.join(f'{a:.3f},{b:.3f}' for a,b in outline)
            svg.append(f'<polygon fill="#{bytes(colors[material]).hex()}" stroke="#08101d" stroke-width="{2*edge:g}" stroke-linejoin="round" paint-order="stroke" points="{coords}"/>')
        svg.append('</g>')
    svg.append('</svg>')
    source = '\n'.join(svg)+'\n'
    assert len(data)==ROWS*COLS==96
    if check:
        with Image.open(ATLAS) as baked:
            assert baked.mode=='RGBA' and baked.size==atlas.size and baked.tobytes()==atlas.tobytes()
        assert OUTLINES.read_text(encoding='utf-8') == source
    else:
        ATLAS.parent.mkdir(parents=True,exist_ok=True)
        atlas.save(ATLAS,optimize=True)
        OUTLINES.write_text(source,encoding='utf-8',newline='\n')
    PROOFS.mkdir(parents=True,exist_ok=True)
    p.save(PROOFS/'CallingMarks-proof.png')
    if pins:
        (PROOFS/'PlateData.json').write_text(json.dumps(data,separators=(',',':')),encoding='utf-8')
    print('CallingMarks OK | 96 distinct role silhouettes | 40px readability | guard margins |',atlas.size)

if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--check',action='store_true')
    cli.add_argument('--pins',action='store_true')
    options = cli.parse_args()
    bake(options.check,options.pins)

