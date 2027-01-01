"""Generate the source gallery from existing Fluxfall screenshots, without copying media."""
import argparse
from html import unescape
import json
import math
from pathlib import Path
import re
import struct
from urllib.parse import unquote

from Editions import PAGES, VERSION

ROOT = Path(__file__).resolve().parents[1]
TEMPLATE = Path(__file__).with_suffix('.html.in')

# Preserve each original gallery, including frame order and the source artwork.
ECLIPSE = {
    'Bosses': [
        ('Eclipse', 'Eclipse'),
        ('Umbra', 'Closing spiral'),
        ('Citadel', 'The Citadel'),
        ('Fault', 'Fault line'),
        ('Contact21', 'The Hydra'),
        ('Blast21', 'Trident volley'),
        ('Contact22', 'The Regent'),
        ('Blast22', 'Royal Guard'),
        ('Warden1', 'The Kraken'),
        ('Strike1', 'Undertow'),
        ('Warden2', 'Sun King'),
        ('Strike2', 'Solar cage'),
        ('Warden3', 'Forgeheart'),
        ('Strike3', 'Forge quake'),
        ('Warden4', 'The Oracle'),
        ('Strike4', 'Foresight'),
        ('MOLTEN TITAN', 'Molten Titan'),
        ('THE SERAPH', 'The Seraph'),
        ('Hazard0', 'Titan warning'),
        ('Hazard1', 'Seraph warning'),
        ('Enrage0', 'Seismic wave'),
        ('Enrage1', 'Lance'),
    ],
    'Equipment': [
        ('WeaponArts', 'Weapon Arts'),
        ('Engraving', 'Engraving'),
        ('Arms18', 'Vortex'),
        ('Arms19', 'Breaker'),
        ('Arms20', 'Needle'),
        ('Arms21', 'Cyclone'),
        ('Enamel', 'Finish Studio'),
        ('Forge', 'Weapon Forge'),
        ('Calibration', 'Calibration'),
        ('Collection', 'Full collection'),
        ('Armory', 'Campaign inventory'),
    ],
    'Operators': [
        ('Rook', 'Rook'),
        ('Aegis', 'Aegis Net'),
        ('Iris', 'Iris'),
        ('Tidal', 'Tidal Well'),
        ('FLINT', 'Flint'),
        ('Power3', 'Firestorm'),
        ('NYX', 'Nyx'),
        ('Power4', 'Phase step'),
        ('SOL', 'Sol'),
        ('Power5', 'Sun swarm'),
        ('Operator', 'Vega'),
        ('Ascension', 'Ascension'),
        ('Doctrines', 'Doctrines'),
        ('Gunner', 'Gunner'),
        ('Arcanist', 'Arcanist'),
        ('Medic', 'Medic'),
        ('Capstone', 'Capstone'),
    ],
    'Hostiles': [
        ('Contact15', 'Bastion'),
        ('Blast15', 'Bastion in combat'),
        ('Contact16', 'Scorpion'),
        ('Blast16', 'Scorpion in combat'),
        ('Contact17', 'Specter'),
        ('Blast17', 'Specter in combat'),
        ('Contact18', 'Sapper'),
        ('Blast18', 'Sapper in combat'),
        ('Contact19', 'Monk'),
        ('Blast19', 'Monk in combat'),
        ('Contact20', 'Wasp'),
        ('Blast20', 'Wasp in combat'),
    ],
    'Districts': [
        ('Vista1', 'Aster Yard'),
        ('Vista2', 'Railhead'),
        ('Vista3', 'Aqueduct'),
        ('Vista4', 'Reliquary'),
        ('Vista5', 'Windfarm'),
        ('Vista6', 'Sunken Court'),
        ('Vista7', 'Signal Hill'),
        ('Vista8', 'Halo'),
        ('District', 'Tactical map'),
        ('Inside', 'Gear cache'),
        ('Zone1', 'Orbital Dock'),
        ('Zone2', 'Cinderworks'),
        ('Zone3', 'Frostline'),
        ('Zone4', 'Neon Ward'),
        ('Deploy', 'Deployment'),
        ('Controls', 'Control room'),
    ],
    'Blender': [
        ('../Art/EclipseReview', 'EclipseReview'),
        ('../Art/Eclipse', 'Eclipse'),
        ('../Art/Eclipse-pose', 'Eclipse-pose'),
        ('../Art/Citadel', 'Citadel'),
        ('../Art/Citadel-pose', 'Citadel-pose'),
        ('../Art/Signal', 'Signal'),
        ('../Art/Pathfinders', 'Pathfinders'),
        ('../Art/Helix', 'Helix'),
        ('../Art/Vortex-view', 'Vortex-view'),
        ('../Art/Breaker-view', 'Breaker-view'),
        ('../Art/Needle-view', 'Needle-view'),
        ('../Art/Cyclone-view', 'Cyclone-view'),
        ('../Art/ForgeReview', 'Model lineup'),
        ('../Art/Gear', 'Gear'),
        ('../Art/Outriders', 'Outriders'),
        ('../Art/Hydra', 'Hydra'),
        ('../Art/Regent', 'Regent'),
        ('../Art/Vigil', 'Vigil'),
        ('../Art/Blackout', 'Blackout'),
        ('../Art/Ironclad', 'Ironclad'),
        ('../Art/Siege', 'Siege'),
        ('../Art/Tempest', 'Tempest'),
        ('../Art/Foundry', 'Foundry'),
        ('../Art/Operators', 'Operators'),
        ('../Art/Sovereigns', 'Sovereigns'),
        ('../Art/Vanguard', 'Vanguard'),
        ('../Art/Props', 'Props'),
    ],
}
ARCHIVE = {
    'Bosses': ('Wardens', 'Compare the opening stance with the shape of the attack that follows.'),
    'Equipment': ('Highwater', 'An early look at the weapon families and the original upgrade screens.'),
    'Operators': ('Classes', 'These early screens show the original crew. In Highwater you can play 48 operators and choose from 96 classes.'),
    'Hostiles': ('Contacts', 'Each pair shows an enemy at rest and in combat. Look for the change in stance.'),
    'Districts': ('Wildcoast', 'The streets before Wildcoast. Compare these views with the new routes in the atlas.'),
    'Blender': ('', 'An original Blender study from the Eclipse collection.'),
}

