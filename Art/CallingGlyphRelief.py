"""From CallingArts.tsv and the 69 original drawings to the Blender engraver.
Run this, then Art/CallingGlyphStudio.py in Blender, then this with --check.
"""
import argparse,json,math,sys
sys.dont_write_bytecode=True
import CallingGlyphs as G
from CallingPins import plates,QA,MODELS
from CallingMarks import BRASS,BODY,SHADE,IVORY,WHITE
DATA=QA/'GlyphRelief.json'
MOVING=(255,53,92)

def section(form):
    # Cylindrical coordinates keep teeth, guide rails and cabochons on the
    # same 17–24cm bearing. Fraction of one sector × radius in centimeters.
    count,width=[
        (6,.90),(3,.95),(4,.80),(2,.93),(5,.96),(3,.77),
        (4,.96),(3,.94),(8,.87),(4,.75),(3,.98),(5,.90),
        (2,.84),(4,.96),(2,.95),(6,.84),(4,.94),(7,.92)
    ][form]
    step=2*math.pi/count
    layers=[]
    for j in range(count):
        def pt(f,r):
            a=(j+f)*step
            return 64+4*r*math.sin(a),64-4*r*math.cos(a)
        def shape(c,pairs,edge=.4):
            layers.append((c,[pt(f,r) for f,r in pairs],edge))
        def strip(c,a,b,r,s,edge=.4):
            n=max(2,math.ceil((b-a)*step/.18))
            row=[a+(b-a)*u/n for u in range(n+1)]
            shape(c,[(f,s)for f in row]+[(f,r)for f in reversed(row)],edge)
        def gem(c,x,y,w,h,edge=.45):
            shape(c,[(x-w,y),(x,y+h),(x+w,y),(x,y-h)],edge)
        def bead(c,x,y,r,edge=.45):
            layers.append((c,G.circle(*pt(x,y),r*4,12),edge))
        a=width*.5
        strip(SHADE,-a,a,18.2,20.35)
        strip(BRASS,-a,a,18.05,18.83)
        strip(WHITE,-a+.015,a-.015,19.1,19.7)
        if form==0: # Volley • parallel rounds in an open comb
            for d in (-.21,0,.21):
                top=23.9 if d==0 else 22.2
                shape(BRASS,[(d-.071,19.75),(d-.071,top-1),(d,top),(d+.071,top-1),(d+.071,19.75)])
                strip(IVORY,d-.046,d+.046,20.3,top-.75)
        elif form==1: # Bombard • bridging detonator shields
            strip(BODY,-.23,.23,20,22.15)
            strip(BRASS,-.21,.21,21.46,22.46)
            for d in (-.30,.30):
                gem(BRASS,d,20.4,.061,2.7)
                bead(WHITE,d,20.4,.79)
            shape(IVORY,[(-.086,21.5),(0,23.98),(.086,21.5)])
        elif form==2: # Evade • double arrow, open flank
            for offset in (0,.16):
                shape(BRASS if offset==0 else IVORY,[(-.14+offset,17.4),(-.015+offset,20.2),(-.14+offset,23.45),(-.006+offset,23.45),(.102+offset,20.2),(-.006+offset,17.4)])
        elif form==3: # Tether • links and lit coupling
            for d in (-.305,.305):
                strip(BRASS,d-.086,d+.086,20.25,21.75)
                for sign in (-1,1):bead(IVORY,d+sign*.093,20.25,1.52)
            strip(BODY,-.16,.16,20.12,21.25)
            bead(BRASS,0,20.5,3.38)
            bead(WHITE,0,20.5,2.02)
        elif form==4: # Ward • sheltering arch and descending shield
            shape(BRASS,[(-.312,21.65),(-.23,23.26),(0,23.8),(.23,23.26),(.312,21.65),(.112,18.9),(0,17.4),(-.112,18.9)])
            shape(BODY,[(-.207,21.75),(0,22.9),(.207,21.75),(0,18.18)])
            strip(WHITE,-.088,.088,20.35,21.34)
        elif form==5: # Summon • claw and pearl
            for sign in (-1,1):
                shape(IVORY,[(sign*.34,18.96),(sign*.26,22.36),(sign*.085,22.67),(sign*.22,20.6)])
            gem(BRASS,0,20.45,.108,3.42)
            bead(WHITE,0,20.62,1.44)
        elif form==6: # Ricochet • angular double mirror
            for k in (-1,1):
                shape(BRASS,[(k*.33,20.15),(k*.29,19.2),(k*.04,22.13),(k*.04,24)])
            bead(WHITE,0,22.65,1.16)
        elif form==7: # Spiral • brake vane
            shape(BRASS,[(-.4,19.55),(-.19,22.84),(.018,24),(.22,23.17),(.42,19.08),(.176,21.1),(-.06,21.8),(-.28,20.27)])
            shape(IVORY,[(-.026,22.38),(.14,22.4),(.32,19.03),(.15,21.42)])
        elif form==8: # Field • serrated fence
            shape(BRASS,[(-.248,19.85),(-.193,21.94),(0,23.55),(.193,21.94),(.248,19.85)])
            gem(WHITE,0,21.39,.135,1.18)
        elif form==9: # Retaliate • hooked reply
            shape(BRASS,[(-.4,19.8),(-.28,22.22),(-.12,23.7),(.22,23.41),(.16,20.48),(.095,22.22),(-.1,22.03)])
            gem(IVORY,-.21,20,.067,1.97)
        elif form==10: # Orbit • staggered satellite
            strip(IVORY,-.33,.22,21.8,22.4)
            bead(BRASS,.22,21.67,2.22)
            bead(WHITE,.22,21.67,1.38)
            bead(BRASS,-.33,22.05,1.19)
        elif form==11: # Blade • chamfered swept edge
            shape(BRASS,[(-.42,19.85),(-.18,23.7),(.05,22.76),(.39,19.5),(.14,20.21),(-.07,20.06)])
            shape(IVORY,[(-.18,23.7),(.05,22.76),(.39,19.5),(.07,21.45)])
        elif form==12: # Gate • concentric keyed arches
            strip(BODY,-.25,.25,20.47,22.16)
            strip(BRASS,-.21,.21,22.04,23)
            for d in (-.28,.28):
                strip(IVORY,d-.036,d+.036,18.75,23)
            gem(WHITE,0,21.25,.049,2.15)
        elif form==13: # Turret • telescope on a rack
            strip(BRASS,-.195,.195,19.8,21.68)
            for k in (-1,1):strip(IVORY,k*.102-.04,k*.102+.04,20.6,23.85)
            bead(WHITE,0,21.3,.96)
        elif form==14: # Recall • retrograde arrow
            strip(BRASS,-.13,.3,21.28,22.59)
            shape(IVORY,[(-.25,22.02),(-.107,23.87),(-.157,21.9),(-.088,19.5)])
            for d in (.34,.39):strip(BRASS,d-.015,d+.015,20.45,22.17)
        elif form==15: # Mines • armed sockets
            bead(BRASS,0,21,2.8)
            bead(BODY,0,21,1.97)
            gem(WHITE,0,21,.056,1.31)
            for d in (-.25,.25):strip(IVORY,d-.041,d+.041,19.6,21.32)
        elif form==16: # Trap • jaws and pressure plate
            for k in (-1,1):
                shape(BRASS,[(k*.36,19.78),(k*.21,23.66),(k*.043,21.55),(k*.166,22.12),(k*.254,19.63)])
            strip(IVORY,-.107,.107,19.3,20.51)
        elif form==17: # Shatter • shoulder-cut crystal spear
            gem(BRASS,0,20.75,.24,3.25)
            shape(IVORY,[(0,24),(.24,20.75),(0,17.5)])
            gem(WHITE,-.32,21,.058,.99)
    return layers

