"""Original cast follow-up badges for HUD, class tree and field demos.

Run python -B Art/CastActions.py [--check]. Requires Pillow, numpy and OpenCV.
The runtime index equals FluxArts::EAction. Coordinates are shared with the
other enamel sets, but every export here is specific to a follow-up action.
"""
from __future__ import annotations
import argparse,re,sys
from pathlib import Path
sys.dont_write_bytecode=True
from CallingMarks import (ROOT,PROOFS,GRID,INK,DEEP,SHADE,BODY,LIGHT,BRASS,
                          IVORY,WHITE,points,star,circle,spin,palette,make_tile)
from CallingGlyphs import ribbon,orb

OUT=ROOT/'Content/Portraits/CastActions.png'
SRC=Path(__file__).with_suffix('.svg')
WIDTH,HEIGHT,SIZE=6,5,192
ACTIONS=(
    ('None','000000',''),
    ('Burst','ff8e54','Detonation'),
    ('Fork','ffc754','Split shot'),
    ('Return','f7b073','Return wave'),
    ('Orbit','81e7e1','Twin blades'),
    ('Lance','8cdcff','Piercing beam'),
    ('Pull','c99dff','Pull enemies'),
    ('Repel','ff9ac6','Repel enemies'),
    ('Freeze','85e7ff','Frost'),
    ('Burn','ff7846','Ignition'),
    ('Shock','76b4ff','Voltage'),
    ('Stun','fbd161','Stagger'),
    ('Heal','68edaf','Health'),
    ('Guard','8dcaff','Barrier'),
    ('Ammo','ffb967','Magazine'),
    ('Mana','729fff','Mana'),
    ('Spell','d5a3ff','Spell timers'),
    ('HealCD','68edaf','Heal timer'),
    ('Nova','ff9565','Nova timer'),
    ('Evade','67dfec','Evade timer'),
    ('Hero','ffcf63','Hero timer'),
    ('Pet','96ec91','Pet timer'),
    ('Cape','9a8fff','Cape timer'),
    ('Bond','ffa9da','Bond timer'),
    ('Duet','74ead9','Duet timer'),
)

def contract():
    """Reject atlas reorder mistakes and unmapped events in the native data."""
    header=(ROOT/'Source/Flux/VocationArts.h').read_text(encoding='utf-8-sig')
    powers=(ROOT/'Source/Flux/VocationArts.inl').read_text(encoding='utf-8-sig')
    raw=re.search(r'enum\s+class\s+EAction[^{}]+\{([^}]*)\}',header)
    native=tuple(x.strip() for x in raw[1].split(','))
    assert native==tuple(x[0] for x in ACTIONS)+('Count',),'EAction order changed.'
    effects=re.findall(r'\bE\(\s*B::\w+\s*,\s*S::\w+\s*,\s*A::(\w+)',powers)
    assert len(effects)==288*7 and set(effects)==set(native[1:-1]),(len(effects),set(native)-set(effects))
    return effects

