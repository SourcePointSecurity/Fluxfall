"""Permanent identities, handling and mechanical assemblies for the seven ateliers.

One row per 9-piece rig. A row explicitly specifies the operator affinity,
service socket, trigger action and cost, flight law, charged consequence, moving
mechanism, interval (ms), capacity, contacts per pull and three sRGB enamels.
The index is the save key offset. Keep the order when retuning a row.
"""
from collections import namedtuple
import ArsenalTide

HOUSES=('Bellworks','Orchard','Cinder Hall','Undersound','Star Court','Ropewalk','Icehouse')
HALLS=(0,11,22,33,50,67,84,101)
POWER=('Rifle','Sidearm','Shotgun','Heavy','SMG','Marksman','Launcher','Energy','Bow','Oddity')
CYCLES=('Beat','Run','Focus','Rest','Repeat','Change','Rise','Fade','Burst','Low','Opening',
        'Hit','Crit','Volley','Vent','Forward','Back','Brace','Land','Reverse',
        'Hitch','Tack','Haul','Reef','Glide','Thaw','Scull','Crack')
FLIGHTS=('Line','Bore','Bank','Skip','Seed','Meteor','Spiral','Sine','Hook','Vault','Braid','Weft','Facet')
GIFTS=('Pierce','Chain','Blast','Freeze','Scorch','Quick','Needle','Return','Stagger','Execute','Surge')
MOTIONS=('Lyre','Gong','Crook','Piston','Wreath','Talon','Cage','Palm','Fin','Iris','Spire','Globe')
DATA="""
# Bellworks. Filigree brass, tuning forks and struck spring plates.
Tocsin      Rifle    0 Beat    36 Bank    Chain   Lyre   108 26 1 226568 e6ba70 7dfff3
Caroler     Sidearm  1 Repeat   1 Bore    Pierce  Gong   258 10 1 83334f ffd98d ff9761
Calliope    Shotgun  3 Volley   4 Sine    Stagger Crook  487  8 7 d66432 f5e6cd ffbf62
Dulcet      Marksman 2 Brace   49 Line    Needle  Spire  694  6 1 364c84 ccdfeb 6effed
Campana     Heavy    3 Vent     6 Bank    Blast   Piston 142 46 1 6d3932 ecb659 ffe16d
Rattlepin   SMG      0 Burst    4 Braid   Quick   Cage    69 32 1 bd4a35 99d8d9 fff3ae
Timbrel     Oddity   1 Low      3 Hook    Return  Iris   345 13 3 3c386a ebb76d feb3f7
Octave      Energy   2 Focus   53 Spiral  Surge   Globe  324 15 1 1c4961 c1b5ee 76cdff
Chancery    Bow      2 Rest    58 Vault   Freeze  Wreath 749  5 1 a8612b 2e5155 8bfff1
Bellowsong  Launcher 3 Opening  1 Meteor  Scorch  Palm   861  5 1 323e5a f4ab57 ff6851
Chorister   Sidearm  1 Change   1 Braid   Execute Fin    213 14 3 e9d9b6 72313a fff171
# Orchard. Ceramic leaves, fluted pods, peach lacquer and thorn combs.
Sorrel      Rifle    0 Hit      3 Seed    Blast   Palm   147 23 1 507331 e1c281 f2ff92
Nectar      Sidearm  1 Rise     1 Sine    Surge   Wreath 235 12 1 d88350 3d3335 ffee99
Briar       Bow      2 Rest    64 Braid   Pierce  Talon  560  7 3 45663a ecab85 affa76
Sundew      Energy   0 Run    112 Spiral  Return  Globe  121 24 1 754e93 ffcdb0 ff7ed3
Morel       Shotgun  3 Forward 83 Skip    Blast   Cage   595  7 5 8c5440 f2daaf ffd27c
Kumquat     Launcher 3 Burst    2 Seed    Scorch  Gong   583  7 1 d3631c a7d6b0 fff97a
Hazel       Marksman 2 Crit     1 Bore    Freeze  Lyre   517  7 1 aa7632 283753 98fff9
Wisteria    Heavy    3 Vent     8 Sine    Needle  Crook  110 48 3 654381 d7efed f4a9ff
Croton      SMG      0 Back    99 Line    Chain   Fin     78 34 1 aa4537 45543a ffb456
Snappea     Oddity   1 Reverse  1 Hook    Quick   Talon  307  9 3 43683d f5cf86 a7ff62
Nightshade  Bow      2 Land     1 Vault   Stagger Iris   667  6 1 432950 c680ab de9fff
# Cinder Hall. Open furnaces, compression rails and hammer fins.
Tuyere      Heavy    3 Beat    44 Bore    Scorch  Piston 138 43 1 504338 d79851 ff743f
Quench      Sidearm  1 Fade     1 Bank    Freeze  Fin    233 13 1 206282 e6ddd8 45eaff
Riser       Shotgun  3 Rise     1 Line    Pierce  Spire  532  8 7 5d3348 e19238 ffd253
Striker     SMG      0 Burst    5 Spiral  Blast   Gong    76 40 1 b93d22 202b3d ffc260
Cruet       Launcher 3 Repeat   1 Meteor  Freeze  Globe  784  6 1 3b5f6e d5b879 44ecff
Kettle      Energy   0 Focus   48 Sine    Scorch  Cage   154 27 1 902d27 d98741 fff8a1
Gritter     Rifle    0 Crit     1 Bank    Return  Crook  167 18 1 7f653f 303539 ff9d42
Bessemer    Marksman 2 Opening  1 Bore    Execute Iris   749  7 1 e09d60 392f42 ff5748
Hardpan     Oddity   3 Land     1 Skip    Blast   Talon  515 10 3 69422d ebc76f ff9632
Swage       Sidearm  1 Back    71 Seed    Surge   Palm   292 10 1 5b6778 b55a3b ffdd77
Dross       Launcher 2 Low      2 Vault   Scorch  Lyre   630  7 1 363034 cc7e58 ff6c31
# Undersound. Shell inlay, pressure vessels and folding hydrofoils.
Nautilus    Launcher 3 Rest    74 Meteor  Chain   Globe  863  5 1 22685f f1c192 92fff2
Skate       SMG      0 Run    136 Sine    Freeze  Fin     72 34 1 326bb1 e9d1ac 65ebff
Barbel      Rifle    0 Reverse  1 Braid   Blast   Talon  171 22 3 63524f e8cf97 95ffe5
Murex       Sidearm  1 Repeat   1 Spiral  Scorch  Spire  276 11 1 842a6d f3dae4 ff84cb
Pipefish    Marksman 2 Focus   61 Hook    Pierce  Crook  583  8 1 227363 eeb75d 61f6ca
Clawfoot    Shotgun  3 Volley   5 Bore    Execute Talon  581  7 9 a83f31 ebcfae ffb063
Petrel      Bow      2 Forward 97 Vault   Quick   Lyre   635  8 3 226668 f3ecce 95fcff
Whalefall   Heavy    3 Low      9 Seed    Blast   Wreath 161 37 1 323953 96afcc 929fff
Abyssal     Energy   0 Vent     7 Spiral  Pierce  Iris    93 32 1 222944 3f8c97 47fff7
Mackerel    SMG      0 Change   1 Hook    Quick   Cage    81 36 1 4777a0 d3e4da 98f7a2
Corsair     Sidearm  1 Beat    51 Bank    Stagger Piston 338  8 1 69393d dcac78 ffbe5f
Cowrie      Oddity   1 Opening  1 Skip    Surge   Gong   375 11 3 f1e6c2 795066 84ecd6
Remora      Rifle    0 Hit      4 Line    Return  Palm   123 26 1 18506c c5c9ea 7be7ff
Paddle      Shotgun  3 Fade     1 Braid   Freeze  Fin    430 10 5 284777 f5ad7e 96f6ff
Trawler     Launcher 3 Brace   44 Skip    Pierce  Cage   683  7 1 386264 f8c458 65ffc4
Narwhal     Marksman 2 Crit     1 Line    Chain   Spire  595  7 1 a3ccdf 1e3d6b 66b6ff
Oarfish     Bow      2 Back   103 Sine    Needle  Wreath 552  8 3 8e4e69 ebc9b3 ff92cf
# Star Court. Lacquer, nested orbitals, split lenses and comet tails.
Orison      Energy   0 Beat    42 Spiral  Surge   Globe  145 28 1 5d3f93 e6b575 f597ff
Scarab      Sidearm  1 Run     92 Braid   Stagger Iris   238 10 3 177b74 f2b95d 90fff1
Estrella    Rifle    0 Rest    41 Bank    Pierce  Spire  139 27 1 2d418e d2ddeb 87bdff
Janus       Shotgun  3 Change   1 Sine    Chain   Gong   493  8 7 645980 e6c07d 9fffe2
Lunette     Marksman 2 Focus   64 Line    Execute Wreath 738  6 1 dfe3d6 324e87 8dd3ff
Obelisk     Heavy    3 Burst    3 Bore    Needle  Piston 177 36 1 493548 e6b175 ffc170
Serpentis   Bow      2 Repeat   1 Hook    Blast   Crook  646  6 1 266257 d9c879 c8ff9c
Sundial     Oddity   1 Rise     1 Spiral  Quick   Lyre   301 12 1 cd823e 5c3447 ffe789
Nebula      Launcher 3 Volley   2 Seed    Freeze  Palm   623  7 3 604e90 e5cadd beaeff
Gemina      SMG      0 Fade     1 Hook    Return  Talon   68 37 3 832f5f e7ac98 ff98b2
Analemma    Energy   0 Hit      5 Braid   Chain   Cage    96 29 1 354275 afb0e0 76ffe1
Khepri      Sidearm  1 Brace   32 Vault   Needle  Fin    257 11 1 693546 d38e4b fff37e
Equinox     Shotgun  3 Reverse  1 Bank    Stagger Wreath 638  8 5 434676 75aaa9 81fff4
Coronet     Rifle    0 Land     1 Line    Quick   Iris   120 24 1 912449 e9bc68 fff594
Ananke      Heavy    3 Vent     9 Meteor  Execute Gong   235 29 1 404461 b6bbd6 e497ff
Meteora     Launcher 2 Opening  1 Seed    Surge   Spire  804  5 1 9e4536 f6c685 ff836c
Celestine   Marksman 2 Low      2 Spiral  Pierce  Globe  786  6 1 2e3765 f1e5c9 75dcff
"""
Family=namedtuple('Family','name arm port cycle cost flight gift motion rate mag pellets body trim glow')
def records():
    for line in (DATA+ArsenalTide.DATA).splitlines():
        if not line.strip() or line.startswith('#'): continue
        a=line.split()
        for i in (2,4,8,9,10):a[i]=int(a[i])
        yield Family(*a)