def ordered():
    # Keep exported indices in sync with the native form enum, while drafting by name.
    import re
    header=(G.ROOT/'Source/Flux/VocationArts.h').read_text(encoding='utf8')
    order=re.search(r'enum class EForm:int\s*\{([^}]+)\}',header)[1].replace(' ','').split(',')[:-1]
    assert set(order)==set(G.FORMS) and len(order)==18
    return order

def make():
    data=[]
    def emit(key,title,layers,palette,scale):
        pieces=plates(key,palette,layers=layers,scale=scale)
        for verts,faces in pieces:
            for j,(x,y,z) in enumerate(verts):
                verts[j]=(round((x-.838)*5.38,4),y,z)
        tris=sum(len(t)for v,t in pieces)
        assert 24<tris<5400,(key,title,tris)
        data.append(dict(name=title,key=key,palette=palette,plates=pieces))
    for i,row in enumerate(G.roster()):
        layers=G.art(i)
        peak=max(math.hypot(x-64,y-64)for c,points,e in layers for x,y in points)
        scale=min(.27,15.68/peak)
        palette=[(min(r,251),g,b)for r,g,b in G.palette(G.TINT[row['tone']])]
        palette[WHITE]=MOVING
        # Two glass alignment points glow even on the monochromatic cuts.
        for sign in (-1,1):
            u=64+sign*16.26/scale
            layers.append((WHITE,G.circle(u,64,.72/scale,10),0))
        emit(f'glyph_{i:02}',row['name'],layers,palette,scale)
    for i,name in enumerate(ordered()):
        palette=[(min(r,251),g,b)for r,g,b in G.palette('68adc1')]
        palette[SHADE]=(62,88,118)
        palette[BODY]=(86,125,157)
        palette[BRASS]=(248,172,68)
        palette[WHITE]=MOVING
        emit(f'glyph_r{i:02}',name,section(G.FORMS.index(name)),palette,.25)
    QA.mkdir(parents=True,exist_ok=True)
    DATA.write_text(json.dumps(data,separators=(',',':')),encoding='utf8')
    print('Casting masters ready',len(data),sum(len(t)for row in data for v,t in row['plates']),'triangles')