def art(name):
    layers=[]
    def p(c,path,e=2.0,a=0):
        layers.append((c,spin(path,a) if a else points(path),e))
    def pair(c,path,e=2.0):
        p(c,path,e)
        p(c,[(128-u,v) for u,v in points(path)],e)
    def glint(x,y,r,c=WHITE,n=4):
        p(c,star(x,y,r,.4*r,n),1.6)
    def disc(c,x,y,r,e=2.0):
        p(c,circle(x,y,r,48),e)
    def gem(x,y,w,h,c=IVORY):
        p(c,[(x-w,y),(x,y-h),(x+w,y),(x,y+h)],2.1)
        p(BRASS if c==IVORY else SHADE,[(x,y-h+2),(x+w-2,y),(x,y+h-2)],0)
    def cross(x,y,t,r,c=WHITE):
        shape=[(-t,-r),(t,-r),(t,-t),(r,-t),(r,t),(t,t),(t,r),(-t,r),(-t,t),(-r,t),(-r,-t),(-t,-t)]
        p(c,[(x+u,y+v) for u,v in shape],2.15)
    def heart(x,y,k):
        def mask(d):return [(x+k*u,y+k*v) for u,v in points(d)]
        p(BODY,mask('M0 40 C-26 21 -43 4 -43 -14 C-43 -36 -18 -47 0 -27 C18 -47 43 -36 43 -14 C43 4 26 21 0 40'),2.35)
        p(SHADE,mask('M0 35 Q34 8 40 -10 Q28 6 0 11'),0)
        p(LIGHT,mask('M-37 -8 Q-35 -38 -12 -30 Q-25 -26 -28 -13'),0)
        cross(x,y-5*k,7*k,21*k)
    def refresh():
        # An open reverse arrow always announces timer reduction. Cooldown
        # badges use an ivory gauge so their center stays readable uncolored.
        p(IVORY,ribbon(64,64,55,11,-128,129),2.15)
        p(BRASS,ribbon(64,64,53,7,8,126),0)
        p(IVORY,'M14 7 24 20 38 30 51 38 15 48',2.2)
        p(IVORY,'M13 10 21 36 42 35 23 38 16 45',0)
        for a in (145,165):
            p(BRASS,ribbon(64,64,54,11,a-6,a+6),1.4)

    if name=='Burst':
        p(BODY,'M67 8 78 34 106 19 95 48 119 57 96 72 113 100 81 94 69 119 53 95 21 111 33 82 8 68 35 54 17 25 48 36')
        p(SHADE,'M68 14 74 37 106 24 91 50 113 58 91 69 108 95 80 90 68 114 67 79',0)
        p(IVORY,star(63,63,40,23,6,8),2.4)
        disc(DEEP,63,64,17,1.7)
        glint(63,64,13,BODY)
    elif name=='Fork':
        p(SHADE,'M49 116 49 76 25 52 12 64 9 15 58 18 44 32 64 52 84 32 70 18 119 15 116 64 103 52 79 76 79 116')
        pair(BODY,'M52 101 52 74 25 47 15 57 12 18 51 21 39 32 64 57 64 84',0)
        pair(LIGHT,'M13 19 21 20 22 43 16 51',0)
        p(IVORY,'M53 112 53 76 64 65 75 76 75 112',2.05)
        p(BRASS,'M64 68 73 77 73 110 64 110',0)
        gem(64,35,9,12)
    elif name=='Return':
        p(BODY,'M10 49 55 10 55 32 74 32 C102 32 119 49 119 74 C119 100 97 117 71 117 L32 117 32 91 74 91 Q94 90 94 74 Q94 58 74 58 L55 58 55 82')
        p(SHADE,'M32 115 32 105 78 105 C98 105 111 88 116 71 Q117 113 76 115',0)
        p(IVORY,'M13 49 52 15 52 75',0)
        p(BRASS,'M16 49 52 46 52 75',0)
        p(LIGHT,'M55 34 82 34 Q103 36 113 57 Q98 44 80 44 L55 44',0)
        p(IVORY,'M12 91 24 91 24 117 12 117',1.7)
    elif name=='Orbit':
        for a in (0,180):
            p(BODY,'M14 62 Q21 20 61 14 Q96 10 116 47 L85 31 96 54 Q63 23 32 46',2.15,a)
            p(LIGHT,'M18 56 Q31 11 82 19 Q37 21 29 45',0,a)
            p(IVORY,'M89 27 116 47 85 31 96 54 67 31',1.65,a)
            p(BRASS,'M90 32 95 51 80 34',0,a)
        disc(SHADE,64,64,17,2.4)
        gem(64,64,11,14)
    elif name=='Lance':
        p(SHADE,ribbon(65,64,43,11,63,208))
        p(BODY,ribbon(65,64,43,11,-119,34))
        p(BODY,'M9 116 64 41 116 10 86 63',2.65)
        p(SHADE,'M16 111 114 13 85 61',0)
        p(WHITE,'M27 96 60 56 102 24 76 63',1.3)
        p(IVORY,'M9 83 25 60 38 61 21 83',1.8)
        p(IVORY,'M44 118 64 103 66 91 43 107',1.8)
    elif name=='Pull':
        p(SHADE,orb(64,64,22,51),2.2)
        pair(BODY,'M9 50 24 50 24 25 57 64 24 103 24 78 9 78',2.45)
        pair(LIGHT,'M11 53 27 53 27 33 35 51 35 61 11 61',0)
        pair(SHADE,'M11 68 36 68 49 68 27 95 27 75 11 75',0)
        gem(64,64,14,36)
        glint(64,18,9,WHITE)
        glint(64,110,9,WHITE)
    elif name=='Repel':
        pair(BODY,'M8 64 43 22 43 48 54 48 54 80 43 80 43 106',2.45)
        pair(SHADE,'M13 66 51 66 51 77 40 77 40 98',0)
        pair(LIGHT,'M17 57 40 30 40 47 33 43',0)
        p(IVORY,'M55 10 73 10 69 118 59 118',2.25)
        p(BRASS,'M64 12 71 12 67 116 64 116',0)
    elif name=='Freeze':
        for a in range(0,360,60):
            p(BODY,'M57 11 71 11 71 28 81 19 85 31 71 45 71 65 57 65 57 45 43 31 47 19 57 28',1.85,a)
            p(LIGHT,'M60 13 64 13 64 51 60 50',0,a)
        p(WHITE,star(64,64,32,21,6,30),2)
        gem(64,64,14,18,BODY)
    elif name=='Burn':
        p(BODY,'M66 9 Q96 25 94 57 Q104 53 105 40 C133 92 88 117 64 117 C22 117 4 74 30 38 Q30 59 43 57 Q32 40 50 27 Q47 39 56 42 Q70 31 66 9')
        p(SHADE,'M108 56 Q130 99 74 113 Q107 92 91 70',0)
        p(BRASS,'M47 48 Q38 60 46 68 Q32 66 26 57 Q18 88 47 103 Q27 82 54 77',0)
        p(IVORY,'M65 49 Q102 92 71 111 Q33 111 44 76 L55 84 Q70 70 65 49',2.1)
        p(BRASS,'M67 81 Q81 97 69 109 Q50 108 67 81',0)
    elif name=='Shock':
        p(SHADE,ribbon(64,64,49,10,-138,-16))
        p(BODY,ribbon(64,64,49,10,37,151))
        p(BODY,'M52 10 94 10 72 47 100 47 30 119 47 73 23 73',2.6)
        p(WHITE,'M55 13 85 13 60 55 87 55 40 104 60 65 37 65',0)
        pair(IVORY,'M11 45 28 51 23 61 9 55',1.6)
    elif name=='Stun':
        p(BODY,'M30 73 Q28 46 61 46 Q93 46 93 73 L93 91 82 94 77 113 47 113 42 94 30 91',2.4)
        p(SHADE,'M61 49 Q90 49 90 75 L90 88 81 91 74 111 61 111',0)
        p(IVORY,'M35 72 56 69 51 86 37 84',1.7)
        p(IVORY,'M70 70 88 71 86 85 69 86',1.7)
        p(INK,'M48 98 56 92 72 92 78 100 67 99 62 106 54 98',0)
        p(BRASS,ribbon(64,63,49,7,199,341),1.2)
        glint(25,40,17,IVORY,5)
        glint(100,40,17,IVORY,5)
        glint(64,26,18,BODY,5)
    elif name=='Heal':
        heart(64,67,1.19)
    elif name=='Guard':
        p(BODY,'M64 10 110 25 110 56 Q107 97 64 118 Q21 97 18 56 L18 25',2.4)
        p(LIGHT,'M64 14 107 28 107 37 64 24 21 37 21 28',0)
        p(SHADE,'M64 25 100 37 100 57 Q95 88 64 107',1.45)
        p(IVORY,'M35 46 64 62 93 46 91 64 64 82 37 64',2.1)
        p(BRASS,'M64 64 90 51 88 62 64 79',0)
    elif name=='Ammo':
        for x,y in ((27,42),(64,23),(101,10)):
            p(BODY,[(x-14,110),(x-14,y+27),(x-10,y+10),(x,y),(x+10,y+10),(x+14,y+27),(x+14,110)],2.25)
            p(IVORY,[(x-13,y+27),(x-9,y+11),(x,y+1),(x+9,y+11),(x+13,y+27)],1.6)
            p(SHADE,[(x+1,y+30),(x+11,y+30),(x+11,107),(x+1,107)],0)
            p(BRASS,[(x-15,99),(x+15,99),(x+15,113),(x-15,113)],1.95)
    elif name=='Mana':
        p(BODY,'M63 9 Q107 54 107 77 Q107 116 63 116 Q21 116 21 77 Q21 54 63 9',2.35)
        p(SHADE,'M64 16 Q105 61 104 77 Q104 106 72 112 L83 85',0)
        p(LIGHT,'M52 34 Q37 67 37 87 Q21 76 52 34',0)
        glint(64,75,28,WHITE)
        glint(98,23,12,BODY)
    elif name=='Spell':
        refresh()
        p(BODY,'M26 48 Q46 46 64 58 Q82 46 102 48 L98 91 Q83 87 64 98 Q45 87 30 91',2.3)
        pair(IVORY,'M33 39 Q46 39 64 55 L64 91 Q52 80 37 80',1.9)
        pair(BRASS,'M40 48 57 57 57 77 42 73',0)
        glint(64,40,19,BODY)
    elif name=='HealCD':
        refresh()
        heart(65,67,.81)
    elif name=='Nova':
        refresh()
        p(BODY,star(64,63,42,22,8),2.1)
        disc(IVORY,64,63,18,1.9)
        glint(64,63,13,BRASS)
    elif name=='Evade':
        refresh()
        p(SHADE,'M25 39 44 39 68 64 44 89 25 89 48 64',1.8)
        p(BODY,'M51 35 74 35 101 64 74 93 51 93 78 64',2)
        p(WHITE,'M56 37 72 37 97 64 82 64',0)
        p(BODY,'M13 59 41 59 41 68 13 68',1.5)
    elif name=='Hero':
        refresh()
        p(BODY,'M26 45 49 60 64 28 79 60 102 45 93 81 35 81',2.25)
        p(LIGHT,'M29 49 49 63 64 33 64 77 37 77',0)
        p(BRASS,'M35 83 93 83 89 95 39 95',1.7)
        gem(64,66,9,13)
    elif name=='Pet':
        refresh()
        p(BODY,'M39 84 Q38 74 55 62 Q65 54 75 62 Q92 74 91 84 Q91 98 76 94 Q65 90 54 94 Q39 98 39 84',2.0)
        p(SHADE,'M66 61 Q88 75 88 84 Q87 95 76 91 L66 88',0)
        for x,y,a in ((34,58,-28),(53,42,-10),(77,42,10),(96,58,28)):
            p(LIGHT if y==42 else BODY,spin(orb(x,y,9.4,13.5),a,x,y),1.95)
    elif name=='Cape':
        # Wind folds, a split hem and a warm collar clasp.
        p(BODY,'M48 17 83 17 Q79 72 117 95 L83 112 65 100 43 117 11 98 Q43 68 48 17')
        p(SHADE,'M59 38 60 89 42 111 Q57 71 59 38',0)
        p(SHADE,'M72 38 93 104 81 108 72 89',0)
        p(LIGHT,'M54 43 Q51 77 22 98 L36 100 Q51 76 54 43',0)
        p(BRASS,'M36 16 93 16 82 40 47 40')
        gem(64,29,11,17)
    elif name=='Bond':
        # Two interlocked clasps meet at a central star.
        for angle in (0,180):
            p(BODY,'M10 64 33 30 57 30 80 64 62 90 44 90 57 69 45 50 39 50 28 64 49 96 32 96',2,angle)
            p(LIGHT,'M15 64 35 35 48 35 31 45',0,angle)
        glint(64,64,28,IVORY)
        disc(BRASS,64,64,8,1.4)
    elif name=='Duet':
        # Two opposed halves of the same advancing pulse.
        for angle in (0,180):
            p(BODY,'M13 54 43 54 63 9 63 42 83 42 48 100 48 73 13 73',2.25,angle)
            p(LIGHT,'M19 59 48 59 56 37 55 65 19 65',0,angle)
        p(BRASS,'M14 40 15 18 29 28 46 18 39 40')
        p(IVORY,'M14 40 15 18 29 28 46 18 39 40',2,180)
    else:
        raise ValueError(name)
    return layers