FAMILIES=tuple(records())
NAMES=[a.name.lower() for a in FAMILIES]
SOCKETS=[a.port+53 for a in FAMILIES]
def house(i):
    return next(h for h in range(len(HOUSES)) if HALLS[h]<=i<HALLS[h+1])
def first(i):
    return 560+i*8+min(i,24)+min(8,max(0,i-67))
def variants(i):
    return first(i+1)-first(i)
def audit():
    assert len(FAMILIES)==101 and first(67)==1120 and first(101)==1400
    for bank,field in ((CYCLES,'cycle'),(FLIGHTS,'flight'),(GIFTS,'gift'),(MOTIONS,'motion'),(POWER,'arm')):
        assert set(bank)=={getattr(v,field) for v in FAMILIES}
    assert len({(v.cycle,v.flight,v.gift) for v in FAMILIES})==101
    assert len(set(NAMES))==101 and len({v.glow for v in FAMILIES})==101
    for v in FAMILIES:
        assert v.port in range(4) and v.pellets in (1,3,5,7,9)
        assert v.rate>=62 and v.mag>=5
        if v.cycle=='Volley':assert v.pellets>=v.cost
        for color in (v.trim,v.body,v.glow):assert len(bytes.fromhex(color))==3
if __name__=='__main__':
    audit()
    print('Verified',len(FAMILIES),'designs and',first(len(FAMILIES))-first(0),'permanent IDs.')
