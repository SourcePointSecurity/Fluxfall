"""High Seas. Stable class artwork, animation and tuning IDs.

Signature: display name, power, discipline, inherited drive, elemental finish,
pattern, two live events and payout. Each branch then defines the delivery,
tone, two distinct player-directed follow-ups, and the profession's tools.
"""
from dataclasses import dataclass
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'Source/Flux'
BEGIN=96

@dataclass(frozen=True)
class Route:
    name:str
    art:str
    form:str
    tone:str
    reply:str
    second:str
    end:str
    third:str

    @classmethod
    def of(cls,line):
        name,art,delivery,reply,second,end,third=line.split('/')
        form,tone=delivery.split()
        return cls(name,art,form,tone,reply,second,end,third)

@dataclass(frozen=True)
class Captain:
    name:str
    power:str
    trade:str
    base:str
    drive:str
    tone:str
    shape:str
    setup:str
    trigger:str
    gift:str
    contact:str
    check:str
    hue:str
    main:str
    alt:str
    motif:str
    routes:tuple
    @property
    def id(self):
        return BEGIN+BOOK.index(self)


def define(line,a,b,c):
    name,power,trade,combat,kit=line.split('/')
    return Captain(name,power,trade,*combat.split(),*kit.split(),tuple(map(Route.of,(a,b,c))))


