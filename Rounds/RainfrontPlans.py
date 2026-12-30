"""Build and check the original regional block plans for Fluxfall Highwater."""
from pathlib import Path
from collections import Counter
import argparse, re, hashlib
TARGET=Path(__file__).resolve().parents[1]/"Source/Flux/RainfrontPlans.h"
# The ten regional route books are read across, in geographical order.
BOOKS=[
("Azure Baths",0,"""Seahorse Basin|Petrel Pumps|The Blue Hypocaust|Ceramic Mile|Tin Roof Baths|Seaglass Concourse|Azure Caldera|Geyser Opera|Bathhouse Arcade|Saltmilk Pier|Gemstone Pumps|Turquoise Spa|Seaclock Temple|Pearl Lock|The Drowned Plaza|Fountain Twelve"""),
("Rift Kilns",1,"""Crucible Cut|Cinderbow|Heart of the Seam|Ember Intake|The Heat Bridge|Furnace Rings|Rivet Forge|The Meltwater Pits|Burnt Clay Rise|Vitrified Stack|Basalt Gauntlet|Kiln Ward|Blackiron Pour|Glowglass Gorge|Red Quarry|Pyre Station"""),
("Monsoon Steps",3,"""Mangrove Chase|Sloth Canopy|Hanging Walk|Kingfisher Bastion|The Flood Gardens|Pollen Stair|Reedlight|Lower Parakeet|Rain Barrel City|Floodfruit Rise|Sunken Bamboo|Wet Lanterns|Agave Reach|Leafcutter Run|Iguana Bay|Moss Coil"""),
("Sunveil Dunes",1,"""Sundial Depot|Ochre Station|Cleft Caravan|Sunstroke Mile|Caravanserai|Kite Strings|Brass Caravan|The Last Well|Mirage Spur|Amber Oasis|Tailwind Trench|Dune Cathedral|Glass Nomad|Buried Atrium|Windblown Quarry|Painted Mesas"""),
("Blueglass Dam",2,"""Nine Icefalls|Pale Turbine|Underfrost|Powder Switch|The Arctic Locks|Loon Reservoir|Freshwater Span|Glacier Valve|The Last Floe|Permafrost Piers|Winter Rail|Snowshoe Landing|Snowmelt Narrows|Salt Ice Works|Pine Cone Weir|Boreal Channel"""),
("Skyhook League",0,"""The Flying Oval|East Bleachers|Copper Derby|Clearvault Open|Pit Row|The Lineout|The First Lap|Gull Coliseum|Victory Turn|The Long Jump|The Qualifier|Empty Stands|The Crown Match|Final Heat|Red Corner|Aerial Bowl"""),
("Helios Abbey",3,"""Gilt Reliquary|Organ Walk|Pilgrim Heights|Ashen Gallery|Chime School|Golden Spire|Sun King Organ|Courtyard of Hours|High Cloister|The Quiet Choir|Old Sun Chapel|The Nave|Statue of Noon|Law of Brass|Lacquer Sanctuary|Rosewindow Court"""),
("Midnight Shoal",2,"""Ghost Trawlers|Squidlight Point|Abyssal Street|Lantern Eels|King Crab Island|Moonlit Mooring|Turtle Rock|The Siren Buoy|Bone Coral|Deep Keel|Tidewatch Row|Mackerel Strait|Whalefall|Night Ferry|Ship Grave|Moon Pearl"""),
("Rain Bazaar",3,"""Teahouse Keys|Tenement Glow|Gentle Static|The Lantern Cut|Green Carriage|Tower of Signs|Nightjar Alley|Umbrella Square|Sleepless Arcade|Flower Cart|Drum Street|Lotus Lanterns|Bandstand Downpour|Cobbler Lane|Incense Gate"""),
("Lodestone Range",0,"""Copper Compass|Magnetic Crest|Coppercoil Pass|Signal Nursery|The Travelling Storm|North Array|The Anchor Slopes|Ion Orchard|Compass Bluff|Horizon Laboratory|Dead Compass|Static Ascent|True North|Field Observatory|Weather Kite""")]
ROUTES="""switchyard conch longwall diamond wheel pitch fork ring
saddle gantry terraces millrace cruciform culvert oblique canal""".split()

