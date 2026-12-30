"""Balance cards shared by progression, battle effects, trainers and roles."""
from dataclasses import dataclass
import sys
sys.dont_write_bytecode=True
from OperatorRoster import ROSTER,ROOT
@dataclass(frozen=True)
class Mode:
    key:str
    name:str
@dataclass(frozen=True)
class Entry:
    ability:str
    role:str
    short:str
    tip:str
    talent:int
    strokes:int
    cap:int
    interval:float
    charge:float
    range:int
    radius:int
    force:int
    effect:str
    hue:int
    branches:tuple
    nodes:str
    plan:str
    # Route names, talent signature bonus
    signature:str
    gift:str
# Modifiers and text have direct counterparts in OperatorRules.h.
STYLES={
 'Focus':'31% more damage. Narrow the effect by 28%.',
 'Wide':'37% wider effect. Deal 80% damage.',
 'Drive':'23% faster pulses at 86% damage.',
 'Long':'One extra pulse. 8% slower at 89% damage.',
 'Heavy':'22% more damage with 17% more time between hits.',
 'Aegis':'Gain 2.5% shield per pulse, up to 35%. Deal 79%.',
 'Restore':'Restore 1.5% HP per pulse. Deal 81% damage.',
 'Capacitor':'Gain 3 mana per pulse. Deal 83% damage.',
 'Reach':'35% more range with a 12% narrower effect.',
 'Point':'26% more damage. Lose 20% of your range.'}
EXTRA={
 'Expose':'+0.5s to the mark on each target',
 'Stagger':'+0.12s stun on ordinary targets',
 'Mend':'+1% HP per pulse inside the field',
 'Siphon':'+1 mana per successful pulse',
 'Reel':'+55cm pull on ordinary targets',
 'Haste':'+0.4s sprint on contact',
 'Veil':'+1.5% shield per pulse, up to 35%',
 'Rack':'+4% magazine per successful pulse',
 'Chill':'+0.35s chill on ordinary targets',
 'Shove':'+55cm push on ordinary targets',
 'Guard':'+2% shield on a catch, up to 35%',
 'Fire':'+0.4s burn on ordinary targets',
 'Repair':'+1% HP on a successful pulse',
 'Break':'+0.4s to the stun on the final hit'}
SIGNATURES={
 'A':('a 9% shield','Guard(F,.09f);'),
 'B':('15 mana','Mana(F,15);'),
 'C':('25% of a magazine','Load(F,.25f);'),
 'D':('1.3s off Dash','Cut(F.DashCD,1.3f);'),
 'E':('3s off Nova','Cut(F.Pulse,3);'),
 'F':('2s off Heal','Cut(F.Heal,2);'),
 'G':('2.5s off pet recovery','Pet(F,2.5f);'),
 'H':('5% HP','Mend(F,.05f);'),
 'I':('1.6s off both spells','Pair(F,1.6f);')}