# Tacking, diving and rescue.
BOOK=(
define('Helmsman/Wheel over/Steer a broadside/Gunner Gunner Steel Fan Reload Shot Ammo Gun Moving/6edffa Rifle Heavy compass',
 'Lee shore/Tacking turn/Evade Water/Wash line/Wake/Hard port/Cross',
 'Pilot boat/Leadboat escort/Summon Steel/Tow line/Tow/Pilot flare/Volley',
 'Strait run/Channel lock/Gate Gravity/Turn wheel/Orbit/Sea funnel/Crush'),
define('Diver/Deep descent/Pressure control/Medic Paladin Water Torus Hurt Dash Guard Gun Near/3ed5de Shotgun Energy helmet',
 'Dive bell/Pressure pod/Ward Steel/Seal door/Shield/Depth charge/Crush',
 'Mudlark/Scour bottom/Mines Water/Brine jets/Spray/Mud geyser/Pillar',
 'Rebreather/Air supply line/Field Growth/Fresh air/Mend/Surge tank/Wake'),
define('Kitewing/Open current/Flank at speed/Gunner Rogue Light Falcon Dash Crit Dash Crit Far/ffb565 SMG Sidearm kite',
 'Lift sail/Windward vault/Evade Light/Gust cut/Cross/Flight pin/Lance',
 'Skysail/Kitewing strike/Orbit Water/Rider turn/Orbit/Tailwind/Wake',
 'Wind chime/Skybell wires/Ricochet Volt/Twin wires/Chain/Sky parade/Volley'),
define('Netter/Drawstring/Trap and pull/Arcanist Warlock Gravity Net Cast Melee Spell Blade Near/bf88ff Bow Shotgun net',
 'Gill net/Widening catch/Trap Water/Sink line/Tow/Steel mesh/Cross',
 'Cast net/Twisted cord/Tether Steel/Rope cut/Lance/Knot trap/Crush',
 'Drift net/Shoal of hooks/Summon Shadow/Snare pack/Chain/Deep dark/Orbit'),
define('Reefsmith/Break line/Build a barrier/Medic Engineer Growth Reef Reload Nova Barrier Either Shield/7de7ab Heavy Launcher reef',
 'Live reef/Atoll bulwark/Ward Growth/Thorn triad/Volley/Thorn bed/Pillar',
 'Wave shelf/Rocky outcrop/Shatter Steel/Brace rock/Shield/Stone tide/Wake',
 'Keyhole/Reefwork engine/Turret Volt/Spark drill/Lance/Coral flash/Chain'),
define('Ferryhand/Night service/Guide a crossing/Arcanist Chronomancer Shadow Helix Cast Dash Mana Either Moving/967dff Energy Sidearm ferry',
 'Fare gate/Shadow ferry/Gate Shadow/Boarding/Tow/Other shore/Orbit',
 'River light/Quayside spark/Spiral Light/Guide path/Wake/Ferry lamp/Mend',
 'Toll guard/Fare collector/Retaliate Steel/Count heads/Volley/Exact toll/Lance'),
# Navigation, armament and deck operations.
define('Lanternist/Safe return/Illuminate foes/Medic Medic Light Fountain Heal Shot Heal Gun Aim/ffd674 Sidearm SMG lantern',
 'Night lamp/Watch lantern/Field Light/Guiding ray/Lance/Soft return/Mend',
 'Torch mast/Signal tower/Turret Fire/Rake embers/Crush/Torch stack/Pillar',
 'Lightship/Lifeboat flare/Summon Water/Fog bell/Shield/Fog cutter/Lance'),
define('Swashbuckler/Boarding call/Counter and riposte/Gunner Duelist Steel Fan Melee Shot Hero Blade Early/f87272 Sidearm Shotgun cutlass',
 'Red sash/Saber whirlwind/Blade Fire/Hilt check/Shield/Back swing/Cross',
 'Pistolero/Black powder/Volley Steel/Smoke ball/Crush/Last barrel/Volley',
 'Prize crew/Prize boarding/Tether Gravity/Board them/Tow/Walk plank/Wake'),
define('Gullkeeper/Homing call/Guide the flock/Medic Beastmaster Light Sentry Assist Crit Pet Crit Far/ffffbc Bow Rifle gull',
 'White wing/Gull formation/Summon Light/Feather fan/Spray/Gull dive/Lance',
 'Tern nest/Rookery patrol/Trap Growth/Nest tether/Tow/Egg guard/Shield',
 'Cliff hunt/Cliff colony/Bombard Water/Talon pair/Cross/Sky flock/Orbit'),
define('Lockmaster/Sluice gate/Redirect pressure/Arcanist Sorcerer Water Wave Cast Nova Nova Either Soak/5ab9ff Energy Heavy sluice',
 'Headwater/Upper floodgate/Gate Frost/Fill lock/Crush/Ice torrent/Wake',
 'Spillway/Open spillway/Volley Water/Water brace/Shield/Spill lift/Pillar',
 'Wheel gate/Turnstile gate/Retaliate Steel/Reverse gear/Orbit/Gear teeth/Chain'),
define('Keelrunner/Low approach/Close the gap/Gunner Fighter Steel Wave Dash Melee Dash Blade Moving/f79151 SMG Rifle keel',
 'Keel edge/Hull splitter/Blade Steel/Stab line/Lance/Bilge blade/Cross',
 'Bow sprint/Cutwater run/Evade Water/Bow wake/Wake/Hard landing/Crush',
 'Hull guard/Braced keelplate/Retaliate Frost/Ice cap/Shield/Frost volley/Volley'),
define('Geyser/Red vent/Eruption timing/Arcanist Pyromancer Fire Fountain Cast Reload Nova Gun Burn/ff874a Launcher Oddity vent',
 'Red rock/Thermal fissure/Shatter Fire/Split seam/Cross/Red chimney/Pillar',
 'Steam bank/Steam column/Field Water/Scald spout/Pillar/Hot spring/Mend',
 'Boiler/Valve ignition/Mines Steel/Valve lock/Tow/Overpressure/Crush'),
# Salvage, signal and observation.
define('Pearler/Hidden luster/Precision strikes/Gunner Ranger Light Javelin Crit Reload Ammo Crit Still/f2e0cf Marksman Bow pearl',
 'Oyster bed/Oyster snare/Trap Growth/Open shell/Crush/Pearl lance/Lance',
 'Luster/Facet scatter/Ricochet Light/Glint line/Chain/Prism spray/Spray',
 'Pearl string/Necklace swirl/Orbit Frost/Thread ice/Tow/Pearl cascade/Chain'),
define('Bellkeeper/Long toll/Stagger and sustain/Medic Bard Steel Torus Heal Melee Guard Blade Beat/f7c866 Shotgun Heavy bell',
 'Bell rope/Pull the rope/Tether Steel/Low chime/Tow/High chime/Pillar',
 'Vesper/Dusk warning/Field Shadow/Quiet rest/Mend/Dusk circle/Orbit',
 'Peal/Clapper strike/Shatter Volt/Crack bell/Chain/Last toll/Crush'),
define('Cannoneer/Three salutes/Volley control/Gunner Demolitionist Fire Sentry Reload Crit Ammo Crit Pack/eda65a Launcher Heavy cannon',
 'Round shot/Broadside shell/Bombard Fire/Double load/Volley/Ground burst/Crush',
 'Chain shot/Spinning bar/Ricochet Steel/Split links/Cross/Chain spark/Chain',
 'Grape shot/Hail of iron/Volley Fire/Rifled spin/Orbit/Ramrod/Lance'),
define('Lookout/Far horizon/Overwatch/Gunner Gunslinger Light Beam Crit Shot Reload Crit Middle/b8ebff Marksman Rifle scope',
 'Spyglass/Focus reticle/Turret Light/Range mark/Lance/Beacon burst/Pillar',
 'Crow nest/High lookout/Ward Steel/Signal shot/Volley/Guard rail/Shield',
 'Sky watch/Sightline ray/Ricochet Volt/Flare column/Pillar/Aurora turn/Orbit'),
define('Eelcaller/River current/Conductive traps/Arcanist Stormcaller Water Net Cast Crit Mana Crit Near/74eef1 Energy SMG eel',
 'Live wire/Eelgrass snare/Tether Volt/Coil pulse/Pillar/Arc bite/Chain',
 'Shock pool/Current channel/Trap Water/Pulse wall/Shield/Tidal current/Spray',
 'River bend/Forking charge/Spiral Volt/Lure flash/Tow/Forked bolt/Lance'),
define('Darkwater/Black swell/Break pursuit/Gunner Rogue Shadow Wave Dash Shot Barrier Gun Late/a76ada Oddity Sidearm squid',
 'Ink trail/Inkwater step/Evade Shadow/Ink cloud/Spray/Smother/Crush',
 'Deep arms/Squid embrace/Tether Gravity/Long arms/Chain/Close grip/Tow',
 'Black fin/Blade shadow/Blade Shadow/Moon cut/Cross/Ink bloom/Spray'),
# Coast guard and instrument trades.
define('Lenswright/Focal point/Redirect rays/Arcanist Arcanist Light Reef Cast Shot Reply Gun Far/ffef99 Energy Marksman lens',
 'Prism/Post-mounted lens/Turret Light/Refraction/Chain/Focus beam/Lance',
 'Aperture/Brilliant iris/Spiral Fire/Iris turn/Orbit/Sun column/Pillar',
 'Reflector/Glass rampart/Ward Light/Reflect ray/Shield/Ray cascade/Chain'),
define('Icepilot/Drift chart/Ice channels/Medic Cryomancer Frost Falcon Hurt Shot Cape Gun Far/76bcff Rifle Heavy floe',
 'Floebreak/Icebreaker ram/Shatter Frost/Split ice/Lance/Cold channel/Wake',
 'Ice guide/Snow distress/Summon Frost/White spray/Spray/Guide lights/Mend',
 'Snow drift/Glacial barrier/Gate Water/Ice coil/Orbit/Floe split/Cross'),
define('Dockhand/Heavy lift/Salvage rigs/Gunner Engineer Steel Javelin Reload Melee Bond Blade Near/dac87b Heavy SMG hook',
 'Hoist/Block and tackle/Tether Steel/Hook lift/Pillar/Winch tight/Tow',
 'Derrick/Yard crane lift/Turret Gravity/Crane swing/Orbit/Steel shower/Volley',
 'Dry berth/Scaffold gun/Ward Growth/Timber brace/Shield/Berth repair/Mend'),
define('Surgeon/Trauma call/Frontline aid/Medic Medic Growth Bastion Heal Dash HP Either Wounded/70e6af Sidearm Energy cross',
 'Triage/Aid platform/Field Growth/Wound seal/Mend/Safe ward/Shield',
 'Saw blade/Quick incision/Blade Steel/Clean cut/Lance/Hook stitch/Tow',
 'First boat/Swift rescue/Evade Light/Rescue wake/Wake/Light stitch/Volley'),
define('Moonwatch/Lunar pull/Gravity marks/Arcanist Warlock Gravity Helix Cast Shot Art Gun Middle/c6afff Oddity Bow crescent',
 'Waxing/Moonrise edge/Orbit Light/Moonrise/Pillar/Silver arc/Cross',
 'High moon/Full moon disc/Bombard Gravity/Moon fall/Crush/Jade orbit/Orbit',
 'Waning/Moondown shadow/Gate Shadow/Fading light/Tow/Last glimmer/Mend'),
define('Stormpilot/Squall line/Storm routing/Arcanist Stormcaller Volt Sentry Dash Cast Duet Either Early/70b1ff Energy Launcher cloud',
 'Storm eye/Squall shelter/Retaliate Volt/Lightning/Chain/Sky hammer/Pillar',
 'Headwind/Gale propulsion/Evade Water/Slipstream/Wake/Wind shear/Spray',
 'Storm cell/Bolt rookery/Bombard Volt/Thunder fan/Volley/Split sky/Cross')
)

assert len(BOOK)==24 and len({p.name for p in BOOK})==24
assert len({q.name for p in BOOK for q in p.routes})==72
assert len({q.art for p in BOOK for q in p.routes})==72