# The chapter ID links directly to the matching page of Start Here.
CHAPTERS = {
    'Classes':'Classes', 'ClassGear':'Classes',
    'Armorer':'Armor',
    'Gunsmith':'Weapons', 'Highwater':'Weapons', 'Edges':'Weapons',
    'RangeHouse':'Range',
    'Contacts':'Enemies', 'Captains':'Enemies', 'RivetGuard':'Enemies', 'ShellBeasts':'Enemies',
    'SignalWorks':'Enemies',
    'GlassMarshal':'Bosses', 'WakeEngines':'Bosses', 'ConvoyGiants':'Bosses',
    'Pressureworks':'Field', 'ThreadGate':'Field',
    'Wildcoast':'Wildcoast',
}
# Standalone topics use the same filter buttons as the chapter galleries.
# Keep the book chapter separate so each topic can link to its own drill.
TOPICS = {
    'Save slots': ('Production', 'Field'),
    'Minimap': ('Districts', 'Field'),
    'Incoming fire': ('Vantage', 'Field'),
    'Skystep': ('Districts', 'Field'),
    'Skystep practice': ('RangeHouse', 'Range'),
    'Rainfront': ('Districts', 'Field'),
    'Warden drills': ('Wardens', 'Bosses'),
    'The Rehearsal': ('Rehearsal', 'Range'),
    'Specialists': ('Contacts', 'Enemies'),
    'Elite Request': ('Highwater', 'Weapons'),
    'Gun Legacy': ('GunLegacy', 'Weapons'),
    'Fitting room': ('Armorer', 'Armor'),
    'Wild Duets': ('WildDuets', 'Classes'),
}
TOOLS = {
    'Classes': ('Classes.html', 'Compare classes'),
    'ClassGear': ('Classes.html', 'Plan a build'),
    'Armorer': ('Armorer.html', 'Try the Armorer'),
    'Gunsmith': ('Gunsmith.html', 'Open Gunsmith'),
    'Highwater': ('Arsenal.html', 'Browse the Arsenal'),
    'ThreadGate': ('Expedition.html', 'Open the PvE playbook'),
    'Contacts': ('Contacts.html', 'Study enemy moves'),
    'Wildcoast': ('Atlas.html', 'Explore the atlas'),
    'RangeHouse': ('Expedition.html#practice/garden', 'Try a drill'),
    'Aperture': ('Atlas.html', 'Explore the atlas'),
    'Daybreak': ('Crew.html', 'Browse operators'),
    'Wardens': ('Expedition.html', 'Plan an Expedition'),
    'Save slots': ('Checkpoint.html', 'Back up checkpoints'),
    'Minimap': ('Bearings.html', 'Practice map reading'),
    'Skystep': ('Skystep.html', 'Watch the jump lessons'),
    'Skystep practice': ('Skystep.html', 'Watch the jump lessons'),
    'Rainfront': ('Atlas.html', 'Explore the atlas'),
    'Warden drills': ('Wardens.html', 'Practice Warden counters'),
    'Gun Legacy': ('Arsenal.html', 'Browse the Arsenal'),
    'Wild Duets': ('Partners.html', 'Compare partners'),
}
# Film key, selection title, field tip and compact label for the replay strip.
ACTIONS = {
    'path09': ('Oathkeeper', 'Hold Y and tap LB, or press 4. Citadel reply turns incoming fire into a stun.', 'Oathkeeper'),
    'path10': ('Beacon guard', 'Hold Y and tap X, or press 5. Watch for a pet pulse halfway through Lantern march.', 'Beacon guard'),
    'path11': ('Sun hammer', 'Hold Y and tap RB, or press 6. Hammer of noon ends with a burn at your aim point.', 'Sun hammer'),
    'power03': ('Vow of steel', 'Use LT + Y or 3 for the Paladin signature. Guard an incoming hit, then aim the smite.', 'Signature'),
    'form018': ('Radiant crest', 'Compare the second Oathkeeper form. Hold your ground inside the ward as its four pulses land.', 'Alternate form'),
    'skill054': ('Tempered oath', 'Watch the opening Oathkeeper skill before spending a point. Use V to pause at the gold marker.', 'First skill'),
    'echo045': ('Shield Psalm', 'Train the follow-up, then press 4 again during Citadel reply to brace and push nearby enemies away.', 'Second press'),
}
# Items outside the chapter galleries are still useful single shots.
EXTRA = {
    'Heron': ('WakeEngines', 'Cinder Heron', 'Watch the target prompt and shoot the seed before the next attack.'),
    'ClassGallery': ('Classes', 'Class roster', 'Preview a signature before you commit to a class.'),
    'ClassNecromancer': ('Classes', 'Necromancer', 'Open the Ossuary path to see Bone sanctuary. Compare its effect with the other two paths.'),
    'ClassFilmPlayer': ('Classes', 'Action replay', 'Pause at the gold marker to see the instant an effect takes hold.'),
    'ClassSkillPlayer': ('Classes', 'Skill replay', 'Compare a skill in motion with its written effect.'),
    'CastControls': ('Classes', 'Casting controls', 'Check the bindings for the action you want to practice.'),
    'Gear': ('Gunsmith', 'Vortex AR', 'Rotate the rifle and compare its handling with your equipped weapon.'),
    'HighwaterTitle': ('Classes', 'Title screen', 'The Field Guide lets you look at abilities and enemies before choosing a slot.'),
    'Operator': ('Daybreak', 'Choose an operator', 'Compare operators before you choose a class.'),
    'TrainOperator': ('RangeHouse', 'Operator practice', 'Try an operator in the practice range before choosing a build.'),
    'Reaper': ('RivetGuard', 'Reaper armor', 'Compare the silhouette and blade position across two finishes.'),
    'RivetGuard': ('RivetGuard', 'Rivet Guard', 'Track the weapon and shoulder plates to read the attack.'),
    'Skyvault': ('Aperture', 'Skyvault 121', 'In this Crosswind district, look for raised routes when moving between lanes.'),
    'ScopePlay': ('Minimap', 'Read the minimap', 'Each square spans ten metres. Aim down sights to narrow the blue cone without changing the scale.'),
    'ScopeNorth': ('Minimap', 'Find north', 'The bright notch points north. Follow the diamond and distance to your objective.'),
    'ScopeEast': ('Minimap', 'Turn east', 'In rotating mode the arrow stays pointed up. Watch the streets turn beneath it as you change direction.'),
    'ScopeFixedEast': ('Minimap', 'East with north up', 'Your arrow turns while the streets stay aligned with the full map. Leave solid blast circles and jump over broken rings.'),
    'ScopeBoldEast': ('Minimap', 'Bold map', 'Use the larger dots and edge triangles to pick out enemies. A ring around a white diamond marks a major threat.'),
    'ScopeNotices': ('Minimap', 'Compact HUD', 'Look for a gold angle inside the diamond. It marks a pinned climb and guides you to the next landing.'),
    'CabinetComfort': ('Minimap', 'Audio & display', 'Open View / O, then X / R. Use L3 / H for Bold map and R3 / N for north up. Apply with A / Enter.'),
    'ImpactBolt': ('Incoming fire', 'Trace a hit', 'Turn toward the short arc beside your sights. When it reaches the top, you face the direction the hit came from.'),
    'ImpactShield': ('Incoming fire', 'Shield hit', 'A split blue arc means your shield took the entire hit. A white diamond identifies a boss attack.'),
    'ImpactGuard': ('Incoming fire', 'Last Stand', 'Use the shrinking gold bar above health to time your escape. Heal to 80% to prepare for another heavy boss hit.'),
    'ImpactDefeat': ('Incoming fire', 'Before redeploying', 'Read the tip for the attack that dropped you. Look for its warning when you return.'),
    'SkystepMap': ('Skystep', 'Pin a climb', 'Open the map with D-pad right / M. Use R3 / N to cycle through unclaimed routes and L3 / T to clear the pin.'),
    'SkystepApproach': ('Skystep', 'Line up the jump', 'Follow the dashed route to the flat ground before the first arrow. Take a short run and jump with A / Space.'),
    'SkystepClimb': ('Skystep', 'Climb in order', 'Land on each arrow before jumping again. A fast climb earns five extra Alloy. The main prize has no time limit.'),
    'SkyRangeLaunch': ('Skystep practice', 'Behind the firing line', 'Choose Single and start fresh. Turn around before firing to find the three steps. Line up your first shot before the clock starts.'),
    'SkyRangeClear': ('Skystep practice', 'Three direct hits', 'Hit the plate from each step in order. Your time stops on the third direct hit. Shots fired in the air do not count.'),
    'AzureBaths': ('Rainfront', 'Azure Baths', 'Stay grounded in a pool as it crests to recover up to 18 mana. The water also soaks enemies on the ground.'),
    'WardensDesk': ('Warden drills', 'Choose a Warden', 'Move up or down for a family and left or right for a form. Use R3 / H to study the film before starting the duel.'),
    'GlassHarrier': ('Warden drills', 'Glass Harrier', 'When Twin rails lights up the red lanes, move sideways. Keep firing to break the attack.'),
    'RehearsalJudgeStep': ('The Rehearsal', 'Tide Judge', 'In Broadside, shoot the center plate and move 1.8 metres left. Fire a fresh shot when the left plate lights up.'),
    'HuntPrismTell': ('Specialists', 'Prism shield', 'Watch for a blue panel covering another enemy. Flank the shield or interrupt the projector.'),
    'HuntWeevilTell': ('Specialists', 'Weevil shutters', 'The mortar shutters spread before launch. Leave the ring for all three pulses, even if you defeat the Weevil first.'),
    'HuntSentryTell': ('Specialists', 'Sentry beam', 'Watch the sight close around the beam. When the warning reads Locked, strafe across the line or get behind cover.'),
    'Corsair': ('Highwater', 'Corsair in Cluster', 'Try the Corsair against the Cluster plates. Compare your accuracy at 6 and 14 metres before taking it into a Keep.'),
    'LegacyBeatSight': ('Gun Legacy', 'Faultline aftershock', 'At MK 80, release the trigger after the blast. Aim down sights and shoot the marked survivor when the bar turns gold.'),
    'SalvageTarget': ('Elite Request', 'Choose a missing gun', 'After Silver, open Elite Request in the Armory with N. Press Y / F for Find a gun and confirm a target before the third mark.'),
    'SalvageGold': ('Elite Request', 'Gold delivery', 'Use two different finishes across three marks for Gold. Press A / Enter on the receipt to inspect the gun without equipping it.'),
    'SuitRightBand': ('Fitting room', 'Right-hand ring', 'Select a finger and inspect the ring with R3 / Z. Check the stone at the top for its grade.'),
    'SuitCapeLoupe': ('Fitting room', 'Cloak close-up', 'Turn the suit to see the cloak from behind. Read the three groups of lights around the rim for its training ranks.'),
    'WildDuetGasket': ('Wild Duets', 'Gasket’s Cinder latch', 'Cast a class power and strike within four seconds. Pick a stationary group so the delayed explosion catches the pack.'),
    'WildDuetCirrus': ('Wild Duets', 'Cirrus’s Scissorwing', 'After a class power, hit the middle of the front rank. The two cuts reach 4.75 metres to either side.'),
    'Slots': ('Save slots', 'Choose a slot', 'Each mode has ten slots. Pick an empty one to start a new build while keeping your current operator.'),
    'Erase': ('Save slots', 'Check before deleting', 'Check the mode, slot and operator. Press A / Enter to keep the character. There is no in-game undo for deletion.'),
}
# Compact titles stay readable in the narrow thumbnail rail.
TITLES = {
    'Classes': {
        'ClassFirstSkill':'Paladin skill tree', 'ClassPathPlayer':'Find the effect',
        'ClassPrecision':'Precision playback',
        'ClassAllSkills':'Eleven skills per path', 'GuideActions':'The Field Guide',
        'GuideFreeze':'Freeze the warning', 'ClassChooseForm':'Choose a form',
        'ClassEncore':'Choose a follow-up', 'ClassEncorePlay':'Second press timing',
    },
    'ClassGear': {'ClassGear':'Equipment matches', 'ClassReady':'Equipped class'},
    'Armorer': {'SuitFirst':'Try a helmet', 'SuitComplete':'All 24 slots', 'SuitRing':'Ring fitting',
                'SuitTraining':'Train one piece', 'SuitRear':'Cloak and back', 'SuitChest':'Chest and amulet',
                'FieldSuitLineup':'Eight armor families'},
    'Gunsmith': {'BenchHome':'Factory setup', 'BenchSensor':'Sight sensor', 'BenchCoat':'Weapon finishes',
                 'BenchCoatDrag':'Rotate a finish', 'BenchExpandedInspect':'Inspect the assembly'},
    'Highwater': {'Shoulder58Kick':'Killick', 'Shoulder58Extract':'Killick extraction',
                  'Shoulder59Hold':'Snowline', 'Shoulder60Kick':'Thresher'},
    'Edges': {'EdgeLocker':'Melee locker', 'EdgeSkills':'Melee skills',
              'EdgeCutlass':'Cutlass', 'EdgeMaul':'Maul'},
    'RangeHouse': {'RangeHouseDesk':'Pick a drill', 'RangeHouseTrack':'Moving targets',
                   'RangeHouseResults':'Drill results'},
    'RivetGuard': {'RivetGuard_00_Parade':'Frontline armor','RivetGuard_01_Compare':'Ranged armor',
                   'RivetGuard_10_Parade':'Armor profile'},
}
TACTICS = {
    'Marshal_1_0_First': ('Glass Marshal', 'Hold near the first mark until the second chime. Move at least two metres away as soon as you hear it.'),
    'Marshal_1_1_Lens': ('Marshal’s exposed lens', 'Land a critical hit on the rotating eye to cut the volley short. The open Marshal takes 36% more damage.'),
    'Marshal_1_2_Split': ('Split formation', 'If the two blasts stay separate, move clear of both markers after the second chime.'),
    'Chainwright_0_Tell': ('Chainwright', 'Move across the marked line as the crane raises its anchor. Watch where the weight swings on its return.'),
    'Chainwright_1_Flight': ('Flying anchor', 'Aim for the weight in flight or swing a melee weapon into it. A slower blade needs an earlier start.'),
    'CinderHeron_1_Tell': ('Heron warning', 'Follow the brightest seed out of the beak. A critical hit can put it out in flight.'),
    'CinderHeron_2_Flight': ('Heron projectiles', 'Three seeds launch in the final stage. Watch for the next bright seed after you destroy the first.'),
    'CoalFerry_Wind': ('Coal Ferry', 'Look for the turquoise plate with a notch. It marks the gap in the sweep. Aim between the hammers for a bright vent.'),
    'CoalFerry_Open': ('Ferry break', 'Fire into the exposed machine as its deck buckles. Keep clear of the smaller blast at the center.'),
    'StormRay_Wind': ('Storm Ray', 'Move across the lightning marks and shoot the lit relay under the folded wing.'),
    'StormRay_Open': ('Ground the ray', 'Lower your aim with the wing as the ray drops. You have about two seconds of increased damage.'),
    'KilnCrab_Wind': ('Kiln Crab', 'Look between the two raised claws. A critical hit on the boiler stops the three-shot fan.'),
    'KilnCrab_Cracked': ('Exposed boiler', 'Press the attack when the crab slumps. Its open shell takes 35% extra damage.'),
    'Needletail_Release': ('Needletail', 'Change direction when the spine opens. Both darts travel toward your last marked position.'),
    'Needletail_Cracked': ('Open spine', 'Shoot between the launchers to interrupt the attack. Follow with a spell or heavy hit while the shell is open.'),
    'Pressure_0_Ready': ('Ram Jack', 'Line up the piston with an enemy and a wall, then shoot the press to launch it.'),
    'Pressure_0_Break': ('Second impact', 'A target slammed into a wall takes a second hit. Each machine works once per attempt.'),
    'Pressure_2_Ready': ('Arc Reel', 'Step to the side before shooting the reel. Your position determines its launch angle.'),
    'Gate_1_0_Volley': ('Through the gate', 'In a regular Expedition, land hits through the opening between the brass posts. Watch the objective for the order.'),
    'Gate_1_2_Cross': ('Fire and cross', 'On wave six, land one hit through the gap, release aim and move through the posts.'),
    'Gate_2_2_Cross': ('Cross and fire', 'On wave eight, cross first, then shoot back through the gap twice. Backing through helps you keep your aim.'),
    'SignalWorks_01_Charge': ('Lancer windup', 'Track the blue rails on the Longglass rifle. Step sideways as the shot builds.'),
    'SignalWorks_01_Fire': ('Longglass shot', 'The bolt travels in a straight line. Move across its path and keep the shooter in sight.'),
    'SignalWorks_15_Charge': ('Bastion warning', 'Look for the raised guard above the cannon and move across the three incoming bolts.'),
    'Species_01_Tell': ('Needlewing', 'When one wing dips, cross its aim. A shot through the eyes can stop the stingers.'),
    'Species_02_Tell': ('Coal Skitter', 'Step across the arrow as the legs fold. Keep moving after the leap to avoid the burning patch.'),
    'Species_03_Fire': ('Thunder Kite', 'Cut across the lightning marks. The forked pass places a bolt between the two outer strikes.'),
    'Species_04_Split': ('Brass Strider', 'The treads split just before the pods rise. Two critical hits on the lens can cancel the volley.'),
    'Species_05_Split': ('Rimclaw', 'When the wheel opens, cross the charge lane. Give the following blade sweep extra room.'),
    'Wildcoast0Peak': ('Lava Fields', 'Take a ramp above the furnace grates. A blue well takes four seconds off Nova.'),
    'Wildcoast1Peak': ('Floodwater', 'Follow the shallow channels and use the pumps for cover. A blue well takes four seconds off Heal.'),
    'Wildcoast2Peak': ('Palm Island', 'Use the palm outcrops to break sightlines, then flank under the bridge awnings. A blue well restores 9% of maximum health.'),
    'Wildcoast3Peak': ('Ochre Desert', 'Move between sundials and watch for the next blue well. Stepping in readies your dodge.'),
    'Wildcoast4Peak': ('Halo Stadium', 'Use the bleachers for cover and judge dashes by the yard lines. A blue well takes five seconds off your hero power.'),
    'Wildcoast5Peak': ('Cloud Hills', 'Take the ridge for a long shot. Drop behind the pines for a blue well to take five seconds off your pet power.'),
    'Captain1Tell': ('Pyre captain', 'Chill the captain or land a critical hit when the orange panels open. Move out of the line of circles.'),
    'Captain2Tell': ('Coil captain', 'Burn the captain or land a critical hit when the blue panels open.'),
    'Captain2Signal': ('Coil firing lane', 'Five bolts spread from the locked line. Duck behind cover or move past the edge of the fan.'),
    'Captain3Tell': ('Ward captain', 'Shock or critically hit the captain during the green pulse to stop the protection spreading to allies.'),
}
# The first screen is a short cross-section. Each image has one place in All.
LEAD = ('Wildcoast2Peak','Action_path09','SuitComplete','Heron','BenchExpandedInspect',
        'Species_04_Split','Action_path10','Action_path11','ClassPrecision','Captain1Tell','EdgeCutlass',
        'ClassFirstSkill','Wildcoast0Peak','RangeHouseTrack','ClassNecromancer','FieldSuitLineup')