PROFILES=[
 Entry('Shears','Skirmisher','Sweep crossing fans. The last cut strikes down the middle.',
  'Face the pack. The blades close from both sides on the last beat.',3,
  3,4,.54,.17,1410,292,44,'Expose',1,('Focus Sun thread','Wide Trade wind'),
  'Tailwind|Spar tips|Cutting edge|Wing beat|Second gust|Sight line','Gale Quay Precision | Choir Gale Volley','Slip air','CD'),
 Entry('Piston','Demolition','Hammer an aimed site with widening shockwaves.',
  'Aim at the floor beneath a cluster. The first ring stuns the center.',1,
  3,5,.62,.34,1380,546,51,'Stagger',0,('Heavy Slag punch','Drive Fast forge'),
  'Cold start|Broad die|Power stroke|Piston rate|Second anvil|Deep dent','Kiln Reef Scatter | Choir Kiln Siege','Forge kick','AE'),
 Entry('Spring','Medic','Grow a healing pool. Its pulses hit nearby foes.',
  'Plant the spring at your feet. Stay in its light through the last pulse.',5,
  4,4,.77,.21,910,438,29,'Mend',4,('Wide Lagoon','Aegis Safe water'),
  'Clear water|Wide pool|Undercut|Fast current|High tide|Life spring','Reef Reef Channel | Loom Reef Sidearm','Rain check','BG'),
 Entry('Comb','Conductor','Jump between nearby targets. A lone foe takes repeat hits.',
  'Aim at the nearest edge of a group to bounce through the whole pack.',4,
  5,1,.32,.17,1880,710,39,'Siphon',0,('Drive Worker','Long Royal brood'),
  'Warm cell|Long link|Stinger|Buzz|Sixth cell|Stored charge','Loom Quay Sidearm | Gale Loom Volley','Amber resin','BC'),
 Entry('Hook','Grappler','Latch on and drag one ordinary foe toward you.',
  'Hook a distant shooter. Keep the line clear as it reels toward your gun.',5,
  3,1,.48,.25,2060,195,58,'Reel',4,('Reach Long cast','Point Short rope'),
  'Fast spool|Open barb|Deep barb|Winch|Extra knot|Heavy tackle','Reef Kiln Scatter | Quay Gale Siege','Salvage','AC'),
 Entry('Orbit','Outrider','Circle a moving blade around you while you run.',
  'Strafe around a pack. The wing cuts farther out with each revolution.',1,
  5,4,.48,.18,795,238,33,'Haste',1,('Restore Soft plume','Wide Broad wing'),
  'First lift|Wingspan|Quill edge|Wing speed|Thermal|High glide','Gale Gale Sidearm | Quay Choir Precision','Sky draft','DG'),
 Entry('Eclipse','Disruptor','Slash ahead and erase incoming bolts around you.',
  'Wait for incoming fire. Turn between slashes to catch the next volley.',3,
  3,4,.54,.12,1090,320,50,'Veil',3,('Wide Full shadow','Heavy Last claw'),
  'Night air|Black arc|Iron fangs|Snap|Long night|Dark cover','Gale Kiln Scatter | Reef Choir Volley','Dusk hunt','AH'),
 Entry('Rivet','Gunner','Lock a rivet onto the foe nearest your sights.',
  'Walk your sights across targets. Land pulses to top off the magazine.',5,
  6,1,.29,.16,2470,315,34,'Rack',0,('Reach Rifle rivet','Drive Ratchet'),
  'First nail|Wide sight|Steel core|Feed pawl|Spare stud|Loose rounds','Choir Quay Precision | Kiln Choir Volley','Strip feed','CF'),
 Entry('Still','Keeper','Chill a fixed pool and collapse its center on the last hit.',
  'Set the pool a step in front of a group. The center hits harder at the end.',1,
  4,5,.59,.31,1720,546,38,'Chill',3,('Wide Backwater','Long Becalmed'),
  'Low tide|Deep pool|Still heart|Clock shell|One more turn|Cold brine','Loom Reef Channel | Reef Kiln Siege','Slack water','BE'),
 Entry('Rail','Breaker','Drive a rolling shock front along a straight lane.',
  'Face down a corridor. The moving wall shoves ordinary foes down the lane.',1,
  4,4,.25,.16,1670,355,56,'Shove',0,('Heavy Full charge','Reach High rail'),
  'Kickoff|Wide gauge|Hard horn|Top speed|Rear axle|Overrun','Kiln Kiln Siege | Gale Reef Scatter','Momentum','DE'),
 Entry('Wire','Arcfrost','Chain a freezing arc from your aim into nearby foes.',
  'Lead with a central enemy. The arc branches to neighbors in clear view.',5,
  3,4,.63,.22,2060,605,50,'Chill',1,('Capacitor Live wire','Focus Clear ice'),
  'First spark|Long branch|Ice bite|Arc rate|Overcharge|Permafrost','Loom Loom Channel | Choir Loom Precision','Ice bank','BI'),
 Entry('Twins','Blademaster','Cut alternating diagonals through your point of aim.',
  'Aim between two groups. The two blades trade sides across the same point.',1,
  4,3,.36,.17,1640,218,48,'Expose',4,('Heavy Full moon','Drive Crescent'),
  'Draw speed|Blade arc|Sharp light|Footwork|Side cut|Moonlight','Gale Choir Precision | Quay Kiln Sidearm','Moonrise','AD'),
 Entry('Glass','Warden','Catch hostile bolts and send glass shards back.',
  'Face a volley. Each pulse sends a shard even if the shield caught nothing.',5,
  4,2,.68,.23,2120,535,36,'Guard',3,('Aegis Rose glass','Focus Glass spear'),
  'Anneal|Tall pane|Edge chip|Quick set|Last pane|Silver lining','Reef Quay Volley | Loom Reef Channel','Cut glass','AF'),
 Entry('Drone','Scout','Launch a hovering drone to needle exposed enemies.',
  'Move for a clean shot. The drone circles and chooses a clear target.',4,
  6,1,.39,.22,2180,480,34,'Siphon',4,('Long Swarm cloud','Point Close buzz'),
  'Launch rail|Search cone|Long needle|Rotor speed|Aux cell|Reclaim','Quay Choir Volley | Gale Quay Sidearm','Flight cell','CG'),
 Entry('Scope','Sniper','Charge and fire piercing shots down your sights.',
  'Hold the line as the barrel charges. Keep a row of enemies in sight.',2,
  2,3,.83,.58,3020,114,96,'Expose',0,('Focus Keyhole','Aegis Sandbags'),
  'Quick check|Line width|Dead center|Cycle bolt|Spare round|Paint target','Choir Choir Precision | Quay Gale Volley','Range book','CI'),
 Entry('Flare','Bombardier','Call down a volley of burning flares around a site.',
  'Mark a cluster. The falling flares spiral in toward your marker.',1,
  4,4,.44,.42,2170,344,43,'Fire',0,('Drive Flash point','Wide Fire rain'),
  'Bright start|Flare spread|Hot core|Drop rate|Flare rack|Hot ash','Kiln Loom Siege | Gale Kiln Channel','Afterburner','DI'),
 Entry('Mines','Sapper','Drop mines along your trail and blast pursuing enemies.',
  'Retreat through a choke. The mines arm in sequence at your previous steps.',4,
  4,4,.52,.46,750,388,48,'Stagger',4,('Heavy Depth charge','Restore Rescue kit'),
  'Prime|Blast ring|Casing|Quick fuse|Spare mine|Stun cap','Reef Gale Scatter | Kiln Choir Siege','Field kit','GH'),
 Entry('Venom','Sprayer','Spray a growing arc of corrosive fire ahead.',
  'Turn through a crowd to coat it. Ordinary enemies keep burning.',5,
  5,5,.33,.15,1110,465,29,'Fire',4,('Long Long breath','Focus Fang jet'),
  'First breath|Spray width|Venom sac|Fast spray|Deep lung|Caustic','Loom Kiln Channel | Gale Kiln Scatter','Molting','FH'),
 Entry('Catch','Guardian','Capture bolts into a shield and flash nearby foes.',
  'Stay near the dome before the next volley. Caught bolts add shield.',5,
  4,4,.65,.14,1260,530,34,'Guard',0,('Wide Open hand','Capacitor Stored sun'),
  'Dawn|Wide dome|Sunstroke|Bright beat|Last ray|Gold leaf','Reef Reef Sidearm | Quay Reef Volley','Warm cover','AB'),
 Entry('Lances','Lancer','Fire a lance to the left, center and right in turn.',
  'Face three enemies in a row across your view. Fan the lances over them.',1,
  3,4,.36,.28,2540,195,77,'Break',1,('Drive Quick wing','Wide Wide prongs'),
  'Skyward|Broad point|Steel quill|Thrust rate|Back rank|Heavy point','Choir Gale Precision | Quay Loom Channel','Wing guard','EG'),
 Entry('Saw','Skater','Roll a freezing wheel out and back to your hand.',
  'Move across the pack on the return trip to bend the path of the saw.',3,
  4,4,.41,.21,1640,209,54,'Chill',1,('Reach Far edge','Heavy Ice teeth'),
  'Free spin|Blade width|Serration|Bearing|One more cut|Whiteout','Gale Loom Sidearm | Choir Quay Precision','Skate step','DH'),
 Entry('Drill','Miner','Burrow forward and burst under the far end of a lane.',
  'Aim through the first row. The drill erupts at the opposite end.',2,
  4,3,.34,.2,1510,242,65,'Break',0,('Drive Corkscrew','Heavy Hard rock'),
  'Wind up|Bit size|Carbide|Drive belt|Cutting pass|Bedrock','Kiln Quay Siege | Reef Kiln Scatter','Ore cart','CE'),
 Entry('Tide','Surge','Draw enemies into a pool, then push them away.',
  'Choose a spot in the open. Shoot the group before the last surge.',5,
  4,5,.49,.25,1640,574,38,'Reel',3,('Wide Rip tide','Long Deep pull'),
  'First swell|Wide basin|Current|High surf|Undercurrent|Tidal force','Loom Gale Channel | Reef Quay Scatter','Foam crest','EF'),
 Entry('Relay','Courier','Alternate two parallel lanes. Finish across both.',
  'Line up foes on your flanks. The last relay bridges both lanes.',1,
  4,4,.39,.18,1920,216,47,'Haste',1,('Point Handoff','Restore Mercy run'),
  'Start line|Two lanes|Relay charge|Splits|Spare leg|Second wind','Gale Quay Volley | Loom Choir Sidearm','Tail draft','DF'),
 Entry('Mirror','Prism','Strike a visible foe and bank the ray off its armor.',
  'Sight a front foe. The beam bounces toward a nearby enemy behind it.',4,
  3,3,.58,.27,2570,710,58,'Rack',0,('Reach Silver ray','Focus Needle beam'),
  'Polish|Bounce reach|Mirror heat|Quick flash|Extra glint|Feed tray','Choir Kiln Precision | Loom Quay Volley','Chrome link','FI'),
 Entry('Bloom','Regent','Sweep petals around a site and detonate the center.',
  'Aim within a crowd. Petals orbit your mark before closing on its center.',5,
  6,4,.39,.29,1860,352,39,'Repair',3,('Long Late bloom','Capacitor Seed bank'),
  'Bud break|Petal width|Bright thorn|Blossom rate|Seventh petal|Sweet sap','Loom Choir Channel | Reef Gale Sidearm','Flower bed','HI')]
