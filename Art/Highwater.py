"""Fluxfall 1.2.1 Highwater weapons.

python -B Art/Highwater.py --export   writes only the four new assemblies
python -B Art/Highwater.py --check    verifies on-disk triangles and emitters
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/Highwater.py -- --studio

The four receivers reuse the mechanical sockets of Afterstorm, including the two
sliding chambers and the rotating three-bore pressure drum. The cowlings, ejector
shields, sights, stock readouts, charge banks and new finishes are authored here.
"""
from pathlib import Path
import sys
sys.dont_write_bytecode = True
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
import AfterstormStudio as rig
from AuroraForge import (PALETTE, X,Y,Z, sides,add,mul,polar,arc,beam,box,tube,
    panel,wing,bolt,wire,slant,number,triangles,serialized,deserialize,library)
from collections import Counter
WEAPONS=('gannet','killick','snowline','thresher')
COATS=('lagoon','cinnabar','cirrus','vitreous')
ACCENTS=('alabaster','sandstone','sapphire','pumpkin')
EMISSION=('ionic','coal','rime','honey')
COLORS=(
    '117b86','982830','ececfa','263445',
    'e6ebcb','e6bf83','363e91','ed7527',
    '43ffde','ff5a40','80bdff','ffde5e',
)
TRI=ROOT.parent/'Content/Models'
def farings(i):
    """Mechanical surfaces beyond the support grip. No change to hand or rail sockets."""
    m,b,c=COATS[i],ACCENTS[i],EMISSION[i]
    rig.resume_part(i,'frame')
    if i==0:
        # A raised pair of induction rails with a heat-fused copper spine.
        for s in sides:
            wing('Split bill',m,[(42.92,-.19),(44.14,4.98),(47.62,5.61),(53.05,4.24),
                 (51.53,1.91),(46.59,.34)],3.04,s,.986)
            wing('Arc shoe','gun',[(44.19,.46),(44.99,4.4),(47.87,5.03),
                 (52.09,4.08),(50.76,2.39),(46.87,.93)],4.05,s,.2)
            for j in range(4):
                xx=45.42+j*1.243
                h=3.09-j*.52
                box('steel',xx,4.275*s,2.72+j*.11,.69,.235,h,.07,rot=(12,0,0),label='Anode')
                box(c,xx,4.42*s,2.72+j*.11,.28,.091,h-.42,.03,rot=(12,0,0),label='Induction window')
            beam('Tap','brass',(44.48,s*3.87,1.11),(50.2,s*3.87,2.43),.177,.117,10)
            wing('Wing tip',b,[(48.36,5.01),(52.86,4.04),(51.99,3.26),(49.67,4.245)],4.03,s,.224)
        for j in range(3):
            arc('steel' if j==0 else c,(49.77+.827*j,0,2.5),2.54,1.89,.424,18,
                a=189,b=353,lip=.097,label='Current bus')
    elif i==1:
        # An anchor shank under the chamber. A small pendant ring echoes the live mark.
        box('gun',25.01,0,-2.25,10.87,3.81,1.55,.39,label='Ballast')
        for s in sides:
            wing('Anchor cheek',m,[(20.08,-2.61),(20.2,-1.11),(28.71,-.66),(31.25,-2.18),
                 (28.88,-3.66),(22.62,-3.18)],1.937,s,.506)
            box('brass',24.714,s*2.511,-2.041,6.6,.18,.88,.18,label='Drawbar')
            for j in range(4):
                tube('gun',(22.527+j*1.371,s*2.661,-2.032),.382,.271,1,10)
                tube(c,(22.527+j*1.371,s*2.823,-2.032),.241,.137,1,9)
            wing('Hook',b,[(29.3,-2.67),(31.03,.05),(34.72,1.69),
                 (33.44,-1.99),(31.55,-2.99)],1.787,s,.531)
            wing('Barb','gun',[(31.57,-2.17),(31.8,-.22),(34.21,1.06),
                 (33.03,-1.67)],2.357,s,.162)
            bolt((30.319,2.57*s,-1.83),mul(Y,s),.405)
        arc('brass',(26,0,-4.11),1.541,1.098,1.076,16,axis=1,lip=.142,label='Tether')
        arc('steel',(26,0,-4.11),1.571,1.508,.381,16,axis=1,label='Tether inlay')
    elif i==2:
        # The rail splits around a crystal-cooling spine, separated by negative space.
        for s in sides:
            wing('Vane root',b,[(43.6,1.02),(45.32,4.45),(55.03,5.76),(68.87,4.24),
                  (67.14,2.36),(51.48,.34)],3.421,s,.58)
            for j in range(7):
                xx=45.32+3.34*j
                raise_=j*.172 if j<4 else (7-j)*.167
                wing('Icicle',m,[(xx,1.16),(xx+.78,4.14+raise_),(xx+3.22,5.81+raise_),
                    (xx+2.49,2.03)],4.09,s,.538)
                beam('Refraction',c,(xx+1.17,s*4.662,3.851+raise_),(xx+2.89,s*4.649,5.274+raise_),
                     .135,.066,7)
                tube('gun',(xx+1.84,s*4.64,2.602),.314,.19,1,9)
            wire('steel',[(43.09,s*2.95,2.94),(48.17,s*3.21,5.34),
                    (63.19,s*3.21,5.39),(70.07,s*2.91,2.77)],.221,10)
            for j in range(3):
                xx=78.131+j*2.496
                wing('Tip vane',b if j==1 else m,[(xx,.42),(xx+.42,3.01),
                     (xx+2.61,5.37),(xx+1.854,.661)],2.257,s,.621)
        for j in range(3):
            arc(c if j==2 else 'steel',(85.07+.817*j,0,2.5),2.424,1.74,.437,16,lip=.072)
    else:
        # Three barrels, two counter-rotating hoops and a visible sector index.
        # The drum and every part attached to it rotate as a single assembly.
        rig.resume_part(i,'rotor')
        for xx in (50.93,60.77):
            arc('gun',(xx,0,2.5),5.47,4.61,1.182,28,lip=.189,label='Hoop')
            arc(b,(xx-.167,0,2.5),5.601,5.37,.563,28,lip=.084,label='Index band')
            for step in range(6):
                arc(c,(xx+.252,0,2.5),5.598,5.391,.244,5,a=step*60+6,b=step*60+41)
        for angle in (27,64,116,153,207,244,296,333):
            line=(55.82,0,2.5)
            beam('Barrel rail','steel',polar(line,5.136,angle,-4.741),polar(line,5.136,angle,4.745),.297,.297,8)
            arc(b,(55.819,0,2.5),5.347,4.902,4.549,4,a=angle-8,b=angle+8,lip=.099)
        for s in sides:
            arc('steel',(64.02,s*3.117,2.5),1.53,1.193,.757,13,lip=.127)
            arc(c,(65.31,s*3.117,2.5),1.428,1.192,.32,13)
        rig.resume_part(i,'frame')
        for s in sides:
            wing('Drum foot',b,[(42.08,-.814),(42.97,4.089),(45.56,5.71),
                 (45.83,-1.065)],4.264,s,.627)
            for j in range(3):box(c,44.41,s*4.952,1.3+j*.912,1.612,.26,.318,.07,label='Witness')