# Each explicit choice comes from the highlighted row in the capture. Use
# planner keys instead of seeking into an unrelated recording of the class.
SELECTIONS = {
    'ClassPathPlayer': ('path21', 'Crimson reaper', 'Berserker'),
    'ClassPrecision': ('path23', 'Hound pursuit', 'Berserker'),
    'ClassFilmPlayer': ('power04', 'Element wheel', 'Sorcerer'),
    'ClassSkillPlayer': ('skill126', 'Heavy haft', 'Berserker'),
    'ClassFirstSkill': ('skill057', 'Knock at dusk', 'Paladin'),
    'ClassAllSkills': ('echo117', 'Final Reaping', 'Berserker'),
    'ClassGallery': ('power03', 'Vow of steel', 'Paladin'),
    'ClassNecromancer': ('path28', 'Bone sanctuary', 'Necromancer'),
    'ClassChooseForm': ('form057', 'Crypt storm', 'Necromancer'),
    'ClassEncore': ('echo139', 'Bone Shiver', 'Necromancer'),
    'ClassEncorePlay': ('echo139', 'Bone Shiver', 'Necromancer'),
    'GuideActions': ('path67', 'Howitzer rain', 'Demolitionist'),
}


# A scene has a stable image stem, a subject, a planner and one playable lesson.
# The book link lives beside the planner, including on entries without a still
# in the illustrated release notes.
FIELD_LINKS = {
    'launch': ('Production', 'FirstSector.html#try/0/0', 'Plan a first sector'),
    'saves': ('Production', 'Checkpoint.html', 'Back up checkpoints'),
    'crew': ('Operators60', 'Crew.html', 'Compare operators'),
    'harbor': ('Outlands', 'ShoreChart.html#C3-F3', 'Plan a harbor route'),
    'evenfall': ('Outlands', 'ShoreChart.html#C3-C4', 'Chart the east crossing'),
    'ferry': ('Outlands', 'ShoreChart.html#E3-F3', 'Chart the ferry'),
    'post': ('Outlands', 'ShoreChart.html#F3-G3', 'Chart the last delivery'),
    'dock_waves': ('Outlands', 'ShoreChart.html#C3-C3?lesson=watch', 'Scout the dock waves'),
    'roll_ready': ('Outlands', 'ShoreChart.html#C3-C3?lesson=roll1', 'Choose the next wall'),
    'roll_move': ('Outlands', 'ShoreChart.html#C3-C3?lesson=roll2', 'Review the roll'),
    'roll_land': ('Outlands', 'ShoreChart.html#C3-C3?lesson=roll3', 'Check the landing'),
    'school': ('Outlands', 'ShoreChart.html#C3-C3?lesson=breakwater', 'Preview Breakwater'),
    'outbound': ('Outlands', 'ShoreChart.html#C3-C3?lesson=atlas', 'Find Cinder Sound'),
    'kilns': ('Outlands', 'ShoreChart.html#C3-C3?reach=cinder', 'Open Marrow Kilns'),
    'kiln_ferry': ('Outlands', 'ShoreChart.html#C3-F3?reach=cinder', 'Plot the Moonreef ferry'),
    'coolant': ('Outlands', 'ShoreChart.html#C3-C3?reach=cinder&lesson=watch', 'Scout the Kilns waves'),
    'inbound': ('Outlands', 'ShoreChart.html#C3-C3?reach=cinder&lesson=atlas', 'Find Lantern Coast'),
    'cover': ('Outlands', 'DeckDrill.html#aim', 'Practice taking cover'),
    'camera': ('Outlands', 'DeckDrill.html#camera', 'Try the camera drill'),
    'cape': ('Mantles', 'Armorer.html', 'Try the Armorer'),
    'spells': ('SpellVerses', 'Spellbook.html', 'Compare spells'),
    'boss': ('Wardens', 'Wardens.html#fight/54/0', 'Practice Gravemast'),
    'rescue': ('Lifeline', 'LifelineBriefing.html', 'Plan a rescue'),
    'radio': ('Lifeline', 'DeckDrill.html#radio', 'Try the radio drill'),
    'pets': ('ShorePets', 'Partners.html', 'Compare partners'),
    'class': ('HighSeas', 'Classes.html#play/path288', 'Play Tacking turn'),
    'sequence': ('HighSeas', 'DeckDrill.html#class', 'Practice the sequence'),
    'shore': ('Breakshore', 'Atlas.html', 'Explore the atlas'),
    'map': ('Districts', 'Bearings.html', 'Practice map reading'),
    'landmark': ('Districts', 'Atlas.html', 'Explore the atlas'),
    'station': ('Districts', 'Expedition.html', 'Open the PvE playbook'),
    'blink': ('Contacts', 'Contacts.html#specter', 'Counter a Specter'),
    'volley': ('Contacts', 'Contacts.html#sapper', 'Counter a Sapper'),
    'hit': ('Vantage', 'Bearings.html', 'Practice bearings'),
}