def key(i, label):
    return int.from_bytes(hashlib.blake2s(f"Wake7/{i}/{label}".encode(),digest_size=8).digest(),'little')

def ribbon(k,x,y):
    # Topologies follow actual lanes through the blocks. Corners may be
    # split by a covered arcade, never a blind wall without a way around.
    a,b=abs(x),abs(y)
    if k==0:return (y in (-3,0,3)) or (x in (-1,1) and b<4)
    if k==1:return (max(a,b)==3 and (x,y)!=(-3,2)) or (y==1 and -3<=x<=1) or (x==1 and -1<=y<=1)
    if k==2:return (a==3 or y==(1 if x<0 else -1)) or (x==0 and b<=1)
    if k==3:return a+b in (3,4)
    if k==4:return x==0 or (max(a,b)==2) or (a==b and a>2)
    if k==5:return (a==2 and b<=3) or (b==3 and a<2) or (y==0 and a<2)
    if k==6:return y==0 and x<=1 or x==1 or (x>=1 and b==2) or (x==-3 and b<=2)
    if k==7:return max(a,b)==4 or (x==0 and b<4)
    if k==8:return y==((a*a+1)//4)-2 or y==2-((a*a+1)//4) or (a==0 and b<=2)
    if k==9:return x in (-3,2) or (y in (-1,2) and -3<=x<=2)
    if k==10:return y==(-2 if x<-1 else 0 if x<=1 else 2) or (a==1 and b<=2)
    if k==11:return (x<0 and y==-2) or (y>0 and x==-2) or (x>0 and y==2) or (y<0 and x==2) or (max(a,b)==1)
    if k==12:return a==0 or b==0 or max(a,b)==3 and min(a,b)<=1
    if k==13:return y in (-1,1) or (x in (-3,3) and b>=1)
    if k==14:return abs(y-x)<2 or y==-x
    return x in (-1,1) or (y in (-2,2) and a>=1)

def chart(i):
    r=i%10
    k=i//10
    cells=[(x,y) for x in range(-4,5) for y in range(-4,5)]
    grid={(x,y):('-' if ribbon(k,x,y) else '.') for x,y in cells}
    for x,y in cells:
        if grid[x,y]=='-' and grid.get((x,y+1))=='-' and grid.get((x+1,y))!='-':
            grid[x,y]='|'
    grid[0,0]='S'
    grid[1,0]='>'
    for x in (-2,2):
        for y in (-2,2):
            grid[x,y]='@'
    # Keep both sightlines from the arrival pad wide. Defended ramps
    # and gatehouses are farther out, and cardinal routes stay walkable.
    for n,pt in enumerate([(-1,0),(0,1),(0,-1)]):
        grid[pt]='|' if n else '-'
    for j in range(4):
        delta=key(i,str(j))%3-1
        x,y=(2,delta)
        for _ in range(j):
            x,y=-y,x
        grid[x,y]='~'
    def free(pt):
        return grid.get(pt) in ('.','-','|')
    def roll(tag, choices):
        return min(choices,key=lambda v:key(i,f"{tag}/{v}"))
    # Two-cell accessible concourses, one northern and one southern.
    for sign in (-1,1):
        pairs=[(x,y*sign) for y in (3,4) for x in range(-4,4)]
        x,y=roll('p',sorted(pairs,key=lambda p:(grid[p]!='.')+(grid[p[0]+1,p[1]]!='.'))[:6])
        grid[x,y]='P'
        grid[x+1,y]='p'
    # A pair of independent firing overlooks. Each is a traversable
    # ramp (360 cm of rise), oriented against a different approach.
    for dx,dy,a,b in [(1,0,'F','f'),(0,1,'B','b')]:
        candidates=[p for p in cells if free(p) and free((p[0]+dx,p[1]+dy)) and
                    min(abs(p[0])+abs(p[1]),abs(p[0]+dx)+abs(p[1]+dy))>=3]
        x,y=roll('grade'+a,candidates)
        grid[x,y]=a
        grid[x+dx,y+dy]=b
    # Each quadrant owns a skyline silhouette, a through-room, and a
    # shaded gallery. Select its sites before any dressing is randomized.
    for u in (-1,1):
        for v in (-1,1):
            for tag in ['M','A','V' if u*v==1 else 'H']:
                pool=[(x,y) for x,y in cells if u*x>0 and v*y>0 and free((x,y))]
                preferred=[p for p in pool if grid[p]=='.' and (tag!='M' or sum(map(abs,p))>=4)]
                grid[roll(tag,preferred or pool)]=tag
    for tag in ['H','V','H','V','Q','L','L','L','L','L','L','T','T','A','D','D','t','t']:
        pool=[p for p in cells if grid[p]=='.']
        if not pool:break
        grid[roll(tag,pool)]=tag
    extra=['ot.AHt','tDVotH','ooHtTA','Dt.oLo','AHH.VD','tAtVLT','tHHD.A','otDAHt','HAtV.t','VVtLD.'][r]
    for p in cells:
        if grid[p]=='.':
            grid[p]=extra[key(i,f'fill/{p}')%len(extra)]
    return [''.join(grid[x,y] for x in range(-4,5)) for y in range(-4,5)]

def build():
    src=TARGET.with_name('Arena.cpp').read_text("utf-8-sig")
    earlier=src[src.index('static const TCHAR* Names[] = { TEXT("Crossroads")'):]
    names={n.lower() for n in re.findall(r'TEXT\("([^"\n]+)"\)',earlier.split("};",1)[0])}
    assert len(names)==192,len(names)
    sets=set()
    catalog=[]
    for i in range(158):
        zone=i%10
        k=i//10
        name=BOOKS[zone][2].split('|')[k]
        assert 0<len(name)<=23 and name.lower() not in names,name
        names.add(name.lower())
        lots=chart(i)
        assert tuple(lots) not in sets
        sets.add(tuple(lots))
        counts=Counter(''.join(lots))
        assert all(counts[c]==n for c,n in zip('@~MS>Pp',[4,4,4,1,1,2,2])),(i,counts)
        assert all(counts[t]==1 for t in 'FfBb')
        assert counts['A']>=4 and counts['H']+counts['V']>=8
        assert all(len(row)==9 and row.count("Pp")==row.count('P') for row in lots)
        catalog.append('    {"%s",{"%s"}}, // %s / %s'%(name,'","'.join(lots),BOOKS[zone][0],ROUTES[k]))
    assert len(names)==350
    start='''#pragma once
// Generated by Rounds/RainfrontPlans.py. The street and building footprints
// are stable across retries. Dressing and non-essential cover use the seed.
#include "RainfrontRules.h"

namespace Rainfront
{
struct FMap{const char* Name;const char* Lots[9];};
inline constexpr const char* Regions[]={"'''+ '","'.join(b[0] for b in BOOKS)+'''"};
inline constexpr int Weather[]={'''+','.join(str(b[1]) for b in BOOKS)+'''};
inline constexpr FMap Atlas[]={
'''
    return start+'\n'.join(catalog)+'''
};
static_assert(sizeof(Atlas)/sizeof(Atlas[0])==Extra);
static_assert(sizeof(Regions)/sizeof(Regions[0])==Belts);
static_assert(sizeof(Weather)/sizeof(Weather[0])==Belts);
}
'''

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--write',action='store_true')
    args=p.parse_args()
    body=build()
    if args.write:TARGET.write_bytes(body.encode('utf-8'))
    if TARGET.read_text('utf-8')!=body:raise SystemExit("Rainfront atlas requires a rebuild")
    print("RainfrontPlans PASS 350 titles, 158 neighborhood plans, 10 regions, 16 routes")
