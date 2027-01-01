"""Hand-shaped shoulder, profile and motion choices. No random seed here.

The signatures describe physical cuts and curves in the receiver's own space.
Each form picks a stock outline, number of actuator fingers, torsion across
its length in degrees, radial fill %, heel extension in cm, fore collar radius,
lift angle in degrees, and peak moving stroke time in milliseconds.
"""
from ArsenalDesign import FAMILIES
import ArsenalTide
from collections import namedtuple
CUTS=('Ladder','Bow','Ring','Spur','Cup','Vee','Harp','Reef','Crest','Kite','Lace','Rail')
INDEX="""
Tocsin Ladder  4  22 100  6.2 2.12 13  96
Caroler Cup    6 -11  98  2.8 2.12 18 171
Calliope Harp  9  17  91  3.7 2.75 25 292
Dulcet Rail    3 -28  79  5.4 1.86 11 387
Campana Cup    6   0 104  7.8 2.97 17 167
Rattlepin Spur 5  38  88  4.2 1.81 14  72
Timbrel Ring   8  11  96  2.1 2.62 23 210
Octave Ladder  8 -18  91  6.6 2.51 13 204
Chancery Bow   5  24  96  8.3 2.07 26 408
Bellowsong Vee 7 -33 108  5.1 3.22 29 360
Chorister Harp 4  41  84  1.6 2.27 20 166
Sorrel Reef    5 -23  94  5.8 2.25 22 147
Nectar Lace    4  39  97  2.3 2.04 20 188
Briar Bow      6  34 109  8.9 2.78 25 309
Sundew Ring    6 -25 100  3.9 2.11 11 134
Morel Cup      5  37 101  5.7 3.06 25 245
Kumquat Crest  5 -10  94  7.6 2.81 23 259
Hazel Harp     3  31  82  6.2 1.87 14 315
Wisteria Lace  8  51 110  5.9 2.57 19 114
Croton Reef    3 -26  90  4.4 1.92 18  89
Snappea Spur   5  17  95  1.4 1.83 22 181
Nightshade Kite 7 28 104  6.8 2.44 24 373
Tuyere Ladder  5  15  96  6.7 2.76 13 131
Quench Vee     4 -25  97  2.8 2.34 18 178
Riser Crest    7  12 109  5.3 2.84 24 318
Striker Cup    4  25  93  3.4 2.04 17  77
Cruet Ring     6  43 112  8.8 3.09 30 385
Kettle Lace    7 -26  92  4.6 2.45 21 127
Gritter Rail   5 -13  83  3.3 2.01 11 175
Bessemer Vee   6  29 102  7.1 2.43 18 413
Hardpan Spur   4  16 101  4.7 2.85 25 228
Swage Ladder   3  32  86  1.8 2.21 16 201
Dross Kite     6 -19 105  6.2 2.87 27 329
Nautilus Cup   9  42 111  6.5 3.19 30 382
Skate Reef     5 -13  81  4.5 1.82 16  82
Barbel Bow     4 -26 102  7.2 2.33 21 145
Murex Spur     7  48  96  2.7 2.44 19 164
Pipefish Lace  3 -23  78  4.2 1.72 17 354
Clawfoot Vee   6  24 108  5.7 3.23 23 270
Petrel Crest   4  11  96  5.1 2.08 15 336
Whalefall Reef 6  16 109  7.9 2.92 19 168
Abyssal Kite   5 -46  89  4.9 2.16 13 106
Mackerel Harp  4  14  82  3.3 1.89 15  86
Corsair Rail   6   0 100  2.2 2.46 20 240
Cowrie Reef    6 -29  92  3.3 2.63 23 260
Remora Spur    5  27  85  5.5 2.24 20 132
Paddle Bow     3 -15 105  4.1 2.68 24 231
Trawler Ladder 7  19 110  7.7 2.99 26 362
Narwhal Rail   3  49  80  5.9 1.76 14 310
Oarfish Lace   5 -51 102  8.2 2.33 26 292
Orison Ring    5  27  98  5.2 2.31 23 120
Scarab Kite    6 -27  96  2.6 2.17 24 161
Estrella Harp  6  28  90  6.4 2.33 20 143
Janus Ring     4 -18 103  3.9 2.94 22 249
Lunette Crest  4  32  97  7.8 2.44 17 414
Obelisk Rail   7   0 107  6.6 2.89 14 154
Serpentis Spur 8 -47 105  7.4 2.51 23 393
Sundial Crest  5  13  95  2.8 2.41 19 213
Nebula Lace    8  36 108  7.2 3.16 28 389
Gemina Vee     4 -31  86  5.4 2.08 13  72
Analemma Bow   6  47  98  6.1 1.93 22 101
Khepri Ring    7 -28  88  1.9 2.38 18 208
Equinox Kite   6 -22 104  5.7 3.07 21 285
Coronet Crest  7  21  93  4.6 2.35 23 106
Ananke Harp    9  16 107  8.3 2.84 15 185
Meteora Vee    5  44 102  6.7 2.89 31 375
Celestine Ring 8 -34 108  7.7 2.20 19 395
"""
Form=namedtuple('Form','cut teeth twist fill heel lip lift stroke')
def read():
    for i,line in enumerate((INDEX.strip()+'\n'+ArsenalTide.INDEX.strip()).splitlines()):
        name,cut,k,t,f,h,l,y,dt=line.split()
        assert FAMILIES[i].name==name and cut in CUTS,name
        yield Form(cut,int(k),int(t),int(f),float(h),float(l),int(y),int(dt))
FORMS=tuple(read())
assert len(FORMS)==101 and len(set(FORMS))==101
# Local pivots in centimetres. No pose sample is in world coordinates.
RIMS=(47.04,12.29,58.52,53.19)
DEPTH=(2.79,7.82,20.8,12.47)
RADII=(3.02,2.72,3.94,3.68)
HUBZ=(2.5,.78,2.5,2.5)
AXLE=(3.71,3.18,3.52,4.09)
REAR=(-14.6,-10.,-22.2,-17.4)
ZLIGHT=(2.85,3.24,2.75,2.5)
def native(index):
    d=FAMILIES[index];form=FORMS[index];s=d.port
    return (' {%d,%d,%d,%d,%d,%.3ff,%.3ff,%.3ff,%.3ff}, // %d %s'%(
        CUTS.index(form.cut),form.teeth,form.twist,form.lift,form.stroke,
        HUBZ[s],REAR[s]+.72,AXLE[s],ZLIGHT[s],67+index,d.name))