# The ten landmarks are in the middle column of one Cinder Sound chart.
# A3 shows Pilot the courier. B3 shows Cut the grid. The two observations
# identify that particular set of orders without recording any player progress.
for _letter in 'ABCDEFGHIJ':
    _code = _letter+'3'
    FIELD_LINKS['yard'+_code] = ('Outlands', f'ShoreChart.html#C3-{_code}?reach=cinder&jobs=A31.B32',
                                f'Open {_code} on the chart')

# Use the full native capture names even where both editions show the same
# drill. A link to a Highwater map should still open the 1.2.1 image.
# Each row is (image, topic, link, title, field tip).
FAR_SHORE = {
    'Outlands': [
        ('Outlands04Cover', 'Low cover', 'cover', 'Under cover at Compass Dock',
         'Face the low rail and press A or Space. Aris can peek over it with LT or the right mouse button.'),
        ('Outlands20Incoming', 'Low cover', 'cover', 'Duck the next shot',
         'When INCOMING appears, release both triggers or both mouse buttons. Let the shot pass, then aim again.'),
        ('Outlands27RollReady', 'Cover roll', 'roll_ready', 'Choose a second rail',
         'Tuck in with A or Space. Let go of aim and fire, check that Evade is ready and look for a clear gap to another wall.'),
        ('Outlands28RollTurn', 'Cover roll', 'roll_move', 'Roll across the gap',
         'Push the left stick toward the next rail and tap B. On keyboard, hold a movement key and tap Ctrl. If the route is blocked, you evade instead.'),
        ('Outlands29RollLand', 'Cover roll', 'roll_land', 'Settle before peeking',
         'Wait for the cover prompt at the new rail. Aim again to peek. The Evade timer tells you when you can move to the next wall.'),
        ('Outlands03District', 'Local map', 'harbor', 'Pin a harbor lamp',
         'Open the map with D-pad right or M. Switch to District with RB or E, select a diamond and press A or Enter to track it.'),
        ('Docklight130', 'Harbor lamps', 'harbor', 'Find the brass compass',
         'Follow the amber marker to the first lamp. Look for the bright compass face between the two blue towers.'),
        ('DockSteady130', 'Harbor lamps', 'harbor', 'Stay beside the lamp',
         'Keep close as the lamp charges. Check the time remaining before leaving cover for the next diamond.'),
        ('DockInterrupted130', 'Harbor lamps', 'harbor', 'Recover a partial charge',
         'Watch the percentage beside Step back in. Return before the remaining charge drains and finish lighting this lamp.'),
        ('DockLock130', 'Harbor lamps', 'dock_waves', 'A raised compass',
         'The compass rises when a lamp locks. Light all three and return to the dock. Clear the waves before facing the guardian.'),
        ('PicketCaller130', 'Patrols', 'cover', 'Cut off a patrol call',
         'Find the SIGNAL gauge. Block a frontal bolt from cover with both triggers released, or stop the caller before backup arrives.'),
        ('Outlands25DockWarning', 'Dock waves', 'dock_waves', 'Watch the approach',
         'Stand at the mast for 1.35 seconds to start. Move freely once the countdown appears. The first group approaches from the west in this run.'),
        ('Outlands26DockFight', 'Dock waves', 'dock_waves', 'Find the four Vanguard raiders',
         'The arrow now points toward the nearest raider. Clear all four for health and a short break before the next warning.'),
        ('Outlands05Guardian', 'Dock guardian', 'boss', 'Gravemast at the dock',
         'The guardian arrives after the final wave. Strafe across the locked attack line and aim at the exposed plate.'),
        ('Outlands15Critical', 'Survival', 'camera', 'Six rounds left',
         'The dock is secure, but Aris is low on health. Check the red health readout and the last magazine notch before moving out.'),
        ('Outlands24Spells', 'Spell slots', 'spells', 'Two spells under the sights',
         'Hold LT to see mana and both costs. In this loadout, LT + LB casts Chain Lightning and LT + RB casts Fireball.'),
        ('Outlands23CapeCast', 'Mantles', 'cape', 'Sun guard',
         'Hold B or Ctrl to cast the cape power. Look above health for the shield, then check the timer above Evade.'),
        ('Outlands07Arrival', 'Crossings', 'evenfall', 'Enter Evenfall',
         'The far arch opens onto a new district. Follow the yellow counter marker through the rain and check your arrival shield.'),
        ('Outlands14Chase', 'Guarded caches', 'ferry', 'Catch the Pearl Stair carrier',
         'The briefcase shows how far away the carrier is. Watch the clock and close the gap before the carrier reaches the exit.'),
        ('OutlandsLine05Ferry', 'Lantern Lines', 'ferry', 'Ferry to The Salt Road',
         'The case travels with you from Pearl Stair. Press A or Enter to sail, or B or Escape to stay on this shore.'),
        ('OutlandsLine06Storm', 'Lantern Lines', 'ferry', 'A light in the storm',
         'Aim between the brackets at the blue light. Dodge a ground strike with B or Ctrl, then aim again for the fourth stamp.'),
        ('OutlandsLine08Complete', 'Lantern Lines', 'post', 'Five stamps at Aurora Lane',
         'Aurora Post is complete. Check the new arrival shield along the line. You can still hunt the bounty, clear the dock waves and face the guardian.'),
        ('Outlands30Dockcraft', 'Dockcraft', 'school', 'Try Breakwater',
         'From the map, press View or H. Move right to preview Breakwater and press A or Enter to equip. A block from cover now sends a shockwave.'),
        ('Outlands31CinderPass', 'Changing atlases', 'outbound', 'Sail to Cinder Sound',
         'Secure one dock, finish active deliveries and leave combat. On Region, press the left stick or G. Check the arrival dock before confirming with A or Enter.'),
        ('Outlands32CinderArrival', 'Marrow Kilns', 'kilns', 'Start among the kilns',
         'Find the amber marker and shoot the three red reactors. Each broken reactor gives a short damage boost. Return to the mast for the waves.'),
        ('Outlands33CinderChart', 'Cinder Sound map', 'kiln_ferry', 'Three bars below Salt Orchard',
         'The cyan bars at E3 mark a ferry to F3 on Moonreef. Use LT or RT to change shores, then A or Enter to track the district.'),
        ('Outlands34CinderValve', 'Cooling valve', 'coolant', 'Cool the yard',
         'Enter the cyan ring during the wave to gain shield, ready your dodge and stagger nearby enemies. Each valve works once.'),
        ('Outlands35CompactWave', 'Dock waves', 'coolant', 'Read a compact warning',
         'The Marksmen wave has six enemies left. The arrow tracks the nearest one. Release both triggers behind low cover to block frontal shots.'),
        ('Outlands36LanternPass', 'Changing atlases', 'inbound', 'Return to Lantern Coast',
         'Check the remembered dock and region before sailing back. Both atlases keep their own district progress and share your Dockcraft ranks.'),
    ],
    'Lifeline': [
        ('LifelineMedic', 'Squad radio', 'radio', 'Give Ione a post',
         'Hold LT + View and tap RB once for the medic. Tilt the right stick up and right for Hold. Release View or press A to send.'),
        ('LifelineTender', 'Escort', 'rescue', 'Bring the tender along',
         'Lead the rescue craft with the green cross toward the crew. Gasket is the green pet beside it. Look for the assist above your health.'),
        ('LifelineDepot', 'Rescue route', 'rescue', 'Seven freight or eight?',
         'X or C swaps the direct route for a guarded depot. In this run the detour adds 23 seconds and one cargo. Bring everyone home for a ninth freight.'),
        ('LanceOrder130', 'Sky Lances', 'radio', 'Two charges, one intruder',
         'Keep the intruder in your sights. Hold LT + View, tilt the right stick down and left, then release View. On keyboard, hold Y, press 5 and release Y.'),
        ('LanceLaunch130', 'Sky Lances', 'radio', 'Follow the scout’s mark',
         'Wren’s row reads MARK SET. Three pulses land on the marked intruder. Keep firing while the lift is contested.'),
        ('LifelineReceipt', 'Extraction', 'rescue', 'Everyone made it home',
         'Nine freight includes the crew bonus. Ione made three revives and Gasket assisted twice. The next sortie starts with a full radio.'),
    ],
    'Cinder Sound': [
        ('OutlandsYard02', 'Kilnwater · A3', 'yardA3', 'Glass towers at Tideglass Hall',
         'Use the lit glass towers to find A3. For the courier order shown here, stay within 12 m and follow the route in order.'),
        ('OutlandsYard07', 'Kilnwater · B3', 'yardB3', 'The bells of Brass Sound',
         'Look for the brass bells north of Marrow Kilns on the chart. In this run B3 has three reactors. Shoot them from a clear angle.'),
        ('OutlandsYard12', 'Kilnwater · C3', 'yardC3', 'Chimneys at Marrow Kilns',
         'The tall red stacks mark C3, the first landing in Cinder Sound. Check the District map for the three reactor markers.'),
        ('OutlandsYard17', 'Kilnwater · D3', 'yardD3', 'Twin sails at Threadwind',
         'Travel one gate south from C3 to the striped sails. For this lens order, aim from within 36 m and hold each sight line for 1.4 seconds.'),
        ('OutlandsYard22', 'Kilnwater · E3', 'yardE3', 'Frost spires at Salt Orchard',
         'The spires mark the last district before the central ferry. With this lamp order, stay at each lamp for 2.25 seconds before moving on.'),
        ('OutlandsYard27', 'Moonreef · F3', 'yardF3', 'The telescope at Moonreef Dome',
         'Take the E3 ferry to F3. Look for the telescope across the rooftops, then check District for your first order marker.'),
        ('OutlandsYard32', 'Moonreef · G3', 'yardG3', 'The wheel at Copper Narrows',
         'Cross south from Moonreef Dome and look for the wheel. For this bounty, approach a post and defeat its captain before moving to another.'),
        ('OutlandsYard37', 'Moonreef · H3', 'yardH3', 'Striped awnings at Kite Market',
         'Find the hanging awnings at H3. Bring each lifepod back to the dock before collecting the next. Mark the mast on the district map.'),
        ('OutlandsYard42', 'Moonreef · I3', 'yardI3', 'Copper towers at Storm Coil',
         'The coil towers rise above I3. For the order shown here, stay inside each circle for eight seconds. Leaving costs progress.'),
        ('OutlandsYard47', 'Moonreef · J3', 'yardJ3', 'The lighthouse at Beacon Crown',
         'Look for the striped lighthouse on the southern edge. Check the chart’s lens order. Choose Edit in the order card to enter your own clues.'),
    ],
    'Coast': [
        ('SailmakerStrand130', 'Sandbar beach', 'shore', 'Sailmaker Strand',
         'Dash across the sand, then run through a rolling breaker to refresh your dodge. Use the lighthouse to keep your bearings.'),
        ('PelicanReaches130', 'Ocean rig', 'shore', 'Pelican Reaches',
         'Follow the buoy line across open water. Pass alongside a striped buoy to top up your shield.'),
        ('SpindleDelta130', 'Tidal channel', 'shore', 'Spindle Delta',
         'Follow the white arrows between the flat banks. Two red supply cases sit along this route through the delta.'),
        ('SurfConduct130', 'Shallows', 'shore', 'Shock in the surf',
         'Watch the left target conduct electricity while the middle target is soaked. The two fish turn away from the splash.'),
        ('SurfCrown130', 'Shallows', 'shore', 'A shot hits the channel',
         'Look just above the sights for the ring of spray where the round struck the water. Follow the wake toward the sea arch.'),
        ('SurfWildlife130', 'Tide pools', 'shore', 'A crab on the waterline',
         'At Pelican Reaches, look along the foam near the striped buoy. The red crab has gold tips on its claws.'),
        ('BankDunes130', 'Beach grass', 'shore', 'Sea oats on the sand',
         'At Sailmaker Strand the grass grows just above the wash. Follow the sand between the stems and the water.'),
        ('BankKelp130', 'Ocean rig', 'shore', 'Kelp on the dock',
         'Look down beside the striped buoy for a gold frond and pale limpets on the blue tiles of Pelican Reaches.'),
        ('BankCattails130', 'Tidal channel', 'shore', 'Below the boardwalk',
         'Cattails rise from the dark bank at Spindle Delta. Follow the bright edge of the channel to find the next crossing.'),
        ('WetBoots130', 'Tracks', 'shore', 'Wet boot prints',
         'Step out of the shallows onto dry ground. Follow the alternating heel and toe marks back to the waterline.'),
        ('PetTracks130', 'Tracks', 'pets', 'A smaller print',
         'Look beside the grass for Skip’s paw print. Compare it with the larger boot marks on the sand.'),
    ],
    'Crew': [
        ('Deckhands12Stand', 'Flight suits', 'crew', 'Echo’s hourglass',
         'Choose tile 13 in the hangar. Compare the hourglass on Echo’s belt with the badge on the chest and the device in hand.'),
        ('Deckhands16Step', 'Flight suits', 'crew', 'Juno in stride',
         'Tile 17 shows Juno lifting the left foot from the platform. Watch the disc beside the open hand as the suit turns.'),
        ('NacreGuard130', 'Field partners', 'pets', 'Nacre braces',
         'Nacre blocks the guard’s shot from the central lane. Check the added shield and the assist timer above health.'),
        ('SequenceForms130', 'Helmsman', 'class', 'Tacking turn',
         'Choose Lee shore and inspect the three-part cast. The opening dash leaves a trail. Use the next two presses before the sequence ends.'),
        ('SequenceReply130', 'Helmsman', 'sequence', 'Wash line',
         'Watch for the blue reply marker. The second press sends a stream back down the path of your dash.'),
        ('SequenceFinish130', 'Helmsman', 'class', 'Hard port',
         'Press a third time to cut across the target twice. Pause the replay where the two blue arcs meet.'),
    ],
    'Landmarks': [
        ('SkiffGantry130', 'Skyline', 'landmark', 'A skiff above the palms',
         'The suspended boat is visible above the low roofs. Use the yellow crossbeam to find the gantry from the next street.'),
        ('GardenRoof130', 'Skyline', 'landmark', 'A garden on the roof',
         'Look above the pink storefronts for the raised garden. The arch behind the trees frames a route through the block.'),
        ('NorthGate130', 'Wayfinding', 'landmark', 'North Gate',
         'Find the white N between the two chevrons above the silo. You can spot it from below the hanging lights.'),
        ('CommonsBell130', 'Wayfinding', 'landmark', 'The commons bell',
         'Look above the striped stands. A brass bell under a small roof marks the center of this side of the arena.'),
        ('Cistern130', 'Interior', 'landmark', 'Inside the cistern',
         'Follow the blue floor lines through the hall. Check the side openings before crossing the next pool of light.'),
        ('StationBonus130', 'Endless Swarm', 'station', 'A station pays out',
         'Read the Station line after the third surge. Completing Stride adds a spark. Check Available for the next reward.'),
    ],
    'Threats': [
        ('SignalEcho130', 'Specter', 'blink', 'Claim the landing pad',
         'The diamond points to a striped pad. Get there before the Specter blinks, or land a critical hit during the warning.'),
        ('SignalLine130', 'Sapper', 'volley', 'Three shells in a line',
         'When CRIT CUTS LINE appears, aim at the Sapper’s core. A critical hit cuts the two outer shells from the volley.'),
        ('SignalCut130', 'Sapper', 'volley', 'The center shell remains',
         'CENTER ONLY confirms the interruption. Step away from the cross that remains on the ground.'),
        ('GravemastCast130', 'Warden', 'boss', 'A broadside at Orchid Reactor',
         'Find the three bars in the crown beside Gravemast’s left arm. Watch the circular shoulder plates as the broadside charges.'),
        ('GravemastHit130', 'Warden', 'boss', 'A critical hit lands',
         'Compare the same stance after the hit. The plates draw back and bright splinters scatter from the shoulders.'),
        ('ImpactBolt130', 'Incoming fire', 'hit', 'Trace the red arc',
         'Turn toward the short red arc beside your sights. When it reaches the top, you face the direction the hit came from.'),
        ('ImpactShield130', 'Incoming fire', 'hit', 'Your shield held',
         'The split blue arc on the left means the shield took the entire hit. Vega keeps 91 HP with 17 shield remaining.'),
        ('ImpactGuard130', 'Incoming fire', 'hit', 'Escape during Last Stand',
         'The gold arc signals protection. Watch the bar shrink above health and reach cover before it runs out.'),
        ('ImpactDefeat130', 'Incoming fire', 'hit', 'Read the cause of defeat',
         'Boss beam appears under Redeploying. Move behind solid cover when the beam starts again. This Campaign run retains your gear and XP.'),
    ],
    'Minimap': [],
    'Start': [
        ('FarShoreTitle130', 'Mode select', 'launch', 'Choose a mode',
         'Use the stick, D-pad or arrows to compare the five journeys. Each has ten slots. Press A or Enter to see them.'),
        ('Hangar130', 'Hangar', 'crew', 'Meet the crew',
         'Vega is first on the 60-operator roster. Use LB and RB to browse. Try a power preview before choosing a class.'),
        ('Slots130', 'Save slots', 'saves', 'Ten Expedition slots',
         'Check the mode at the top, then select an empty slot to start a separate operator. Slot 03 is highlighted here.'),
        ('OutlandsBrief130', 'Operator select', 'harbor', 'Read a district order',
         'Find the grid address below the district name. At C3, stand by all three lamps, then return to the dock to call the guardian.'),
        ('LifelineBrief130', 'Operator select', 'rescue', 'Read the first order',
         'Check your banked cargo and the first order. After deploying, hold LT and tap View to mark a target. Hold both to call the squad.'),
        ('Erase130', 'Save slots', 'saves', 'Keep a save',
         'Check the mode, slot number and operator before confirming. A or Enter keeps this slot. Back up checkpoints before deleting progress.'),
    ],
}