def readout(i):
    m,c,b=COATS[i],EMISSION[i],ACCENTS[i]
    x=rig.REAR[i];z=rig.ZLIGHT[i]
    # Rear-facing live indicators match the family charge HUD. The top surface
    # stays below the sight axis and the ports remain clear of recoil travel.
    rig.resume_part(i,'frame')
    for s in sides:
        y=(3.43,2.994,3.28,4.18)[i]*s
        base=x+.85
        end=base+min(7.,-x-6.)
        wing('Witness plate',m,[(base-1,z-2.01),(base-.25,z+2.71),(end,z+2.39),
            (end+.42,z+1.07),(base+1.22,z-1.837)],abs(y),s,.529)
        beam('Guide line',b,(base,y+s*.563,z+2.216),(end-.25,y+s*.564,z+1.821),.113,.09,7)
        for j in range(3):
            xx=base+.63+.69*j
            box('black',xx,y+.61*s,z+.58,.529,.24,1.49,.08,rot=(16,0,0),label='Lamp cup')
            box(c,xx,y+.751*s,z+.58,.251,.126,1.006,.057,rot=(16,0,0),label='Charge bar')
        # High visibility chevrons facing the player.
        w=abs(y)+.159
        tube('gun',(x-.151,s*w,z+.714),.657,.942,0,10,'Charge mount')
        arc('steel',(x-.612,s*w,z+.714),.67,.447,.281,12,0,lip=.083,label='Charge rim')
        tube(c,(x-.723,s*w,z+.714),.397,.165,0,9,'Charge tell')
        for j in range(3):
            box(b,base+.54+j*.898,s*1.303,6.641,.356,1.24,.166,.042,rot=(0,23*s,0),label='Chevron')
