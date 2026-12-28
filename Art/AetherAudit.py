# generation parameters in centimetres and seconds
# name        glyph      count   lifetime     cone   velocity     gravity  drag   width    height    HDR ink                 spin
EMITTERS = [
    ('Lock',    'Quill',  18, (.19,.46),  56, (160,414), -710, 1.03, (2,5),  (12,32), (2.75,1.1,.22),  0),
    ('Vent',    'Foil',   29, (.29,.70),  76, (220,517), -785, 1.46, (4,12), (9,27),  (3.1,.64,.15), 227),
    ('Receipt', 'Crown',  14, (.52,.90),  41, (140,288),  -93, 1.85, (7,18), (8,18),  (2.3,1.79,.58),45),
    ('Fence',   'Quill',   9, (.16,.36),  24, (141,323), -465, 1.81, (3,6),  (9,26),  (2.7,.55,.82),  0),
    ('Parry',   'Foil',   13, (.23,.58), 104, (155,443), -891, .86,  (3,9),  (8,23),  (2.95,.43,.76),191),
    ('Press',   'Pearl',  10, (.21,.44),  40, (128,390),-1285, .81,  (5,10), (4,10),  (2.6,.72,.21),  0),
    ('Anvil',   'Quill',  41, (.27,.71),  88, (157,600), -969, .76,  (2,6),  (13,41), (3.1,.94,.17),  0),
    ('Bank',    'Petal',  10, (.26,.51),  40, (128,257),  182, 1.77, (5,12), (12,26), (.24,1.67,2.4),112),
    ('Shear',   'Quill',  31, (.29,.66),  97, (168,588), -567, 1.03, (3,7),  (15,48), (.28,1.58,2.6), 0),
    ('Shatter', 'Crown',  27, (.38,.87),  99, (120,322), -342, 1.18, (4,17), (4,17),  (.81,2.1,1.57),91),
    ('Skip',    'Quill',   7, (.09,.26),  82, (110,325), -970, 1.13, (1,4),  (5,23),  (2.9,1.57,.42), 0),
    ('Crit',    'Foil',   15, (.16,.40), 103, (114,374), -823, 1.24, (4,10), (6,25),  (2.6,1.71,.36),267),
    ('Bloom',   'Petal',  21, (.41,.92),  71, (155,317), -227, 1.50, (6,17), (11,31), (.33,1.96,1.1),151),
    ('Spark',   'Quill',  23, (.17,.46), 128, (218,576), -503, 1.24, (2,6),  (10,39), (.48,1.62,2.7), 0),
    ('Coal',    'Pearl',  28, (.26,.78),  95, (111,382),  188, 1.42, (4,12), (5,14),  (2.68,.5,.13), 0),
    ('Ice',     'Foil',   25, (.26,.68),  97, (138,409), -873, 1.37, (5,13), (7,27),  (.4,1.89,2.45),219),
    ('Mote',    'Crown',  22, (.44,.92),  83, (100,261),   53, 2.52, (5,14), (5,14),  (1.75,.52,2.82),107),
    ('Brine',   'Petal',  27, (.36,.75),  68, (167,436), -956, 1.38, (6,12), (7,20),  (.37,1.43,2.34),193),
    ('Thorn',   'Quill',  18, (.23,.64),  53, (254,481), -667, 1.46, (3,7),  (15,42), (1.1,2.05,.35),  0),
    ('Sun',     'Crown',  17, (.36,.75), 102, (117,314), -142, 1.75, (7,20), (8,20),  (2.71,1.46,.25),134),
]
"""Open every saved emitter in a fresh UE process. Compare native distribution values with the design table."""
import unreal as u
from pathlib import Path
import math

def check():
    for key,glyph,n,life,angle,speed,gravity,drag,width,height,rgb,spin in EMITTERS:
        attr=lambda o,k:o.get_editor_property(k)
        system=u.load_asset('/Game/Finish/NS_Aether'+key)
        assert system and system.get_name()=='NS_Aether'+key
        handles=attr(system,'emitter_handles')
        assert len(handles)==1 and attr(handles[0],'is_enabled')
        emitter=attr(handles[0],'stateless_emitter')
        mods={m.get_class().get_name().split('_')[-1]:m for m in attr(emitter,'modules')}
        start=mods['InitializeParticle']
        prop=attr(start,'lifetime_distribution')
        assert abs(attr(prop,'min')-life[0])<0.0001 and abs(attr(prop,'max')-life[1])<0.0001
        swatch=attr(attr(start,'color_distribution'),'values')[0]
        assert max(abs(a-b) for a,b in zip(rgb,(swatch.r,swatch.g,swatch.b)))<0.0001, (key,swatch)
        assert attr(attr(start,'sprite_size_distribution'),'min').x==width[0]
        assert attr(attr(start,'sprite_size_distribution'),'max').y==height[1]
        assert attr(mods['SpriteRotationRate'],'module_enabled')==bool(spin)
        assert not attr(mods['ScaleSpriteSizeBySpeed'],'module_enabled')
        assert attr(attr(mods['GravityForce'],'gravity_distribution'),'min').z==gravity
        assert attr(mods['AddVelocity'],'cone_angle')==angle
        assert attr(attr(mods['AddVelocity'],'cone_velocity_distribution'),'max')==speed[1]
        a=attr(attr(attr(emitter,'spawn_infos')[0],'amount'),'min')
        assert a==n, (key,n,a)
        mat=attr(attr(emitter,'renderer_properties')[0],'material')
        assert mat and mat.get_name()=='M_Aether'+glyph and attr(mat,'blend_mode')==u.BlendMode.BLEND_ADDITIVE
        bounds=attr(emitter,'fixed_bounds')
        extent=speed[1]*life[1]+.5*abs(gravity)*life[1]**2+max(width[1],height[1])
        assert attr(bounds,'max').x>=extent and attr(bounds,'min').z<=-extent
        assert 'LoopBehavior=Once' in attr(emitter,'emitter_state').export_text()
        u.log('Aether reloaded %s %s %d'%(key,glyph,n))
    u.log('Aether reopened all %d systems PASS'%len(EMITTERS))

if __name__=='__main__':
    check()
