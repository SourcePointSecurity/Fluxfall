"""Check the ASCII meshes exactly as they will be loaded by Unreal."""
from math import isfinite
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'Content' / 'Models'
weapons = 'rifle pistol shotgun lmg smg sniper ak revolver scatter coil rotary vector pulse lance hammer fang cannon prism vortex breaker needle cyclone'.split()
lengths = [61,24,72,68,42,90,65,36,59,88,76,46,65,94,64,41,79,71,74,68,98,82]
# Separate from the fixed index table used by the earlier round-trip scenes.
breakline={'bullpup':52,'breach':63,'ion':80,'harpoon':88}
bots = 'charger ranged tank drone assassin titan seraph'.split()
extra = 'warden hornet reaper medic kraken pharaoh forge oracle bastion scorpion specter sapper monk wasp hydra regent eclipse citadel'.split()
props = {'fuel':(42,115),'frost':(42,115),'cache':(None,55),'gear':(None,55),'reactor':(45,160)}
expected = set(weapons) | set(props) | {'dish','brazier'} | {'vega', 'moss', 'lux','flint','nyx','sol','rook','iris'}
expected.update(w+suffix for w in breakline for suffix in ('','_mag','_action','_preview'))
expected.update(w + '_preview' for w in weapons)
expected.update(w + '_action' for w in weapons[13:])
expected.update(w + '_mag' for w in weapons if w not in ('pistol', 'shotgun'))
expected.update(f'{b}_{part}' for b in bots for part in ('body', 'arm', 'leg'))
expected.update(f'suit_{part}' for part in 'hips spine chest neck upper fore palm thigh calf foot digit tip stage'.split())
expected.update(f'suit_pilot_{i:02d}' for i in range(22))
expected.update(f'suit_gear_{i:03d}' for i in range(320))

arc_budget = {
    'wolf_body':1250,'wolf_head':820,'wolf_fore':410,'wolf_hind':430,'wolf_tail':330,
    'tome':1100,'tome_rune':220,'fireball':400,'fireball_mantle':470,'ice_shard':150
}
expected.update(arc_budget)
# Galleria
expected.update('gall_arbour_bay gall_arbour_clerestory gall_arbour_crown gall_arbour_inside gall_arbour_pier'.split())
expected.update('gall_arbour_rail gall_arbour_way gall_haven_bay gall_haven_clerestory gall_haven_crown'.split())
expected.update('gall_haven_inside gall_haven_pier gall_haven_rail gall_haven_way gall_kiln_bay'.split())
expected.update('gall_kiln_clerestory gall_kiln_crown gall_kiln_inside gall_kiln_pier gall_kiln_rail'.split())
expected.update('gall_kiln_way gall_locker gall_zenith_bay gall_zenith_clerestory gall_zenith_crown'.split())
expected.update('gall_zenith_inside gall_zenith_pier gall_zenith_rail gall_zenith_way'.split())

# Lodestar
expected.update('bellvine_action bellvine_frame bellvine_mag bellvine_petal0 bellvine_petal1'.split())
expected.update('bellvine_petal2 bellvine_preview bellvine_seed chasm_action chasm_cradle'.split())
expected.update('chasm_frame chasm_mag chasm_preview chasm_shard chasm_vent_l'.split())
expected.update('chasm_vent_r krait_action krait_fin_l krait_fin_r krait_frame'.split())
expected.update('krait_mag krait_preview krait_rotor sundog_action sundog_frame'.split())
expected.update('sundog_mag sundog_preview sundog_rotor sundog_sleeve'.split())

# Whitecap
expected.update('white_aurora_base white_aurora_base_lo white_aurora_console white_aurora_facade white_aurora_portal'.split())
expected.update('white_aurora_rotor white_aurora_rotor_lo white_aurora_story0 white_aurora_story1 white_aurora_story2'.split())
expected.update('white_aurora_story3 white_floe_base white_floe_base_lo white_floe_console white_floe_facade'.split())
expected.update('white_floe_portal white_floe_rotor white_floe_rotor_lo white_floe_story0 white_floe_story1'.split())
expected.update('white_floe_story2 white_floe_story3 white_instrument white_kites_base white_kites_base_lo'.split())
expected.update('white_kites_console white_kites_facade white_kites_portal white_kites_rotor white_kites_rotor_lo'.split())
expected.update('white_kites_story0 white_kites_story1 white_kites_story2 white_kites_story3 white_rib'.split())
expected.update('white_rift_base white_rift_base_lo white_rift_console white_rift_facade white_rift_portal'.split())
expected.update('white_rift_rotor white_rift_rotor_lo white_rift_story0 white_rift_story1 white_rift_story2'.split())
expected.update('white_rift_story3 white_theodolite'.split())

# Lens
expected.update('lens_a_hand_box lens_a_hand_cast lens_a_hand_cast_index lens_a_hand_cradle lens_a_hand_cup'.split())
expected.update('lens_a_hand_cup_index lens_a_hand_load lens_a_hand_pair lens_a_hand_point lens_a_hand_point_index'.split())
expected.update('lens_a_hand_ready lens_a_hand_right lens_a_hand_trigger lens_a_hand_vertical lens_a_meter'.split())
expected.update('lens_a_sleeve_left lens_a_sleeve_right lens_g_hand_box lens_g_hand_cast lens_g_hand_cast_index'.split())
expected.update('lens_g_hand_cradle lens_g_hand_cup lens_g_hand_cup_index lens_g_hand_load lens_g_hand_pair'.split())
expected.update('lens_g_hand_point lens_g_hand_point_index lens_g_hand_ready lens_g_hand_right lens_g_hand_trigger'.split())
expected.update('lens_g_hand_vertical lens_g_meter lens_g_sleeve_left lens_g_sleeve_right lens_m_hand_box'.split())
expected.update('lens_m_hand_cast lens_m_hand_cast_index lens_m_hand_cradle lens_m_hand_cup lens_m_hand_cup_index'.split())
expected.update('lens_m_hand_load lens_m_hand_pair lens_m_hand_point lens_m_hand_point_index lens_m_hand_ready'.split())
expected.update('lens_m_hand_right lens_m_hand_trigger lens_m_hand_vertical lens_m_meter lens_m_sleeve_left'.split())
expected.update('lens_m_sleeve_right'.split())

# Ironwork. Each service receiver has its own set of moving parts.
service_rigs={'reed':['pump','shell'],'ox':['belt','roller'],'kite':['grip']}
for model_id,service_parts in service_rigs.items():
    expected.update(model_id+'_'+part for part in ['frame','action','mag','preview']+service_parts)
expected.update('iron_press iron_head iron_cell iron_collar'.split())
# Rootwake
expected.update('rootwake_arm rootwake_eye rootwake_font rootwake_foot rootwake_hull'.split())
expected.update('rootwake_leg rootwake_petal rootwake_ring rootwake_whip'.split())

# Prismforge
expected.update('prism1 prism2 prism3 prism4 prism5'.split())
expected.update('prism6 prism7 prism8 prism_shoe'.split())

# Longreach
expected.update('long_canopy_base long_canopy_base_lo long_canopy_console long_canopy_facade long_canopy_portal'.split())
expected.update('long_canopy_rotor long_canopy_rotor_lo long_canopy_story0 long_canopy_story1 long_canopy_story2'.split())
expected.update('long_canopy_story3 long_driver_base long_driver_base_lo long_driver_console long_driver_facade'.split())
expected.update('long_driver_portal long_driver_rotor long_driver_rotor_lo long_driver_story0 long_driver_story1'.split())
expected.update('long_driver_story2 long_driver_story3 long_summit_base long_summit_base_lo long_summit_console'.split())
expected.update('long_summit_facade long_summit_portal long_summit_rotor long_summit_rotor_lo long_summit_story0'.split())
expected.update('long_summit_story1 long_summit_story2 long_summit_story3'.split())

# Nightglass
expected.update('diadem_action diadem_frame diadem_mag diadem_mote diadem_orbit'.split())
expected.update('diadem_preview diadem_round duet_action duet_frame duet_mag'.split())
expected.update('duet_preview hailstone_action hailstone_frame hailstone_mag hailstone_pawl_l'.split())
expected.update('hailstone_pawl_r hailstone_preview hailstone_round night_bellows_drive night_bellows_hull'.split())
expected.update('night_bellows_range night_bellows_tender night_cirrus_drive night_cirrus_hull night_cirrus_range'.split())
expected.update('night_cirrus_tender night_garland_drive night_garland_hull night_garland_range night_garland_tender'.split())
expected.update('night_halcyon_drive night_halcyon_hull night_halcyon_range night_halcyon_tender shiver_action'.split())
expected.update('shiver_blade shiver_frame shiver_mag shiver_preview shiver_round'.split())

# Slipstream
expected.update('slip_halo slip_hornet_far_thigh slip_hornet_far_torso slip_hornet_far_upper slip_hornet_mid_thigh'.split())
expected.update('slip_hornet_mid_torso slip_hornet_mid_upper slip_hornet_near_foot slip_hornet_near_hand slip_hornet_near_head'.split())
expected.update('slip_hornet_near_shin slip_hornet_near_thigh slip_hornet_near_torso slip_hornet_near_upper slip_reaper_far_thigh'.split())
expected.update('slip_reaper_far_torso slip_reaper_far_upper slip_reaper_mid_thigh slip_reaper_mid_torso slip_reaper_mid_upper'.split())
expected.update('slip_reaper_near_foot slip_reaper_near_hand slip_reaper_near_head slip_reaper_near_shin slip_reaper_near_thigh'.split())
expected.update('slip_reaper_near_torso slip_reaper_near_upper slip_wasp_far_thigh slip_wasp_far_torso slip_wasp_far_upper'.split())
expected.update('slip_wasp_mid_thigh slip_wasp_mid_torso slip_wasp_mid_upper slip_wasp_near_foot slip_wasp_near_hand'.split())
expected.update('slip_wasp_near_head slip_wasp_near_shin slip_wasp_near_thigh slip_wasp_near_torso slip_wasp_near_upper'.split())
expected.update('slip_wisp_far_thigh slip_wisp_far_torso slip_wisp_far_upper slip_wisp_mid_thigh slip_wisp_mid_torso'.split())
expected.update('slip_wisp_mid_upper slip_wisp_near_foot slip_wisp_near_hand slip_wisp_near_head slip_wisp_near_shin'.split())
expected.update('slip_wisp_near_thigh slip_wisp_near_torso slip_wisp_near_upper'.split())

# Carillon
expected.update('carillon_arm_l carillon_arm_r carillon_bell carillon_crown carillon_foot'.split())
expected.update('carillon_hull carillon_leg carillon_pendulum carillon_plate carillon_spire'.split())

# Starfall
expected.update('ward_cage ward_dial'.split())
expected.update('beryl beryl_foundry deck_beryl deck_lyra lyra'.split())
expected.update('lyra_orrery'.split())

# Undertow
expected.update('plate1 plate2 plate3 plate4 plate5'.split())
expected.update('plate6 undertow_abyss_base undertow_abyss_base_lo undertow_abyss_portal undertow_abyss_rotor'.split())
expected.update('undertow_abyss_rotor_lo undertow_bloom_base undertow_bloom_base_lo undertow_bloom_portal undertow_bloom_rotor'.split())
expected.update('undertow_bloom_rotor_lo undertow_caldera_base undertow_caldera_base_lo undertow_caldera_portal undertow_caldera_rotor'.split())
expected.update('undertow_caldera_rotor_lo undertow_salt_base undertow_salt_base_lo undertow_salt_portal undertow_salt_rotor'.split())
expected.update('undertow_salt_rotor_lo undertow_story44 undertow_story45 undertow_story46 undertow_story47'.split())
expected.update('undertow_story48 undertow_story49 undertow_story50 undertow_story51 undertow_vent'.split())

# Kiln
expected.update('bellows_action bellows_frame bellows_mag bellows_preview bellows_rotor'.split())
expected.update('cadence_action cadence_frame cadence_mag cadence_preview cadence_rotor'.split())
expected.update('cleaver_action cleaver_cam cleaver_frame cleaver_mag cleaver_preview'.split())
expected.update('cleaver_rotor pitch_action pitch_frame pitch_mag pitch_preview'.split())
expected.update('pitch_rotor trident_action trident_frame trident_mag trident_preview'.split())
expected.update('trident_rotor'.split())

# Fathom
expected.update('fathom_pack_crest fathom_pack_heart fathom_pack_orbit fathom_pack_wake fathom_pyre_crest'.split())
expected.update('fathom_pyre_heart fathom_pyre_orbit fathom_pyre_wake fathom_rime_crest fathom_rime_heart'.split())
expected.update('fathom_rime_orbit fathom_rime_wake fathom_volt_crest fathom_volt_heart fathom_volt_orbit'.split())
expected.update('fathom_volt_wake'.split())

# Sightline
expected.update('deck_briar deck_flint deck_iris deck_lux deck_moss'.split())
expected.update('deck_nyx deck_rook deck_sol deck_tern deck_vega'.split())
expected.update('sight_bulwark_far_thigh sight_bulwark_far_torso sight_bulwark_far_upper sight_bulwark_mid_thigh sight_bulwark_mid_torso'.split())
expected.update('sight_bulwark_mid_upper sight_bulwark_near_foot sight_bulwark_near_hand sight_bulwark_near_head sight_bulwark_near_shin'.split())
expected.update('sight_bulwark_near_thigh sight_bulwark_near_torso sight_bulwark_near_upper sight_lancer_far_thigh sight_lancer_far_torso'.split())
expected.update('sight_lancer_far_upper sight_lancer_mid_thigh sight_lancer_mid_torso sight_lancer_mid_upper sight_lancer_near_foot'.split())
expected.update('sight_lancer_near_hand sight_lancer_near_head sight_lancer_near_shin sight_lancer_near_thigh sight_lancer_near_torso'.split())
expected.update('sight_lancer_near_upper sight_vanguard_far_thigh sight_vanguard_far_torso sight_vanguard_far_upper sight_vanguard_mid_thigh'.split())
expected.update('sight_vanguard_mid_torso sight_vanguard_mid_upper sight_vanguard_near_foot sight_vanguard_near_hand sight_vanguard_near_head'.split())
expected.update('sight_vanguard_near_shin sight_vanguard_near_thigh sight_vanguard_near_torso sight_vanguard_near_upper'.split())