def assemble():
    rig.NAMES=WEAPONS
    rig.CAST=COATS
    rig.LIGHT=EMISSION
    rig.MARK=ACCENTS
    rig.number=lambda m,x,y,z,text,h=.71:number(m,x,y,z,str(int(text)+4),h)
    PALETTE.update({k:tuple(bytes.fromhex(v)) for k,v in zip(COATS+ACCENTS+EMISSION,COLORS)})
    library.clear()
    for i,mechanism in enumerate((rig.mainspring,rig.turnstile,rig.crosstie,rig.palisade)):
        rig.grip(i);rig.reservoir(i);rig.drive(i);rig.sight(i)
        rig.resume_part(i,'frame')
        rig.yoke(i);rig.butt(i);mechanism();farings(i);readout(i);rig.pack(i)
def verify():
    for i,n in enumerate(WEAPONS):
        whole=b'';count=0;sections=0
        for slot in rig.SLOTS:
            k=n+'_'+slot
            expected=''.join(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(library[k]))).encode('ascii')
            raw=(TRI/(k+'.tri')).read_bytes()
            assert expected==raw and raw.endswith(b'\n'),k
            whole+=raw
            faces=list(deserialize(raw.splitlines()))
            edges=Counter()
            vol=0.
            colors=set()
            for color,a,b,c in faces:
                normal=rig.cross(rig.sub(b,a),rig.sub(c,a))
                assert rig.dot(normal,normal)>1.e-11,(k,a,b,c)
                vol+=rig.dot(normal,a)
                edges.update(((a,b),(b,c),(c,a)))
                colors.add(color)
            assert vol>0 and all(v==edges[b,a] for (a,b),v in edges.items()),k
            if slot=='frame':assert PALETTE[EMISSION[i]] in colors,k
            assert len(colors)<=9,(k,colors)
            sections+=len(colors);count+=len(faces)
        assert whole==(TRI/(n+'_preview.tri')).read_bytes() and len(whole)<8*1024*1024
        assert 5000<count<26000 and sections<=46,(count,sections)
        print(n,count,'triangles',sections,'sections',flush=True)
def studio():
    # Import the original socket replay before changing any local family names.
    import AfterstormGallery as gallery
    import bpy
    gallery.NAMES=WEAPONS
    gallery.staging.COAT=COATS+ACCENTS
    gallery.staging.LAMP=EMISSION
    assemble()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    for hands in (False,True):
        for i,n in enumerate(WEAPONS):
            scene=bpy.context.scene if not i and not hands else bpy.data.scenes.new(n)
            gallery.prepare(scene,i,hands)
            scene.name=str(i+57)+' '+n.title()+(' Field' if hands else ' Bench')
            scene['family']=57+i
            scene['socket']=53+i
            scene['catalog_start']=480+8*i
            scene.render.threads=2
    bpy.context.window.scene=bpy.data.scenes[0]
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.shading.color_type='MATERIAL'
            area.spaces.active.overlay.show_overlays=False
    filename=ROOT/'Highwater.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(filename),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(filename))
    assert len(bpy.data.scenes)==8
    for scene in bpy.data.scenes:
        n=WEAPONS[scene['family']-57]
        assert scene.frame_end==180 and scene.render.fps==30 and scene.camera
        for slot in rig.SLOTS:
            if scene.name.endswith('Field') and slot=='iron':continue
            obj=next(o for o in scene.objects if o.get('part')==n+'_'+slot)
            assert len(obj.data.polygons)>0 and (slot=='iron' or obj.animation_data)
        for frame in (1,13,57,65,121,180):scene.frame_set(frame)
        scene.frame_set(1)
        if '--stills' in sys.argv and scene.name.endswith('Bench'):
            folder=ROOT.parent/'Saved/Highwater/Studio';folder.mkdir(parents=True,exist_ok=True)
            scene.render.filepath=str(folder/(n+'.png'))
            bpy.ops.render.render(scene=scene.name,write_still=True)
    print('PASS Highwater.blend, 8 scenes, 180 animation frames each')
if __name__=='__main__':
    if '--studio' in sys.argv:studio()
    else:
        assemble()
        if '--export' in sys.argv:rig.export()
        verify()