def audit():
    import numpy as np,re
    import CallingActorsCheck as check
    native=G.ROOT/'Source/Flux'
    table=(native/'VocationArts.inl').read_text(encoding='utf8')
    entries=re.findall(r'Power\("([^"]+)",\s*"[^"]*",\s*"([^"]+)",\s*F::(\w+),T::(\w+)',table)
    assert entries==[(r['name'],r['motif'],r['form'],r['tone'])for r in G.roster()], 'power order or identity'
    header=(native/'VocationArts.h').read_text(encoding='utf8')
    names=re.search(r'enum class ETone:int\s*\{([^}]+)\}',header)[1].replace(' ','').split(',')[:-1]
    array=(native/'CallingGlyphs.cpp').read_text(encoding='utf8').split('FColor Tones[]=',1)[1].split(';',1)[0]
    cues=[bytes(map(int,rgb)).hex()for rgb in re.findall(r'\{([0-9]+),([0-9]+),([0-9]+)\}',array)]
    assert cues==[G.TINT[k]for k in names], 'runtime lamp and atlas palette'
    unique=set()
    def scan(key,ring):
        path=MODELS/(key+'.tri')
        v,lit=check.read(path)
        assert lit and path.read_bytes() not in unique,key
        unique.add(path.read_bytes())
        assert np.max(abs(v[:,0]))<1.
        r=np.hypot(v[:,1],v[:,2])
        if ring:
            assert 16.9<r.min() and 22.5<r.max()<24.2,(key,r.min(),r.max())
        else:
            assert 16<r.max()<17.1 and r.min()<9,(key,r.min(),r.max())
        return len(v)//3
    centers=[scan(f'glyph_{i:02}',False)for i in range(288)]
    rings=[scan(f'glyph_r{i:02}',True)for i in range(18)]
    styles=ordered()
    totals=[centers[i]+rings[styles.index(row['form'])]for i,row in enumerate(G.roster())]
    assert len(unique)==306 and max(totals)<5600
    print('Glyphs PASS | 288 centers, 18 apertures, 306 unique lit meshes |',min(totals),'..',max(totals),'triangles per pose |',sum(centers+rings),'faces total')
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--check',action='store_true')
    if cli.parse_args().check:audit()
    else:make()