# Relayfall
expected.update('relay_engine relay_engine_lo relay_stop relay_stop_lo relay_wagon'.split())
expected.update('relay_wagon_lo'.split())

# Proofroom
expected.update('courier_action courier_frame courier_preview kestrel_action kestrel_frame'.split())
expected.update('kestrel_mag kestrel_preview proof_arm proof_base proof_chest'.split())
expected.update('proof_gauge proof_head proof_wheel'.split())

# Drift
expected.update('drift_bell drift_chart drift_robot drift_skiff orrery_boot'.split())
expected.update('orrery_eye orrery_horizon orrery_hull orrery_iris orrery_lance'.split())
expected.update('orrery_orbit orrery_port orrery_shin orrery_starboard orrery_thigh'.split())

for tag in ('echo','ferris'):
    expected.update((tag,'deck_'+tag,tag+'_device',tag+'_head',tag+'_stand',tag+'_waist'))
    expected.update(f'{tag}_{part}_{side}' for side in ('l','r') for part in ('boot','hand','lower','panel','shin','thigh','upper'))
expected.update(('echo_dial','ferris_orb','ferris_saw'))
expected.update('beacon_'+s for s in ('arm','fist','hull','lamp','leg','lens'))
for tag in 'bastion harvester mender monk sapper scorpion sentinel'.split():
    for tier in ('near','mid','far'):
        parts='thigh torso upper' + (' foot hand head shin' if tier=='near' else '')
        expected.update(f'batt_{tag}_{tier}_{part}' for part in parts.split())
for region in ('leaf','oxide','codex','dusk'):
    expected.update(f'rail_{region}_{slot}' for slot in 'beacon beacon_lo car car_lo facade landing portal rotor story0 story1 story2 story3 story4 story5'.split())
expected.update('focus'+str(i) for i in range(1,5))
for enemy,parts in {'prism':'body cannon core leg shield','weevil':'body core leg pod','sentry':'body core left right tail'}.items():
    expected.update(enemy+'_'+k for k in parts.split())
vector_rigs=('recurve','rampart','dynamo','skipper')
expected.update(f'{name}_{part}' for name in vector_rigs for part in ('frame','action','mag','preview'))
expected.update('recurve_bolt recurve_cam recurve_carrier recurve_string dynamo_rotor skipper_disc skipper_rotor'.split())
expected.update('vector_'+s for s in 'archive dock furnace helix market nursery pump uplink'.split())
expected.update(w+'_frame' for w in weapons+list(breakline))
expected.update(n+'_pin' for n in ('vega','moss','lux','flint','nyx','sol','rook','iris'))
expected.update(('tern','briar','kite_arm','kite_body','sleeve_left','sleeve_right'))
expected.update('hand_'+s for s in ('box','cast','cradle','cup','load','pair','point','ready','right','trigger','vertical'))
expected.update(('body','leg','arm'))
expected.update(f'{b}_{part}' for b in ('nimbus','carapace') for part in ('leg','arm','core','body'))

def verify_arc(path,count):
    name=path.stem
    assert count<=arc_budget[name],(name,count)
    rows=[line.split() for line in path.read_text(encoding='ascii').splitlines()]
    faces={tuple(map(int,row[:3])) for row in rows}
    assert len(faces)<=8 and any((r>225 and g<65) or (b>220 and g>180 and r<140) for r,g,b in faces),name
    pts=[tuple(map(float,line[i:i+3])) for line in rows for i in (3,6,9)]
    x,y,z=zip(*pts)
    axial=max(b*b+c*c for _,b,c in pts)**.5
    if name.startswith('wolf_'):
        assert all(min(axis)<0<max(axis) for axis in [x,y,z]), (name,'outside pivot')
        if name.endswith(('fore','hind')):
            assert min(z)==-66 and max(map(abs,y))<14, (name,'paw height or spacing')
        elif name=='wolf_head':
            assert max(x)==47 and max(z)==36,name
    elif name=='tome':
        assert min(z)==0 and max(z)<15 and max(map(abs,x))<25 and max(map(abs,y))<20,name
    elif name=='tome_rune':
        assert -12<=min(z) and max(z)<=12 and min(z)+27>15,name
    elif name=='fireball':
        radius=max(a*a+b*b+c*c for a,b,c in pts)**.5
        assert 14.8<=radius<=15.001, (name,radius)
    elif name=='fireball_mantle':
        assert 21<=axial<=22.001 and min(x)==-44 and max(x)<=15,(name,axial)
    elif name=='ice_shard':
        assert min(x)==-28 and max(x)==28 and axial<=7.001 and len(faces)==3,(name,axial)
        assert all(b*b+c*c<.04 for a,b,c in pts if a==28),name

def verify(path):
    stem = path.stem
    volume = 0.
    # Lagoon.py exports a front and a reverse for each thin blade. A signed
    # volume test on their union is identically zero. Require every corner
    # of every reverse in order, including the three source color channels.
    blades={'lagoon_bush':7*2*2*2,'lagoon_fan':14*3*2*2,'lagoon_rush':11*3*2*2}.get(stem)
    paired=None
    lowest = float('inf')
    highest = -float('inf')
    count = 0
    with path.open(encoding='ascii') as f:
        for i, row in enumerate(f, 1):
            values = row.split()
            assert len(values) == 12, (path, i)
            assert all(0 <= int(c) <= 255 for c in values[:3]), (path, i)
            if blades:
                if i%2:paired=values[:6]+values[9:]+values[6:9]
                else:
                    assert values==paired,(path,i,'missing or mismatched reverse face')
                    paired=None
            pos = list(map(float, values[3:]))
            assert all(isfinite(v) for v in pos), (path, i)
            x,y,z,bx,by,bz,cx,cy,cz = pos
            if stem in props:
                radius,_ = props[stem]
                for px,py in ((x,y),(bx,by),(cx,cy)):
                    if radius is None:
                        assert abs(px)<=40 and abs(py)<=30, (path,px,py)
                    else:
                        assert px*px + py*py <= (radius+.001)**2, (path,i,px,py)

            lowest = min(lowest,z,bz,cz)
            highest = max(highest,z,bz,cz)
            u,v,w = cx-x, cy-y, cz-z
            p,q,r = bx-x, by-y, bz-z
            nx,ny,nz = v*r-w*q, w*p-u*r, u*q-v*p
            assert nx*nx+ny*ny+nz*nz > 1.e-12, (path, i)
            if stem == 'crumb_race':
                # This is a decal. Its upward-facing sheets sit on both sides
                # of the relay origin, so tetrahedral volume has no meaning.
                assert nz > 0 and nx*nx+ny*ny < nz*nz*.0001, (path, i)
                for px,py in ((x,y),(bx,by),(cx,cy)):
                    assert 37.99**2 < px*px+py*py < 284.01**2, (path, i)
            if stem == 'crumb_sill':
                assert (nz>0 and nx==ny==0) or (nx<0 and ny==nz==0), (path, i)
            volume += nx*x+ny*y+nz*z
            count += 1
    if stem == 'crumb_race':
        assert count==280 and -.31<=lowest<0 and 0<highest<.01, path
    elif stem == 'crumb_sill':
        assert count==72 and 3.64<lowest<3.66 and highest==131., path
    else:
        if blades:
            assert count==blades and paired is None and abs(volume)<1.e-5,(path,count,volume)
        else:
            assert count and volume > 0, path
    if stem in ('brazier','dish'):
        assert count <= 1200 and lowest==0, (path,count,lowest)
        assert 135<=highest<=141.1 if stem=='brazier' else 192<=highest<=210
    if stem=='eclipse_arm':
        assert highest>=72 and lowest<=-76
    if stem=='cyclone_action':
        # Rotation around the bore axis must remain below the reticle for every angle.
        for line in path.read_text().splitlines():
            v=list(map(float,line.split()[3:]))
            assert max(y*y+z*z for y,z in zip(v[1::3],v[2::3]))<9**2

    # The wheel uses its axle as a pivot. The flying vane never touches the ground.
    if stem=='carapace_leg':
        assert abs(lowest+54)<.4 and abs(highest-54)<.4,(path,lowest,highest)
    elif stem=='rootwake_leg':
        # Articulated gripper below the hip. The separate foot reaches pavement.
        assert count==442 and abs(lowest+56)<.01 and abs(highest-33.7432)<.01,(path,count,lowest,highest)
    elif stem=='rootwake_foot':
        assert count==432 and abs(lowest+85)<.01 and abs(highest-18.7113)<.01,(path,count,lowest,highest)
    elif stem=='rootwake_font':
        assert count==1200 and lowest==0 and highest==43,(path,count,lowest,highest)
    elif stem=='caravan_ram_leg':
        # Tollhorn leg segments rotate around a local hinge. The separate foot
        # carries ground contact. The Blender pose sweep checks assembled motion.
        assert count == 532 and abs(lowest+14.266)<.001 and abs(highest-14.467)<.001,(path,count,lowest,highest)
    elif stem=='carillon_leg':
        # The crown's legs rotate at Z=170. Only the separate feet contact the ground.
        assert count==672 and abs(lowest+79.8743)<.01 and abs(highest-41.5998)<.01, (path,lowest,highest)
    elif stem=='carillon_foot':
        assert count==568 and abs((170-58)+lowest)<.01 and abs(highest-4)<.01,(path,lowest,highest)
    elif stem=='reg_seer_leg':
        # The airborne Oracle has two vent pods at the hip sockets.
        assert count==364 and abs(lowest+61.09)<.01 and abs(highest-5)<.01,(path,count,lowest,highest)
    elif stem in ('prism_leg','weevil_leg'):
        # Articulated rigs use different hip heights. WildhuntQA checks the pose sweep.
        assert abs(lowest+{'prism_leg':79,'weevil_leg':42}[stem])<.01,(path,lowest)
    elif stem in ('mael_k_leg','mael_h_leg'):
        # These segments run along local X to the knee. Check the section
        # perpendicular to that shaft. Separate feet sit 11 cm above the sole.
        assert count==332 and abs(lowest+11)<.01 and abs(highest-10.747)<.01,(path,count,lowest,highest)
    elif stem in ('mael_k_foot','mael_h_foot'):
        assert count=={'mael_k_foot':404,'mael_h_foot':380}[stem]
        assert abs(lowest+11)<.01 and abs(highest-7.608)<.01,(path,lowest,highest)
    elif stem.endswith('_leg') and stem not in ('drone_leg','hornet_leg','oracle_leg','specter_leg','wasp_leg','eclipse_leg','nimbus_leg'):
        assert abs(lowest+85) < .1, (path, lowest)
    if stem in ('revolver_mag','chased_revolver_mag'):
        # Both variants have a cylinder that rotates around the bore.
        assert lowest<0 and highest>5
        if stem=='chased_revolver_mag':
            assert abs(lowest+1.403)<.01 and abs(highest-6.323)<.01,(path,lowest,highest)
    elif stem in ('reed_mag','chasm_mag'):
        # Both horizontal feed cartridges sit at the raised reload socket.
        if stem=='chasm_mag':assert count==692,(path,count)
        assert abs(lowest+8.64)<.01 and abs(highest+.565)<.01,(path,lowest,highest)
    elif stem.endswith('_mag'):
        assert lowest < -10 and highest < 4, (path, lowest, highest)
    if stem in ('flint','nyx','sol','rook','iris'):
        assert -8 < lowest < -5 and 5 < highest < 6, (path,lowest,highest)
    if stem in props:
        assert lowest==0 and highest==props[stem][1], (path,lowest,highest)
    if stem in arc_budget:verify_arc(path,count)
    return count

def verify_foe(name):
    # Front-on test of the vulnerable disk in the visible, unposed model.
    def intersections(part,dy,dz):
        for row in (root / f'{name}_{part}.tri').read_text().splitlines():
            a = list(map(float,row.split()[3:]))
            x,y,z,bx,by,bz,cx,cy,cz = a
            u,v=by-y,bz-z
            p,q=cy-y,cz-z
            det=u*q-v*p
            if abs(det)<1e-8: continue
            j=((dy-y)*q-(dz-z)*p)/det
            k=((dz-z)*u-(dy-y)*v)/det
            if min(j,k,1-j-k)>=-1e-5: yield x+j*(bx-x)+k*(cx-x)
    for dy,dz in [(0,0),(-4,0),(4,0),(0,4),(0,-4)]:
        face=max(intersections('core',dy,dz))+30
        for part,y,z in [('body',0,0),('arm',36,53),('arm',-36,53),('leg',17,0),('leg',-17,0)]:
            test_y=dy-y
            if name=='eclipse' and part=='arm' and y<0:test_y*=-1
            ahead=max(intersections(part,test_y,45+dz-z),default=-500)
            assert face>ahead, (name,part,dy,dz,ahead,face)