def bake(check):
    import cv2,numpy as np
    from PIL import Image,ImageDraw,ImageFont
    cv2.setNumThreads(2)
    effects=contract()
    atlas=Image.new('RGBA',(SIZE*WIDTH,SIZE*HEIGHT))
    board=Image.new('RGB',(WIDTH*184,HEIGHT*172),(8,17,28))
    brush=ImageDraw.Draw(board)
    font=ImageFont.truetype('arialbd.ttf',14) if Path('C:/Windows/Fonts/arialbd.ttf').exists() else ImageFont.load_default()
    svg=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE*WIDTH}" height="{SIZE*HEIGHT}" viewBox="0 0 {GRID*WIDTH} {GRID*HEIGHT}">']
    samples=[]
    min_gap,min_lit,min_dist=SIZE,SIZE**2,1e6
    for n,(name,tint,title) in enumerate(ACTIONS):
        if not n:continue
        x,y=n%WIDTH,n//WIDTH
        layers=art(name)
        colors=palette(tint)
        # Render once in the same physical enamel as the matching class crest,
        # then use area sampling for the engine's native 192px badge cells.
        cell=make_tile(layers,colors).resize((SIZE,SIZE),Image.Resampling.BOX)
        left,top,right,bottom=cell.getbbox()
        gap=min(left,top,SIZE-right,SIZE-bottom)
        assert gap>=5,(name,'bleed',gap)
        min_gap=min(min_gap,gap)
        icon=cell.resize((32,32),Image.Resampling.LANCZOS)
        pixels=np.asarray(icon,dtype=np.float32)/255.
        luma=pixels[:,:,3]*(pixels[:,:,:3]@np.array([.2126,.7152,.0722]))*255
        lit=(luma>102).sum()
        assert lit>94,(name,'too dark',lit)
        min_lit=min(min_lit,lit)
        for other,previous in samples:
            delta=np.mean(np.abs(luma-previous))
            assert delta>15,(name,'similar',other,delta)
            min_dist=min(min_dist,delta)
        samples.append((name,luma))
        atlas.paste(cell,(x*SIZE,y*SIZE))
        bx,by=x*184+3,y*172+3
        brush.rounded_rectangle((bx,by,bx+177,by+165),radius=10,fill=(18,34,55))
        main=cell.resize((116,116),Image.Resampling.LANCZOS)
        board.paste(main,(bx+4,by+5),main)
        board.paste(icon,(bx+130,by+49),icon)
        brush.text((bx+10,by+121),f'{n:02}    {title}',font=font,fill='#'+tint)
        brush.text((bx+10,by+142),f'{effects.count(name)} skill effects',font=font,fill='#aac6d9')
        svg.append(f'<g id="action-{n:02}" transform="translate({GRID*x} {GRID*y})"><title>{name}</title>')
        for material,outline,stroke in layers:
            coords=' '.join(f'{u:.3f},{v:.3f}' for u,v in outline)
            svg.append(f'<polygon fill="#{bytes(colors[material]).hex()}" stroke="#08101d" stroke-width="{2*stroke:g}" stroke-linejoin="round" paint-order="stroke" points="{coords}"/>')
        svg.append('</g>')
    svg.append('</svg>')
    source='\n'.join(svg)+'\n'
    for n in (0,*range(len(ACTIONS),WIDTH*HEIGHT)):
        x,y=n%WIDTH,n//WIDTH
        assert atlas.crop((x*SIZE,y*SIZE,x*SIZE+SIZE,y*SIZE+SIZE)).getbbox() is None
    if check:
        with Image.open(OUT) as old:
            assert old.size==atlas.size and old.mode=='RGBA' and old.tobytes()==atlas.tobytes()
        assert SRC.read_text(encoding='utf-8')==source
    else:
        atlas.save(OUT,optimize=True)
        SRC.write_text(source,encoding='utf-8',newline='\n')
    PROOFS.mkdir(parents=True,exist_ok=True)
    board.save(PROOFS/'CastActions-proof.png')
    print(f'CastActions PASS | {len(samples)} effects | {len(effects)} native references | 6x5 RGBA | minimum clear margin {min_gap}px')
    print(f'32px contrast PASS | minimum bright area {min_lit}px | minimum pairwise luma difference {min_dist:.2f}')

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--check',action='store_true')
    bake(cli.parse_args().check)
