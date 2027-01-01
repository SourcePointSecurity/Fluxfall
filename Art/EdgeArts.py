"""Original action insignia for melee techniques. Index = family * 2 + form.

python -B Art/EdgeArts.py [--check]. Reuses the Fluxfall cold metal and
enamel renderer. Every silhouette below is specific to this set.
"""
from pathlib import Path
import os,re,sys
sys.dont_write_bytecode=True
os.environ['OMP_NUM_THREADS']='1'
os.environ['OPENBLAS_NUM_THREADS']='1'
base=Path(__file__).resolve().parents[1]
root=base if (base/'Art/CallingMarks.py').is_file() else base.parents[2]
sys.path.insert(0,str(root/'Art'))
from CallingMarks import (GRID,SIZE,INK,DEEP,SHADE,BODY,LIGHT,BRASS,IVORY,
                          WHITE,points,spin,star,circle,palette,make_tile)
from CallingGlyphs import ribbon,ellipse_arc
ASSET=base/'Content/Portraits/EdgeArts.png'
SVG=Path(__file__).with_suffix('.svg')
PROOFS=root/'Saved/ArmatureChecks/Techniques' if root==base else base/'QA/Study'
TINT=('48e2cd','8ce9dd','ff8b50','ff724c','70b2ff','9b8aff','ff6951','ff555f',
      '44e8ed','62c2ff','94d761','cc7eae','ffbb49','ff9256','b998ff','ffcd64',
      'ff8742','ffaf46','9993ff','53dbf4','5fa7f3','8086ed','44e4b1','41bada',
      '78dfc5','65ccee','ff6786','fe729f','ef9158','ffbf56','9180ec','b489f7',
      '7da9ff','a0cdfd','ff705c','f97754','5bdadd','71c9f1','9fb65a','abed75',
      'efa853','fec45c','fb7d54','ff9869','d48af5','9da5ff','48c9ff','7a9cfb',
      'ff9d51','ffc160','92cb6c','57debb','65a7ff','ff9356','c797ff','be77ff',
      '5be4de','5fc3ff','ffa482','f76d86')
COLS,ROWS=4,15