# The twelve map captures repeat the same bearings across four display options.
# Keep the angles adjacent so a player can compare the rotating and fixed views.
for _tag, _view, _tips in (
    ('North', 'Facing north', (
        'Start with the white direction arrow and the bright north notch. Each square on the map spans ten metres.',
        'With north fixed at the top, the arrow and notch agree while you face north. Compare the streets after turning east.',
        'Bold enlarges the contacts. Look for the nearby dots and the triangles pointing to enemies beyond the edge.',
        'The north notch stays at the top. Compare the large markers with the nearby street corners to judge distance.')),
    ('East', 'Facing east', (
        'The arrow still points up. The streets rotate beneath it and the north notch moves to the left.',
        'The streets stay aligned with the full map. The white arrow turns right as you face east.',
        'Find the larger edge triangles while the streets turn. A ring around a white diamond identifies the major threat.',
        'The enlarged markers sit on a fixed street plan. The arrow points right and north stays at the top.')),
    ('Notices', 'Notices', (
        'Follow the gold angle inside the diamond to the pinned climb. Read the distance above the map before running.',
        'The arrow turns toward the upper right. Use the fixed street corners to orient yourself while notices are on screen.',
        'Look for the larger contacts beside the route marker. Leave solid blast circles and jump over broken rings.',
        'Keep the north notch at the top. Read the enlarged threat markers and the pinned route while notices are active.')),
):
    for (_style, _title), _tip in zip((
        ('', 'Follow'), ('Fixed', 'North up'), ('Bold', 'Bold follow'), ('BoldFixed', 'Bold north up'),
    ), _tips, strict=True):
        FAR_SHORE['Minimap'].append(('Scope'+_style+_tag+'130', _view, 'map', _title+' · '+_view.lower(), _tip))