def verify_gun(name,length):
    from collections import Counter
    mesh=lambda suffix:Counter((root / f'{name}{suffix}.tri').read_text().splitlines())
    preview,body=mesh('_preview'),mesh('')
    mag=Counter() if name in ('pistol','shotgun') else mesh('_mag')
    # Exactly the bare weapon plus magazine. First-person body includes extra gloves.
    assert not (mag-preview),name
    action=mesh('_action') if name in weapons[13:] or name in breakline else Counter()
    assert not (action-preview),name
    assert not (action & body or action & mag),name
    assert not (preview-mag-action-body),name
    assert mesh('_frame')==preview-mag-action, (name,'bare receiver mismatch')
    assert not (mag & body),name
    assert sum((body-(preview-mag-action)).values())>1000,name
    if name in breakline:
        assert sum(body.values())+sum(action.values())+sum(mag.values())<=20000,name
        assert 200<=sum(action.values())<=3500 and 200<=sum(mag.values())<=3000,name
        assert not (mag & action),name
        for part,limit in [(body,23),(mag,8),(action,9),(preview,18)]:
            assert len({tuple(row.split()[:3]) for row in part})<=limit,(name,'material budget')
    far=-100
    for line in preview:
        v=list(map(float,line.split()[3:]))
        far=max(far,*v[::3])
        if name in weapons[7:] or name in breakline:
            assert max(v[2::3])<(18 if name in ('coil','lance','needle') else 11),name
    assert abs(far-length)<.2, (name,far,length)

_legacy_prefix = frozenset(expected)