def crest(i):
    layers=[]
    def p(c,d,w=2.,a=0):
        layers.append((c,spin(d,a) if a else points(d),w))
    def pair(c,d,w=2.):
        p(c,d,w)
        p(c,[(128-x,y) for x,y in points(d)],w)
    def gem(x,y,u,v,c=IVORY):
        p(c,[(x-u,y),(x,y-v),(x+u,y),(x,y+v)],1.65)
        p(BRASS if c==IVORY else DEEP,[(x,y-v+2),(x+u-1.5,y),(x,y+v-2)],0)
    def spark(x,y,r,c=WHITE):
        p(c,star(x,y,r,r*.34,4),1.55)
    def bolt(x,y,s,a=0,c=IVORY):
        d=[(x+u*s,y+v*s) for u,v in ((5,-26),(-16,4),(-3,5),(-8,25),(17,-7),(3,-6))]
        p(c,spin(d,a,x,y),1.75)
    def rod(d,r,a=0):
        p(BRASS,[(64-r,d),(64+r,d),(64+r*.75,110),(64,117),(64-r*.75,110)],2.3,a)
        p(IVORY,[(64-r+2,d+1),(64-1,d+1),(63,108),(65-r,107)],0,a)
    def edge(a):
        rod(51,7,a)
        p(BODY,'M64 10 L78 43 71 81 57 81 50 43',2.5,a)
        p(SHADE,'M64 18 L75 43 68 78 64 77',0,a)
        p(IVORY,'M64 12 L65 63 56 47',0,a)
        p(BRASS,'M39 68 L60 75 68 75 89 68 83 83 64 88 45 83',2.,a)
        p(WHITE,'M64 71 L72 80 64 88 56 80',1.5,a)
    def spear(a):
        rod(30,6,a)
        p(BODY,'M64 10 L79 50 68 44 64 57 60 44 49 50',2.25,a)
        p(LIGHT,'M64 15 L63 42 54 45',0,a)
        p(SHADE,'M64 19 L75 45 66 41',0,a)
        p(IVORY,'M56 51 L72 51 70 61 58 61',1.45,a)
    def hammer(a):
        rod(34,7,a)
        p(BODY,'M21 33 L32 24 96 24 107 33 107 55 98 63 31 63 21 55',2.5,a)
        p(LIGHT,'M26 35 L35 27 90 27 80 35',0,a)
        p(SHADE,'M37 51 L95 50 104 40 104 54 96 60 32 60 25 54',0,a)
        p(IVORY,'M44 21 L84 21 79 65 49 65',2.,a)
        p(BRASS,'M57 30 L71 30 75 60 53 60',0,a)
        p(DEEP,'M64 30 L72 39 64 56 56 39',1.2,a)
        p(WHITE,'M64 33 L68 39 64 46',0,a)
    def dawnwheel(x,y,s):
        # Six sharpened brass fins. A clear central aperture keeps the
        # disc legible at both 38 px in the guide and in the weapon HUD.
        def face(c,d,w=2.,a=0):
            p(c,[(x+u*s,y+v*s) for u,v in spin(d,a,0,0)],w)
        for a in range(0,360,60):
            face(BODY,'M-22 -19 Q-9 -40 17 -41 L6 -31 14 -18 4 -8',1.65,a)
            face(IVORY,'M-19 -20 Q-7 -38 16 -40 L6 -32 Q-4 -31 -19 -20',0,a)
        p(BRASS,circle(x,y,24*s,36),1.7)
        p(INK,circle(x,y,14*s,32),.9)
        p(LIGHT,ribbon(x,y,22*s,4*s,200,307),0)
    if i==0:
        p(BODY,'M11 86 Q15 40 72 28 C40 50 34 72 48 86 Q77 111 117 66 Q94 123 55 111 Q25 104 29 74',2.35)
        p(LIGHT,'M32 76 Q46 111 90 98 Q47 124 32 76',0)
        edge(41)
        spark(40,26,10)
    elif i==1:
        p(BODY,ribbon(64,60,42,10,14,158),2.1)
        p(BODY,ribbon(64,60,42,10,192,343),2.1)
        pair(BRASS,'M8 60 L30 51 43 60 30 69')
        edge(0)
        gem(64,47,10,13)
    elif i==2:
        p(BODY,ellipse_arc(64,90,51,23,.25,0,360),1.85)
        p(IVORY,'M23 95 L42 83 53 88 71 77 95 93 80 91 69 96 51 94',1.35)
        hammer(-148)
        p(BRASS,'M13 41 L29 50 26 66 14 59')
        spark(98,60,12)
    elif i==3:
        pair(BODY,'M14 69 L46 77 54 107 32 98 27 87 19 91')
        pair(LIGHT,'M21 78 L43 83 47 98 34 93',0)
        hammer(16)
        bolt(64,86,.82,13)
    elif i==4:
        p(BODY,'M10 87 L41 47 52 58 91 24 86 45 114 40 83 79 72 69 32 103 39 80')
        for x,y in ((21,91),(63,63),(103,29)):
            p(BRASS,circle(x,y,12),2)
            p(DEEP,circle(x,y,6),0)
        bolt(65,66,1.62,16)
    elif i==5:
        p(BODY,ribbon(64,60,46,10,4,160),2)
        p(BODY,ribbon(64,60,46,10,184,341),2)
        pair(IVORY,'M9 55 L21 40 33 56')
        pair(BRASS,'M15 75 L29 75 26 89')
        bolt(64,59,1.45,-8)
        gem(64,105,11,11,BODY)
    elif i==6:
        p(BODY,ribbon(64,63,49,7,29,157),1.8)
        p(LIGHT,ribbon(64,63,49,7,206,338),1.8)
        rod(22,7,39)
        for a in (39,219):
            p(BODY,'M32 17 Q55 37 62 43 L62 72 Q38 70 21 87 Q4 55 32 17',2.1,a)
            p(IVORY,'M32 17 Q13 55 24 83 L34 74 Q23 53 41 26',0,a)
            p(SHADE,'M42 33 L58 43 58 65 32 71 Q34 47 42 33',0,a)
        gem(64,63,13,15)
    elif i==7:
        p(BRASS,'M82 110 L111 16 98 18 60 115')
        rod(24,7,-40)
        p(BODY,'M20 40 L53 16 69 33 65 42 83 49 Q66 87 19 79 Q36 66 32 54')
        p(IVORY,'M18 78 Q62 82 83 49 L68 43 Q54 67 26 69',1.6)
        gem(44,40,9,12)
        spark(96,84,13)
    elif i==8:
        pair(BODY,'M20 99 L46 24 43 70 28 105')
        pair(LIGHT,'M12 74 L30 29 26 53')
        spear(0)
        pair(IVORY,'M43 111 L52 73 53 98',1.4)
    elif i==9:
        p(BODY,ellipse_arc(64,84,47,19,.28,4,175),1.6)
        for a in (-39,39):spear(a)
        gem(64,65,8,10)
        spark(64,20,11)
    elif i==10:
        for x in (39,56,73,89):
            p(SHADE,[(x-18,31),(x-12,31),(x+13,75),(x+7,75)],1.)
            p(BRASS,[(x+13,31),(x+7,31),(x-18,75),(x-12,75)],1.)
        p(BODY,'M20 88 C-7 36 41 5 78 18 C100 19 120 44 104 80 Q98 96 75 98 L52 116 40 99 64 80 Q96 79 97 55 C91 24 48 26 36 52 L43 46')
        p(IVORY,'M19 85 Q-3 28 62 17 Q19 32 30 61',0)
        gem(64,93,10,11)
    elif i==11:
        p(BODY,'M34 19 Q9 82 62 86 Q102 85 95 28 C144 89 61 137 24 91 L13 69 Q7 41 34 19')
        p(IVORY,'M19 64 Q58 125 103 68 Q75 122 30 91',0)
        p(BRASS,'M63 10 C59 32 42 36 41 55 Q41 77 64 77 Q88 77 87 55 C86 36 69 32 63 10')
        p(IVORY,'M61 31 Q38 58 58 68 Q53 53 61 31',0)
        p(BODY,'M60 85 L69 85 80 110 64 116 48 110')
    elif i==12:
        p(BODY,'M39 48 L88 48 98 111 32 111')
        for j in range(3):
            p(BRASS,[(29,72+14*j),(99,72+14*j),(104,80+14*j),(24,80+14*j)],1.5)
        p(DEEP,'M15 45 L21 25 94 18 108 37 102 65 31 76',2.1)
        for j in range(4):
            x,y=21+j*21,26-j*2
            p(BODY,[(x,y),(x+8,y-7),(x+17,y-4),(x+19,y+20),(x+1,y+22)],1.7)
            p(IVORY,[(x+2,y),(x+8,y-5),(x+16,y-3),(x+16,y+7),(x+3,y+9)],0)
        p(IVORY,'M106 42 L110 61 81 75 54 66 64 52 83 52')
        gem(64,86,11,14,BODY)
    elif i==13:
        for a in (-37,0,37):
            p(BODY,'M64 9 L78 30 69 29 69 61 59 61 59 29 50 30',1.8,a)
            p(IVORY,'M64 13 L74 27 65 24 54 27',0,a)
        p(BODY,'M25 71 L37 56 83 56 96 65 99 87 84 115 42 115')
        p(IVORY,'M32 67 L90 67 92 79 32 79',1.9)
        p(BRASS,'M33 91 L82 91 84 104 38 104')
        gem(59,79,11,16)
    elif i==14:
        pair(BODY,'M28 29 L44 45 44 81 20 66')
        pair(LIGHT,'M12 75 L34 82 44 102 26 96',1.9)
        edge(0)
        gem(64,51,12,21)
        pair(IVORY,'M39 14 L53 27 48 36')
    elif i==15:
        p(BODY,star(64,56,48,34,12),2.)
        p(IVORY,circle(64,56,32,48),1.8)
        p(BRASS,circle(64,56,24,48),0)
        p(DEEP,'M14 67 Q64 53 114 66 L90 79 42 79',1.8)
        edge(-35)
        spark(87,48,13)
    elif i==16:
        # The narrow flight line bends back into an ivory arrowhead.
        p(SHADE,'M13 73 L48 31 79 25 52 55',1.85)
        p(BODY,'M10 94 L57 48 69 67 34 84',1.85)
        p(BODY,'M109 61 Q121 105 48 106 L54 93 Q109 88 109 61',1.8)
        p(LIGHT,'M65 97 Q99 95 108 79 Q100 98 62 101',0)
        p(IVORY,'M21 100 L61 84 54 98 61 116',1.9)
        dawnwheel(74,51,.94)
        spark(25,35,12)
    elif i==17:
        # A tilted orbit passes behind the hub, then crosses the near rim.
        p(IVORY,ellipse_arc(64,64,57,20,.34,180,360),1.8,-27)
        dawnwheel(64,64,1.18)
        p(IVORY,ellipse_arc(64,64,57,21,.43,0,180),1.8,-27)
        p(BRASS,ellipse_arc(64,64,56,19,.25,14,157),0,-27)
        p(BODY,circle(27,93,11,18),1.8)
        spark(27,93,8)
        spark(104,30,12)
    elif i==18:
        # A storm front settles over three different lightning strikes.
        p(BODY,'M22 63 C1 53 10 25 34 29 C42 2 79 4 88 24 C115 21 129 52 104 63 L84 63 74 55 54 63',2.4)
        p(LIGHT,'M18 54 Q10 32 37 34 Q45 10 68 15 Q48 20 45 43 Q25 37 18 54',0)
        p(SHADE,'M74 19 Q84 23 86 34 Q112 25 111 49 Q81 42 66 60',0)
        pair(BRASS,'M24 59 L41 59 32 73 42 73 13 95 21 78 12 78',1.8)
        p(IVORY,'M57 40 L87 40 70 68 89 68 43 117 54 82 36 82',2.4)
        p(BRASS,'M66 44 L81 44 64 72 81 72 49 108 63 76 51 76',0)
        spark(97,100,12)
    elif i==19:
        p(BRASS,circle(64,24,14),1.8)
        p(DEEP,circle(64,24,7),0)
        pair(BODY,'M22 44 Q6 73 32 97 L26 107 Q-4 70 22 44',1.85)
        p(SHADE,'M28 47 L100 47 88 97 64 113 40 97',2.1)
        p(BODY,'M39 49 L89 49 82 89 64 99 46 89',1.3)
        p(LIGHT,'M43 52 L62 53 49 81',0)
        p(BODY,'M22 46 Q51 34 52 28 L76 28 Q77 34 106 46 64 56 22 46',2.)
        p(LIGHT,'M39 43 L57 32 66 31 57 44',0)
        p(IVORY,'M58 54 L70 54 70 65 82 65 82 77 70 77 70 90 58 90 58 77 46 77 46 65 58 65',1.7)
        p(BRASS,'M35 90 Q64 102 93 90 L88 104 64 112 40 104',1.85)
        gem(64,106,10,11,BODY)
        spark(108,31,9)
    elif i==20:
        # A rook in the face of a travelling kite shield.
        pair(BODY,'M10 31 L31 42 34 87 14 71',1.8)
        pair(LIGHT,'M14 38 L27 46 28 53 16 47',0)
        pair(BRASS,'M11 79 L34 93 46 109 24 99',1.65)
        p(IVORY,'M24 26 L48 26 64 12 80 26 104 26 Q104 90 64 116 Q24 90 24 26',2.25)
        p(BRASS,'M64 18 L78 30 100 30 Q97 89 64 111',0)
        p(BODY,'M33 35 L50 35 64 24 78 35 95 35 Q93 81 64 104 Q35 81 33 35',1.6)
        p(SHADE,'M64 27 L77 37 92 37 Q90 76 64 101',0)
        p(IVORY,'M44 43 L54 43 54 52 59 52 59 40 69 40 69 52 74 52 74 43 84 43 84 58 77 64 79 82 49 82 51 64 44 58',1.8)
        p(BRASS,'M54 63 L74 63 76 79 52 79',0)
        p(DEEP,'M59 82 L59 74 Q64 65 69 74 L69 82',1.05)
    elif i==21:
        pair(BODY,'M25 34 Q-5 61 26 90 L31 81 Q17 64 31 45',1.85)
        pair(LIGHT,'M21 42 Q9 62 22 79 Q3 63 21 42',0)
        p(BODY,'M29 36 L29 15 43 15 43 24 55 24 55 10 73 10 73 24 85 24 85 15 99 15 99 36 85 47 43 47',2.15)
        p(LIGHT,'M33 32 L93 32 83 39 43 39',0)
        p(BRASS,circle(64,101,13),1.9)
        p(BRASS,'M25 93 Q41 79 41 61 C41 30 87 30 87 61 Q87 79 103 93',2.35)
        p(IVORY,'M39 87 Q47 73 47 59 Q48 45 63 44 Q53 54 57 86',0)
        p(BODY,'M25 87 Q64 80 103 87 L107 98 Q64 94 21 98',2.05)
        gem(64,59,9,13,BODY)
    elif i==22:
        # A lash doubles back on itself. The tip points toward the grip.
        p(BODY,'M22 83 C15 18 63 1 99 25 C135 48 108 98 75 79 L81 65 C100 77 114 40 85 34 C52 24 40 49 40 78',2.25)
        p(LIGHT,'M26 69 C21 33 58 5 92 24 C55 18 37 35 26 69',0)
        p(SHADE,'M102 42 C117 57 106 88 79 77 L83 69 Q105 75 102 42',0)
        p(IVORY,'M44 82 L85 48 78 67 90 87',2.05)
        p(BRASS,'M49 80 L76 71 86 84',0)
        p(BRASS,'M27 64 L43 74 28 114 15 112 12 103',2.0)
        p(BODY,'M18 63 L47 69 48 81 17 75',1.95)
        for j in range(2):
            p(SHADE,[(20-4*j,79+12*j),(37-4*j,85+12*j),(34-4*j,92+12*j),(17-4*j,86+12*j)],1.15)
        spark(77,103,12)
    elif i==23:
        # The chain closes around the stock of a sinking anchor.
        p(BODY,ribbon(64,62,52,10,157,254),2.)
        p(BODY,ribbon(64,62,52,10,286,383),2.)
        pair(LIGHT,'M17 47 Q27 21 47 16 L45 22 Q26 32 17 47',0)
        pair(BRASS,'M11 45 L25 50 22 60 9 55',1.5)
        p(BRASS,circle(64,32,20),2.)
        p(DEEP,circle(64,32,10),1.7)
        p(IVORY,'M55 49 L73 49 73 92 Q83 91 93 80 L84 77 111 65 109 95 102 89 Q94 102 77 108 L64 118 51 108 Q34 102 26 89 L19 95 17 65 44 77 35 80 Q45 91 55 92',2.2)
        p(BRASS,'M64 53 L71 53 71 96 Q86 95 99 80 Q97 97 72 104 L64 112',0)
        p(BODY,'M32 49 L96 49 90 63 38 63',1.9)
        gem(64,56,11,13)
    elif i==24:
        # A seven-leaf war fan. Pivot at the heel.
        rod(82,7)
        for a in (-54,-36,-18,0,18,36,54):
            def rib(c,v,w=0):p(c,spin(v,a,64,85),w)
            rib(BODY,'M64 97 L52 23 64 15 76 23',1.73)
            rib(LIGHT,'M64 81 L53 24 64 19')
            rib(IVORY,'M53 24 L64 15 75 24 63 21')
            rib(BRASS,'M63 85 L61 31 65 33 66 85')
        p(BRASS,circle(64,86,14))
        gem(64,86,9,11)
    elif i==25:
        pair(BODY,'M57 114 Q47 90 22 73 C-4 53 19 16 42 29 C63 43 43 65 31 51 Q34 58 29 68 Q57 57 58 93',2.18)
        pair(LIGHT,'M44 85 C13 72 4 32 34 32 C8 43 32 62 22 65',0)
        pair(BRASS,'M16 19 L31 12 63 64 50 57')
        gem(64,61,11,27)
    elif i==26:
        pair(BODY,circle(36,91,20))
        pair(DEEP,circle(36,91,9),1.)
        pair(BRASS,'M40 71 L73 47 80 59 49 89')
        pair(IVORY,'M48 64 L76 36 Q84 20 102 11 L88 49 59 73',2.1)
        pair(BODY,'M63 59 L89 35 83 50',0)
        p(BRASS,circle(64,60,14))
        gem(64,60,8,10,BODY)
    elif i==27:
        p(BODY,'M21 28 Q64 42 104 12 L94 67 110 92 Q58 76 22 113 L37 69',2.28)
        p(SHADE,'M64 37 L100 19 88 70 101 85 72 86',0)
        p(LIGHT,'M26 37 L49 47 33 93 39 70',0)
        p(DEEP,'M21 113 L58 59 43 56 104 12 65 62 81 64',1.55)
        p(IVORY,'M26 109 L64 59 50 55 102 16 61 56 75 62',0)
        pair(BRASS,'M8 46 L32 57 28 69 10 62')
        spark(104,105,12)
    elif i==28:
        rod(88,10)
        p(BRASS,'M64 10 L95 82 87 96 41 96 33 82',2.45)
        for k,(x,y) in enumerate(((52,35),(44,56),(35,78))):
            p(BODY,[(x,y),(128-x,y-14),(135-x,y-5),(x-2,y+14),(x-8,y+9)],2.)
            p(LIGHT,[(x,y),(128-x,y-14),(132-x,y-9),(x-6,y+8)],0)
        gem(64,84,9,10)
    elif i==29:
        for a in (0,120,240):
            p(BODY,'M62 61 C34 50 42 1 83 14 Q48 26 75 46 L83 35 81 65',2.22,a)
            p(LIGHT,'M51 49 Q39 18 79 15 Q47 22 51 49',0,a)
        p(BRASS,circle(64,64,19))
        gem(64,64,12,15)
        pair(IVORY,'M23 24 L33 31 23 46 12 46',1.75)
        spark(108,89,9)
    elif i==30:
        p(IVORY,ribbon(55,63,44,11,101,330),2.12)
        for x,y in ((75,21),(93,30),(104,46)):
            p(BRASS,circle(x,y,10),1.8)
            p(DEEP,circle(x,y,3),.9)
        p(BODY,star(83,78,36,25,8),2.22)
        p(LIGHT,ribbon(83,78,22,8,180,288),0)
        gem(83,78,11,17)
        spark(29,37,13,BODY)
    elif i==31:
        p(BODY,ellipse_arc(64,88,52,22,.37,0,360),2.)
        p(BRASS,'M27 21 L42 13 85 42 68 67',2.31)
        p(IVORY,'M35 23 L43 16 76 41 72 46',0)
        p(BODY,star(79,60,35,25,6),2.2)
        p(SHADE,circle(79,60,20),0)
        gem(79,60,13,18)
        pair(IVORY,'M14 54 L45 67 39 78',1.45)
        spark(53,100,13)
    elif i==32:
        for a in (26,-154):
            p(BODY,'M54 11 L74 11 72 101 56 101',2.3,a)
            p(LIGHT,'M58 17 L63 15 61 87 57 95',0,a)
            p(BRASS,'M22 37 L64 37 70 51 22 51 16 44',1.92,a)
            p(IVORY,'M19 44 L24 38 57 39 27 44',0,a)
        p(BRASS,circle(64,64,15))
        gem(64,64,9,11)
    elif i==33:
        p(BODY,ribbon(64,64,49,12,-135,131),2.4)
        p(LIGHT,ribbon(64,64,46,4,-105,14),0)
        p(BRASS,'M31 87 L52 111 13 106',1.92)
        p(IVORY,'M24 24 L92 73 85 86 17 41')
        p(BODY,'M29 29 L78 70 73 71',0)
        p(BRASS,'M41 50 L54 58 35 83 20 73')
        gem(45,52,8,12)
    elif i==34:
        for a in (0,120,240):
            p(BODY,'M23 37 Q53 4 97 22 L76 30 Q67 49 55 50 L50 39',1.94,a)
            p(IVORY,'M28 35 Q55 10 91 22 Q50 21 28 35',0,a)
        p(BRASS,star(64,64,32,24,13),1.6)
        p(DEEP,circle(64,64,14),1.2)
        gem(64,64,8,10,WHITE)
    elif i==35:
        p(IVORY,'M20 75 Q65 9 104 28 Q68 41 43 98',1.9)
        for x,y in ((37,84),(89,41)):
            p(BODY,star(x,y,31,22,11),2.)
            p(BRASS,circle(x,y,15),1.57)
            p(INK,circle(x,y,7),.95)
        spark(36,27,15)
        spark(93,91,17)
    elif i==36:
        rod(76,8)
        pair(BODY,'M16 23 L43 51 35 50 39 72 69 83 65 97 23 79',2.3)
        pair(LIGHT,'M20 31 L31 46 32 70',0)
        p(IVORY,'M64 9 L85 45 73 42 73 90 55 90 55 42 43 45',2.25)
        p(BRASS,'M64 18 L78 42 67 38 66 80',0)
        gem(64,82,14,16,BODY)
    elif i==37:
        pair(BODY,'M11 32 L48 54 36 59 74 97 64 113 22 68 15 79')
        pair(LIGHT,'M14 38 L34 61 22 57',0)
        p(IVORY,'M64 12 L82 49 71 45 71 101 57 101 57 45 46 49',2.25)
        p(BODY,ribbon(64,61,41,12,24,156),2.19)
        gem(64,99,10,14)
    elif i==38:
        p(BRASS,'M28 25 L46 16 90 16 100 26 83 46 41 46')
        for k in (0,1,2):
            p(BODY,spin('M52 34 L73 34 Q91 74 50 115 Q66 72 52 34',(k-1)*32,64,32),2.)
            p(IVORY,spin('M55 39 L65 38 Q78 65 55 105 Q69 61 55 39',(k-1)*32,64,32),0)
        gem(64,34,14,15)
    elif i==39:
        p(BODY,'M11 65 Q64 -8 117 65 Q64 138 11 65',2.34)
        p(SHADE,'M23 64 Q64 18 105 64 Q65 93 23 64',0)
        p(BRASS,circle(64,64,22),1.95)
        p(INK,'M64 45 L73 65 64 82 55 65',1.)
        p(IVORY,'M64 44 L64 60 58 66',0)
        pair(IVORY,'M50 83 L21 114 34 79',2.)
        pair(IVORY,'M50 45 L21 14 34 49',2.)
    elif i==40:
        pair(BODY,'M45 26 Q22 61 42 100 Q-16 63 45 26',2.22)
        p(IVORY,'M59 15 L69 15 72 94 64 116 56 94')
        p(BRASS,'M42 46 L64 18 86 46 79 84 49 84')
        p(BODY,'M64 32 L75 52 64 76 53 52',1.9)
        gem(64,56,6,12)
        pair(BRASS,circle(29,72,11),1.75)
    elif i==41:
        for k in (0,1,2):
            p(BODY if k!=1 else BRASS,ribbon(64,64,51-15*k,9,26,330),1.7)
        bolt(72,77,1.43,-7,IVORY)
        spark(106,72,11)
    elif i==42:
        rod(30,7,-28)
        p(BODY,'M10 66 Q37 8 96 18 L112 29 86 45 Q45 32 10 66',2.23)
        p(LIGHT,'M18 55 Q46 20 79 23 Q46 24 18 55',0)
        p(BRASS,'M49 21 L71 16 80 41 60 53',2.2)
        gem(64,35,9,12)
        p(IVORY,'M76 89 L94 54 94 73 108 69 95 85 104 111 85 96 70 115',1.85)
    elif i==43:
        p(BRASS,'M45 69 L38 11 62 37 76 10 77 44 103 26 90 79')
        p(IVORY,'M63 76 L45 25 68 57 81 38 74 76',0)
        p(BODY,star(65,79,36,26,7),2.18)
        p(SHADE,circle(65,79,20),0)
        gem(65,79,15,21)
        pair(IVORY,'M35 95 L9 78 15 100')
    elif i==44:
        pair(BODY,'M51 12 L56 33 30 40 39 73 73 93 64 111 22 82 10 31')
        pair(LIGHT,'M48 17 L49 23 18 38 25 62 14 35',0)
        pair(BRASS,'M22 73 L54 56 62 72 33 86',2.22)
        p(IVORY,circle(64,52,19),1.8)
        p(BRASS,ribbon(64,52,16,5,14,144),0)
        gem(64,92,13,17)
    elif i==45:
        for a in (0,90,180,270):
            p(BODY,'M25 31 L64 11 102 31 90 42 64 28 38 42',2.31,a)
            p(LIGHT,'M30 31 L65 15 62 22',0,a)
        p(BRASS,circle(64,64,26),2.)
        p(IVORY,circle(58,57,14),0)
        spark(59,56,10,WHITE)
    elif i==46:
        p(BODY,ribbon(64,64,47,11,0,360),2.2)
        for a in range(0,360,90):p(BRASS,'M55 19 L64 7 73 19 64 38',1.74,a)
        p(IVORY,'M26 102 L51 51 102 26 77 77',2.)
        p(BRASS,'M34 95 L62 62 94 34 74 73',0)
        gem(64,64,11,14,BODY)
    elif i==47:
        p(BODY,star(64,64,52,30,8),2.13)
        for a in (0,90,180,270):
            p(IVORY,'M64 10 L74 45 64 64 54 45',1.65,a)
            p(BRASS,'M64 18 L71 45 64 53',0,a)
        p(BRASS,circle(64,64,18),2.)
        gem(64,64,12,15,BODY)
    elif i==48:
        rod(54,12,0)
        p(BODY,'M39 77 L39 38 47 30 82 30 89 38 89 77 82 85 47 85',2.6)
        p(IVORY,'M26 12 L102 12 102 30 26 30',2.3)
        for y in (44,56,68):
            p(BRASS,[(33,y),(95,y),(95,y+6),(33,y+6)],1.74)
        pair(IVORY,'M12 51 L29 70 16 70',1.6)
    elif i==49:
        for y in (14,40,66):
            p(BODY,[(14,y+17),(64,y),(114,y+17),(64,y+10)],2.)
        bolt(64,66,1.68)
        pair(BRASS,'M11 87 L36 92 27 112')
    elif i==50:
        rod(60,8)
        for j in range(-2,3):
            x=64+j*20
            p(BODY,[(x,11+abs(j)*3),(x+7,42),(x+4,69),(x-4,69),(x-7,42)],2.)
            p(IVORY,[(x,16+abs(j)*3),(x+1,56),(x-4,42)],0)
        p(BRASS,'M18 60 L110 60 104 78 24 78')
        gem(64,69,11,13)
    elif i==51:
        for j in range(3):
            x=29+j*35
            p(BODY,[(x-8,20),(x+8,20),(x+6,81),(x+17,81),(x,111),(x-17,81),(x-6,81)],2.1)
            p(IVORY,[(x-4,23),(x+2,23),(x-2,73)],0)
        p(BRASS,'M13 18 Q64 45 115 18 L111 33 Q64 62 17 33',1.85)
    elif i==52:
        rod(53,7,35)
        p(BODY,'M25 15 C84 -8 145 45 93 88 L91 65 C98 38 70 27 49 29 L64 44 25 32',2.6)
        p(IVORY,'M35 17 Q83 9 101 43 Q74 18 35 17',0)
        gem(70,55,15,18)
        spark(25,68,10)
    elif i==53:
        p(BODY,'M12 87 Q17 16 77 14 Q121 12 115 55 Q111 94 54 89 L65 111 24 82 62 57 56 74 Q91 72 95 51 C98 24 32 16 12 87',2.35)
        p(LIGHT,'M23 53 Q54 5 101 30 Q58 19 23 53',0)
        gem(95,89,13,17)
    elif i==54:
        p(BODY,'M15 76 Q42 36 69 69 Q93 91 113 57 Q90 126 48 105 L20 91',2.6)
        p(IVORY,'M26 84 Q48 67 68 82 Q85 92 101 80 Q70 109 26 84',0)
        p(BRASS,circle(72,35,23),2.1)
        spark(72,35,13)
        spark(32,33,10)
    elif i==55:
        p(BODY,circle(64,64,43),2.2)
        p(DEEP,circle(64,64,33),1.2)
        p(IVORY,circle(48,51,19),2.)
        p(BRASS,circle(79,78,21),2.)
        for a in (0,90,180,270):p(IVORY,'M57 17 L64 7 71 17 64 27',1.7,a)
    elif i==56:
        for a in (0,120,240):
            p(BODY,'M60 67 Q22 32 78 9 Q56 33 84 45 L72 72',2.6,a)
            p(IVORY,'M58 55 Q38 28 74 15 Q51 38 58 55',0,a)
        p(BRASS,circle(64,64,17),2.15)
        gem(64,64,10,13,BODY)
    elif i==57:
        for x,y in ((31,87),(67,60),(96,29)):
            p(BODY,star(x,y,21,14,9),1.8)
            p(BRASS,circle(x,y,9),1.6)
            p(WHITE,circle(x,y,4),0)
        p(IVORY,'M12 37 L50 11 32 36 21 49',1.74)
        p(IVORY,'M74 105 L112 79 94 104 83 117',1.74)
    elif i==58:
        rod(39,7,26)
        p(BODY,'M12 78 C17 25 69 3 116 29 L92 52 Q56 27 12 78',2.2)
        p(IVORY,'M18 66 Q44 12 100 28 Q54 26 18 66',0)
        gem(83,31,14,17)
        pair(BRASS,'M16 94 L33 68 33 95 16 106')
    elif i==59:
        p(BODY,'M26 11 Q5 97 110 73 C86 131 1 109 26 11',2.6)
        p(IVORY,'M21 47 Q34 105 96 83 Q27 116 21 47',0)
        p(BRASS,'M63 19 Q58 60 110 38 Q93 92 63 62 Q47 45 63 19',2.2)
        spark(92,24,13)
    else:raise ValueError(i)
    return layers