assert len(PROFILES)==len(ROSTER)==26
def validate():
    assert len({p.ability for p in PROFILES})==26
    assert len({v for p in PROFILES for v in p.nodes.split('|')})==26*6
    assert len({p.tip for p in PROFILES})==26
    for h,p in zip(ROSTER,PROFILES):
        assert len(p.nodes.split('|'))==6 and all(len(v)<19 for v in p.nodes.split('|'))
        assert p.talent in range(6) and len(p.short)<72 and len(p.tip)<98
        assert all(v.split()[0] in STYLES for v in p.branches)
        assert len(p.plan.split(' | '))==2 and all(len(s.split())==3 for s in p.plan.split(' | '))
        assert p.effect in EXTRA and len(p.gift)==2 and all(v in SIGNATURES for v in p.gift)
def generate():
    validate()
    text=['// Generated by Art/OperatorProfiles.py']
    for h,p in zip(ROSTER,PROFILES):
        a,b=[m.split()[0] for m in p.branches]
        text.append('    {ESkill::%s,EProc::%s,EStyle::%s,EStyle::%s,%d,%d,%.3ff,%.3ff,%d.f,%d.f,%d.f,%d}, // %02d %s'%(
          p.ability,p.effect,a,b,p.strokes,p.cap,p.interval,p.charge,p.range,p.radius,p.force,p.hue,h.i,h.name))
    (ROOT/'Source/Flux/OperatorData.inl').write_text('\n'.join(text)+'\n',encoding='ascii')
if __name__=='__main__':
    generate()
    print('OperatorProfiles PASS',len(PROFILES),'powers',len(PROFILES)*6,'talents',len(PROFILES)*2,'styles')