def legacy_model_names():
    """The original meshes, independent of either Content or the ZIP being checked."""
    expected = set(_legacy_prefix)
    for b in extra:
        expected.update(f'{b}_{part}' for part in ('body','arm','leg','core'))
    expected.update((
        'mael_h_arm',
        'mael_h_foot',
        'mael_h_heart',
        'mael_h_hull',
        'mael_h_jaw',
        'mael_h_leg',
        'mael_h_neck',
        'mael_h_shin',
        'mael_h_skull',
        'mael_h_tail',
        'mael_h_talon',
        'mael_k_fang',
        'mael_k_fin',
        'mael_k_foot',
        'mael_k_hose',
        'mael_k_hull',
        'mael_k_leg',
        'mael_k_mantle',
        'mael_k_pilot',
        'mael_k_shin',
        'mael_k_siphon',
        'mael_k_streamer',
        'mael_k_turbine',
    ))
    # Breadcrumbs
    expected.update((
        'crumb_diamond', 'crumb_race', 'crumb_sill',
    ))
    # Moonwell
    expected.update((
        'moon_guard_brush', 'moon_guard_brush_lo', 'moon_guard_ear', 'moon_guard_haunch',
        'moon_guard_haunch_lo', 'moon_guard_heart', 'moon_guard_heart_lo', 'moon_guard_hock',
        'moon_guard_hock_lo', 'moon_guard_jaw', 'moon_guard_neck', 'moon_guard_pad',
        'moon_guard_rump', 'moon_guard_rump_lo', 'moon_guard_shoulder', 'moon_guard_shoulder_lo',
        'moon_guard_skull', 'moon_guard_skull_lo', 'moon_guard_tip', 'moon_guard_wrist',
        'moon_guard_wrist_lo', 'moon_hart_brush', 'moon_hart_brush_lo', 'moon_hart_ear',
        'moon_hart_haunch', 'moon_hart_haunch_lo', 'moon_hart_heart', 'moon_hart_heart_lo',
        'moon_hart_hock', 'moon_hart_hock_lo', 'moon_hart_jaw', 'moon_hart_neck',
        'moon_hart_pad', 'moon_hart_rump', 'moon_hart_rump_lo', 'moon_hart_shoulder',
        'moon_hart_shoulder_lo', 'moon_hart_skull', 'moon_hart_skull_lo', 'moon_hart_tip',
        'moon_hart_wrist', 'moon_hart_wrist_lo', 'moon_wolf_brush', 'moon_wolf_brush_lo',
        'moon_wolf_ear', 'moon_wolf_haunch', 'moon_wolf_haunch_lo', 'moon_wolf_heart',
        'moon_wolf_heart_lo', 'moon_wolf_hock', 'moon_wolf_hock_lo', 'moon_wolf_jaw',
        'moon_wolf_neck', 'moon_wolf_pad', 'moon_wolf_rump', 'moon_wolf_rump_lo',
        'moon_wolf_shoulder', 'moon_wolf_shoulder_lo', 'moon_wolf_skull', 'moon_wolf_skull_lo',
        'moon_wolf_tip', 'moon_wolf_wrist', 'moon_wolf_wrist_lo',
    ))
    # Vanguard
    expected.update((
        'guild_haven_arm', 'guild_haven_arm_lo', 'guild_haven_body', 'guild_haven_body_lo',
        'guild_haven_face', 'guild_haven_face_lo', 'guild_haven_focus', 'guild_haven_iris',
        'guild_haven_link', 'guild_haven_link_lo', 'guild_haven_outlet', 'guild_haven_shank',
        'guild_haven_shank_lo', 'guild_haven_shutter', 'guild_haven_step', 'guild_haven_thigh',
        'guild_haven_thigh_lo', 'guild_haven_waist', 'guild_haven_wing_l', 'guild_haven_wing_l_lo',
        'guild_haven_wing_r', 'guild_haven_wing_r_lo', 'guild_kiln_arm', 'guild_kiln_arm_lo',
        'guild_kiln_body', 'guild_kiln_body_lo', 'guild_kiln_face', 'guild_kiln_face_lo',
        'guild_kiln_focus', 'guild_kiln_iris', 'guild_kiln_link', 'guild_kiln_link_lo',
        'guild_kiln_outlet', 'guild_kiln_shank', 'guild_kiln_shank_lo', 'guild_kiln_shutter',
        'guild_kiln_step', 'guild_kiln_thigh', 'guild_kiln_thigh_lo', 'guild_kiln_waist',
        'guild_kiln_wing_l', 'guild_kiln_wing_l_lo', 'guild_kiln_wing_r', 'guild_kiln_wing_r_lo',
        'guild_loom_arm', 'guild_loom_arm_lo', 'guild_loom_body', 'guild_loom_body_lo',
        'guild_loom_face', 'guild_loom_face_lo', 'guild_loom_focus', 'guild_loom_iris',
        'guild_loom_link', 'guild_loom_link_lo', 'guild_loom_outlet', 'guild_loom_shank',
        'guild_loom_shank_lo', 'guild_loom_shutter', 'guild_loom_step', 'guild_loom_thigh',
        'guild_loom_thigh_lo', 'guild_loom_waist', 'guild_loom_wing_l', 'guild_loom_wing_l_lo',
        'guild_loom_wing_r', 'guild_loom_wing_r_lo', 'guild_zenith_arm', 'guild_zenith_arm_lo',
        'guild_zenith_body', 'guild_zenith_body_lo', 'guild_zenith_face', 'guild_zenith_face_lo',
        'guild_zenith_focus', 'guild_zenith_iris', 'guild_zenith_link', 'guild_zenith_link_lo',
        'guild_zenith_outlet', 'guild_zenith_shank', 'guild_zenith_shank_lo', 'guild_zenith_shutter',
        'guild_zenith_step', 'guild_zenith_thigh', 'guild_zenith_thigh_lo', 'guild_zenith_waist',
        'guild_zenith_wing_l', 'guild_zenith_wing_l_lo', 'guild_zenith_wing_r', 'guild_zenith_wing_r_lo',
    ))
    # Brassline
    expected.update((
        'accord_action', 'accord_belt', 'accord_cover', 'accord_frame',
        'accord_mag', 'accord_preview', 'accord_roller', 'accord_trigger',
        'bobbin_action', 'bobbin_frame', 'bobbin_mag', 'bobbin_preview',
        'bobbin_shuttle', 'bobbin_spindle', 'bobbin_trigger', 'ratchet_action',
        'ratchet_cam', 'ratchet_frame', 'ratchet_mag', 'ratchet_preview',
        'ratchet_pump', 'ratchet_trigger', 'shrike_action', 'shrike_fin_l',
        'shrike_fin_r', 'shrike_frame', 'shrike_mag', 'shrike_preview',
        'shrike_rocket', 'shrike_trigger',
    ))
    # Skyvault
    expected.update((
        'sky_bath_awning', 'sky_bath_base', 'sky_bath_base_lo', 'sky_bath_console',
        'sky_bath_facade', 'sky_bath_portal', 'sky_bath_rotor', 'sky_bath_rotor_lo',
        'sky_bath_story0', 'sky_bath_story1', 'sky_bath_story2', 'sky_bath_story3',
        'sky_bath_story4', 'sky_bath_story5', 'sky_fair_awning', 'sky_fair_base',
        'sky_fair_base_lo', 'sky_fair_console', 'sky_fair_facade', 'sky_fair_portal',
        'sky_fair_rotor', 'sky_fair_rotor_lo', 'sky_fair_story0', 'sky_fair_story1',
        'sky_fair_story2', 'sky_fair_story3', 'sky_fair_story4', 'sky_fair_story5',
        'sky_ink_awning', 'sky_ink_base', 'sky_ink_base_lo', 'sky_ink_console',
        'sky_ink_facade', 'sky_ink_portal', 'sky_ink_rotor', 'sky_ink_rotor_lo',
        'sky_ink_story0', 'sky_ink_story1', 'sky_ink_story2', 'sky_ink_story3',
        'sky_ink_story4', 'sky_ink_story5', 'sky_pear_awning', 'sky_pear_base',
        'sky_pear_base_lo', 'sky_pear_console', 'sky_pear_facade', 'sky_pear_portal',
        'sky_pear_rotor', 'sky_pear_rotor_lo', 'sky_pear_story0', 'sky_pear_story1',
        'sky_pear_story2', 'sky_pear_story3', 'sky_pear_story4', 'sky_pear_story5',
    ))
    # Solstice
    expected.update((
        'deck_kora', 'deck_vale', 'kora', 'kora_boot_l',
        'kora_boot_r', 'kora_device', 'kora_hand_l', 'kora_hand_r',
        'kora_head', 'kora_lower_l', 'kora_lower_r', 'kora_panel_l',
        'kora_panel_r', 'kora_shin_l', 'kora_shin_r', 'kora_stand',
        'kora_thigh_l', 'kora_thigh_r', 'kora_upper_l', 'kora_upper_r',
        'kora_waist', 'sunsteel_knot', 'sunsteel_shard', 'vale',
        'vale_boot_l', 'vale_boot_r', 'vale_device', 'vale_hand_l',
        'vale_hand_r', 'vale_head', 'vale_lower_l', 'vale_lower_r',
        'vale_panel_l', 'vale_panel_r', 'vale_shin_l', 'vale_shin_r',
        'vale_stand', 'vale_thigh_l', 'vale_thigh_r', 'vale_upper_l',
        'vale_upper_r', 'vale_waist', 'waystone_base', 'waystone_bloom',
        'waystone_fin',
    ))
    # Crown
    expected.update((
        'crown_moon_heart', 'crown_moon_orbit', 'crown_tide_heart', 'crown_tide_orbit',
        'focus5', 'focus6', 'moon_blade', 'moon_pearl',
        'tide_spire', 'wavecrest',
    ))
    # Cistern
    expected.update((
        'cis_clock_base', 'cis_clock_base_lo', 'cis_clock_console', 'cis_clock_endpost',
        'cis_clock_facade', 'cis_clock_portal', 'cis_clock_rail', 'cis_clock_rib',
        'cis_clock_rotor', 'cis_clock_rotor_lo', 'cis_clock_story0', 'cis_clock_story1',
        'cis_clock_story2', 'cis_clock_story3', 'cis_clock_story4', 'cis_clock_valve',
        'cis_reservoir_base', 'cis_reservoir_base_lo', 'cis_reservoir_console', 'cis_reservoir_endpost',
        'cis_reservoir_facade', 'cis_reservoir_portal', 'cis_reservoir_rail', 'cis_reservoir_rib',
        'cis_reservoir_rotor', 'cis_reservoir_rotor_lo', 'cis_reservoir_story0', 'cis_reservoir_story1',
        'cis_reservoir_story2', 'cis_reservoir_story3', 'cis_reservoir_story4', 'cis_reservoir_valve',
    ))
    # Argent
    expected.update((
        'argent_a_cast_flex', 'argent_a_cup_flex', 'argent_a_distal', 'argent_a_hand_box',
        'argent_a_hand_cast', 'argent_a_hand_cast_index', 'argent_a_hand_cradle', 'argent_a_hand_cup',
        'argent_a_hand_cup_index', 'argent_a_hand_load', 'argent_a_hand_pair', 'argent_a_hand_point',
        'argent_a_hand_point_index', 'argent_a_hand_ready', 'argent_a_hand_right', 'argent_a_hand_trigger',
        'argent_a_hand_vertical', 'argent_a_meter', 'argent_a_point_flex', 'argent_a_shuttle',
        'argent_a_sleeve_left', 'argent_a_sleeve_right', 'argent_g_cast_flex', 'argent_g_cup_flex',
        'argent_g_distal', 'argent_g_hand_box', 'argent_g_hand_cast', 'argent_g_hand_cast_index',
        'argent_g_hand_cradle', 'argent_g_hand_cup', 'argent_g_hand_cup_index', 'argent_g_hand_load',
        'argent_g_hand_pair', 'argent_g_hand_point', 'argent_g_hand_point_index', 'argent_g_hand_ready',
        'argent_g_hand_right', 'argent_g_hand_trigger', 'argent_g_hand_vertical', 'argent_g_meter',
        'argent_g_point_flex', 'argent_g_shuttle', 'argent_g_sleeve_left', 'argent_g_sleeve_right',
        'argent_m_cast_flex', 'argent_m_cup_flex', 'argent_m_distal', 'argent_m_hand_box',
        'argent_m_hand_cast', 'argent_m_hand_cast_index', 'argent_m_hand_cradle', 'argent_m_hand_cup',
        'argent_m_hand_cup_index', 'argent_m_hand_load', 'argent_m_hand_pair', 'argent_m_hand_point',
        'argent_m_hand_point_index', 'argent_m_hand_ready', 'argent_m_hand_right', 'argent_m_hand_trigger',
        'argent_m_hand_vertical', 'argent_m_meter', 'argent_m_point_flex', 'argent_m_shuttle',
        'argent_m_sleeve_left', 'argent_m_sleeve_right',
    ))
    # Heirloom
    expected.update((
        'heirloom_case', 'heirloom_clasp', 'heirloom_far', 'heirloom_lid',
        'heirloom_rose', 'heirloom_seed',
    ))
    # Studio
    expected.update((
        'cc_aid_desk', 'cc_aid_header', 'cc_aid_rib', 'cc_aid_shutter',
        'cc_aid_tag', 'cc_aid_vent', 'cc_folio_desk', 'cc_folio_header',
        'cc_folio_rib', 'cc_folio_shutter', 'cc_folio_tag', 'cc_folio_vent',
        'cc_grow_desk', 'cc_grow_header', 'cc_grow_rib', 'cc_grow_shutter',
        'cc_grow_tag', 'cc_grow_vent', 'cc_optic_desk', 'cc_optic_header',
        'cc_optic_rib', 'cc_optic_shutter', 'cc_optic_tag', 'cc_optic_vent',
        'cc_press_desk', 'cc_press_header', 'cc_press_rib', 'cc_press_shutter',
        'cc_press_tag', 'cc_press_vent', 'courier_mag', 'deck_beryl_base',
        'deck_beryl_chest', 'deck_beryl_head', 'deck_beryl_left', 'deck_beryl_right',
        'deck_beryl_tool', 'deck_briar_base', 'deck_briar_chest', 'deck_briar_head',
        'deck_briar_left', 'deck_briar_right', 'deck_briar_tool', 'deck_flint_base',
        'deck_flint_chest', 'deck_flint_head', 'deck_flint_left', 'deck_flint_right',
        'deck_flint_tool', 'deck_iris_base', 'deck_iris_chest', 'deck_iris_head',
        'deck_iris_left', 'deck_iris_right', 'deck_iris_tool', 'deck_lux_base',
        'deck_lux_chest', 'deck_lux_head', 'deck_lux_left', 'deck_lux_right',
        'deck_lux_tool', 'deck_lyra_base', 'deck_lyra_chest', 'deck_lyra_head',
        'deck_lyra_left', 'deck_lyra_right', 'deck_lyra_tool', 'deck_moss_base',
        'deck_moss_chest', 'deck_moss_head', 'deck_moss_left', 'deck_moss_right',
        'deck_moss_tool', 'deck_nyx_base', 'deck_nyx_chest', 'deck_nyx_head',
        'deck_nyx_left', 'deck_nyx_right', 'deck_nyx_tool', 'deck_rook_base',
        'deck_rook_chest', 'deck_rook_head', 'deck_rook_left', 'deck_rook_right',
        'deck_rook_tool', 'deck_sol_base', 'deck_sol_chest', 'deck_sol_head',
        'deck_sol_left', 'deck_sol_right', 'deck_sol_tool', 'deck_tern_base',
        'deck_tern_chest', 'deck_tern_head', 'deck_tern_left', 'deck_tern_right',
        'deck_tern_tool', 'deck_vega_base', 'deck_vega_chest', 'deck_vega_head',
        'deck_vega_left', 'deck_vega_right', 'deck_vega_tool', 'hzn_bower_finial',
        'hzn_bower_gate', 'hzn_bower_hearth', 'hzn_bower_shoe', 'hzn_bower_tread',
        'hzn_floe_finial', 'hzn_floe_gate', 'hzn_floe_hearth', 'hzn_floe_shoe',
        'hzn_floe_tread', 'hzn_forge_finial', 'hzn_forge_gate', 'hzn_forge_hearth',
        'hzn_forge_shoe', 'hzn_forge_tread', 'hzn_orbit_finial', 'hzn_orbit_gate',
        'hzn_orbit_hearth', 'hzn_orbit_shoe', 'hzn_orbit_tread',
    ))
    # Launch
    expected.update((
        'kerb_bank', 'kerb_box', 'kerb_brake', 'kerb_cargo',
        'kerb_coil', 'kerb_conduit', 'kerb_desk', 'kerb_drum',
        'kerb_sled', 'kerb_strut', 'kerb_tray', 'reg_anvil_arm',
        'reg_anvil_body', 'reg_anvil_core', 'reg_anvil_leg', 'reg_anvil_off',
        'reg_seer_arm', 'reg_seer_body', 'reg_seer_core', 'reg_seer_leg',
        'reg_seer_off', 'reg_sol_arm', 'reg_sol_body', 'reg_sol_core',
        'reg_sol_leg', 'reg_sol_off',
    ))
    # Outrider
    expected.update((
        'optic_beacon', 'optic_quay', 'optic_shoe', 'optic_zenith',
    ))
    # Furnace
    expected.update((
        'cairn', 'cairn_boot_l', 'cairn_boot_r', 'cairn_device',
        'cairn_hand_l', 'cairn_hand_r', 'cairn_head', 'cairn_lower_l',
        'cairn_lower_r', 'cairn_panel_l', 'cairn_panel_r', 'cairn_shin_l',
        'cairn_shin_r', 'cairn_stand', 'cairn_thigh_l', 'cairn_thigh_r',
        'cairn_upper_l', 'cairn_upper_r', 'cairn_waist', 'cis_bed_alert',
        'cis_bed_console', 'cis_bed_seed', 'cis_bed_wheel', 'cis_ceramic_base',
        'cis_ceramic_base_lo', 'cis_ceramic_bough', 'cis_ceramic_carrier', 'cis_ceramic_facade',
        'cis_ceramic_garland', 'cis_ceramic_portal', 'cis_ceramic_rotor', 'cis_ceramic_rotor_lo',
        'cis_ceramic_story0', 'cis_ceramic_story1', 'cis_ceramic_story2', 'cis_citrus_arch',
        'cis_citrus_base', 'cis_citrus_base_lo', 'cis_citrus_bough', 'cis_citrus_carrier',
        'cis_citrus_facade', 'cis_citrus_garland', 'cis_citrus_portal', 'cis_citrus_rotor',
        'cis_citrus_rotor_lo', 'cis_citrus_story0', 'cis_citrus_story1', 'cis_citrus_story2',
        'cis_copper_base', 'cis_copper_base_lo', 'cis_copper_bough', 'cis_copper_carrier',
        'cis_copper_facade', 'cis_copper_garland', 'cis_copper_portal', 'cis_copper_rotor',
        'cis_copper_rotor_lo', 'cis_copper_story0', 'cis_copper_story1', 'cis_copper_story2',
        'cis_palm_arch', 'cis_palm_base', 'cis_palm_base_lo', 'cis_palm_bough',
        'cis_palm_carrier', 'cis_palm_facade', 'cis_palm_garland', 'cis_palm_portal',
        'cis_palm_rotor', 'cis_palm_rotor_lo', 'cis_palm_story0', 'cis_palm_story1',
        'cis_palm_story2', 'deck_cairn', 'deck_juno', 'focus7',
        'focus8', 'furnace_barrel', 'furnace_cart', 'furnace_disc',
        'furnace_turret', 'garden_crown', 'garden_facet', 'garden_seed_heart',
        'garden_seed_orbit', 'garden_stem', 'garden_sun_heart', 'garden_sun_orbit',
        'juno', 'juno_boot_l', 'juno_boot_r', 'juno_device',
        'juno_hand_l', 'juno_hand_r', 'juno_head', 'juno_lower_l',
        'juno_lower_r', 'juno_panel_l', 'juno_panel_r', 'juno_shin_l',
        'juno_shin_r', 'juno_stand', 'juno_thigh_l', 'juno_thigh_r',
        'juno_upper_l', 'juno_upper_r', 'juno_waist',
    ))
    # Redoubt
    expected.update((
        'watch_brass_arch', 'watch_brass_arrow', 'watch_brass_attic', 'watch_brass_axle',
        'watch_brass_balcony', 'watch_brass_banner', 'watch_brass_barricade', 'watch_brass_basket',
        'watch_brass_beam', 'watch_brass_bearing', 'watch_brass_brace', 'watch_brass_bridge',
        'watch_brass_building', 'watch_brass_chestnut', 'watch_brass_cliff', 'watch_brass_column',
        'watch_brass_course', 'watch_brass_crown', 'watch_brass_depot', 'watch_brass_drop',
        'watch_brass_fillet', 'watch_brass_frame', 'watch_brass_frieze', 'watch_brass_gallery',
        'watch_brass_insignia', 'watch_brass_lamp', 'watch_brass_lantern', 'watch_brass_lever',
        'watch_brass_marquee', 'watch_brass_needle', 'watch_brass_nimbus', 'watch_brass_orbit',
        'watch_brass_pad', 'watch_brass_plate', 'watch_brass_post', 'watch_brass_pylon',
        'watch_brass_rail', 'watch_brass_runner', 'watch_brass_sacks', 'watch_brass_screen',
        'watch_brass_sea', 'watch_brass_shell', 'watch_brass_shield', 'watch_brass_signal',
        'watch_brass_skyline', 'watch_brass_slat', 'watch_brass_spire', 'watch_brass_spray',
        'watch_brass_stack', 'watch_brass_strut', 'watch_brass_swarm', 'watch_brass_tile',
        'watch_brass_track', 'watch_brass_tread', 'watch_brass_tree', 'watch_brass_triumph',
        'watch_brass_wall', 'watch_brass_wedge', 'watch_brass_window', 'watch_brass_works',
        'watch_jade_arch', 'watch_jade_arrow', 'watch_jade_attic', 'watch_jade_axle',
        'watch_jade_balcony', 'watch_jade_banner', 'watch_jade_barricade', 'watch_jade_basket',
        'watch_jade_beam', 'watch_jade_bearing', 'watch_jade_brace', 'watch_jade_bridge',
        'watch_jade_building', 'watch_jade_chestnut', 'watch_jade_cliff', 'watch_jade_column',
        'watch_jade_course', 'watch_jade_crown', 'watch_jade_depot', 'watch_jade_drop',
        'watch_jade_fillet', 'watch_jade_frame', 'watch_jade_frieze', 'watch_jade_gallery',
        'watch_jade_insignia', 'watch_jade_lamp', 'watch_jade_lantern', 'watch_jade_lever',
        'watch_jade_marquee', 'watch_jade_needle', 'watch_jade_nimbus', 'watch_jade_orbit',
        'watch_jade_pad', 'watch_jade_plate', 'watch_jade_post', 'watch_jade_pylon',
        'watch_jade_rail', 'watch_jade_runner', 'watch_jade_sacks', 'watch_jade_screen',
        'watch_jade_sea', 'watch_jade_shell', 'watch_jade_shield', 'watch_jade_signal',
        'watch_jade_skyline', 'watch_jade_slat', 'watch_jade_spire', 'watch_jade_spray',
        'watch_jade_stack', 'watch_jade_strut', 'watch_jade_swarm', 'watch_jade_tile',
        'watch_jade_track', 'watch_jade_tread', 'watch_jade_tree', 'watch_jade_triumph',
        'watch_jade_wall', 'watch_jade_wedge', 'watch_jade_window', 'watch_jade_works',
        'watch_mill_arch', 'watch_mill_arrow', 'watch_mill_attic', 'watch_mill_axle',
        'watch_mill_balcony', 'watch_mill_banner', 'watch_mill_barricade', 'watch_mill_basket',
        'watch_mill_beam', 'watch_mill_bearing', 'watch_mill_brace', 'watch_mill_bridge',
        'watch_mill_building', 'watch_mill_chestnut', 'watch_mill_cliff', 'watch_mill_column',
        'watch_mill_course', 'watch_mill_crown', 'watch_mill_depot', 'watch_mill_drop',
        'watch_mill_fillet', 'watch_mill_frame', 'watch_mill_frieze', 'watch_mill_gallery',
        'watch_mill_insignia', 'watch_mill_lamp', 'watch_mill_lantern', 'watch_mill_lever',
        'watch_mill_marquee', 'watch_mill_needle', 'watch_mill_nimbus', 'watch_mill_orbit',
        'watch_mill_pad', 'watch_mill_plate', 'watch_mill_post', 'watch_mill_pylon',
        'watch_mill_rail', 'watch_mill_runner', 'watch_mill_sacks', 'watch_mill_screen',
        'watch_mill_sea', 'watch_mill_shell', 'watch_mill_shield', 'watch_mill_signal',
        'watch_mill_skyline', 'watch_mill_slat', 'watch_mill_spire', 'watch_mill_spray',
        'watch_mill_stack', 'watch_mill_strut', 'watch_mill_swarm', 'watch_mill_tile',
        'watch_mill_track', 'watch_mill_tread', 'watch_mill_tree', 'watch_mill_triumph',
        'watch_mill_wall', 'watch_mill_wedge', 'watch_mill_window', 'watch_mill_works',
        'watchrig_bore', 'watchrig_cage', 'watchrig_carriage', 'watchrig_case',
        'watchrig_catch', 'watchrig_compass', 'watchrig_dial', 'watchrig_drum',
        'watchrig_fan', 'watchrig_finder', 'watchrig_flux', 'watchrig_fork',
        'watchrig_governor', 'watchrig_guide', 'watchrig_halo', 'watchrig_hood',
        'watchrig_horn', 'watchrig_leaf', 'watchrig_mask', 'watchrig_mount',
        'watchrig_pad', 'watchrig_pintle', 'watchrig_plant', 'watchrig_prism',
        'watchrig_prize', 'watchrig_rail', 'watchrig_rotor', 'watchrig_ruff',
        'watchrig_seed', 'watchrig_spool', 'watchrig_station', 'watchrig_switch',
        'watchrig_tower', 'watchrig_tray', 'watchrig_vane',
    ))
    # Prism
    expected.update((
        'witness_harrier_hood', 'witness_harrier_iris', 'witness_harrier_lid', 'witness_haven_hood',
        'witness_haven_iris', 'witness_haven_lid', 'witness_kiln_hood', 'witness_kiln_iris',
        'witness_kiln_lid', 'witness_loom_hood', 'witness_loom_iris', 'witness_loom_lid',
        'witness_piledriver_hood', 'witness_piledriver_iris', 'witness_piledriver_lid', 'witness_vesper_hood',
        'witness_vesper_iris', 'witness_vesper_lid', 'witness_zenith_hood', 'witness_zenith_iris',
        'witness_zenith_lid',
    ))
    # Vantage
    expected.update((
        'pursuit_ram_far_thigh', 'pursuit_ram_far_torso', 'pursuit_ram_far_upper', 'pursuit_ram_mid_thigh',
        'pursuit_ram_mid_torso', 'pursuit_ram_mid_upper', 'pursuit_ram_near_fist', 'pursuit_ram_near_head',
        'pursuit_ram_near_shin', 'pursuit_ram_near_shoe', 'pursuit_ram_near_thigh', 'pursuit_ram_near_torso',
        'pursuit_ram_near_upper', 'pursuit_razor_far_thigh', 'pursuit_razor_far_torso', 'pursuit_razor_far_upper',
        'pursuit_razor_mid_thigh', 'pursuit_razor_mid_torso', 'pursuit_razor_mid_upper', 'pursuit_razor_near_fist',
        'pursuit_razor_near_head', 'pursuit_razor_near_shin', 'pursuit_razor_near_shoe', 'pursuit_razor_near_thigh',
        'pursuit_razor_near_torso', 'pursuit_razor_near_upper',
    ))
    # Zephyr
    expected.update((
        'cis_nacre_apron', 'cis_nacre_base', 'cis_nacre_base_lo', 'cis_nacre_eave',
        'cis_nacre_facade', 'cis_nacre_foyer', 'cis_nacre_gust', 'cis_nacre_plate',
        'cis_nacre_portal', 'cis_nacre_rotor', 'cis_nacre_rotor_lo', 'cis_nacre_sail',
        'cis_nacre_seal', 'cis_nacre_shrine', 'cis_nacre_sky', 'cis_nacre_stall',
        'cis_silk_apron', 'cis_silk_base', 'cis_silk_base_lo', 'cis_silk_eave',
        'cis_silk_facade', 'cis_silk_foyer', 'cis_silk_gust', 'cis_silk_plate',
        'cis_silk_portal', 'cis_silk_rotor', 'cis_silk_rotor_lo', 'cis_silk_sail',
        'cis_silk_seal', 'cis_silk_shrine', 'cis_silk_sky', 'cis_silk_stall',
        'cis_vane_apron', 'cis_vane_base', 'cis_vane_base_lo', 'cis_vane_eave',
        'cis_vane_facade', 'cis_vane_foyer', 'cis_vane_gust', 'cis_vane_plate',
        'cis_vane_portal', 'cis_vane_rotor', 'cis_vane_rotor_lo', 'cis_vane_sail',
        'cis_vane_seal', 'cis_vane_shrine', 'cis_vane_sky', 'cis_vane_stall',
    ))
    # Parallax
    expected.update((
        'skyline_bellgarden_cradle', 'skyline_bellgarden_flight', 'skyline_bellgarden_hull', 'skyline_bellgarden_port',
        'skyline_bellgarden_starboard', 'skyline_lifeline_cradle', 'skyline_lifeline_flight', 'skyline_lifeline_hull',
        'skyline_lifeline_port', 'skyline_lifeline_starboard', 'skyline_rookery_cradle', 'skyline_rookery_flight',
        'skyline_rookery_hull', 'skyline_rookery_port', 'skyline_rookery_starboard', 'skyline_tidewing_cradle',
        'skyline_tidewing_flight', 'skyline_tidewing_hull', 'skyline_tidewing_port', 'skyline_tidewing_starboard',
    ))
    # Summit
    expected.update((
        'cis_ohm_choir', 'cis_ohm_console', 'cis_ohm_dial', 'cis_ohm_dish',
        'cis_ohm_flag', 'cis_ohm_frieze', 'cis_ohm_iris', 'cis_ohm_key',
        'cis_ohm_post', 'cis_ohm_ring', 'cis_ohm_rug', 'cis_ohm_vault',
        'cis_pearl_choir', 'cis_pearl_console', 'cis_pearl_dial', 'cis_pearl_dish',
        'cis_pearl_flag', 'cis_pearl_frieze', 'cis_pearl_iris', 'cis_pearl_key',
        'cis_pearl_post', 'cis_pearl_ring', 'cis_pearl_rug', 'cis_pearl_vault',
        'cis_weft_choir', 'cis_weft_console', 'cis_weft_dial', 'cis_weft_dish',
        'cis_weft_flag', 'cis_weft_frieze', 'cis_weft_iris', 'cis_weft_key',
        'cis_weft_post', 'cis_weft_ring', 'cis_weft_rug', 'cis_weft_vault',
        'summit_a_drive', 'summit_a_eye', 'summit_a_guard_l', 'summit_a_guard_r',
        'summit_a_heart', 'summit_a_hull', 'summit_a_lever', 'summit_a_phase',
        'summit_a_ram', 'summit_a_rim', 'summit_a_shock', 'summit_a_stack',
        'summit_a_vent', 'summit_a_wheel', 'summit_n_arm', 'summit_n_banner_l',
        'summit_n_banner_r', 'summit_n_crest_l', 'summit_n_crest_r', 'summit_n_eye',
        'summit_n_fan_l', 'summit_n_fan_r', 'summit_n_foot', 'summit_n_guard_l',
        'summit_n_guard_r', 'summit_n_heart', 'summit_n_hull', 'summit_n_lower',
        'summit_n_mantle', 'summit_n_phase', 'summit_n_rim', 'summit_n_shin',
        'summit_n_thigh', 'summit_w_barb_l', 'summit_w_barb_r', 'summit_w_cloak_l',
        'summit_w_cloak_r', 'summit_w_elbow', 'summit_w_eye', 'summit_w_guard_l',
        'summit_w_guard_r', 'summit_w_heart', 'summit_w_high_l', 'summit_w_high_r',
        'summit_w_hull', 'summit_w_low_l', 'summit_w_low_r', 'summit_w_mid_l',
        'summit_w_mid_r', 'summit_w_orbit', 'summit_w_phase', 'summit_w_rim',
        'summit_w_tape', 'summit_w_tassel',
    ))
    # Aurora
    expected.update((
        'cicada_action', 'cicada_fin_l', 'cicada_fin_r', 'cicada_frame',
        'cicada_hub', 'cicada_iron', 'cicada_lockwing_preview', 'cicada_mag',
        'cicada_preview', 'cicada_tape', 'cicada_trigger', 'cis_bore_arm',
        'cis_bore_branch', 'cis_bore_chest', 'cis_bore_console', 'cis_bore_exit_console',
        'cis_bore_header', 'cis_bore_leaf', 'cis_bore_lid', 'cis_bore_machine',
        'cis_bore_mural', 'cis_bore_niche', 'cis_bore_one', 'cis_bore_relief',
        'cis_bore_stack', 'cis_bore_three', 'cis_bore_two', 'cis_draft_cup_mast',
        'cis_draft_cup_vane', 'cis_draft_iris_mast', 'cis_draft_iris_vane', 'cis_draft_kiln_mast',
        'cis_draft_kiln_vane', 'cis_draft_snow_mast', 'cis_draft_snow_vane', 'cis_locks_arm',
        'cis_locks_branch', 'cis_locks_chest', 'cis_locks_console', 'cis_locks_exit_console',
        'cis_locks_header', 'cis_locks_leaf', 'cis_locks_lid', 'cis_locks_machine',
        'cis_locks_mural', 'cis_locks_niche', 'cis_locks_one', 'cis_locks_relief',
        'cis_locks_stack', 'cis_locks_three', 'cis_locks_two', 'cis_spire_arm',
        'cis_spire_branch', 'cis_spire_chest', 'cis_spire_console', 'cis_spire_exit_console',
        'cis_spire_header', 'cis_spire_leaf', 'cis_spire_lid', 'cis_spire_machine',
        'cis_spire_mural', 'cis_spire_niche', 'cis_spire_one', 'cis_spire_relief',
        'cis_spire_stack', 'cis_spire_three', 'cis_spire_two', 'fanlight_action',
        'fanlight_bow_l', 'fanlight_bow_r', 'fanlight_frame', 'fanlight_iron',
        'fanlight_mag', 'fanlight_nock', 'fanlight_preview', 'fanlight_sunspoke',
        'fanlight_sunspoke_preview', 'fanlight_trigger', 'longspur_action', 'longspur_frame',
        'longspur_hammer', 'longspur_iron', 'longspur_lifter', 'longspur_loop',
        'longspur_mag', 'longspur_preview', 'longspur_trigger', 'stoker_action',
        'stoker_coil', 'stoker_counterflow', 'stoker_counterflow_preview', 'stoker_frame',
        'stoker_iron', 'stoker_jaw_l', 'stoker_jaw_r', 'stoker_mag',
        'stoker_preview', 'stoker_trigger', 'tapper_action', 'tapper_frame',
        'tapper_gauge', 'tapper_iron', 'tapper_mag', 'tapper_pistons',
        'tapper_preview', 'tapper_pump', 'tapper_trigger', 'tine_action',
        'tine_bridge', 'tine_fork_l', 'tine_fork_r', 'tine_frame',
        'tine_iron', 'tine_mag', 'tine_preview', 'tine_trigger',
    ))
    # Zenith
    expected.update((
        'letter_body', 'letter_dish', 'letter_drum', 'letter_flag',
        'letter_foot', 'zenith_orbit_pack', 'zenith_orbit_port', 'zenith_orbit_star',
        'zenith_relay_pack', 'zenith_relay_port', 'zenith_relay_star', 'zenith_thurible_pack',
        'zenith_thurible_port', 'zenith_thurible_star',
    ))
    # Aperture
    expected.update((
        'cis_bore_eccentric', 'cis_bore_horizon', 'cis_bore_ladle', 'cis_bore_pediment',
        'cis_bore_press', 'cis_bore_ram', 'cis_bore_seal', 'cis_locks_aqueduct',
        'cis_locks_glassfin', 'cis_locks_horizon', 'cis_locks_pediment', 'cis_locks_reef',
        'cis_locks_rudder', 'cis_locks_seal', 'cis_locks_tack', 'cis_spire_glint',
        'cis_spire_horizon', 'cis_spire_meridian', 'cis_spire_pediment', 'cis_spire_seal',
        'cis_spire_solarium',
    ))
    # Tandem
    expected.update((
        'cis_ohm_cradle', 'cis_ohm_crown_console', 'cis_ohm_tread_console', 'cis_pearl_cradle',
        'cis_pearl_crown_console', 'cis_pearl_tread_console', 'cis_weft_cradle', 'cis_weft_crown_console',
        'cis_weft_tread_console', 'raidmark_anvil_base', 'raidmark_anvil_base_aureate', 'raidmark_anvil_dial',
        'raidmark_anvil_dial_aureate', 'raidmark_nacre_base', 'raidmark_nacre_base_aureate', 'raidmark_nacre_dial',
        'raidmark_nacre_dial_aureate', 'raidmark_weaver_base', 'raidmark_weaver_base_aureate', 'raidmark_weaver_dial',
        'raidmark_weaver_dial_aureate', 'tandem_cradle_hull', 'tandem_cradle_jaw_l', 'tandem_cradle_jaw_r',
        'tandem_cradle_screw_l', 'tandem_cradle_screw_r', 'tandem_cradle_spool', 'tandem_cradle_trim_l',
        'tandem_cradle_trim_r', 'tandem_cradle_winch_l', 'tandem_cradle_winch_r', 'tandem_finch_chin',
        'tandem_finch_cowl', 'tandem_finch_fan_l', 'tandem_finch_fan_r', 'tandem_finch_hull',
        'tandem_finch_iris', 'tandem_finch_spar_l', 'tandem_finch_spar_r',
    ))
    # Aether
    expected.update((
        'aegisguard_harrier_arm', 'aegisguard_harrier_arm_lo', 'aegisguard_harrier_belt', 'aegisguard_harrier_calf',
        'aegisguard_harrier_calf_lo', 'aegisguard_harrier_fan_l', 'aegisguard_harrier_fan_l_lo', 'aegisguard_harrier_fan_r',
        'aegisguard_harrier_fan_r_lo', 'aegisguard_harrier_hood', 'aegisguard_harrier_hood_lo', 'aegisguard_harrier_hull',
        'aegisguard_harrier_hull_lo', 'aegisguard_harrier_iris', 'aegisguard_harrier_port', 'aegisguard_harrier_shoulder',
        'aegisguard_harrier_shoulder_lo', 'aegisguard_harrier_tab', 'aegisguard_harrier_thigh', 'aegisguard_harrier_thigh_lo',
        'aegisguard_harrier_toe', 'aegisguard_harrier_toe_lo', 'aegisguard_harrier_tool', 'aegisguard_harrier_tool_lo',
        'aegisguard_piledriver_arm', 'aegisguard_piledriver_arm_lo', 'aegisguard_piledriver_belt', 'aegisguard_piledriver_calf',
        'aegisguard_piledriver_calf_lo', 'aegisguard_piledriver_fan_l', 'aegisguard_piledriver_fan_l_lo', 'aegisguard_piledriver_fan_r',
        'aegisguard_piledriver_fan_r_lo', 'aegisguard_piledriver_hood', 'aegisguard_piledriver_hood_lo', 'aegisguard_piledriver_hull',
        'aegisguard_piledriver_hull_lo', 'aegisguard_piledriver_iris', 'aegisguard_piledriver_port', 'aegisguard_piledriver_shoulder',
        'aegisguard_piledriver_shoulder_lo', 'aegisguard_piledriver_tab', 'aegisguard_piledriver_thigh', 'aegisguard_piledriver_thigh_lo',
        'aegisguard_piledriver_toe', 'aegisguard_piledriver_toe_lo', 'aegisguard_piledriver_tool', 'aegisguard_piledriver_tool_lo',
        'aegisguard_vesper_arm', 'aegisguard_vesper_arm_lo', 'aegisguard_vesper_belt', 'aegisguard_vesper_calf',
        'aegisguard_vesper_calf_lo', 'aegisguard_vesper_fan_l', 'aegisguard_vesper_fan_l_lo', 'aegisguard_vesper_fan_r',
        'aegisguard_vesper_fan_r_lo', 'aegisguard_vesper_hood', 'aegisguard_vesper_hood_lo', 'aegisguard_vesper_hull',
        'aegisguard_vesper_hull_lo', 'aegisguard_vesper_iris', 'aegisguard_vesper_port', 'aegisguard_vesper_shoulder',
        'aegisguard_vesper_shoulder_lo', 'aegisguard_vesper_tab', 'aegisguard_vesper_thigh', 'aegisguard_vesper_thigh_lo',
        'aegisguard_vesper_toe', 'aegisguard_vesper_toe_lo', 'aegisguard_vesper_tool', 'aegisguard_vesper_tool_lo',
        'tithe_body', 'tithe_cannon', 'tithe_coffer', 'tithe_fork',
        'tithe_lid', 'tithe_sail_l', 'tithe_sail_r', 'tithe_tail',
        'tithe_vane',
    ))
    # Beacon
    expected.update((
        'beacon_arch', 'beacon_basin', 'beacon_cap', 'beacon_chime',
        'beacon_cloth', 'beacon_cog', 'beacon_cutter', 'beacon_flag',
        'beacon_fresnel', 'beacon_gallery', 'beacon_garden', 'beacon_isle',
        'beacon_key', 'beacon_locker', 'beacon_rose', 'beacon_sextant',
        'beacon_stack', 'beacon_tablet', 'beacon_wreck', 'keeper_beard',
        'keeper_boot', 'keeper_chain', 'keeper_crown', 'keeper_davit',
        'keeper_ecliptic', 'keeper_epaulette', 'keeper_equator', 'keeper_halo',
        'keeper_helm', 'keeper_hull', 'keeper_mantle', 'keeper_piston',
        'keeper_plinth', 'keeper_shutter_l', 'keeper_shutter_r', 'keeper_stay',
        'keeper_sun', 'keeper_toll', 'keeper_weight', 'longspur_northglass_frame',
        'longspur_northglass_preview', 'longspur_northglass_rose', 'signal_bell', 'signal_needle',
        'signal_wings', 'tapper_breaksong_choir', 'tapper_breaksong_frame', 'tapper_breaksong_preview',
        'tine_twinflash_frame', 'tine_twinflash_key', 'tine_twinflash_mirror_l', 'tine_twinflash_mirror_r',
        'tine_twinflash_preview',
    ))
    # Rivet
    expected.update((
        'ak_machined_dial', 'ak_machined_jacket', 'ak_machined_preview', 'coil_machined_dial',
        'coil_machined_jacket', 'coil_machined_preview', 'pulse_machined_dial', 'pulse_machined_jacket',
        'pulse_machined_preview', 'revolver_machined_dial', 'revolver_machined_jacket', 'revolver_machined_preview',
        'rivet_10_drive', 'rivet_10_rail', 'rivet_11_drive', 'rivet_11_rail',
        'rivet_12_drive', 'rivet_12_rail', 'rivet_5_drive', 'rivet_5_rail',
        'rivet_6_drive', 'rivet_6_rail', 'rivet_7_drive', 'rivet_7_rail',
        'rivet_8_drive', 'rivet_8_rail', 'rivet_9_drive', 'rivet_9_rail',
        'rivet_hull', 'rivet_link', 'rivet_rifle', 'rivet_short',
        'rivet_valve', 'rivet_vapor', 'scatter_machined_dial', 'scatter_machined_jacket',
        'scatter_machined_preview', 'sniper_machined_dial', 'sniper_machined_jacket', 'sniper_machined_preview',
    ))
    # Estuary
    expected.update((
        'estuary_armature', 'estuary_barrel', 'estuary_basket', 'estuary_bloom',
        'estuary_bract', 'estuary_bulb', 'estuary_chest', 'estuary_cloud',
        'estuary_comb', 'estuary_courier', 'estuary_court', 'estuary_crate',
        'estuary_delta', 'estuary_drain', 'estuary_elder', 'estuary_fern',
        'estuary_field', 'estuary_fin', 'estuary_finlet', 'estuary_fruit',
        'estuary_fruiting', 'estuary_fulgur', 'estuary_gantry', 'estuary_glass',
        'estuary_grille', 'estuary_grove', 'estuary_hawser', 'estuary_hedge',
        'estuary_hive', 'estuary_iris', 'estuary_kite', 'estuary_ladder',
        'estuary_ladle', 'estuary_lichen', 'estuary_lid', 'estuary_lightning',
        'estuary_lily', 'estuary_lintel', 'estuary_orange', 'estuary_packet',
        'estuary_path', 'estuary_pearled', 'estuary_pomelo', 'estuary_press',
        'estuary_pump', 'estuary_reed', 'estuary_reel', 'estuary_rib',
        'estuary_risers', 'estuary_rope', 'estuary_sail', 'estuary_shelf',
        'estuary_shoal', 'estuary_sign', 'estuary_skiff', 'estuary_stamp',
        'estuary_stem', 'estuary_stream', 'estuary_strut', 'estuary_turbine',
        'estuary_vane', 'estuary_viaduct', 'estuary_vine', 'estuary_water',
        'estuary_weather', 'estuary_weir', 'estuary_wheel', 'estuary_wildrice',
        'terrace_n_bee', 'terrace_n_bent', 'terrace_n_cane', 'terrace_n_eye',
        'terrace_n_graft', 'terrace_n_heart', 'terrace_n_hood', 'terrace_n_hose',
        'terrace_n_hull', 'terrace_n_lid_l', 'terrace_n_lid_r', 'terrace_n_lip',
        'terrace_n_phase', 'terrace_n_rim', 'terrace_n_roots', 'terrace_n_stem',
        'terrace_n_wing', 'terrace_s_bridle', 'terrace_s_cord', 'terrace_s_drop',
        'terrace_s_eye', 'terrace_s_heart', 'terrace_s_hull', 'terrace_s_lid_l',
        'terrace_s_lid_r', 'terrace_s_phase', 'terrace_s_rim', 'terrace_s_skirt',
        'terrace_s_spindle', 'terrace_s_storm', 'terrace_s_trail', 'terrace_t_claw_l',
        'terrace_t_claw_r', 'terrace_t_eye', 'terrace_t_fore', 'terrace_t_haunch',
        'terrace_t_heart', 'terrace_t_hull', 'terrace_t_lid_l', 'terrace_t_lid_r',
        'terrace_t_paddle', 'terrace_t_phase', 'terrace_t_rim', 'terrace_t_shin',
        'terrace_t_toe',
    ))
    # Palimpsest
    expected.update((
        'printing_die_1', 'printing_die_2', 'printing_die_3',
    ))
    # Opaline
    expected.update((
        'opal_b_cord', 'opal_b_hood', 'opal_b_lash', 'opal_b_oar_l',
        'opal_b_oar_r', 'opal_b_pearl', 'opal_c_antenna_l', 'opal_c_antenna_r',
        'opal_c_arm', 'opal_c_breast', 'opal_c_comb', 'opal_c_fluke',
        'opal_c_flute', 'opal_c_frill_l', 'opal_c_frill_r', 'opal_c_key',
        'opal_c_lid_l', 'opal_c_lid_r', 'opal_c_mask', 'opal_c_pearl',
        'opal_c_prong', 'opal_c_sail_l', 'opal_c_sail_r', 'opal_c_scale',
        'opal_c_tip', 'opal_c_veil_l', 'opal_c_veil_r', 'opal_c_wand',
        'opal_r_claw', 'opal_r_coat', 'opal_r_hip', 'opal_r_pincer_l',
        'opal_r_pincer_r', 'opal_r_shin', 'opera_arch', 'opera_badge',
        'opera_balcony', 'opera_banner', 'opera_basket', 'opera_beaconpost',
        'opera_bench', 'opera_box', 'opera_bridge', 'opera_buoy',
        'opera_choir', 'opera_chord', 'opera_clapper', 'opera_corbel',
        'opera_cord', 'opera_crawl', 'opera_crown', 'opera_curtain',
        'opera_dial', 'opera_door', 'opera_drapery', 'opera_drawer',
        'opera_drum', 'opera_echo', 'opera_entrance', 'opera_fan',
        'opera_filigree', 'opera_finial', 'opera_foil', 'opera_foot',
        'opera_gill', 'opera_goblet', 'opera_grotto', 'opera_harp',
        'opera_irispoint', 'opera_karst', 'opera_keystone', 'opera_kiosk',
        'opera_lamp', 'opera_lid', 'opera_lock', 'opera_lunette',
        'opera_mandala', 'opera_marquee', 'opera_mask', 'opera_mirror',
        'opera_moulding', 'opera_nave', 'opera_partition', 'opera_pearl',
        'opera_pedestal', 'opera_pier', 'opera_pilaster', 'opera_pipe',
        'opera_plate', 'opera_portal', 'opera_prism', 'opera_rack',
        'opera_radius', 'opera_rail', 'opera_reef', 'opera_relief',
        'opera_ribbon', 'opera_roll', 'opera_rope', 'opera_roundel',
        'opera_sailshell', 'opera_score', 'opera_seam', 'opera_shell',
        'opera_ship', 'opera_skylight', 'opera_spindle', 'opera_spire',
        'opera_splice', 'opera_stand', 'opera_steps', 'opera_stipe',
        'opera_support', 'opera_surf', 'opera_traction', 'opera_tribune',
        'opera_twig', 'opera_vanity', 'opera_vault', 'opera_vellum',
        'opera_wardrobe', 'opera_wave', 'opera_winch',
    ))
    # Filigree
    expected.update((
        'inlay0', 'inlay1', 'inlay10', 'inlay11',
        'inlay12', 'inlay13', 'inlay14', 'inlay15',
        'inlay16', 'inlay17', 'inlay18', 'inlay19',
        'inlay2', 'inlay20', 'inlay21', 'inlay22',
        'inlay23', 'inlay3', 'inlay4', 'inlay5',
        'inlay6', 'inlay7', 'inlay8', 'inlay9',
    ))
    # Traverse
    expected.update((
        'pass_dig_array', 'pass_dig_arrow', 'pass_dig_axle', 'pass_dig_barrier',
        'pass_dig_bench', 'pass_dig_bus', 'pass_dig_cliff', 'pass_dig_clue',
        'pass_dig_coffer', 'pass_dig_column', 'pass_dig_crate', 'pass_dig_crest',
        'pass_dig_disc', 'pass_dig_door', 'pass_dig_edge', 'pass_dig_firepan',
        'pass_dig_flag', 'pass_dig_flap', 'pass_dig_frieze', 'pass_dig_horizon',
        'pass_dig_house', 'pass_dig_key', 'pass_dig_lamp', 'pass_dig_lid',
        'pass_dig_lintel', 'pass_dig_needle', 'pass_dig_portal', 'pass_dig_post',
        'pass_dig_rail', 'pass_dig_range', 'pass_dig_ripple', 'pass_dig_roof',
        'pass_dig_roofline', 'pass_dig_rotor', 'pass_dig_runner', 'pass_dig_shrine',
        'pass_dig_shrub', 'pass_dig_sign', 'pass_dig_skirt', 'pass_dig_span',
        'pass_dig_spool', 'pass_dig_station', 'pass_dig_stone', 'pass_dig_terminal',
        'pass_dig_tile', 'pass_dig_trace', 'pass_dig_tread', 'pass_dig_tree',
        'pass_dig_vehicle', 'pass_dig_wall', 'pass_dig_wares', 'pass_dig_window',
        'pass_rain_array', 'pass_rain_arrow', 'pass_rain_axle', 'pass_rain_barrier',
        'pass_rain_bench', 'pass_rain_bus', 'pass_rain_cliff', 'pass_rain_clue',
        'pass_rain_coffer', 'pass_rain_column', 'pass_rain_crate', 'pass_rain_crest',
        'pass_rain_disc', 'pass_rain_door', 'pass_rain_edge', 'pass_rain_firepan',
        'pass_rain_flag', 'pass_rain_flap', 'pass_rain_frieze', 'pass_rain_horizon',
        'pass_rain_house', 'pass_rain_key', 'pass_rain_lamp', 'pass_rain_lid',
        'pass_rain_lintel', 'pass_rain_needle', 'pass_rain_portal', 'pass_rain_post',
        'pass_rain_rail', 'pass_rain_range', 'pass_rain_ripple', 'pass_rain_roof',
        'pass_rain_roofline', 'pass_rain_rotor', 'pass_rain_runner', 'pass_rain_shrine',
        'pass_rain_shrub', 'pass_rain_sign', 'pass_rain_skirt', 'pass_rain_span',
        'pass_rain_spool', 'pass_rain_station', 'pass_rain_stone', 'pass_rain_terminal',
        'pass_rain_tile', 'pass_rain_trace', 'pass_rain_tread', 'pass_rain_tree',
        'pass_rain_vehicle', 'pass_rain_wall', 'pass_rain_wares', 'pass_rain_window',
        'pass_rise_array', 'pass_rise_arrow', 'pass_rise_axle', 'pass_rise_barrier',
        'pass_rise_bench', 'pass_rise_bus', 'pass_rise_cliff', 'pass_rise_clue',
        'pass_rise_coffer', 'pass_rise_column', 'pass_rise_crate', 'pass_rise_crest',
        'pass_rise_disc', 'pass_rise_door', 'pass_rise_edge', 'pass_rise_firepan',
        'pass_rise_flag', 'pass_rise_flap', 'pass_rise_frieze', 'pass_rise_horizon',
        'pass_rise_house', 'pass_rise_key', 'pass_rise_lamp', 'pass_rise_lid',
        'pass_rise_lintel', 'pass_rise_needle', 'pass_rise_portal', 'pass_rise_post',
        'pass_rise_rail', 'pass_rise_range', 'pass_rise_ripple', 'pass_rise_roof',
        'pass_rise_roofline', 'pass_rise_rotor', 'pass_rise_runner', 'pass_rise_shrine',
        'pass_rise_shrub', 'pass_rise_sign', 'pass_rise_skirt', 'pass_rise_span',
        'pass_rise_spool', 'pass_rise_station', 'pass_rise_stone', 'pass_rise_terminal',
        'pass_rise_tile', 'pass_rise_trace', 'pass_rise_tread', 'pass_rise_tree',
        'pass_rise_vehicle', 'pass_rise_wall', 'pass_rise_wares', 'pass_rise_window',
        'wardenride_rook_arm', 'wardenride_rook_cord', 'wardenride_rook_eye', 'wardenride_rook_head',
        'wardenride_rook_heart', 'wardenride_rook_hull', 'wardenride_rook_inner', 'wardenride_rook_jaw',
        'wardenride_rook_lid_l', 'wardenride_rook_lid_r', 'wardenride_rook_outer', 'wardenride_rook_phase',
        'wardenride_rook_quill', 'wardenride_rook_rim', 'wardenride_rook_shin', 'wardenride_rook_tail',
        'wardenride_rook_talon', 'wardenride_rook_tether', 'wardenride_rook_thigh', 'wardenride_rook_wire',
        'wardenride_sun_arm', 'wardenride_sun_eye', 'wardenride_sun_foot', 'wardenride_sun_fore',
        'wardenride_sun_frame', 'wardenride_sun_hand', 'wardenride_sun_haunch', 'wardenride_sun_head',
        'wardenride_sun_heart', 'wardenride_sun_hull', 'wardenride_sun_lid_l', 'wardenride_sun_lid_r',
        'wardenride_sun_lower', 'wardenride_sun_mantlet', 'wardenride_sun_needle', 'wardenride_sun_phase',
        'wardenride_sun_rim', 'wardenride_sun_sand', 'wardenride_sun_shin', 'wardenride_sun_thigh',
        'wardenride_veil_arm', 'wardenride_veil_blade', 'wardenride_veil_cloth', 'wardenride_veil_eye',
        'wardenride_veil_foot', 'wardenride_veil_fore', 'wardenride_veil_hand', 'wardenride_veil_hat',
        'wardenride_veil_head', 'wardenride_veil_heart', 'wardenride_veil_hull', 'wardenride_veil_lid_l',
        'wardenride_veil_lid_r', 'wardenride_veil_mantlet', 'wardenride_veil_phase', 'wardenride_veil_rim',
        'wardenride_veil_shin', 'wardenride_veil_silk', 'wardenride_veil_thigh', 'wardenride_veil_trail',
    ))
    # Rehearsal
    expected.update((
        'semaphore_arrows_l', 'semaphore_arrows_r', 'semaphore_chain_l', 'semaphore_chain_r',
        'semaphore_seal_l', 'semaphore_seal_r', 'semaphore_tooth',
    ))
    expected.update("""
        beacon_foxfire_brush1 beacon_foxfire_brush2 beacon_foxfire_brush3 beacon_foxfire_earl
        beacon_foxfire_earr beacon_foxfire_forel beacon_foxfire_forel_paw beacon_foxfire_forel_shin
        beacon_foxfire_forer beacon_foxfire_forer_paw beacon_foxfire_forer_shin beacon_foxfire_hindl
        beacon_foxfire_hindl_paw beacon_foxfire_hindl_shin beacon_foxfire_hindr beacon_foxfire_hindr_paw
        beacon_foxfire_hindr_shin beacon_foxfire_hull beacon_foxfire_mask beacon_peal_clapper
        beacon_peal_crown beacon_peal_cup beacon_peal_note1 beacon_peal_note2
        beacon_peal_note3 beacon_peal_note4 beacon_peal_note5 beacon_peal_note6
        beacon_peal_ripple deck_orris deck_rill orris
        orris_boot_l orris_boot_r orris_device orris_hand_l
        orris_hand_r orris_head orris_lower_l orris_lower_r
        orris_panel_l orris_panel_r orris_shin_l orris_shin_r
        orris_stand orris_thigh_l orris_thigh_r orris_upper_l
        orris_upper_r orris_waist rill rill_boot_l
        rill_boot_r rill_device rill_hand_l rill_hand_r
        rill_head rill_lower_l rill_lower_r rill_panel_l
        rill_panel_r rill_shin_l rill_shin_r rill_stand
        rill_thigh_l rill_thigh_r rill_upper_l rill_upper_r
        rill_waist
    """.split())
    # Waywatch
    expected.update("""
        spellhand_brake_heart spellhand_brake_left spellhand_brake_right spellhand_bud_heart
        spellhand_bud_left spellhand_bud_right spellhand_line spellhand_quill_heart
        spellhand_quill_left spellhand_quill_right
    """.split())
    # Caravan
    expected.update("""
        beacon_gear_cask_body beacon_gear_cask_jet beacon_gear_cask_ring beacon_gear_cask_seed
        beacon_gear_cask_valve beacon_gear_cask_wheel beacon_gear_gilt_body beacon_gear_gilt_break
        beacon_gear_gilt_crown beacon_gear_gilt_feed beacon_gear_gilt_shot beacon_gear_wing_body
        beacon_gear_wing_dart beacon_gear_wing_lower beacon_gear_wing_upper caravan_cask_body
        caravan_cask_body_lo caravan_cask_head caravan_cask_head_lo caravan_cask_lens
        caravan_cask_lens_lo caravan_cask_muzzle caravan_cask_muzzle_lo caravan_cask_sled
        caravan_cask_sled_lo caravan_cask_turret caravan_cask_turret_lo caravan_cask_vault
        caravan_cask_vault_lo caravan_cask_vent caravan_cask_vent_lo caravan_cask_wheel
        caravan_cask_wheel_lo caravan_kite_body caravan_kite_body_lo caravan_kite_flap_l
        caravan_kite_flap_l_lo caravan_kite_flap_r caravan_kite_flap_r_lo caravan_kite_head
        caravan_kite_head_lo caravan_kite_lens caravan_kite_lens_lo caravan_kite_reel
        caravan_kite_reel_lo caravan_kite_shoulder_l caravan_kite_shoulder_l_lo caravan_kite_shoulder_r
        caravan_kite_shoulder_r_lo caravan_kite_skirt_l caravan_kite_skirt_l_lo caravan_kite_skirt_r
        caravan_kite_skirt_r_lo caravan_kite_vane_l caravan_kite_vane_l_lo caravan_kite_vane_r
        caravan_kite_vane_r_lo caravan_kite_wing_l caravan_kite_wing_l_lo caravan_kite_wing_r
        caravan_kite_wing_r_lo caravan_ram_arm caravan_ram_arm_lo caravan_ram_body
        caravan_ram_body_lo caravan_ram_head caravan_ram_head_lo caravan_ram_hip
        caravan_ram_hip_lo caravan_ram_hock caravan_ram_hock_lo caravan_ram_hoof
        caravan_ram_hoof_lo caravan_ram_horn_l caravan_ram_horn_l_lo caravan_ram_horn_r
        caravan_ram_horn_r_lo caravan_ram_leg caravan_ram_leg_lo caravan_ram_lens
        caravan_ram_lens_lo caravan_ram_step caravan_ram_step_lo
    """.split())
    # Aviary
    expected.update("""
        beacon_astrolabe_charts beacon_astrolabe_citadel beacon_astrolabe_cradle beacon_astrolabe_hand
        beacon_astrolabe_moon beacon_astrolabe_spindrift moonsail_bill moonsail_bill_lo
        moonsail_boom moonsail_boom_lo moonsail_calf moonsail_calf_lo
        moonsail_claw moonsail_claw_lo moonsail_flag moonsail_flag_lo
        moonsail_foil_l moonsail_foil_l_lo moonsail_foil_r moonsail_foil_r_lo
        moonsail_head moonsail_head_lo moonsail_heel moonsail_heel_lo
        moonsail_hour moonsail_hour_lo moonsail_iris moonsail_iris_lo
        moonsail_keel moonsail_keel_lo moonsail_lantern moonsail_lantern_lo
        moonsail_lower moonsail_lower_lo moonsail_objective moonsail_objective_lo
        moonsail_rudder moonsail_rudder_lo moonsail_sail_l moonsail_sail_l_lo
        moonsail_sail_r moonsail_sail_r_lo moonsail_sextant moonsail_sextant_lo
        moonsail_sextuple moonsail_sextuple_lo moonsail_spyglass moonsail_spyglass_lo
        moonsail_thigh moonsail_thigh_lo moonsail_upper moonsail_upper_lo
    """.split())
    # EscortA
    expected.update("""
        den_faro_arm den_faro_arm_lo den_faro_ear_l den_faro_ear_l_lo
        den_faro_ear_r den_faro_ear_r_lo den_faro_eye den_faro_eye_lo
        den_faro_front den_faro_front_lo den_faro_haunch den_faro_haunch_lo
        den_faro_head den_faro_head_lo den_faro_hock den_faro_hock_lo
        den_faro_horn_l den_faro_horn_l_lo den_faro_horn_r den_faro_horn_r_lo
        den_faro_hull den_faro_hull_lo den_faro_neck den_faro_neck_lo
        den_faro_rear den_faro_rear_lo den_faro_tuft den_faro_tuft_lo
        den_faro_wrist den_faro_wrist_lo den_gasket_door_l den_gasket_door_l_lo
        den_gasket_door_r den_gasket_door_r_lo den_gasket_drum den_gasket_drum_lo
        den_gasket_eye den_gasket_eye_lo den_gasket_femur den_gasket_femur_lo
        den_gasket_head den_gasket_head_lo den_gasket_hull den_gasket_hull_lo
        den_gasket_pedestal den_gasket_pedestal_lo den_gasket_tibia den_gasket_tibia_lo
        den_gasket_toe den_gasket_toe_lo den_tock_arm den_tock_arm_lo
        den_tock_ear_l den_tock_ear_l_lo den_tock_ear_r den_tock_ear_r_lo
        den_tock_eye den_tock_eye_lo den_tock_front den_tock_front_lo
        den_tock_haunch den_tock_haunch_lo den_tock_head den_tock_head_lo
        den_tock_hock den_tock_hock_lo den_tock_hull den_tock_hull_lo
        den_tock_neck den_tock_neck_lo den_tock_rear den_tock_rear_lo
        den_tock_tail den_tock_tail_lo den_tock_whisk_l den_tock_whisk_l_lo
        den_tock_whisk_r den_tock_whisk_r_lo den_tock_wrist den_tock_wrist_lo
        skypet_cirrus_arm_l skypet_cirrus_arm_l_lo skypet_cirrus_arm_r skypet_cirrus_arm_r_lo
        skypet_cirrus_crown skypet_cirrus_crown_lo skypet_cirrus_eye_l skypet_cirrus_eye_l_lo
        skypet_cirrus_eye_r skypet_cirrus_eye_r_lo skypet_cirrus_fan_l skypet_cirrus_fan_l_lo
        skypet_cirrus_fan_r skypet_cirrus_fan_r_lo skypet_cirrus_flight_l skypet_cirrus_flight_l_lo
        skypet_cirrus_flight_r skypet_cirrus_flight_r_lo skypet_cirrus_head skypet_cirrus_head_lo
        skypet_cirrus_jaw skypet_cirrus_jaw_lo skypet_cirrus_shell skypet_cirrus_shell_lo
        skypet_cirrus_tail skypet_cirrus_tail_lo skypet_cirrus_talon_l skypet_cirrus_talon_l_lo
        skypet_cirrus_talon_r skypet_cirrus_talon_r_lo skypet_cirrus_wrist_l skypet_cirrus_wrist_l_lo
        skypet_cirrus_wrist_r skypet_cirrus_wrist_r_lo skypet_nori_caudal skypet_nori_caudal_lo
        skypet_nori_eye_l skypet_nori_eye_l_lo skypet_nori_eye_r skypet_nori_eye_r_lo
        skypet_nori_fin skypet_nori_fin_lo skypet_nori_foot_l skypet_nori_foot_l_lo
        skypet_nori_foot_r skypet_nori_foot_r_lo skypet_nori_frill_l skypet_nori_frill_l_lo
        skypet_nori_frill_r skypet_nori_frill_r_lo skypet_nori_head skypet_nori_head_lo
        skypet_nori_jaw skypet_nori_jaw_lo skypet_nori_palm_l skypet_nori_palm_l_lo
        skypet_nori_palm_r skypet_nori_palm_r_lo skypet_nori_plume_l skypet_nori_plume_l_lo
        skypet_nori_plume_r skypet_nori_plume_r_lo skypet_nori_shell skypet_nori_shell_lo
        skypet_nori_silk_l skypet_nori_silk_l_lo skypet_nori_silk_r skypet_nori_silk_r_lo
        skypet_nori_veil skypet_nori_veil_lo
    """.split())
    # ThunderA
    expected.update("""
        furnaceback_arm furnaceback_arm_lo furnaceback_bellow furnaceback_bellow_lo
        furnaceback_ear_l furnaceback_ear_l_lo furnaceback_ear_r furnaceback_ear_r_lo
        furnaceback_eye furnaceback_eye_lo furnaceback_flue furnaceback_flue_lo
        furnaceback_fore furnaceback_fore_lo furnaceback_ham furnaceback_ham_lo
        furnaceback_heel furnaceback_heel_lo furnaceback_hood furnaceback_hood_lo
        furnaceback_kiln furnaceback_kiln_lo furnaceback_mantle furnaceback_mantle_lo
        furnaceback_maw furnaceback_maw_lo furnaceback_neck furnaceback_neck_lo
        furnaceback_nozzle furnaceback_nozzle_lo furnaceback_pad furnaceback_pad_lo
        furnaceback_root furnaceback_root_lo furnaceback_scour furnaceback_scour_lo
        furnaceback_skull furnaceback_skull_lo furnaceback_tusk_l furnaceback_tusk_l_lo
        furnaceback_tusk_r furnaceback_tusk_r_lo furnaceback_vent furnaceback_vent_lo
        rayvolt_arm_l rayvolt_arm_l_lo rayvolt_arm_r rayvolt_arm_r_lo
        rayvolt_barb rayvolt_barb_lo rayvolt_brow rayvolt_brow_lo
        rayvolt_cheek rayvolt_cheek_lo rayvolt_clasper_l rayvolt_clasper_l_lo
        rayvolt_clasper_r rayvolt_clasper_r_lo rayvolt_coil rayvolt_coil_lo
        rayvolt_crown rayvolt_crown_lo rayvolt_eye rayvolt_eye_lo
        rayvolt_fluke rayvolt_fluke_lo rayvolt_foil_l rayvolt_foil_l_lo
        rayvolt_foil_r rayvolt_foil_r_lo rayvolt_horn_l rayvolt_horn_l_lo
        rayvolt_horn_r rayvolt_horn_r_lo rayvolt_hub rayvolt_hub_lo
        rayvolt_keel rayvolt_keel_lo rayvolt_mask rayvolt_mask_lo
        rayvolt_root rayvolt_root_lo rayvolt_sail_l rayvolt_sail_l_lo
        rayvolt_sail_r rayvolt_sail_r_lo rayvolt_shutter rayvolt_shutter_lo
        rayvolt_spine rayvolt_spine_lo rayvolt_whip rayvolt_whip_lo
    """.split())
    # TallyA
    expected.update("""
        beacon_tally_arm beacon_tally_hinge beacon_tally_kiln beacon_tally_kiln_l
        beacon_tally_kiln_r beacon_tally_storm beacon_tally_storm_l beacon_tally_storm_r
    """.split())
    # AtlasA
    expected.update("""
        atlas_frostharp atlas_frostharp_east atlas_frostharp_lift atlas_frostharp_summit
        atlas_frostharp_west atlas_hearthrift atlas_rainwright atlas_rainwright_left
        atlas_rainwright_right
    """.split())
    # AirworksA
    expected.update("""
        airworks_brine airworks_brine_rotor airworks_brine_trunk airworks_dynamo
        airworks_dynamo_rotor airworks_dynamo_trunk airworks_smelter airworks_smelter_rotor
        airworks_smelter_trunk
    """.split())
    # Armorer
    expected.update("""
        plate10 plate7 plate8 plate9
    """.split())
    # AfterstormA
    expected.update("""
        crosstie_action crosstie_cam crosstie_frame crosstie_iron
        crosstie_mag crosstie_pawl_l crosstie_pawl_r crosstie_preview
        crosstie_rotor crosstie_trigger mainspring_action mainspring_cam
        mainspring_frame mainspring_iron mainspring_mag mainspring_pawl_l
        mainspring_pawl_r mainspring_preview mainspring_rotor mainspring_trigger
        palisade_action palisade_cam palisade_frame palisade_iron
        palisade_mag palisade_pawl_l palisade_pawl_r palisade_preview
        palisade_rotor palisade_trigger turnstile_action turnstile_cam
        turnstile_frame turnstile_iron turnstile_mag turnstile_pawl_l
        turnstile_pawl_r turnstile_preview turnstile_rotor turnstile_trigger
    """.split())
    # SunprintA
    expected.update("""
        deck_kest deck_suri kest kest_boot_l
        kest_boot_r kest_device kest_hand_l kest_hand_r
        kest_head kest_lower_l kest_lower_r kest_panel_l
        kest_panel_r kest_shin_l kest_shin_r kest_stand
        kest_thigh_l kest_thigh_r kest_upper_l kest_upper_r
        kest_waist suri suri_boot_l suri_boot_r
        suri_device suri_hand_l suri_hand_r suri_head
        suri_lower_l suri_lower_r suri_panel_l suri_panel_r
        suri_shin_l suri_shin_r suri_stand suri_thigh_l
        suri_thigh_r suri_upper_l suri_upper_r suri_waist
    """.split())
    # CourtA
    expected.update("""
        fold_gold_arm fold_gold_arm_lo fold_gold_back fold_gold_back_lo
        fold_gold_beater fold_gold_beater_lo fold_gold_drum fold_gold_drum_lo
        fold_gold_foot fold_gold_foot_lo fold_gold_heart fold_gold_heart_lo
        fold_gold_mantle_l fold_gold_mantle_l_lo fold_gold_mantle_r fold_gold_mantle_r_lo
        fold_gold_mask fold_gold_mask_lo fold_gold_shin fold_gold_shin_lo
        fold_gold_thigh fold_gold_thigh_lo fold_gold_tongue fold_gold_tongue_lo
        fold_gold_wrist fold_gold_wrist_lo fold_red_arm fold_red_arm_lo
        fold_red_back fold_red_back_lo fold_red_claw fold_red_claw_lo
        fold_red_foot fold_red_foot_lo fold_red_heart fold_red_heart_lo
        fold_red_mantle_l fold_red_mantle_l_lo fold_red_mantle_r fold_red_mantle_r_lo
        fold_red_mask fold_red_mask_lo fold_red_shin fold_red_shin_lo
        fold_red_talon fold_red_talon_lo fold_red_thigh fold_red_thigh_lo
        fold_red_wrist fold_red_wrist_lo fold_teal_arm fold_teal_arm_lo
        fold_teal_arrow fold_teal_arrow_lo fold_teal_back fold_teal_back_lo
        fold_teal_bow fold_teal_bow_lo fold_teal_draw fold_teal_draw_lo
        fold_teal_foot fold_teal_foot_lo fold_teal_heart fold_teal_heart_lo
        fold_teal_mantle_l fold_teal_mantle_l_lo fold_teal_mantle_r fold_teal_mantle_r_lo
        fold_teal_mask fold_teal_mask_lo fold_teal_shin fold_teal_shin_lo
        fold_teal_string fold_teal_string_lo fold_teal_thigh fold_teal_thigh_lo
        fold_teal_wrist fold_teal_wrist_lo fold_veil_arm fold_veil_arm_lo
        fold_veil_back fold_veil_back_lo fold_veil_crest_l fold_veil_crest_l_lo
        fold_veil_crest_r fold_veil_crest_r_lo fold_veil_heart fold_veil_heart_lo
        fold_veil_hind_l fold_veil_hind_l_lo fold_veil_hind_r fold_veil_hind_r_lo
        fold_veil_mantle_l fold_veil_mantle_l_lo fold_veil_mantle_r fold_veil_mantle_r_lo
        fold_veil_mask fold_veil_mask_lo fold_veil_silk_l fold_veil_silk_l_lo
        fold_veil_silk_r fold_veil_silk_r_lo fold_veil_tassel fold_veil_tassel_lo
        fold_veil_wand fold_veil_wand_lo fold_veil_wrist fold_veil_wrist_lo
    """.split())
    # CartoucheA
    expected.update("""
        cartouche_bore_boot cartouche_bore_shield cartouche_dynamo_boot cartouche_dynamo_shield
        cartouche_locks_boot cartouche_locks_shield cartouche_nacre_boot cartouche_nacre_shield
        cartouche_spire_boot cartouche_spire_shield cartouche_weaver_boot cartouche_weaver_shield
    """.split())
    # PrizewindA
    expected.update("""
        cis_prizewind_bellows cis_prizewind_bellows_arm cis_prizewind_shuttle cis_prizewind_shuttle_arm
        cis_prizewind_turnkey cis_prizewind_turnkey_arm
    """.split())
    # SpillwayA
    expected.update("""
        sliprace_coin sliprace_grate sliprace_rotor sliprace_sluice
        sliprace_spray sliprace_tide
    """.split())
    # LightTripA
    expected.update("""
        cis_illuminator_bridge cis_illuminator_corona cis_illuminator_foot cis_illuminator_guide
        cis_illuminator_idle_lo cis_illuminator_lens_console cis_illuminator_reed cis_illuminator_swallow
    """.split())
    # PennantsA
    expected.update("""
        cis_stormseal_bolt_console cis_stormseal_buckler cis_stormseal_flame_console
    """.split())
    return expected