def png_size(folder, src):
    path = (folder / unquote(src)).resolve()
    if path.parent not in (folder, folder.parent/'Art') or path.suffix != '.png':
        raise ValueError(f'Unexpected gallery image {src}')
    with path.open('rb') as f:
        header = f.read(24)
    if not header.startswith(b'\x89PNG\r\n\x1a\n') or len(header) < 24:
        raise ValueError(f'Invalid PNG {path}')
    return struct.unpack('>II', header[16:24])


def index_scenes(root):
    from FarShoreFrames import hd
    from FarShoreNotes import GALLERY

    folder = (root/'Previews').resolve()
    media = folder/'ClassesMedia'
    cues = json.loads((media/'cues.js').read_text(encoding='utf-8-sig').partition('=')[2].strip().rstrip(';'))
    chapters = {key for _, key, _ in PAGES}
    results = {}
    archive = []
    def shot(key, src, title, text, group, chapter, subtitle, movie='', movie_name='', planner=None):
        if chapter and chapter not in chapters:
            raise ValueError('Missing book chapter '+chapter)
        if not title or not text:
            raise ValueError('Missing description for '+src)
        src = src.replace(' ', '%20')
        w,h = png_size(folder, src)
        guide = '../Start%20Here.html#read/'+chapter if chapter else ''
        tool = subtitle if subtitle in TOPICS and subtitle in TOOLS else chapter
        url,label = TOOLS.get(tool, ('',''))
        if group=='Operators':
            url,label = TOOLS['Daybreak']
        if movie:
            if (not re.fullmatch(r'(?:path|power)\d{2}|(?:skill|echo|form)\d{3}', movie)
                or not math.isfinite(cues.get(movie,float('nan'))) or not (media/(movie+'.mp4')).stat().st_size):
                raise ValueError('Missing action '+movie)
            url,label = 'Classes.html#play/'+movie, 'Watch '+movie_name
        if planner:
            url,label = planner
            # High Seas sequences run in the planner's live preview.
            if url.startswith('Classes.html#play/'):
                movie = url.partition('#play/')[2]
        if not url:
            url,label,guide = guide,'Read the guide',''
        if url and not (folder/unquote(url.split('#')[0])).is_file():
            raise FileNotFoundError(url)
        return dict(id=key,src=src,title=title,detail=text,group=group,topic=subtitle,
                    action=url,label=label,guide=guide,film=movie,size=f'{w} × {h}',
                    type='Blender' if group=='Blender' or key=='FieldSuitLineup' else 'Unreal')

    def add(chapter, source, caption, heading, title=''):
        name = Path(source).stem.removesuffix('121')
        if name in results:
            raise ValueError('Duplicate gallery entry '+name)
        if chapter in TOPICS:
            chapter,group = TOPICS[chapter]
        else:
            group = CHAPTERS.get(chapter, {'Daybreak':'Classes','Aperture':'Field'}.get(chapter))
        if not group:
            raise ValueError('Unmapped chapter '+chapter)
        movie = film_label = ''
        if name.startswith('Action_'):
            movie = name.removeprefix('Action_')
            if movie in ACTIONS:
                title,caption,_ = ACTIONS[movie]
                heading = 'Paladin'
            film_label = title or 'the action'
        elif name in SELECTIONS:
            movie,film_label,heading = SELECTIONS[name]
        if name in TACTICS:
            title,caption = TACTICS[name]
        if not title:
            title = TITLES.get(chapter,{}).get(name,caption.rstrip('.'))
        if caption.rstrip('.') == title:
            # A newly published capture can appear before the next title pass.
            title = re.sub(r'(?<=[a-z])(?=[A-Z])',' ',name)
        if name=='ClassReady':
            caption='Check the class shown next to Start before deploying. This operator has Paladin equipped.'
        elif name=='GuideFreeze':
            chapter,group,heading = 'Contacts','Enemies','Field Guide'
        elif name=='ClassFilmPlayer':
            title='Element wheel'
        elif name=='ClassSkillPlayer':
            title='Heavy haft'
        elif name=='ClassPathPlayer':
            title='Crimson reaper'
        elif name=='ClassEncorePlay':
            title='Bone Shiver'
        results[name] = shot(name,source,title,caption,group,chapter,heading,movie,film_label)

    for chapter in CHAPTERS:
        text = (folder/(chapter+'.md')).read_text(encoding='utf-8-sig')
        heading = {'Wildcoast':'Regional wells', 'Armorer':'Fitting room', 'Classes':'Action previews',
                   'RangeHouse':'Practice drills'}.get(chapter,text.splitlines()[0].lstrip('# ').strip())
        images = re.findall(r'!\[([^]\n]+)\]\(([\w.-]+\.png)\)',text)
        if not images:
            raise ValueError('No captures in '+chapter)
        for caption,src in images:
            # The current handbooks illustrate multiple releases. Keep the
            # historical IDs, captions and order rooted in the 1.2.1 set.
            if src.endswith('121.png') or src=='FieldSuitLineup.png':
                add(chapter, src, unescape(caption), heading)
    for stem,(chapter,title,caption) in EXTRA.items():
        if stem not in results:
            add(chapter,stem+'121.png',caption,chapter,title)
    for group,items in ECLIPSE.items():
        chapter,detail = ARCHIVE[group]
        for source,title in items:
            key = ('Art-' if group=='Blender' else '')+Path(source).stem.replace(' ','-')
            archive.append(shot(key,source+'.png',title,detail,group,chapter,'Eclipse archive'))
    ordered = [results.pop(k) for k in LEAD]+list(results.values())
    sources = [stem for batch in hd().values() for stem in batch]
    authored = [item[0] for items in FAR_SHORE.values() for item in items]
    stills = {key for key,_ in GALLERY}
    if sorted(authored)!=sorted(sources) or not stills.issubset(authored):
        raise ValueError('Far Shore gallery differs from the capture list or illustrated release notes')
    shore = []
    for group,items in FAR_SHORE.items():
        for stem,topic,action,title,tip in items:
            chapter,url,label = FIELD_LINKS[action]
            row = shot(stem,stem+'.png',title,tip,group,chapter,topic,planner=(url,label))
            if row['size']!='1920 × 1080':
                raise ValueError('Far Shore requires a native Full HD capture for '+stem)
            row['still'] = 'FarShore.html#still/'+stem if stem in stills else ''
            shore.append(row)
    # Open with a cross-section of the nine collections. Keeping a short
    # prefix of each means the individual filters retain their lesson order.
    featured = {group:1 for group in FAR_SHORE}
    featured['Outlands']=2
    sample,rest=[],[]
    for scene in shore:
        group=scene['group']
        if featured[group]>0:
            sample.append(scene)
            featured[group]-=1
        else:
            rest.append(scene)
    editions = {'farshore':sample+rest, 'highwater':ordered, 'eclipse':archive}
    for edition,bank in editions.items():
        # A shared piece of artwork can appear in different editions.
        # Within each edition every address and every file must be unique.
        for field in ('id','src'):
            if len({c[field] for c in bank})!=len(bank):
                raise ValueError('Duplicate gallery '+field+' in '+edition)
    return editions


