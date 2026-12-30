"""Dual combat paths and the controller, chart and loadout metadata."""
import sys
sys.dont_write_bytecode=True
from OperatorRoster import ROSTER,ROOT
from OperatorProfiles import PROFILES
# Each row gives the two in-world actions. Aim is checked before spending.
# The adjective controls the extra effect, independent of style rewards.
ROUTES=[
 ('Crosscut','Cross Expose','Backdraft','Fan Haste','Crit','Guard','Dash'),
 ('Anvil fall','Burst Stagger','Coal seam','Line Heat','Reload','Mend','Nova'),
 ('Rain song','Burst Mend','Cool front','Fan Frost','Spell','Mana','Purge'),
 ('Wax seal','Spark Expose','Sting shot','Needle Heat','Aimed','Rack','Spell'),
 ('Dry dock','Pull Stagger','Mooring','Line Guard','Close','Flash','Rack'),
 ('Snap turn','Push Haste','Sea breeze','Cross Mend','Dash','Dash','Heal'),
 ('Night teeth','Fan Heat','Shroud','Burst Guard','Hit','Erase','Evade'),
 ('Hot rivet','Needle Expose','Scatter pins','Cross Rack','Reload','Scorch','Mana'),
 ('Ice shelf','Ring Frost','Soft landing','Pull Mend','MovingCast','Spell','Guard'),
 ('Cattle gate','Push Stagger','Full bore','Line Rack','Close','Rack','Sprint'),
 ('Forked wire','Spark Frost','Stored arc','Needle Mana','Spell','Guard','Dash'),
 ('Paired cut','Cross Stagger','Night light','Ring Expose','Crit','Purge','Heal'),
 ('Glass rain','Fan Stagger','Halo shield','Ring Guard','Guarded','Guard','Flash'),
 ('Pinwheel','Spark Haste','Nectar','Needle Mend','Swap','Dash','Mana'),
 ('Bore sight','Needle Stagger','Recoil step','Line Haste','Far','Rack','Guard'),
 ('Red sky','Burst Heat','Smoke trail','Cross Guard','MovingCast','Scorch','Sprint'),
 ('Countermine','Push Heat','Deep net','Pull Frost','Dash','Mend','Spell'),
 ('Bitter bite','Fan Expose','Fume trail','Spark Heat','Hit','Nova','Heal'),
 ('Sun dome','Ring Mend','Amber lance','Line Mana','Guarded','Mana','Rack'),
 ('Far wing','Line Expose','Fold feathers','Pull Guard','Aimed','Spell','Sprint'),
 ('Cold return','Cross Frost','Skate edge','Push Rack','Dash','Evade','Guard'),
 ('Slag vent','Line Stagger','Stone shard','Needle Guard','Reload','Scorch','Mend'),
 ('Spring tides','Pull Mana','Tidal fan','Push Frost','Spell','Flash','Nova'),
 ('Race flags','Fan Rack','Short track','Cross Haste','Swap','Sprint','Spell'),
 ('Hot spot','Needle Haste','Keen eye','Spark Mana','Aimed','Rack','Mend'),
 ('Thorn veil','Ring Heat','Royal seed','Burst Mana','Crit','Mana','Dash')]
# Compact verbs are reused on the board, aim hints, and motion diagrams.
FORMS={
 'Cross':('Cross two rays','Cross two rays through 5 foes.','Cross'),
 'Fan':('Spread three rays','Fan three lines through 5 foes.','Fan'),
 'Burst':('Detonate a field','Blast 5 foes within 5 m of impact.','Burst'),
 'Line':('Pierce a lane','Pierce up to 4 foes in one line.','Line'),
 'Spark':('Arc to neighbors','Chain a hit across 3 foes.','Links'),
 'Needle':('Pick one target','Focus a heavy shot on one foe.','Needle'),
 'Pull':('Draw foes together','Pull 4 foes toward impact.','Pull'),
 'Push':('Clear the lane','Push 4 foes away from impact.','Push'),
 'Ring':('Cover a large area','Strike 6 foes in a 7 m circle.','Burst')}
