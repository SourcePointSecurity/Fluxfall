"""Fluxfall's 69 active branch glyphs. Drawn as original metal and glass inlays.

The same outlines drive the controller atlas, planner SVG and Blender casts.
python Art/CallingGlyphs.py [--check]
Dependencies and coordinate conventions match CallingMarks.py.
"""
from __future__ import annotations
from pathlib import Path
import argparse,csv,math,sys
sys.dont_write_bytecode=True
from CallingMarks import (ROOT,PROOFS,KEYS,GRID,SIZE,INK,DEEP,SHADE,BODY,LIGHT,
                          BRASS,IVORY,WHITE,points,star,circle,spin,palette,make_tile)

SOURCE=ROOT/'Rounds/CallingArts.tsv'
ATLAS=ROOT/'Content/Portraits/CallingGlyphs.png'
SVG=Path(__file__).with_suffix('.svg')
COLS,ROWS=18,16
SIZE=160
from CallingAtelier import branch_art
TINT={'Steel':'97bbdd','Fire':'ff834c','Frost':'85e5fd','Volt':'6db9ff',
      'Light':'ffdb75','Shadow':'c196fb','Growth':'91e297','Gravity':'f59acb','Water':'47caff'}
FORMS=('Volley','Bombard','Evade','Tether','Ward','Summon','Ricochet','Spiral','Field',
       'Retaliate','Orbit','Blade','Gate','Turret','Recall','Mines','Trap','Shatter')