if __name__ == '__main__': 
    from struct import unpack
    for name in ['Vega','Moss','Lux','Flint','Nyx','Sol','Rook','Iris']:
        image=(root.parent/'Portraits'/(name+'.png')).read_bytes()
        assert image.startswith(b'\x89PNG') and unpack('>II',image[16:24])==(672,768),name
    for name in ('Tern','Briar','Lyra','Beryl','Echo','Ferris'):
        image=(root.parent/'Portraits'/(name+'.png')).read_bytes()
        assert image.startswith(b'\x89PNG') and unpack('>II',image[16:24])==(1008,1152),name
    for num in (0,1,2,3,4,7,8,9,10,15,16,17,18,19,20,27,28,29):
        image=(root.parent/'Portraits'/f'Battalion{num}.png').read_bytes()
        assert image.startswith(b'\x89PNG') and unpack('>II',image[16:24])==(576,576),num
    for num in range(1,5):
        image=(root.parent/'Portraits'/f'Focus{num}.png').read_bytes()
        assert image.startswith(b'\x89PNG') and unpack('>II',image[16:24])==(512,512)
        assert image[25]==6,'Focus icons need RGBA'
    assert len(weapons)==len(lengths)==22
    for w,l in zip(weapons,lengths): verify_gun(w,l)
    for w,l in breakline.items():verify_gun(w,l)
    for b in extra:
        verify_foe(b)
    expected = legacy_model_names()
    # Share the authored component list with the release and ZIP audits.
    # It is intentionally independent of the files on disk.
    from AuditAssets import ARMATURE_LINKS, RECEIVERS, court_counts, highwater
    highwater_names = [Path(asset).stem for asset in highwater({}) if asset.endswith('.tri')]
    assert len(highwater_names) == len(set(highwater_names)) == 7159
    expected.update(highwater_names)
    assert len(expected) == 10829, len(expected)
    disk = {f.stem for f in root.glob('*.tri')}
    assert expected == disk, (sorted(expected-disk),sorted(disk-expected))
    counts = {name: verify(root / (name+'.tri')) for name in sorted(expected)}
    # Every new receiver's rest pose is the exact ordered concatenation of
    # all nine parts. Catch stale previews even when triangle counts match.
    for gun in RECEIVERS:
        assert 12000<counts[gun+'_preview']<30000,gun
        with (root/(gun+'_preview.tri')).open('rb') as preview:
            for part in 'frame mag action rotor pawl_l pawl_r trigger cam iron'.split():
                data=(root/f'{gun}_{part}.tri').read_bytes()
                assert preview.read(len(data))==data,(gun,part,'rest pose differs')
            assert not preview.read(1),(gun,'trailing preview data')
    # Articulated melee components use local coordinates. Assembly changes
    # their positions, but always preserves the number of faces.
    for i,links in enumerate(ARMATURE_LINKS,144):
        parts=counts[f'armbody{i}']+sum(counts[f'armjoint{i}_{j}'] for j in range(links))
        assert parts==counts[f'armature{i}'],(i,'incomplete melee preview')
    court=(root.parents[1]/'Source/Flux/HighcourtArt.inl').read_text(encoding='utf-8-sig')
    for part,n in court_counts(court).items():
        assert counts[part]==n,(part,counts[part],n)
    for gun,accessories in service_rigs.items():
        keys=[gun+'_'+part for part in ['frame','action','mag']+accessories]
        assert sum(counts[k] for k in keys)==counts[gun+'_preview'],gun
        assembled=sum((root/(k+'.tri')).stat().st_size for k in keys)
        assert (root/(gun+'_preview.tri')).stat().st_size==assembled,gun
    assert sum(counts['iron_'+s] for s in ['press','head','cell','collar'])<=9000
    # The static preview is the complete receiver, including moving hardware at rest.
    for gun,extra_parts in zip(vector_rigs,[['recurve_cam']*2,[],['dynamo_rotor'],['skipper_rotor']]):
        parts=[gun+'_'+s for s in ('frame','mag','action')]+extra_parts
        assert sum(counts[k] for k in parts)==counts[gun+'_preview'],(gun,'part count mismatch')
    print(f'{len(counts)} meshes, {sum(counts.values()):,} triangles. All tests passed.')