def main(check):
    import cv2,numpy as np
    from PIL import Image,ImageDraw,ImageFont
    cv2.setNumThreads(1)
    source=(base/'Source/Flux/EdgeArtsRules.h').read_text('utf8')
    names=re.findall(r'^\s*\{"([^"]+)","[^"]+","[^"]+",EPattern::',source,re.M)
    assert len(set(names))==len(names)==len(TINT)==COLS*ROWS
    atlas=Image.new('RGBA',(COLS*SIZE,ROWS*SIZE))
    proof=Image.new('RGB',(COLS*212,ROWS*209),(7,16,27))
    pen=ImageDraw.Draw(proof)
    font=ImageFont.truetype('arialbd.ttf',17) if Path('C:/Windows/Fonts/arialbd.ttf').exists() else ImageFont.load_default()
    svg=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{COLS*SIZE}" height="{ROWS*SIZE}" viewBox="0 0 {COLS*GRID} {ROWS*GRID}">']
    examples=[]
    smallest=1e6
    for i,name in enumerate(names):
        x,y=i%COLS,i//COLS
        layers=crest(i)
        colors=palette(TINT[i])
        tile=make_tile(layers,colors)
        a,b,c,d=tile.getbbox()
        margin=min(a,b,SIZE-c,SIZE-d)
        assert margin>=6,(i,name,'outline at tile boundary',margin)
        atlas.paste(tile,(x*SIZE,y*SIZE))
        icon=tile.resize((156,156),Image.Resampling.LANCZOS)
        proof.paste(icon,(x*212+27,y*209+11),icon)
        pen.text((x*212+106,y*209+184),name,font=font,fill='#d8ebff',anchor='mm')
        thumbnail=np.asarray(tile.resize((40,40),Image.Resampling.LANCZOS),dtype=np.float32)
        luma=thumbnail[:,:,3]*thumbnail[:,:,:3].mean(axis=2)/255.
        assert (luma>98).sum()>114,(i,'low coverage')
        for other in examples:smallest=min(smallest,float(abs(luma-other).mean()))
        examples.append(luma)
        svg.append(f'<g id="edge{i:02d}" transform="translate({x*GRID} {y*GRID})"><title>{name}</title>')
        for k,out,edge in layers:
            path=' '.join(f'{u:.3f},{v:.3f}' for u,v in out)
            svg.append(f'<polygon fill="#{bytes(colors[k]).hex()}" stroke="#08101d" stroke-width="{2*edge:g}" stroke-linejoin="round" paint-order="stroke" points="{path}"/>')
        svg.append('</g>')
    svg.append('</svg>')
    assert smallest>15,smallest
    text='\n'.join(svg)+'\n'
    if check:
        with Image.open(ASSET) as old:
            assert old.size==atlas.size and old.mode=='RGBA' and old.tobytes()==atlas.tobytes()
        assert SVG.read_text('utf8')==text
    else:
        ASSET.parent.mkdir(exist_ok=True,parents=True)
        atlas.save(ASSET,optimize=True)
        SVG.write_text(text,'utf8',newline='\n')
    PROOFS.mkdir(exist_ok=True,parents=True)
    proof.save(PROOFS/'Badges.png')
    print(f'PASS {len(names)} techniques, {atlas.width}x{atlas.height} RGBA, minimum 40px luminance difference {smallest:.2f}')
if __name__=='__main__':main('--check' in sys.argv)