from functools import lru_cache
@lru_cache(maxsize=1)
def roster():
    with SOURCE.open(encoding='utf-8-sig',newline='') as handle:
        data=list(csv.DictReader(handle,delimiter='\t'))
    assert len(data)==288
    assert len({r['name'] for r in data})==288
    assert {r['form'] for r in data}==set(FORMS)
    for i,row in enumerate(data):
        assert int(row['index'])==i and row['class']==KEYS[i//3] and row['tone'] in TINT
    return data

def orb(x,y,w,h,n=40):
    return [(x+w*math.cos(j*math.tau/n),y+h*math.sin(j*math.tau/n)) for j in range(n)]
def ribbon(x,y,r,w,a,b):
    steps=max(4,int(abs(b-a)/8))
    def pt(radius,i):
        t=math.radians(a+(b-a)*i/steps)
        return x+radius*math.cos(t),y+radius*math.sin(t)
    return [pt(r,i) for i in range(steps+1)]+[pt(r-w,i) for i in range(steps,-1,-1)]
def ellipse_arc(x,y,w,h,t,a,b):
    shape=ribbon(0,0,1,t,a,b)
    return [(x+u*w,y+v*h) for u,v in shape]

def art(i):
    layers=[]
    def p(color,d,edge=2.1,angle=0):
        layers.append((color,spin(d,angle) if angle else points(d),edge))
    def mirror(color,d,edge=2.1):
        p(color,d,edge)
        p(color,[(128-x,y) for x,y in points(d)],edge)
    def disc(c,x,y,r,edge=2.1):
        p(c,circle(x,y,r,32),edge)
    def gem(x,y,w,h,c=IVORY,edge=1.8):
        p(c,[(x-w,y),(x,y-h),(x+w,y),(x,y+h)],edge)
        p(BRASS if c==IVORY else SHADE,[(x,y-h+2),(x+w-2,y),(x,y+h-2)],0)
    def spark(x,y,r,c=IVORY,n=4,edge=1.55):
        p(c,star(x,y,r,r*.38,n),edge)
    def bolt(x,y,k=1,a=0,c=IVORY):
        path=[(x+u*k,y+v*k) for u,v in [(-3,-33),(21,-33),(5,-6),(22,-6),(-15,34),(-6,5),(-22,5)]]
        p(c,spin(path,a,x,y),2.05)
    def flake(x,y,r):
        p(LIGHT,star(x,y,r,r*.53,6),1.9)
        gem(x,y,r*.36,r*.46)
    def blade(a=0,c=IVORY):
        p(c,'M64 8 76 33 72 78 64 89 56 78 52 33',2.25,a)
        p(BRASS,'M64 14 74 33 71 76 64 85',0,a)
        p(BODY,'M58 78 70 78 70 111 64 119 58 111',2.1,a)
        p(BRASS,'M41 74 87 74 82 85 46 85',2.1,a)
    def ring(a=0,spot=(64,64),r=48,th=12,c=BODY,gap=22):
        x,y=spot
        p(c,ribbon(x,y,r,th,a+gap,a+360-gap),2)
    def drop(x,y,k,c=BODY):
        shape='M0 -28 Q17 -5 17 5 Q17 23 0 23 Q-17 23 -17 5 Q-17 -5 0 -28'
        p(c,[(x+u*k,y+v*k) for u,v in points(shape)])
        shape='M-4 -10 Q-17 5 -9 13 L-3 3'
        p(LIGHT if c!=IVORY else BRASS,[(x+u*k,y+v*k) for u,v in points(shape)],0)
    def flame(x,y,k):
        path='M0 -35 Q24 -17 15 -3 Q24 -4 25 -16 C39 14 16 31 0 30 Q-34 25 -25 -10 Q-21 -1 -15 0 Q-21 -13 -9 -18 Q-13 -5 -6 -6 Q5 -18 0 -35'
        p(BODY,[(x+u*k,y+v*k) for u,v in points(path)])
        path='M0 -12 Q18 9 2 27 Q-13 24 -10 6 L-4 10'
        p(IVORY,[(x+u*k,y+v*k) for u,v in points(path)],1.4)
    def gear(x,y,r,teeth=8):
        pts=[]
        for n in range(teeth):
            pts+=spin([(x+.25*r*u,y+.25*r*v) for u,v in [(-1,-3),(-.7,-4),(.7,-4),(1,-3)]],n*360/teeth,x,y)
        p(BODY,pts)
        disc(SHADE,x,y,r*.63,1.3)
        disc(IVORY,x,y,r*.32,1.8)
    def leaf(x,y,k,a=0,c=BODY):
        shape=points('M0 20 Q-24 0 0 -23 Q24 0 0 20')
        p(c,spin([(x+k*u,y+k*v) for u,v in shape],a,x,y),1.8)
        shape=points('M0 15 0 -19 Q17 0 0 15')
        p(SHADE if c!=IVORY else BRASS,spin([(x+k*u,y+k*v) for u,v in shape],a,x,y),0)
    def eye(x,y,k):
        shape=points('M-25 0 Q0 -25 25 0 Q0 25 -25 0')
        p(IVORY,[(x+u*k,y+v*k) for u,v in shape])
        disc(BODY,x,y,k*9,1.5)
        disc(INK,x,y,k*4,0)
    if i==0: # Thunder spool
        p(SHADE,'M13 88 22 50 94 55 112 97 93 113 31 103')
        p(BRASS,'M9 65 118 65 114 83 14 83')
        for x,y in [(34,28),(64,9),(94,28)]:
            p(BODY,[(x,y),(x+10,y+23),(x+10,91),(x-10,91),(x-10,y+23)])
            p(IVORY,[(x,y),(x+9,y+21),(x-9,y+21)],1.6)
            p(SHADE,[(x+1,y+24),(x+8,y+24),(x+8,88),(x+1,88)],0)
            p(IVORY,[(x-12,76),(x+12,76),(x+12,85),(x-12,85)],1.7)
        disc(BRASS,64,100,17)
        disc(DEEP,64,100,7,1.3)
    elif i==1: # Furnace mortar
        flame(79,45,1.07)
        p(BODY,'M17 88 48 41 87 66 52 112')
        p(IVORY,'M38 47 48 32 98 63 88 77')
        p(SHADE,'M26 88 43 57 74 77 54 102',0)
        for a in range(3):
            p(IVORY,[(30+10*a,81+6*a),(39+10*a,66+6*a),(44+10*a,69+6*a),(35+10*a,84+6*a)],0)
        p(BRASS,'M10 92 24 81 61 104 58 116 17 116')
    elif i==2: # Bulwark charge
        p(SHADE,'M83 11 115 11 104 49 88 44 93 60 72 55')
        p(BODY,'M93 73 103 85 115 80 117 117 82 117 74 75')
        p(IVORY,'M17 42 60 42 84 64 60 86 17 86 29 64')
        p(BRASS,'M23 67 76 67 58 84 20 84 32 67',0)
        p(BODY,'M38 28 60 28 93 64 60 100 38 100 55 85 72 64 55 43')
        p(LIGHT,'M44 31 59 31 89 64 77 64',0)
        p(LIGHT,'M10 58 40 58 48 64 40 70 10 70')
        spark(104,63,13)
    elif i==3: # Surgical light
        p(BODY,'M46 13 82 13 82 44 112 44 112 80 82 80 82 111 46 111 46 80 16 80 16 44 46 44')
        p(SHADE,'M64 15 80 15 80 46 110 46 110 78 80 78 80 109 64 109',0)
        p(DEEP,'M59 12 70 12 70 115 59 115',1)
        for y in (33,59,85):
            p(IVORY,[(39,y+6),(85,y-6),(89,y+4),(43,y+16)])
        spark(100,24,14)
    elif i==4: # Sterile capsule
        p(BODY,'M13 32 64 11 115 32 106 77 Q92 102 64 118 Q36 102 22 77')
        p(SHADE,'M24 38 64 21 104 38 97 72 64 105 31 72')
        p(IVORY,'M55 29 73 29 73 48 92 48 92 66 73 66 73 86 55 86 55 66 36 66 36 48 55 48')
        mirror(LIGHT,'M14 51 39 79 47 105 25 90')
        gem(64,98,12,19,BODY)
    elif i==5: # Rescue flight
        mirror(BODY,'M8 29 46 37 57 57 41 82 21 73 33 67 15 60 25 55 9 46')
        mirror(LIGHT,'M11 32 44 40 48 48 12 42',0)
        disc(SHADE,64,62,29)
        disc(IVORY,64,62,19)
        disc(BRASS,64,62,9,1)
        p(BODY,'M52 85 76 85 90 111 38 111')
        spark(64,22,13)
    elif i==6: # Margin notes
        p(BODY,'M18 111 43 49 Q63 21 116 10 L106 42 85 45 101 51 87 66 64 66 75 75 Q55 91 35 88')
        p(SHADE,'M29 94 108 18 102 38 76 45 96 52 83 62 56 65 70 74 42 83',0)
        p(IVORY,'M11 111 54 60 96 31 62 68 20 117')
        disc(BRASS,84,95,12)
        disc(LIGHT,108,78,7)
        disc(BODY,58,109,6)
    elif i==7: # Choral vortex
        for r,width,begin,end,c in [(55,10,-158,116,BODY),(39,10,18,287,LIGHT),(23,9,-126,144,BRASS)]:
            p(c,ribbon(64,64,r,width,begin,end),1.9)
        spark(64,64,14,WHITE)
        disc(IVORY,19,61,6,1.5)
        disc(BODY,96,47,6,1.5)
    elif i==8: # Well of stars
        p(SHADE,orb(64,93,52,20))
        p(LIGHT,orb(64,88,53,18))
        p(DEEP,orb(64,88,40,11),1.7)
        mirror(BODY,'M35 84 Q44 50 19 30 Q52 40 57 89')
        p(IVORY,'M64 24 74 54 69 94 59 94 54 54')
        spark(64,29,20)
        spark(22,47,13,BODY)
        spark(104,39,15,LIGHT)
    elif i==9: # Citadel reply
        p(BODY,'M12 52 30 52 30 67 42 67 42 52 58 52 58 71 71 71 71 57 87 57 87 70 99 70 99 52 116 52 111 111 17 111')
        p(SHADE,'M16 82 112 82 109 109 19 109',0)
        p(INK,'M51 113 51 91 Q64 75 77 91 L77 113',0)
        p(IVORY,'M15 20 48 21 66 45 81 27 70 27 97 10 104 40 93 34 65 64 41 32')
        spark(64,58,14,BRASS)
    elif i==10: # Lantern march
        ring(36,r=49,th=9,c=BODY)
        ring(208,r=35,th=6,c=LIGHT,gap=71)
        for x,y in ((28,72),(79,33),(83,91)):
            p(SHADE,[(x-17,y-12),(x,y-24),(x+17,y-12),(x+12,y+17),(x-12,y+17)])
            p(IVORY,[(x-10,y-8),(x+10,y-8),(x+7,y+10),(x-7,y+10)],1)
            p(BRASS,[(x-18,y-13),(x+18,y-13),(x+16,y-7),(x-16,y-7)],1)
    elif i==11: # Hammer of noon
        for a in range(0,360,45):
            p(BODY,spin('M64 10 70 29 58 29',a,64,55),1.7)
        disc(BRASS,64,55,31)
        p(BODY,'M21 101 74 50 85 61 36 116')
        p(IVORY,'M47 23 62 12 114 64 98 81 84 75 48 39')
        p(BRASS,'M51 29 103 76 94 78 51 39',0)
        p(BODY,'M56 15 66 9 119 61 112 72',1.6)
        gem(81,45,8,9)

    elif i==12: # Ember pinwheel
        for angle in (0,120,240):
            p(BODY,'M46 51 Q24 27 58 10 L56 21 Q79 5 104 26 Q74 25 69 43 L71 55 57 47',2.1,angle)
            p(IVORY,'M44 43 Q48 22 78 20 Q57 26 57 44',0,angle)
        spark(64,64,20,BRASS,6)
    elif i==13: # Rime aperture
        for a in range(0,360,60):
            p(BODY,'M37 30 64 10 92 26 67 30 47 56',2.2,a)
            p(LIGHT,'M42 30 64 13 80 22 66 22',0,a)
        gem(64,64,15,25)
    elif i==14: # Spark cascade
        bolt(39,46,1.01,-17)
        bolt(75,77,1.2,-13,BODY)
        bolt(103,35,.55,12)
        p(BODY,'M28 82 43 88 35 102 19 95',1.6)
        spark(95,102,12)
    elif i==15: # Splinter rush
        mirror(BODY,'M9 40 35 36 53 26 48 55 57 66 44 77 48 104 Q12 83 9 40')
        mirror(SHADE,'M15 44 36 42 46 35 42 53 48 65 36 73 40 91 Q19 72 15 44',0)
        blade()
        mirror(LIGHT,'M28 88 39 99 31 110 21 99',1.5)
    elif i==16: # Cadence drill
        p(SHADE,'M14 85 18 61 104 61 115 85 106 108 23 108')
        for x in (40,88):
            p(BODY,[(x-19,69),(x-19,53),(x,14),(x+19,53),(x+19,69)])
            for y,w in ((35,9),(50,16),(65,20)):
                p(IVORY,[(x-w,y+4),(x+w,y-7),(x+w,y+1),(x-w,y+12)],1.3)
            disc(BRASS,x,88,17)
            disc(DEEP,x,88,9)
        p(BODY,'M14 105 114 105 106 116 22 116')
    elif i==17: # Granite answer
        for a in range(0,360,45):
            p(IVORY,'M64 8 76 35 52 35',1.7,a)
        p(BODY,circle(64,64,43,8))
        p(SHADE,circle(64,64,32,8))
        p(BRASS,'M30 64 64 39 98 64 80 64 80 82 48 82 48 64')
        p(IVORY,'M37 63 64 42 91 63 64 53',0)
    elif i==18: # Eclipse shot
        disc(BODY,64,64,45)
        disc(DEEP,71,60,36)
        disc(INK,75,57,28,0)
        p(IVORY,'M10 82 68 55 69 45 118 38 85 75 78 68 15 95')
        p(BRASS,'M18 90 113 41 85 71 76 65',0)
        spark(44,25,11,LIGHT)
    elif i==19: # Decoy curtain
        p(BODY,'M30 79 Q42 55 42 29 Q57 5 71 13 Q85 18 85 40 L102 82 81 78 64 94 46 81')
        p(DEEP,'M45 47 Q60 14 80 46 L64 63')
        p(IVORY,'M51 44 76 44 65 54',0)
        mirror(SHADE,'M57 62 61 86 47 75',0)
        p(IVORY,'M13 75 43 96 29 98 Q71 123 113 75 Q90 130 21 106 L18 116')
        p(BODY,'M91 33 103 36 108 50 98 53',1.6)
        disc(LIGHT,113,62,5,1.25)
    elif i==20: # Velvet stiletto
        p(BODY,'M17 33 Q42 62 78 27 Q65 67 99 54 L117 93 88 80 70 107 50 87 18 100 Q31 67 17 33')
        p(SHADE,'M25 45 56 52 95 61 107 85 87 74 68 100 51 80 25 94 Q44 68 25 45',0)
        p(IVORY,'M47 76 Q44 34 111 12 Q105 61 53 80')
        p(BRASS,'M51 75 108 16 Q100 55 51 75',0)
        p(BODY,'M13 103 43 73 55 83 24 116')
        p(IVORY,'M26 54 66 95 50 96 24 71')
    elif i==21: # Crimson reaper
        p(BODY,'M14 80 Q9 8 74 12 Q109 17 118 54 Q70 19 34 78')
        p(LIGHT,'M20 59 Q29 11 70 16 Q42 19 20 59',0)
        p(BRASS,'M15 63 30 54 90 105 78 117')
        p(IVORY,'M40 57 49 47 65 73 82 66 92 93 73 96')
        flame(95,64,.71)
    elif i==22: # Cinder charge
        p(BODY,'M27 41 91 41 Q110 78 91 112 L27 112 Q8 78 27 41')
        p(SHADE,'M31 43 40 43 37 109 28 109 Q20 75 31 43',0)
        p(SHADE,'M71 43 88 43 Q105 74 88 109 L78 109',0)
        for y,w in ((47,36),(99,37)):
            p(BRASS,[(59-w,y),(59+w,y),(62+w,y+10),(56-w,y+10)])
        p(IVORY,'M49 63 60 72 72 64 78 70 67 81 77 90 68 94 59 87 50 94 41 87 51 80 41 70')
        flame(90,33,.71)
    elif i==23: # Hound pursuit
        for n in range(3):
            x=16+30*n
            p(BODY,[(x,104-n*3),(x+9,50),(x+38,13+n*3),(x+27,54)])
            p(IVORY,[(x+2,98-n*3),(x+12,50),(x+32,22+n*3)],0)
        p(BRASS,'M30 102 Q85 90 117 54 Q100 98 30 117')
    elif i==24: # Sanguine pact
        p(BRASS,'M16 36 Q83 7 110 43 L99 52 Q62 29 24 52')
        drop(34,69,1.24)
        drop(94,69,1.24)
        p(IVORY,'M23 77 Q63 108 105 77 Q70 124 23 77',1.8)
        gem(64,60,10,19)
    elif i==25: # Puppet theatre
        mirror(BODY,'M28 28 36 28 38 88 26 88')
        p(IVORY,'M16 36 107 14 111 27 21 49')
        p(BRASS,'M37 16 94 36 89 48 33 30')
        p(SHADE,'M57 30 71 30 71 72 57 72')
        disc(BODY,64,63,15)
        p(BODY,'M19 75 48 77 57 81 73 81 86 75 108 75 108 85 82 95 88 113 68 108 64 99 59 108 40 113 45 94 20 86')
        gem(64,91,7,9)
    elif i==26: # Fever orchard
        mirror(BODY,'M12 75 Q33 72 56 91 L27 58 38 50 64 88 64 116 Q28 109 12 75')
        mirror(SHADE,'M22 81 60 100 62 112 Q37 106 22 81',0)
        for x,y,r in ((28,54,17),(100,54,17),(64,37,23)):
            disc(BODY,x,y,r)
            p(DEEP,[(x-r*.8,y),(x,y-r*.48),(x+r*.8,y),(x,y+r*.65)],0)
            spark(x,y,r*.57)
        disc(BRASS,64,91,10)
    elif i==27: # Spectral watch
        p(BODY,'M17 97 Q38 68 52 98 L47 117 33 108 24 117')
        p(BODY,'M82 70 Q117 61 108 96 L96 109 96 95 85 101')
        p(IVORY,'M10 43 28 43 28 33 75 33 75 43 116 43 116 58 78 58 65 70 71 88 53 91 45 67 29 67 10 81')
        p(SHADE,'M30 44 76 44 76 56 30 56')
        p(BRASS,'M37 20 71 20 71 32 37 32')
        for x,y in ((26,67),(39,66),(84,55),(97,54)):
            p(BODY,[(x,y),(x+7,y-2),(x+9,y+21),(x+1,y+20)],1.6)
    elif i==28: # Bone sanctuary
        p(BODY,ribbon(64,87,52,12,180,360))
        p(SHADE,ellipse_arc(64,87,30,45,.25,180,360))
        for s in (-1,1):
            for y in (61,79):
                p(IVORY,[(64+s*20,y+5),(64+s*48,y-8),(64+s*53,y+1),(64+s*23,y+17)],1.6)
        p(BRASS,'M14 96 114 96 107 110 21 110')
        p(IVORY,'M43 28 Q63 3 85 28 L80 45 71 49 72 58 56 58 57 49 48 45')
        mirror(INK,'M48 31 61 35 59 43 50 41',0)
        spark(64,80,12)
    elif i==29: # Grave spiral
        for a in (0,120,240):
            p(BODY,'M40 30 Q75 6 107 33 Q67 27 53 55 Q38 51 40 30',2,a)
            p(IVORY,'M26 26 Q31 13 47 16 Q65 22 57 37 L50 39 50 49 34 49 34 41 Q25 38 26 26',2,a)
            p(INK,'M30 26 40 30 38 36 32 34',0,a)
            p(INK,'M54 26 44 30 46 36 52 34',0,a)
        spark(64,64,14,BRASS)
    elif i==30: # Horizon needle
        ring(0,r=43,th=10,c=BODY)
        mirror(LIGHT,'M12 58 43 58 43 69 12 69')
        p(BODY,'M59 11 69 11 69 45 59 45')
        p(BODY,'M59 85 69 85 69 117 59 117')
        eye(64,64,1.14)
        p(IVORY,'M12 109 72 51 117 14 80 60 20 116')
    elif i==31: # Kestrel chase
        p(BODY,'M9 19 Q55 22 71 56 Q82 26 117 12 Q113 51 84 73 L94 110 73 93 56 116 44 90 17 99 39 73 Q16 57 9 19')
        p(LIGHT,'M14 24 55 58 32 51 38 66 Q17 52 14 24',0)
        p(SHADE,'M112 20 83 68 83 52 70 68 Q83 33 112 20',0)
        p(IVORY,'M40 60 66 50 85 68 69 70 53 98 52 78 32 77')
        p(INK,'M48 62 65 62 58 69',0)
    elif i==32: # Snare lattice
        mirror(BODY,'M12 31 32 31 36 106 9 106')
        mirror(BRASS,'M11 33 22 13 33 33 33 45 11 45')
        for y in (41,72):
            mirror(LIGHT,[(25,y),(105,y+21),(103,y+29),(23,y+6)],1.35)
        spark(64,68,18)
    elif i==33: # Salvo cradle
        p(BODY,'M21 77 36 56 91 56 108 77 99 96 30 96')
        p(SHADE,'M48 90 80 90 90 110 38 110')
        for x in (37,91):
            p(BODY,[(x-13,60),(x-13,21),(x+13,21),(x+13,60)])
            p(IVORY,[(x-15,34),(x+15,34),(x+15,44),(x-15,44)],1.7)
            disc(LIGHT,x,65,20)
            disc(DEEP,x,65,10,1.75)
        bolt(64,40,.88,0,BRASS)
    elif i==34: # Rampart screen
        mirror(SHADE,'M13 36 35 28 43 87 15 98')
        p(BODY,'M30 32 46 18 82 18 98 32 93 97 64 111 35 97')
        p(DEEP,'M38 37 52 26 76 26 90 37 86 86 64 100 42 86')
        for y in (40,62):
            p(IVORY if y==40 else BODY,[(45,y),(64,y+11),(83,y),(83,y+14),(64,y+25),(45,y+14)],1.4)
        mirror(BRASS,'M17 46 27 43 28 75 18 78',0)
    elif i==35: # Copper portal
        p(BRASS,ribbon(64,59,52,19,-22,202))
        p(BODY,ribbon(64,59,37,10,-12,192))
        mirror(BODY,'M12 33 37 33 37 58 12 58')
        mirror(IVORY,'M14 15 35 15 35 32 14 32')
        bolt(64,51,.96)

    elif i==36: # Scatter salute
        mirror(BODY,'M11 18 25 16 51 62 29 90 45 90 17 113 13 78 22 83 37 62')
        mirror(LIGHT,'M16 21 22 19 46 62 42 66',0)
        p(IVORY,'M54 50 64 16 74 50 92 63 74 75 64 109 54 75 36 63')
        gem(64,63,10,12,BODY)
    elif i==37: # Silver sunrise
        for a in range(-80,81,40):
            p(BRASS,spin('M64 10 72 31 56 31',a,64,61),1.6)
        disc(BODY,64,67,36)
        for a in range(0,360,60):
            x,y=spin([(64,45)],a,64,67)[0]
            disc(DEEP,x,y,8,1.4)
        disc(IVORY,64,67,10)
        p(IVORY,'M11 82 117 82 108 94 21 94')
        p(BODY,'M30 103 98 103 86 114 42 114')
    elif i==38: # Sirocco step
        p(BODY,'M11 47 Q32 7 88 18 Q113 23 115 45 Q115 71 67 75 L91 83 Q81 92 55 96 L76 109 40 116 20 84 41 77 16 60 Q106 64 96 40 Q82 19 11 47')
        p(SHADE,'M21 63 Q71 71 101 53 Q85 72 57 74 L37 73',0)
        p(IVORY,star(65,48,31,15,7))
        disc(BRASS,65,48,10,1.7)
    elif i==39: # Harvest circle
        ring(-90,r=52,th=10,gap=29,c=BODY)
        p(BRASS,'M49 96 58 78 56 48 40 38 64 45 86 34 73 50 70 78 80 96')
        for x,y,r in ((43,51,21),(84,51,21),(64,29,20)):
            disc(BODY,x,y,r,1.5)
        p(SHADE,'M29 53 Q62 70 98 53 Q94 78 66 63 Q33 75 29 53',0)
        for x,y in ((43,50),(64,32),(84,51)):disc(IVORY,x,y,6,1.6)
    elif i==40: # Briar rebuke
        for a in (0,90,180,270):
            p(BODY,'M16 41 Q29 17 52 19 L52 9 82 19 68 27 73 42 51 34 20 59',2.35,a)
            p(LIGHT,'M24 37 Q39 20 62 22 L54 29',0,a)
        p(IVORY,star(64,64,28,14,8))
        leaf(64,64,.72,20)
    elif i==41: # Seedling swarm
        for x,y in ((36,78),(92,78),(64,31)):
            leaf(x-10,y,.80,-44)
            leaf(x+10,y,.80,44,LIGHT)
            gem(x,y+18,13,17)
    elif i==42: # Summit return
        p(BODY,'M12 90 47 26 68 60 83 41 115 90')
        p(IVORY,'M35 50 47 29 60 51 50 48 45 56')
        p(SHADE,'M21 87 52 70 76 84 86 71 112 87',0)
        p(IVORY,'M17 95 Q70 119 112 68 Q117 108 50 111 L53 119 12 106')
        spark(79,23,14)
    elif i==43: # Lotus breaker
        p(SHADE,'M11 93 43 72 58 98 39 113 21 109')
        p(SHADE,'M76 75 102 66 117 90 105 110 74 113')
        for x,y in ((33,32),(47,18),(61,10),(75,23)):
            p(BODY,[(x,y+4),(x+7,y),(x+12,y+4),(x+12,66),(x,66)],1.6)
        p(BODY,'M33 57 88 57 99 40 Q110 35 111 47 L82 96 51 96 33 76')
        spark(64,78,25)
        p(BRASS,'M56 97 70 97 80 117 47 117')
    elif i==44: # River crossing
        mirror(SHADE,'M16 16 Q41 32 24 52 Q12 69 36 86 L26 111 Q3 92 13 68 Q23 45 16 16')
        for x,y,w in ((55,32,24),(79,65,28),(50,98,32)):
            p(BODY,[(x-w,y),(x-w*.5,y-11),(x+w*.5,y-11),(x+w,y),(x+w*.6,y+14),(x-w*.6,y+14)])
            p(LIGHT,[(x-w+3,y),(x-w*.5,y-9),(x+w*.5,y-9),(x+w-3,y),(x,y+5)],0)
        spark(85,24,13)
    elif i==45: # Parade volley
        p(BODY,'M23 57 105 57 101 100 Q64 117 27 100')
        p(SHADE,'M64 62 102 62 99 98 64 106',0)
        for x in (32,55,78):p(IVORY,[(x,64),(x+8,65),(x+19,99),(x+10,101)],1.4)
        p(BRASS,orb(64,55,44,15))
        p(DEEP,orb(64,55,33,8),1.4)
        bolt(64,36,.73)
        mirror(BODY,'M10 32 18 21 35 31 37 49')
    elif i==46: # Crystal octave
        p(BODY,'M18 22 70 22 61 38 45 38 54 56 40 69 27 59')
        p(BODY,'M86 22 108 22 102 54 91 69 66 70 73 56 65 47')
        p(IVORY,'M50 69 78 69 69 83 69 102 91 108 91 115 36 115 36 108 56 102 56 84')
        spark(61,57,22,BRASS)
        mirror(LIGHT,'M29 72 39 89 16 86',1.5)
        p(BRASS,'M57 11 68 11 62 30 51 31')
    elif i==47: # Harmony links
        for x,y,c in ((43,47,BODY),(85,79,LIGHT)):
            for a in range(0,360,60):
                u,v=spin([(x,y-22)],a,x,y)[0]
                disc(c,u,v,13,1.45)
            disc(IVORY,x,y,13,1.8)
            disc(BRASS,x,y,6,0)
        p(BRASS,ribbon(65,65,22,7,-49,145),1.6)
        p(BRASS,ribbon(65,65,22,7,136,322),1.6)
    elif i==48: # Sundial shards
        p(BODY,'M21 17 105 17 97 41 78 54 88 35 38 35 49 45 39 53')
        p(BODY,'M47 76 39 94 90 94 82 78 94 73 108 108 21 108 30 77')
        p(IVORY,'M49 38 78 38 65 57')
        p(BRASS,'M44 93 64 75 83 93')
        spark(64,63,19)
        mirror(LIGHT,'M25 49 38 62 12 69')
        mirror(BRASS,'M47 55 51 69 36 66',1.5)
    elif i==49: # Escapement gate
        p(BODY,'M17 102 17 57 Q17 16 64 16 Q111 16 111 57 L111 102 92 102 92 57 Q92 34 64 34 Q36 34 36 57 L36 102')
        p(IVORY,'M11 96 117 96 112 111 16 111')
        gear(64,56,34)
        p(INK,'M60 34 68 34 68 53 79 61 75 67 60 60',0)
    elif i==50: # Yesterday's echo
        p(BODY,ribbon(64,64,53,14,-151,142),2)
        p(BODY,'M10 19 28 37 51 26 17 65')
        p(IVORY,'M60 33 69 33 69 58 94 67 89 80 59 69')
        disc(BRASS,64,64,9)
        for y,x in ((73,14),(89,21),(105,36)):
            p(BODY,[(x,y),(x+19,y),(x+24,y+7),(x+6,y+7)],1.6)
    elif i==51: # Copperhead call
        p(BODY,'M16 12 44 28 75 18 90 48 83 68 55 84 27 76 14 49')
        p(SHADE,'M23 24 46 38 73 26 86 49 64 67 33 68',0)
        p(IVORY,'M23 41 55 51 76 33 66 62 46 69')
        p(INK,'M46 56 63 52 55 62',0)
        p(BRASS,'M51 75 110 55 117 74 79 89 75 111 52 114 39 99')
        disc(BODY,60,94,15,1.6)
        disc(DEEP,60,94,6,0)
        spark(104,28,15,LIGHT)
    elif i==52: # Twin fang rush
        mirror(BODY,'M12 32 48 14 57 40 44 83 25 116 23 71')
        mirror(IVORY,'M17 46 47 45 40 78 28 106 29 72')
        mirror(BRASS,'M16 30 45 18 51 32 20 41',0)
        spark(64,81,17,LIGHT)
    elif i==53: # Glimmer pack
        mirror(BODY,'M12 17 32 35 48 23 59 52 50 78 31 92 13 72')
        mirror(SHADE,'M15 28 31 46 46 32 55 54 37 73 18 67',0)
        mirror(IVORY,'M19 54 41 62 49 52 43 71 33 76',1.35)
        bolt(64,74,1.26)
        spark(64,21,11,LIGHT)
    elif i==54: # Mirror reprisal
        p(BODY,orb(47,63,32,48))
        p(LIGHT,orb(47,63,24,39))
        p(SHADE,'M24 66 49 27 63 38 31 87',0)
        p(WHITE,'M37 96 67 49 69 57 43 100',0)
        p(IVORY,'M66 54 80 29 115 12 105 45 78 62')
        p(BRASS,'M66 64 78 63 112 100 104 109')
        spark(66,64,18,IVORY)
    elif i==55: # Second pistol
        p(SHADE,'M11 57 54 57 66 69 51 78 44 78 33 111 15 111 28 79 12 79')
        p(IVORY,'M30 20 114 20 114 44 79 44 67 60 51 60 43 86 22 86 35 44 25 44')
        p(BODY,'M33 24 103 24 103 36 30 36',0)
        p(INK,'M59 45 76 45 67 55 54 55',0)
        p(BRASS,'M55 87 89 87 89 73 114 93 89 114 89 100 55 100')
    elif i==56: # Judgment ring
        p(BODY,ellipse_arc(64,64,50,48,.19,-32,302))
        p(SHADE,ellipse_arc(64,64,43,41,.11,45,230),1.1)
        blade(-43)
        blade(43)
        gem(64,64,10,14,BODY)

    elif i==57: # Conductor link
        mirror(BODY,'M22 110 26 56 12 42 16 28 32 41 45 27 50 42 38 56 44 110')
        mirror(BRASS,'M13 105 50 105 47 116 15 116')
        mirror(LIGHT,'M28 20 36 20 36 42 28 42',1.4)
        bolt(64,60,1.05,17)
        mirror(IVORY,'M15 67 44 67 44 76 15 76',1.5)
    elif i==58: # Tempest orbit
        p(BODY,'M24 73 Q7 54 38 47 Q46 21 72 27 Q86 28 95 46 Q115 46 107 67 L91 80 30 80')
        p(SHADE,'M17 59 Q61 70 101 51 Q112 68 90 76 L32 76',0)
        p(BRASS,ellipse_arc(64,68,54,37,.18,162,362))
        p(IVORY,spin(ellipse_arc(64,68,55,23,.38,0,202),-24,64,68))
        bolt(64,80,.91)
        spark(84,22,10)
    elif i==59: # Antenna storm
        mirror(BODY,'M60 30 67 42 44 104 26 104')
        p(BRASS,'M18 102 110 102 113 114 15 114')
        p(BODY,'M33 74 95 74 95 84 33 84')
        p(BODY,'M40 55 88 55 88 63 40 63')
        p(IVORY,ellipse_arc(64,36,52,21,.31,-188,78))
        bolt(64,38,.75)
        disc(BODY,64,38,9)
    elif i==60: # Flash furnace
        p(BODY,'M14 103 14 47 37 23 91 23 114 47 114 103')
        p(DEEP,'M30 103 30 53 48 35 80 35 98 53 98 103')
        p(IVORY,'M10 102 118 102 112 115 16 115')
        flame(64,71,.96)
        p(BRASS,'M44 13 84 13 84 27 44 27')
    elif i==61: # Salamander skin
        for x,y in ((39,37),(89,37),(64,78)):
            p(BODY,[(x-23,y-9),(x,y-20),(x+23,y-9),(x+17,y+14),(x,y+32),(x-17,y+14)])
            p(SHADE,[(x,y-17),(x+20,y-7),(x+14,y+13),(x,y+28)],0)
            p(IVORY,[(x-14,y-1),(x,y+9),(x+14,y-1),(x,y+21)],1)
        flame(64,40,.77)
    elif i==62: # Kindling wind
        flame(77,55,1.21)
        p(IVORY,'M10 68 Q41 57 74 77 Q103 95 118 65 Q112 108 70 88 Q41 71 10 79')
        p(BODY,'M17 87 Q50 80 75 97 Q86 105 107 100 Q94 124 63 108 Q40 94 17 99')
        p(BRASS,'M11 43 43 36 37 53 14 56')
    elif i==63: # Quartz prism
        p(BODY,'M29 86 64 17 100 86 64 107')
        p(LIGHT,'M33 84 64 22 64 102',0)
        p(SHADE,'M34 86 64 74 95 86 64 104',0)
        p(IVORY,'M10 51 60 61 111 26 115 39 81 62 116 57 116 68 82 74 106 93 99 103 64 77 10 65')
        spark(64,66,17)
    elif i==64: # Glacier hammer
        p(BODY,'M11 65 45 55 63 80 55 99 63 114 25 105')
        p(LIGHT,'M70 72 102 56 116 82 100 107 69 113 76 94')
        p(SHADE,'M39 73 55 82 47 103 29 97',0)
        p(BRASS,'M53 43 107 12 116 25 62 54')
        p(IVORY,'M24 28 48 12 79 57 49 78')
        p(BODY,'M22 25 45 10 55 20 29 38',1.7)
        spark(56,68,18)
    elif i==65: # Winter bastion
        mirror(BODY,'M12 41 37 61 47 98 20 91')
        mirror(LIGHT,'M25 18 51 43 54 76 33 57')
        gem(64,55,17,44,LIGHT)
        p(BODY,'M21 63 41 63 41 74 55 74 55 63 73 63 73 74 87 74 87 63 107 63 104 110 24 110')
        p(SHADE,'M24 85 105 85 101 107 27 107',0)
        flake(64,89,19)
    elif i==66: # Tripwire charge
        p(BRASS,'M16 103 64 17 112 103')
        p(DEEP,'M33 94 64 41 95 94')
        for x,y in ((64,33),(31,96),(97,96)):
            disc(BODY,x,y,19)
            disc(SHADE,x,y,12,1.6)
            disc(IVORY,x,y,6,0)
        spark(64,72,13)
    elif i==67: # Howitzer rain
        for x,y in ((37,14),(68,33),(99,10)):
            p(BODY,[(x-15,y),(x,y+11),(x+12,y),(x+9,y+35),(x-4,y+50),(x-15,y+34)])
            p(IVORY,[(x-13,y+28),(x+8,y+28),(x+8,y+34),(x-4,y+48)],1.4)
        p(BRASS,'M17 113 34 99 20 79 50 89 62 70 76 89 105 74 95 99 111 113')
    elif i==68: # Breach implosion
        for a in (0,90,180,270):
            p(BODY,'M43 13 85 13 83 30 95 30 64 53 33 30 45 30',2.2,a)
            p(LIGHT,'M48 17 80 17 80 26 48 26',0,a)
        p(IVORY,star(64,64,30,17,8))
        disc(BRASS,64,64,10,1.5)
        disc(INK,64,64,5,0)
    elif i<288:
        return branch_art(i,roster()[i],points,spin,circle,star)
    else:
        raise IndexError(i)
    return layers

def bake(check=False):
    import cv2,numpy as np
    from PIL import Image,ImageDraw,ImageFont
    cv2.setNumThreads(3)
    rows=roster()
    screen=Image.new('RGBA',(SIZE*COLS,SIZE*ROWS))
    board=Image.new('RGB',(COLS*164,ROWS*164),(8,17,28))
    draw=ImageDraw.Draw(board)
    font=ImageFont.truetype('arialbd.ttf',13) if Path('C:/Windows/Fonts/arialbd.ttf').exists() else ImageFont.load_default()
    svg=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE*COLS}" height="{SIZE*ROWS}" viewBox="0 0 {GRID*COLS} {GRID*ROWS}">']
    small=[]
    for i,row in enumerate(rows):
        x,y=i%COLS,i//COLS
        w=int(row['index'])
        assert i==w
        layers=art(i)
        colors=palette(TINT[row['tone']])
        cell=Image.new('RGBA',(SIZE,SIZE))
        cell.paste(make_tile(layers,colors).resize((SIZE-8,SIZE-8),Image.Resampling.LANCZOS),(4,4))
        l,t,r,b=cell.getbbox()
        assert min(l,t,SIZE-r,SIZE-b)>=4,(i,row['name'],'UV bleed',l,t,r,b)
        icon=cell.resize((34,34),Image.Resampling.LANCZOS)
        a=np.asarray(icon,dtype=np.float32)
        luma=a[:,:,:3].mean(axis=-1)*(a[:,:,3]/255.)
        assert (luma>102).sum()>67,(i,'contrast')
        assert all(np.mean(abs(luma-old))>17.0 for old in small),(i,'duplicate')
        small.append(luma)
        screen.paste(cell,(x*SIZE,y*SIZE))
        u,v=x*164+3,y*164+3
        draw.rounded_rectangle((u,v,u+157,v+157),radius=9,fill=(18,34,55))
        thumb=cell.resize((108,108),Image.Resampling.LANCZOS)
        board.paste(thumb,(u+4,v+8),thumb)
        board.paste(icon,(u+115,v+47),icon)
        draw.text((u+7,v+115),row['name'],font=font,fill='#'+TINT[row['tone']])
        draw.text((u+7,v+135),f"{i:02}  {row['form']}",font=font,fill='#b7c7db')
        svg.append(f'<g id="power-{i:02}" transform="translate({GRID*x} {GRID*y})">')
        for group,path,edge in layers:
            coords=' '.join(f'{a:.3f},{b:.3f}' for a,b in path)
            svg.append(f'<polygon fill="#{bytes(colors[group]).hex()}" stroke="#08101d" stroke-width="{edge*2:g}" stroke-linejoin="round" paint-order="stroke" points="{coords}"/>')
        svg.append('</g>')
    svg.append('</svg>')
    source='\n'.join(svg)+'\n'
    assert len(rows)==ROWS*COLS==288
    if check:
        with Image.open(ATLAS) as old:
            assert old.size==screen.size and old.mode=='RGBA' and old.tobytes()==screen.tobytes()
        assert SVG.read_text(encoding='utf-8')==source
    else:
        screen.save(ATLAS,optimize=True)
        SVG.write_text(source,encoding='utf-8',newline='\n')
    PROOFS.mkdir(parents=True,exist_ok=True)
    board.save(PROOFS/'CallingGlyphs-proof.png')
    print('Glyphs OK | 288 active power drawings | 18 x 16 | 160px | 34px contrast and uniqueness')

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--check',action='store_true')
    bake(cli.parse_args().check)