def render(root=ROOT):
    from FarShoreNotes import CLIPS

    scenes = index_scenes(root)
    actions = [{'film':key,'title':title,'short':label} for key,(title,_,label) in ACTIONS.items()]
    clips = [{'film':key,'title':title,'short':subject} for key,subject,title,_ in CLIPS]
    old = {c['id'] for c in scenes['highwater']}
    pairs = {s['id']:s['id'][:-3] for s in scenes['farshore']
             if s['id'].endswith('130') and s['id'][:-3] in old}
    data = json.dumps(dict(scenes=scenes,actions=actions,clips=clips,pairs=pairs),
                      ensure_ascii=False,separators=(',',':'))
    return TEMPLATE.read_text(encoding='utf-8').replace('%%VERSION%%',VERSION).replace(
        '%%INDEX%%',data.replace('<',r'\u003c'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Check freshness without writing the gallery')
    args = parser.parse_args()
    file = ROOT/'Previews/Gallery.html'
    result = render()
    if args.check:
        if file.read_text(encoding='utf-8')!=result:
            raise SystemExit('Outdated gallery. Run python -B Rounds/SceneGallery.py')
    else:
        file.write_text(result,encoding='utf-8',newline='\n')
    count = result.count('"src":')
    print(f'{file.name} - Fluxfall {VERSION} - {count} local scenes')


if __name__=='__main__':
    main()