BONUS={
 'Expose':'Mark for 3s.', 'Haste':'Sprint for 2s.', 'Stagger':'Stun for 0.8s.',
 'Heat':'Burn for 2s.', 'Frost':'Chill for 2s.', 'Guard':'Gain 8% shield.',
 'Mend':'Heal 5% HP.', 'Rack':'Refill 20% of a mag.', 'Mana':'Gain 14 mana.'}
EVENT={
 'Crit':'Clean hit','Reload':'Fresh mag','Spell':'Spell spark','Aimed':'Steady sights','Close':'Close ranks',
 'Dash':'Quick step','Hit':'First burst','MovingCast':'Running cast','Guarded':'Brace shot','Swap':'New grip','Far':'Far shot'}
STYLES={
 'Guard':'Guard plate','Dash':'Light step','Nova':'Quick nova','Mend':'Wound care','Mana':'Reservoir',
 'Purge':'Clear mind','Rack':'Fresh clip','Spell':'Quick weave','Flash':'Stun wave','Haste':'Warm air',
 'Heal':'First aid','Erase':'Safe circle','Evade':'Quick dodge','Scorch':'Hot spark','Sprint':'Break away'}
SOUNDS='Shear Anvil Bloom Spark Brine Vent Lock Crit Brine Press Spark Shear Parry Mote Lock Coal Bank Thorn Sun Vent Brine Anvil Brine Skip Sun Bloom'.split()
def parts(mode):
    shape,boost=mode.split()
    short,effect,chart=FORMS[shape]
    return short,effect,'Aim within 24 m. '+BONUS[boost],chart
def branch(h,side):
    a=ROUTES[h.i-22]
    index=side*2
    return a[index],*parts(a[index+1])
def gifts(h):
    n=h.i-22
    _,_,_,_,evt,g0,g1=ROUTES[n]
    one_pass=PROFILES[n].ability in ('Rail','Drill','Orbit','Mines')
    charge=2 if PROFILES[n].strokes>=4 and not one_pass else 1
    other=1 if evt not in ('Hit','Aimed','Close') else 2
    # The second gate is a normal combat action, independent of the ability.
    gate=[('Power hit','Pulse',charge),(EVENT[evt],evt,other)]
    style=[(STYLES[g0],g0),(STYLES[g1],g1)]
    f0,f1=[('Reload','Dash'),('Crit','Spell'),('Dash','Swap'),('Hit','Aimed'),('Spell','Close')][n%5]
    endings=[(EVENT[f0],f0,g1),(EVENT[f1],f1,g0)]
    return gate,style,endings
def validate():
    assert len(ROUTES)==len(SOUNDS)==26
    assert len(set(v[i] for v in ROUTES for i in (0,2)))==52
    assert len(set(v[i] for v in ROUTES for i in (1,3)))==52
    for h in ROSTER:
        for j in (0,1):
            name,short,effect,detail,chart=branch(h,j)
            assert len(name)<=16 and len(short)<=26 and len(effect)<=44 and len(detail)<=47
        a,b,c=gifts(h)
        assert a[0][1]!=a[1][1] and b[0][1]!=b[1][1] and c[0][1]!=c[1][1]
def generate():
    validate()
    def one(v):
        form,boost=v.split()
        return '{F::'+form+',G::'+boost+'}'
    text=['// Generated by Art/OperatorBranches.py']
    text.extend(' {'+one(a[1])+','+one(a[3])+'}, // '+h.name for a,h in zip(ROUTES,ROSTER))
    (ROOT/'Source/Flux/OperatorFollow.inl').write_text('\n'.join(text)+'\n',encoding='ascii')
if __name__=='__main__':
    generate()
    print('OperatorBranches PASS',len(ROUTES)*2,'actions',len(ROUTES)*36,'routes')
